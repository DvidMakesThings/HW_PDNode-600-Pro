# PDNode-Mini - Firmware verification

This document separates what has been verified from what has not. State: 2026-12-07, firmware 1.0.0.

| Level | State |
|---|---|
| 1. Build of the complete firmware | Done, with one condition (section 1) |
| 2. PC-side tests of the hardware-independent code | Done: 351 checks, all passing (section 2) |
| 2a. Web interface in a browser environment against a stand-in for the device | Done (section 2) |
| 3. Checks of the generated configuration | Done by reading the generated code (section 3) |
| 4. Tests on the hardware | **Not done.** Procedures and expected results are listed in section 4 |

Nothing in this firmware has been run on a PDNode-Mini board. The hardware bring-up tests that preceded this firmware were made with separate test code and say nothing about this code.

## Measurement logging verification, 2026-12-08

The application, bootloader and hardware test firmware build successfully with GNU Arm 14.3.1. The application reserves 261648 bytes of SRAM including the existing main stack and C heap; [RAM budget](17-ram-budget.md) gives the current figures. The change was not flashed to hardware.

`tests/host/run_tests.py` passes **409 checks**: measurement store 18, measurement service 14, shared flash driver 7, SHA 8, conversions 85, NVM 82, firmware update 67, CAN 16, CAN firmware transfer 18, SNMP 23, HTTP 71. New coverage includes byte-level interrupted header/record commits, partially erased sectors, complete ring wrap, reboot recovery, independent flash regions, raw values, missing fields, fixed export snapshots, queue overflow, stale measurements, large/malformed cursors and history authentication. Existing firmware update tests remain passing.

`python firmware/tests/host/test_outputs.py` passes eight Chromium browser checks using simulated measurements: seven graphs, independent axes, smoothing/gaps without mutation, explicit unavailable PD measurements, unchanged output controls, chronological multi-page CSV assembly, cancellation without a partial download, and mobile layout without horizontal overflow or script errors. Optional argument: screenshot output directory. This needs the Python Playwright package and its Chromium runtime.

These host results do not validate physical flash brownouts, scheduling latency, runtime stack/heap margin or long-duration operation on the board. The hardware procedure is in [Measurement logging](19-measurement-logging.md). The older figures and verification status below describe the preceding implementation.

## 1. Build

Toolchain: GNU Arm toolchain 14.3.1 from the STM32Cube bundle, CMake presets of the STM32CubeMX2 export. Only the release configuration is built; it is compiled with `-Os -g`, so the ELF files hold the debug information.

```
cd PDnode-Mini_cmake
cmake --preset release_GCC_STM32C5A3VGT6
cmake --build --preset release_GCC_STM32C5A3VGT6
```

`python firmware/tools/build.py build` runs these steps with a versioned build directory, `build/PDNMINI_vXYZ_release/`: [Internal flash layout](16-internal-flash-layout.md), section 7. Use `python build.py clean-build-flash` from `firmware/tools/` to clean, build and program all partitions through SWD.

| Build | Result |
|---|---|
| Export as generated (HAL drivers and device pack 2.1.0, `USE_HAL_ETH_REGISTER_CALLBACKS` 0); kept for reference, no longer the state of the repository | All application files compile. One middleware file does not: `middleware/lwip/interfaces/ethernet/eth_interface_freertos.c` of the LwIP pack 2.5.1. It needs the register-callback functions of the Ethernet driver, which are compiled only with `USE_HAL_ETH_REGISTER_CALLBACKS` = 1, and the member `vlan_tag` of `hal_eth_tx_pkt_config_t` and `hal_eth_rx_cb_pkt_data_t`, which HAL 2.1.0 does not have (its members are `vlan_tag_id` and `vlan_tag_ids`). The project does not link in that state. |
| Export in the repository: generated code of 2026-12-06 with the sources of HAL drivers and device pack 2.2.0 and the values of `PDnode-Mini.ioc2` copied in by hand (`USE_HAL_ETH_REGISTER_CALLBACKS` 1, `USE_HAL_HCD_USER_DATA` 1, `configUSE_TRACE_FACILITY` 1, `UX_MAX_DEVICES` 2, `UX_MAX_ED` 8, I2C2 timing `0xC021080D` for 400 kHz) | Builds and links without errors and without warnings in the application code (`-Wall -Wextra -Wshadow`). Vendor packs and STM32CubeMX2 code are compiled with `-w`, and their `#pragma message` deprecation notes are removed through renamed-pragma copies in the build folder (`pdnm_quiet_vendor_sources()` in `cmake/firmware.cmake`); the compiled code is unchanged, so a build prints only its progress lines. Every figure and every output file named in the documents comes from this build |

