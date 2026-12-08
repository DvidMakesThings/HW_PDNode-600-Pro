# PDNode-Mini - Web UI

The web interface is the primary management interface. Its files are in `firmware/web/`; they are embedded into the firmware at build time in gzip-compressed form and served by `firmware/interfaces/http/http_server.c` on TCP port 80. The pages load nothing from other servers: no CDN, fonts, scripts or images from outside the device.

Open `http://<address>/` or, where mDNS is available and switched on, `http://<host name>.local/` (default `pdnode-mini.local`).

## 1. Structure

| File | Content | Size | Compressed |
|---|---|---:|---:|
| `index.html` | Frame: side menu with supply input and network, top bar, login form | 3066 | 1047 |
| `app.css` | Style sheet | 15424 | 4419 |
| `app.js` | Core: requests, formatting, input fields, login, navigation, refresh, side menu, history CSV download | 42810 | 12662 |
| `dashboard.js` | Outputs page | 21963 | 6975 |
| `ports.js` | Port setup page | 35475 | 9330 |
| `system.js` | Settings page | 8185 | 2907 |
| `maintenance.js` | Maintenance page | 7911 | 2834 |
| `diagnostics.js` | Diagnostics page | 18017 | 6062 |
| `advanced.js` | Advanced options page | 9030 | 2965 |

Source sizes in bytes as of 2026-12-08; gzip sizes are indicative (the build substitutes its asset tag). The script files include their documentation comments.

The browser loads the frame, the style sheet and the core. The script of a page is loaded when the page is opened for the first time; because the device serves one connection at a time, a failed load is repeated twice after a short pause, and a remaining failure is shown with its reason ("the file could not be read from the device" or "a script error"). The files are addressed with a tag in their address (`/app.js?v=<tag>`) that is calculated from the content of all files at build time; the server marks them as unchangeable, so a browser loads each file once per firmware version. The frame itself is checked at every load and answered with `304 Not Modified` while it is unchanged.

### Data acquisition

Only the page that is shown reads data, and only the values it shows; a page requests whole groups (`pd.*`) only where it shows them, in the Ports and Interfaces views of the Diagnostics page. A page names the parameters it shows and its refresh period; the core requests exactly these parameters with `GET /api/params?p=<selection>` (section 9) and the descriptions of the same parameters once with `GET /api/meta?p=<selection>`. The parameters of the header and the side menu (unit label, faults, markers, supply input and network) are added to every request. Nothing is requested while the browser tab is hidden. A request is started only after the previous one has been answered.

| Page | Refresh period | Parameters requested |
|---|---|---|
| Outputs | 1 s, after the preceding refresh completes | State and values of the outputs, CAN and USB: about 50 parameters |
| Port setup | 3 s | Profiles tab: the profile library and the profile settings of the PD ports. Port tab: the settings and states the tab shows of the port kind that is shown (PD or USB-A), for PD with the names of the library profiles |
| Settings | 5 s | Settings of unit, password protection, network, SNMP and CAN |
| Maintenance | 2 s, 1 s while an update runs | Firmware update and calibration |
| Diagnostics | 2 s | The parameters of the view that is shown; the views Registers, Event log and Parameters read their data on request only |
| Advanced options | 3 s | Protection settings of the PD port or measurement settings of the USB-A port that is shown |

The device measures the outputs every 250 ms (`CFG_POWER_POLL_PERIOD_MS`), while persistent logging records one cached snapshot per second independently of the browser.

With the values of the PC-side test (section 11) an Outputs page reply has about 1.4 KB; a reply with all parameters has about 9 KB.

## 2. Layout

The side menu shows the label of the unit, the six pages, the state of the connection (online, offline, login required), the number of active faults, the marker "not saved" while configuration changes wait to be stored, the marker "restart required" while a changed setting waits for a restart (`sys.restart_required`), the Log out button and, in the same box on every page, the network (address in use, link), the supply input (state of the internal supply rails; voltage, current and power side by side) the **Download CSV** button of the supply history and the **Clear** button, which after a confirmation erases the measurement history of all ports and the supply input in the device (`sys.clear_meas_history`, see [Persistent measurement logging](19-measurement-logging.md)); while the device clears (`sys.meas_clearing`) the button shows "Clearing..." and the graphs stay empty. The names of the active faults are shown below the fault count. The side menu fits without scrolling in windows from about 710 px high; below 880 px the page buttons drop their second line. A request that is not answered within 5 s is given up. The connection is shown as offline only after three failed refreshes in a row; a single refused or late request, which can happen because the device serves one connection at a time, keeps the values shown and is repeated with the next refresh. The top bar shows the page title and "All outputs OFF". On a narrow screen the side menu opens with the menu button.

