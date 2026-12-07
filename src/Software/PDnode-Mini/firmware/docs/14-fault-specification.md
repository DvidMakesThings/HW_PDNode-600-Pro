# PDNode-Mini - Fault specification

Code: `firmware/services/health/`, detection in the service that owns the hardware.

## 1. Model

Every detected condition is one **health flag**. The set of flags is a single 32-bit value that all interfaces report the same way:

| Interface | Representation |
|---|---|
| Web UI | System status tile with the names of the active flags; Diagnostics page with the history of every flag |
| USB command line | `get sys.health` |
| CAN | `sys.health` (GET) and the lower 16 bits in the status broadcast |
| SNMP | `.1.1.7.0` |
| Prometheus | `pdnode_sys_health` and one `pdnode_health_flag{flag="..."}` sample per flag |
| Heartbeat LED | Fast pattern while a flag of the fault group is set |
| Event log | "health flag <name> set" and "... cleared" at every change, and a message of the owning service |

A flag follows the condition: it is set while the condition is present and cleared when it is gone, unless the table says "until restart". Flags are not latched and need no acknowledgement.

History since the start, kept in RAM and readable on every interface. `sys.clear_fault_history` (button Clear history on the Diagnostics page) clears it; a flag that is set at that moment keeps its cause and setting time and counts once:

| Parameter | Content |
|---|---|
| `sys.health_history` | Bit mask of all flags that were set at any time since the start |
| `sys.fault_name.<n>` | Name of the flag with bit number n - 1 |
| `sys.fault_count.<n>` | Number of times the flag was set |
| `sys.fault_set_time.<n>` | Uptime of the last setting; not available while the flag was never set |
| `sys.fault_clear_time.<n>` | Uptime of the last clearing; not available while the flag was never set or is set |
| `sys.fault_detail.<n>` | Cause recorded while the flag was set the last time; kept after it is cleared; empty when the flag has no recorded cause. Not in the SNMP MIB |

Recorded causes (at most 47 characters; ports are named PD-Port1.., USBA-Port1..):

| Flag | Cause text |
|---|---|
| `vin_under`, `vin_over` | Supply voltage and the limit, for example "input 15.42 V, limit 16.00 V" |
| `pd_comm` | Ports whose controller does not answer: "PD-Port2 no answer" |
| `pd_fault` | Per port, from the bits read with STATUS1.FAULT: "pin shorted to supply" (SHORT_VBATT), "FAULT while hot" (NTC event or warning 2), "FAULT, CC limit seen" (CC_CV), otherwise "FAULT, no cause bit"; "off after a fault" while the output is held off without a cause read. FAULT itself does not tell over-current from over-temperature or a short; the registers and the phase are in `pd.fault_registers` and `pd.fault_phase` |
| `pd_profile` | Per port: "profile not written" or "protection not written" |
| `usba_fault` | Per port: "overload, power switch fault", or "off after a fault" while the output is held off |
| `usba_limit` | Per port: the first violated limit, for example "USBA-Port1 current above limit" |
| `settings` | "no valid settings stored, defaults in use" or "settings could not be written to the EEPROM" |
| `task_stalled` | Name of the task |

The web interface shows the cause together with the meaning of the flag on the Diagnostics page, Fault history.

Further counters: `pd.fault_events.<n>`, `usba.fault_events.<n>`, `usba.limit_events.<n>`, `sys.i2c_errors`, `sys.smbus_errors`, the CAN error, recovery and frame counters, and the event log.

## 2. Flags

