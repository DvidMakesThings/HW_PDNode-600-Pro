#!/usr/bin/env python3
"""!
@file    gen_param_reference.py
@brief   PDNode-Mini - generate docs/parameter-reference.md from the parameter table.

The parameter table in services/param/param_table.c is the single definition
of everything the device exposes on the web interface, the USB command line,
CAN, SNMP and the Prometheus endpoint. This tool reads the table and writes
the reference document with the address of every parameter on every
interface, so the document cannot drift away from the code.

Usage:
    python gen_param_reference.py            write docs/parameter-reference.md
    python gen_param_reference.py --check    exit code 1 when the file is not up to date

Run it after every change of the table. A parameter without an entry in
DESCRIPTIONS below is reported as an error.
"""

import argparse
import re
import sys
from pathlib import Path

FIRMWARE = Path(__file__).resolve().parent.parent
TABLE = FIRMWARE / "services" / "param" / "param_table.c"
OUTPUT = FIRMWARE / "docs" / "parameter-reference.md"
HEADERS = [FIRMWARE / "CONFIG.h", FIRMWARE / "services" / "param" / "param_table.h",
           FIRMWARE / "services" / "settings" / "settings.h", FIRMWARE / "services" / "health" / "health.h",
           FIRMWARE / "drivers" / "mpq4242" / "mpq4242.h", FIRMWARE / "drivers" / "pac1720" / "pac1720.h"]

GROUP_TITLES = {
    "sys": "System", "in": "Supply input", "pd": "USB-C PD ports", "usba": "Rear USB-A ports",
    "usb": "Management USB", "can": "CAN", "net": "Network", "snmp": "SNMP", "fw": "Firmware update",
    "cal": "Calibration", "auth": "Password protection", "pdlib": "USB-PD profile library",
}

