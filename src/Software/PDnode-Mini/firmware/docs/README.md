# PDNode-Mini firmware documentation

Firmware 1.0.0 for PDNode-Mini hardware revision 1.0.0 (STM32C5A3VGT6), built on the STM32CubeMX2 project `PDnode-Mini.ioc2`.

Requirements: `PDNode_Mini-Firmware_Requirements_and_Functional_Specification.md`. Use of the STM32Cube ecosystem: `PDNode_Mini-STM32Cube_Ecosystem_Integration.md`. Both are in the folder above `firmware/`.

## Documents

| No. | Document | Content |
|---:|---|---|
| 1 | [Firmware architecture](01-firmware-architecture.md) | Layers, services, tasks, start-up sequence |
| 2 | [Hardware mapping](02-hardware-mapping.md) | GPIO, ADC, I2C, multiplexer and peripheral assignments |
| 3 | [Hardware drivers](03-hardware-drivers.md) | Component drivers, interfaces and capabilities |
| 4 | [EEPROM memory map](04-eeprom-memory-map.md) | Regions, record format, fields, defaults, ranges |
| 5 | [XSPI memory map](05-xspi-memory-map.md) | Firmware slots and reserved region |
| 6 | [Application API](06-application-api.md) | Parameter registry: the access path of all interfaces |
| 7 | [CAN protocol](07-can-protocol.md) | Identifiers, frames, commands, firmware transfer |
| 8 | [USB CDC protocol](08-usb-cdc-protocol.md) | Command syntax, responses, errors |
| 9 | [SNMP MIB](09-snmp-mib.md) | OID assignment, types, access, error behaviour |
| 10 | [Prometheus metrics](10-prometheus-metrics.md) | Naming rules, units, labels, access |
| 11 | [Web UI](11-web-ui.md) | Pages, functions, password protection, HTTP API |
| 12 | [Firmware update](12-firmware-update.md) | Image format, CRC, staging, installation |
| 13 | [Calibration](13-calibration.md) | Calculations, channels, procedure, storage |
| 14 | [Fault specification](14-fault-specification.md) | Health flags, detection, effects, recovery |
| 15 | [Firmware verification](15-firmware-verification.md) | Build, PC-side tests, hardware test procedures |
| 16 | [Internal flash layout and bootloader](16-internal-flash-layout.md) | Partitions, image header, bootloader, installation, build outputs, SWD programming |
| 17 | [RAM budget](17-ram-budget.md) | Static allocations, middleware buffers, FreeRTOS heap, task stacks |
| 18 | [Hardware test firmware](18-test-firmware.md) | Test mode, console commands, tests, protection of production data |
| 19 | [Persistent measurement logging](19-measurement-logging.md) | Flash rings, recovery, graphs, CSV export and validation |
| - | [Parameter reference](parameter-reference.md) | Every parameter with its address on every interface; generated from the code |

The function-level documentation is in the source files as Doxygen comments: every function has a block with `@brief`, `@param` (or `@param  None`) and `@return` (or `@return None`). `tools/check_style.py` checks this and the other source rules (ASCII only, layout).

## Build

```
cd firmware/tools
python build.py clean-build-flash
```

Only the release configuration is built; it holds the debug information. The build needs Python 3. Outputs in `PDnode-Mini_cmake/build/PDNMINI_vXYZ_release/`:

| File | Content | Use |
|---|---|---|
| `PDNMINI_Production_vXYZ.hex` | Bootloader, application and test firmware | SWD, first programming of a board |
| `PDNMINI_Firmware_vXYZ.hex` | Application | SWD |
| `PDNMINI_Bootloader_vXYZ.hex`, `PDNMINI_TestFirmware_vXYZ.hex` | Bootloader, test firmware | SWD |
| `PDNMINI_Firmware_vXYZ.bin` | Update image of the application with header | Web upload, USB stick, CAN |
| `PDNMINI_Firmware_vXYZ.elf`, `PDNMINI_Bootloader_vXYZ.elf`, `PDNMINI_TestFirmware_vXYZ.elf` | Images with debug information | Debugger |

XYZ are the version numbers major, minor, patch of `CONFIG.h` written one after the other, for example `v100`.

