"""Read the bring-up report and verify a fresh command/reply over USB CDC."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import time

import serial
from serial.tools import list_ports


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--serial", required=True, help="USB serial number of the target board")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    result = {"started_utc": datetime.now(timezone.utc).isoformat(), "status": "ERROR"}
    captured = bytearray()
    try:
        ports = [p for p in list_ports.comports()
                 if p.vid == 0x0483 and p.pid == 0x5740 and p.serial_number == args.serial]
        if len(ports) != 1:
            raise RuntimeError(f"Expected exactly one target CDC port; found {len(ports)}")
        result.update(port=ports[0].device, usb_serial=args.serial)
        with serial.Serial(ports[0].device, 115200, timeout=0.1) as link:
            deadline = time.monotonic() + 20
            while time.monotonic() < deadline:
                captured.extend(link.read(4096))
                if b"Press 'r' to re-run." in captured:
                    break
            if b"PDnode-Mini Bring-Up Test" not in captured or b"Press 'r' to re-run." not in captured:
                raise TimeoutError("Complete bring-up report not received on DTR assertion")
            # Discard earlier data before issuing the new request.
            link.reset_input_buffer()
            link.write(b"e")
            link.flush()
            reply = bytearray()
            deadline = time.monotonic() + 5
            while time.monotonic() < deadline:
                reply.extend(link.read(128))
                if b"CDC_ECHO_OK\r\n" in reply:
                    break
            captured.extend(reply)
            if b"CDC_ECHO_OK\r\n" not in reply:
                raise TimeoutError("Fresh CDC command response missing")
        result["status"] = "PASS"
        result["report_bytes"] = len(captured) - len(reply)
        result["reply"] = reply.decode("ascii", errors="replace")
    except Exception as exc:
        result["error"] = str(exc)
    finally:
        result["finished_utc"] = datetime.now(timezone.utc).isoformat()
        (args.output / "cdc-report.txt").write_bytes(captured)
        (args.output / "result.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(result, indent=2))
    return 0 if result["status"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