DESCRIPTIONS = {
    "sys.name": "Product name.",
    "sys.vendor": "Vendor name.",
    "sys.hw_version": "Hardware revision from the factory information, otherwise the revision the firmware was built for.",
    "sys.fw_version": "Firmware version, major.minor.patch.",
    "sys.label": "Free-text label of the unit (location, rack, ...).",
    "sys.uptime": "Time since the last reset.",
    "sys.health": "Health flags as a bit mask, see the fault specification.",
    "sys.reset_cause": "Cause of the last reset, bit mask: 1 power-on, 2 reset pin, 4 software, 8 watchdog, 16 low-power.",
    "sys.serial": "Serial number from the factory information, otherwise the unique ID of the MCU.",
    "sys.unsaved": "1 while configuration changes wait to be written to the EEPROM.",
    "sys.save": "Write 1: store pending configuration changes now.",
    "sys.reboot": "Write 1: store the configuration and restart.",
    "sys.factory_reset": "Write 1: user configuration to defaults, calibration to factory calibration, restart.",
    "sys.heap_free": "Free FreeRTOS heap.",
    "sys.heap_size": "Size of the FreeRTOS heap.",
    "sys.heap_min_free": "Smallest free FreeRTOS heap since the start.",
    "sys.restart_required": "1 = a setting that is used after a restart has been changed since the start.",
    "sys.health_history": "Health flags that were set at any time since the start, bit mask.",
    "sys.fault_name": "Short name of the health flag; the instance is the bit number + 1.",
    "sys.fault_detail": "Cause recorded the last time the health flag was set, for example which port and what "
                        "happened (\"PD-Port2 over-current\"); kept after the flag is cleared; empty while no "
                        "cause was recorded. Since the start; the instance is the bit number + 1.",
    "sys.clear_meas_history": "Write 1: erase the measurement history of all ports and the supply input in the "
                              "external flash (seven rings, block by block, in the background; see "
                              "sys.meas_clearing). History reads answer busy meanwhile; logging continues "
                              "afterwards in the running boot session.",
    "sys.meas_clearing": "1 = the measurement history is being cleared (sys.clear_meas_history).",
    "sys.clear_fault_history": "Write 1: clear the fault history (sys.health_history, sys.fault_count, "
                               "sys.fault_set_time, sys.fault_clear_time, sys.fault_detail) of every flag that is "
                               "not set; a flag that is set keeps its cause and setting time and counts once.",
    "sys.fault_count": "Number of times the health flag was set since the start.",
    "sys.fault_set_time": "Uptime at which the flag was set the last time; not available while it was never set.",
    "sys.fault_clear_time": "Uptime at which the flag was cleared the last time; not available while the flag was "
                            "never set or is set.",
    "sys.task_count": "Number of tasks in the task list.",
    "sys.task_name": "Name of the task; not available for an unused entry of the list. The list holds every "
                     "task of the scheduler (application and middleware) when the kernel is built with "
                     "configUSE_TRACE_FACILITY, otherwise the application tasks.",
    "sys.task_stack_free": "Stack of the task that was never used since the start (FreeRTOS high-water mark), "
                           "read every 5 s.",
    "sys.task_supervised": "1 = the supervisor checks that the task reports progress.",
    "sys.i2c_errors": "Failed transfers on I2C1 (EEPROM, port expander, I2C switch, PD controllers) since the "
                      "start.",
    "sys.smbus_errors": "Failed transfers on I2C2 (SMBus of the PAC1720) since the start.",
    "sys.watchdog": "1 = the firmware was built with the watchdog switched on (CFG_WATCHDOG_ENABLE).",
    "in.voltage": "Measured supply voltage, calibrated. Not available before the first measurement and while a "
                  "measurement fails.",
    "in.current": "Measured supply current, calibrated, as a magnitude (never negative). Not available before the "
                  "first measurement and while a measurement fails.",
    "in.power": "Supply power, measured voltage x measured current.",
    "in.pgood": "1 = 3.3 V and 5 V rails good (PGOOD_COMBINED).",
    "in.reference": "Measured value of the 1.25 V reference of the current sense amplifiers.",
    "pd.count": "Number of USB-C PD ports managed.",
    "pd.enable": "Output enable of the port. Stored.",
    "pd.present": "1 = the controller of the port has been identified since the start.",
    "pd.attached": "1 = the controller reports an attached sink.",
    "pd.measured_voltage": "Measured: VBUS voltage of the port, taken by the ADC through the analog multiplexer. "
                           "Not available before the first measurement. 0 while the output of the port is off (pd.enable 0 or held off after a fault).",
    "pd.contract_power": "Reported by the controller: power of the negotiated contract. Not a measurement.",
    "pd.pdo": "Number of the selected power data object as reported by the controller, 0 = no contract.",
    "pd.pps": "1 = the selected object is a programmable supply (PPS).",
    "pd.fault": "1 = the controller reported a fault event in the last poll (STATUS1.FAULT: OCP, OTP or a pin "
                "shorted to the supply; the bit does not say which). See pd.fault_registers.",
    "pd.fault_events": "Number of polls in which the controller reported a fault, since the start.",
    "pd.sink_max_current": "Reported by the controller: current the sink asked for together with the capability "
                           "mismatch bit. Not available without a mismatch. Not a measurement.",
    "pd.vout_register": "Content of the output voltage register of the controller. A setting, not a measurement.",
    "pd.comm_ok": "1 = the controller answered in the last poll. While 0, the values the controller reports are "
                  "not available.",
    "pd.current_limit": "1 = the controller reported constant-current limiting.",
    "pd.name": "Name of the port. Stored.",
    "pd.state": "Level of the enable output of the port read back from the port expander, 1 = on.",
    "pd.startup": "State of the port after a start: 0 off, 1 on, 2 the state it had when it was last switched. "
                  "Stored.",
    "pd.contract_voltage": "Voltage of the selected fixed object. Not available without a contract and for a PPS "
                           "contract, because the controller does not report the voltage the sink requested. "
                           "Not a measurement.",
    "pd.contract_current": "Contract power divided by the voltage of the selected object (for PPS: its highest "
                           "voltage). Not available without a contract. Not a measurement.",
    "pd.cable_5a": "1 = the controller detected a cable for 5 A.",
    "pd.mismatch": "1 = the sink set the capability mismatch bit.",
    "pd.plug_flipped": "1 = CC2 is the active CC line.",
    "pd.temp_warning": "Over-temperature warnings of the controller: bit 0 warning 1, bit 1 warning 2.",
    "pd.status_raw": "Registers STATUS1, STATUS2, STATUS3 and FW_REV of the last poll, hexadecimal. STATUS1 bit 2 "
                     "(0x04, OTP_PAGE) is 1 on a controller with a programmed factory configuration "
                     "(MPQ4242-0001) and is not a fault.",
    "pd.controller": "Type of the controller with the suffix and revision of its factory configuration.",
    "pd.age": "Time since the status of the controller was read.",
    "pd.profile_mode": "0 = the controller keeps its factory configuration, 1 = the stored profile is written to "
                       "the controller. Stored; takes effect with pd.profile_apply or at the next start. Writing 0 "
                       "also sets pd.profile_source to 0.",
    "pd.profile_source": "Library profile the stored profile of the port follows, 1..pdlib.count; 0 = a table of "
                         "its own. Writing n copies library profile n into the stored profile and sets "
                         "pd.profile_mode to 1; it takes effect with pd.profile_apply. A profile that is not in use "
                         "(empty pdlib.name) is refused. Changing an object of the port or pd.profile_copy sets it "
                         "back to 0. Stored.",
    "pd.profile_state": "0 factory configuration in effect, 1 stored profile written and read back, 2 waiting for "
                        "the controller, 3 writing failed.",
    "pd.profile_apply": "Write 1: put the stored profile mode and profile into effect.",
    "pd.profile_copy": "Write 1: copy the objects read from the controller into the stored profile.",
    "pd.restart": "Write 1: restart the controller through its enable input.",
    "pd.hard_reset": "Write 1: the controller sends a USB PD hard reset to the attached device, which then negotiates again. VBUS drops to 0 V for a short time.",
    "pd.fault_recovery": "Recovery after a fault reported by the controller: 0 manual (the output stays off "
                         "until the fault is cleared), 1 automatic (the output is switched on again after "
                         "the retry delay). Stored.",
    "pd.fault_retry_limit": "Automatic recovery: largest number of retries before the fault is latched, "
                            "0 = no limit. Stored.",
    "pd.fault_retry_delay": "Automatic recovery: time the output stays off before a retry. Stored.",
    "pd.fault_state": "Fault recovery state: 0 no fault action, 1 output off and waiting for the retry, "
                      "2 output off until the fault is cleared (latched).",
    "pd.fault_retries": "Automatic retries since the retry counter was cleared. The counter is cleared with "
                        "the fault and after 60 s without a fault.",
    "pd.fault_clear": "Write 1: clear the fault of the port; the output returns to the requested state.",
    "pd.fault_registers": "Last poll that read STATUS1.FAULT, taken before the firmware reacts: STATUS1, STATUS2 "
                          "and STATUS3 as read, STATUS1 and STATUS2 of the poll before, and the number of polls in "
                          "a row with the fault bit, for example \"S1 8C S2 08 S3 28, before 84 08, 1x\". Not "
                          "available while no fault was read since the start.",
    "pd.fault_phase": "Phase of that fault: \"no sink\", \"attach +<ms>, no contract\", \"negotiation, attach "
                      "+<ms>\", \"PDO<a>>PDO<b> +<ms>\" (the selected object changed <ms> before: VBUS moves to "
                      "the new voltage) or \"contract PDO<n> +<ms>\". Timing resolution: the poll period.",
    "pd.fault_vbus": "VBUS measured in the poll that read the fault.",
    "pd.fault_time": "Uptime at that fault.",
    "pd.fault_setpoint": "Settings of the converter read in the poll of that fault: output voltage (VOUT_H/VOUT_L) "
                         "and constant-current limit (IOUT_LIM, converted from the 10 mOhm the controller assumes to "
                         "the fitted 12 mOhm shunt), and whether the controller ran the factory profile "
                         "or the profile written by the firmware.",
    "pd.prot_mode": "Protection settings of the controller: 0 the controller keeps the settings of its factory configuration, 1 the stored settings are written and checked every 2 s. Stored. After a change back to 0 the controller keeps the written values until it is restarted (pd.restart).",
    "pd.prot_state": "0 nothing written, 1 the controller holds the stored protection settings, 2 waiting for the controller, 3 writing failed.",
    "pd.prot_copy": "Write 1: copy the protection settings read from the controller into the stored settings.",
    "pd.prot_otp_threshold": "Thermal shutdown threshold, OTP_THRESHOLD code: 0 = 155, 1 = 165, 2 = 175, 3 = 185 degC. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_otw1_threshold": "First temperature warning, OTW1_THRESHOLD code: 0 = off, 1..7 = 105..165 degC in steps of 10 degC. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_otw2_threshold": "Second temperature warning, OTW2_THRESHOLD code: 0 = off, 1..7 = 105..165 degC in steps of 10 degC. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_cc_blank_time": "Blank time of the output current limit, CC_BLANK_TIMER code: 0 = none, 1 = 2 ms, 2 = 16 ms, 3 = 32 ms. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_peak_limit": "Peak current limit in boost mode, PEAK_CL code: 0 = 8 A, 1 = 12 A, 2 = 16 A, 3 = 20 A. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_vin_low1_threshold": "First input voltage threshold (power reduced to pd.prot_vin_low1_power), VBATT_LOW_THLD1 code: 0 = off, 1..15 = 12.6 V..7.0 V in steps of 0.4 V. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_vin_low2_threshold": "Second input voltage threshold (power reduced to pd.prot_vin_low2_power), VBATT_LOW_THLD2 code: 0 = off, 1..15 = 11.8 V..6.2 V in steps of 0.4 V. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_vin_low3_threshold": "Input voltage threshold at which the controller shuts down, VBATT_LOW_THLD3 code: 0 = off, 1..15 = 9.8 V..4.2 V in steps of 0.4 V. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_vin_low_blank_time": "Blank time of the input voltage thresholds, VBATT_LOW_BLK code: 0 = 10 ms, 1 = 160 ms, 2 = 320 ms, 3 = 640 ms. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_vin_low1_power": "Power below the first input voltage threshold, VBATT_LOW1_PDP in units of 0.5 W. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_vin_low2_power": "Power below the second input voltage threshold, VBATT_LOW2_PDP in units of 0.5 W. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_otw1_power": "Power above the first temperature warning, OTW1_PDP in units of 0.5 W. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.prot_otw2_power": "Power above the second temperature warning, OTW2_NTC_PDP in units of 0.5 W. Stored; written to the controller while pd.prot_mode is 1.",
    "pd.profile_writes": "Number of times the profile was written to the controller since the start.",
    "pd.measured_age": "Time since the VBUS voltage of the port was measured.",
    "pd.advertised_max_power": "Largest voltage x current of the objects read back from the controller.",
    "pd.profile_max_power": "Largest voltage x current of the objects enabled in the stored profile.",
    "pd.profile_modified": "1 = the stored mode or profile was changed and pd.profile_apply has not been written "
                           "since.",
    "pd.measured_current": "Measured output current of the port. Always not available on hardware 1.0.0: there is "
                           "no current sensor in the port outputs and the controller has no such register. 0 while the output of the "
                           "port is off.",
    "pd.measured_power": "Measured output power of the port. Always not available on hardware 1.0.0. 0 while the "
                         "output of the port is off.",
    "pd.current_source": "Current the web interface shows in the graph of a port that is on, set at build time "
                         "with CFG_PD_CURRENT_SOURCE: 0 the logged total supply input current of the unit as an "
                         "extra line (no current measurement per port, hardware 1.0.0), 1 the measured current "
                         "of the port (pd.measured_current).",
    "pd.short_to_supply": "1 = the controller reports a connector pin shorted to the supply.",
    "pd.pdo1_current": "Current of object 1 (fixed 5 V) in the stored profile. Stored.",
    "pd.ntc_event": "1 = the controller reports an NTC event.",
    "pd.input_low": "Input voltage flags of the controller: bit 0 below threshold 1, bit 1 below threshold 2.",
    "usba.count": "Number of rear USB-A power ports.",
    "usba.enable": "Output enable of the port. Stored.",
    "usba.fault": "1 = the power switch of the port signals a fault.",
    "usba.voltage": "Measured port voltage, calibrated. Not available while the power monitor does not answer."
                    " 0 while the output of the port is off (usba.enable 0 or held off after a fault).",
    "usba.current": "Measured port current, calibrated, as a magnitude (never negative). Not available while the "
                    "power monitor does not answer. 0 while the output of the port is off.",
    "usba.power": "Port power, measured voltage x measured current. 0 while the output of the port is off.",
    "usba.name": "Name of the port. Stored.",
    "usba.state": "Level of the enable output of the port read back from the pin, 1 = on.",
    "usba.startup": "State of the port after a start: 0 off, 1 on, 2 the state it had when it was last switched. "
                    "Stored.",
    "usba.limit_status": "Warning limits violated in the last poll, bit mask: 1 voltage high, 2 voltage low, 4 "
                         "current high, 8 current low. Checked by the firmware on the reported voltage and current "
                         "for the kinds enabled in usba.alert_enable, once the port has been on for "
                         "CFG_USBA_LIMIT_SETTLE_MS (1 s); 0 while the port is off.",
    "usba.limit_events": "Number of polls with a violated limit since the start.",
    "usba.fault_events": "Number of times the power switch signalled a fault since the start.",
    "usba.fault_state": "Fault recovery state: 0 no fault action, 1 output off and waiting for the retry, "
                        "2 output off until the fault is cleared (latched).",
    "usba.fault_retries": "Automatic retries since the retry counter was cleared. The counter is cleared "
                          "with the fault and after 60 s without a fault.",
    "usba.fault_recovery": "Recovery after a fault signalled by the power switch: 0 manual (the output stays "
                           "off until the fault is cleared), 1 automatic (the output is switched on again "
                           "after the retry delay). Stored.",
    "usba.fault_retry_limit": "Automatic recovery: largest number of retries before the fault is latched, "
                              "0 = no limit. Stored.",
    "usba.fault_retry_delay": "Automatic recovery: time the output stays off before a retry. Stored.",
    "usba.fault_clear": "Write 1: clear the fault of the port; the output returns to the requested state.",
    "usba.full_scale": "Full scale of the current measurement with the range that is set in the PAC1720.",
    "usba.age": "Time since the port was measured.",
    "usba.alert": "1 = the alert output of the PAC1720 is active.",
    "usba.monitor_ok": "1 = the PAC1720 answers.",
    "usba.config_applied": "1 = the stored monitor configuration of the port was written to the PAC1720 and read "
                           "back.",
    "usba.voltage_high": "Upper voltage limit of the monitor; default 5.5 V. Stored.",
    "usba.voltage_low": "Lower voltage limit of the monitor; default 4.5 V. Stored.",
    "usba.current_high": "Upper current limit of the monitor for the reported current; default 0.7 A. The monitor "
                         "compares its uncorrected reading, so the limit is written lowered by "
                         "CFG_PAC_CURRENT_OFFSET_MA. Stored.",
    "usba.current_low": "Lower current limit of the monitor for the reported current; default 0 A. Written to the "
                        "monitor like usba.current_high. Stored.",
    "usba.alert_enable": "Limits that drive the alert output: bit 0 voltage limits, bit 1 current limits. Stored.",
    "usba.current_sample_time": "Current sampling time, PAC1720 code: 0 = 2.5 ms, 1 = 5 ms, 2 = 10 ms, 3 = 20 ms, "
                                "4 = 40 ms, 5 = 80 ms, 6 = 160 ms, 7 = 320 ms. Stored.",
    "usba.current_averaging": "Current averaging, PAC1720 code: 0 = off, 1 = 2, 2 = 4, 3 = 8 samples. Stored.",
    "usba.current_range": "Range of the shunt voltage, PAC1720 code: 0 = +/-10 mV, 1 = +/-20 mV, 2 = +/-40 mV, "
                          "3 = +/-80 mV. Stored.",
    "usba.voltage_sample_time": "Voltage sampling time, PAC1720 code: 0 = 2.5 ms, 1 = 5 ms, 2 = 10 ms, 3 = 20 ms. "
                                "Stored.",
    "usba.voltage_averaging": "Voltage averaging, PAC1720 code: 0 = off, 1 = 2, 2 = 4, 3 = 8 samples. Stored.",
    "usb.role": "Role of the management USB controller: 0 stopped, 1 device (USB-C), 2 host (front USB-A).",
    "usb.mgmt_attached": "1 = a host is attached to the management USB-C port.",
    "usb.mgmt_vbus": "Measured VBUS voltage of the management USB-C port, calibrated. Not available while a "
                     "measurement fails.",
    "usb.console": "1 = the USB serial console is open.",
    "usb.stick": "1 = a USB memory stick is mounted.",
    "usb.front_fault": "1 = the power switch of the front USB-A connector signals a fault.",
    "usb.pool_free": "Free bytes of the USBX memory pool. Not available before USBX has been initialised.",
    "usb.pool_min_free": "Smallest free size of the USBX memory pool since the start. Not available before "
                         "USBX has been initialised.",
    "usb.pool_size": "Size of the USBX memory pool. Not available before USBX has been initialised.",
    "can.node_id": "Node address of the unit. Stored; takes effect immediately.",
    "can.supply": "Supply of the CAN connector. Stored.",
    "can.termination": "120 ohm bus termination. Stored.",
    "can.tx_fd": "Format of transmitted frames: 0 Classic CAN, 1 CAN FD. Stored.",
    "can.status_period": "Period of the status broadcast, 0 = off. Stored.",
    "can.current": "Measured current of the CAN connector supply, calibrated, as a magnitude (never negative). Not "
                   "available while a measurement fails.",
    "can.bus_off": "1 = the CAN controller is bus-off.",
    "can.tx_errors": "Transmit error counter of the CAN controller.",
    "can.rx_errors": "Receive error counter of the CAN controller.",
    "can.rx_frames": "Frames received since the start.",
    "can.tx_frames": "Frames transmitted since the start.",
    "can.peer": "1 = frames from another CAN device were received within the detection time.",
    "can.power": "Power of the CAN connector supply, calculated from supply voltage x CAN current.",
    "can.nominal_bitrate": "Nominal bit rate, 0 = bit timing of the generated project. Stored; used after a "
                           "restart.",
    "can.data_bitrate": "Data bit rate of CAN FD frames, 0 = bit timing of the generated project. Stored; used "
                        "after a restart.",
    "can.active_nominal_bitrate": "Nominal bit rate in use.",
    "can.active_data_bitrate": "Data bit rate in use.",
    "can.supply_state": "Level of the connector supply output read back from the pin, 1 = on.",
    "can.termination_state": "Level of the termination output read back from the pin, 1 = connected.",
    "can.recoveries": "Number of recoveries from bus-off since the start.",
    "can.rx_dropped": "Received frames that were lost because the receive queue was full, since the start.",
    "can.error_passive": "1 = the CAN controller is error passive.",
    "can.error_warning": "1 = an error counter of the CAN controller reached the warning limit.",
    "can.tx_brs": "1 = CAN FD frames are sent with bit-rate switching. Stored.",
    "can.nominal_sample_point": "Sample point of the nominal bit timing in use.",
    "can.data_sample_point": "Sample point of the data bit timing in use.",
    "can.bitrate_fallback": "1 = a stored bit rate could not be set at the start; the generated timing is in use.",
    "net.dhcp": "1 = address by DHCP, 0 = static address. Stored; takes effect after a restart.",
    "net.ip": "Static IPv4 address. Stored; takes effect after a restart.",
    "net.mask": "Static netmask. Stored; takes effect after a restart.",
    "net.gateway": "Static gateway. Stored; takes effect after a restart.",
    "net.dns": "Static DNS server. Stored; takes effect after a restart.",
    "net.hostname": "Host name and mDNS name (letters, digits, hyphen). Stored; takes effect after a restart.",
    "net.mac": "MAC address in use.",
    "net.link": "1 = Ethernet link up.",
    "net.speed": "Negotiated link speed.",
    "net.active_ip": "IPv4 address in use.",
    "net.active_mask": "Netmask in use.",
    "net.active_gateway": "Gateway in use.",
    "net.mdns": "1 = the unit announces its host name by mDNS. Stored; takes effect after a restart.",
    "net.full_duplex": "1 = the link is full duplex.",
    "net.metrics": "1 = the Prometheus endpoint /metrics is served. Stored; takes effect immediately.",
    "net.heap_size": "Size of the LwIP heap. Not available before the network stack has been started.",
    "net.heap_used": "Bytes of the LwIP heap in use.",
    "net.heap_max_used": "Largest number of bytes of the LwIP heap in use since the start.",
    "net.heap_errors": "Allocations from the LwIP heap that failed since the start.",
    "net.pbuf_count": "Number of buffers in the LwIP receive buffer pool.",
    "net.pbuf_used": "Receive buffers in use.",
    "net.pbuf_max_used": "Largest number of receive buffers in use since the start.",
    "net.pbuf_errors": "Allocations from the receive buffer pool that failed since the start.",
    "snmp.community_ro": "SNMP read community. Stored. Not readable over SNMP.",
    "snmp.community_rw": "SNMP write community. Stored. Not readable over SNMP.",
    "snmp.enable": "1 = the SNMP agent answers requests. Stored; takes effect immediately.",
    "fw.state": "Update service: 0 idle, 1 receiving, 2 verifying, 3 copying, 4 installing.",
    "fw.progress": "Progress of the current update operation.",
    "fw.result": "Result code of the last update operation, 0 = ok (see the firmware update specification).",
    "fw.result_text": "Result of the last update operation as text.",
    "fw.boot_version": "Version of the bootloader. Not available when the bootloader partition holds no version information.",
    "fw.slot_version": "Firmware version of the image in the slot; empty = no valid image.",
    "fw.install": "Write the slot number + 1: install the image of that slot and restart.",
    "fw.capture": "Write the slot number + 1: copy the running firmware into that slot.",
    "cal.channel": "Name and unit of the calibration channel.",
    "cal.raw": "Last reading of the channel before calibration, in mV or mA.",
    "cal.value": "Last reading of the channel after calibration, in mV or mA.",
    "cal.gain": "Gain coefficient, 1000000 = 1.0. Stored.",
    "cal.offset": "Offset coefficient in mV or mA. Stored.",
    "cal.factory_present": "1 = a factory calibration is stored.",
    "cal.restore_factory": "Write 1: replace the active coefficients by the factory calibration.",
    "auth.enabled": "1 = the web interface asks for the password.",
    "auth.password_set": "1 = a password has been set.",
    "pdlib.count": "Number of profiles in the profile library.",
    "pdlib.name": "Name of the library profile; empty = the profile is not in use. Writing a name to an unused "
                  "profile adds it, writing an empty name removes it (ports that followed it keep its voltages as "
                  "their own table, pd.profile_source 0). At first start only profile 1, \"Default\", exists. "
                  "Stored.",
    "pdlib.apply": "Write 1: copy the library profile into every port that follows it (pd.profile_source) and uses "
                   "its stored profile, and put it into effect there.",
    "pdlib.max_power": "Highest power of the objects of the library profile.",
    "pdlib.pdo1_current": "Current of object 1 (fixed 5 V) in the library profile. Stored.",
}

