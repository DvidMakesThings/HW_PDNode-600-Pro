# PDNode-Mini - Hardware driver documentation

Every external component has one driver in `firmware/drivers/<component>/`. A driver knows the component, not the board: bus access goes through the BSP (`bsp_i2c`, `bsp_smbus`, `bsp_xspi`) or through callbacks, and board wiring (addresses, channels, shunts) comes from `CONFIG.h` part C. The full function documentation is in the header files (Doxygen comments).

| Component | Driver | Bus | Used by |
|---|---|---|---|
| MPQ4242 USB-C PD controller | `drivers/mpq4242` | I2C1 behind TCA9548A | `services/pd_ports` |
| TCA9548A I2C switch | `drivers/tca9548a` | I2C1 | `services/pd_ports` |
| MCP23017 port expander | `drivers/mcp23017` | I2C1 | `services/pd_ports`, `services/power_mon` |
| PAC1720 current/voltage monitor | `drivers/pac1720` | I2C2 (SMBus) | `services/usba_ports` |
| KSZ8081RNA Ethernet PHY | `drivers/ksz8081` | MDIO (callbacks) | `port/mx_phy1.c` |
| AT24C256C EEPROM | `drivers/at24c256` | I2C1 | `services/settings/nvm_store` |
| W25Q128JV serial flash | `drivers/w25q128jv` | XSPI1 | `services/fw_update` |

The CD74HC4067 analog multiplexer and the INA190A1 amplifiers have no register interface; they are handled in `services/power_mon` (select lines through the MCP23017, conversion on ADC3). The AP22653 power switches are plain enable and fault signals in `services/usba_ports`.

## 1. MPQ4242

Register map: MPS MPQ4242 datasheet rev. 1.0, section "I2C register map". All controllers have address 0x61; the caller selects the TCA9548A channel and holds the I2C bus lock.

| Function | Capability |
|---|---|
| `mpq4242_identify()` | Checks manufacturer ID (0x09) and device ID (0x58) |
| `mpq4242_read_status()` | Reads and decodes STATUS1, STATUS2, STATUS3, FW_REV, MAX_REQ_CUR, VOUT_H/L, IOUT_LIM |
| `mpq4242_read_reg()` | Reads one register |
| `mpq4242_write_reg()` | Writes one register; enables the device clock first (CLK_ON), which is stopped without a sink |

Decoded status: sink attached, CC polarity, fault, short to supply, constant-current limiting, NTC event, input-low flags, over-temperature warnings, selected PDO index and type (fixed / PPS), contract power (0.5 W steps), capability mismatch, give-back, 5 A cable, firmware revision, maximum requested current (20 mA steps), output voltage setting, constant-current limit setting (IOUT_LIM, 50 mA steps).

STATUS1 and STATUS2 are cleared by reading; an event is reported by exactly one poll. `pd.fault_events` counts them.

STATUS1 bits (datasheet, register 0x30): D7 ATTACHED, D6 NTC2_ENTER, D5 POL, D4 SHORT_VBATT, D3 FAULT, D2 OTP_PAGE, D1 CC_CV, D0 NTC_ENTER. OTP_PAGE is 1 on a controller with a programmed factory configuration (MPQ4242-0001): 0x04 without a sink is the normal reading. FAULT only says that one of over-current, over-temperature or a pin short to the supply occurred; CC_CV says that the output was in its constant-current limit at some time since the last read, which a sink with input capacitance also causes for a moment. In fixed-PDO mode the controller answers a current above its constant-current limit with a hard reset, a persisting over-current with hiccup mode; it protects itself without the firmware. VCONN is limited to 100 mW unless GPIO2 is configured for a VCONN supply. The FAULT pin of the controller is not connected to the MCU on this hardware; faults are only seen through the status poll (`CFG_POWER_POLL_PERIOD_MS`).

When a poll reads STATUS1.FAULT, the firmware records the registers of this poll and of the poll before, the phase of the connection (no sink, attach, negotiation, change of the selected object, stable contract), VBUS and the times since enable, attach and the last change of the selected object, before it reacts (`pd.fault_registers`, `pd.fault_phase`, `pd.fault_vbus`, `pd.fault_time`, and in `pd.fault_setpoint` the output voltage and current limit settings with the profile in effect; two lines in the event log). The port is switched off after `CFG_PD_FAULT_CONFIRM_POLLS` polls in a row with the fault bit (default 1).