Map files use the corresponding ELF base names. Application and test `_raw.bin` files contain raw partition data for packaging and SWD verification; their `.bin` files without `_raw` include the update header. The bootloader `.bin` is a direct binary.

The default network address is `http://192.168.0.24/` (static IPv4). DHCP can be enabled in the settings. Existing saved settings take precedence over defaults.

`tools/build.py` runs the same build and programs the device:

```
python firmware/tools/build.py build               # or clean-build
python firmware/tools/build.py flash               # SWD with pyOCD, production file; --probe <id> with several probes
python firmware/tools/build.py flash --image application     # or bootloader, test
python firmware/tools/build.py clean-build-flash
python firmware/tools/build.py flash --via can --can-interface <name> --can-channel <channel>
```

SWD programming writes the MCU flash directly and does not use the external flash.

The export in the repository builds as it is. Its state is described in "Required in STM32CubeMX2".

## Integration with STM32CubeMX2

`generated/` is rewritten by every code generation; `firmware/` is not touched. Two hooks connect them and have to be present after a generation:

| File | Hook |
|---|---|
| `PDnode-Mini_cmake/CMakeLists.txt` | `include(${CMAKE_CURRENT_LIST_DIR}/../firmware/cmake/firmware.cmake)` directly after `enable_language(C CXX ASM)` |
| `main.c` of the export | call of `app_main()` after the generated initialisation |

## Tools

| Tool | Purpose |
|---|---|
| `tools/build.py` | Build, clean build and program the device through SWD or CAN |
| `tools/mkimage.py` | Create or inspect an update image; creates the image header of a partition during the build |
| `tools/mergehex.py` | Join the HEX files of the partitions into the production file |
| `tools/gen_param_reference.py` | Regenerate `parameter-reference.md` after a change of the parameter table |
| `tools/check_style.py` | Check the source rules; run it before a commit |
| `tests/host/run_tests.py` | PC-side tests |

## Required in STM32CubeMX2

`PDnode-Mini.ioc2` is the project as it was configured in STM32CubeMX2 with seven software settings changed in the file: `eth_feature/use_register_callback` true, `hcd_feature/user_data` true, `ux_device_side_only` false, `ux_host_side_only` false, `ux_max_devices` 2, `ux_max_ed` 8, `use_trace_facility` true. No pin, clock or peripheral assignment was changed. The export in the repository was generated before these changes and with the 2.1.0 packs. On 2026-12-07 the sources of the 2.2.0 packs (`stm32c5xx_drivers`, `stm32c5xx_dfp`) and the changed values were copied into it by hand: `USE_HAL_ETH_REGISTER_CALLBACKS` 1, `USE_HAL_HCD_USER_DATA` 1, `configUSE_TRACE_FACILITY` 1, `UX_MAX_DEVICES` 2, `UX_MAX_ED` 8, I2C2 timing `0xC021080D` for 400 kHz, in `generated/hal/stm32c5xx_hal_conf.h`, `generated/hal/mx_i2c2.c`, `generated/middleware/FreeRTOSConfig.h` and `generated/middleware/ux_user.h`. The code was not generated in STM32CubeMX2 again, because the pack update there moved the XSPI1 pins (item 12).

