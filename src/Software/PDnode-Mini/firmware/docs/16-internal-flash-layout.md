# PDNode-Mini - Internal flash layout and bootloader

State: 2026-12-07. Implemented, built and covered by PC-side tests. **Nothing in this document has been run on the hardware**; see section 9.

Specification: 12.3 (bootloader installs from the external flash, one application partition, no dual-bank storage, no bank swap), 12.4, 12.5, 20.2, 20.3. Definitions: `firmware/CONFIG.h`, section C1 (`CFG_PART_*`, `CFG_BOOT_*`). Code: `firmware/boot/`, `firmware/services/fw_update/fw_boot.c`, `firmware/bsp/bsp_flash.c`, `firmware/cmake/firmware.cmake`.

## 1. Facts about the flash

Source: device header `stm32c5a3xx.h` and HAL driver `stm32c5xx_hal_flash_itf.h/.c`.

| Fact | Value | Source |
|---|---|---|
| Main flash | 1 MB at 0x08000000 | `FLASH_SIZE_MAX` |
| Erase unit | 8 KB page | `FLASH_PAGE_SIZE` |
| Page addressing of the flash controller | bank 1 or 2 and page 0 - 63 | `FLASH_BANK_NB`, `FLASH_PAGE_NB_MAX`, `LL_FLASH_StartErasePage()` |
| Program unit | 16 bytes | `HAL_FLASH_ProgramByAddr()`, quad-word programming |
| Write protection unit | 2 pages = 16 KB | `FLASH_WRP_GROUP_WIDTH`, `HAL_FLASH_ITF_OB_EnablePageWRP()` |

The two banks are used as one address range of 1 MB. The bank-swap option is not used and has to be in its delivery state (not swapped).

## 2. Partitions

| Partition | Address | Size | Pages | Content |
|---|---|---:|---|---|
| Bootloader | 0x08000000 - 0x08007FFF | 32 KB | 0 - 3 | Firmware selection, validation and installation |
| Application | 0x08008000 - 0x080D7FFF | 832 KB | 4 - 107 | Production firmware; the last 64 bytes hold its image header |
| Test firmware | 0x080D8000 - 0x080FFFFF | 160 KB | 108 - 127 | Hardware test firmware; the last 64 bytes hold its image header |

`CONFIG.h` checks at compile time that the partitions follow each other and fill the flash. Every boundary is a multiple of the 16 KB write protection unit.

Protection settings: none. The option bytes for the write protection of the bootloader and the test firmware partition are not set by the firmware or by `tools/build.py`; see section 8.

Sizes of the release build (`-Os`, GCC 14.3.1):

| Image | Flash bytes | Partition | Used |
|---|---:|---:|---:|
| Bootloader | 10872 | 32768 | 33 % |
| Application | 262896 | 851904 (partition without image header) | 31 % |
| Test firmware | 97872 | 163776 (partition without image header) | 60 % |

Only the release configuration is built. It is compiled with `-g`, so the ELF files (`PDNMINI_Firmware_vXYZ.elf`, `PDNMINI_TestFirmware_vXYZ.elf`, `PDNMINI_Bootloader_vXYZ.elf`) hold the debug information for debugging through SWD.

The last 16 bytes of the RAM (0x2003FFF0 - 0x2003FFFF) are not used by any image. They hold the boot request word (section 5).

## 3. Image header in the partition

The last 64 bytes of the application and of the test firmware partition hold the image header of the image in that partition. It is the header of the update image format (document 12, section 2): magic, image size, image CRC, version, load address, product name, header CRC.

| Source of the image | Who writes the header |
|---|---|
| Build | `tools/mkimage.py` creates the header; the build writes it into the section `.pdnm_descriptor` of the ELF file, which the linker script places at the end of the partition. ELF and HEX files therefore contain it, and an image programmed through SWD is complete |
| Installation by the bootloader | The bootloader programs the header as the last step, after the copied image was verified. Until then the application partition holds no valid header |

The bootloader starts an image only when the header is valid, names the address of the partition, the CRC of the image matches and the first two vector table entries are plausible (stack pointer inside the RAM, reset vector inside the image). An incomplete or damaged image is not executed.

## 4. Bootloader

`firmware/boot/boot.c` (start-up, hardware, start of an image) and `firmware/services/fw_update/fw_boot.c` (validation, installation, selection). The bootloader is linked from the objects of the application and uses its drivers: generated clock, flash, CRC and XSPI1 initialisation, W25Q128JV driver, firmware store. It runs without the RTOS and without interrupts; the HAL time base is taken from the SysTick counter by polling. Linker script: `firmware/boot/boot.ld`.

Sequence after a reset:

| Step | Action |
|---|---|
| 1 | Read the boot request word; a test request is cleared |
| 2 | Initialise clock (as the application: HSIS), flash interface, CRC unit, XSPI1 and the W25Q128JV |
| 3 | Test firmware requested and valid: start the test firmware |
| 4 | External flash available: look for a slot with a pending installation mark (document 12, section 5) and install it (section 6) |
| 5 | Application valid: start the application |
| 6 | Otherwise, test firmware valid: start the test firmware |
| 7 | Otherwise: stop in an endless loop |

Before an image is started XSPI1 and the CRC unit are released, SysTick is stopped and the interrupt mask is cleared. Then: vector table address into `SCB->VTOR`, initial stack pointer into MSP, jump to the reset vector. Application and test firmware set `SCB->VTOR` again in `SystemInit()`.