Sizes of this build:

| Image | Flash bytes | Partition (without image header) | RAM reserved by the linker (data + bss) |
|---|---:|---:|---:|
| Bootloader | 10872 | 32768 | 2988 |
| Application | 262896 | 851904 | 258680 of 262144 |
| Test firmware | 97872 | 163776 | 173200 |

The RAM figure is what the linker reserved, not what is used; in the application 87 percent of it are memory blocks handed out at run time (FreeRTOS heap, USBX pool, LwIP pools, task stacks). The breakdown is in [17-ram-budget.md](17-ram-budget.md).

Checked on the output files with a script: the production file covers 0x08000000 - 0x080FFFFF without overlapping data; the bootloader carries its information word at 0x08000040; the image headers at the end of the application and of the test firmware partition are valid, name the address of their partition and their CRC matches the content of the partition; the update image is identical to the content of the application partition and its header to the header in the partition; the ELF files hold debug information.

## 2. PC-side tests

The firmware sources are compiled unchanged with a PC compiler and linked with stand-ins for FreeRTOS, LwIP, EEPROM, flash memories and the board support package. Location: `firmware/tests/host/`.

```
python firmware/tests/host/run_tests.py        # all tests
python firmware/tests/host/run_tests.py -v     # every check listed
python firmware/tests/host/run_tests.py http   # one test
```

Requirements: Python 3 and clang or gcc. Expected result: every test reports `ok`, last line `All tests passed.`, exit code 0.

| Test | Code under test | Checks | What is checked |
|---|---|---:|---|
| `sha` | `services/auth/sha256.c` | 8 | SHA-256 and PBKDF2-HMAC-SHA-256 against published test vectors |
| `conv` | `drivers/mpq4242/`, `drivers/pac1720/pac1720_conv.c`, `bsp/bsp_can_timing.c` | 86 | Coding and decoding of the power data objects of the MPQ4242 and their limits; coding of its protection settings; conversion of the PAC1720 registers and limits for every range and sample time; CAN bit timing: exact rates found, rates that cannot be made exactly are refused, sample points |
| `nvm` | `settings`, `nvm_store`, `calibration`, `identity`, `auth` | 70 | Blank EEPROM gives defaults; delayed write; alternation of the two copies; a damaged copy and an interrupted write fall back to the previous record; a shorter record of an older firmware loads with defaults for new members; calibration arithmetic and limits; factory reset keeps serial number, factory calibration and password record; password never stored in clear text; login throttle, sessions and expiry; reserved EEPROM regions stay untouched |
| `fw` | `fw_update`, `fw_store`, `fw_install`, `fw_boot`, `tools/mkimage.py` | 67 | Image made by the tool is accepted; file name rules of the USB stick; flash is only programmed after erase; neighbour slots untouched; busy and abort handling; installation request: rollback slot holds the running firmware, installation mark written as pending, one restart, the application does not write the MCU flash; bootloader: starts only a partition with a valid image header, installs a pending mark, programs only the application partition, stores the result in the mark and does not install a finished mark again; an installation interrupted by a loss of power leaves no application that would be started and is repeated; the application reports the result and removes the mark; a slot damaged after reception fails before the restart or is refused by the bootloader, which keeps the application; corrupted, truncated, over-long and foreign-product images are rejected and not offered for installation; test firmware started on request and when the application is damaged |
| `can` | `interfaces/can/can_proto.c`, `param.c` | 16 | GET and SET of numbers, range and unknown-parameter errors, text read and write in pieces with Classic and CAN FD frame sizes (including texts that end on a piece boundary, empty and over-long texts), status broadcast content |
| `canfw` | `interfaces/can/can_proto.c` | 18 | Firmware transfer: begin, 600 Classic frames with sequence wrap, writing in blocks, repeated and skipped frames, wrong length field, end, abort, CAN FD transfer, restart by a second begin, flash error, invalid size |
| `snmp` | `interfaces/snmp/snmp_agent.c`, `param.c` | 23 | BER coding of all types; Get, GetNext walk order, GetBulk; SNMPv1 and v2c error and exception behaviour; community check; Set with type and range errors; malformed messages; message size limit |
| `http` | `interfaces/http/http_server.c`, `param.c`, `auth.c` | 63 | Files of the web interface, their cache handling (tag, 304), selection of parameters in `/api/params` and `/api/meta`, JSON API, parameter write; Prometheus output (units, labels, counters, health flags, no secrets); every request refused without login when protection is on, including the firmware upload before any data is taken; login, cookie handling, foreign tokens, session expiry, logout, password change, Basic authorization for `/metrics`, throttle; oversized header |

