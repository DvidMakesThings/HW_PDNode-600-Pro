# PDNode-Mini - Firmware Functional Specification

## 1. Product overview

PDNode-Mini is an intelligent, remotely manageable USB-PD power distribution unit based on the STM32C5 microcontroller and FreeRTOS.

The device provides:

- 4 independently controlled USB-C PD outputs.
- 2 independently controlled USB-A power outputs.
- Main supply voltage, current and power monitoring.
- Ethernet connectivity.
- Classic CAN and CAN FD connectivity.
- Switchable 18V CAN auxiliary power supply.
- USB CDC management interface.
- USB mass-storage firmware update capability.
- External XSPI flash for firmware staging.
- EEPROM for persistent configuration and calibration.
- Embedded web-based management interface.
- SNMP and Prometheus integration.

The primary management and configuration interface shall be the embedded web UI. CAN, USB CDC, SNMP and Prometheus shall primarily provide automation and system integration functionality.

Continuous acquisition of USB-PD controller telemetry is the primary function of the measurement subsystem. The device maintains current information for all four ports independently of connected management clients.

---

## 2. Firmware architecture

### 2.1. Centralized hardware abstraction

The firmware architecture consists of a centralized hardware abstraction layer, application API and shared system-state structure.

The web UI, CAN, USB CDC, SNMP and Prometheus interfaces share the same hardware drivers, measurement calculations, control functions and system-state variables.

### 2.2. Shared application API and system state

- One authoritative function per hardware capability.
- One authoritative variable per measured parameter and hardware instance.
- One authoritative configuration structure for persistent settings.
- All hardware measurements shall be acquired continuously by dedicated hardware services.
- Communication interfaces shall retrieve measurements from the centralized system state.
- All control operations shall invoke the same centralized application functions.
- Hardware resources and shared data shall be accessed in a thread-safe manner.
- Measurement validity, acquisition timestamps and communication status shall be maintained.
- Communication clients shall not directly initiate hardware measurements.
- Requested states and actual hardware states shall be distinguishable.
- Configuration changes shall be synchronized across all interfaces.

For example, enabling a PD port through the web UI, CAN, USB CDC or SNMP shall invoke the same PD port control function.

### 2.3. FreeRTOS integration

FreeRTOS provides concurrent execution of hardware monitoring, communication, configuration management and system supervision.

Task scheduling and resource allocation support continuous measurement acquisition alongside communication and configuration services.

Hardware monitoring shall not be blocked by web requests, USB transfers, CAN traffic or other communication activities.

---

## 3. USB-C PD outputs

### 3.1. Hardware architecture

| Component | Function |
|---|---|
| USB-PD controllers | PD negotiation, output regulation and telemetry |
| TCA9548ARGER | I2C multiplexer for accessing individual PD controllers |
| MCP23017T-E/ML | Central GPIO expander |
| MCP23017 GPB | PD controller enable signals |

The device provides four independently managed USB-C PD outputs.

PD controller selection, I2C addressing and the TCA9548 and MCP23017 channel assignments are defined in the released schematic. Controller register definitions are specified in the device documentation.

### 3.2. Continuous monitoring

All available information supported by the PD controllers shall be acquired continuously.

This shall include, where supported:

- Actual output bus voltage.
- Actual output current.
- Output power.
- Negotiated PD voltage.
- Negotiated PD current.
- Negotiated PD power.
- Connected device status.
- Active PD contract.
- Advertised and negotiated power profiles.
- PD negotiation status.
- Controller operating mode.
- Controller configuration.
- Temperature information.
- Protection status.
- Warning and fault registers.
- Additional diagnostic and status information available through the controller interface.

Actual electrical measurements and negotiated PD contract values shall be maintained separately.

The individual PD controllers are the authoritative source of PD output voltage and current. Main supply measurements and board-level ADC measurements are not used to estimate PD output telemetry.

All four controllers shall be monitored continuously, regardless of connected devices or active management clients.

### 3.3. Port control

Each PD port shall support independent enable and disable operations through the MCP23017 GPB outputs.

The centralized PD control service shall manage:

- Port enable and disable.
- Controller initialization.
- Controller configuration.
- Port startup behavior.
- Supported power profile configuration.
- Power limits supported by the controller.
- Protection configuration.
- Fault recovery.
- Controller communication recovery.

All user-configurable PD parameters shall be accessible through the web UI.

### 3.4. I2C multiplexer management

The TCA9548 shall provide access to the individual PD controller I2C interfaces.

Multiplexer channel selection and the associated PD controller transaction shall be protected as a single operation.

Concurrent tasks must not be capable of changing the selected I2C channel during an active controller transaction.

The firmware shall implement centralized multiplexer initialization, channel selection, reset and communication recovery.

---

## 4. USB-A power outputs

### 4.1. Hardware

| Component | Function |
|---|---|
| PAC1720-1-AIA-TR | Dual-channel voltage and current monitoring |
| AP22653W6-7 | Individual USB-A power switching |
| Shunt resistors | 20mOhm, 1%, 0.5W |
| MCU interface | I2C2, SMBus |
| SMBus frequency | 400kHz |

### 4.2. Control signals

| Signal | Function |
|---|---|
| `EN_PORT1` | USB-A port 1 power enable |
| `EN_PORT2` | USB-A port 2 power enable |
| AP22653 port 1 fault output | Port 1 fault indication |
| AP22653 port 2 fault output | Port 2 fault indication |
| `PAC_ALERT` | PAC1720 alert indication |

