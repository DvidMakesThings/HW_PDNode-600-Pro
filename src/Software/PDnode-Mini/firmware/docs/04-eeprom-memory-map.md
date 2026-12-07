# PDNode-Mini - EEPROM memory map

Device: AT24C256C, 32 KB, I2C1 address 0x50. Map version 1 (`CFG_NVM_MAP_VERSION`). The addresses are defined in `firmware/CONFIG.h`, section B5; the storage code is `firmware/services/settings/nvm_store.c`.

All multi-byte values are little endian. CRC = CRC-32/MPEG-2 (polynomial 0x04C11DB7, initial value 0xFFFFFFFF, no reflection, no final XOR), calculated by the CRC unit of the MCU.

## 1. Regions

| Address | Size | Region | Written by | Factory reset |
|---|---:|---|---|---|
| 0x0000 - 0x003F | 64 | Memory map header | first start | kept |
| 0x0040 - 0x00BF | 128 | Factory information, copy A | first start; `mfg hwrev` (USB command line) | kept |
| 0x00C0 - 0x013F | 128 | Factory information, copy B | | kept |
| 0x0140 - 0x01BF | 128 | Factory calibration, copy A | `mfg calstore` (USB command line) | kept |
| 0x01C0 - 0x023F | 128 | Factory calibration, copy B | | kept |
| 0x0240 - 0x02BF | 128 | Authentication, copy A | password and protection changes | kept |
| 0x02C0 - 0x033F | 128 | Authentication, copy B | | kept |
| 0x0340 - 0x03FF | 192 | Reserved | - | - |
| 0x0400 - 0x07FF | 1024 | User configuration, copy A | configuration changes | reset to defaults |
| 0x0800 - 0x0BFF | 1024 | User configuration, copy B | | reset to defaults |
| 0x0C00 - 0x7EFF | 29440 | Reserved | - | - |
| 0x7F00 - 0x7FFF | 256 | Test region | writing test `eeprom-write` of the test firmware (specification 20.6) | - |

The firmware never writes to the reserved regions. The application never writes to the test region, and the test firmware writes nothing else.

## 2. Memory map header (0x0000)

| Offset | Size | Field | Content |
|---:|---:|---|---|
| 0 | 4 | magic | 0x454E4450 ("PDNE") |
| 4 | 4 | version | 1 |
| 8 | 4 | crc | CRC of bytes 0..7 |

Written when the EEPROM holds no valid header. A valid header with another version is reported in the event log; the records are still loaded by their own magic, version and CRC.

## 3. Record format

Every region with two copies holds one record. The two copies alternate: a write replaces the older copy and is read back, the newest valid copy is used at start-up. A write interrupted by a power loss therefore leaves the previous record intact.

| Offset | Size | Field | Content |
|---:|---:|---|---|
| 0 | 4 | magic | identifies the kind of record |
| 4 | 2 | version | layout version of the payload |
| 6 | 2 | size | payload size n in bytes |
| 8 | 4 | sequence | incremented with every write; the higher number is the newer copy |
| 12 | n | payload | see below |
| 12 + n | 4 | crc | CRC of all preceding bytes |

A copy is valid when magic and CRC match and the version is not higher than the firmware knows.

Layout changes: a payload only grows at its end and its version is incremented. A record written by an older firmware is shorter; it is loaded and the members it does not contain keep their defaults. No conversion step is needed after a firmware update.

| Record | Magic | Version | Payload size |
|---|---|---:|---:|
| Factory information | 0x59544346 ("FCTY") | 1 | 40 |
| Factory calibration | 0x4C41434E ("NCAL") | 2 | 96 (version 1: 64) |
| Authentication | 0x41444E50 ("PNDA") | 1 | 56 |
| User configuration | 0x4D4E4450 ("PDNM") | 5 | 944 (version 1: 364, version 2: 600, version 3: 752, version 4: 912) |

## 4. Factory information (payload 40 bytes)