| Bit | Value | Name | Condition | Detected by | Checked | Heartbeat |
|---:|---|---|---|---|---|---|
| 0 | 0x00001 | `pgood_low` | `PGOOD_COMBINED` inactive: 3.3 V or 5 V rail not good | power_mon | every 250 ms | fault |
| 1 | 0x00002 | `vin_under` | Supply voltage below 16.0 V | power_mon | every 250 ms | fault |
| 2 | 0x00004 | `vin_over` | Supply voltage above 21.0 V | power_mon | every 250 ms | fault |
| 3 | 0x00008 | `pd_comm` | The controller of a port whose enable output is on does not answer, 1.5 s or more after the output was switched on | pd_ports | every 250 ms | fault |
| 4 | 0x00010 | `pd_fault` | A PD controller reported a fault event (over-current, over-temperature, short to supply) in the last poll | pd_ports | every 250 ms | fault |
| 5 | 0x00020 | `usba_fault` | The power switch of an enabled rear USB-A port signals a fault | usba_ports | every 250 ms | fault |
| 6 | 0x00040 | `usb_host_fault` | The power switch of the front USB-A connector signals a fault | usb | every 50 ms | fault |
| 7 | 0x00080 | `expander` | MCP23017 or TCA9548A does not answer | pd_ports | every 250 ms; a new start of both devices is tried every 5 s | fault |
| 8 | 0x00100 | `settings` | No valid configuration in the EEPROM at start-up, or a configuration write failed | settings | at start-up and at every write | - |
| 9 | 0x00200 | `ext_flash` | W25Q128JV not detected at start-up, or not answering in two checks in a row | start-up, power task | at start-up and every 10 s | - |
| 10 | 0x00400 | `ethernet` | Network stack or PHY initialisation failed | net | at start-up, until restart | - |
| 11 | 0x00800 | `can_bus_off` | CAN controller is bus-off | can_bus | in the CAN task | - |
| 12 | 0x01000 | `usb_stack` | USBX, the device stack or the host stack could not be started, or a role change failed | usb | at start-up and at a role change, until restart | - |
| 13 | 0x02000 | `power_monitor` | PAC1720 does not answer (three polls in a row) | usba_ports | every 250 ms; contact is tried again every 5 s | - |
| 14 | 0x04000 | `adc` | An ADC conversion failed | power_mon | every 250 ms | - |
| 15 | 0x08000 | `task_stalled` | A supervised task stopped reporting progress | supervisor | every 20 ms | - |
| 16 | 0x10000 | `pd_profile` | The stored power profile of a port in the mode "stored profile" could not be written to its controller | pd_ports | every 250 ms; the write is repeated every 5 s | fault |
| 17 | 0x20000 | `eeprom` | AT24C256C does not answer in two checks in a row | power task | every 10 s | - |
| 18 | 0x40000 | `phy` | The Ethernet PHY does not answer on the management interface (MDIO) | port/mx_phy1 | at start-up and whenever the link state is read | - |
| 19 | 0x80000 | `usba_limit` | A warning limit of a rear USB-A port that has been on for 1 s (`CFG_USBA_LIMIT_SETTLE_MS`) is violated: reported voltage or current magnitude outside the limits of the kinds enabled in `usba.alert_enable` | usba_ports | every 250 ms | fault |

Thresholds and periods: `CFG_VIN_UNDERVOLTAGE_MV`, `CFG_VIN_OVERVOLTAGE_MV`, `CFG_PD_CONTROLLER_START_MS`, `CFG_PD_HW_RETRY_MS`, `CFG_PD_PROFILE_RETRY_MS`, `CFG_PERIPH_CHECK_PERIOD_MS`, `CFG_USBA_MONITOR_RETRY_MS` in `CONFIG.h`. The bit values are part of the external interfaces and do not change between firmware versions. The status broadcast on CAN carries the bits 0 to 15; the bits 16 to 19 are read with a GET of `sys.health`.

## 3. Effects and recovery