Ports are named the same on every page: PD-Port1 to PD-Port4 and USBA-Port1, USBA-Port2. A name the user gives a port is shown next to it; a stored name that only repeats the port name (also "USB-C 1" of an earlier firmware) is not shown.

| Page | Purpose |
|---|---|
| Outputs | The PD ports two by two and the USB-A ports side by side, each in a box with its switch, voltage, current, power and state; CAN and USB in two boxes at the bottom |
| Port setup | Profiles tab: the profile library. One tab per port: name, behaviour at power-up and after a fault; PD: the voltages the port offers; USB-A: warning limits |
| Settings | Two columns: unit (label, identification, password protection) and SNMP with the Prometheus endpoint on the left, network and CAN on the right; a bar at the bottom of the window with Save settings, Restart and Factory reset |
| Maintenance | Firmware update and calibration |
| Diagnostics | Low-level information: device, fault history with causes, complete port state, interface counters, register read-out, event log, parameter list |
| Advanced options | Settings that rarely need a change: protection settings of the PD ports, measurement settings of the USB-A ports |

Component part numbers, register contents, fault bits, memory figures and raw parameter names appear on the Diagnostics page only. The page that is shown is kept in the address (`#ports`), so a reload shows the same page.

### Measured, negotiated and unavailable values

| Kind | Source | On the page |
|---|---|---|
| Measured | ADC of the MCU (supply, output voltage of the PD ports, CAN supply current, management VBUS) or the power monitor of the USB-A ports | Value boxes on the Outputs page |
| Negotiated | Contract values the controller of a PD port reports | Separate row "Negotiated contract" with its own value boxes and the selected object ("PDO 2, fixed"); never in the place of a measurement |
| Read back | Level of an output pin | Diagnostics |

A value the device reports as not available (`null` in `/api/params`) is shown as "--", "-" or "not available". It is never shown as 0. A port whose output is off (switched off, or held off after a fault) reports 0 V, 0 A and 0 W; its values are not logged. The output current and power of a PD port (`pd.measured_current`, `pd.measured_power`) are not available on hardware 1.0.0 while the port is on, because the port outputs have no current measurement. Which current the graph of a PD port shows is selected at build time with `CFG_PD_CURRENT_SOURCE` in `CONFIG.h` and reported as `pd.current_source`: with `CFG_PD_CURRENT_TOTAL` (hardware 1.0.0) the graph has no port current (yellow) and a third, red line with the logged total supply input current of the unit, drawn only for the seconds in which the port itself was logged, that is while it was on; `CFG_PD_CURRENT_PORT` is meant for a revision with a current measurement per port and shows no total line. The current and power value boxes of a PD port stay "--" while it is on; the PD CSV holds no current. The existing numeric readouts show current magnitudes. History graphs and CSV preserve the sign of the centrally acquired current values.

## 3. Outputs

| Element | Content | Parameters |
|---|---|---|
| PD port (one card per port) | Status dot, port name and given name, switch; row "Measured": voltage, current and power ("--" for current and power on hardware 1.0.0 while the port is on); row "Negotiated contract": number and type of the selected object, voltage, current and power of the contract ("--" and "none" without a contract; the voltage is "--" for a PPS contract); state (off, no device connected, device connected, port not responding, port not available); status labels: current limit, device wants more power, hot, profile not applied, fault, off after a fault, waiting for retry | `pd.name`, `pd.enable`, `pd.state`, `pd.present`, `pd.comm_ok`, `pd.attached`, `pd.measured_*`, `pd.current_source`, `pd.contract_*`, `pd.pdo`, `pd.pps`, `pd.current_limit`, `pd.mismatch`, `pd.temp_warning`, `pd.profile_state`, `pd.fault`, `pd.fault_state` |
| USB-A port (one card per port) | Status dot, port name and given name, switch, measured voltage, current and power, state, status labels: fault, outside warning limits, off after a fault, waiting for retry | `usba.name`, `usba.enable`, `usba.state`, `usba.voltage`, `usba.current`, `usba.power`, `usba.fault`, `usba.fault_state`, `usba.limit_status`, `usba.monitor_ok` |
| CAN | Bus state, switches of the connector supply and the termination | `can.bus_off`, `can.error_*`, `can.peer`, `can.supply`, `can.termination` |
| USB | Active port, memory stick, front port supply | `usb.role`, `usb.stick`, `usb.front_fault` |

