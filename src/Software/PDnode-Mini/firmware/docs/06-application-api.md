# PDNode-Mini - Application API

The application API is the parameter registry in `firmware/services/param/`. It is the only path by which the web UI, the USB command line, CAN, SNMP and the Prometheus endpoint read measurements, switch outputs and change the configuration. The list of all parameters with their addresses on every interface is in [parameter-reference.md](parameter-reference.md), which is generated from the code.

## 1. Model

| Term | Meaning |
|---|---|
| Parameter | One value of the device: a measurement, a state, a setting or an action |
| Identifier | 16 bit: group << 8 \| item. Stable; part of the CAN and SNMP addresses |
| Name | `group.item`, for example `pd.enable`. Used by the web API and the command line |
| Instance | 0 for a single value; 1..count for a value that exists per port, firmware slot or calibration channel |
| Type | bool, u32, i32, text (up to 47 characters), IPv4 address |
| Unit | Text such as `mV`, `mA`, `mW`, `ms`, `s`; values are integers in that unit |
| Access | read, write, action (a write triggers an operation), secret (not disclosed over SNMP and Prometheus), no-SNMP |

Groups: 1 `sys`, 2 `in`, 3 `pd`, 4 `usba`, 5 `usb`, 6 `can`, 7 `net`, 8 `snmp`, 9 `fw`, 10 `cal`, 11 `auth`.

## 2. Functions (`param.h`)

| Function | Purpose |
|---|---|
| `param_count()`, `param_at()` | Iterate over the table (sorted by identifier) |
| `param_by_id()` | Find by identifier (CAN, SNMP) |
| `param_by_name()` | Find by name with optional instance suffix, `pd.enable.2` (web API, command line) |
| `param_instances()` | First and last instance of a parameter |
| `param_get()` | Read a value |
| `param_set()` | Write a value; access rights, instance and range are checked here, once, for every interface |
| `param_get_text()`, `param_set_text()`, `param_value_to_text()` | The same with the value as text |
| `param_status_text()` | Text of a status code |

Status codes (`param_status_t`), used unchanged in the CAN protocol:

| Code | Name | Text | Meaning |
|---:|---|---|---|
| 0 | `PARAM_OK` | ok | Success |
| 1 | `PARAM_ERR_UNKNOWN` | unknown parameter | No such parameter |
| 2 | `PARAM_ERR_INSTANCE` | no such instance | Instance outside 1..count, or an instance given for a single value |
| 3 | `PARAM_ERR_ACCESS` | access denied | Reading a write-only or writing a read-only parameter |
| 4 | `PARAM_ERR_VALUE` | invalid value | Out of range or malformed |
| 5 | `PARAM_ERR_FAILED` | operation failed | The device function reported an error |
| 6 | `PARAM_ERR_UNAVAILABLE` | not available | The parameter exists but has no value at present, see section 4 |

