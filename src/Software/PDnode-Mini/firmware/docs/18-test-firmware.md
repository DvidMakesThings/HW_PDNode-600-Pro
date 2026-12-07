# PDNode-Mini - Hardware test firmware

State: 2026-12-07. Implemented and built. **Nothing in this document has been run on the hardware.**

Specification: section 20. Code: `firmware/test/test_main.c`. Partition, build and programming: [Internal flash layout](16-internal-flash-layout.md).

## 1. What it is

A second firmware in its own flash partition (0x080D8000, 160 KB). It is built from the same sources as the application and uses the same drivers and board support; `test_main.c` takes the place of the application layer. It runs two tasks: the USB device stack and the test console. Network, web server, SNMP, CAN protocol, parameter registry and the configuration service are not started.

It is programmed through SWD only (`tools/build.py flash`, or `--image test`). A firmware update of the application does not write it.

## 2. Entering and leaving

| Step | Action |
|---|---|
| Enter | On the USB console of the application: `testmode PDNM-HARDWARE-TEST <password>`. The activation string is `CFG_TEST_MODE_MAGIC`; the password is the one of the web interface. The command is refused when no password has been set or the password is wrong: the activation string alone gives no access (specification 20.6) |
| | The application stores the request in the boot request word and resets the MCU. The bootloader clears the request and starts the test firmware. The request is valid for one start |
| Leave | `exit` on the console of the test firmware: all outputs are set to their safe state and the MCU is reset. The bootloader starts the application |
| Reset or power cycle in test mode | The application starts: it is the default boot target |

The bootloader also starts the test firmware when the application partition holds no valid application.

The USB serial port disappears and comes back at both changes, because the MCU is reset.

## 3. Console

USB CDC on the management port, the same port as the console of the application. One command per line, ended by CR or LF. Every command ends with one line that starts with `OK` or `ERROR`, or with `RESULT` and `SUMMARY` lines for `test`. Lines in front of it carry data as `name=value` pairs.

| Command | Function |
|---|---|
| `help` | Commands and test names |
| `info` | `OK firmware=test version=<v> hardware=<v> reset_cause=0x<nn> authorised=0|1` |
| `auth <password>` | Authorise the writing tests and register writes for this session; the password is the one of the web interface |
| `test <name>` | Run one test |
| `test all` | Run the test sequence |
| `reg mpq <port> rd <reg>` | Read a register of the PD controller of a port (the port has to be switched on) |
| `reg mpq <port> wr <reg> <value>` | Write a register of a PD controller; needs `auth` |
| `reg pac rd <reg>`, `reg phy rd <reg>` | Read a register of the PAC1720 or of the Ethernet PHY |
| `reg mcp rd a|b` | Read output latch and pin levels of a port of the MCP23017 |
| `reg mcp wr a|b <mask> <value>` | Set outputs of the MCP23017; needs `auth` |
| `reg tca <mask>` | Select channels of the TCA9548A |
| `meas [count] [period ms]` | Continuous acquisition of the supply measurements |
| `out gpio <signal> 0|1` | Drive an MCU output signal |
| `out pd <port> 0|1` | Switch the enable signal of a USB-C PD port |
| `out hb <permille>` | Brightness of the heartbeat LED |
| `init` | Reset the I2C switch and initialise the port expander again |
| `exit` | Outputs to their safe state, restart into the application |

Result lines of `test`:

```
RESULT <test> PASS|FAIL|ERROR [text]
SUMMARY passed=<n> failed=<n>
```

`ERROR` means that the test could not be carried out (for example `not authorised`); `FAIL` that it was carried out and the hardware did not answer as expected.

## 4. Tests

| Name | In `test all` | Tested | Notes |
|---|---|---|---|
| `tca` | yes | TCA9548A: detection, selection of every channel | |
| `mcp` | yes | MCP23017: output latches and pin levels of both ports | |
| `mux` | yes | CD74HC4067: every input selected and measured | |
| `adc` | yes | ADC: one conversion of every input | |
| `ina` | yes | INA190 channels: raw amplifier outputs and calculated currents | |
| `pac` | yes | PAC1720: identification, one measurement of both channels | |
| `mpq` | yes | MPQ4242 of every port: port switched on, controller identified, status read, port switched off | Switches the port outputs |
| `eeprom` | yes | EEPROM: detection and reading | Does not write |
| `xspi` | yes | External flash: identification | Does not write |
| `phy` | yes | KSZ8081: reset, identification over MDIO, link status | |
| `can` | yes | One Classic CAN frame and one CAN FD frame are sent; received frames are printed | Needs a second node that acknowledges the frames |
| `canterm` | yes | CAN termination control | |
| `cansupply` | yes | CAN connector supply: control and current monitoring | |
| `cdc` | yes | USB serial port: the command arrived over it | |
| `msc` | yes | USB host port with a memory stick | Host and device role share one controller. The stick is mounted while no host is attached to the management port; the result is read after the host is attached again |
| `gpio` | yes | MCU signals: every level printed; the supply monitor input has to be active | |
| `tim2` | yes | Heartbeat PWM: off, half and full brightness for one second each | Judged by the operator |
| `eeprom-write` | no | Two patterns written and read back, region set to FFh afterwards | Needs `auth`; test region only |
| `xspi-write` | no | Erase, program a pattern, read back, erase | Needs `auth`; test sector only |
| `wdg` | no | Watchdog: first call starts the watchdog and stops serving it; after the reset the test firmware is started again and the next call reports the reset cause | |

## 5. Protection of production data

Specification 20.6.

| Item | How |
|---|---|
| Production firmware | The test firmware has no function that writes the MCU flash |
| EEPROM | `eeprom-write` uses the test region 0x7F00 - 0x7FFF (`CFG_NVM_ADDR_TEST`), which holds no record. Configuration, calibration, factory information and password are read only |
| External flash | `xspi-write` uses the test sector 0xFFF000 - 0xFFFFFF (`CFG_XSPI_TEST_ADDR`), outside the firmware store |
| Authorisation | Entering test mode, the writing tests and register writes need the password of the web interface |
| PD controller registers | A register written with `reg mpq ... wr` is volatile: switching the port off and on restores the factory configuration of the controller |

## 6. Limits

| No. | Limit |
|---:|---|
| 1 | No Ethernet frame test. The test firmware does not contain the network stack; `phy` tests the management interface of the PHY and the link status, not the data path |
| 2 | `can` cannot pass without a second node on the bus |
| 3 | `msc` needs the operator to change the cabling: stick in, host away, host back |
| 4 | `tim2` and the indicator outputs are judged by the operator; the firmware cannot measure light |
| 5 | The test firmware starts the watchdog only in the test `wdg` |
| 6 | The activation string `PDNM-HARDWARE-TEST`, the test region of the EEPROM and the test sector of the external flash are values chosen during implementation; the specification asks for them without naming them |