A switch writes the requested state; the state of the output itself is in the diagnostics. "All outputs OFF" switches all PD and USB-A outputs off with one request, after a confirmation.

Each output card also shows a rolling five-minute graph, with voltage on the left axis and current on an independently scaled right axis. The graph of a PD port also shows the total current of the unit in red on the current axis (see `CFG_PD_CURRENT_SOURCE`); for it the page also reads the supply history. Only the graph uses a trailing five-second average. Missing samples break the line, and hardware 1.0.0 PD current/power remain unavailable. While a port is off nothing is logged for it; its graph is cleared and shows the status "Port off: nothing logged"; when the port is switched on again the graph starts empty and does not bring back the samples from before (they stay in the CSV). Graphs load persisted samples when opened, then request new samples; acquisition and logging continue with the page closed. If a history request fails (for example a dropped connection), the graphs keep the curves already shown and their read positions; the status reports "Connection interrupted; showing the last data, retrying", and the next refresh fetches the samples logged meanwhile so the graph catches up. Old boot sessions remain available in CSV, but are not joined across an unknown power-off interval in the live graph.

Each output card has a **Download history CSV** button; the supply input's **Download CSV** button is in the side menu. The browser requests bounded chunks from the firmware, which converts raw binary records to CSV; it combines them into one chronological download. The button permits cancellation. Columns include an explicit boot-relative timestamp, boot ID, uptime seconds, voltage V, current A and power W. Missing measurements are empty fields. The device has no wall-clock service, so these timestamps are not calendar dates. See [Persistent measurement logging](19-measurement-logging.md) for retention, binary format, API cursors and error behavior.

## 4. Port setup

Tabs at the top select the profile library or one port; only the parameters of the selected tab are requested. A field is written when it is changed.

### Power profiles and offered voltages

A profile table has seven rows (power data objects). Columns: type (Off, Fixed, PPS), voltage in V, max current in A, the offer of the row ("20 V  5 A  100 W", for PPS "3.3-21 V  3 A  63 W") and, for a port, what the port offers now. Row 1 is always fixed 5 V. A PPS row offers every voltage from 3.3 V up to its voltage; the lowest voltage is not entered, the page always writes 3.3 V. Save writes every changed row with one request in the order type 0, voltage, lowest voltage, current, type; the device checks the object with the last step. A row above 100 W (or the limit of the parameter description) is not sent.

| Tab / card | Content | Parameters |
|---|---|---|
| Profiles | One button per profile in use and "+ New profile" while fewer than four exist; name and table of the selected profile, Save profile, Delete profile; the PD ports with a check box each and the profile they use now, Apply to the selected ports | `pdlib.*`, `pd.profile_source`, `pd.profile_mode`, `pd.profile_apply` |
| PD port: general | Name, state at power-up, fault recovery (manual or automatic), retries, delay, fault recovery state; buttons Clear fault, Renegotiate (USB PD hard reset to the device) and Restart port; link "Protection" to the Advanced options page | `pd.name`, `pd.startup`, `pd.fault_recovery`, `pd.fault_retry_limit`, `pd.fault_retry_delay`, `pd.fault_state`, `pd.fault_retries`, `pd.fault_clear`, `pd.hard_reset`, `pd.restart` |
| PD port: offered voltages | "The port offers": Factory profile (45 W), one of the library profiles, or Own table; state, markers "saved, not sent to the port", "edited, not saved" and "above 45 W: not validated"; highest power set and offered; the table (editable for Own table only; for a library profile a copy of the profile; for the factory profile the objects the controller offers, or the factory profile of the MPQ4242-0001 while the controller cannot be read); Save and apply, Fill the table from the port | `pd.profile_mode`, `pd.profile_source`, `pd.profile_state`, `pd.profile_modified`, `pd.profile_max_power`, `pd.advertised_max_power`, `pd.pdo<k>_*`, `pd.advertised<k>`, `pd.profile_apply`, `pd.profile_copy` |
| USB-A port: general | Name, state at power-up, fault recovery, retries, delay, fault recovery state; button Clear fault; link "Measurement" to the Advanced options page | `usba.name`, `usba.startup`, `usba.fault_recovery`, `usba.fault_retry_limit`, `usba.fault_retry_delay`, `usba.fault_state`, `usba.fault_retries`, `usba.fault_clear` |
| USB-A port: warning limits | Limits that raise a warning, upper and lower voltage limit in V, upper and lower current limit in A | `usba.alert_enable`, `usba.voltage_high`, `usba.voltage_low`, `usba.current_high`, `usba.current_low` |