Both USB-A outputs shall be disabled by default.

The user shall be able to independently enable or disable each output through the web UI and supported automation interfaces.

### 4.3. Monitoring

The PAC1720 driver shall continuously acquire all available relevant measurements and diagnostic information, including:

- Individual port bus voltage.
- Individual port current.
- Individual port power.
- Measurement range information.
- Voltage and current limit status.
- Alert status.
- Monitoring configuration.
- Device status and diagnostic registers.

The AP22653 fault signals shall be monitored independently of the PAC1720 measurements.

All measurements, enable states and fault information shall be available through the centralized system state.

---

## 5. Analog multiplexer and ADC subsystem

### 5.1. Hardware architecture

The CD74HC4067QRGYRQ1 analog multiplexer is controlled through MCP23017 port GPA.

The GPA outputs provide multiplexer input selection and enable control.

The multiplexer output is connected to the MCU ADC through `PDB_ADC`.

Multiplexer input I12 is connected to the global supply voltage measurement.

### 5.2. Centralized ADC service

A single ADC service shall manage all board-level analog measurements, including:

- ADC channel selection.
- Analog multiplexer input selection.
- Multiplexer enable control.
- Signal settling.
- ADC conversion.
- Raw measurement acquisition.
- Filtering.
- Voltage conversion.
- Calibration.
- Measurement validity.

The multiplexer selection and corresponding ADC acquisition shall be protected against concurrent access.

The I0-I15 multiplexer mapping and MCP23017 GPA assignment follow the released schematic and are shared by all analog measurement functions.

ADC conversion, acquisition timing and filtering account for the electrical characteristics of the measurement channels and the required measurement response.

---

## 6. Main supply monitoring

### 6.1. Supply voltage

| Parameter | Value |
|---|---|
| Nominal input voltage | 18V |
| Measurement signal | `ADC_24V` |
| Analog multiplexer input | I12 |
| ADC signal | `PDB_ADC` |

The actual main supply voltage shall be calculated using the hardware voltage divider ratio and the calibration coefficients stored in EEPROM.

The `ADC_24V` signal identifies the main supply voltage measurement in the schematic; the nominal supply voltage is 18V.

### 6.2. Supply current

| Parameter | Value |
|---|---|
| Current-sense amplifier | INA190A1IDCK |
| Amplifier gain | 25V/V |
| Shunt configuration | 2 x 2mOhm, 1%, parallel |
| Effective shunt resistance | 1mOhm |
| Measurement signal | `ADC_CURR_IN` |
| Reference voltage | 1.25V nominal |
| Reference measurement | `ADC_VREF_IN` |

Since the MCU does not provide differential ADC acquisition for these measurements, the actual measured reference voltage shall be subtracted from the current-sense amplifier output.

```text
I_IN = (V_CURR_IN - V_REF_IN) / (25 * 0.001)
```

The resulting current measurement shall be corrected using the stored calibration coefficients.

### 6.3. Supply power

The main input power shall be calculated centrally:

```text
P_IN = V_IN * I_IN
```

Input voltage, current and power shall be continuously available to all communication interfaces.

---

## 7. CAN interface

### 7.1. Communication

The CAN interface shall support:

- Classic CAN.
- CAN FD.
- CAN FD with bit-rate switching.
- Configurable nominal bitrate.
- Configurable data bitrate.
- Device addressing.
- Remote hardware control.
- Telemetry acquisition.
- Configuration management.
- System diagnostics.
- Firmware update transfers.

The FDCAN peripheral shall support both Classic CAN and CAN FD operation. The transmitted frame format shall be selected according to the active configuration and communication requirements.

CAN commands use the shared application API and measurement state.

### 7.2. Termination control

| Signal | Function |
|---|---|
| `CAN_TERMINATION` | CAN bus termination control |

The CAN termination shall be enabled by default.

| Signal level | State |
|---|---|
| High | Termination enabled |
| Low | Termination disabled |

Termination shall be configurable through the web UI and supported automation interfaces.

### 7.3. CAN auxiliary power supply

| Signal | Function |
|---|---|
| `V_CAN_ENABLE` | Enables 18V supply to the CAN RJ45 connector |

The CAN auxiliary power supply shall be independently controllable by the user.

Its configured state, actual enable state, current consumption and available diagnostic information shall be exposed through the centralized system state.

### 7.4. CAN supply current monitoring

| Parameter | Value |
|---|---|
| Current-sense amplifier | INA190A1IDCK |
| Amplifier gain | 25V/V |
| Shunt resistance | 10mOhm, 1% |
| Reference voltage | 1.25V nominal |
| Reference measurement | `ADC_VREF_IN` |

The measured reference voltage shall be subtracted from the amplifier output.

```text
I_CAN = (V_CURR_CAN - V_REF_IN) / (25 * 0.010)
```

The resulting current shall be corrected using EEPROM calibration coefficients.

CAN supply power may be calculated using the measured main supply voltage when the auxiliary supply is enabled. This shall be identified as calculated power, rather than an independently measured CAN output voltage.

### 7.5. CAN RJ45 indicator

The `CAN_LINKDET` / `PWREN` signal is not physically connected on the current hardware revision. Nevertheless, its functionality shall be implemented for hardware compatibility.

| Condition | Indicator behavior |
|---|---|
| CAN device detected | Continuously ON |
| CAN supply enabled, no device detected | 500ms blinking |
| No CAN device detected and supply disabled | OFF |