| No. | Item | State | Evidence | Consequence if left |
|---:|---|---|---|---|
| 1 | HAL drivers and device pack 2.2.0 instead of 2.1.0 | Set in the project file; pack sources copied into the export | `eth_interface_freertos.c` of the LwIP pack 2.5.1 uses the member `vlan_tag` of `hal_eth_tx_pkt_config_t` and `hal_eth_rx_cb_pkt_data_t`; HAL 2.1.0 has `vlan_tag_id` and `vlan_tag_ids` only. The HAL drivers pack 2.2.0 requires the device pack 2.2.0 | The project does not compile |
| 2 | `USE_HAL_ETH_REGISTER_CALLBACKS` = 1 | Set in the project file | Needed by the same file; generated value 0 | The project does not compile |
| 3 | `USE_HAL_HCD_USER_DATA` = 1 | Set in the project file | The USBX host controller driver stores its context in the HCD handle; generated value 0 | The firmware builds without USB host support (`#warning` in `usb_role.c`): no front USB-A, no USB stick update |
| 4 | Generate the code again | Not done; the values of items 2, 3, 5 and 9 and the I2C2 timing were copied into the generated files by hand | Item 8 is not in the generated code. A generation has to give the same values as the copy; check the pins first (item 12) | Item 8 stays as described there |
| 5 | `UX_MAX_DEVICES` 2 and `UX_MAX_ED` 8 for one memory stick | Set in the project file | Generated 127 and 80: device table and endpoint list alone need 40812 bytes of the 48 KB pool | USB host mode may fail to start (RAM budget, section 4) |
| 6 | `UX_ENABLE_MEMORY_STATISTICS` | Compile definition in `firmware.cmake` | The USBX configuration of STM32CubeMX2 1.2.0 has no parameter for it | - |
| 7 | `configUSE_NEWLIB_REENTRANT` = 1 | Open | Generated `FreeRTOSConfig.h` has 0 and the FreeRTOS configuration of STM32CubeMX2 1.2.0 has no parameter for it; the thread-safe libc pack warns that newlib is then not thread-safe | C library functions with per-thread state share one state between tasks |
| 8 | USBX device-only and host-only switches both off | Set in the project file | Both `UX_DEVICE_SIDE_ONLY` and `UX_HOST_SIDE_ONLY` are generated | Until the next generation corrected at configure time by `mx2_export_fixes.cmake`, which rewrites the generated `ux_user.h` (switch `PDNM_FIX_USBX_DUAL_ROLE`) |
| 9 | `configUSE_TRACE_FACILITY` = 1 | Set in the project file | Generated value 0 | The stack measurement covers only the tasks of the application |
| 10 | Main stack size and `configTOTAL_HEAP_SIZE` | Open | Main stack 1024 bytes for all interrupt handlers; FreeRTOS heap 98304 bytes | To be set after the measurement on the hardware (RAM budget, section 6) |
| 11 | FDCAN transmitter delay compensation | Open | Not enabled in the generated project | Data bit rates above the generated 2 Mbit/s are not validated |
| 12 | Pin assignment after the pack update | Corrected in the project file; to be checked in STM32CubeMX2 before generating | The pack update of STM32CubeMX2 1.2.0 moved XSPI1_CLK, XSPI1_IO1 and XSPI1_IO3 to other pins and removed the locks of the XSPI1 pins. Required: debug interface Serial Wire; XSPI1_CLK PA3, XSPI1_NCS1 PC11, XSPI1_IO0 PC3, XSPI1_IO1 PC10, XSPI1_IO2 PC2, XSPI1_IO3 PC6; ETH1_CLK PD4 | External flash and Ethernet do not work; JTAG takes pins that the board uses otherwise |
| 13 | USB device packet buffers | Assigned in `usb_role.c`, addresses in `CONFIG.h` (`CFG_USB_PMA_*`) | The generated `mx_usb_drd_fs.c` assigns a buffer to endpoint 0 IN only (one entry in `pma_settings` of the project file); endpoint 0 OUT and the CDC endpoints stayed at address 0, on top of the buffer table. Run on the hardware on 2026-12-07: the management port appears as a serial port and answers `help` | Windows reports an invalid device descriptor (code 43) on the management port |
| 14 | I/O compensation cell of VDD | Enabled in `bsp_system.c` with the low-layer SBS functions (the HAL SBS module is off in the generated configuration); wait time `CFG_IO_COMP_READY_TIMEOUT_MS` | The MCU datasheet gives the RMII timing with the compensation cell enabled; the generated code leaves it off (`SBS_CCCSR` read 0x00000002). Read 0x00000101 on the hardware on 2026-12-07 | RMII outputs run outside the conditions of the datasheet. Enabling the cell did not change the Ethernet transmit fault |

Items 1 to 3, 5 and 9 are in the export; it builds and links with `python firmware/tools/build.py clean-build`.

At the first CMake configuration `mx2_export_fixes.cmake` changes the linker script `user_modifiable/Device/STM32C5A3VGT6/stm32c5a3xg_flash.ld` of the export: flash and RAM region are taken from linker symbols, and the section for the image header is added (Internal flash layout, section 7). That a code generation keeps this file has not been tested; the change is applied again when it is missing.

## Implementation state against the specification

