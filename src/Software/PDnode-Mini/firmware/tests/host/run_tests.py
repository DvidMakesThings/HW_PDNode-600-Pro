#!/usr/bin/env python3
"""!
@file    run_tests.py
@brief   PDNode-Mini - PC-side tests of the hardware-independent firmware parts.

The firmware sources are compiled unchanged with a C compiler of the PC
(clang or gcc) and linked with small stand-ins for FreeRTOS, LwIP, the EEPROM,
the flash memories and the board support package, which live in the test
programs and in stubs/. Nothing here is part of the firmware build.

A test program prints one line "PASS <name>" or "FAIL <name>" per check. This
script counts these lines; a test passed when its program ends with exit code
0, printed no FAIL line and at least one PASS line.

Usage:
    python run_tests.py              run all tests
    python run_tests.py http nvm     run the named tests only
    python run_tests.py --cc gcc     use another compiler (default: clang, then gcc)
    python run_tests.py -v           print every check

Exit code 0 = every test passed, 1 = a test failed, 2 = no compiler found or
unknown test name.
"""

import argparse
import base64
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
FIRMWARE = HERE.parent.parent
MKIMAGE = FIRMWARE / "tools" / "mkimage.py"

# Test name -> (test program, firmware sources linked to it, extra compiler options).
# A test program that includes a firmware .c file directly (to reach its
# static functions) does not list that file here.
TESTS = {
    "measurement": ("test_measurement.c", [], []),
    "measurement_service": ("test_measurement_service.c", ["services/measurement_log/measurement_store.c"], []),
    "log_flash": ("test_log_flash.c", [], []),
    "sha":   ("test_sha.c",   ["services/auth/sha256.c"], []),
    "conv":  ("test_conv.c",  ["drivers/mpq4242/mpq4242_pdo.c", "drivers/pac1720/pac1720_conv.c",
                               "bsp/bsp_can_timing.c", "services/fault_recovery/fault_recovery.c"], []),
    "nvm":   ("test_nvm.c",   ["services/settings/settings.c", "drivers/mpq4242/mpq4242_pdo.c", "services/settings/nvm_store.c",
                               "services/calibration/calibration.c", "services/identity/identity.c",
                               "services/auth/auth.c", "services/auth/sha256.c"], []),
    "fw":    ("test_fw.c",    ["services/fw_update/fw_update.c", "services/fw_update/fw_store.c",
                               "services/fw_update/fw_install.c", "services/fw_update/fw_boot.c"], ["-include", str(HERE / "hostmem.h")]),
    "can":   ("test_can.c",   ["services/param/param.c"], []),
    "canfw": ("test_canfw.c", ["services/param/param.c"], []),
    "snmp":  ("test_snmp.c",  ["services/param/param.c"], []),
    "http":  ("test_http.c",  ["services/param/param.c", "services/auth/auth.c", "services/auth/sha256.c",
                               "services/settings/nvm_store.c", "services/measurement_log/measurement_store.c"], []),
}


def include_options() -> list:
    """!
    @brief  Build the include path of the test programs: the stubs first, so
            that their FreeRTOS and LwIP headers are found, then the firmware
            folder and every folder below it that holds headers. The test
            folder and its other subfolders are left out.
    @param  None
    @return List of compiler options, "-I" followed by a folder, in search order.
    """
    options = ["-I", str(HERE / "stubs"), "-I", str(FIRMWARE)]
    for folder in sorted({p.parent for p in FIRMWARE.rglob("*.h")}):
        if HERE not in folder.parents and folder != HERE and folder != FIRMWARE:
            options += ["-I", str(folder)]
    return options


def make_firmware_files(work: Path) -> list:
    """!
    @brief  Create the input files of the firmware update test: a firmware
            binary of 300000 random bytes that starts with a plausible stack
            pointer and reset vector, its update image and an image of the
            same binary for another product. The images are built with
            tools/mkimage.py.
    @param  work  Folder that receives the files.
    @return Command line arguments of the test program: update image, firmware
            binary, image for another product, and the name of the file into
            which the test program writes the content of the rollback slot.
    """
    load_address = 0x08008000
    binary = bytearray(os.urandom(300000))
    struct.pack_into("<II", binary, 0, 0x20040000, load_address + 0x401)
    raw = work / "running.bin"
    raw.write_bytes(binary)
    good = work / "good.img"
    wrong = work / "wrong.img"
    subprocess.run([sys.executable, str(MKIMAGE), str(raw), "-o", str(good)], check=True, stdout=subprocess.DEVNULL)
    subprocess.run([sys.executable, str(MKIMAGE), str(raw), "-o", str(wrong), "--product", "OtherDevice"],
                   check=True, stdout=subprocess.DEVNULL)
    return [str(good), str(raw), str(wrong), str(work / "rollback_slot.img")]