CAN device detection takes priority over the auxiliary power indication.

The device detection mechanism shall be defined through the CAN communication protocol.

---

## 8. Ethernet subsystem

### 8.1. Hardware

| Parameter | Value |
|---|---|
| Ethernet PHY | KSZ8081RNACA-TR |
| MAC interface | RMII |
| Management interface | MDIO |
| Network stack | LwIP |
| PHY reset | `ETH_nRST_MCU` |
| Link indicator | `PHY_LINK_LED` |

The firmware shall implement a dedicated KSZ8081 driver for PHY initialization, configuration, register access, link monitoring and diagnostics.

The Ethernet interface shall support continuous monitoring of:

- Physical link status.
- Negotiated link speed.
- Duplex mode.
- PHY operating status.
- PHY communication errors.
- Network configuration.
- Assigned IP address.
- Network interface status.

### 8.2. Link indicator

The MCU-controlled `PHY_LINK_LED` signal shall be activated immediately when Ethernet physical link is detected.

The indicator shall operate independently of DHCP completion, IP configuration, web server availability or other application-layer services.

### 8.3. Network configuration

The Ethernet interface shall support:

- DHCP.
- Static IPv4 addressing.
- Configurable subnet mask.
- Configurable default gateway.
- Configurable DNS servers.
- Configurable hostname.
- mDNS device discovery.
- ICMP diagnostics.

All persistent network configuration shall be stored in EEPROM.

### 8.4. Network services

| Service | Purpose |
|---|---|
| Embedded HTTP server | Primary web-based management interface |
| SNMP | Remote monitoring, control and automation |
| Prometheus | Metrics acquisition and monitoring integration |
| mDNS | Local network device discovery |

The LwIP implementation shall support the required TCP, UDP, Socket API, Netconn API, DNS, DHCP and multicast functionality.

---

## 9. Web UI - Primary management interface

### 9.1. General requirements

The embedded web UI shall be the primary user-facing interface for device operation, configuration, monitoring, diagnostics and maintenance.

Every user-configurable device parameter shall be accessible through the web UI without requiring external tools, serial commands or CAN messages.

CAN, USB CDC, SNMP and Prometheus shall primarily serve automation and system integration purposes.

The web UI shall provide a compact, responsive and self-contained management environment with no dependency on external applications or internet services.

### 9.2. Main dashboard

The main dashboard shall provide an immediate overview of the complete PDU, emphasizing compact output controls, live measurements and current operating states.

Detailed configuration shall not clutter the main dashboard.

#### System overview

The system overview shall display:

- Main supply voltage.
- Main supply current.
- Total input power.
- Combined regulator power-good status.
- Overall system health.
- Active warnings and faults.
- Ethernet connection status.
- CAN communication status.
- Firmware version.
- System uptime.

#### USB-C PD ports

Each of the four USB-C PD ports shall have an individual compact control panel displaying:

- Configurable port name.
- ON/OFF toggle.
- Actual enable state.
- Connected device status.
- Negotiated PD voltage.
- Negotiated PD current.
- Negotiated PD power.
- Actual measured bus voltage.
- Actual measured current.
- Actual measured power.
- PD negotiation status.
- Active warnings and faults.

Negotiated contract values and actual measured electrical values shall be clearly distinguishable.

#### USB-A ports

Each of the two USB-A outputs shall have an individual compact control panel displaying:

- Configurable port name.
- ON/OFF toggle.
- Actual enable state.
- Actual measured bus voltage.
- Actual measured current.
- Actual measured power.
- Fault and overcurrent indications.

#### CAN interface

The CAN section shall display:

- CAN communication status.
- Active Classic CAN or CAN FD operating mode.
- Bus error status.
- Termination status.
- CAN auxiliary power ON/OFF toggle.
- Auxiliary power enable state.
- CAN supply current.
- Calculated CAN supply power.

### 9.3. Detailed expandable configuration

Configuration shall be organized into clearly separated, expandable sections associated with the corresponding hardware or service.

#### Individual USB-C PD port configuration

- Port name.
- Startup behavior.
- Port enable configuration.
- Advertised power profiles.
- Supported voltage and current settings.
- Maximum power configuration.
- PPS configuration, if supported.
- Controller-specific configuration.
- Protection settings.
- Fault recovery configuration.
- Detailed controller diagnostics.
- Available controller register information.

The available configuration fields correspond to the capabilities of the installed PD controller.

#### Individual USB-A port configuration

- Port name.
- Startup behavior.
- Voltage monitoring thresholds.
- Current monitoring thresholds.
- PAC1720 monitoring configuration.
- Alert configuration.
- Fault handling.
- Detailed measurement and diagnostic information.

#### CAN configuration

- Classic CAN or CAN FD operating mode.
- Nominal bitrate.
- Data bitrate.
- Bit-rate switching configuration.
- Device addressing.
- Termination configuration.
- Auxiliary power supply configuration.
- Communication diagnostics.

#### Ethernet configuration

- DHCP or static IPv4 mode.
- IP address.
- Subnet mask.
- Default gateway.
- DNS server configuration.
- Hostname.
- mDNS configuration.
- Physical link and PHY diagnostics.

#### Automation configuration

- SNMP service configuration.
- SNMP access permissions.
- Prometheus metrics service configuration.
- Supported automation interface settings.
- Available automation commands and data definitions.

#### System configuration

- Device name.
- Device identity.
- Serial number and hardware revision display.
- General user preferences.
- Startup configuration.
- System restart.
- Factory reset.