Legend: **done** = implemented and, where the code is hardware independent, covered by PC-side tests; **limit** = cannot be met on hardware 1.0.0 or with the installed software, documented. Nothing has been run on hardware: every function that depends on the hardware is not verified until it has been tested on the board.

| Section | Subject | State |
|---|---|---|
| 2 | Layered architecture, one registry for all interfaces, FreeRTOS tasks, thread safety, validity and age of values, requested and actual state | done |
| 3.2 | Continuous monitoring of the four controllers: status, contract, advertised objects, faults, warnings, temperature warnings, raw status registers | done |
| 3.2 | Actual output voltage | done; measured by the board ADC, because the MPQ4242 has no register for a measured voltage. Accepted for hardware 1.0.0 (decision 7) |
| 3.2 | Actual output current and power | limit 1: not measured on hardware 1.0.0, reported as not available; hardware change planned (decision 7) |
| 3.2, 9.2 | Measured and negotiated values kept apart | done: `pd.measured_*` and `pd.contract_*` |
| 3.3 | Enable, initialisation, start-up behaviour, power profiles per port, stored in EEPROM and written again after every controller start, communication recovery, restart command | done |
| 3.3 | Power limits | done as limits of the objects: 22.5 V, 5 A, 100 W (datasheet operating conditions); default 45 W factory configuration |
| 3.3 | Protection configuration | done: the protection settings the MPQ4242 datasheet defines, per port, stored in EEPROM and written again after every controller start (decision 8) |
| 3.3 | Fault recovery policy | done: manual or automatic with retry limit and delay, per port; automatic off by default (decision 9) |
| 3.4 | I2C switch: one protected operation, reset and recovery | done |
| 4 | USB-A outputs: default off, enable, fault inputs, PAC1720 values, ranges, limits, limit status, alert, configuration | done |
| 4.1 | SMBus at 400 kHz | done in the project file and in `mx_i2c2.c` (MX2 item 4) |
| 4 | Fault handling of a USB-A port | done: fault recovery as for the PD ports (decision 9) |
| 5, 6 | ADC service, multiplexer, supply voltage, current (reference subtracted), power, calibration | done |
| 7.1 | Classic CAN, CAN FD, bit-rate switching, configurable bit rates, addressing, control, telemetry, configuration, diagnostics, firmware transfer | done; a new bit rate is used after a restart (accepted, limit 2) |
| 7.2 - 7.5 | Termination, auxiliary supply, supply current and calculated power, connector indicator (active high) | done |
| 8 | KSZ8081 driver, link, speed, duplex, PHY status and errors, link LED, DHCP, static address, DNS, host name, mDNS, ICMP | done |
| 9.2 | Dashboard: system, USB-C PD ports, USB-A ports, CAN | done; measured current and power of a USB-C PD port shown as not available (limit 1) |
| 9.3 | Configuration sections: USB-C PD port, USB-A port, CAN, Ethernet, automation, system, calibration, firmware, diagnostics | done |
| 9.4, 9.5 | Live data, actual states, edits not overwritten, unavailable and stale values told from zero, validation, save, defaults, unsaved and restart-required indication | done |
| 9.6 | Self-contained page, no external resources, confirmation of destructive operations | done |
| 9.7 | Password protection, salted hash in its own EEPROM region, sessions | done; transport is plain HTTP |
| 10 | USB role switching, CDC command line, memory stick with FileX, front port fault | done; front USB-A path never tested (precondition: MX2 items 3 to 5) |
| 11 | W25Q128JV driver, memory map, 4 MB update region | done |
| 12.1, 12.2 | One update mechanism for web, USB stick and CAN; staging in the external flash, CRC, checks | done |
| 12.3 | Installation by the bootloader from the external flash into the single application partition; verification; no dual-bank storage, no bank swap | done |
| 12.4 | Recovery after a power interruption | done: the installation request is stored in the external flash and the bootloader repeats an interrupted installation; no automatic return to the previous firmware when a new firmware starts but does not work (limit 4) |
| 12.5 | SWD programming and debugging | done: `tools/build.py flash` programs the MCU flash directly; the external flash is not involved; bootloader and test firmware are part of the production file |
| 13 | EEPROM driver, configuration service, memory map, migration (record version 1 to 2), recovery, factory reset | done |
| 13.2 | Serial number and MAC address in the factory information | done: created at the first start from the unique ID of the MCU (decision 12) |
| 14 | Calibration of supply voltage and current, CAN current, USB-A voltage and current, management VBUS; raw and calibrated values, factory calibration | done; the VBUS voltage of the USB-C PD ports uses the nominal divider and is not calibrated |
| 15 | Power-good, heartbeat on TIM2_CH4, watchdog fed by task supervision, reset cause, supervision of every peripheral, fault history | done |
| 15.5 | Fault handling policies and protection thresholds | done: fault recovery (Fault specification, section 3.1), protection settings of the MPQ4242, limits of the PAC1720 |
| 16 | CAN, USB CDC, SNMP, Prometheus on the registry; capability matrix | done |
| 16.4 | Enterprise number and product number central in `CONFIG.h` | done; 99999 is a placeholder, the application for the number has been submitted to IANA |
| 16.5 | Metrics incl. resource and communication statistics | done; heap, pool, buffer and stack use of FreeRTOS, USBX and LwIP (decision 14) |
| 17 | Start-up sequence, safe initial output states | done |
| 19 | Documents 1 to 15 | done; documents 16 to 18 added |
| 20 | Bootloader, test firmware partition, test mode, test command interface, protection of production data, return to normal operation | done (documents 16 and 18) |
| 21 | MPQ4242-0001: 45 W default, profiles through I2C, written again after a controller power cycle, 18 V supply, input over-voltage thresholds | done; operation above 45 W not validated |