TYPES = {"T_B": ("bool", "INTEGER"), "T_U": ("u32", "Gauge32"), "T_I": ("i32", "INTEGER"),
         "T_S": ("text", "OCTET STRING"), "T_IP": ("IPv4", "IpAddress")}
METRIC_UNITS = {"mV": ("_volts", True), "mA": ("_amperes", True), "mW": ("_watts", True), "ms": ("_seconds", True),
                "s": ("_seconds", False), "%": ("_percent", False), "Mbit/s": ("_mbps", False),
                "ppm": ("_ppm", False), "B": ("_bytes", False), "bit/s": ("_bits_per_second", False),
                "permille": ("_permille", False)}
COUNTER_ENDINGS = ("_frames", "_events", "fault_count", "_writes", "recoveries", "_dropped", "c_errors",
                   "smbus_errors")
PDO_FIELDS = {
    "type": "Kind of object {k} in the stored profile: 0 not advertised, 1 fixed, 2 PPS. The object is checked as "
            "a whole when it is written; to change the kind write 0, then the values, then the kind. Stored.",
    "voltage": "Voltage of object {k} in the stored profile (PPS: highest voltage). Stored.",
    "min_voltage": "Lowest voltage of object {k} in the stored profile when it is a PPS object, otherwise 0. "
                   "Stored.",
    "current": "Current of object {k} in the stored profile. Stored.",
}
ROW = re.compile(r'\{\s*PARAM_ID\((\w+),\s*(\d+)U\),\s*"([^"]+)",\s*"([^"]*)",\s*(\w+),\s*([^,]+?),\s*(\w+),'
                 r'\s*(.+?),\s*(.+?)\s*\},')