| Offset | Size | Type | Field | Default without record | Valid range |
|---:|---:|---|---|---|---|
| 0 | 24 | text | Serial number, zero terminated | created at the first start | `SN` and six decimal digits |
| 24 | 8 | text | Hardware revision, zero terminated | `CFG_HW_VERSION` ("1.0.0") | 0..7 printable characters |
| 32 | 6 | bytes | MAC address | created at the first start | `02:50:44` and the six digits of the serial number in BCD |
| 38 | 2 | bytes | Reserved | 0 | 0 |

At the first start, and whenever no valid record is found, the record is created: the serial number is the CRC-32 of the 96-bit unique ID of the MCU modulo 1000000, written as `SN` and six decimal digits with leading zeros. The MAC address is the locally administered address `02:50:44` followed by the six digits in BCD: `SN123456` gives `02:50:44:12:34:56`. The same MCU always gives the same record. The record is not touched by a factory reset or by a firmware update. Two units can get the same number (one million numbers); the number is not checked against other units.

The Ethernet controller gets the stored MAC address before the network interface is added. Not verified on the board.

## 5. Factory calibration (payload 96 bytes)

Twelve channels, 8 bytes each, in the order of the calibration channels (see Calibration specification). A record of version 1 holds the first eight channels (64 bytes); it is loaded and the channels 9 to 12 (PD port voltages) get gain 1, offset 0:

| Offset in channel | Size | Type | Field | Valid range |
|---:|---:|---|---|---|
| 0 | 4 | i32 | Gain in ppm | 500000..2000000 |
| 4 | 4 | i32 | Offset in mV or mA | -100000..100000 |

A record with a coefficient outside the range is treated as absent.

## 6. Authentication (payload 56 bytes)

| Offset | Size | Type | Field | Default | Valid range |
|---:|---:|---|---|---|---|
| 0 | 1 | u8 | Protection enabled | 0 | 0, 1 |
| 1 | 1 | u8 | Hash algorithm | 0 = no password set | 0, 1 = PBKDF2-HMAC-SHA-256 |
| 2 | 2 | bytes | Reserved | 0 | 0 |
| 4 | 4 | u32 | PBKDF2 iteration count | - | as written (`CFG_AUTH_PBKDF2_ITERATIONS` = 5000 for new passwords) |
| 8 | 16 | bytes | Salt from the random number generator | - | any |
| 24 | 32 | bytes | Password hash | - | any |

The password itself is never stored. The record is independent of the user configuration: restart, firmware update and factory reset do not change it. Switching the protection off keeps salt and hash.

## 7. User configuration (payload 944 bytes)

Structure `settings_t` in `firmware/services/settings/settings.h`. Defaults: `CONFIG.h` part A. The record with payload and frame is 960 bytes of the 1024 bytes of a copy; the work buffer of the storage code (`CFG_NVM_RECORD_MAX_BYTES`) is 1024 bytes.

Layout version 1 (offsets 0 to 363):

| Offset | Size | Type | Field | Default | Valid range |
|---:|---:|---|---|---|---|
| 0 | 32 | text | Device label | "PDNode-Mini" | 0..31 characters |
| 32 | 1 | u8 | PD port enable mask, bit 0 = port 1 | 0x0F | bits of existing ports |
| 33 | 1 | u8 | USB-A port enable mask, bit 0 = port 1 | 0x00 | 0..3 |
| 34 | 1 | u8 | CAN node address | 1 | 1..127 |
| 35 | 1 | u8 | CAN connector supply | 0 | 0, 1 |
| 36 | 1 | u8 | CAN termination | 1 | 0, 1 |
| 37 | 1 | u8 | CAN transmit format: 0 Classic CAN, 1 CAN FD | 0 | 0, 1 |
| 38 | 2 | u16 | CAN status broadcast period in ms | 1000 | 0..60000, 0 = off |
| 40 | 1 | u8 | DHCP | 1 | 0, 1 |
| 41 | 4 | bytes | Static IPv4 address | 192.168.0.100 | any |
| 45 | 4 | bytes | Static netmask | 255.255.255.0 | any |
| 49 | 4 | bytes | Static gateway | 192.168.0.1 | any |
| 53 | 4 | bytes | Static DNS server | 192.168.0.1 | any |
| 57 | 32 | text | Host name | "pdnode-mini" | 1..31 letters, digits, hyphen |
| 89 | 24 | text | SNMP read community | "public" | 1..23 characters |
| 113 | 24 | text | SNMP write community | "private" | 1..23 characters |
| 137 | 3 | bytes | Reserved | 0 | 0 |
| 140 | 8 x 16 | text | Names of PD ports 1..8 | "PD-Portn" | 0..15 characters each |
| 268 | 2 x 16 | text | Names of USB-A ports 1..2 | "USBA-Portn" | 0..15 characters each |
| 300 | 8 x 8 | i32 pairs | Active calibration: gain (ppm), offset per channel | 1000000, 0 | as factory calibration |