def run_test(name: str, compiler: str, work: Path, verbose: bool) -> bool:
    """!
    @brief  Compile and run one test and print its result line. The "snmp"
            test program is driven by snmp_client.py, the "fw" test gets the
            files of make_firmware_files() and the "http" test two Base64
            credentials. After the "fw" test the image that the device code
            wrote into the rollback slot is checked with mkimage.py --info,
            which counts as one more check. The lines of failed checks are
            printed below the result line, with verbose all lines.
    @param  name      Key of the test in TESTS.
    @param  compiler  C compiler to call.
    @param  work      Folder for the executable and the files of the test.
    @param  verbose   True prints every output line of the test program.
    @return True when the test compiled and passed.
    """
    program, sources, extra = TESTS[name]
    exe = work / (f"test_{name}.exe" if os.name == "nt" else f"test_{name}")
    command = [compiler, "-std=c11", "-w", "-O1", "-D_CRT_SECURE_NO_WARNINGS"]
    if os.name == "nt":
        command.append("-Dstrtok_r=strtok_s")
    command += extra + include_options() + [str(HERE / program)] + [str(FIRMWARE / s) for s in sources]
    command += ["-o", str(exe)]
    built = subprocess.run(command, capture_output=True, text=True)
    if built.returncode != 0:
        print(f"[{name}] does not compile:\n{built.stdout}{built.stderr}")
        return False

    if name == "snmp":
        run = [sys.executable, str(HERE / "snmp_client.py"), str(exe)]
    elif name == "fw":
        run = [str(exe)] + make_firmware_files(work)
    elif name == "http":
        run = [str(exe), base64.b64encode(b"prometheus:long password1").decode(),
               base64.b64encode(b"prometheus:long password2").decode()]
    else:
        run = [str(exe)]
    result = subprocess.run(run, capture_output=True, text=True)
    lines = result.stdout.splitlines()
    passed = sum(1 for line in lines if line.startswith("PASS"))
    failed = [line for line in lines if line.startswith("FAIL")]
    ok = (result.returncode == 0) and not failed and passed > 0

    if ok and name == "fw":
        # The copy of the running firmware that the device code wrote into the
        # rollback slot must be accepted by the image tool as well.
        check = subprocess.run([sys.executable, str(MKIMAGE), "--info", str(work / "rollback_slot.img")],
                               capture_output=True, text=True)
        if check.returncode == 0:
            passed += 1
        else:
            ok = False
            failed.append("FAIL image written by the device is accepted by mkimage.py\n" + check.stdout + check.stderr)

    print(f"[{name:5s}] {'ok    ' if ok else 'FAILED'} {passed} checks passed, {len(failed)} failed")
    if verbose or not ok:
        for line in (lines if verbose else failed):
            print("    " + line)
        if result.returncode != 0 and not failed:
            print(f"    exit code {result.returncode}\n{result.stderr}")
    return ok


def main() -> int:
    """!
    @brief  Entry point: read the command line, select the compiler, run the
            tests in a temporary folder and print the summary line.
    @param  None
    @return Process exit code: 0 when every test passed, 1 when a test failed,
            2 when no compiler was found or a test name is unknown.
    """
    parser = argparse.ArgumentParser(description="Run the PC-side tests of the PDNode-Mini firmware.")
    parser.add_argument("tests", nargs="*", help=f"tests to run (default: all of {', '.join(TESTS)})")
    parser.add_argument("--cc", help="C compiler (default: clang, then gcc)")
    parser.add_argument("-v", "--verbose", action="store_true", help="print every check")
    args = parser.parse_args()

    compiler = args.cc or shutil.which("clang") or shutil.which("gcc")
    if not compiler:
        print("No C compiler found (clang or gcc); pass one with --cc.")
        return 2
    names = args.tests or list(TESTS)
    unknown = [n for n in names if n not in TESTS]
    if unknown:
        print(f"Unknown test: {', '.join(unknown)}")
        return 2

    with tempfile.TemporaryDirectory(prefix="pdnm_tests_") as folder:
        results = [run_test(name, compiler, Path(folder), args.verbose) for name in names]
    print("All tests passed." if all(results) else "There are failing tests.")
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