PDO_ROW = re.compile(r'^\s*(LIB_PDO_ROWS|PDO_ROWS)\((\d)\),?\s*$', re.M)


def read_macros() -> dict:
    """!
    @brief  Collect the single-line #define values of CONFIG.h, param_table.h,
            settings.h and param_table.c. The first definition of a name is
            kept. CAL_CHANNEL_COUNT, which the table uses, is set to the value
            of SETTINGS_CAL_CHANNELS, or to 8 when that macro is not found.
    @param  None
    @return Dictionary: macro name -> value as written in the source, without
            a trailing comment.
    """
    macros = {}
    for path in HEADERS + [TABLE]:
        for match in re.finditer(r"^#define\s+(\w+)\s+(.+?)\s*(?:/\*.*)?$", path.read_text(encoding="utf-8"), re.M):
            macros.setdefault(match.group(1), match.group(2))
    macros["CAL_CHANNEL_COUNT"] = macros.get("SETTINGS_CAL_CHANNELS", "8")
    return macros


def evaluate(expression: str, macros: dict) -> int:
    """!
    @brief  Evaluate an integer expression of the table. Macro names are
            replaced by their values (up to 12 levels), integer casts and the
            suffixes U and L are removed, and "/" is taken as integer division.
    @param  expression  C expression as written in the table.
    @param  macros      Macro values from read_macros().
    @return Value of the expression.
    """
    text = expression
    for _ in range(12):
        replaced = re.sub(r"\b[A-Za-z_]\w*\b",
                          lambda m: f"({macros[m.group(0)]})" if m.group(0) in macros else m.group(0), text)
        if replaced == text:
            break
        text = replaced
    text = re.sub(r"\(\s*(u?int\d+_t|size_t)\s*\)", "", text)
    text = re.sub(r"\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]+\b", r"\1", text)
    return int(eval(text.replace("/", "//"), {"__builtins__": {}}))  # noqa: S307 - input is the project's own source