## Decisions

| No. | Decision | Where it is implemented |
|---:|---|---|
| 1 | Internal flash: bootloader, one application partition, test firmware partition. No dual-bank storage and no bank swap. The bootloader installs the application from the external flash. Partition sizes follow the release build; no separate debug build, the debug information stays in the release build. An update keeps bootloader and test firmware | Documents 16 and 12; `boot/`, `services/fw_update` |
| 2 | Power profiles per port through the web UI, stored in EEPROM, written again at initialisation; factory 45 W configuration as default | `services/pd_ports`, Port setup page |
| 3 | I2C2 at 400 kHz | Project file; code generation pending |
| 4 | SNMP enterprise number stays a placeholder, defined in `CONFIG.h`, until IANA assigns the number that has been applied for | `CFG_SNMP_ENTERPRISE_NUMBER`, `CFG_SNMP_PRODUCT_ID` |
| 5 | A factory reset keeps the password protection | Web UI document, section 8; USB CDC protocol, section 6 |
| 6 | `CAN_LINKDET` is active high | `CFG_POL_CAN_LINKDET` |
| 7 | The board ADC is accepted as the source of the PD output voltage on hardware 1.0.0. PD output current and power stay not available. The next hardware revision adds four INA190A1IDCK on the existing 12 mOhm shunts of the PD ports, with their outputs on the unused multiplexer inputs I8 to I11 | Hardware mapping, section on planned changes; `pd.measured_*` |
| 8 | Protection settings of a PD port: only those the MPQ4242 datasheet defines | Hardware drivers, section 1; `pd.prot_*` |
| 9 | Fault recovery is configurable: latching with manual recovery, or automatic with retry limit and delay; automatic recovery is off by default | Fault specification, section 3.1; `services/fault_recovery` |
| 10 | A new CAN bit rate takes effect after a restart; the ranges that are not validated are documented | CAN protocol, section on bit rates |
| 11 | SWD programs the MCU flash directly and has nothing to do with the external flash | `tools/build.py`; specification 12.5 |
| 12 | Serial number and MAC address are derived from the unique ID of the MCU | EEPROM memory map, factory information |
| 13 | USBX host configured for one mass storage device; memory statistics enabled | RAM budget, section 4 |
| 14 | No stack, heap or pool is reduced on an estimate; the firmware measures stack, heap and middleware memory at run time | RAM budget, section 4; Diagnostics page |
| 15 | Everything that depends on the hardware stays marked as not verified until it has been tested on the board | Every document; Firmware verification, section 4 |

## Limits

