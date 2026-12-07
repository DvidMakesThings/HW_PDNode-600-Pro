#!/usr/bin/env python3
"""!
@file    build.py
@brief   Build the PDNode-Mini firmware and program it into the device.

Commands:
    build              configure when needed and build
    clean-build        delete the build directory, configure and build
    flash              program the output of the last build
    clean-build-flash  clean build, then program

The firmware is programmed through SWD unless --via can is given.

    SWD  A HEX file is written into the MCU flash with pyOCD and the MCU is
         reset. SWD programming does not use the external flash.
         --image production (default) writes PDNMINI_Production_v<version>.hex:
         bootloader, application and test firmware. --image application,
         --image bootloader and --image test write one partition. After
         production and application the application partition is read back
         and compared with the binary of the build.
         Needs "pip install pyocd" and, once, the device support pack:
         "python -m pyocd pack install STM32C5A3VGT6". Any CMSIS-DAP probe
         that pyOCD lists can be used; the connection was checked with an
         Atmel-ICE (SAM port, SWD).
    CAN  The update image PDNMINI_Firmware_v<version>.bin is sent to the
         running firmware (docs/07-can-protocol.md, section 4), which stores
         and checks it, installs it and restarts. Needs "pip install
         python-can" and a CAN adapter supported by python-can. Without
         --can-interface and --can-channel the default configuration of
         python-can is used.

The build uses the CMake presets of the STM32CubeMX2 export
(PDnode-Mini_cmake/CMakePresets.json). cmake and ninja are taken from PATH.
arm-none-eabi-gcc is taken from the STM32Cube bundle directory
(CUBE_BUNDLE_PATH, otherwise %LOCALAPPDATA%/stm32cube/bundles) in the version
the preset names; when that is not installed, from PATH.

Only the release configuration is built. It keeps the debug information in
the ELF files, and the flash partitions are sized for it.

Version, file names, CAN identifiers and the flash addresses are read from
firmware/CONFIG.h.

Usage:
    python build.py build
    python build.py clean-build
    python build.py flash --probe <serial number>
    python build.py clean-build-flash
    python build.py flash --via can --can-interface pcan --can-channel PCAN_USBBUS1

Exit code 0 on success, 1 on failure.
"""

import argparse
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time
from pathlib import Path

FIRMWARE = Path(__file__).resolve().parent.parent
PROJECT = FIRMWARE.parent / "PDnode-Mini_cmake"
CONFIG = FIRMWARE / "CONFIG.h"
PRESETS = {"release": "release_GCC_STM32C5A3VGT6"}
GCC = "arm-none-eabi-gcc"

# CAN protocol, docs/07-can-protocol.md.
CMD_GET = 0x01
CMD_SET = 0x02
CMD_GET_TEXT = 0x03
CMD_FW_BEGIN = 0x10
CMD_FW_DATA = 0x11
CMD_FW_END = 0x12
CMD_FW_ABORT = 0x13
FW_DATA_CLASSIC = 5
FW_DATA_FD = 61
FW_RESULT_SEQUENCE = 11
FD_LENGTHS = (8, 12, 16, 20, 24, 32, 48, 64)
# Parameters (group, item), docs/parameter-reference.md.
PARAM_FW_VERSION = (1, 4)
PARAM_UPTIME = (1, 6)
PARAM_FW_STATE = (9, 1)
PARAM_FW_RESULT = (9, 3)
PARAM_FW_INSTALL = (9, 8)
# Texts of fw_result_t, services/fw_update/fw_store.h.
FW_RESULTS = (
    "ok", "busy", "invalid argument", "invalid image size", "external flash error", "invalid image header",
    "image checksum error", "installation request could not be stored", "MCU flash erase or program error",
    "MCU flash verification failed", "bootloader did not install the image", "not allowed in this state",
)
IMAGE_HEADER_SIZE = 64
IMAGE_VERSION_OFFSET = 16


class BuildError(Exception):
    """!
    @brief  Failure of a build or programming step; the text is shown to the
            user.
    """


