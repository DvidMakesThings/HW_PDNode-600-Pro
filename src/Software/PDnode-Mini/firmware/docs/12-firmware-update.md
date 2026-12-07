# PDNode-Mini - Firmware update specification

Code: `firmware/services/fw_update/` (`fw_update`, `fw_store`, `fw_install`, `fw_boot`), `firmware/boot/boot.c`, `firmware/bsp/bsp_flash.c`, `firmware/tools/mkimage.py`. Specification: section 12.

## 1. Overview

```
 web upload ----+
 USB stick -----+--> fw_update --> download slot (external flash) --> check
 CAN transfer --+                                                       |
                                              install request (any interface)
                                                                        v
                 application: running firmware --> rollback slot,
                              check of the image, installation mark, restart
                                                                        v
                 bootloader:  check of the image --> erase application partition
                              --> copy --> verify --> image header --> start
```

All transfer paths feed the same service; receiving and installing are separate steps. The application never writes the MCU flash: the bootloader installs the image from the external flash into the single application partition. Flash banks are not swapped. SWD programming writes the MCU flash directly, does not use the external flash and is independent of this mechanism (specification 12.5; Internal flash layout, section 7).

## 2. Image file

Created by `tools/mkimage.py` from the build output; the build does this automatically and writes `PDNMINI_Firmware_vXYZ.bin` next to the ELF file (XYZ = version numbers major, minor, patch of `CONFIG.h` written one after the other, for example `v100`). All fields are little endian.

| Offset | Size | Field | Content |
|---:|---:|---|---|
| 0 | 4 | magic | 0x4D4E4450 ("PDNM") |
| 4 | 4 | header_version | 1 |
| 8 | 4 | image_size | bytes after the header; multiple of 16 |
| 12 | 4 | image_crc | CRC of the image |
| 16 | 4 | fw_version | 0x00MMmmpp (major, minor, patch) |
| 20 | 4 | load_address | 0x08000000 |
| 24 | 16 | product | "PDNode-Mini", zero padded |
| 40 | 20 | reserved | 0 |
| 60 | 4 | header_crc | CRC of bytes 0..59 |
| 64 | n | image | firmware binary, padded to a multiple of 16 with 0xFF |

**CRC**: CRC-32/MPEG-2 - polynomial 0x04C11DB7, initial value 0xFFFFFFFF, no bit reflection, no final XOR. The device calculates it with the CRC unit of the MCU; the tool implements the same algorithm (check value of "123456789": 0x0376E6E7).

**Limits**: the image must fit into the application partition without its image header (851904 bytes). The tool also checks that the binary starts with a plausible vector table (stack pointer in RAM, reset vector inside the image). With `--descriptor <file>` the tool also writes the header alone; the build puts it into the end of the partition (Internal flash layout, section 3). `--partition test` makes the header of the test firmware.

```
python firmware/tools/mkimage.py <firmware.bin> [-o file] [--fw-version M.m.p] [--product name]
python firmware/tools/mkimage.py --info <image>      # show and check an image
```

Product name, version, load address and size limit are read from `CONFIG.h`.

## 3. Checks

| Check | When | Result code on failure |
|---|---|---|
| Announced size between header size and header + largest image (application partition without its image header, 851904 bytes) | start of a reception | 3 size |
| Not more data than announced; all announced data received | during / end of reception | 3 size |
| Header: magic, version, header CRC, product name, load address | end of reception, install request, installation | 5 header |
| Image size: multiple of 16, not larger than the largest image, equal to the received size | end of reception | 3 size |
| Image CRC over the complete stored image | end of reception, by the application directly before the restart, and by the bootloader before it erases the application partition | 6 CRC |
| Installation mark written and read back | install request, before the restart | 7 mark |
| Application partition read back, CRC equal to the image CRC | by the bootloader after copying | 9 verify |

An image for another product, a truncated or a damaged image is rejected. A rejected, failed or aborted reception erases the start of the download slot, so it is never offered for installation.

### Result codes (`fw.result`, CAN firmware transfer)

| Code | Short name | Meaning |
|---:|---|---|
| 0 | ok | Success |
| 1 | busy | Another update operation is in progress |
| 2 | parameter | Slot number or argument invalid |
| 3 | size | Image too large, too small or not a multiple of 16 |
| 4 | external flash | The W25Q128JV reported an error |
| 5 | header | Header missing, damaged or for another product |
| 6 | CRC | The image does not match its checksum |
| 7 | mark | The installation mark could not be written to the external flash |
| 8 | MCU flash | Erasing or programming the MCU flash failed |
| 9 | verify | The programmed MCU flash differs from the image |
| 10 | boot | The bootloader did not carry out the requested installation |
| 11 | sequence | Call not allowed in the current state |

The exact wording of `fw.result_text` is defined in `fw_result_text()`.

## 4. Staging

The image is stored in the download slot (slot 0) of the external flash; see XSPI memory map. State and progress are visible on every interface as `fw.state`, `fw.progress`, `fw.result`, `fw.result_text`; the versions in the slots as `fw.slot_version.<1..4>`.