| No. | Requirement | Limit | Present behaviour | State |
|---:|---|---|---|---|
| limit 1 | 3.2, 9.2, 16.5: actual output current and power of a USB-C PD port | The MPQ4242 register map has no measured current or power. The board has no current measurement in the port outputs | Reported as not available on every interface; the contract values are separate parameters and are never used in their place | Accepted for hardware 1.0.0; hardware change planned (decision 7) |
| limit 2 | 7.1: configurable bit rates | HAL2 accepts a new bit timing only while the controller is stopped; the generated project has no transmitter delay compensation | A new rate is stored and used after a restart (`sys.restart_required`). Only 500 kbit/s with 2 Mbit/s is the generated timing; every other rate is calculated and not validated (CAN protocol) | Accepted (decision 10) |
| limit 3 | 20.2: bootloader and test firmware protected | The option bytes for the write protection of the two partitions are not set by the firmware or the tools | The update code cannot write outside the application partition; a debugger can | Open: production step to be defined |
| limit 4 | 12.4: recovery | A new firmware that starts but does not work is not replaced automatically | The previous firmware is in the rollback slot and can be installed from the web page, when the new firmware still serves it, or the board is programmed through SWD | Open |
| limit 5 | 12: image check | Images are checked for integrity (CRC), not for authenticity | - | Not asked for by the specification |
| limit 6 | 20.4: hardware tests | No Ethernet frame test; CAN test needs a second node; USB host test needs a change of the cabling (Hardware test firmware, section 6) | - | Open |
| limit 7 | RAM | 258680 of 262144 bytes are reserved by the linker; 87 percent of that are blocks handed out at run time whose use is not known | No size changed; measurement at run time (decision 14) | Open: run the measurement on the hardware, then set the sizes |
| limit 8 | 21.1: operation above 45 W | Needs the electrical and thermal validation named in the specification | Default is the factory configuration; a stored profile above 45 W is accepted up to 100 W and marked on the page | Open: validate, then decide the default |

## Values chosen during implementation

The specification asks for these functions without giving the values. They are proposals and can be changed in `CONFIG.h`.

| Value | Setting |
|---|---|
| Partition sizes: bootloader 32 KB, application 832 KB, test firmware 160 KB | `CFG_PART_*` |
| Installation mark: last 4 KB sector of a firmware slot in the external flash | `fw_store.c` |
| Installation attempts of the bootloader after one reset: 3 | `CFG_BOOT_INSTALL_ATTEMPTS` |
| Bootloader starts the test firmware when no valid application is present | `fw_boot_select()` |
| Bootloader version at offset 0x40 of the bootloader partition | `CFG_BOOT_INFO_OFFSET` |
| Activation string of the test mode `PDNM-HARDWARE-TEST` | `CFG_TEST_MODE_MAGIC` |
| Test region of the EEPROM 0x7F00 - 0x7FFF, test sector of the external flash 0xFFF000 | `CFG_NVM_ADDR_TEST`, `CFG_XSPI_TEST_ADDR` |
| Automatic fault recovery: 3 retries, 5 s delay, largest delay 3600 s, retry counter starts again after 60 s without a fault | `CFG_FAULT_RETRY_LIMIT_DEFAULT`, `CFG_FAULT_RETRY_DELAY_DEFAULT_S`, `CFG_FAULT_RETRY_DELAY_MAX_S`, `CFG_FAULT_RETRY_RESET_MS` |
| Stack measurement every 5 s | `CFG_STACK_SCAN_PERIOD_MS` |

Not verified:

- Run on hardware so far: the production file was programmed with pyOCD through an Atmel-ICE and the application partition read back and compared; after the reset the core ran with the vector table of the application (`VTOR` = `0x08008000`) and no fault recorded. Nothing else has been checked on hardware. See Firmware verification, section 4.
- Bootloader: start, hardware initialisation, validation and start of an image, hand-over to the application.
- Installation from the external flash: erasing and programming the application partition over both flash banks, repetition after a loss of power.
- Test firmware and the change into and out of test mode; that the RAM keeps the boot request word over a reset.
- Protection settings written to an MPQ4242 and their effect.
- Fault recovery of USB-C PD and USB-A ports on real faults.
- MAC address written to the Ethernet controller.
- Front USB-A host path and USB stick update.
- Writing a power profile to an MPQ4242, the reaction of a sink, and that a low enable input restores the factory configuration.
- CAN operation at a bit rate other than the generated one.
- Task stack, heap and pool sizes, which are estimates.
- That a new code generation keeps the two hooks.
