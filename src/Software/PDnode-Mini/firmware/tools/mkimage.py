#!/usr/bin/env python3
"""!
@file    mkimage.py
@brief   Create or inspect a PDNode-Mini firmware update image.

An update image is the file that is copied to a USB memory stick or uploaded
through the web interface. It consists of a 64-byte header followed by the
firmware binary; the layout is defined in services/fw_update/fw_store.h:

    offset  size  field           content
         0     4  magic           "PDNM" (0x4D4E4450)
         4     4  header_version  1
         8     4  image_size      bytes after the header, multiple of 16
        12     4  image_crc       CRC-32/MPEG-2 of the image
        16     4  fw_version      0x00MMmmpp
        20     4  load_address    start of the application partition
        24    16  product         product name, zero padded
        40    20  reserved        0
        60     4  header_crc      CRC-32/MPEG-2 of bytes 0..59
        64     n  image           firmware binary, padded with 0xFF

All fields are little endian. Product name, version, load address, size limit
and the default file name are read from firmware/CONFIG.h, so the tool and the
firmware cannot drift apart; each of them can be overridden on the command
line.

The default file name is CFG_FWUP_USB_FILE_NAME with the '*' replaced by the
version digits, for example PDNMINI_Firmware_v100.bin for version 1.0.0.

Usage:
    python mkimage.py <firmware.bin> [-o <image file>]
    python mkimage.py --info <image file>

Exit code 0 on success. With --info the exit code is 1 when the image is not
valid.

Only the Python standard library is used.
"""

import argparse
import re
import struct
import sys
from pathlib import Path

MAGIC = 0x4D4E4450
HEADER_VERSION = 1
HEADER_SIZE = 64
PRODUCT_SIZE = 16
PROGRAM_UNIT = 16
HEADER_FORMAT = "<6I16s5I"  # everything in front of header_crc (60 bytes)

DEFAULT_CONFIG = Path(__file__).resolve().parent.parent / "CONFIG.h"


def crc32_mpeg2(data: bytes, crc: int = 0xFFFFFFFF) -> int:
    """!
    @brief  Calculate CRC-32/MPEG-2 bit by bit: polynomial 0x04C11DB7, start
            value 0xFFFFFFFF, no bit reversal, no final XOR. This is what the
            STM32 CRC unit calculates in the configuration generated for this
            project.
    @param  data  Data to process.
    @param  crc   Start value, or the result of a previous call to continue
                  a calculation.
    @return CRC value.
    """
    for byte in data:
        crc ^= byte << 24
        for _ in range(8):
            crc = ((crc << 1) ^ 0x04C11DB7) if (crc & 0x80000000) else (crc << 1)
            crc &= 0xFFFFFFFF
    return crc


def _make_table() -> list:
    """!
    @brief  Build the lookup table of crc32_mpeg2_fast(): entry n is the CRC
            register after the byte n was processed from the start value 0.
    @param  None
    @return List of 256 values.
    """
    table = []
    for index in range(256):
        table.append(crc32_mpeg2(bytes([index]), 0))
    return table


_TABLE = _make_table()


def crc32_mpeg2_fast(data: bytes, crc: int = 0xFFFFFFFF) -> int:
    """!
    @brief  Calculate CRC-32/MPEG-2 byte by byte with the lookup table. Gives
            the same result as crc32_mpeg2().
    @param  data  Data to process.
    @param  crc   Start value, or the result of a previous call to continue
                  a calculation.
    @return CRC value.
    """
    for byte in data:
        crc = ((crc << 8) & 0xFFFFFFFF) ^ _TABLE[(crc >> 24) ^ byte]
    return crc