Result of the last run (2026-12-07): `sha` 8, `conv` 86, `nvm` 70, `fw` 67, `can` 16, `canfw` 18, `snmp` 23, `http` 63 - 351 checks passed, 0 failed.

Added since the first version of this document: a value that is not available is reported as such on every interface and never as 0 (`can`: status 6 and the markers of the status broadcast; `snmp`: noSuchInstance, skipped in a walk; `http`: `null` in JSON, no sample in the metrics); upgrade of a version 1 configuration record (`nvm`); the page is sent gzip-compressed and refused with 406 for a client without gzip (`http`).

Limits of these tests: they do not cover the drivers, the BSP, the start-up sequence, RTOS timing, stack usage, LwIP, USBX or FileX. The `fw` test runs the code of the bootloader that validates, installs and selects an image (`fw_boot.c`) against stand-ins for both flash memories; the start-up code of the bootloader and the start of an image (`boot/boot.c`) are not covered. The parameter table used by the `can`, `snmp` and `http` tests is a small test table, not the product table.

Further checks:

| Check | Result |
|---|---|
| CRC of the image tool against the CRC-32/MPEG-2 check value | 0x0376E6E7, as specified |
| Scripts of the web interface | pass `node --check` |
| Source rules (`tools/check_style.py`): Doxygen block on every function, ASCII only, layout | 153 files checked, 0 problems |
| `tools/gen_param_reference.py --check` | parameter reference matches the table |

### Web interface in a browser

The files of `firmware/web/` were run in Chrome on a PC against a small program that serves them and answers `/api/meta`, `/api/params`, `/api/set` and `/api/log`. Its parameters are those of the parameter table; the values are invented and include values that are not available (`null`) and negative currents. Checked: all six pages are built and filled without a script error and were looked at in desktop and narrow width; a value that is not available is shown as "--" and not as 0; currents are shown as magnitudes; Save profile writes a power data object with one request in the order type 0, voltage, lowest voltage, current, type and then `pdlib.apply` after the confirmation; Apply to the selected ports, the choice of what a PD port offers and the link to the Advanced options page send or show what is documented; the fault history shows the recorded cause.

This shows that the pages work against the documented API. It does not show the login, the firmware upload or that the firmware delivers these answers on the hardware; the JSON output of the firmware is covered by the `http` test with the test table.

## 3. Generated configuration

Checked by reading the generated code in `PDnode-Mini_cmake/generated/`:

| Item | Finding |
|---|---|
| LwIP | `LWIP_IGMP` 1, `LWIP_MDNS_RESPONDER` 1, `MEMP_NUM_SYS_TIMEOUT` 17, `MEMP_NUM_UDP_PCB` 4 |
| USB clock recovery | CRS generated with USB as synchronisation source and automatic trimming; started by the firmware |
| FDCAN | Global filter passes non-matching frames to FIFO 0; FIFO 0 new-message interrupt enabled |
| Thread-safe C library | Lock functions are taken from the pack; the link order is corrected in `firmware.cmake`. The pack warns that `configUSE_NEWLIB_REENTRANT` is 0 in the generated `FreeRTOSConfig.h` |
| Random number generator | Generated and initialised; used for salts and session tokens |
| Hash peripheral | Not enabled; SHA-256 is calculated in software |
| Watchdog | Period 131072 ms |
| I2C2 timing | `0xC021080D`, 400000 Hz, in `PDnode-Mini.ioc2` and in `mx_i2c2.c` as the specification asks. The value in `mx_i2c2.c` was copied in by hand |
| FDCAN bit timing | Generated default 500 kbit/s nominal, 2 Mbit/s data at 144 MHz; transmitter delay compensation not enabled |
| USBX host limits | Export in the repository: `UX_MAX_DEVICES` 127, `UX_MAX_ED` 80. `PDnode-Mini.ioc2` holds 2 and 8 for one memory stick (RAM budget, section 4); in effect after the next code generation. `UX_ENABLE_MEMORY_STATISTICS` is a compile definition of `firmware.cmake` |
| FreeRTOS trace facility | Export in the repository: `configUSE_TRACE_FACILITY` 0. `PDnode-Mini.ioc2` holds 1; needed for the stack measurement of the middleware tasks |
| Linker script | `user_modifiable/Device/STM32C5A3VGT6/stm32c5a3xg_flash.ld` is changed at the first CMake configuration by `mx2_export_fixes.cmake` (Internal flash layout, section 7) |
| USBX | `UX_DEVICE_SIDE_ONLY` and `UX_HOST_SIDE_ONLY` generated together; corrected in `mx2_export_fixes.cmake` |
| Regeneration | The application hooks are present in `CMakeLists.txt` and `main.c`. That a new generation keeps them could not be tested from here |

