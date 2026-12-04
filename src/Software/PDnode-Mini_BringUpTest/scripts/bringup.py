"""Program, verify, run, and save the firmware's report over SWD (no USB required)."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import logging
from pathlib import Path
import re
import time

from elftools.elf.elffile import ELFFile
from pyocd.core.helpers import ConnectHelper
from pyocd.core.target import Target
from pyocd.flash.file_programmer import FileProgrammer


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, default=Path("build/debug/PDnode-Mini_BringUpTest.elf"))
    parser.add_argument("--probe", help="Probe unique ID (required if more than one is connected)")
    parser.add_argument("--target", default="stm32c5a3vgt6")
    parser.add_argument("--frequency", type=int, default=1000000)
    parser.add_argument("--connect", choices=("halt", "under-reset", "attach"), default="halt")
    parser.add_argument("--timeout", type=float, default=60)
    parser.add_argument("--flash", action="store_true", help="Program the ELF before verification and reset")
    parser.add_argument("--output", type=Path, default=Path("reports") / datetime.now().strftime("%Y%m%d-%H%M%S-%f"))
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    logging.basicConfig(level=logging.INFO, handlers=[
        logging.FileHandler(args.output / "session.txt", encoding="utf-8"), logging.StreamHandler()],
        format="%(asctime)s %(levelname)s %(message)s")
    result = {"started_utc": datetime.now(timezone.utc).isoformat(), "status": "ERROR",
              "target": args.target, "frequency_hz": args.frequency, "connect_mode": args.connect,
              "flash_requested": args.flash, "flash_programmed": False, "flash_verified": False,
              "report_transport": "SWD RAM read", "elf": str(args.elf.resolve())}
    code = 2
    try:
        result["elf_sha256"] = hashlib.sha256(args.elf.read_bytes()).hexdigest()
        with args.elf.open("rb") as stream:
            elf = ELFFile(stream)
            symtab = elf.get_section_by_name(".symtab")
            symbols = {name: symtab.get_symbol_by_name(name)[0] for name in
                       ("s_report", "s_report_len", "g_test_run_count", "g_test_fail_count")}
            segments = [(s["p_paddr"], s.data()) for s in elf.iter_segments()
                        if s["p_type"] == "PT_LOAD" and s["p_filesz"]]
        if not segments or any(not (0x08000000 <= addr < addr + len(data) <= 0x08100000)
                               for addr, data in segments):
            raise RuntimeError("ELF contains load data outside expected 1 MiB internal flash")
        probes = ConnectHelper.get_all_connected_probes(blocking=False)
        if not args.probe and len(probes) != 1:
            raise RuntimeError(f"Found {len(probes)} probes; select exactly one with --probe")
        probe_id = args.probe or probes[0].unique_id
        result["probe"] = probe_id
        session = ConnectHelper.session_with_chosen_probe(
            unique_id=probe_id, blocking=False, return_first=False,
            target_override=args.target, frequency=args.frequency,
            connect_mode=args.connect, auto_unlock=False, no_config=True,
            options={"dap_protocol": "swd", "resume_on_disconnect": True})
        if session is None:
            raise RuntimeError("Selected probe not found")
        with session:
            target = session.target
            if args.flash:
                FileProgrammer(session, chip_erase="sector", smart_flash=True).program(str(args.elf))
                result["flash_programmed"] = True
            target.halt()
            try:
                for addr, data in segments:
                    for offset in range(0, len(data), 1024):
                        expected = data[offset:offset + 1024]
                        actual = bytes(target.read_memory_block8(addr + offset, len(expected)))
                        if actual != expected:
                            raise RuntimeError(f"Flash verification failed at 0x{addr + offset:08x}")
                result["flash_verified"] = True
                logging.info("All ELF flash segments verified byte for byte")
                # STM32C5 FLASH_ACR.EMPTY survives a system reset after first
                # programming. Equivalent to LL_FLASH_SetEmptyBootLocation(...,
                # LL_FLASH_BOOT_LOCATION_PROGRAMMED); no option bytes are written.
                if args.target.lower() == "stm32c5a3vgt6":
                    acr = target.read32(0x40022000)
                    boot_address = target.read32(0x40022080) & 0xFFFFFF00
                    result["flash_acr_before_reset"] = f"0x{acr:08x}"
                    result["boot_address"] = f"0x{boot_address:08x}"
                    result["empty_flag_cleared"] = False
                    if acr & (1 << 16):
                        if boot_address != 0x08000000 or not any(addr == boot_address and len(data) >= 8 for addr, data in segments):
                            raise RuntimeError("EMPTY flag set but boot address is outside the verified image")
                        target.write32(0x40022000, acr & ~(1 << 16))
                        if target.read32(0x40022000) & (1 << 16):
                            raise RuntimeError("Could not clear FLASH_ACR.EMPTY")
                        result["empty_flag_cleared"] = True
                        logging.info("Cleared stale FLASH_ACR.EMPTY after image verification")
                # Clear stale completion before resetting; startup also initializes BSS.
                target.write32(symbols["g_test_run_count"]["st_value"], 0)
                target.reset(Target.ResetType.SYSRESETREQ)
                deadline = time.monotonic() + args.timeout
                while time.monotonic() < deadline:
                    if target.read32(symbols["g_test_run_count"]["st_value"]) > 0:
                        break
                    time.sleep(0.25)
                target.halt()
                run_count = target.read32(symbols["g_test_run_count"]["st_value"])
                result["run_count"] = run_count
                result["pc"] = f"0x{target.read_core_register('pc'):08x}"
                result["vtor"] = f"0x{target.read32(0xE000ED08):08x}"
                result["cfsr"] = f"0x{target.read32(0xE000ED28):08x}"
                result["hfsr"] = f"0x{target.read32(0xE000ED2C):08x}"
                length = target.read32(symbols["s_report_len"]["st_value"])
                if length >= symbols["s_report"]["st_size"]:
                    raise RuntimeError(f"Invalid report length: {length}")
                report = bytes(target.read_memory_block8(symbols["s_report"]["st_value"], length)).decode("utf-8", errors="replace").replace("\r\n", "\n")
                (args.output / "firmware-report.txt").write_text(report, encoding="utf-8")
                print(report)
                if not run_count:
                    raise TimeoutError("Firmware did not finish tests; partial report saved")
                match = re.search(r"RESULT: (\d+) PASS, (\d+) FAIL, (\d+) SKIP", report)
                rows = re.findall(r"^\[(PASS|FAIL|SKIP)\]", report, re.MULTILINE)
                if not match or len(rows) != sum(map(int, match.groups())):
                    raise RuntimeError("Incomplete firmware report")
                result.update(zip(("pass", "fail", "skip"), map(int, match.groups())))
                if result["fail"] != target.read32(symbols["g_test_fail_count"]["st_value"]):
                    raise RuntimeError("Report and firmware fail counter disagree")
                result["status"] = "FAIL" if result["fail"] else ("INCOMPLETE" if result["skip"] else "PASS")
                code = 1 if result["fail"] else (3 if result["skip"] else 0)
            finally:
                target.resume()
    except Exception as exc:
        result["status"] = "ERROR"
        code = 2
        result["error"] = str(exc)
        logging.exception("Bring-up did not complete")
    finally:
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        (args.output / "result.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        logging.info("Result: %s; saved to %s", result["status"], args.output.resolve())
    return code


if __name__ == "__main__":
    raise SystemExit(main())