Power data objects (`mpq4242_pdo.c`, no bus access, tested on the PC):

| Function | Capability |
|---|---|
| `mpq4242_read_identity()` | Suffix and revision of the factory (OTP) configuration, registers 33h and 34h |
| `mpq4242_read_pdo_image()` | Reads the registers 00h..15h: the seven power data objects the controller advertises |
| `mpq4242_write_pdo_image()` | Writes the objects of an image (HOST_SET is left as it is) and reads them back |
| `mpq4242_send_source_capabilities()` | Makes the controller send its capabilities again (CTL_SYS1.SEND_SRC_CAP) |
| `mpq4242_pdo_decode()`, `mpq4242_pdo_encode()` | Conversion between the registers of one object and type, voltage, lowest voltage and current; the encoder rejects an object outside the limits of the device |
| `mpq4242_pdo_image_equal()`, `mpq4242_pdo_image_max_power_mw()` | Comparison of two images; largest voltage x current of the enabled objects |
| `mpq4242_contract()` | Contract values from the status and the objects: the voltage of the selected fixed object and the current that follows from the contract power |

Limits of an object as the driver checks them: object 1 is fixed 5 V with a current of 20 to 5000 mA; fixed objects 5000 to 22500 mV; PPS objects with the lowest voltage from 3300 mV and below the highest voltage; current up to 5000 mA; voltage (PPS: highest voltage) x current of an enabled object up to 100 W; resolution 100 mV, 20 mA for fixed objects, 50 mA for PPS objects. The upper limits are the recommended operating conditions of the datasheet (output voltage 3.3 V to 22.5 V, output current "5A or 100W peak"). A PPS object of 21 V and 5 A is therefore refused; its current has to be 4750 mA or less.

Fitted variant: MPQ4242GVE-0001-AEC1, whose one-time programmable memory holds a 45 W configuration and cannot be written again (datasheet, ordering information; specification section 21.1). The objects written through I2C are volatile. The firmware reads the variant from the controller (`pd.controller`) and does not assume register compatibility with the SC87580Q of the original design.

**Measured and reported values.** The register map of the MPQ4242 has no register for a measured output voltage, output current or output power. What the controller reports is: the number of the selected object, the contract power (STATUS3), the current the sink requested with the capability mismatch bit (MAX_REQ_CUR) and the output voltage setting (VOUT). The firmware therefore keeps apart:

| Value | Source | Parameter |
|---|---|---|
| Output voltage of a port | Measured by the ADC of the MCU through the analog multiplexer | `pd.measured_voltage` |
| Output current and power of a port | Not measured on hardware 1.0.0 (no current sensor in the port outputs; the IMON output of the controller is not routed to the MCU) | `pd.measured_current`, `pd.measured_power`: always not available |
| Contract power | STATUS3 | `pd.contract_power` |
| Contract voltage | Voltage of the selected fixed object. For a PPS contract the controller does not report the voltage the sink requested: not available | `pd.contract_voltage` |
| Contract current | Contract power divided by the voltage of the selected object | `pd.contract_current` |

The service `services/pd_ports` uses these functions to keep a stored profile in the controller of every port that is in the mode "stored profile": the objects are read back every 2 s and written again when they differ (for example after the controller was switched off and on, which restores its factory configuration). A port in the mode "factory configuration" is never written.

Protection settings (`mpq4242_pdo.c` for the table and the checks, `mpq4242.c` for the bus access):

| Function | Capability |
|---|---|
| `mpq4242_protection_reg()`, `mpq4242_protection_default()`, `mpq4242_protection_valid()` | Register, bit field, datasheet default and valid codes of a setting |
| `mpq4242_protection_get()`, `mpq4242_protection_put()` | Field value from and into a register value |
| `mpq4242_read_protection()` | Reads all settings from the controller |
| `mpq4242_write_protection()` | Writes the settings that differ and reads them back |

These are all protection fields the datasheet makes writable through I2C while the controller negotiates USB PD. The firmware offers exactly the codes of the datasheet; there is no other limit. The registers are volatile: after the enable input was low the controller holds its factory configuration again, so `services/pd_ports` writes stored settings again (mode `pd.prot_mode` = 1, checked every 2 s like a stored profile).