def read_config(path: Path, partition: str) -> dict:
    """!
    @brief  Read the values the image depends on from CONFIG.h. The script
            ends with an error message when a definition is missing.
    @param  path       CONFIG.h of the firmware.
    @param  partition  "app" or "test": partition the binary is linked for.
    @return Dictionary: "product" product name, "version" tuple (major, minor,
            patch), "load_address" start of the partition, "max_size" size
            of the partition without the image header at its end, "file_name"
            name pattern of the image file, with '*' in place of the version
            digits.
    """
    text = path.read_text(encoding="utf-8", errors="replace")

    def macro(name: str) -> str:
        """!
        @brief  Find a #define in the text of CONFIG.h.
        @param  name  Name of the macro.
        @return Value as written in the file: a quoted string or the first
                word behind the name.
        """
        match = re.search(r"^[ \t]*#define[ \t]+" + name + r"[ \t]+(\"[^\"]*\"|\S+)", text, re.MULTILINE)
        if match is None:
            raise SystemExit(f"error: {name} not found in {path}")
        return match.group(1)

    def number(name: str) -> int:
        """!
        @brief  Read a macro that is an integer constant.
        @param  name  Name of the macro.
        @return Value; the suffixes U and L are ignored.
        """
        return int(macro(name).rstrip("uUlL"), 0)

    def string(name: str) -> str:
        """!
        @brief  Read a macro that is a string literal.
        @param  name  Name of the macro.
        @return Text without the quotation marks.
        """
        return macro(name).strip('"')

    return {
        "product": string("CFG_DEVICE_NAME"),
        "version": (number("CFG_FW_VERSION_MAJOR"), number("CFG_FW_VERSION_MINOR"), number("CFG_FW_VERSION_PATCH")),
        "load_address": number("CFG_MCU_FLASH_BASE") + number(f"CFG_PART_{partition.upper()}_OFFSET"),
        "max_size": number(f"CFG_PART_{partition.upper()}_SIZE") - number("CFG_PART_DESCRIPTOR_BYTES"),
        "file_name": string("CFG_FWUP_USB_FILE_NAME"),
    }


def parse_version(text: str) -> tuple:
    """!
    @brief  Convert the argument of --fw-version into a version tuple.
    @param  text  Version as "major.minor.patch", every part 0..255.
    @return Tuple (major, minor, patch). Any other text raises
            argparse.ArgumentTypeError.
    """
    parts = text.split(".")
    if len(parts) != 3 or not all(part.isdigit() and int(part) <= 255 for part in parts):
        raise argparse.ArgumentTypeError("version must be major.minor.patch with values 0..255")
    return tuple(int(part) for part in parts)


def build_image(binary: bytes, product: str, version: tuple, load_address: int, max_size: int) -> bytes:
    """!
    @brief  Build an update image: the binary is padded with 0xFF to a
            multiple of 16 bytes and the 64-byte header is put in front of it.
            The script ends with an error message when the binary is empty,
            does not fit into the partition, does not start with a vector
            table for the load address, or when the product name is too long.
    @param  binary        Firmware binary.
    @param  product       Product name, at most 15 ASCII characters.
    @param  version       Tuple (major, minor, patch).
    @param  load_address  Address of the first byte of the binary in the MCU
                          flash.
    @param  max_size      Largest image size in bytes, without the header.
    @return Header followed by the padded binary.
    """
    if len(binary) == 0:
        raise SystemExit("error: the firmware binary is empty")
    if len(product.encode("ascii")) >= PRODUCT_SIZE:
        raise SystemExit(f"error: product name longer than {PRODUCT_SIZE - 1} characters")

    # The MCU flash is programmed in units of 16 bytes.
    padding = (-len(binary)) % PROGRAM_UNIT
    image = binary + b"\xFF" * padding
    if len(image) > max_size:
        raise SystemExit(f"error: firmware is {len(image)} bytes, the limit is {max_size} bytes (partition without the image header)")

    # A firmware binary starts with the vector table: initial stack pointer in
    # RAM, reset vector inside the image with the Thumb bit set.
    stack, reset = struct.unpack_from("<II", image, 0)
    if (stack >> 24) != 0x20 or not (load_address <= (reset & ~1) < load_address + len(image)) or (reset & 1) == 0:
        raise SystemExit(
            f"error: this does not look like a firmware binary linked for 0x{load_address:08X} "
            f"(stack pointer 0x{stack:08X}, reset vector 0x{reset:08X})"
        )

    fw_version = (version[0] << 16) | (version[1] << 8) | version[2]
    header = struct.pack(
        HEADER_FORMAT,
        MAGIC,
        HEADER_VERSION,
        len(image),
        crc32_mpeg2_fast(image),
        fw_version,
        load_address,
        product.encode("ascii"),
        0, 0, 0, 0, 0,
    )
    header += struct.pack("<I", crc32_mpeg2_fast(header))
    assert len(header) == HEADER_SIZE
    return header + image


