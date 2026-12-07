"""Capture MPQ registers through the firmware mailbox, without resetting the MCU."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import time

from elftools.elf.elffile import ELFFile
from pyocd.core.helpers import ConnectHelper


def decode(raw):
    s1, s2, fw = raw[0x30], raw[0x31], raw[0x35]
    return {
        "attached": bool(s1 & 0x80), "cc": "CC2" if s1 & 0x20 else "CC1",
        "fault": bool(s1 & 8), "short_vbatt": bool(s1 & 0x10),
        "ntc": bool(s1 & 1), "ntc2": bool(s1 & 0x40), "current_limit": bool(s1 & 2),
        "selected_pdo": (s2 >> 1) & 7, "pps": bool(s2 & 1),
        "input_low1": bool(s2 & 0x80), "input_low2": bool(s2 & 0x40),
        "otw1": bool(s2 & 0x20), "otw2": bool(s2 & 0x10),
        "contract_power_register_w": raw[0x32] * 0.5,
        "cable_5a_flag": bool(fw & 0x20), "mismatch": bool(fw & 0x80),
        "giveback": bool(fw & 0x40), "pd_firmware_revision": fw & 0x1F,
        "max_req_cur_raw": raw[0x36],
        "max_req_cur_a": raw[0x36] * 0.02 if fw & 0x80 and not fw & 0x40 and not s2 & 1 else None,
        "otp_suffix": raw[0x33], "otp_revision": raw[0x34],
        "mfr_id": raw[0x37], "device_id": raw[0x38],
        "pdo1_advertised_current_a": raw[3] * 0.02,
        "default_vbus_setting_v": 5 + (raw[0x2E] & 3) * 0.05,
        "vout_setting_v_not_measurement": 2.5 + ((raw[0x1B] << 3) | (raw[0x1A] & 7)) * 0.01,
        "i2c_vout_control_enabled": bool(raw[0x1F] & 2),
        "device_enable_bit": bool(raw[0x18] & 0x80),
        "force_vbus_enabled": bool(raw[0x19] & 0x80),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, default=Path("build/debug/PDnode-Mini_BringUpTest.elf"))
    parser.add_argument("--probe", required=True)
    parser.add_argument("--port", type=int, choices=range(1, 5), default=1)
    parser.add_argument("--samples", type=int, default=3)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if not 1 <= args.samples <= 60:
        parser.error("samples must be 1..60")
    args.output.mkdir(parents=True, exist_ok=False)
    result = {"started_utc": datetime.now(timezone.utc).isoformat(), "port": args.port,
              "elf_sha256": hashlib.sha256(args.elf.read_bytes()).hexdigest(), "samples": [],
              "note": "Registers 30/31 are read-to-clear. Settings are not voltage/current measurements.",
              "status": "ERROR"}
    try:
        with args.elf.open("rb") as f:
            elf = ELFFile(f)
            sym = elf.get_section_by_name(".symtab")
            fields = ["request", "sequence", "result", "channel", "tick", "mux_before", "mux_after", "raw", "valid"]
            addr = {n: sym.get_symbol_by_name("g_pd_snapshot_" + n)[0]["st_value"] for n in fields}
            scope = sym.get_symbol_by_name("g_pd_scope_enable")[0]["st_value"]
            runs = sym.get_symbol_by_name("g_test_run_count")[0]["st_value"]
            segments = [(s["p_paddr"], s.data()) for s in elf.iter_segments() if s["p_type"] == "PT_LOAD" and s["p_filesz"]]
        session = ConnectHelper.session_with_chosen_probe(
            unique_id=args.probe, blocking=False, target_override="stm32c5a3vgt6", frequency=100000,
            connect_mode="attach", auto_unlock=False, no_config=True,
            options={"dap_protocol": "swd", "resume_on_disconnect": True})
        if session is None:
            raise RuntimeError("Probe not found")
        with session:
            t = session.target
            for base, data in segments:
                for off in range(0, len(data), 1024):
                    if bytes(t.read_memory_block8(base + off, len(data[off:off+1024]))) != data[off:off+1024]:
                        raise RuntimeError("Running firmware differs from ELF")
            result["flash_verified"] = True
            if not t.read32(runs) or t.read32(scope) or t.read32(addr["request"]):
                raise RuntimeError("Tests still running or another diagnostic is active")
            for i in range(args.samples):
                seq = t.read32(addr["sequence"])
                t.write32(addr["request"], args.port)
                deadline = time.monotonic() + 10
                while t.read32(addr["sequence"]) == seq:
                    if time.monotonic() >= deadline:
                        raise TimeoutError("Snapshot did not complete")
                    time.sleep(0.05)
                row = {n: t.read32(addr[n]) for n in fields if n not in ("raw", "valid")}
                raw = list(t.read_memory_block8(addr["raw"], 0x39))
                valid = list(t.read_memory_block8(addr["valid"], 0x39))
                row["registers"] = {f"{n:02X}": f"{v:02X}" for n, v in enumerate(raw)}
                row["valid"] = valid
                row["captured_utc"] = datetime.now(timezone.utc).isoformat()
                result["samples"].append(row)
                if row["result"] != 1 or not all(valid) or row["channel"] != args.port - 1:
                    raise RuntimeError(f"Snapshot failed: firmware result {row['result']}")
                if raw[0x37:0x39] != [9, 0x58]:
                    raise RuntimeError("Unexpected device ID; MPQ decoding refused")
                row["decoded"] = decode(raw)
                print(json.dumps(row["decoded"]))
                if i + 1 < args.samples:
                    time.sleep(1)
        result["status"] = "CAPTURED"
    except Exception as exc:
        result["error"] = str(exc)
        raise
    finally:
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        (args.output / "snapshot.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
