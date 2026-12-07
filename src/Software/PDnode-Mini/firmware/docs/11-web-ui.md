# PDNode-Mini - Web UI

The web interface is the primary management interface. Its files are in `firmware/web/`; they are embedded into the firmware at build time in gzip-compressed form and served by `firmware/interfaces/http/http_server.c` on TCP port 80. The pages load nothing from other servers: no CDN, fonts, scripts or images from outside the device.

Open `http://<address>/` or, where mDNS is available and switched on, `http://<host name>.local/` (default `pdnode-mini.local`).

## 1. Structure

| File | Content | Size | Compressed |
|---|---|---:|---:|
| `index.html` | Frame: header, navigation, login form | 1172 | 556 |
| `app.css` | Style sheet | 6352 | 2166 |
| `app.js` | Core: requests, formatting, input fields, login, navigation, refresh | 28839 | 8660 |
| `dashboard.js` | Dashboard page | 11482 | 3247 |
| `ports.js` | Port configuration page | 19626 | 5767 |
| `system.js` | System settings page | 8127 | 2847 |
| `maintenance.js` | Maintenance page | 9124 | 3135 |
| `diagnostics.js` | Advanced diagnostics page | 17917 | 5909 |

Sizes in bytes; the script files include their documentation comments.

The browser loads the frame, the style sheet and the core. The script of a page is loaded when the page is opened for the first time. The files are addressed with a tag in their address (`/app.js?v=<tag>`) that is calculated from the content of all files at build time; the server marks them as unchangeable, so a browser loads each file once per firmware version. The frame itself is checked at every load and answered with `304 Not Modified` while it is unchanged.

### Data acquisition

Only the page that is shown reads data. A page names the parameters it shows and its refresh period; the core requests exactly these parameters with `GET /api/params?p=<selection>` (section 9) and the descriptions of the same parameters once with `GET /api/meta?p=<selection>`. Five parameters for the header are added to every request. Nothing is requested while the browser tab is hidden. A request is started only after the previous one has been answered.

| Page | Refresh period | Parameters requested |
|---|---|---|
| Dashboard | 1 s | Supply input, state and values of the outputs, state of CAN and USB: about 50 parameters |
| Port configuration | 3 s | All parameters of the kind of port that is shown (USB-C or USB-A) |
| System settings | 5 s | Settings of unit, network, CAN, SNMP and password protection |
| Maintenance | 2 s, 1 s while an update runs | Firmware update and calibration |
| Advanced diagnostics | 2 s | The parameters of the view that is shown; the views Registers, Event log and Parameters read their data on request only |

With the values of the PC-side test (section 11) a dashboard reply has about 1.4 KB; a reply with all parameters has about 8.0 KB.

## 2. Layout

The header shows the label of the unit, the navigation, the state of the connection (online, offline, login required), the number of active faults, the marker "restart required" while a changed setting waits for a restart (`sys.restart_required`), the marker "unsaved changes" while configuration changes wait to be stored, the Log out button and "All outputs off".

| Page | Purpose |
|---|---|
| Dashboard | Voltage, current and power of the supply input and of every output in large digits, output switches, status indicators, state and switches of the CAN and USB interfaces |
| Port configuration | Per port: name, behaviour after a start, fault recovery; USB-C: power profile (fixed and PPS objects) and protection settings; USB-A: limits and measurement settings |
| System settings | Unit label and identification, network, CAN, automation interfaces (SNMP, Prometheus), password protection, store, restart, factory reset |
| Maintenance | Firmware update and calibration |
| Advanced diagnostics | All low-level information: resources, tasks, fault history, complete port state, interface counters, register read-out, event log, parameter list |

Component part numbers, register contents, fault bits, memory figures and raw parameter names appear on the Advanced diagnostics page only. The page that is shown is kept in the address (`#ports`), so a reload shows the same page.

### Measured, negotiated and unavailable values

| Kind | Source | On the page |
|---|---|---|
| Measured | ADC of the MCU (supply, output voltage of the USB-C ports, CAN supply current, management VBUS) or the power monitor of the USB-A ports | Large digits on the dashboard |
| Negotiated | Contract values the controller of a USB-C port reports | Text line "Contract: ..." below the digits; never in the place of a measurement |
| Read back | Level of an output pin | Advanced diagnostics |

A value the device reports as not available (`null` in `/api/params`) is shown as "--", "-" or "not available". It is never shown as 0. The output current and power of a USB-C port (`pd.measured_current`, `pd.measured_power`) are always "--" on hardware 1.0.0, because the port outputs have no current measurement.

## 3. Dashboard