def describe_image(data: bytes) -> int:
    """!
    @brief  Print the header fields of an image and check the image: magic
            number, header version, header CRC, size and image CRC.
    @param  data  Content of the image file.
    @return 0 when header and image are valid, otherwise 1.
    """
    if len(data) < HEADER_SIZE:
        print("error: file shorter than the header")
        return 1
    fields = struct.unpack_from(HEADER_FORMAT, data, 0)
    magic, header_version, image_size, image_crc, fw_version, load_address, product = fields[:7]
    (header_crc,) = struct.unpack_from("<I", data, HEADER_SIZE - 4)
    header_ok = (magic == MAGIC) and (header_version == HEADER_VERSION) and \
                (crc32_mpeg2_fast(data[:HEADER_SIZE - 4]) == header_crc)
    body = data[HEADER_SIZE:]
    image_ok = header_ok and (len(body) == image_size) and (image_size % PROGRAM_UNIT == 0) and \
               (crc32_mpeg2_fast(body) == image_crc)

    print(f"product        {product.rstrip(bytes(1)).decode('ascii', errors='replace')}")
    print(f"version        {(fw_version >> 16) & 0xFF}.{(fw_version >> 8) & 0xFF}.{fw_version & 0xFF}")
    print(f"load address   0x{load_address:08X}")
    print(f"image size     {image_size} bytes (file holds {len(body)})")
    print(f"image CRC      0x{image_crc:08X}")
    print(f"header         {'valid' if header_ok else 'INVALID'}")
    print(f"image          {'valid' if image_ok else 'INVALID'}")
    return 0 if image_ok else 1


def main() -> int:
    """!
    @brief  Entry point: read the command line and either create an image
            from a firmware binary or, with --info, show and check an
            existing image.
    @param  None
    @return Process exit code: 0 on success, 1 when --info finds an invalid
            image.
    """
    parser = argparse.ArgumentParser(description="Create or inspect a PDNode-Mini firmware update image.")
    parser.add_argument("input", type=Path, help="firmware binary (.bin), or an image with --info")
    parser.add_argument("-o", "--output", type=Path, help="image file (default: name after CONFIG.h, next to the input)")
    parser.add_argument("--config", type=Path, default=DEFAULT_CONFIG, help="CONFIG.h to read the defaults from")
    parser.add_argument("--fw-version", type=parse_version, help="major.minor.patch (default: CONFIG.h)")
    parser.add_argument("--product", help="product name (default: CONFIG.h)")
    parser.add_argument("--info", action="store_true", help="show and check an existing image")
    parser.add_argument("--partition", choices=("app", "test"), default="app",
                        help="partition the binary is linked for (default: app)")
    parser.add_argument("--descriptor", type=Path,
                        help="also write the image header alone into this file (for the ELF section .pdnm_descriptor)")
    parser.add_argument("-q", "--quiet", action="store_true", help="print nothing on success (used by the build)")
    args = parser.parse_args()

    # The check value of CRC-32/MPEG-2 guards against a broken implementation.
    if crc32_mpeg2(b"123456789") != 0x0376E6E7 or crc32_mpeg2_fast(b"123456789") != 0x0376E6E7:
        raise SystemExit("error: CRC self-test failed")

    data = args.input.read_bytes()
    if args.info:
        return describe_image(data)

    config = read_config(args.config, args.partition)
    version = args.fw_version or config["version"]
    product = args.product or config["product"]
    image = build_image(data, product, version, config["load_address"], config["max_size"])

    digits = f"{version[0]}{version[1]}{version[2]}"
    output = args.output or args.input.with_name(config["file_name"].replace("*", digits))
    output.write_bytes(image)
    if args.descriptor:
        args.descriptor.write_bytes(image[:HEADER_SIZE])
    if not args.quiet:
        print(f"{output}: {product} {version[0]}.{version[1]}.{version[2]}, "
              f"{len(image) - HEADER_SIZE} bytes + {HEADER_SIZE}-byte header, "
              f"{100 * (len(image) - HEADER_SIZE) // config['max_size']} % of the {args.partition} partition")
    return 0


if __name__ == "__main__":
    sys.exit(main())