| Flag | Effect on operation | Recovery |
|---|---|---|
| `pgood_low` | Reported only | Clears when the rails are good again |
| `vin_under`, `vin_over` | Reported only. The MPQ4242-0001 controllers switch their outputs off by their own input over-voltage protection between 21.4 V and 23.4 V (typical 22.4 V) and resume about 2 V lower; the limit of 21.0 V lies below the lowest trip voltage | Clears when the voltage is inside the limits |
| `pd_comm` | The values the controller reports are not available (`pd.comm_ok` = 0, "not available" on the web page); the enable output keeps its state | Clears when the controller answers again. `pd.restart` restarts a controller through its enable input |
| `pd_fault` | Counted in `pd.fault_events`. The controller protects the port itself (over-current, over-temperature, short of a connector pin to the supply). The firmware records the status registers and the phase of the connection (`pd.fault_registers`, `pd.fault_phase`), switches the enable output of the port off once `CFG_PD_FAULT_CONFIRM_POLLS` polls in a row (default 1) read the fault, and handles the fault as configured (section 3.1). The flag stays set while the port is off because of the fault | Manual: `pd.fault_clear`, or switching the port off and on. Automatic: after the retry delay |
| `usba_fault` | Counted in `usba.fault_events`. The AP22653 limits or switches off the port itself. The firmware switches the enable output of the port off and handles the fault as configured (section 3.1) | Manual: `usba.fault_clear`, or switching the port off and on. Automatic: after the retry delay |
| `usb_host_fault` | Reported only; the front port switch protects itself | Clears when the fault signal is released |
| `expander` | PD ports cannot be switched or read; PD polling is stopped | The firmware resets the I2C switch and starts both devices again every 5 s; the flag clears when they answer and the enable outputs are set again |
| `settings` | Defaults (at start-up) or the configuration in RAM (after a failed write) stay in effect | Clears with the next successful write |
| `ext_flash` | Firmware reception and installation fail with "external flash" | Clears when the flash answers again |
| `ethernet` | No network services | Restart |
| `can_bus_off` | No CAN communication | The firmware restarts the controller; it rejoins the bus after the recovery sequence (129 x 11 recessive bits). Counted in `can.recoveries` |
| `usb_stack` | No USB console, no memory stick, or only one of them | Restart |
| `power_monitor` | USB-A voltage, current and power are not available; the USB-A outputs can still be switched | Clears when the PAC1720 answers again; its configuration is then written again |
| `adc` | Supply voltage, current and power, CAN supply current and power and the management VBUS voltage are not available for that cycle | Clears with the next successful cycle |
| `task_stalled` | The watchdog is no longer refreshed | Watchdog reset |
| `pd_profile` | The controller keeps the objects it has; `pd.profile_state` = 3 | Clears when a write succeeds, or when the port is set back to the factory configuration and applied |
| `eeprom` | Configuration changes cannot be stored (`settings` follows at the next write) | Clears when the EEPROM answers again |
| `phy` | The link state cannot be read | Clears when the PHY answers again |
| `usba_limit` | Counted in `usba.limit_events`. Reported only; a limit of the PAC1720 does not switch a port | Clears when the measured values are inside the limits |

### 3.1 Fault recovery of the ports

Specification 3.3, 9.3, 15.5. Code: `services/fault_recovery`. A fault is the fault status of the MPQ4242 of a USB-C PD port, or the fault output of the AP22653 of a USB-A port, while the port is switched on. The settings are per port and stored in the EEPROM.

| Setting | Parameter | Range | Default |
|---|---|---|---|
| Recovery | `pd.fault_recovery`, `usba.fault_recovery` | 0 manual, 1 automatic | 0 manual |
| Retry limit | `pd.fault_retry_limit`, `usba.fault_retry_limit` | 0 to 255, 0 = no limit | 3 |
| Retry delay | `pd.fault_retry_delay`, `usba.fault_retry_delay` | 1 to 3600 s | 5 s |

| State (`pd.fault_state`, `usba.fault_state`) | Output | Leaves the state |
|---|---|---|
| 0 no fault action | as requested | on a fault |
| 1 waiting for the retry (automatic) | off | after the retry delay the output is switched on again and the retry is counted (`pd.fault_retries`, `usba.fault_retries`) |
| 2 latched | off | `pd.fault_clear` / `usba.fault_clear` = 1, or the port is switched off and on by the user |