def config_value(name: str) -> str:
    """!
    @brief  Read a #define from firmware/CONFIG.h.
    @param  name  Name of the macro.
    @return Value as written in the file: the content of a string literal,
            or the first word behind the name. BuildError when the macro is
            missing.
    """
    text = CONFIG.read_text(encoding="ascii")
    match = re.search(r"^[ \t]*#define[ \t]+" + name + r"[ \t]+(\"[^\"]*\"|\S+)", text, re.MULTILINE)
    if match is None:
        raise BuildError(f"{name} not found in {CONFIG}")
    return match.group(1).strip('"')


def config_number(name: str) -> int:
    """!
    @brief  Read a #define from firmware/CONFIG.h that is an integer constant.
    @param  name  Name of the macro.
    @return Value; the suffixes U and L are ignored.
    """
    return int(config_value(name).rstrip("uUlL"), 0)


def firmware_version() -> tuple:
    """!
    @brief  Read the firmware version from firmware/CONFIG.h.
    @param  None
    @return Tuple (major, minor, patch).
    """
    return tuple(config_number("CFG_FW_VERSION_" + part) for part in ("MAJOR", "MINOR", "PATCH"))


def output_base() -> str:
    """!
    @brief  Name of the output files without extension:
            CFG_FWUP_USB_FILE_NAME with the '*' replaced by the version
            digits, for example PDNMINI_Firmware_v100.
    @param  None
    @return File name without extension.
    """
    major, minor, patch = firmware_version()
    return Path(config_value("CFG_FWUP_USB_FILE_NAME").replace("*", f"{major}{minor}{patch}")).stem


def production_file() -> str:
    """!
    @brief  Name of the HEX file with bootloader, application and test
            firmware, for example PDNMINI_Production_v100.hex.
    @param  None
    @return File name.
    """
    major, minor, patch = firmware_version()
    return f"PDNMINI_Production_v{major}{minor}{patch}.hex"


def partition_base(image: str) -> str:
    """!
    @brief  Versioned artifact base name for a firmware partition.
    @param  image  application, bootloader or test.
    @return File name without extension.
    """
    if image == "application":
        return output_base()
    version = "".join(str(part) for part in firmware_version())
    role = {"bootloader": "Bootloader", "test": "TestFirmware"}[image]
    return f"PDNMINI_{role}_v{version}"


def build_dir(config: str) -> Path:
    """!
    @brief  Build directory of a configuration.
    @param  config  Build configuration, a key of PRESETS.
    @return PDnode-Mini_cmake/build/PDNMINI_v<version>_<configuration>.
    """
    version = "".join(str(part) for part in firmware_version())
    return PROJECT / "build" / f"PDNMINI_v{version}_{config}"


def toolchain_version(config: str) -> str:
    """!
    @brief  Version of the GNU toolchain a configuration is built with, taken
            from the name of the toolchain file in CMakePresets.json
            (GCC.<version>.cmake).
    @param  config  Build configuration, a key of PRESETS.
    @return Version, for example "14.3.1"; empty when the preset names no
            such file.
    """
    presets = json.loads((PROJECT / "CMakePresets.json").read_text(encoding="utf-8"))
    for preset in presets.get("configurePresets", []):
        if preset.get("name") == PRESETS[config]:
            name = preset.get("cacheVariables", {}).get("TOOLCHAIN_FILE", "")
            if name.startswith("GCC.") and name.endswith(".cmake"):
                return name[len("GCC."):-len(".cmake")]
    return ""


