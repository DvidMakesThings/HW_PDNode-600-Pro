# PDNode-Mini - XSPI flash memory map

Device: W25Q128JVPIQ, 16 MB, on XSPI1. The flash is data storage for firmware images; no code is executed from it. Definitions: `firmware/CONFIG.h`, section B4; code: `firmware/services/fw_update/fw_store.c`.

## 1. Regions

| Address | Size | Region |
|---|---:|---|
| 0x000000 - 0x3FFFFF | 4 MB | Firmware store, four slots of 1 MB |
| 0x400000 - 0xFFEFFF | 12 MB - 4 KB | Reserved; never read, written or erased by the firmware |
| 0xFFF000 - 0xFFFFFF | 4 KB | Test sector: written only by the writing test `xspi-write` of the test firmware (specification 20.6) |

## 2. Firmware store

| Slot | Address | Name | Content | Written by |
|---:|---|---|---|---|
| 0 | 0x000000 - 0x0FFFFF | Download | Image received over the web UI, a USB stick or CAN | every reception |
| 1 | 0x100000 - 0x1FFFFF | Rollback | Copy of the firmware that was running before the last installation | automatically before an installation (`CFG_FWUP_KEEP_ROLLBACK_IMAGE`) |
| 2 | 0x200000 - 0x2FFFFF | Factory | Known-good image | on request only: `fw.capture` = 3 |
| 3 | 0x300000 - 0x3FFFFF | Spare | Not assigned | on request only: `fw.capture` = 4 |

A slot holds one image file exactly as it is distributed: the 64-byte header followed by the binary (see Firmware update specification). The largest image is the application partition without its image header (851904 bytes) plus the header. The last 4 KB sector of a slot (offset 0xFF000) holds the installation mark of that slot (Firmware update specification, section 5); an image never reaches it.

The parameters `fw.install` and `fw.capture` take the slot number + 1; `fw.slot_version.<slot + 1>` shows the version of the image in a slot and is empty when the slot holds no valid header.

## 3. Rules

- A slot is valid only when its header is valid and the CRC of the complete image matches. Both are checked after a reception and again before an installation.
- A reception erases the download slot block by block (64 KB) ahead of the data; the header is the first data written. An aborted, failed or rejected reception erases the first 64 KB block of the slot again, so a partial or invalid image is never offered for installation.
- Erase unit 4 KB sector / 64 KB block, program unit 256-byte page. The slot size is a multiple of 64 KB (checked at compile time).
- Other slots are not touched by a reception.