- Manual recovery: the first fault latches the port.
- Automatic recovery: a fault switches the port off for the retry delay. When the retry limit is reached, the next fault latches the port. The retry counter is cleared when the fault is cleared and after 60 s without a fault (`CFG_FAULT_RETRY_RESET_MS`).
- Automatic recovery is off by default.
- The requested state of the port (`pd.enable`, `usba.enable`) is not changed by a fault; the state the user asked for and the actual state stay separate.
- The events are written to the event log.

The defaults 3 retries, 5 s and the 60 s after which the counter is cleared are values chosen during implementation; the specification defines none.

Protective switch-off itself is done in hardware by the MPQ4242 controllers and the AP22653 switches. The protection thresholds of the MPQ4242 that can be set are described in Hardware driver documentation, section 1.

A PD controller is identified when its port is switched on for the first time (`pd.present` becomes 1). A controller whose enable input is low has no I2C interface; that it does not answer then is not a fault.

## 4. Watchdog and task supervision

- The independent watchdog is started by the supervisor task with the period generated by STM32CubeMX2 (131 s in the current project).
- The power, CAN, USB and network tasks report progress in every cycle. The supervisor refreshes the watchdog only while each of them reported within `CFG_WATCHDOG_TASK_TIMEOUT_MS` (30 s).
- When a task stops reporting, `task_stalled` is set, a log entry names the task, and the watchdog is no longer refreshed; the device resets when the watchdog period ends.
- Long operations (firmware installation, copy of the running firmware) report progress from inside, so they are not mistaken for a stalled task.
- After the reset, `sys.reset_cause` has bit 3 (value 8) set.

The web server, SNMP and command line tasks are not supervised: they block while waiting for requests, and their failure does not affect the power functions.

## 5. Heartbeat LED

| Pattern | Meaning |
|---|---|
| 2 s cycle (1 s on, 1 s off) | Running, no flag of the fault group set |
| 0.4 s cycle | At least one of `pgood_low`, `vin_under`, `vin_over`, `pd_comm`, `pd_fault`, `usba_fault`, `usb_host_fault`, `expander`, `pd_profile`, `usba_limit` is set |
| Stops changing | The supervisor task is not running |

The periods are `CFG_HEARTBEAT_PERIOD_MS` and `CFG_HEARTBEAT_FAULT_PERIOD_MS`. With `CFG_HEARTBEAT_PWM_HZ` > 0 the LED fades instead of blinking.

## 6. Other indicators

| Indicator | Behaviour |
|---|---|
| Ethernet link LED (`PHY_LINK_LED`) | On while the Ethernet link is up |
| CAN connector indicator (`CAN_LINKDET`) | Active-high output. On: CAN device detected. Blinking 500 ms: connector supply on, no device. Off otherwise. Not connected on revision 1.0.0 |

## 7. Event log

32 entries in RAM, each with sequence number, uptime, level and text. Readable on the web page, through `GET /api/log` and with `log` on the USB command line. Entries are written for: start (firmware version, reset cause), configuration load and store, port switching, PD controllers not found, CAN supply and termination changes, network link and address changes, USB role changes and memory stick handling, firmware update steps and failures, restore and storage of the factory calibration, storage of the factory information, password and protection changes, failed logins, stalled tasks. The log is lost with a restart.

## 8. Limits

- The history of the flags is kept in RAM and starts empty after a restart: there is no persistent fault history.
- A fault output of the AP22653 that is active for a short time while a load is plugged in is handled like every other fault; with manual recovery it latches the port. Whether this occurs has to be seen on the hardware.
- The limits of the PAC1720 are reported and do not switch a port.
- No fault behaviour has been verified on hardware.