def tool_environment(config: str) -> dict:
    """!
    @brief  Environment for cmake. The toolchain of the STM32Cube bundle
            directory whose version the preset names is put in front of PATH;
            when it is not installed, the arm-none-eabi-gcc found in PATH is
            used. BuildError when cmake, ninja or the compiler is missing.
    @param  config  Build configuration, a key of PRESETS.
    @return Environment for subprocess.run().
    """
    env = dict(os.environ)
    for tool in ("cmake", "ninja"):
        if shutil.which(tool) is None:
            raise BuildError(f"{tool} not found in PATH")
    version = toolchain_version(config)
    bundles = os.environ.get("CUBE_BUNDLE_PATH")
    if bundles is None and "LOCALAPPDATA" in os.environ:
        bundles = str(Path(os.environ["LOCALAPPDATA"]) / "stm32cube" / "bundles")
    found = sorted(Path(bundles).glob(f"gnu-tools-for-stm32/{version}*/bin")) if bundles and version else []
    found = [path for path in found if shutil.which(GCC, path=str(path)) is not None]
    if found:
        env["PATH"] = str(found[-1]) + os.pathsep + env["PATH"]
    compiler = shutil.which(GCC, path=env["PATH"])
    if compiler is None:
        raise BuildError(f"{GCC} not found in the STM32Cube bundle directory or in PATH")
    print(f"compiler: {compiler}")
    return env


def run(arguments: list, env: dict) -> None:
    """!
    @brief  Run a command in the project directory and show its output.
            BuildError when it ends with an error.
    @param  arguments  Program and arguments.
    @param  env        Environment of the process.
    @return None
    """
    print("> " + " ".join(str(argument) for argument in arguments), flush=True)
    if subprocess.run(arguments, cwd=PROJECT, env=env, check=False).returncode != 0:
        raise BuildError(f"{arguments[0]} failed")


def build(config: str, clean: bool) -> None:
    """!
    @brief  Build the firmware. The build directory is configured when it
            does not exist yet; with clean it is deleted first.
    @param  config  Build configuration, a key of PRESETS.
    @param  clean   True for a clean build.
    @return None
    """
    env = tool_environment(config)
    directory = build_dir(config)
    if clean and directory.is_dir():
        if directory.resolve().parent != (PROJECT / "build").resolve():
            raise BuildError(f"refusing to clean outside the project build directory: {directory}")
        print(f"deleting {directory}")
        shutil.rmtree(directory)
    if not (directory / "build.ninja").is_file():
        run(["cmake", "--preset", PRESETS[config], "-B", str(directory)], env)
    run(["cmake", "--build", str(directory)], env)
    base = output_base()
    for name in (base + ".hex", base + ".bin", production_file(),
                 partition_base("bootloader") + ".hex", partition_base("test") + ".hex"):
        path = directory / name
        if not path.is_file():
            raise BuildError(f"{path} was not created")
        print(f"{path}  {path.stat().st_size} bytes")


def output_file(config: str, name: str) -> Path:
    """!
    @brief  Path of a file of the last build. BuildError when it is missing.
    @param  config  Build configuration, a key of PRESETS.
    @param  name    File name in the build directory.
    @return Path of the file.
    """
    path = build_dir(config) / name
    if not path.is_file():
        raise BuildError(f"{path} not found; build the firmware first")
    return path


def swd_session(args: argparse.Namespace, connect_helper):
    """!
    @brief  Open a pyOCD session with the debug probe. BuildError when no
            probe is found or more than one is connected and none selected.
    @param  args            Command line: probe, target, frequency, connect.
    @param  connect_helper  pyocd.core.helpers.ConnectHelper.
    @return pyOCD session, to be used in a with statement.
    """
    probes = connect_helper.get_all_connected_probes(blocking=False)
    if not args.probe and len(probes) != 1:
        raise BuildError(f"found {len(probes)} debug probes; select one with --probe")
    session = connect_helper.session_with_chosen_probe(
        unique_id=args.probe or probes[0].unique_id, blocking=False, return_first=False,
        target_override=args.target, frequency=args.frequency, connect_mode=args.connect,
        options={"dap_protocol": "swd", "resume_on_disconnect": True})
    if session is None:
        raise BuildError("debug probe not found")
    return session