Choosing what a port offers asks for confirmation and applies the choice at once: Factory profile writes `pd.profile_mode` 0, a library profile writes `pd.profile_source` n, Own table writes `pd.profile_source` 0 and `pd.profile_mode` 1, each followed by `pd.profile_apply`. At first start only the profile "Default" exists; a profile without a name is not in use and is not offered anywhere. Save profile decides by the name: a name that an existing profile has (letter case ignored) replaces that profile, after a confirmation when it is not the one shown; a new name adds a profile in the first free place (at most four). The page writes every row, then the name (`pdlib.name`). Saving asks whether the ports that use the profile get the change now (`pdlib.apply`). Delete profile writes an empty name; ports that used the profile keep its voltages as their own table. The list "The port offers" of a PD port shows only the profiles in use. Apply to the selected ports writes `pd.profile_source` and `pd.profile_apply` for every newly selected port and `pd.profile_source` 0 for a port that is no longer selected; that port keeps its voltages as a table of its own.

The device stores a USB-A limit only when the resulting configuration is valid (lower limit below upper limit, current limits inside the selected range). A violated limit is reported (health flag `usba_limit`) and does not switch the port.

## 5. Settings

| Section | Content | Parameters |
|---|---|---|
| Unit | Label; firmware version, hardware revision, serial number, operating time; password protection, see section 8 | `sys.label`, `sys.fw_version`, `sys.hw_version`, `sys.serial`, `sys.uptime`, `auth.*` |
| Network | DHCP, static address, netmask, gateway, host name, mDNS; address in use, MAC address | `net.dhcp`, `net.ip`, `net.mask`, `net.gateway`, `net.hostname`, `net.mdns`, `net.active_ip`, `net.mac` |
| SNMP and metrics | SNMP agent, read and write community, Prometheus metrics | `snmp.enable`, `snmp.community_ro`, `snmp.community_rw`, `net.metrics` |
| CAN | Node address, CAN FD frames, bit-rate switching, nominal and data bit rate, period of the status message; bit rates in use | `can.node_id`, `can.tx_fd`, `can.tx_brs`, `can.nominal_bitrate`, `can.data_bitrate`, `can.status_period`, `can.active_nominal_bitrate`, `can.active_data_bitrate`, `can.bitrate_fallback` |
| Bar at the bottom | Save settings, Restart, Factory reset (Restart and Factory reset ask for confirmation); stays visible while the page is scrolled | `sys.save`, `sys.reboot`, `sys.factory_reset` |

Changes are stored automatically after a short delay; Save settings stores them at once. Address settings, host name, mDNS and the CAN bit rates take effect after a restart; the marker "restart required" shows that such a change is waiting. A field that is being edited is not overwritten by the refresh.

## 6. Maintenance

| Card | Content | Parameters |
|---|---|---|
| Update status | State (idle, receiving, verifying, copying, installing), progress, last result, running version, bootloader version | `fw.state`, `fw.progress`, `fw.result_text`, `sys.fw_version`, `fw.boot_version` |
| Upload image | Choose file and Upload into the download slot (`POST /api/fw/upload`); version of the uploaded image; Install and restart | `fw.slot_version` (slot 1), `fw.install` |
| Calibration | Per channel: raw value, calibrated value, gain, offset; Restore factory calibration | `cal.channel`, `cal.raw`, `cal.value`, `cal.gain`, `cal.offset`, `cal.factory_present`, `cal.restore_factory` |