def expand_pdo_rows(source: str, macro: str, number: int, macros: dict) -> str:
    """!
    @brief  Expand one use of the macro PDO_ROWS(k) or LIB_PDO_ROWS(k) of
            param_table.c into ordinary table rows: the item numbers
            PDO_ITEM(k, field) are calculated and the name parts are joined
            ("pd.pdo" #k "_type" becomes "pd.pdo2_type").
    @param  source  Text of param_table.c.
    @param  macro   Name of the macro, PDO_ROWS or LIB_PDO_ROWS.
    @param  number  Argument k of the macro, the number of the object.
    @param  macros  Macro values from read_macros().
    @return Text of the four rows, each ending with "},".
    """
    start = source.index("#define " + macro + "(k)")
    text = source[start:source.index("\n\n", start)].replace("\\\n", "\n")
    text = text[text.index("{"):]
    text = re.sub(r"PDO_ITEM\(k, (\d)U\)",
                  lambda match: f"{evaluate('PD_ITEM_PDO2', macros) + (number - 2) * 4 + int(match.group(1))}U", text)
    text = re.sub(r'"(pd|pdlib)\.pdo" #k "(\w+)"',
                  lambda match: f'"{match.group(1)}.pdo{number}{match.group(2)}"', text)
    return text.rstrip() + ","