Layout version 2 adds the offsets 364 to 599. A record of version 1 is loaded as it is and these members get their defaults:

| Offset | Size | Type | Field | Default | Valid range |
|---:|---:|---|---|---|---|
| 364 | 8 x 1 | u8 | State of PD ports 1..8 after a start | 2 | 0 off, 1 on, 2 last state |
| 372 | 8 x 1 | u8 | Power profile mode of PD ports 1..8 | 0 | 0 factory configuration of the controller, 1 stored profile |
| 380 | 8 x 22 | bytes | Stored power profile of PD ports 1..8: image of the MPQ4242 registers 00h..15h (see Hardware drivers) | 5 V, 9 V, 15 V at 3 A, 20 V at 2.25 A, objects 5 to 7 off | every object valid for `mpq4242_pdo_encode()` |
| 556 | 2 x 1 | u8 | State of USB-A ports 1..2 after a start | 2 | 0 off, 1 on, 2 last state |
| 558 | 2 x 1 | u8 | Limits that drive the alert output of the PAC1720: bit 0 voltage, bit 1 current | 3 | 0..3 |
| 560 | 2 x 1 | u8 | PAC1720 current sampling time code | 5 (80 ms) | 0..7 |
| 562 | 2 x 1 | u8 | PAC1720 current averaging code | 0 (off) | 0..3 |
| 564 | 2 x 1 | u8 | PAC1720 sense range code | 3 (+/-80 mV) | 0..3 |
| 566 | 2 x 1 | u8 | PAC1720 voltage sampling time code | 2 (10 ms) | 0..3 |
| 568 | 2 x 1 | u8 | PAC1720 voltage averaging code | 0 (off) | 0..3 |
| 570 | 2 x 2 | u16 | Upper voltage limit in mV | 5500 | 0..40000, above the lower limit |
| 574 | 2 x 2 | u16 | Lower voltage limit in mV | 4500 | 0..40000, below the upper limit |
| 578 | 2 x 2 | i16 | Upper current limit in mA (reported current) | 700 | lowered by `CFG_PAC_CURRENT_OFFSET_MA` inside the selected range, above the lower limit |
| 582 | 2 x 2 | i16 | Lower current limit in mA (reported current) | 0 | lowered by `CFG_PAC_CURRENT_OFFSET_MA` inside the selected range, below the upper limit |
| 586 | 2 | bytes | Padding | 0 | 0 |
| 588 | 4 | u32 | CAN nominal bit rate in bit/s | 0 | 0 = bit timing of the generated project, otherwise up to 1000000 |
| 592 | 4 | u32 | CAN FD data bit rate in bit/s | 0 | 0 = bit timing of the generated project, otherwise up to 8000000 and not below the nominal bit rate |
| 596 | 1 | u8 | mDNS responder | 1 | 0, 1 |
| 597 | 1 | u8 | SNMP agent | 1 | 0, 1 |
| 598 | 1 | u8 | Prometheus endpoint | 1 | 0, 1 |
| 599 | 1 | u8 | CAN FD frames with bit-rate switching | 1 | 0, 1 |

Layout version 3 adds the offsets 600 to 751:

| Offset | Size | Type | Field | Default | Valid range |
|---|---:|---|---|---|---|
| 600 | 8 x 1 | u8 | Fault recovery of PD ports 1..8 | 0 | 0 manual, 1 automatic |
| 608 | 8 x 1 | u8 | Largest number of automatic retries of PD ports 1..8 | `CFG_FAULT_RETRY_LIMIT_DEFAULT` | 0..255, 0 = no limit |
| 616 | 8 x 2 | u16 | Retry delay of PD ports 1..8 in s | `CFG_FAULT_RETRY_DELAY_DEFAULT_S` | 1..`CFG_FAULT_RETRY_DELAY_MAX_S` |
| 632 | 2 x 1 | u8 | Fault recovery of USB-A ports 1..2 | 0 | 0 manual, 1 automatic |
| 634 | 2 x 1 | u8 | Largest number of automatic retries of USB-A ports 1..2 | `CFG_FAULT_RETRY_LIMIT_DEFAULT` | 0..255 |
| 636 | 2 x 2 | u16 | Retry delay of USB-A ports 1..2 in s | `CFG_FAULT_RETRY_DELAY_DEFAULT_S` | 1..`CFG_FAULT_RETRY_DELAY_MAX_S` |
| 640 | 8 x 1 | u8 | Protection mode of PD ports 1..8 | 0 | 0 factory settings of the controller, 1 stored settings |
| 648 | 8 x 13 | u8 | Stored protection settings of PD ports 1..8 as register codes (see Hardware drivers) | factory values of the controller | per field, see `pd.prot_*` |

Layout version 4 adds the offsets 752 to 911, the profile library:

| Offset | Size | Type | Field | Default | Valid range |
|---|---:|---|---|---|---|
| 752 | 4 x 16 | text | Names of library profiles 1..4; empty = profile not in use | "Default", then empty | 0..15 characters each |
| 816 | 4 x 22 | bytes | Library profiles 1..4: image of the MPQ4242 registers 00h..15h, as the stored profile of a port | the default profile (offset 380) | every object valid for `mpq4242_pdo_encode()` |
| 904 | 8 x 1 | u8 | Library profile PD ports 1..8 follow | 0 | 0 own table, 1..4 library profile |

Layout version 5 adds the offsets 912 to 943:

| Offset | Size | Type | Field | Default | Valid range |
|---|---:|---|---|---|---|
| 912 | 4 x 8 | i32 pairs | Active calibration of the VBUS voltage of PD ports 1..4 (calibration channels 9 to 12): gain (ppm), offset (mV) | 1000000, 0 | as factory calibration |

A record of an earlier version is loaded as it is and the members it does not contain get their defaults. Values that are still the default of an earlier firmware are replaced by the present default when the record is loaded; values the user chose are kept: port names "USB-C n" and "USB-A n"; USB-A warning limits that are exactly the power-on limits of the PAC1720 (39843 mV, 0 mV, 3970 mA, -4002 mA); library profile names "Profile 1" (becomes "Default") and "Profile 2" to "Profile 4" when no port follows them (removed). A port that follows a profile without a name uses its own table.

The USB-A sampling defaults are the power-on values of the PAC1720; the warning limit defaults are those of a USB 2.0 port (5 V +/-10 %, up to 0.7 A). The names and profiles of the ports 5 to 8 are stored but not used on this hardware, which has four USB-C PD ports.

Ranges are enforced by the parameter registry when a value is written; coefficients outside their range found in a loaded record are replaced by gain 1, offset 0.

## 8. Write behaviour

- A configuration change is written `CFG_SETTINGS_SAVE_DELAY_MS` (2 s) after the last change, so a series of changes causes one write. `sys.save` writes immediately.
- The record is only written when it differs from the stored one. Measurements never cause a write.
- A failed write or read-back sets the health flag `settings`; the configuration in RAM stays in effect.
- No valid copy at start-up: the defaults are used and the health flag `settings` is set until the configuration has been stored.

## 9. Factory reset

`sys.factory_reset` (any interface) restores the defaults of the user configuration, replaces the active calibration by the factory calibration (gain 1, offset 0 when the unit has none), stores the result and restarts. Factory information, factory calibration and the authentication record are not changed.