| Path | Procedure |
|---|---|
| Web UI | Firmware page, Upload. `POST /api/fw/upload` with the file as body. The server streams the body into the store in pieces of up to 1460 bytes; the image is never held in RAM |
| USB stick | A stick with a FAT12, FAT16 or FAT32 volume (MBR or unpartitioned; exFAT and GPT are not supported) and `PDNMINI_Firmware_vXYZ.bin` in the root directory is plugged into the front USB-A connector while no host is attached to the management USB-C port. The name follows `CFG_FWUP_USB_FILE_NAME`: XYZ is one or more digits, upper and lower case are not distinguished. Of the first 4 matching files the one with a valid header and the highest version in the header is taken. It is copied into the download slot once per insertion, unless the slot already holds the same image. It is then installed and the unit restarts (`CFG_FWUP_USB_AUTO_INSTALL` = 1; with 0 it waits for an install command) |
| CAN | FW_BEGIN / FW_DATA / FW_END, see CAN protocol. `tools/build.py flash --via can` sends the image, installs it and waits for the restart |
| SWD | Not a staging path. SWD programs the MCU flash directly: `tools/build.py flash` writes bootloader, application and test firmware with pyOCD (Internal flash layout, section 7). The external flash is not used |

Only one reception or installation runs at a time; a second one is refused with "busy".

## 5. Installation

Requested by writing the slot number + 1 to `fw.install` on any interface (web: Install button). The request is refused at once when the slot holds no valid header.

Application (power task), specification 12.3 steps 3 - 6:

1. Copy the running firmware with a new header into the rollback slot (slot 1), unless the rollback slot itself is being installed (`CFG_FWUP_KEEP_ROLLBACK_IMAGE`).
2. Check header and CRC of the image in the slot.
3. Write the installation mark into the slot: the image is valid and ready for installation.
4. Store pending configuration changes.
5. Restart the MCU.

When a step fails the running firmware stays in use and `fw.result` shows the reason.

Bootloader, specification 12.3 steps 7 - 12 (Internal flash layout, section 6):

6. Check header and CRC of the image again, before anything is erased.
7. Erase the application partition.
8. Copy the image from the external flash into the application partition.
9. Read the application partition back and compare its CRC with the image CRC.
10. Program the image header into the end of the application partition and store the result in the installation mark: the installation is complete.
11. Start the application.

After its start the application reads the mark, shows the result in `fw.result` and the event log, and removes the mark. A mark the bootloader did not finish is reported as result 10.

### Installation mark

The mark is stored in the last 4 KB sector of the slot (offset 0xFF000), inside the 4 MB update region of the external flash.

| Offset | Size | Field | Content |
|---:|---:|---|---|
| 0 | 4 | magic | 0x54534E49 ("INST") |
| 4 | 4 | image_crc | CRC of the image the application checked; the bootloader refuses another image in the slot |
| 8 | 4 | state | 0xFFFFFFFF = pending; result code written by the bootloader |

A new reception into the download slot removes the mark of that slot first.

### Loss of power

| Moment | State afterwards | After the next reset |
|---|---|---|
| During reception or before the mark is written | Application unchanged, no mark | Application starts; a partial image is not offered for installation |
| After the mark is written, before the bootloader erases | Application unchanged, mark pending | Bootloader installs |
| While the bootloader erases, copies or verifies | Application partition without valid image header, mark pending | Bootloader repeats the installation from the image in the external flash |
| After the image header is programmed, before the result is stored | Application valid, mark pending | Bootloader installs the same image once more |

The image stays in its slot after the installation.

The configuration, calibration, factory information and password are stored in the EEPROM and are not affected by an update. EEPROM records written by an older firmware are loaded without conversion (see EEPROM memory map).

### Going back

- **Rollback**: `fw.install` = 2 installs the rollback slot - the copy of the firmware that ran before the last installation.
- **Factory image**: `fw.capture` = 3 stores the running firmware in the factory slot at a time of the user's choice; `fw.install` = 3 installs it.

There is no automatic rollback: a new firmware that starts but does not work is not replaced by the device on its own.

## 6. Reliability summary

Specification 12.4.

| Requirement | How it is met |
|---|---|
| Installed application not erased before staging and validation | The bootloader checks the complete image before it erases; the application checks it before it writes the mark |
| Bootloader and test firmware partition not overwritten | The flash driver accepts the application partition only |
| Interrupted transfer does not invalidate the installed application | The transfer only writes to the external flash |
| Recoverable after a power interruption | Table "Loss of power" |
| Invalid images rejected | Size, header and CRC checks; the slot start is erased after a failed reception |
| Progress and errors on the management interfaces | `fw.state`, `fw.progress`, `fw.result`, `fw.result_text`; the result of the bootloader is taken over after the restart |
| Staged image available until installation and verification | The image is not erased by the installation |
| Incomplete or invalid application not executed | The bootloader starts an application only with a valid image header and matching CRC |
| Interrupted installation resumed by the bootloader | Pending installation mark |
| Watchdog during long operations in the application | The update service reports progress to the task supervision |
| User data survives | EEPROM records are independent of the firmware image |

## 7. State of verification and open points

- Reception, checks, rollback copy, installation mark, installation by the bootloader functions, loss of power while copying, a damaged image and the report after the restart are covered by PC-side tests on simulated flash memories, including images made by `mkimage.py` and the image the device writes into the rollback slot (see Firmware verification).
- **Not verified on hardware**: the bootloader, erasing and programming the application partition, the installation, the restart. See Internal flash layout, section 9.
- The MCU flash is erased through the low-level flash interface of HAL2.
- While the bootloader installs, the device shows no progress: no interface is active. The outputs are in their reset state.
- Images are checked for integrity (CRC), not for authenticity. There is no signature.