def describe(name: str):
    """!
    @brief  Look up the description of a parameter: an entry of DESCRIPTIONS,
            or the text of PDO_FIELDS for the fields of the power data objects
            (pd.pdo<k>_<field>, pdlib.pdo<k>_<field>) and a fixed text for
            pd.advertised<k>.
    @param  name  Parameter name.
    @return Description, or None when there is none.
    """
    match = re.fullmatch(r"(pd|pdlib)\.pdo(\d)_(\w+)", name)
    if match and match.group(3) in PDO_FIELDS:
        text = PDO_FIELDS[match.group(3)].format(k=match.group(2))
        return text.replace("the stored profile", "the library profile") if match.group(1) == "pdlib" else text
    match = re.fullmatch(r"pd\.advertised(\d)", name)
    if match:
        return (f"Object {match.group(1)} as read back from the controller: off, fixed with voltage and current, or "
                "pps with voltage range and current. Not available while the controller does not answer.")
    return DESCRIPTIONS.get(name)


def read_table() -> list:
    """!
    @brief  Parse the rows of g_param_table in param_table.c. Uses of the
            macro PDO_ROWS are expanded first, see expand_pdo_rows().
    @param  None
    @return List of dictionaries in table order, one per parameter: "group",
            "item", "name", "unit", "type", "snmp_type", "read", "write",
            "action", "secret", "nosnmp", "count", "min", "max".
    """
    macros = read_macros()
    source = TABLE.read_text(encoding="utf-8")
    body = source[source.index("g_param_table[] = {"):source.index("g_param_table_count")]
    body = PDO_ROW.sub(lambda match: expand_pdo_rows(source, match.group(1), int(match.group(2)), macros), body)
    rows = []
    for match in ROW.finditer(body):
        group_macro, item, name, unit, type_macro, flags, count, minimum, maximum = match.groups()
        flag_set = {f.strip() for f in flags.split("|")}
        rows.append({
            "group": evaluate(group_macro, macros), "item": int(item), "name": name, "unit": unit,
            "type": TYPES[type_macro][0], "snmp_type": TYPES[type_macro][1],
            "read": bool(flag_set & {"R", "RW", "SEC"}), "write": bool(flag_set & {"RW", "SEC", "ACT"}),
            "action": "ACT" in flag_set, "secret": "SEC" in flag_set, "nosnmp": "NS" in flag_set,
            "count": evaluate(count, macros), "min": evaluate(minimum, macros), "max": evaluate(maximum, macros),
        })
    return rows