| Element | Content | Parameters |
|---|---|---|
| Supply input | Voltage, current, power; state of the internal supply rails | `in.voltage`, `in.current`, `in.power`, `in.pgood` |
| Status | "Normal" or the number and the names of the active faults; network address and link | `sys.health`, `net.active_ip`, `net.link`, `net.speed` |
| USB-C output (one card per port) | Status dot, name, switch, measured voltage, measured current and power ("--" on hardware 1.0.0), state line with the negotiated contract, status labels: PPS or fixed profile, current limit, device asks for more power, temperature warning, power profile not applied, fault, off after a fault, waiting for retry | `pd.name`, `pd.enable`, `pd.present`, `pd.comm_ok`, `pd.attached`, `pd.measured_*`, `pd.contract_*`, `pd.pps`, `pd.pdo`, `pd.current_limit`, `pd.mismatch`, `pd.temp_warning`, `pd.profile_state`, `pd.fault`, `pd.fault_state` |
| USB-A output (one card per port) | Status dot, name, switch, measured voltage, current and power, state, status labels: fault, limit violated, off after a fault, waiting for retry | `usba.name`, `usba.enable`, `usba.voltage`, `usba.current`, `usba.power`, `usba.fault`, `usba.fault_state`, `usba.limit_status`, `usba.monitor_ok` |
| CAN | Bus state, device on the bus, switch and state of the connector supply with measured current and power, switch and state of the termination | `can.bus_off`, `can.error_*`, `can.peer`, `can.supply`, `can.supply_state`, `can.current`, `can.power`, `can.termination`, `can.termination_state` |
| USB | Active port, memory stick, front port supply | `usb.role`, `usb.stick`, `usb.front_fault` |

A switch writes the requested state; the state of the output itself is in the diagnostics. "All outputs off" in the header switches all USB-C and USB-A outputs off with one request, after a confirmation.

## 4. Port configuration

Buttons at the top select one port; only this port is shown and only the parameters of its kind are requested. A field is written when it is changed.

### USB-C port

| Card | Content | Parameters |
|---|---|---|
| General | Name, state after a start, fault recovery (manual or automatic), largest number of retries, delay before a retry, fault recovery state; buttons Clear fault and Restart port | `pd.name`, `pd.startup`, `pd.fault_recovery`, `pd.fault_retry_limit`, `pd.fault_retry_delay`, `pd.fault_state`, `pd.fault_retries`, `pd.fault_clear`, `pd.restart` |
| Power profile | Profile (factory configuration or stored profile), state, markers "changed, not applied" and "above 45 W: not validated", largest power stored and offered, table of the seven power data objects with type (off, fixed, PPS), voltage, lowest voltage, current and the object the port offers; buttons Apply and Copy from port | `pd.profile_mode`, `pd.profile_state`, `pd.profile_modified`, `pd.profile_max_power`, `pd.advertised_max_power`, `pd.pdo<k>_*`, `pd.advertised<k>`, `pd.profile_apply`, `pd.profile_copy` |
| Protection | Mode (factory configuration or stored settings) and the thirteen protection settings as selection lists and number fields, state of the settings; button Copy from port | `pd.prot_mode`, `pd.prot_*`, `pd.prot_state`, `pd.prot_copy` |

The Store button of an object writes its fields with one request in the order type 0, voltage, lowest voltage, current, type; the device checks the object with the last step. An object whose voltage times current is above the power limit of the controller is not sent. A stored change takes effect with Apply. The rules of the profile are in the Hardware driver documentation, section 1.

### USB-A port

| Card | Content | Parameters |
|---|---|---|
| General | Name, state after a start, fault recovery, retries, delay, fault recovery state; button Clear fault | `usba.name`, `usba.startup`, `usba.fault_recovery`, `usba.fault_retry_limit`, `usba.fault_retry_delay`, `usba.fault_state`, `usba.fault_retries`, `usba.fault_clear` |
| Limits | Upper and lower voltage limit, upper and lower current limit, limits that raise the alert | `usba.voltage_high`, `usba.voltage_low`, `usba.current_high`, `usba.current_low`, `usba.alert_enable` |
| Measurement | Sampling time, averaging and range of the current measurement, sampling time and averaging of the voltage measurement, full scale, marker "settings in effect" | `usba.current_sample_time`, `usba.current_averaging`, `usba.current_range`, `usba.voltage_sample_time`, `usba.voltage_averaging`, `usba.full_scale`, `usba.config_applied` |

The device stores a limit only when the resulting configuration is valid (lower limit below upper limit, current limits inside the selected range). A violated limit is reported (health flag `usba_limit`) and does not switch the port.

## 5. System settings

