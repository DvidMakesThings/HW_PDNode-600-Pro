# PDNode

## Managed USB-C PD power distribution for compact 10-inch racks

![Hardware Development Status](https://img.shields.io/badge/hardware-Prototype%20pending-orange)
![Firmware Development Status](https://img.shields.io/badge/firmware-Early%20development-orange)
![Validation Status](https://img.shields.io/badge/validation-Planned-blue)

## Project update

**The original PDNode-600 Pro specifications cannot be carried forward.** Prototyping showed that a suitable power supply could not fit within the available space in the 10-inch enclosure. I'm sorry for the change of plans; these physical constraints required a revised design.

The PDU is now being developed in two forms:

- **PDNode-Mini:** the headless version, designed for remote control and monitoring without a local display. Mini is the design currently being implemented.
- **PDNode-Pro:** a planned version with an integrated display and capacitive touch control. It will follow revised specifications rather than the original Pro specification.

**PDNode-Mini integrates all control, power conversion, monitoring, and interfaces on one PCB.** It combines four USB-C PD outputs rated up to 100 W each with auxiliary USB-A power, Ethernet, and CAN connectivity. Planned remote management includes an HTML web interface, CAN, SNMP, and Prometheus metrics.

The **schematic and PCB layout are complete**. The first prototype is expected to arrive at the **end of November 2026**. Firmware is in early development; hardware bring-up, functional testing, and load and thermal validation follow prototype arrival.

## Connections and power

### Back panel

| Connection | Capability |
|---|---|
| 4 x USB-C PD outputs | Up to 100 W per port, with individual power stages and port enable control |
| 2 x USB-A power outputs | 5 V, 500 mA per port, with individual switching and power monitoring |
| RJ45 CAN | CAN interface with switchable termination, switchable 24 V V_CAN power, and power monitoring |

The rear RJ45 is the CAN connection. The separate front RJ45 is Ethernet.

### Front panel

| Connection | Capability |
|---|---|
| Ethernet | 100 Mbps network interface for management and monitoring |
| USB-C FS | USB 2.0 Full Speed device connection |
| USB-A FS | USB 2.0 Full Speed host connection for firmware updates from a USB flash drive; also a third 5 V, 500 mA USB-A power source when USB-C is disconnected |

The two front USB connectors **share one USB data pair**. USB-C attachment controls the data multiplexer and the USB-A power switch:

- **USB-C connected:** data is routed to USB-C and the unit operates in device mode. Front USB-A host power is disabled.
- **USB-C disconnected:** data is routed to USB-A and the unit operates in host mode. USB-A data use is intended only for firmware updates from a USB flash drive. The port can also power a 5 V, 500 mA device.

USB host/device handling and flash-drive firmware updates are part of the firmware work still to be implemented and validated.

### Power distribution

The board takes **24 V DC** through a fused input. Four onboard SC87580Q buck-boost PD stages supply the rear USB-C ports. Separate regulators generate the local 5 V and 3.3 V supplies. Input-current sensing, bus-voltage sensing, power-good signals, and reset supervision support system monitoring and bring-up.

**Total system power tops out at approximately 450 W.** The four USB-C PD outputs are rated up to **100 W per port** (400 W combined). The total system budget also covers auxiliary loads and conversion losses; usable output limits will be confirmed through load and thermal testing.

## Integrated hardware

The Rev. 1.0.0 manufacturing documentation specifies a **188.0 x 151.5 mm, six-layer PCB** with controlled impedance and assembly on both sides.

| Function | Implementation |
|---|---|
| Main controller | STM32C5A3VGT6; the firmware target is configured for a Cortex-M33 at 144 MHz |
| Storage | W25Q128JVPIQ external flash and AT24C256C I2C EEPROM |
| USB-C PD | Four SC87580Q power stages with individual enable control, VBUS sensing, current-sense shunts, and NTC temperature-sensing networks |
| Port management | TCA9548A I2C switch and MCP23017 GPIO expander |
| Analog monitoring | CD74HC4067 multiplexer and buffer for PD-output and 24 V bus-voltage measurements |
| Rear USB-A | AP22653 current-limited power switches and PAC1720 dual-channel monitoring |
| Ethernet | KSZ8081 RMII PHY and RJ45 connector |
| Front USB | FSUSB42 data multiplexer, USB-C attachment detection, and switched USB-A host power |
| CAN | TCAN1044A CAN-FD-capable transceiver, switchable termination, and switched 24 V V_CAN output with INA190 current sensing |
| Local power | AOZ1268-based 5 V and 3.3 V regulators, input-current measurement, and power-good logic |
| Debug and recovery | SWD connector, reset button, reset supervision, and status indicators |

<img src="src/HardwareDesign/PDNode_Mini/1.0.0/Images/PDNode-Mini_100%20_TOP.png" alt="PDNode-Mini Rev. 1.0.0 integrated PCB, top view" width="800">

## Development roadmap

Status legend: ✅ Completed / 🟠 Ongoing / 🔵 Planned

Statuses below describe the design files and current implementation. Completed design work does not imply completed prototype validation. Dates beyond the first prototype arrival remain to be determined after bring-up.

### Hardware and mechanical work

| Milestone | Status | Scope / next step |
|---|---|---|
| Integrated schematic | ✅ Completed | PDNode-Mini Rev. 1.0.0 |
| PCB layout | ✅ Completed | Six-layer integrated board |
| Manufacturing package | ✅ Completed | Gerbers, BOM, placement files, and released manufacturing documentation are present |
| Mechanical documentation | ✅ Completed | PCB STEP model and top enclosure, bottom enclosure, and heatsink drawings are present; physical fit remains to be tested |
| Test-point access list | ✅ Completed | 83 documented access entries for bring-up and diagnostics; physical access still needs verification |
| First prototype | 🟠 Ongoing | Expected at the end of November 2026 |
| Hardware bring-up | 🔵 Planned | Assembly inspection, rails, references, reset behavior, MCU, and interfaces |
| Enclosure and heatsink integration | 🔵 Planned | Connector alignment, mounting, clearances, thermal contact, and cooling |
| Hardware revisions and production optimization | 🔵 Planned | Resolve findings from prototype testing |
| Final documentation and release package | 🔵 Planned | Record validated ratings, test results, firmware, and operating instructions |

## Firmware: planned development and functionality

### Current implementation

The [Mini firmware project](src/Software/PDnode-Mini/PDnode-Mini_cmake/) contains STM32CubeMX-generated initialization, STM32 HAL drivers, CMSIS, and FreeRTOS configuration. The build files use CMake and Ninja with an Arm GCC configuration and the `debug_GCC_STM32C5A3VGT6` preset.

Peripheral initialization is present for Ethernet, FDCAN, I2C/SMBus, USB FS host and device, XSPI, ADCs, GPIO, and timers. The application entry point currently calls system initialization and enters an empty loop; the generated FreeRTOS application hook does not yet create application tasks. This is the starting point for the Mini firmware, not a completed management application.

### Planned functionality

The following features are planned for the firmware. They describe the intended behavior of the remotely managed Mini; implementation and validation are still pending.

| Feature | Planned functionality |
|---|---|
| HTML web interface | Browser-based remote control, configuration, live status, and monitoring |
| CAN integration | Remote control and status exchange over CAN, including termination and V_CAN power control |
| SNMP integration | Integration with network management and monitoring systems |
| Prometheus metrics | A metrics endpoint exposing power, temperature, operating status, and fault information for Prometheus collection |
| Power monitoring | Voltage, current, and consumption monitoring using the board's available sensing paths, with calibration and limit checking |
| Thermal monitoring | Temperature monitoring using the onboard sensing networks, with thermal status and limit checking |
| Safety and shutdown modes | Individual-output and system-wide output shutdown modes for excessive consumption, overtemperature, or detected thermal runaway, with fault reporting and controlled recovery |
| DHCP and mDNS | Automatic IP address assignment through DHCP and local discovery at `pdnode.local` through mDNS; the HTML interface is intended to be reachable at `http://pdnode.local/` |

Protection thresholds, shutdown timing, and recovery conditions will be defined and validated during firmware development and load and thermal testing.

### Planned development

| Workstream | Status | Scope / next step |
|---|---|---|
| Firmware foundation | 🟠 Ongoing | Generated MCU configuration, peripheral initialization, build configuration, and FreeRTOS integration; build and board bring-up validation remain |
| Application tasks and system supervision | 🔵 Planned | Startup sequencing, task structure, heartbeat, health checks, fault handling, and recovery |
| I2C port management | 🔵 Planned | TCA9548A channel selection, MCP23017 control, bus recovery, and per-port enable handling |
| PD controller integration | 🔵 Planned | SC87580Q communication, port state, configuration, and fault handling |
| Measurement and calibration | 🔵 Planned | ADC and analog-mux acquisition, input and CAN current sensing, PAC1720 readings, scaling, and calibration |
| Persistent configuration | 🔵 Planned | External flash and EEPROM drivers, settings storage, and recovery from invalid data |
| Ethernet management | 🔵 Planned | PHY/link handling, DHCP, mDNS discovery at `pdnode.local`, HTML remote control, and telemetry/status reporting |
| SNMP integration | 🔵 Planned | Management and monitoring integration; not implemented in the Mini application |
| Prometheus integration | 🔵 Planned | Metrics endpoint, measurement and status export, and validation with a Prometheus collector |
| Thermal monitoring | 🔵 Planned | Temperature acquisition, calibration, thermal limits, and detection of unsafe temperature rise |
| Safety and shutdown modes | 🔵 Planned | Consumption limits, thermal-runaway handling, individual-output and system-wide output shutdown, fault reporting, and controlled recovery |
| CAN communication | 🔵 Planned | Message handling, termination control, V_CAN switching and monitoring, and bus-error recovery |
| USB-C device mode | 🔵 Planned | Device enumeration and management/service behavior |
| USB-A firmware updates | 🔵 Planned | Host-mode flash-drive access, update validation, programming, and recovery from interrupted updates |
| USB role switching | 🔵 Planned | Coordinate host/device software with attachment detection, data routing, and host-power switching |
| Integration and release | 🔵 Planned | Connect control, telemetry, persistence, updates, and user interfaces; regression testing and release documentation |

The interactive playground below remains a UI concept. Its presence does not mean the Mini firmware already implements the displayed functions.

## Testing and validation

The [test-point access document](docs/Reports/PDNode-Mini_Required_Test_Points.md) identifies probing locations and their purposes across power, reset, storage, Ethernet, USB, CAN, I2C, PD, and auxiliary outputs. It is a bring-up access list, not a record of passed tests. Completed Mini hardware or system test reports are not yet included in the repository.

The following validation work is planned around those interfaces and the intended operating modes:

| Test area | Status | Planned coverage |
|---|---|---|
| Assembly and first power-up | 🔵 Planned | Visual inspection, polarity, shorts, input fuse path, controlled startup, and idle consumption |
| Rails, references, and reset | 🔵 Planned | 24 V, 5 V, 3.3 V, PHY supply, measurement references, power-good sequencing, reset assertion and release, and power cycling |
| MCU, storage, and control buses | 🔵 Planned | SWD access, clocks, flash/EEPROM read-write, I2C channel isolation, GPIO control, and recovery after bus faults |
| PD negotiation and port control | 🔵 Planned | Each of the four ports, supported negotiated profiles, suitable cables, attach/detach, enable/disable, and renegotiation |
| Output regulation and load response | 🔵 Planned | Per-port load sweeps, ripple, load steps, shared input loading, conversion losses, and simultaneous operation |
| USB-A outputs and protection | 🔵 Planned | 5 V operation at the specified 500 mA load, output switching, current limiting, fault signals, and recovery |
| Measurement accuracy | 🔵 Planned | Input and V_CAN current, bus and PD output voltage, PAC1720 readings, offsets, scaling, and calibration against instruments |
| Front USB behavior | 🔵 Planned | USB-C device enumeration, USB-A host enumeration, attachment priority, data switching, and USB-A power disable when USB-C is connected |
| Firmware update and recovery | 🔵 Planned | Flash-drive compatibility, valid and invalid update files, interrupted updates, and restart/recovery behavior |
| Ethernet and management | 🔵 Planned | Link negotiation, DHCP address assignment and renewal, mDNS resolution of `pdnode.local`, HTML control, SNMP, Prometheus metrics collection, reconnects, and concurrent traffic |
| CAN and V_CAN power | 🔵 Planned | Transmit/receive, termination switching, bus-error recovery, 24 V switching, load behavior, and monitoring |
| Fault handling | 🔵 Planned | Consumption-limit and short-circuit response, individual-output and system-wide output shutdown, supply dips, disconnects, fault reporting, and controlled recovery |
| Thermal and mechanical | 🔵 Planned | Temperature-sensor calibration, power-stage and connector temperatures, overtemperature and thermal-runaway detection and shutdown, heatsink contact, enclosure fit, cooling, and sustained combined loads |
| Endurance and regression | 🔵 Planned | Extended operation, repeated power cycles and USB attachments, configuration persistence, combined interface activity, and repeat testing after changes |

Results from these tests will determine the validated power budget, operating limits, and release readiness.

## Documentation and source files

| Resource | Contents |
|---|---|
| [Schematic PDF](src/PDF/PDNode-Mini_100_Schematic.pdf) | Controller, interfaces, four PD channels, USB-A power, and supply circuitry |
| [PCB PDF](src/PDF/PDNode-Mini_100_Board.pdf) | Board documentation |
| [KiCad project](src/HardwareDesign/PDNode_Mini/1.0.0/) | Editable schematic and PCB design |
| [Manufacturing documentation](src/HardwareDesign/PDNode_Mini/1.0.0/Fabrication/PDNode_DMT-HW-PDNM-MF-V100.pdf) | Stackup, fabrication requirements, assembly details, and component list |
| [Manufacturing outputs](src/HardwareDesign/PDNode_Mini/1.0.0/Fabrication/) | Gerbers, BOM, and component placement files |
| [Test-point access list](docs/Reports/PDNode-Mini_Required_Test_Points.md) | 83 individual bring-up and diagnostic access entries |
| [PCB STEP model](src/HardwareDesign/PDNode_Mini/1.0.0/Doc/PDNode_Mini.step) | Board mechanical model |
| [Enclosure and heatsink drawings](src/Enclosure/) | Top and bottom enclosure drawings, engraving files, and heatsink drawing |
| [Firmware sources](src/Software/PDnode-Mini/) | STM32CubeMX configuration and CMake firmware project |

## Web UI sneak peek

Interactive playground (dummy UI):
- https://dvidmakesthings.github.io/HW_PDNode-600-Pro/playground/

<img src="images/UI_dummy.png" alt="Try out the UI" width="700">


## License
### Software Components
This project's software is licensed under the **GNU Affero General Public License v3.0 (AGPL-3.0)**.
See the [Software License](LICENSE-AGPL) file for details.

#### What AGPL-3.0 means:

- ✅ **You can** freely use, modify, and distribute this software
- ✅ **You can** use this project for personal, educational, or internal purposes
- ✅ **You can** contribute improvements back to this project

- ⚠️ **You must** share any modifications you make if you distribute the software
- ⚠️ **You must** release the source code if you run a modified version on a server that others interact with
- ⚠️ **You must** keep all copyright notices intact

- ❌ **You cannot** incorporate this code into proprietary software without sharing your source code
- ❌ **You cannot** use this project in a commercial product without either complying with AGPL or obtaining a different license

### Hardware Components
Hardware designs, schematics, and related documentation are licensed under the **Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License (CC BY-NC-SA 4.0 International License)**. See the [Hardware License](LICENSE-CC-BY-NC-SA) file for details.

#### What CC BY-NC-SA 4.0 means:

- ✅ **You can** study, modify, and distribute the hardware designs
- ✅ **You can** create derivative works for personal, educational, or non-commercial use
- ✅ **You can** build this project for your own personal use

- ⚠️ **You must** give appropriate credit and indicate if changes were made
- ⚠️ **You must** share any modifications under the same license terms
- ⚠️ **You must** include the original license and copyright notices

- ❌ **You cannot** use the designs for commercial purposes without explicit permission
- ❌ **You cannot** manufacture and sell products based on these designs without a commercial license
- ❌ **You cannot** create closed-source derivatives for commercial purposes
- ❌ **You cannot** use the designer's trademarks without permission

### Commercial & Enterprise Use

Commercial use of this project is prohibited without obtaining a separate commercial license. If you are interested in:

- Manufacturing and selling products based on these designs
- Incorporating these designs into commercial products
- Any other commercial applications

Please contact me through any of the channels listed in the [Contact](#contact) section to discuss commercial licensing arrangements. Commercial licenses are available with reasonable terms to support ongoing development.

## Contact

For questions or feedback:
- **Email:** [dvidmakesthings@gmail.com](mailto:dvidmakesthings@gmail.com)
- **GitHub:** [DvidMakesThings](https://github.com/DvidMakesThings)

## Contributing

Contributions are welcome! As this is an early-stage project, please reach out before 
making substantial changes:

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/concept`)
3. Commit your changes (`git commit -m 'Add concept'`)
4. Push to the branch (`git push origin feature/concept`)
5. Open a Pull Request with a detailed description
