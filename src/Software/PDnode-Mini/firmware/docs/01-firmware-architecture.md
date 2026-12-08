# PDNode-Mini - Firmware architecture

Applies to firmware 1.0.0 for hardware revision 1.0.0 (STM32C5A3VGT6).

## 1. Two parts: generated foundation and application

| Part | Location | Owner |
|---|---|---|
| MCU configuration: clocks, pins, peripherals, FreeRTOS, LwIP, USBX, FileX | `PDnode-Mini.ioc2` | STM32CubeMX2 |
| Generated project: HAL2 initialisation, middleware configuration, CMake files | `PDnode-Mini_cmake/` | STM32CubeMX2, overwritten on every generation |
| Application | `firmware/` | hand-written, never touched by the generator |

The application is attached to the generated project at two points only:

1. `PDnode-Mini_cmake/CMakeLists.txt` includes `../firmware/cmake/firmware.cmake` directly after `enable_language(C CXX ASM)`.
2. The generated `main.c` calls `app_main()` after the generated initialisation.

`firmware/cmake/firmware.cmake` adds the application sources and include paths to the generated target, embeds the web page, corrects the link order of the C library for the thread-safe libc pack and creates the update image after each build. `firmware/cmake/mx2_export_fixes.cmake` holds two corrections of the generated export (FileX path, USBX host/device switches); each one states its evidence and does nothing once the defect is gone.

Peripheral settings (bit timing, bus speed, clock, interrupt priorities, middleware options) are taken from the generated code and are not duplicated in the application. The one exception is the CAN bit timing: when a bit rate is stored in the configuration, `bsp/bsp_can_timing.c` calculates the timing from the kernel clock of the FDCAN at the start; without a stored rate the generated timing is used (see Hardware drivers, CAN bit rates).

## 2. Layers