| Parameter | Field | Register | Codes | Datasheet default |
|---|---|---|---|---|
| `pd.prot_otp_threshold` | OTP_THRESHOLD | 19h [2:0] | 155, 165, 175, 185 degC | 175 degC |
| `pd.prot_otw1_threshold` | OTW1_THRESHOLD | 19h [5:3] | off, 105 to 165 degC in steps of 10 degC | 135 degC |
| `pd.prot_otw2_threshold` | OTW2_THRESHOLD | 2Dh [3:1] | off, 105 to 165 degC in steps of 10 degC | 155 degC |
| `pd.prot_cc_blank_time` | CC_BLANK_TIMER | 22h [5:4] | 0, 2, 16, 32 ms | 16 ms |
| `pd.prot_peak_limit` | PEAK_CL | 2Eh [7:6] | 8, 12, 16, 20 A | 20 A |
| `pd.prot_vin_low1_threshold` | VBATT_LOW_THLD1 | 2Bh [7:4] | off, 12.6 to 7.0 V in steps of 0.4 V | 11.4 V |
| `pd.prot_vin_low2_threshold` | VBATT_LOW_THLD2 | 2Bh [3:0] | off, 11.8 to 6.2 V in steps of 0.4 V | 9.0 V |
| `pd.prot_vin_low3_threshold` | VBATT_LOW_THLD3 | 2Ch [7:4] | off, 9.8 to 4.2 V in steps of 0.4 V | 6.2 V |
| `pd.prot_vin_low_blank_time` | VBATT_LOW_BLK | 2Ch [3:2] | 10, 160, 320, 640 ms | 320 ms |
| `pd.prot_vin_low1_power` | VBATT_LOW1_PDP | 23h | 0.5 W per step | 45 W |
| `pd.prot_vin_low2_power` | VBATT_LOW2_PDP | 25h | 0.5 W per step | 15 W |
| `pd.prot_otw1_power` | OTW1_PDP | 27h | 0.5 W per step | 45 W |
| `pd.prot_otw2_power` | OTW2_NTC_PDP | 29h | 0.5 W per step | 30 W |

The VBATT_* fields are the register names of the datasheet. They are thresholds on the supply input of the controller, which on this board is the 18 V rail of the mains supply. Below threshold 1 and 2 the controller reduces the advertised power to the given value; below threshold 3 it shuts down. The thresholds have 800 mV hysteresis, the temperature warnings 20 degC; the controller waits 16 s before it restores the power (datasheet).

The defaults in the table are those of the datasheet for the generic part. The values of the fitted MPQ4242GVE-0001 are in its factory configuration and are read from the controller: `pd.prot_copy` takes them over into the stored settings. The stored settings start with the datasheet defaults and are not written to a controller until `pd.prot_mode` is set to 1.

Protection of the controller that the firmware does not offer, with the reason:

| Item | Reason |
|---|---|
| Output current limit IOUT_LIM (1Ch, 1 to 6.35 A) | Only effective when the output voltage is controlled through I2C (I2C_CTL_VOUT_EN = 1), not in USB PD operation; in PD operation the limit follows the contract |
| Objects advertised below an input voltage or above a temperature threshold (PDO_SELECT, 24h, 26h, 28h, 2Ah) | Part of the power profile, not a protection threshold |
| NTC settings (NTC_MODE, NTC_HYSTERESIS, NTC_CTL_RP) | Depend on the fitted NTC circuit; the factory configuration matches the board |
| VBUS under-voltage threshold of PPS (PPS_MIN_SEL) | Selects between two fixed thresholds defined by the PD specification |
| Input over-voltage protection | Factory trim only, not a register. The MPQ4242-0001 has it: about 22 V rising, about 20 V falling |
| Output over-voltage protection (117 % of the reference, absolute about 25 V), input under-voltage lockout (4.3 V), hiccup after over-current | Fixed in the controller |

Not verified on hardware: writing a protection setting and its effect.

Current sense: the MPQ4242 measures the output current across the shunt in the USB ground return (ISENS+ / ISENS-). All its current values (IOUT_LIM, the constant-current limit that follows the contract, the IMON output) are scaled for RSENS = 10 mOhm, an OTP setting. Hardware 1.0.0 is reworked to 12 mOhm shunts (R93, R115, R137, R159, Isabellenhuette SMS-R012-1.0; `CFG_PD_SHUNT_UOHM`), because the 4-pad footprint did not connect the sense pads of the 2-terminal resistors first fitted. With 12 mOhm the converter limits at 10/12 of its setting: 3.6 A in IOUT_LIM is 3.0 A at the output. `pd.fault_setpoint` and the fault log show the converted value.