## 4. Hardware test procedures (not yet performed)

Preconditions: board supplied with 18 V, production file (bootloader, application, test firmware) programmed over SWD, USB serial console connected. Before the first power-up with this firmware, disconnect loads from the outputs: the firmware switches power outputs.

| No. | Procedure | Expected result |
|---:|---|---|
| 0 | `python firmware/tools/build.py flash`, then read the flash back with the debugger | Programming and verification without error; the application starts (step 1). Shows that the bootloader starts, validates the application and hands over |
| 1 | Power up, open the console, `log` | Start message with version and reset cause; "configuration loaded" or "no valid configuration"; no error entries. `get fw.boot_version`: 1.0.0 |
| 2 | `get sys.health` | 0 on a healthy board with a stored configuration (256 before the first configuration write) |
| 3 | Heartbeat LED | 1 s on, 1 s off |
| 4 | `status` | Supply voltage about 18000 mV, plausible current, `in.pgood` 1; `get pd.present`: 1 for the four ports that are switched on |
| 5 | `set pd.enable.1 0`, `set pd.enable.1 1` | Port 1 loses and regains VBUS; state survives `reboot` |
| 6 | Attach a PD sink to each port | `pd.attached` 1; `pd.measured_voltage` within the tolerance of `pd.contract_voltage`; `pd.contract_power` plausible for the sink; `pd.measured_current` and `pd.measured_power` "not available" |
| 6a | Switch a port off (`set pd.enable.1 0`), `get pd.contract_power.1` | "not available", not 0; `pd.comm_ok.1` 0; no `pd_comm` flag |
| 6b | Power profile: on the Port setup page change the current of object 1 of one port, Apply | `pd.profile_state` 1; `pd.advertised1` shows the new object; the sink negotiates again. After a restart the profile is in effect again. Back to "factory configuration", Apply: the controller is restarted and reports its factory objects (this relies on the controller reloading its configuration when its enable input is low, which has not been verified) |
| 6c | Profile above 45 W on one port with a 100 W sink and an electronic load | Only after the thermal behaviour of the board has been assessed; this is the validation the 45 W default waits for |
| 7 | `set usba.enable.1 1`, load the port | `usba.voltage` about 5000 mV, `usba.current` follows the load; default after factory reset is off |
| 7a | Set `usba.current_high.1` below the load current | `usba.limit_status.1` not 0, health flag `usba_limit`, `usba.limit_events.1` counts; clears when the limit is raised |
| 8 | Short a USB-A port briefly | `usba.fault` 1, health flag 32, fast heartbeat. With fault recovery manual (default) the port stays off, `usba.fault_state` shows the latched state, and the port comes back with `set usba.fault_clear.<n> 1` or by switching it off and on |
| 8a | `set usba.fault_recovery.1 1`, short the port again, remove the short | The port is switched on again after `usba.fault_retry_delay`; `usba.fault_retries` counts. With the short left in place the port stays off after `usba.fault_retry_limit` retries |
| 8b | The same with a USB-C PD port (`pd.fault_recovery`), fault made with an overload | Port restarted after the delay; latched after the retry limit; `pd.fault_clear` releases it |
| 8c | Port setup page: change one protection setting of a PD port (for example the over-temperature warning), Apply; restart | `pd.prot_state` 1; the register of the controller on the Diagnostics page holds the value; in effect again after a restart. Back to "factory configuration": the controller is restarted and holds its factory values |
| 9 | Connect Ethernet | Link LED on; log shows link and address; web page opens at the address and at `pdnode-mini.local` |
| 10 | Web page: switch outputs, change the label, restart | State and label kept |
| 11 | Set a password, enable protection, reload | Login form; API refused without login; `/metrics` asks for Basic authorization |
| 12 | `snmpwalk` of the device tree | Objects as in the parameter reference |
| 13 | Scrape `/metrics` with Prometheus | Target up, metrics as documented |
| 14 | CAN: send a GET for `in.voltage` from a CAN adapter | Response as in the CAN protocol; status broadcast every second; `can.peer` 1 |
| 14a | `set can.nominal_bitrate 250000`, `reboot`, adapter at 250 kbit/s | `sys.restart_required` 1 before the restart; afterwards `can.active_nominal_bitrate` 250000, `can.bitrate_fallback` 0, communication at the new rate |
| 14b | Disconnect the bus while the unit transmits (bus-off), reconnect | `can.bus_off` 1, then 0; `can.recoveries` counts |
| 15 | `set can.termination 0/1`, `set can.supply 1` | Termination measurable on the bus (about 60 ohm with a second terminator, 120 ohm alone); supply on the connector, `can.current` follows the load |
| 16 | Detach the management USB-C cable, plug a FAT stick with `PDNMINI_Firmware_vXYZ.bin` into the front USB-A | Web page: role host, stick mounted; the image is stored and installed, the unit restarts with the new version; plugging the same stick in again installs nothing |
| 17 | Upload an image on the web page, Install | Device restarts; after about the time of an erase and a copy of the image the application starts; `sys.fw_version` is the new version; `fw.result` 0; log entry of the installation; rollback slot holds the previous version; `fw.boot_version` unchanged |
| 18 | Install, and remove the supply while the bootloader copies (1 to 5 s after the restart) | After power-up the bootloader repeats the installation; the new version runs; `fw.result` 0 |
| 18a | Read the flash with the debugger before and after an installation | Bootloader partition (0x08000000 - 0x08007FFF) and test firmware partition (0x080D8000 - 0x080FFFFF) unchanged |
| 19 | Install the rollback slot | Previous version runs again |
| 19a | Erase the application partition with the debugger, reset | The test firmware answers on the USB console (`info`) |
| 20 | Interrupt an upload (close the browser) and a CAN transfer (stop sending) | Running firmware unaffected; download slot shows no version |
| 21 | Calibrate the supply voltage (Calibration specification), `mfg calstore`, `factory` | Calibration kept after the factory reset |
| 22 | Watchdog: halt a supervised task with the debugger and let the others run | `task_stalled` in the log, reset after the watchdog period, `sys.reset_cause` 8 |
| 23 | Let the device run for 24 h with all interfaces polled | No reset, no error entries. Read `sys.heap_min_free`, `sys.task_stack_free` of every task, `usb.pool_min_free`, `net.heap_max_used`, `net.pbuf_max_used`; each block keeps more than 25 percent unused (RAM budget, section 4) |
| 24 | Diagnostics page: read the registers of a PD controller, the PAC1720 and the PHY; pull the I2C lines of one PD port low | Registers shown; the port reports "not available" and `pd_comm`; the fault history shows count and time |
| 25 | Lost password: `auth off`, `passwd <new password>`, `auth on` on the USB console | Web interface reachable with the new password |
| 26 | `testmode PDNM-HARDWARE-TEST <password>` on the USB console | The serial port disappears and comes back; `info` answers `firmware=test`. Shows that the RAM keeps the boot request word over a reset |
| 27 | `test all` in the test firmware, with a second CAN node and a memory stick | `RESULT` line for every test, `SUMMARY`; see Hardware test firmware, section 4 |
| 28 | `auth <password>`, `test eeprom-write`, `test xspi-write`; `exit`; `status` | Both pass; the application starts with its configuration, calibration and firmware slots unchanged |
| 29 | `test wdg` in the test firmware, wait for the reset, `test wdg` | The test firmware is running again and reports the watchdog as reset cause |

Step 23 also answers the open questions of the stack sizes and of the heap and pool sizes, which are estimates.

## 5. Known open points found during verification

See `README.md`, sections "Required in STM32CubeMX2" and "Limits".