#### Calibration

- Raw measurement values.
- Calibrated measurement values.
- Individual calibration coefficients.
- Calibration adjustment.
- Persistent calibration storage.
- Restoration of factory calibration.

#### Firmware management

- Installed firmware version.
- Bootloader version, if applicable.
- Firmware image upload.
- Upload progress.
- Image validation status.
- Staged firmware information.
- Firmware installation initiation.
- Update and installation result.

#### Advanced diagnostics

- Peripheral communication status.
- PD controller status and diagnostic registers.
- PAC1720 status and diagnostic registers.
- Ethernet PHY status.
- CAN communication statistics.
- ADC and analog multiplexer information.
- Active and historical fault information.
- FreeRTOS and system resource information.
- Watchdog and reset information.

### 9.4. Live data and interaction

All dashboard measurements and operating states shall update continuously without requiring a full page reload.

The web UI shall support asynchronous telemetry updates and control operations.

Control elements shall reflect actual hardware states rather than only the last requested state.

Configuration edits shall not be overwritten by incoming telemetry updates while the user is editing a parameter.

Communication errors, unavailable measurements and stale measurements shall be clearly distinguishable from valid zero-value measurements.

### 9.5. Configuration persistence

All persistent user settings shall be stored in EEPROM through the centralized configuration service.

The web UI shall support:

- Configuration validation.
- Saving configuration.
- Restoration of default values.
- Indication of unsaved changes.
- Indication of settings requiring a restart.
- Confirmation of successful configuration changes.

Configuration changes originating from automation interfaces shall be reflected in the web UI, and vice versa.

### 9.6. Web implementation requirements

- Compact and responsive layout.
- Consistent visual design.
- Clear operating-state indications.
- Locally hosted HTML, CSS, JavaScript and other assets.
- No external CDN or internet dependency.
- Asynchronous measurement updates.
- Expandable configuration and diagnostic sections.
- Explicit confirmation for destructive operations.
- Authentication and appropriate access control.
- Centralized application API access.
- No duplicated hardware control or measurement logic.

### 9.7. Password protection

The web UI shall implement configurable password protection to
restrict unauthorized access to device management and configuration.

Password protection shall be individually configurable by the user
and may be enabled or disabled through the system configuration page.

When password protection is enabled, authentication shall be required
before accessing the management interface or its underlying API.

The authentication functionality shall support:

- Enabling and disabling password protection.
- Setting and changing the password.
- Login and logout.
- Session management.
- Session expiration.
- Rejection of unauthorized requests.

The password shall never be stored in plaintext. A salted password
hash shall be stored in a dedicated EEPROM region.

The authentication configuration shall persist across power cycles,
system restarts and firmware updates.

Disabling password protection shall not erase the stored password
hash, allowing protection to be re-enabled without setting a new
password.

---

## 10. USB management subsystem

### 10.1. Hardware routing

The management USB interface provides two physical connectors sharing the MCU USB data interface.

USB data routing is controlled by hardware according to the management USB-C connection state.

| USB-C state | Data routing | MCU operating mode |
|---|---|---|
| Connected | USB-C | USB Device, CDC ACM |
| Disconnected | USB-A | USB Host |

The firmware shall monitor `nUSB_MGMT_ATTACHED` and manage USB operating-mode transitions accordingly.

USB Device and USB Host shall not be operated simultaneously on the shared physical interface.

### 10.2. Management USB-C - CDC ACM

The USB-C management connector shall provide a USB CDC ACM interface.

The CDC interface shall support:

- Hardware control commands.
- Measurement retrieval.
- Configuration retrieval and modification.
- System diagnostics.
- Calibration commands.
- Automation and scripted communication.

The command interface shall be documented and provide predictable, machine-readable responses.

All commands shall use the centralized application API.

### 10.3. Management USB-A - Host

When the USB-C management connector is disconnected, USB data shall be routed to the management USB-A connector.

The USB-A connector shall remain usable as a normal power connection and shall additionally support USB mass-storage devices.

For supported pendrives, the firmware shall:

- Detect device insertion and removal.
- Enumerate the mass-storage device.
- Mount the filesystem through FileX.
- Detect supported firmware update files.
- Read firmware image information.
- Copy firmware images into external XSPI flash.
- Validate the staged firmware image.
- Handle filesystem and communication errors.
- Safely handle removal during an active transfer.

The management USB-A fault signal shall be monitored and exposed through the system diagnostics.

---

## 11. External XSPI flash

### 11.1. Hardware

| Parameter | Value |
|---|---|
| Memory | W25Q128JV |
| Capacity | 128Mbit / 16MiB |
| Interface | XSPI1 |
| Memory clock | 72MHz |
| Firmware execution | Not required |

The external flash shall be used as nonvolatile data storage, primarily for firmware update staging.

The firmware shall implement one centralized XSPI flash driver supporting:

- Device identification.
- Initialization.
- Read operations.
- Page programming.
- Sector and block erase.
- Status register access.
- Busy-state handling.
- Operation timeout handling.
- Read-back verification.
- Communication and operation error handling.

Flash access shall be thread-safe.

### 11.2. External flash memory map

| Region | Start address | End address | Size |
|---|---|---|---|
| Firmware update staging | `0x000000` | `0x3FFFFF` | 4MiB |
| Reserved for future functionality | `0x400000` | `0xFFFFFF` | 12MiB |

The reserved region is excluded from firmware update storage.

Firmware update metadata and image storage shall remain within the allocated 4MiB update region.