def flash_swd(args: argparse.Namespace) -> None:
    """!
    @brief  Program a HEX file into the MCU flash through SWD, compare the
            application partition with the raw binary of the same build and
            reset the MCU.
    @param  args  Command line: config, image, probe, target, frequency,
                  connect.
    @return None
    """
    try:
        from pyocd.core.helpers import ConnectHelper
        from pyocd.flash.file_programmer import FileProgrammer
    except ImportError as error:
        raise BuildError("pyOCD is not installed: pip install pyocd, then "
                         "python -m pyocd pack install STM32C5A3VGT6") from error

    if args.image == "production":
        name = production_file()
    else:
        name = partition_base(args.image) + ".hex"
    hex_file = output_file(args.config, name)
    raw_name = output_base() + "_raw.bin"
    binary = (output_file(args.config, raw_name).read_bytes()
              if args.image in ("production", "application") else None)
    base = config_number("CFG_MCU_FLASH_BASE") + config_number("CFG_PART_APP_OFFSET")

    with swd_session(args, ConnectHelper) as session:
        target = session.target
        # Clear application interrupts before running the flash algorithm in
        # RAM. Attaching to a running HAL time base can otherwise interrupt
        # FLM Init and leave it in the application's HardFault handler.
        target.reset_and_halt()
        print(f"programming {hex_file}")
        FileProgrammer(session, chip_erase="sector", smart_flash=True).program(str(hex_file))
        if args.image in ("production", "application"):
            target.halt()
            for offset in range(0, len(binary), 4096):
                expected = binary[offset:offset + 4096]
                if bytes(target.read_memory_block8(base + offset, len(expected))) != expected:
                    raise BuildError(f"flash differs from {raw_name} at 0x{base + offset:08X}")
            print(f"verified {len(binary)} bytes")
        target.reset()


def pad_frame(data: bytes, fd: bool) -> bytes:
    """!
    @brief  Fill a request with zero bytes to a length a frame can have.
    @param  data  Request.
    @param  fd    True for a CAN FD frame.
    @return Request of 8 bytes at most in a Classic frame, of the next CAN FD
            length otherwise.
    """
    if not fd or len(data) <= 8:
        return data
    return data.ljust(next(length for length in FD_LENGTHS if length >= len(data)), bytes(1))


class CanLink:
    """!
    @brief  Request and response exchange with one PDNode-Mini on a CAN bus.
    """

    def __init__(self, bus, node: int, fd: bool):
        """!
        @brief  Store the bus and calculate the identifiers of the node.
        @param  bus   python-can bus.
        @param  node  Node address 1..127 of the device.
        @param  fd    True to send CAN FD frames with bit-rate switching.
        @return None
        """
        self.bus = bus
        self.fd = fd
        self.request_id = config_number("CFG_CAN_ID_REQUEST_BASE") + node
        self.response_id = config_number("CFG_CAN_ID_RESPONSE_BASE") + node

    def request(self, data: bytes, timeout: float):
        """!
        @brief  Send a request and wait for its response.
        @param  data     Request, first byte = command.
        @param  timeout  Longest wait in seconds.
        @return Data of the response, or None when none arrived in time.
        """
        import can

        self.bus.send(can.Message(arbitration_id=self.request_id, data=pad_frame(data, self.fd),
                                  is_extended_id=False, is_fd=self.fd, bitrate_switch=self.fd))
        deadline = time.monotonic() + timeout
        while True:
            remaining = deadline - time.monotonic()
            reply = self.bus.recv(remaining) if remaining > 0 else None
            if reply is None:
                return None
            if (reply.arbitration_id == self.response_id and not reply.is_extended_id and
                    len(reply.data) >= 4 and reply.data[0] == (data[0] | 0x80)):
                return bytes(reply.data)

    def get(self, param: tuple):
        """!
        @brief  Read a numeric parameter.
        @param  param  (group, item).
        @return Value, or None when the device did not answer or the value is
                not available.
        """
        reply = self.request(bytes((CMD_GET, param[0], param[1], 0)), 0.5)
        if reply is None or reply[1] != 0 or len(reply) < 8:
            return None
        return struct.unpack_from("<I", reply, 4)[0]

    def get_text(self, param: tuple):
        """!
        @brief  Read a text parameter piece by piece.
        @param  param  (group, item).
        @return Text, or None when the device did not answer.
        """
        text = b""
        while True:
            reply = self.request(bytes((CMD_GET_TEXT, param[0], param[1], 0, len(text))), 0.5)
            if reply is None or reply[1] != 0:
                return None
            piece = reply[4:].split(bytes(1))[0]
            text += piece
            # A piece that does not fill its frame ends the text.
            if len(piece) < (60 if len(reply) > 8 else 4):
                return text.decode("ascii", errors="replace")

    def firmware_command(self, data: bytes, timeout: float = 5.0) -> tuple:
        """!
        @brief  Send a firmware transfer command; it is repeated twice when
                no response arrives. BuildError when the device stays silent.
        @param  data     Request.
        @param  timeout  Longest wait for one response in seconds.
        @return Tuple (result code, expected sequence number, bytes accepted).
        """
        for _ in range(3):
            reply = self.request(data, timeout)
            if reply is not None and len(reply) >= 8:
                return reply[1], reply[2], struct.unpack_from("<I", reply, 4)[0]
        raise BuildError("no response from the device on the CAN bus")