Install asks for confirmation. The device then checks the image, keeps the running firmware in the rollback slot and restarts; the bootloader replaces the application with the image and verifies it. The page loses the connection during that time and shows the result after the restart. The other slots (rollback, factory) stay reachable through `fw.install` and `fw.capture` on every interface. See Firmware update specification and Calibration specification.

## 7. Diagnostics

Buttons select a view; only the parameters of the view that is shown are requested.

| View | Content | Parameters |
|---|---|---|
| Device | Device identification; reset cause, watchdog, I2C and SMBus error counters, uptime | `sys.reset_cause`, `sys.watchdog`, `sys.i2c_errors`, `sys.smbus_errors`, `sys.uptime`, `sys.fw_version`, `sys.hw_version`, `sys.serial`, `net.mac`, `net.hostname`, `fw.boot_version` |
| Fault history | Every health flag, active ones first, then the ones that occurred: name, what it means and what to do, the recorded cause ("Cause: PD-Port4 over-current"), state (active, occurred, never), times set, time of the last setting and clearing; Clear history | `sys.health`, `sys.fault_*`, `sys.clear_fault_history` |
| Ports | Complete state of all PD and USB-A ports, one column per port | `pd.*`, `usba.*` |
| Interfaces | CAN: address, frame format, bit rates and sample points in use, bus state, frame and error counters, requested state and read-back of supply and termination, supply current and power. USB: role, VBUS of the management port, console, memory stick, front port power switch | `can.*`, `usb.*` |
| Registers | Register read-out of a PD port controller, the USB-A power monitor or the Ethernet PHY (`GET /api/registers`) | |
| Event log | Messages of the device since the last restart, newest first (`GET /api/log`); read when the view is opened and with Refresh | |
| Parameters | Every parameter with name, unit, access, number of instances, CAN group and item and SNMP numbers; built from `GET /api/meta`, so it always matches the firmware | |

## 7a. Advanced options

Buttons select a port; Port setup opens this page with the port shown there.

| Port | Content | Parameters |
|---|---|---|
| PD port | Protection: mode (factory settings or the settings below), power reduction in two steps and switch-off when the port gets hot or the input voltage drops, blanking times, peak current limit; state of the settings; Fill from the port | `pd.prot_mode`, `pd.prot_*`, `pd.prot_state`, `pd.prot_copy` |
| USB-A port | Measurement: sampling time, averaging and range of the current, sampling time and averaging of the voltage; largest current that can be measured; marker "in effect" | `usba.current_sample_time`, `usba.current_averaging`, `usba.current_range`, `usba.voltage_sample_time`, `usba.voltage_averaging`, `usba.full_scale`, `usba.config_applied` |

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
| `GET /api/history` | Authenticated bounded history JSON, with `channel`, `cursor`, `end`, `recent` query fields; see Measurement logging |
| `GET /api/history.csv` | Authenticated CSV chunks with next/end cursor headers; composed into one file by the Outputs page |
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

Edit the files in `firmware/web/` and rebuild. CMake replaces the text `@WEB_TAG@` by the tag of the files, compresses every file (gzip) and converts the result into byte arrays (`web_<file>.inc`) that `interfaces/http/web_assets.c` includes; no additional tool is needed. A new page needs its script file in the file list of `firmware/cmake/firmware.cmake`, an entry in the table of `web_assets.c` and its title and hint in `PAGE_TITLES` and `PAGE_HINTS` of `app.js`. The script registers the page with `registerPage(name, { period, needs, build, render })`; another page can open it with `openPage(name, args)`, and the page reads the arguments from `pageArgs[name]`. The scripts follow the same documentation rules as the C sources (`firmware/tools/check_style.py`).

## 11. Verification state

The server side (files, cache handling, selection of parameters, API, metrics, login, sessions, register read-out) is covered by the PC-side tests. The pages were run in Chrome (desktop width and narrow width) against a program on a PC that serves the files of `firmware/web/` and imitates the API of the device with the parameters of the parameter table and invented values, including values that are not available and negative currents: all six pages are built and filled without a script error and were looked at; the Profiles tab stores a changed row in the documented order and sends `pdlib.apply` after the confirmation; Apply to the selected ports, the choice of what a PD port offers and the Protection link send or show what is documented; the fault history shows the recorded cause. Nothing has been tested against the device: the login, the firmware upload and the behaviour on the hardware are not verified.