---

## 12. Firmware update mechanism

### 12.1. Supported interfaces

| Interface | Update source |
|---|---|
| Management USB-A | USB mass-storage device |
| Ethernet | Web UI firmware upload |
| CAN | Firmware transfer protocol |

All firmware update interfaces shall use one centralized firmware
update mechanism.

No communication interface shall implement its own internal flash
programming or firmware validation logic.

### 12.2. Firmware staging

Firmware images received through any supported update interface shall
first be copied into the dedicated external XSPI flash staging region.

The currently installed application shall remain untouched during
image reception and staging.

The update service shall maintain:

- Image size.
- Received data length.
- Transfer progress.
- Expected CRC.
- Calculated CRC.
- Image compatibility information.
- Transfer state.
- Validation state.
- Installation readiness.
- Error information.

A partially received or invalid firmware image shall never be marked
as ready for installation.

### 12.3. Firmware installation

A dedicated bootloader shall manage firmware installation from the
external XSPI flash into the internal MCU application flash.

The internal MCU flash shall contain a single production application
partition, a dedicated bootloader partition and a dedicated test
firmware partition.

The firmware update mechanism shall not rely on dual-bank application
storage or flash bank swapping.

The installation procedure shall follow this sequence:

1. Receive the firmware image through the selected update interface.
2. Store the complete image in the external XSPI flash staging region.
3. Read back the staged image and calculate its CRC.
4. Compare the calculated CRC against the expected CRC and perform
   image compatibility checks.
5. Mark the image as valid and ready for installation.
6. Restart the MCU and enter the bootloader.
7. Verify the staged firmware image before erasing the application
   partition.
8. Erase the internal MCU application partition.
9. Copy the validated firmware image from XSPI flash into the internal
   MCU application partition.
10. Verify the programmed application.
11. Mark the installation as successfully completed.
12. Start the updated application.

Firmware installation shall use the dedicated 4MiB region of the
external XSPI flash defined in Section 11.2.

### 12.4. Reliability requirements

- The installed application shall not be erased before successful
  staging and validation.
- Firmware installation shall not overwrite the bootloader or test
  firmware partitions.
- Interrupted firmware transfers shall not invalidate the installed
  application.
- Installation shall be recoverable after a power interruption.
- Invalid firmware images shall be rejected.
- Firmware update progress and errors shall be accessible through
  the management interfaces.
- The staged firmware image shall remain available until successful
  installation and verification.
- An incomplete or invalid application shall not be executed.
- The bootloader shall resume or restart an interrupted installation
  using the validated firmware image stored in external XSPI flash.

### 12.5. SWD programming and debugging

SWD shall provide direct programming and debugging access to the
internal MCU flash.

The bootloader, production application and test firmware shall be
directly programmable through SWD.

SWD programming shall operate independently of the application
firmware update mechanism and shall not require external XSPI flash
staging or a dedicated XSPI flash loader.

---

## 13. EEPROM and persistent configuration

### 13.1. General requirements

The onboard EEPROM shall be the centralized nonvolatile storage for all user configuration, calibration data and persistent device information.

All user-configurable parameters shall be stored here, including IP configuration and management interface settings.

The firmware shall implement one EEPROM driver and one centralized configuration management service.

No individual communication interface shall maintain its own persistent configuration format.

### 13.2. EEPROM memory map

The EEPROM layout is specified in the EEPROM memory map, which documents the persistent configuration and calibration records.

The memory map shall include the following regions:

| Region | Stored information |
|---|---|
| EEPROM header | Magic number, layout version, integrity information |
| Factory information | Serial number, hardware revision, MAC address |
| Factory calibration | Measurement calibration coefficients |
| Network configuration | IP settings, DHCP, DNS, gateway, hostname |
| PD configuration | Individual port names, startup states, supported user settings |
| USB-A configuration | Individual port names, startup states, monitoring settings |
| CAN configuration | Bitrates, operating mode, addressing, termination and power settings |
| Automation configuration | SNMP and other service settings |
| System configuration | Device name and general user preferences |
| Authentication | Password protection enable flag, password hash, salt and hash algorithm identifier |
| Reserved | Future configuration extensions |

For every EEPROM region and stored parameter, the memory map shall define:

- Start address.
- End address.
- Allocated size.
- Data type.
- Encoding.
- Byte order.
- Default value.
- Valid range.
- Access permissions.
- CRC or integrity verification coverage.
- Layout version compatibility.

The EEPROM memory map defines the hexadecimal address allocation for the installed memory device, including its capacity, page boundaries and configuration record layout. The authentication region shall have a dedicated address range defined in the EEPROM memory map.

### 13.3. Configuration management

The centralized configuration service shall provide:

- Configuration initialization.
- Loading stored configuration.
- Configuration integrity verification.
- Factory default initialization.
- Parameter validation.
- Configuration modification.
- Persistent configuration storage.
- Configuration migration between supported firmware versions.
- Recovery from invalid or corrupted configuration.
- Factory reset.

EEPROM writes shall occur only when persistent configuration changes.

Continuous hardware measurements shall not cause continuous EEPROM writes.

Configuration updates shall be protected against interrupted writes and concurrent access.

### 13.4. Factory reset

Factory reset shall restore user configuration to the defined default values.

The following information shall not be erased by a normal factory reset:

- Device serial number.
- MAC address.
- Hardware revision.
- Factory calibration.
- Other protected manufacturing information.

---

## 14. Calibration