When the clock, flash interface or CRC unit cannot be initialised the bootloader stops: it cannot validate an image.

Step 6 is not asked for by the specification. It gives access to the board through the USB console when no application can be started.

The bootloader carries its version at 0x08000040 (`CFG_BOOT_INFO_OFFSET`, magic `PDNB`). The application reports it as `fw.boot_version` (Firmware page: Bootloader version).

## 5. Boot request word

| Value | Name | Written by | Read by | Effect |
|---|---|---|---|---|
| 0x54455354 | `CFG_BOOT_REQUEST_TEST` | Application, command `testmode` (document 8) | Bootloader | Test firmware is started once; the request is cleared before |

The word is at `CFG_BOOT_REQUEST_ADDR`. It relies on the RAM keeping its content over a system reset. After a power-on the content is undefined; another value has no effect.

An installation is not requested through this word but through the installation mark in the external flash, which survives a loss of power.

## 6. Installation by the bootloader

Specification 12.3, steps 6 - 12.

| Step | Action | On failure |
|---|---|---|
| 1 | Check the image in the slot: header, size, product, load address, CRC over the complete image; the image CRC has to be the one the mark was written for | Result into the mark; the application partition is not touched and the present application is started |
| 2 | Erase the application partition (pages 4 - 107) | Step 6 |
| 3 | Copy the image from the external flash in pieces of 1024 bytes | Step 6 |
| 4 | Read the application partition back and compare its CRC with the header | Step 6 |
| 5 | Program the image header into the last 64 bytes of the partition and validate the application as in section 3. Store result 0 in the mark | Step 6 |
| 6 | After a failure in steps 2 - 5 the installation is repeated, up to `CFG_BOOT_INSTALL_ATTEMPTS` (3) times after one reset. When all attempts fail the mark stays pending, no application is started, and the installation is tried again after the next reset | |

A loss of power in steps 2 - 5 leaves the application partition without a valid header and the mark pending. After the next reset the bootloader finds the mark and repeats the installation from the image in the external flash.

Bootloader and test firmware partition are not written: `bsp_flash_app_erase()` and `bsp_flash_app_program()` accept the application partition only.

## 7. Build and programming through SWD

`firmware/cmake/firmware.cmake` reads the partition constants from `CONFIG.h` and creates these targets next to the application target of the STM32CubeMX2 export:

| Target | Sources | Linked for |
|---|---|---|
| `PDnode-Mini` | export + `firmware/` | Application partition |
| `PDnode-Mini-test` | the sources of `PDnode-Mini` + `firmware/test/test_main.c` | Test firmware partition |
| `PDnode-Mini-boot` | `firmware/boot/boot.c` + objects of `PDnode-Mini` (the linker keeps what the bootloader uses) | Bootloader partition |

Application and test firmware use the linker script of the export, `user_modifiable/Device/STM32C5A3VGT6/*_flash.ld`. `firmware/cmake/mx2_export_fixes.cmake` changes it once at configure time: origin and length of the `ROM` and `RAM` region are taken from the symbols `__pdnm_rom_org`, `__pdnm_rom_len` and `__pdnm_ram_len` given on the linker command line (unchanged values when the symbols are missing), and the section `.pdnm_descriptor` is added at the end of the `ROM` region.

`app_main()` of the application is a weak symbol; the test firmware brings its own.

Output files in the build directory:

| File | Content | `tools/build.py flash` |
|---|---|---|
| `PDNMINI_Production_vXYZ.hex` | Bootloader, application and test firmware | default (`--image production`) |
| `PDNMINI_Firmware_vXYZ.hex` | Application partition | `--image application` |
| `PDNMINI_Bootloader_vXYZ.hex` | Bootloader partition | `--image bootloader` |
| `PDNMINI_TestFirmware_vXYZ.hex` | Test firmware partition | `--image test` |
| `PDNMINI_Firmware_vXYZ.bin` | Update image with header | Web upload, USB stick, CAN |
| `PDNMINI_Firmware_vXYZ.elf`, `PDNMINI_TestFirmware_vXYZ.elf`, `PDNMINI_Bootloader_vXYZ.elf` | Images with debug information | Debugger |

SWD programming writes the MCU flash directly. It does not use the external flash and is independent of the update mechanism (specification 12.5). `tools/mergehex.py` joins the HEX files and refuses overlapping data.

The build needs Python 3 and objcopy: without the image header an image is not started by the bootloader.

## 8. Limits

| No. | Limit |
|---:|---|
| 1 | The partitions are not write protected. Setting the option bytes is a production step that has not been decided |
| 2 | An ELF file that is linked but not processed by the build steps of section 3 (for example by another build system) has no image header and is not started |
| 3 | No automatic return to the previous firmware when a new application starts but does not work (document 12, section 5) |
| 4 | Images are checked for integrity (CRC), not for authenticity |

## 9. Not verified on the hardware

- Start of the bootloader, its hardware initialisation without interrupts, and the start of both images.
- Erasing and programming the application partition, including the pages of the second bank (pages 64 - 107 of the partition range).
- Installation from the external flash, and its repetition after a loss of power.
- That the RAM keeps the boot request word over a system reset. The option `HAL_FLASH_ITF_OB_SetSystemRstSRAMErase()` shows that the RAM can be erased by a reset, depending on option bytes.
- That the application starts correctly after the bootloader has used clock, XSPI1 and CRC unit.
