#!/usr/bin/env python3
"""
@file    mergehex.py
@brief   Join Intel HEX files into one file.

The records of the input files are written one after the other. The end
record of every file and the start address records are left out; one end
record closes the output. The files must not overlap: an address that occurs
twice is reported as an error.

Usage: mergehex.py -o <output file> <input file> [<input file> ...]
"""

import argparse
import sys
from pathlib import Path


def read_records(path: Path) -> list:
    """
    @brief  Read the records of an Intel HEX file and check their checksums.
    @param  path  File to read.
    @return List of (type, absolute address, data) of the data records.
    """
    records = []
    upper = 0
    for number, line in enumerate(path.read_text(encoding="ascii").splitlines(), start=1):
        line = line.strip()
        if not line:
            continue
        if not line.startswith(":"):
            raise SystemExit(f"error: {path}, line {number}: not an Intel HEX record")
        raw = bytes.fromhex(line[1:])
        if len(raw) < 5 or raw[0] != len(raw) - 5 or sum(raw) & 0xFF:
            raise SystemExit(f"error: {path}, line {number}: wrong length or checksum")
        kind = raw[3]
        data = raw[4:-1]
        if kind == 0x00:
            records.append((upper + int.from_bytes(raw[1:3], "big"), data))
        elif kind == 0x04:
            upper = int.from_bytes(data, "big") << 16
        elif kind == 0x02:
            upper = int.from_bytes(data, "big") << 4
        elif kind in (0x01, 0x03, 0x05):
            continue
        else:
            raise SystemExit(f"error: {path}, line {number}: record type {kind} is not supported")
    return records


def record(kind: int, address: int, data: bytes) -> str:
    """
    @brief  Build one Intel HEX record.
    @param  kind     Record type.
    @param  address  16-bit address field.
    @param  data     Data bytes.
    @return Record as text without line end.
    """
    raw = bytes([len(data)]) + address.to_bytes(2, "big") + bytes([kind]) + data
    return ":" + (raw + bytes([(-sum(raw)) & 0xFF])).hex().upper()


def main() -> int:
    """
    @brief  Read the input files, check that they do not overlap and write
            the joined file.
    @param  None
    @return Exit code: 0 on success.
    """
    parser = argparse.ArgumentParser(description="Join Intel HEX files into one file.")
    parser.add_argument("-o", "--output", required=True, type=Path, help="output file")
    parser.add_argument("inputs", nargs="+", type=Path, help="input files")
    parser.add_argument("-q", "--quiet", action="store_true", help="print nothing on success (used by the build)")
    args = parser.parse_args()

    used = {}
    lines = []
    upper = None
    for path in args.inputs:
        for address, data in read_records(path):
            for offset in range(len(data)):
                if address + offset in used:
                    raise SystemExit(f"error: address 0x{address + offset:08X} is in {used[address + offset]} "
                                     f"and in {path}")
                used[address + offset] = path
            if (address >> 16) != upper:
                upper = address >> 16
                lines.append(record(0x04, 0, upper.to_bytes(2, "big")))
            lines.append(record(0x00, address & 0xFFFF, data))
    lines.append(record(0x01, 0, b""))
    args.output.write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")
    if not args.quiet:
        print(f"{args.output}: {len(used)} bytes from {len(args.inputs)} files")
    return 0


if __name__ == "__main__":
    sys.exit(main())