The firmware shall implement centralized calibration functionality for all applicable measurement channels.

Calibration shall cover:

- Main input voltage.
- Main input current.
- CAN supply current.
- Individual USB-A voltage measurements.
- Individual USB-A current measurements.
- Management USB voltage measurement, where available.
- Analog multiplexer measurement channels.
- Temperature measurements, where applicable.

Calibration shall support:

- Reading raw measurements.
- Reading calculated and calibrated measurements.
- Reading calibration coefficients.
- Modifying calibration coefficients.
- Saving calibration coefficients to EEPROM.
- Restoring factory calibration.

For INA190-based measurements, the measured `ADC_VREF_IN` reference voltage shall be subtracted before applying the current calculation and calibration.

PD controller measurements shall retain the original controller-provided values. Additional calibration shall only be implemented where technically supported and justified.

Calibration logic shall exist in the hardware measurement services, not in individual communication interfaces.

---

## 15. System health and diagnostics

### 15.1. Power-good monitoring

The `PGOOD_COMBINED` signal provides the combined status of the 3.3V and 5V regulators.

The firmware shall continuously monitor this signal and expose its state through the system diagnostics and web UI.

Loss of power-good status shall be registered as a system fault.

### 15.2. Heartbeat

| Parameter | Configuration |
|---|---|
| Signal | `HEARTBEAT` |
| MCU pin | PA8 |
| Peripheral | TIM2_CH4 |
| Operating mode | PWM |

The heartbeat output shall indicate firmware operation.

The heartbeat indication is generated using the TIM2_CH4 PWM output.

### 15.3. Watchdog

The independent watchdog shall supervise firmware operation.

Watchdog servicing shall depend on the health of critical firmware subsystems rather than being performed unconditionally by a periodic timer.

The firmware shall provide available watchdog and reset-cause information through the centralized diagnostics service.

### 15.4. Peripheral supervision

The firmware shall continuously monitor:

- PD controller communication.
- TCA9548 communication.
- MCP23017 communication.
- PAC1720 communication.
- EEPROM communication.
- XSPI flash communication.
- Ethernet PHY communication.
- CAN communication status.
- USB operating status.
- ADC measurement validity.
- GPIO fault signals.
- Regulator power-good status.
- Critical task operation.

Communication failures and unavailable hardware measurements shall be reported explicitly.

A failed peripheral transaction shall not silently replace the last valid measurement with zero.

### 15.5. Fault management

A centralized fault management service shall maintain:

- Active faults.
- Warning states.
- Fault source.
- Fault occurrence information.
- Fault recovery status.
- Available hardware diagnostic information.

Hardware-specific fault handling shall be implemented in the responsible hardware service.

Fault handling policies, recovery conditions and protection thresholds shall be based on the hardware capabilities and defined application requirements.

---

## 16. Automation interfaces

### 16.1. General requirements

CAN, USB CDC, SNMP and Prometheus shall provide automation and integration capabilities.

They shall operate on the same centralized application API, configuration service and system state used by the web UI.

| Capability | Web UI | CAN | CDC | SNMP | Prometheus |
|---|---|---|---|---|---|
| Live telemetry | Yes | Yes | Yes | Yes | Yes |
| Hardware control | Yes | Yes | Yes | Yes | - |
| Configuration | Yes | Yes | Yes | Yes | - |
| Diagnostics | Yes | Yes | Yes | Yes | Yes |
| Calibration | Yes | Yes | Yes | - | - |
| Firmware update | Yes | Yes | - | - | - |

The web UI shall remain the primary configuration medium regardless of automation capabilities.

### 16.2. CAN automation protocol

The CAN protocol shall provide documented commands and responses for:

- Measurement retrieval.
- Port state retrieval.
- Port enable and disable.
- CAN auxiliary supply control.
- Termination control.
- Configuration retrieval and modification.
- Diagnostics.
- Calibration.
- Firmware update transfers.

The protocol specification shall define message identifiers, addressing, payload encoding, byte order, response behavior and error handling.

Both Classic CAN and CAN FD shall be considered when defining message formats.

### 16.3. USB CDC automation

The USB CDC interface shall provide a documented command interface suitable for manual operation and automated scripts.

Command syntax, argument validation, response formats and error codes shall be consistent across all supported functions.

### 16.4. SNMP

The firmware shall provide SNMP-based monitoring and supported control operations.

A dedicated MIB and OID assignment document shall define:

- Device identification.
- System health.
- Main input measurements.
- Individual PD port measurements.
- Negotiated PD contract values.
- USB-A measurements.
- Output control states.
- CAN status and measurements.
- Fault and warning information.
- Supported configuration parameters.

Writable objects shall invoke centralized application functions and configuration services.

The SNMP MIB shall use the IANA-assigned Private Enterprise Number
(PEN) of DMT-Hardware.

The enterprise number shall be defined centrally in CONFIG.h
using CFG_SNMP_ENTERPRISE_NUMBER.

The PDNode-Mini MIB shall reside under the following OID subtree:

1.3.6.1.4.1.<PEN>.<PRODUCT_ID>

The IANA Private Enterprise Number assignment is currently pending.

### 16.5. Prometheus

The firmware shall provide a Prometheus-compatible metrics endpoint.

Metrics shall include, where applicable:

- Main input voltage, current and power.
- Individual PD port voltage, current and power.
- Individual negotiated PD contract values.
- Individual USB-A voltage, current and power.
- Port enable states.
- Port connection states.
- CAN auxiliary supply current.
- CAN termination and power states.
- Ethernet link state.
- System power-good state.
- Peripheral communication status.
- Active fault states.
- System uptime.
- Available firmware resource and communication statistics.