Source capabilities: the MPQ4242 sends Source_Capabilities 17 times over about 2.6 s after a device attaches and then stops (reported for the EVQ4242-VE-00B on the MPS forum, thread 4915). USB PD allows 50 messages 100 to 200 ms apart, 5 to 10 s, and the Raspberry Pi 5 answers only after about 5.2 s. While a device is attached without a contract, the power task therefore sets CTL_SYS1.SEND_SRC_CAP on every poll from 3 s after attachment (`CFG_PD_CAPS_RESEND_START_MS`, after the controller's own offers) until at most 10 s after attachment (`CFG_PD_CAPS_RESEND_WINDOW_MS`); a device that negotiates within the first 3 s is not affected. The event log records "contract after n repeated offers" or "no contract after n repeated offers".

Not verified on hardware: writing a profile, the reaction of a sink to the new capabilities, that driving the enable input low restores the factory configuration, and operation above 45 W. For the last point the datasheet names two items that belong to the electrical validation and are not handled by the firmware: an external high-side MOSFET "can be added to improve system efficiency, especially for PD applications exceeding 45W", and the constant-current limit register IOUT_LIM has the default 3.6 A; how the limit follows an object with a higher current while the PD engine controls the output was not determined from the datasheet. The factory contents of the registers 00h..15h of the fitted MPQ4242-0001 are read from the device at run time (`pd.advertised<k>`); the firmware does not assume them.

## 2. TCA9548A

| Function | Capability |
|---|---|
| `tca9548a_init()` | Checks that the switch answers; pulses the reset line when it does not; disconnects all channels |
| `tca9548a_select()` | Connects a set of channels and reads the control register back |
| `tca9548a_reset()` | Hardware reset; releases a downstream bus that a device holds low |

## 3. MCP23017

Used with the power-on register layout (IOCON.BANK = 0).

| Function | Capability |
|---|---|
| `mcp23017_init()` | Sets outputs and their levels; the output latches are written before the direction registers, so outputs go straight to the requested level |
| `mcp23017_write()` | Changes selected output pins of one port |
| `mcp23017_read_latch()`, `mcp23017_read_pins()` | Read the output latch or the pin levels |

The expander is not reset at start-up unless it fails to answer: it keeps its outputs while the MCU restarts, so enabled PD ports are not interrupted by a firmware restart.

## 4. PAC1720

Register map: Microchip PAC1710/20 datasheet DS20005386C. The driver writes the configuration of a channel and reads it back; it scales the readings by the sampling configuration that is in the device: source voltage with 40 V full scale; sense voltage signed, width and range from the sampling configuration register.

| Function | Capability |
|---|---|
| `pac1720_identify()` | Checks product and manufacturer ID |
| `pac1720_measure()` | Bus voltage in mV and shunt current in mA of one channel, with the full scale of the range in use |
| `pac1720_configure()` | Writes sampling time, averaging and range of the current measurement, sampling time and averaging of the voltage measurement, the four limits and the alert mask of one channel, and reads them back |
| `pac1720_read_limit_status()` | Reads the high and low limit status registers (cleared by reading) and returns the violated limits per channel |
| `pac1720_read_reg()` | Register read for diagnostics |
| `pac1720_config_valid()` and the conversion functions in `pac1720_conv.c` | Check of a channel configuration and conversion between physical units and register codes; no bus access, tested on the PC |

Configuration range: current sampling time 2.5 to 320 ms, voltage sampling time 2.5 to 20 ms, averaging off or 2, 4, 8 samples, sense range +/-10, 20, 40 or 80 mV (0.5, 1, 2 or 4 A with the 20 milliohm shunt). Voltage limits have a resolution of 156.25 mV, current limits of 1/127 of the range. The defaults in `CONFIG.h` are the power-on values of the device.

Board-specific correction: the 100 ohm series resistors in the sense lines shift the current reading by about -0.5 A; `services/usba_ports` adds `CFG_PAC_CURRENT_OFFSET_MA` (500 mA, measured during bring-up) while the port is on. The calibration is applied after this correction. The correction is not applied to the limits: a current limit is compared by the PAC1720 with its own, uncorrected reading.

The service `services/usba_ports` writes the stored configuration at start-up, after every change and whenever the PAC1720 answers again after a failure, and reports violated limits (`usba.limit_status`, health flag `usba_limit`). It does not switch a port off.

## 5. KSZ8081RNA

Independent of the MCU: register access through two MDIO callbacks. `port/mx_phy1.c` connects the driver to the PHY interface that the generated LwIP Ethernet code expects, performs the hardware reset and drives the link LED.

| Function | Capability |
|---|---|
| `ksz8081_init()` | Checks the PHY identifier, starts auto-negotiation |
| `ksz8081_get_link()` | Link state, speed (10/100) and duplex from PHY Control 1 |
| `ksz8081_set_power_down()` | Power-down mode |
| `ksz8081_read_reg()` | Register read for diagnostics |

Registers 0..5 follow IEEE 802.3 clause 22. The operation-mode decoding of register 0x1E was exercised during bring-up. The layout of registers 0x1B and 0x1F was written without a local copy of the datasheet and is not checked against it.

## 6. AT24C256C

| Function | Capability |
|---|---|
| `at24c256_probe()` | Checks that the device acknowledges |
| `at24c256_read()` | Reads a range |
| `at24c256_write()` | Writes a range across page boundaries (64-byte pages) and waits for the write cycle after each page |

Data layout: see EEPROM memory map.

## 7. W25Q128JV

Commands: 0x9F JEDEC ID, 0x05 status, 0x06 write enable, 0x20 4 KB sector erase, 0xD8 64 KB block erase, 0x02 page program, 0x0B fast read with 8 dummy cycles. All functions take a mutex and can be called from any task; the calling task sleeps between status polls of an erase.

| Function | Capability |
|---|---|
| `w25q_probe()` | Reads and checks the JEDEC ID (EF 40 18) |
| `w25q_read()` | Reads a range |
| `w25q_program()` | Programs erased memory across page boundaries |
| `w25q_erase()` | Erases a range in 4 KB units, using 64 KB erases where possible |

Fast read is used because the generated XSPI clock is 72 MHz. Erase and program time-outs in `CONFIG.h` section C8 were entered without a local copy of the datasheet and are marked accordingly.

## 8. Board support package

| Module | Peripheral | Notes |
|---|---|---|
| `bsp_system` | time base, reset cause, unique ID, IWDG, CRS, RNG, CRC | CRC-32/MPEG-2 on the CRC unit; random numbers from the RNG |
| `bsp_gpio` | discrete signals | logical states, polarity from `CONFIG.h` |
| `bsp_i2c` | I2C1 | recursive bus mutex, error counter |
| `bsp_smbus` | I2C2 as SMBus host | blocking read/write byte on top of the interrupt-driven HAL2 driver |
| `bsp_adc` | ADC3 | channel selection, averaging, scaling to mV |
| `bsp_can` | FDCAN1 | start, bit rates, receive queue, Classic and FD transmission with or without bit-rate switching, status, bus-off recovery |
| `bsp_can_timing` | - | calculation of a bit timing (prescaler, segments) for a bit rate and a sample point from the kernel clock; no hardware access, tested on the PC |
| `bsp_xspi` | XSPI1 | single commands in indirect mode |
| `bsp_heartbeat` | TIM2 channel 4 | on/off or PWM, see `CFG_HEARTBEAT_PWM_HZ` |

### CAN bit rates

The bit timing generated by STM32CubeMX2 is the default (500 kbit/s nominal, 2 Mbit/s data at a kernel clock of 144 MHz in the current project) and is used while the stored bit rates are 0. For another bit rate `bsp_can_set_bitrates()` calculates a timing that gives the rate exactly, with the smallest prescaler and the sample point nearest to the generated one; the synchronisation jump width of the generated timing is kept. A rate that cannot be reached exactly is rejected when it is written.

| Limit | Value | Reason |
|---|---|---|
| Nominal bit rate | up to 1 Mbit/s | Arbitration phase of ISO 11898-1 |
| Data bit rate | up to 8 Mbit/s, not below the nominal rate | Transceiver TCAN1044AV; value not checked against a local datasheet |
| Time of effect | at the next start (accepted) | HAL2 accepts a new bit timing only while the FDCAN driver is in the idle state, before it is started |

The generated project does not enable the transmitter delay compensation. Data bit rates above the generated 2 Mbit/s have not been validated; whether they work depends on the loop delay of the transceiver and the bus. When a stored rate cannot be set at the start, the generated timing is used and `can.bitrate_fallback` is 1.