def result_text(code: int) -> str:
    """!
    @brief  Text of a firmware result code.
    @param  code  Result code of the device.
    @return Text with the number.
    """
    return f"{FW_RESULTS[code] if code < len(FW_RESULTS) else 'unknown'} (result {code})"


def can_transfer(link: CanLink, image: bytes) -> None:
    """!
    @brief  Send an update image into the download slot of the device and
            have it checked there. BuildError when the device rejects it.
    @param  link   Connection to the device.
    @param  image  Content of the update image file.
    @return None
    """
    step = FW_DATA_FD if link.fd else FW_DATA_CLASSIC
    result, _, _ = link.firmware_command(bytes((CMD_FW_BEGIN, 0, 0, 0)) + struct.pack("<I", len(image)))
    if result != 0:
        raise BuildError("transfer not started: " + result_text(result))

    offset = 0
    sequence = 0
    shown = -1
    repeats = 0
    while offset < len(image):
        chunk = image[offset:offset + step]
        result, expected, accepted = link.firmware_command(bytes((CMD_FW_DATA, sequence, len(chunk))) + chunk)
        following = (sequence + 1) & 0xFF
        if result == 0 or (result == FW_RESULT_SEQUENCE and expected == following and accepted == offset + len(chunk)):
            # Accepted now, or accepted before and only the response was lost.
            offset += len(chunk)
            sequence = following
            repeats = 0
        elif result == FW_RESULT_SEQUENCE and expected == sequence and repeats < 3:
            repeats += 1
        else:
            link.request(bytes((CMD_FW_ABORT, 0, 0, 0)), 1.0)
            raise BuildError(f"transfer failed at byte {offset}: " + result_text(result))
        percent = 100 * offset // len(image)
        if percent // 5 != shown:
            shown = percent // 5
            print(f"\rsent {percent:3d} %", end="", flush=True)
    print()

    result, _, _ = link.firmware_command(bytes((CMD_FW_END, 0, 0, 0)), 30.0)
    if result != 0:
        raise BuildError("image rejected: " + result_text(result))
    print("image stored and checked")


def can_install(link: CanLink, version: str) -> None:
    """!
    @brief  Install the image of the download slot and wait until the device
            has restarted with the new firmware. BuildError when the
            installation fails or the device reports another version.
    @param  link     Connection to the device.
    @param  version  Version of the image as "major.minor.patch".
    @return None
    """
    before = link.get(PARAM_UPTIME)
    started = time.monotonic()
    # Download slot 0: fw.install takes the slot number + 1.
    reply = link.request(bytes((CMD_SET, PARAM_FW_INSTALL[0], PARAM_FW_INSTALL[1], 0)) + struct.pack("<I", 1), 2.0)
    if reply is None or reply[1] != 0:
        raise BuildError("installation not accepted" if reply else "no response from the device on the CAN bus")
    print("installing", end="", flush=True)

    while time.monotonic() - started < 180.0:
        time.sleep(1.0)
        print(".", end="", flush=True)
        uptime = link.get(PARAM_UPTIME)
        if uptime is None:
            continue
        if before is None or uptime + 5 < before + (time.monotonic() - started):
            print()
            running = link.get_text(PARAM_FW_VERSION)
            if running != version:
                raise BuildError(f"the device runs firmware {running}, expected {version}")
            print(f"device restarted with firmware {running}")
            return
        result = link.get(PARAM_FW_RESULT)
        if link.get(PARAM_FW_STATE) == 0 and result not in (None, 0):
            print()
            raise BuildError("installation failed: " + result_text(result))
    print()
    raise BuildError("the device did not restart within 180 s")