def access(row: dict) -> str:
    """!
    @brief  Text of the access column of a parameter.
    @param  row  Parameter from read_table().
    @return "action" for a parameter that triggers an operation, "RW" for a
            writable parameter, otherwise "R".
    """
    if row["action"]:
        return "action"
    return "RW" if row["write"] else "R"


def value_range(row: dict) -> str:
    """!
    @brief  Text of the range column of a parameter.
    @param  row  Parameter from read_table().
    @return "min..max" for a writable number, "min..max characters" for a
            writable text, an empty string for IPv4 addresses and for
            parameters that cannot be written.
    """
    if not row["write"] or row["type"] in ("IPv4",):
        return ""
    if row["type"] == "text":
        return f"{row['min']}..{row['max']} characters"
    return f"{row['min']}..{row['max']}"


def metric(row: dict):
    """!
    @brief  Describe the Prometheus metric of a parameter. Text, IPv4, secret,
            action and unreadable parameters have no metric.
    @param  row  Parameter from read_table().
    @return None when the parameter has no metric, otherwise a tuple (metric
            name, "counter" or "gauge", unit of the metric, label name or an
            empty string, True when the parameter value is divided by 1000).
    """
    if not row["read"] or row["secret"] or row["action"] or row["type"] in ("text", "IPv4"):
        return None
    suffix, milli = METRIC_UNITS.get(row["unit"], ("", False))
    counter = row["name"].endswith(COUNTER_ENDINGS)
    name = "pdnode_" + row["name"].replace(".", "_") + suffix + ("_total" if counter else "")
    label = ""
    if row["count"]:
        label = {9: "slot", 10: "channel", 1: "task" if row["item"] >= 22 else "flag"}.get(row["group"], "port")
    unit = {"_volts": "V", "_amperes": "A", "_watts": "W", "_seconds": "s", "_percent": "%", "_mbps": "Mbit/s",
            "_ppm": "ppm", "_bytes": "bytes", "_bits_per_second": "bit/s", "_permille": "1/1000"}.get(suffix, "")
    return name, "counter" if counter else "gauge", unit, label, milli