Metric names, units, labels and semantics shall be documented.

Prometheus requests shall read existing centralized measurements and shall not directly trigger hardware acquisition.

---

## 17. Hardware initialization and startup

The firmware shall implement a controlled initialization sequence covering all required hardware and application services.

Initialization shall include:

- MCU clocks and HAL resources.
- GPIO configuration.
- Hardware reset signals.
- I2C and SMBus interfaces.
- MCP23017 initialization.
- TCA9548 initialization.
- EEPROM initialization.
- Persistent configuration loading.
- ADC initialization.
- Analog multiplexer initialization.
- PD controller initialization.
- PAC1720 initialization.
- XSPI flash initialization.
- Ethernet PHY initialization.
- CAN initialization.
- USB routing and mode initialization.
- Hardware monitoring services.
- Communication services.
- System supervision.

Startup dependencies, reset timing and initial output states shall be derived from the schematic and component datasheets.

The USB-A power outputs shall default to OFF. CAN termination shall default to enabled.

Application-specific GPIO initialization and EXTI handling are implemented in firmware, in addition to the STM32CubeMX2-generated peripheral configuration.

---

## 18. Hardware and software design references

The released schematic defines component selection, signal polarity, hardware connections, GPIO assignments, multiplexer channels and device addresses. Electrical characteristics, register definitions and operating limits are specified in the corresponding component datasheets.

The STM32CubeMX2 project defines the MCU resource allocation and generated peripheral configuration. Firmware interfaces are based on the installed STM32C5 HAL2 and middleware packages. Application-specific initialization and hardware services supplement the generated configuration.

Custom application source files are maintained separately from generated code so that the STM32CubeMX2 configuration can be regenerated without loss of application functionality.

---

## 19. Required technical documentation

The firmware project shall include the following documentation:

| Document | Content |
|---|---|
| Firmware architecture | Software layers, services and responsibilities |
| Hardware mapping | GPIO, ADC, I2C, multiplexer and peripheral assignments |
| Hardware driver documentation | Device interfaces and supported capabilities |
| EEPROM memory map | Addresses, sizes, data types, defaults and valid ranges |
| XSPI memory map | Firmware staging and reserved regions |
| Application API | Centralized control, measurement and configuration functions |
| CAN protocol | Message IDs, formats, commands and responses |
| USB CDC protocol | Command syntax, responses and errors |
| SNMP MIB | OID definitions and access permissions |
| Prometheus metrics | Metric names, types, units and labels |
| Web UI documentation | User-facing functionality and configuration |
| Firmware update specification | Image format, CRC, staging and installation |
| Calibration specification | Measurement calculations and calibration procedures |
| Fault specification | Fault definitions, detection and recovery behavior |
| Firmware verification | Test procedures and expected results |


---

---

## 20. Hardware test firmware

### 20.1. Overview

A dedicated test firmware shall reside in a separate partition of
the internal MCU flash. The test firmware provides independent access
to individual hardware components and peripheral functions for
hardware validation, unit testing, manufacturing tests and diagnostics.

The test firmware shall operate independently of the production
application while sharing the same hardware driver implementations.

### 20.2. Flash partitioning

The internal MCU flash shall contain separate regions for:

| Partition | Purpose |
|---|---|
| Bootloader | Firmware selection, validation and installation |
| Application | Production firmware |
| Test firmware | Hardware testing and diagnostics |

The internal flash memory map shall define the start address, end
address, allocated size and protection settings of each partition.

Normal application firmware updates shall not overwrite the test
firmware partition.

### 20.3. Test mode activation

Test mode shall be accessible through a dedicated magic string
received over the USB CDC management interface.

Upon receiving an authorized test mode activation command, the
application shall initiate a system reset and request execution
of the test firmware through the bootloader.

The activation request shall be cleared before entering the test
firmware to prevent unintended persistent test mode activation.

The production application shall remain the default boot target.

### 20.4. Hardware test functionality

| Component | Test functionality |
|---|---|
| MPQ4242 | Register access, configuration, telemetry and PD negotiation |
| TCA9548 | Device detection and individual channel selection |
| MCP23017 | Individual GPIO read and write operations |
| CD74HC4067 | Channel selection and analog signal acquisition |
| PAC1720 | Register access, voltage and current measurements |
| INA190 | Raw and calculated current measurements |
| ADC | Individual channel acquisition and reference measurements |
| EEPROM | Read, write and data integrity verification |
| XSPI flash | Identification, read, write, erase and verification |
| KSZ8081 | MDIO register access, link status and communication |
| Ethernet | Frame transmission and reception |
| CAN | Classic CAN and CAN FD transmission and reception |
| CAN termination | Enable and disable control |
| CAN supply | Enable, disable and current monitoring |
| USB CDC | Communication verification |
| USB MSC | Device enumeration and filesystem access |
| GPIO | Individual input and output verification |
| TIM2 | Heartbeat PWM control |
| IWDG | Watchdog operation and reset verification |

### 20.5. Test interface

The test firmware shall provide a command-based interface through
USB CDC, supporting:

- Individual hardware test execution.
- Automated test sequences.
- Peripheral register read and write operations.
- Raw and calibrated measurement acquisition.
- Direct hardware output control.
- Peripheral initialization and reset.
- Continuous measurement acquisition.
- Machine-readable test results.
- PASS, FAIL and ERROR status reporting.

