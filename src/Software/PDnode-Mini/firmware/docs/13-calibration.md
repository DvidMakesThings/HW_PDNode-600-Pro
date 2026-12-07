# PDNode-Mini - Calibration specification

Code: `firmware/services/calibration/`, measurement in `firmware/services/power_mon/` and `firmware/services/usba_ports/`.

## 1. Principle

Every calibrated channel has two coefficients:

```
calibrated = raw x gain / 1000000 + offset
```

- **raw**: the value the firmware calculates from the hardware (divider ratio, shunt, amplifier gain, reference subtraction), in mV or mA.
- **gain**: in parts per million; 1000000 = 1.0. Accepted range 500000..2000000.
- **offset**: in mV or mA. Accepted range -100000..100000.

The calculation uses 64-bit integer arithmetic. The calibration is applied inside the measurement services, once, so every interface shows the same calibrated value. A new unit has gain 1000000 and offset 0 on all channels.

## 2. Channels

| No. | Channel | Unit | Raw value |
|---:|---|---|---|
| 1 | Supply input voltage | mV | V(PDB_ADC, multiplexer input 12) x 11 |
| 2 | Supply input current | mA | (V(ADC3_IN5) - V(+1V25_REF)) / (25 x 1 mOhm) |
| 3 | CAN supply current | mA | (V(ADC3_IN11) - V(+1V25_REF)) / (25 x 12 mOhm) |
| 4 | Management USB-C VBUS | mV | V(ADC3_IN9) x (3.3 k + 5.1 k) / 5.1 k |
| 5 | USB-A port 1 voltage | mV | PAC1720 channel 1 source voltage |
| 6 | USB-A port 1 current | mA | PAC1720 channel 1 sense voltage / 20 mOhm + 500 mA |
| 7 | USB-A port 2 voltage | mV | PAC1720 channel 2 source voltage |
| 8 | USB-A port 2 current | mA | PAC1720 channel 2 sense voltage / 20 mOhm + 500 mA |
| 9 | PD-Port1 voltage | mV | V(PDB_ADC, multiplexer input 7) x 11 |
| 10 | PD-Port2 voltage | mV | V(PDB_ADC, multiplexer input 6) x 11 |
| 11 | PD-Port3 voltage | mV | V(PDB_ADC, multiplexer input 5) x 11 |
| 12 | PD-Port4 voltage | mV | V(PDB_ADC, multiplexer input 4) x 11 |

Notes on the raw values:

- ADC readings are averages of 16 conversions, scaled with `CFG_ADC_VREF_MV` (3400 mV, measured during bring-up). An error of this reference is a gain error and is removed by the gain coefficient. The two currents (channels 2 and 3) are averages of 1024 conversions, read in turn with the reference in one ADC start (about 30 ms).
- The 1.25 V reference of the INA190A1 amplifiers is measured in every cycle and subtracted before the calibration is applied.
- The 500 mA added to the USB-A current is the board-specific correction `CFG_PAC_CURRENT_OFFSET_MA` for the series resistors in the PAC1720 sense lines (measured during bring-up). The USB-A current is 0 while the port is switched off.
- Calibrated voltages are not allowed to become negative; a negative result is reported as 0.

Derived values use the calibrated values: `in.power` = `in.voltage` x `in.current`, `usba.power` = voltage x current, `can.power` = `in.voltage` x `can.current`.

The PD port voltages (channels 9 to 12) are `pd.measured_voltage`; the VBUS value in a recorded PD fault (`pd.fault_vbus`) is calibrated as well.

**Not calibrated**: all values reported by the MPQ4242 controllers (contract power, requested current, output voltage setting), which are passed on as the controllers deliver them.

## 3. Access

Group `cal` of the parameter registry; instance = channel number.

| Parameter | Access | Content |
|---|---|---|
| `cal.channel.<n>` | R | Name and unit of the channel |
| `cal.raw.<n>` | R | Last reading before calibration |
| `cal.value.<n>` | R | Last reading after calibration |
| `cal.gain.<n>` | RW | Gain in ppm |
| `cal.offset.<n>` | RW | Offset in mV or mA |
| `cal.factory_present` | R | 1 = a factory calibration is stored |
| `cal.restore_factory` | action | Replace the active coefficients by the factory calibration |

Available on the web page (Settings, Calibration), the USB command line (`list cal.`, `set cal.gain.1 1003200`), CAN and the Prometheus endpoint. The calibration group is not part of the SNMP MIB.

A coefficient outside its range is rejected with "invalid value". New coefficients take effect with the next measurement cycle (250 ms).

## 4. Procedure

Equipment: a reference voltmeter and ammeter, or a calibrated source and load, of better accuracy than the result that is wanted.

### Two-point calibration (gain and offset)

1. Set the channel to neutral: gain 1000000, offset 0.
2. Apply a low reference value `ref1`; read `raw1` (`cal.raw.<n>`).
3. Apply a high reference value `ref2`; read `raw2`.
4. Calculate

   ```
   gain   = (ref2 - ref1) x 1000000 / (raw2 - raw1)
   offset = ref1 - raw1 x gain / 1000000
   ```

5. Write `cal.gain.<n>` and `cal.offset.<n>`.
6. Check: `cal.value.<n>` equals the reference at both points and at one point in between.

Example for the supply voltage: `ref1` = 16000 mV gives `raw1` = 15890; `ref2` = 20000 mV gives `raw2` = 19870. gain = 4000 x 1000000 / 3980 = 1005025; offset = 16000 - 15890 x 1.005025 = 30. (Illustrative numbers.)

### One-point calibration

Where only one reference point is available: for a voltage channel set offset 0 and gain = ref x 1000000 / raw; for a zero correction of a current channel leave the gain and set offset = -raw with no current flowing.

### Suggested reference points

| Channel | Low point | High point |
|---|---|---|
| Supply voltage | 16 V | 20 V (stay below the over-voltage protection of the PD controllers, about 21.4 V) |
| Supply current | no load | a known load current in the upper part of the range in use |
| CAN supply current | CAN supply on, no load | known load on the CAN connector supply |
| Management VBUS | - | 5 V from the attached host, measured at the connector (one point) |
| USB-A voltage | - | port on, no load, measured at the connector (one point) |
| USB-A current | port on, no load | known load |

The reference points are suggestions; they are not derived from a measured error budget of the board.

## 5. Storage

| Data | Location | Changed by | Factory reset |
|---|---|---|---|
| Active coefficients | User configuration record in the EEPROM | `cal.gain`, `cal.offset`, `cal.restore_factory` | replaced by the factory calibration |
| Factory calibration | Record of its own in the EEPROM | `mfg calstore` on the USB command line | kept |

- Active coefficients are stored with the configuration (2 s after the last change, or at once with `sys.save`).
- **Save as factory calibration** (manufacturing step): calibrate, verify, then `mfg calstore`. The command writes the active coefficients into the factory calibration record.
- **Restore factory calibration**: `cal.restore_factory` on any interface, and automatically as part of a factory reset. A unit without a factory calibration gets gain 1000000 and offset 0.
- Coefficients found outside their range in a loaded record are not used; the channel runs with gain 1000000 and offset 0.

Record layout: EEPROM memory map, sections 5 and 7.

## 6. Verification state

The arithmetic, the range checks, the storage, the factory record and its survival of a factory reset are covered by the PC-side tests. No calibration has been carried out on hardware, and the accuracy of the measurement channels has not been characterised.
