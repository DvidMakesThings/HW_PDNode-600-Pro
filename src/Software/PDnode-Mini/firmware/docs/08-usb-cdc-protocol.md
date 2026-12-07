# PDNode-Mini - USB CDC protocol

The management USB-C port presents a CDC ACM serial port (virtual COM port). It carries a line-oriented command interface for people and for scripts. Implementation: `firmware/interfaces/cli/cli.c` on `firmware/services/usb/usb_cdc.c`.

The serial port is available while a host is attached to the management USB-C port. The baud rate setting of the host has no effect.

## 1. Line format

| Item | Rule |
|---|---|
| Input | Printable ASCII, up to 159 characters per line; longer input is ignored from the limit on |
| Line end | CR, LF or CR LF |
| Editing | Backspace (0x08 or 0x7F) removes the last character |
| Echo | Every accepted character is echoed |
| Prompt | `> ` after every executed line |
| Output line end | CR LF |
| Arguments | Separated by spaces or tabs. The value of `set` extends to the end of the line |

Commands are case sensitive. The command line needs physical access to the unit and is not password protected. It is therefore also the way to regain access to the web interface when the password is lost (section 6).

## 2. Commands

| Command | Function | Output |
|---|---|---|
| `help` | List of commands | text |
| `status` | Summary: system and supply parameters; per USB-C PD port the enable setting, sink attached, measured VBUS voltage, contract voltage and contract power; USB-A parameters; active network values | parameter lines |
| `list [prefix]` | All parameters, or those whose name starts with the prefix (`list pd.`) | parameter lines |
| `get <name>` | Read a parameter. Without instance, a per-port parameter prints all instances (`get pd.measured_voltage`, `get pd.measured_voltage.2`) | parameter lines |
| `set <name> <value>` | Write a parameter. The value is the rest of the line, so text may contain spaces (`set sys.label Rack 3 left`) | status text |
| `log` | Event log, oldest entry first | `<sequence> <uptime>s <I|W|E> <text>` |
| `save` | Store pending configuration changes now (`sys.save`) | status text |
| `reboot` | Store the configuration and restart (`sys.reboot`) | status text |
| `factory` | Factory reset and restart (`sys.factory_reset`) | status text |
| `pdreg <port> <reg>` | Read one register of the PD controller of a port (diagnostics); numbers decimal or `0x` hexadecimal | `0xNN` or `read failed` |
| `regs pd<port>` / `regs pac` / `regs phy` | Read all registers of the PD controller of a port (`regs pd2`), of the PAC1720 or of the Ethernet PHY (diagnostics). Reading does not change a setting; the status registers of the PD controller clear on reading | one line per register: `0xNN = 0xNN` (PHY: `0xNN = 0xNNNN`), or `0xNN : read failed` |
| `passwd <new password>` | Set the password of the web interface (8..63 characters, no spaces on the command line). The current password is not asked | result text |
| `auth on` / `auth off` / `auth status` | Switch the password protection of the web interface, or show its state | result text, or `protection on|off, password set|not set` |
| `mfg hwrev <revision>` | Manufacturing: store the hardware revision (1..7 printable characters) in the factory information | `ok` or `failed` |
| `mfg calstore` | Manufacturing: store the active calibration as the factory calibration | `ok` or `failed` |
| `testmode <activation string> <password>` | Start the hardware test firmware: the request is left for the bootloader and the MCU is reset. The activation string is `PDNM-HARDWARE-TEST`; the password is the one of the web interface. Refused when no password has been set or the password is wrong. The console of the test firmware is described in [Hardware test firmware](18-test-firmware.md) | `starting the test firmware`, `refused: no password has been set`, `refused: wrong password` or the usage line |

Parameter names, units and ranges: [parameter-reference.md](parameter-reference.md).

## 3. Responses

### Parameter line

```
<name>[.<instance>]      = <value> <unit>[  [rw]]
```

The name is padded to 24 characters. `[rw]` marks a writable parameter. Other forms:

| Line | Meaning |
|---|---|
| `<name>   (action)` | Write-only action parameter |
| `<name>   : not available` | The parameter has no value at present, for example a value of a PD controller that does not answer, or the measured current of a USB-C PD port (not measured on hardware 1.0.0). No number is printed |
| `<name>   : <other status text>` | The value could not be read |

### Status text of `set`, `save`, `reboot`, `factory`

| Text | Meaning |
|---|---|
| `ok` | Done |
| `no such instance` | Port, slot or channel number out of range, or missing for a per-port parameter |
| `access denied` | The parameter is read-only |
| `invalid value` | Malformed or out of range |
| `operation failed` | The device function reported an error |

### Result text of `passwd` and `auth`

`ok`, or the reason: `password does not meet the requirements` (length 8..63), `no password set` (for `auth on` before a password exists), `EEPROM write failed`, `random number generator failed`.

### Errors

| Text | Cause |
|---|---|
| `unknown command, try "help"` | First word is not a command |
| `unknown parameter` | `get` with an unknown name |
| `usage: ...` | Missing argument; for `set` also an unknown parameter name |
| `a password with spaces can only be set on the web page` | `passwd` with more than one word |

## 4. Example session

```
> get in.voltage
in.voltage               = 18012 mV
> get pd.measured_current.1
pd.measured_current.1    : not available
> set pd.enable.2 0
ok
> get pd.enable
pd.enable.1              = 1   [rw]
pd.enable.2              = 0   [rw]
pd.enable.3              = 1   [rw]
pd.enable.4              = 1   [rw]
> set can.node_id 200
invalid value
```

## 5. Use from scripts

Send one command per line and read until the next prompt `> `. The echo of the command is the first line of the answer. Values are plain decimal integers in the unit given by the parameter reference, so no locale handling is needed. A line with ` : ` in place of ` = ` carries no value; a script must not take it as 0.

## 6. Recovery of the web interface password

A factory reset keeps the password and the protection state (see [11-web-ui.md](11-web-ui.md), section 8). When the password is lost, access is restored on the command line:

| Step | Command | Result |
|---|---|---|
| 1 | `auth status` | `protection on|off, password set|not set` |
| 2 | `auth off` | The web interface and its API answer without a login |
| 3 | `passwd <new password>` | A new password is stored (8..63 characters, no spaces) |
| 4 | `auth on` | The protection is on again with the new password |

Step 2 is only needed when the web interface is to be used before a new password is set. All sessions end when the password or the protection state changes.

## 7. Not implemented

Nothing of the specification is left out in this protocol. The commands of the test firmware are not part of it; see [Hardware test firmware](18-test-firmware.md).