The command interface shall support integration with external
automated test equipment and test scripts.

### 20.6. Memory and configuration protection

Test operations shall not unintentionally modify production firmware,
persistent user configuration, device identity or calibration data.

Destructive EEPROM and XSPI flash tests shall use explicitly allocated
test regions.

Test mode activation and destructive operations shall require
authorization. The magic string alone shall not bypass authentication.

### 20.7. Return to normal operation

The test firmware shall provide a dedicated command to terminate
test mode and restart the production application.

Hardware outputs shall be returned to their safe default states
before restarting the device.

---

## 21. Hardware revision notes

### 21.1. USB-PD controller substitution

The original PDNode-Mini schematic specifies the Southchip SC87580Q, a
100W USB-PD source controller with an integrated buck-boost converter.
Hardware revision 1.0.0 uses the Monolithic Power Systems
MPQ4242GVE-0001-AEC1-P as a drop-in hardware replacement.

| Parameter | Original design | Hardware revision 1.0.0 |
|---|---|---|
| PD controller | SC87580Q | MPQ4242GVE-0001-AEC1-P |
| Manufacturer | Southchip | Monolithic Power Systems |
| Nominal main supply | 24V | 18V |
| Nominal CAN auxiliary supply | 24V | 18V |
| PD power configuration | 100W design | 45W factory default, reconfigurable up to 100W peak via I2C |

The MPQ4242GVE-0001-AEC1-P is supplied with a factory-programmed 45W
PD configuration stored in OTP memory. Although the OTP memory cannot
be reprogrammed, the advertised PD power profiles can be modified at
runtime through the I2C register interface.

The factory configuration therefore does not represent a fixed 45W
output power limitation. The controller supports output power up to
100W peak, subject to the configured PDOs, cable capabilities and
electrical and thermal operating conditions.

The runtime configuration is volatile and must be reapplied by the
firmware after each controller power cycle. Continuous operation at
100W requires electrical and thermal validation.

Firmware register access, telemetry and controller configuration are
based on the installed MPQ4242 variant rather than presumed register
compatibility with the SC87580Q.

### 21.2. Main supply voltage deviation

Although the MPQ4242 family supports a general input voltage range of
4.8V to 36V, the -0001 configuration includes OTP-enabled input
overvoltage protection (VIN_OVP).

| Parameter | Minimum | Typical | Maximum | Unit |
|---|---:|---:|---:|---|
| Input OVP rising threshold | 21.4 | 22.4 | 23.4 | V |
| Input OVP recovery hysteresis | - | 2 | - | V |

When input OVP is triggered, all four internal converter switches are
turned off. Normal operation resumes after the input voltage falls
below the recovery threshold (approximately 20V).

During hardware bring-up, loss of PD controller operation was observed
above 23V. This is consistent with the documented input OVP behavior of
the installed -0001 variant. The original 24V nominal supply is above
its maximum specified OVP rising threshold.

Hardware revision 1.0.0 therefore operates from an 18V nominal supply,
providing margin below the minimum OVP threshold and the typical
recovery threshold. The CAN auxiliary supply follows the main supply.
The original schematic net names, including +24V and ADC_24V, remain
unchanged.

The 18V operating voltage is specific to the installed controller
configuration and does not represent a general 18V limit of the
MPQ4242 family. Input OVP explains the observed loss of operation; it
does not establish a cause of permanent component damage, if any.

### 21.3. Manufacturer references

- MPS MPQ4242 datasheet, Rev. 1.0, 2022-06-10:
  - Page 1: general input voltage range.
  - Page 3: ordering information and factory OTP configuration.
  - Page 8: input OVP threshold and recovery hysteresis.
  - Page 24: input OVP operation and variant-specific configuration.
  - https://www.monolithicpower.com/en/documentview/productdocument/index/version/2/document_type/Datasheet/lang/en/sku/MPQ4242GVE-AEC1/document_id/11470/
- Southchip SC87580Q manufacturer product information:
  - https://www.southchip.com/en/product/SC87580Q

### 21.4. Hardware revision 1.0.0 limitations and planned changes

USB-C PD output measurements:

- The MPQ4242 provides no measured output voltage, current or power through I2C.
- On hardware revision 1.0.0 the output voltage of a USB-C PD port is measured
  by the MCU ADC through the analog multiplexer. This is accepted for
  revision 1.0.0 and deviates from section 3.2, which names the PD controller
  as the source of the output voltage.
- Output current and output power of a USB-C PD port are not measured on
  revision 1.0.0. They shall be reported as unavailable on every interface and
  shall not be replaced by contract values or by estimates.
- Planned hardware modification for the next revision: four INA190A1IDCK
  current-sense amplifiers on the existing 10 mOhm shunts of the PD ports,
  with their outputs connected to the unused analog multiplexer inputs
  I8 to I11.

CAN bit rates:

- A changed bit rate takes effect after a restart of the device.
- Only the bit timing generated by STM32CubeMX2 (500 kbit/s nominal,
  2 Mbit/s data) belongs to the generated project. Other bit rates are
  calculated by the firmware and are not validated. Data bit rates above
  2 Mbit/s are not validated without transmitter delay compensation.

SNMP:

- The private enterprise number has been applied for at IANA. The placeholder
  in `CONFIG.h` is retained until the number is assigned.

Verification:

- All hardware-dependent functionality remains marked as unverified until it
  has been tested on the physical board.