```
firmware/
|-- app/          start-up sequence, RTOS tasks of the application
|-- boot/         bootloader: start-up, hardware it uses, start of an image
|-- test/         application layer of the hardware test firmware
|-- interfaces/   cli (USB CDC), http (web UI, JSON API, Prometheus), snmp, can
|-- services/     device functions, independent of the interface that uses them
|-- drivers/      one external component each
|-- bsp/          board signals and MCU peripherals on top of the generated HAL2 initialisation
|-- port/         glue required by generated middleware code (PHY binding)
|-- cmake/        integration into the generated CMake project
|-- web/          files of the embedded web interface
|-- tools/        image tool, parameter reference generator, source rule checker
|-- tests/host/   PC-side tests
|-- docs/         this documentation
`-- CONFIG.h      the only configuration file
```

A layer only calls the layers below it:

| Layer | Knows | Does not know |
|---|---|---|
| `interfaces/` | the parameter registry and a few service functions (authentication, firmware reception, log, register diagnostics) | drivers, BSP, hardware |
| `services/` | drivers and BSP | protocols of the interfaces |
| `drivers/` | bus functions of the BSP (I2C, SMBus, XSPI) or callbacks | board wiring, RTOS tasks |
| `bsp/` | generated HAL2 handles (`mx_<peripheral>_gethandle()`), generated pin names | components behind the buses |

### Services

| Service | Responsibility |
|---|---|
| `param` | Global parameter registry: the single access point of all interfaces (see Application API) |
| `settings`, `nvm_store` | User configuration and record storage in the EEPROM. Readers take a copy (`settings_get`) or hold the configuration for a short access (`settings_lock` / `settings_unlock`) |
| `identity` | Factory information: serial number, MAC address, hardware revision |
| `calibration` | Calibration coefficients, raw and calibrated readings, factory calibration |
| `auth` | Password protection of the web interface: password hash, sessions |
| `health` | Health flags and their history, task list with the free stack of every task of the scheduler, task supervision for the watchdog |
| `fault_recovery` | Recovery after a port fault: manual or automatic with retry limit and delay; used by `pd_ports` and `usba_ports` |
| `diag` | Register read-out of the PD controllers, the PAC1720 and the Ethernet PHY for the diagnostics of the web page and the command line |
| `syslog` | Event log in RAM |
| `pd_ports` | USB-C PD ports: enable outputs, start-up state, MPQ4242 status and advertised objects, stored power profiles and protection settings and their upkeep, fault recovery, VBUS measurement |
| `usba_ports` | Rear USB-A ports: enable, start-up state, fault and fault recovery, PAC1720 configuration, measurement and limits |
| `power_mon` | Supply voltage and current, CAN supply current, management VBUS, analog multiplexer |
| `measurement_log` | Once-per-second copies of central acquisition caches, queued background writes into seven independent flash rings, bounded history reads and CSV conversion |
| `can_bus` | CAN connector supply, termination, device detection, connector indicator, bit rates, error state and bus-off recovery |
| `net` | LwIP and Ethernet bring-up, address settings, mDNS, link state |
| `usb` | USB role switching, CDC ACM transport, memory stick |
| `fw_update` | Firmware reception, image store, installation request (`fw_install`); validation and installation functions of the bootloader (`fw_boot`) |

## 3. One access path for every interface

Every value that can be read or changed from outside is one row of the parameter table (`services/param/param_table.c`). The web UI, the USB command line, CAN, SNMP and the Prometheus endpoint translate their protocol into parameter accesses and contain no device logic. A new parameter is added in one place and appears on all interfaces.

Hardware is accessed by exactly one service per component. Interfaces never start a measurement: they read the result of the last measurement cycle of the power task. The register diagnostics (`services/diag`) are the exception: they read the registers of a device at the moment of the request.

A value has one of two origins, and the parameter name says which: measured by the board (`in.*`, `usba.voltage`, `usba.current`, `pd.measured_*`) or reported by a controller (`pd.contract_*`, `pd.advertised*`). A value whose source cannot deliver it is reported as "not available" on every interface and never as 0 (see Application API).

## 4. FreeRTOS tasks

The original application tasks, stacks, mutexes and queues remain statically allocated. The measurement logger's 640-word stack, task control block, mutex and 64-sample queue use the existing FreeRTOS heap because static SRAM is almost fully reserved. Priorities and stack sizes are in `CONFIG.h`, section B1. No existing heap, pool or stack was reduced.

| Task | Priority | Stack (words) | Function |
|---|---:|---:|---|
| supervisor | 12 | 384 | Watchdog, heartbeat LED, restart requests, uptime. Period 20 ms |
| power | 10 | 640 | Start-up of the power hardware, then every 250 ms: supply, PD ports, USB-A ports, configuration storage, firmware installation |
| can | 9 | 640 | CAN protocol, status broadcast, CAN supervision |
| usb | 8 | 1024 | USBX start, role switching, memory stick. Period 50 ms |
| net | 7 | 768 | LwIP and Ethernet start, link supervision |
| http | 6 | 1536 | Web page, JSON API, Prometheus endpoint |
| snmp | 6 | 1024 | SNMP agent |
| cli | 5 | 1024 | Command line on USB CDC |
| measure-log | 4 | 640 | Recover flash sector headers, drain the acquisition queue, commit raw records; sleeps during flash busy time and between channels |

The middleware packs create further tasks of their own (LwIP TCP/IP thread and Ethernet workers, USBX threads); their settings come from STM32CubeMX2.

The stack sizes are estimates and are not reduced on estimates. The free stack of every task, the FreeRTOS heap, the LwIP heap and receive buffers and the USBX pool are measured at run time and reported (RAM budget, section 4); the sizes are set after that measurement on the hardware.

The MCU flash holds three images built from this source tree: bootloader, application and hardware test firmware (Internal flash layout; Hardware test firmware). The tasks above are those of the application.

### Shared resources

| Resource | Protection |
|---|---|
| I2C1 bus | recursive mutex in `bsp_i2c`; held across "select multiplexer channel, then talk to the device" |
| I2C2 / SMBus | mutex, transfer completion by semaphore from the interrupt |
| External flash | mutex in the W25Q128JV driver |
| Measurement ring state and history readers | Logger mutex; bounded pages are copied before any network send. Acquisition uses a zero-wait queue send and never takes this mutex |
| EEPROM records | mutex in `nvm_store` |
| Configuration, port state, measurements, update state, sessions | one mutex per service; readers get a copy |
| CAN reception | queue from the interrupt to the CAN task |
| USB console output | stream buffer |

## 5. Start-up sequence

1. Reset, generated start-up code and HAL2 initialisation (`mx_system.c` and the generated peripheral files).
2. `app_main()` before the scheduler starts:
   `bsp_system_init` (time base, reset cause) -> `bsp_gpio_init` (all outputs to their inactive level before they become outputs: USB-A outputs off, CAN supply off, termination off, resets released) -> I2C, SMBus, ADC, CAN objects -> flash driver -> USB role -> log, EEPROM store, configuration defaults, authentication, measurement and port services, update service.
3. The supervisor and power tasks are created and the scheduler starts.
4. Power task: load the configuration from the EEPROM -> factory information -> calibration -> password record -> probe the external flash -> MCP23017 and TCA9548A (PD port enables from the configuration) -> USB-A ports (enables from the configuration) -> create the CAN, USB, network, HTTP, SNMP and command line tasks.
5. CAN task: CAN supply and termination from the configuration, start of the controller. Network task: PHY reset and identification, LwIP, DHCP or static address, mDNS. USB task: clock recovery, USBX, role selection.

The MCP23017 keeps its outputs while the MCU restarts, so PD ports that were on stay on across a firmware restart.

The power task starts the measurement logger after the other application tasks. After each central acquisition pass, `measurement_log_capture()` copies the cached measured values when the one-second deadline has elapsed. It performs no flash operations and no independent hardware polling. The writer operates even with every management interface disconnected. See [Measurement logging](19-measurement-logging.md) for scheduling, power-loss recovery and memory accounting.

Defaults of a new or factory-reset unit: PD ports enabled with the factory configuration of the controllers (45 W), USB-A outputs off, CAN supply off, CAN termination on, DHCP on.

The state of a port after a start follows `pd.startup` / `usba.startup` (off, on, or the state it had when it was last switched). A port in the mode "stored profile" gets its power profile written again by the power task after every start of its controller.

The power task writes the connection and the contract of every PD port to the event log when they change: "PD port 2: device connected", "PD port 2: contract PDO2 fixed 9.00 V 3.00 A 27.00 W" (for a PPS object without the voltage, which the controller does not report), "PD port 2: contract ended" when the device stays connected without a contract, and "PD port 2: device removed". The values are the contract the controller reports, not measurements.

## 6. Configuration

`firmware/CONFIG.h` is the only configuration file:

| Part | Content |
|---|---|
| A | User configuration: identity, factory defaults of ports, network, CAN, update behaviour, indicators, password rules |
| B | Firmware tuning: tasks, periods, time-outs, buffers, firmware store, EEPROM memory map |
| C | Hardware description (schematic and datasheet values) - not to be changed without a board change |
| D | Derived values and compile-time consistency checks |

Values in part C carry a source tag: schematic, datasheet, generated code, measured during bring-up, or "no local datasheet copy available".

## 7. What is not implemented

See `README.md` in this folder for the list of specification items that are not implemented and of everything that has not been verified on hardware.