Text form of values: bool `0`/`1` (also accepted: `on`/`off`, `true`/`false`), numbers decimal (on write a `0x` prefix means hexadecimal and a leading `0` octal), IPv4 dotted decimal. Text values are printable ASCII without `"` and `\`.

## 3. Binding to the device functions (`param_table.c`)

`param_table_read()` and `param_table_write()` connect each parameter to its service:

| Group | Service functions behind it |
|---|---|
| `sys` | identity, health flags and their history, task list, reset cause, uptime, heap, bus error counters, configuration storage, restart, factory reset |
| `in` | `power_mon_get()` |
| `pd` | `pd_ports_get()`, `pd_ports_set_enable()`, `pd_ports_restart()`, `pd_ports_profile_apply()`, `pd_ports_profile_copy()`; port names, start-up behaviour, profile mode and stored profile in the configuration |
| `usba` | `usba_ports_get()`, `usba_ports_set_enable()`, `usba_ports_apply_config()`; port names, start-up behaviour and monitor settings in the configuration |
| `usb` | `usb_role_get_status()`, `usb_role_pool_stats()`, management VBUS from `power_mon` |
| `can` | `can_bus_set_supply()`, `can_bus_set_termination()`, CAN status, bit rates in use (`bsp_can_get_bitrates()`), configuration |
| `net` | configuration (stored address settings), `net_get_status()` (values in use) |
| `snmp` | configuration (communities, agent on or off) |
| `fw` | `fw_update_get_status()`, `fw_update_request_install()`, `fw_update_request_capture()` |
| `cal` | `calibration_get()`, `calibration_set()`, `calibration_restore_factory()` |
| `auth` | `auth_enabled()`, `auth_password_is_set()` (state only) |

Adding a parameter: one row in `g_param_table` (kept sorted by identifier), one case in the read and - when writable - write function of its group, one description in `tools/gen_param_reference.py`. No interface code changes.

## 4. Behaviour common to all interfaces

- **Measurements** are taken by the power task every 250 ms. A read returns the result of the last cycle and never starts a measurement.
- **Output control** (`pd.enable`, `usba.enable`, `can.supply`, `can.termination`) takes effect immediately and is stored in the configuration, so the state is restored after a restart.
- **Configuration** changes are written to the EEPROM 2 s after the last change; `sys.unsaved` is 1 in between and `sys.save` writes at once. Network address settings, the host name, mDNS and the CAN bit rates take effect after a restart; `sys.restart_required` is 1 from such a change until the restart. All other settings take effect immediately, with one exception: the power profile of a USB-C PD port takes effect with `pd.profile_apply`.
- **Actions**: `sys.save`, `sys.reboot`, `sys.factory_reset`, `pd.profile_apply`, `pd.profile_copy`, `pd.restart`, `pd.hard_reset`, `fw.install`, `fw.capture`, `cal.restore_factory`. A restart requested through an action is executed after the reply has been sent and the configuration has been stored.
- **Values that are not available.** A read of a value that has no source at present returns the status `PARAM_ERR_UNAVAILABLE`; no number is delivered, in particular not 0. Every interface passes this on in its own form:

| Interface | Form |
|---|---|
| Web API | `null` in `/api/params` |
| USB command line | the text "not available" |
| CAN | status code 6 in the reply |
| SNMP | `noSuchInstance` (v2c) or `noSuchName` (v1); GETNEXT and GETBULK pass over the object |
| Prometheus | the sample is left out |

Not available are, for example: the values a USB-PD controller reports while it does not answer or its port is off; the contract voltage of a PPS contract; the USB-A measurements while the PAC1720 does not answer; the supply values before the first measurement and while a conversion fails; the time of an event that has not happened.

- **Measured and negotiated values** have different names and are never substituted for one another. `pd.measured_*` are measurements on the board, `pd.contract_*` are what the controller reports for the negotiated contract. `pd.measured_current` and `pd.measured_power` are always not available on hardware 1.0.0. `pd.sink_max_current` is the current the sink requested with the capability mismatch bit; it is a request, not a measurement.
- **Power profiles.** The seven power data objects of every USB-C PD port are parameters (`pd.pdo1_current`, `pd.pdo<k>_type`, `_voltage`, `_min_voltage`, `_current` for k = 2..7). Every write is checked with the whole object; to change the kind of an object write type 0, then the values, then the type. The objects are stored at once and written to the controller with `pd.profile_apply`, in the mode `pd.profile_mode` = 1. The read-back of the controller is in `pd.advertised<k>`.

## 5. Functions outside the registry

Four functions are not parameters because they do not fit the name/value model. They are service functions with one implementation, called by the interfaces that offer them:

| Function | Service | Offered by |
|---|---|---|
| Firmware image transfer | `fw_update_begin/write/finish/abort()` | web upload, USB stick, CAN |
| Password and session handling | `auth_*()` | web API; password and protection switch also on the USB command line |
| Event log | `syslog_read()` | web API, USB command line |
| Register read-out of MPQ4242, PAC1720 and Ethernet PHY | `diag_register_read()` in `services/diag` | web API (`/api/registers`), USB command line (`regs`) |

Manufacturing data (serial number, hardware revision, factory calibration) is written on the USB command line only (`mfg` commands).

## 6. Limits of the current implementation

- A measured output current and output power per USB-C PD port do not exist on hardware 1.0.0.
- The voltage a sink requested inside a PPS range is not reported by the MPQ4242.
- The protection settings of the MPQ4242 (output current limit threshold, over-temperature thresholds) are not parameters; the controllers keep their factory values.
- CAN bit rates and the network address settings take effect after a restart.
- The firmware has no parameter that makes it switch a port off after a fault; protective switch-off is done by the MPQ4242 and the AP22653.