def flash_can(args: argparse.Namespace) -> None:
    """!
    @brief  Send the update image to the device over CAN and install it.
    @param  args  Command line: config, can_interface, can_channel,
                  can_bitrate, can_data_bitrate, can_fd, can_node, no_install.
    @return None
    """
    try:
        import can
    except ImportError as error:
        raise BuildError("python-can is not installed: pip install python-can") from error

    image_file = output_file(args.config, output_base() + ".bin")
    image = image_file.read_bytes()
    if len(image) <= IMAGE_HEADER_SIZE:
        raise BuildError(f"{image_file} is not an update image")
    packed = struct.unpack_from("<I", image, IMAGE_VERSION_OFFSET)[0]
    version = f"{(packed >> 16) & 0xFF}.{(packed >> 8) & 0xFF}.{packed & 0xFF}"
    node = args.can_node if args.can_node is not None else config_number("CFG_CAN_NODE_ID_DEFAULT")

    options = {"bitrate": args.can_bitrate}
    if args.can_interface:
        options["interface"] = args.can_interface
    if args.can_channel:
        options["channel"] = args.can_channel
    if args.can_fd:
        options["fd"] = True
        options["data_bitrate"] = args.can_data_bitrate
    print(f"sending {image_file} (firmware {version}, {len(image)} bytes) to node {node}")
    with can.Bus(**options) as bus:
        link = CanLink(bus, node, args.can_fd)
        can_transfer(link, image)
        if not args.no_install:
            can_install(link, version)


def main() -> int:
    """!
    @brief  Entry point: read the command line and run the command.
    @param  None
    @return Process exit code: 0 on success, 1 on failure.
    """
    parser = argparse.ArgumentParser(description="Build the PDNode-Mini firmware and program it into the device.")
    parser.add_argument("command", choices=("build", "clean-build", "flash", "clean-build-flash"))
    parser.add_argument("--config", choices=tuple(PRESETS), default="release", help="build configuration")
    parser.add_argument("--image", choices=("production", "application", "bootloader", "test"),
                        default="production", help="SWD: all three partitions, or one of them")
    parser.add_argument("--via", choices=("swd", "can"), default="swd", help="programming interface")
    swd = parser.add_argument_group("SWD")
    swd.add_argument("--probe", help="unique ID of the debug probe (needed when more than one is connected)")
    swd.add_argument("--target", default="stm32c5a3vgt6", help="pyOCD target name")
    swd.add_argument("--frequency", type=int, default=1000000, help="SWD clock in Hz")
    swd.add_argument("--connect", choices=("halt", "under-reset", "attach"), default="halt", help="connect mode")
    bus = parser.add_argument_group("CAN")
    bus.add_argument("--can-interface", help="python-can interface, for example pcan, kvaser, slcan, socketcan")
    bus.add_argument("--can-channel", help="channel of the interface")
    bus.add_argument("--can-bitrate", type=int, default=500000, help="nominal bit rate in bit/s")
    bus.add_argument("--can-fd", action="store_true", help="send CAN FD frames with bit-rate switching")
    bus.add_argument("--can-data-bitrate", type=int, default=2000000, help="data bit rate in bit/s with --can-fd")
    bus.add_argument("--can-node", type=int, help="node address of the device (default: CFG_CAN_NODE_ID_DEFAULT)")
    bus.add_argument("--no-install", action="store_true", help="only store the image in the download slot")
    args = parser.parse_args()

    try:
        if args.command in ("build", "clean-build", "clean-build-flash"):
            build(args.config, args.command != "build")
        if args.command in ("flash", "clean-build-flash"):
            if args.via == "can":
                flash_can(args)
            else:
                flash_swd(args)
    except BuildError as error:
        print(f"error: {error}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