| Card | Content | Parameters |
|---|---|---|
| Unit | Label; firmware version, hardware revision, serial number, operating time | `sys.label`, `sys.fw_version`, `sys.hw_version`, `sys.serial`, `sys.uptime` |
| Network | DHCP, static address, netmask, gateway, DNS server, host name, mDNS; address in use, MAC address | `net.dhcp`, `net.ip`, `net.mask`, `net.gateway`, `net.dns`, `net.hostname`, `net.mdns`, `net.active_ip`, `net.mac` |
| CAN | Node address, CAN FD frames, bit-rate switching, nominal and data bit rate, period of the status message; bit rates in use | `can.node_id`, `can.tx_fd`, `can.tx_brs`, `can.nominal_bitrate`, `can.data_bitrate`, `can.status_period`, `can.active_nominal_bitrate`, `can.active_data_bitrate`, `can.bitrate_fallback` |
| Automation interfaces | SNMP agent, read and write community, Prometheus metrics | `snmp.enable`, `snmp.community_ro`, `snmp.community_rw`, `net.metrics` |
| Password protection | See section 8 | |
| Device | Store settings now, Restart, Factory reset (each destructive action asks for confirmation) | `sys.save`, `sys.reboot`, `sys.factory_reset` |

Changes are stored automatically after a short delay. Address settings, host name, mDNS and the CAN bit rates take effect after a restart; the marker "restart required" in the header shows that such a change is waiting. A field that is being edited is not overwritten by the refresh.

## 6. Maintenance

| Card | Content | Parameters |
|---|---|---|
| Update status | State (idle, receiving, verifying, copying, installing), progress, last result, running version, bootloader version | `fw.state`, `fw.progress`, `fw.result_text`, `sys.fw_version`, `fw.boot_version` |
| Upload image | File selection and upload into the download slot (`POST /api/fw/upload`) | |
| Stored images | The four slots with purpose and version; Install per slot; "Store running firmware" for the factory slot | `fw.slot_version`, `fw.install`, `fw.capture` |
| Calibration | Per channel: raw value, calibrated value, gain, offset; Restore factory calibration | `cal.channel`, `cal.raw`, `cal.value`, `cal.gain`, `cal.offset`, `cal.factory_present`, `cal.restore_factory` |

Install asks for confirmation. The device then checks the image, keeps the running firmware in the rollback slot and restarts; the bootloader replaces the application with the image and verifies it. The page loses the connection during that time and shows the result after the restart. See Firmware update specification and Calibration specification.

## 7. Advanced diagnostics

Buttons select a view; only the parameters of the view that is shown are requested.

| View | Content | Parameters |
|---|---|---|
| System | Device identification; reset cause, watchdog, FreeRTOS heap (size, free, lowest free value), USBX memory pool, LwIP heap and receive buffers, I2C and SMBus error counters, ADC reference voltage; every task of the scheduler with the stack that was never used | `sys.reset_cause`, `sys.watchdog`, `sys.heap_*`, `usb.pool_*`, `net.heap_*`, `net.pbuf_*`, `sys.i2c_errors`, `sys.smbus_errors`, `in.reference`, `sys.task_*` |
| Fault history | Every health flag: state, times set, time of the last setting and clearing | `sys.health`, `sys.fault_*` |
| Ports | Complete state of all USB-C and USB-A ports, one column per port | `pd.*`, `usba.*` |
| Interfaces | CAN: address, frame format, bit rates and sample points in use, bus state, frame and error counters, requested state and read-back of supply and termination, supply current and power. USB: role, VBUS of the management port, console, memory stick, front port power switch | `can.*`, `usb.*` |
| Registers | Register read-out of a USB-C port controller, the USB-A power monitor or the Ethernet PHY (`GET /api/registers`) | |
| Event log | Messages of the device since the last restart, newest first (`GET /api/log`); read when the view is opened and with Refresh | |
| Parameters | Every parameter with name, unit, access, number of instances, CAN group and item and SNMP numbers; built from `GET /api/meta`, so it always matches the firmware | |

## 8. Password protection

Off on a new unit. When it is switched on:

- The page shows a login form; nothing else is delivered without a login. All API requests, the firmware upload and the metrics endpoint are refused with `401`.
- A login creates a session in an HttpOnly, SameSite=Strict cookie. The session ends with Log out, after 15 minutes without a request, with a password change and with a restart of the device. Up to 4 sessions can be open at the same time.
- After a wrong password, further attempts are refused for 2 s.
- Setting the first password needs no current password; changing it needs the current one. Passwords have 8 to 63 characters.
- The protection can only be switched on when a password has been set. Switching it off keeps the password for later use.
- Only a salted hash is stored (PBKDF2-HMAC-SHA-256, 16-byte random salt), in an EEPROM record of its own that survives restarts, firmware updates and factory resets.
- A forgotten password is replaced on the USB command line, which needs physical access (see below).

**Factory reset and the password.** A factory reset (`sys.factory_reset`, the button on the Settings page, the command `factory` on the command line) restores the user configuration and the calibration. It keeps the password record and the state of the protection, so that a reset cannot be used to remove the login. This is intended behaviour.

**Recovery over USB.** Connect the management USB-C port to a PC, open the serial console and use:

| Command | Effect |
|---|---|
| `auth status` | Shows whether the protection is on and whether a password is set |
| `auth off` | Switches the protection off; the password stays stored |
| `passwd <new password>` | Sets a new password without asking for the old one |
| `auth on` | Switches the protection on again |

The command line of the USB console is not protected by the password: access to the USB connector is treated as physical access to the unit.

Limit: the connection is plain HTTP. The password is sent unencrypted at login and can be read by anyone who can observe the network traffic. The protection guards against casual access in a trusted network; it is not a substitute for network separation.

## 9. HTTP API used by the page

| Request | Function |
|---|---|
| `GET /`, `GET /app.css`, `GET /app.js`, `GET /<page>.js` | Files of the web interface, gzip-compressed (`Content-Encoding: gzip`). A client that does not send `Accept-Encoding: gzip` gets `406`; with curl use `--compressed`. `ETag` holds the tag of the files; a request with this tag in `If-None-Match` is answered with `304` |
| `GET /api/params` | All readable parameters as JSON: `{"name": value, ...}`; per-port parameters are arrays; a value that is not available is `null` |
| `GET /api/params?p=<selection>` | The selected parameters only. A selection holds lists separated by `;`; a list is a group name, a dot and item names separated by `,`; an item that ends with `*` selects every item that starts with the text in front of it. Example: `p=in.voltage,current;pd.name,contract_*` |
| `GET /api/meta`, `GET /api/meta?p=<selection>` | Array describing every, or every selected, parameter: `name`, `id`, `unit`, `type`, `flags`, `count`, `min`, `max` |
| `GET /api/log` | Array of log entries: `seq`, `t` (uptime in s), `level` (0 info, 1 warning, 2 error), `text` |
| `POST /api/set` | Body `name=value&name=value` (URL-encoded): write parameters. The pairs are processed in the order given; processing stops at the first value that is rejected |
| `GET /api/registers?dev=<device>` | Register read-out for the diagnostics; device `pd1`..`pd4`, `pac` or `phy`. Answer `{"dev":"..","regs":[[address,value],...]}`; the value of a register that could not be read is `null` |
| `POST /api/fw/upload` | Body = image file, `Content-Length` required |
| `GET /api/auth` | `{"enabled":..,"password_set":..,"authenticated":..}` |
| `POST /api/login` | Body `password=...`; sets the session cookie |
| `POST /api/logout` | Ends the session |
| `POST /api/auth/password` | Body `current=...&new=...` |
| `POST /api/auth/enable` | Body `enable=0` or `enable=1` |
| `GET /metrics` | Prometheus metrics; `404` while the endpoint is switched off (`net.metrics`) |

Answers to POST requests: `{"ok":true}` or `{"ok":false,"error":"<reason>","name":"<parameter or field>"}` with a matching HTTP status (400 invalid, 401 login required, 403 wrong current password, 404, 405, 409 update busy, 413, 429 too many attempts, 431).

One connection is served at a time and every response closes the connection. A request other than the firmware upload has to fit into the request buffer of 1460 bytes including its header; the page therefore writes the power data objects one per request, and the selections of the pages are kept below 600 characters.

The API can be used by scripts directly, for example:

```
curl http://pdnode-mini.local/api/params
curl "http://pdnode-mini.local/api/params?p=in.*;pd.measured_voltage"
curl -d "pd.enable.2=0" http://pdnode-mini.local/api/set
```

## 10. Changing the page

Edit the files in `firmware/web/` and rebuild. CMake replaces the text `@WEB_TAG@` by the tag of the files, compresses every file (gzip) and converts the result into byte arrays (`web_<file>.inc`) that `interfaces/http/web_assets.c` includes; no additional tool is needed. A new page needs its script file in the file list of `firmware/cmake/firmware.cmake`, an entry in the table of `web_assets.c` and its title in `PAGE_TITLES` of `app.js`. The script registers the page with `registerPage(name, { period, needs, build, render })`. The scripts follow the same documentation rules as the C sources (`firmware/tools/check_style.py`).

## 11. Verification state

The server side (files, cache handling, selection of parameters, API, metrics, login, sessions, register read-out) is covered by the PC-side tests. The pages were run in a browser environment on a PC (jsdom) against a program that serves the files of `firmware/web/` and imitates the API of the device with the parameters of the parameter reference and invented values, including values that are not available: every page, every port of the Port configuration page and every view of the Advanced diagnostics page is built and filled without a script error; no element identifier is used twice; switches, fields, the Store button of an object (five fields in the documented order), action buttons and "All outputs off" send the documented requests; the register read-out, the event log and the parameter list are shown. The pages have not been looked at in a real browser since they were restructured, and nothing has been tested against the device: the appearance, the login, the firmware upload and the behaviour on the hardware are not verified.