def render(rows: list) -> str:
    """!
    @brief  Build the text of docs/parameter-reference.md: the parameters by
            group, the SNMP objects and the Prometheus metrics. The script
            ends with an error message when a parameter has no entry in
            DESCRIPTIONS.
    @param  rows  Parameters from read_table().
    @return Markdown text.
    """
    missing = [r["name"] for r in rows if describe(r["name"]) is None]
    if missing:
        raise SystemExit("No description in gen_param_reference.py for: " + ", ".join(missing))

    out = ["# PDNode-Mini - Parameter reference", "",
           "Generated by `firmware/tools/gen_param_reference.py` from `firmware/services/param/param_table.c`. "
           "Do not edit by hand; run the tool after a change of the table.", "",
           f"The table holds {len(rows)} parameters. Every parameter is reachable on every interface under the "
           "address derived from its group and item number:", "",
           "| Interface | Address of parameter `group.item`, instance n |", "|---|---|",
           "| Web API, USB command line | name, with `.n` appended for per-port parameters (`pd.enable.2`) |",
           "| CAN | bytes `group`, `item`, `n` (see CAN protocol) |",
           "| SNMP | `1.3.6.1.4.1.<enterprise>.<product>.<group>.<item>.<n>` (see SNMP MIB) |",
           "| Prometheus | metric name derived from the parameter name (see Prometheus metrics) |", "",
           "Instance n is 0 for single values and 1..count for per-port, per-slot and per-channel values.", "",
           "Access: **R** read only, **RW** read and write, **action** write only - the write triggers an "
           "operation and nothing is stored. Types: bool (0/1), u32, i32, text, IPv4.", "",
           "A readable value can be **not available**, for example a value of a USB-PD controller that does not "
           "answer. It is then not reported as 0: the web API delivers `null`, the command line and CAN the "
           "status \"not available\", SNMP `noSuchInstance`, and the Prometheus endpoint leaves the sample out. "
           "Values named \"measured\" come from a measurement on the board; values named \"contract\" are "
           "what a USB-PD controller reports for the negotiated contract.", "",
           "## 1. Parameters", ""]

    groups = []
    for row in rows:
        prefix = row["name"].split(".")[0]
        if not groups or groups[-1][0] != prefix:
            groups.append((prefix, []))
        groups[-1][1].append(row)
    for prefix, members in groups:
        out += [f"### Group {members[0]['group']} - {GROUP_TITLES.get(prefix, prefix)} (`{prefix}.`)", "",
                "| Item | Name | Type | Access | Instances | Unit | Range | Description |",
                "|---:|---|---|---|---|---|---|---|"]
        for row in members:
            instances = f"1..{row['count']}" if row["count"] else "-"
            out.append(f"| {row['item']} | `{row['name']}` | {row['type']} | {access(row)} | {instances} | "
                       f"{row['unit']} | {value_range(row)} | {describe(row['name'])} |")
        out.append("")

    out += ["## 2. SNMP objects", "",
            "OID prefix: `1.3.6.1.4.1.<enterprise>.<product>`, enterprise = `CFG_SNMP_ENTERPRISE_NUMBER` and "
            "product = `CFG_SNMP_PRODUCT_ID` in `CONFIG.h`. "
            "Parameters that are not listed are not part of the MIB.", "",
            "| OID below the prefix | Name | SNMP type | Access | Unit |", "|---|---|---|---|---|"]
    for row in rows:
        if row["nosnmp"] or (not row["read"] and not row["write"]):
            continue
        suffix = f".{row['group']}.{row['item']}." + (f"<1..{row['count']}>" if row["count"] else "0")
        if row["secret"]:
            snmp_access = "write-only"
        elif row["action"]:
            snmp_access = "write-only (action)"
        else:
            snmp_access = "read-write" if row["write"] else "read-only"
        out.append(f"| `{suffix}` | `{row['name']}` | {row['snmp_type']} | {snmp_access} | {row['unit']} |")
    out.append("")

    out += ["## 3. Prometheus metrics", "",
            "Besides the metrics below the endpoint delivers `pdnode_info` and `pdnode_health_flag` "
            "(see Prometheus metrics).", "",
            "| Metric | Type | Unit | Label | Parameter | Scaling |", "|---|---|---|---|---|---|"]
    for row in rows:
        info = metric(row)
        if info is None:
            continue
        name, kind, unit, label, milli = info
        scaling = f"{row['unit']} / 1000" if milli else ""
        out.append(f"| `{name}` | {kind} | {unit} | {label} | `{row['name']}` | {scaling} |")
    out.append("")
    return "\n".join(out)


def main() -> int:
    """!
    @brief  Entry point: write the document, or with --check compare the
            existing file with the text that would be written.
    @param  None
    @return Process exit code: 0 on success, 1 when --check finds that the
            file is not up to date.
    """
    parser = argparse.ArgumentParser(description="Generate the PDNode-Mini parameter reference.")
    parser.add_argument("--check", action="store_true", help="only check whether the document is up to date")
    args = parser.parse_args()

    text = render(read_table())
    if args.check:
        current = OUTPUT.read_text(encoding="utf-8") if OUTPUT.exists() else ""
        if current != text:
            print(f"{OUTPUT} is not up to date; run gen_param_reference.py")
            return 1
        print("parameter reference is up to date")
        return 0
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {OUTPUT}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
