# PDNode-Mini - CAN protocol

Implementation: `firmware/interfaces/can/can_proto.c` on top of `firmware/bsp/bsp_can.c` (FDCAN1). The receive filter and the default bit timing come from STM32CubeMX2 (`mx_fdcan1.c`). The bit rates can be changed with parameters, see section 5.

## 1. Frames and identifiers

Standard 11-bit identifiers. `node` is the parameter `can.node_id` (1..127, default 1).

| Identifier | Direction | Use |
|---|---|---|
| 0x100 + node | controller -> device | Request |
| 0x180 + node | device -> controller | Response |
| 0x200 + node | device -> all | Status broadcast, every `can.status_period` ms (default 1000, 0 = off) |

The base identifiers are `CFG_CAN_ID_*_BASE` in `CONFIG.h`. Requests are accepted as Classic CAN and as CAN FD frames. Responses and the broadcast use Classic CAN, or CAN FD when `can.tx_fd` = 1; CAN FD frames are sent with bit-rate switching when `can.tx_brs` = 1 (default) and without it otherwise.

Every request is answered with exactly one response. Multi-byte numbers are little endian.

## 2. Parameter access

Group, item and instance address a parameter of the registry; see [parameter-reference.md](parameter-reference.md). Instance is 0 for single values and the port, slot or channel number otherwise.

### Requests

| Byte | GET 0x01 | SET 0x02 | GET_TEXT 0x03 | SET_TEXT 0x04 |
|---:|---|---|---|---|
| 0 | 0x01 | 0x02 | 0x03 | 0x04 |
| 1 | group | group | group | group |
| 2 | item | item | item | item |
| 3 | instance | instance | instance | instance |
| 4 | - | value, byte 0 | offset | offset |
| 5.. | - | value, bytes 1..3 | - | characters |

Numbers, booleans and IPv4 addresses are four bytes (IPv4: first octet first). A SET request has 8 data bytes; a shorter one is answered with status 4. An unknown command is answered with status 3. In a CAN FD frame the text of a SET_TEXT piece ends at the first zero byte, so frame padding is not taken as text.

### Response

| Byte | Content |
|---:|---|
| 0 | request command + 0x80 |
| 1 | status: 0 = ok, 1 unknown parameter, 2 no such instance, 3 access denied, 4 invalid value, 5 operation failed, 6 not available |
| 2 | group |
| 3 | item |
| 4.. | GET: value, 4 bytes. GET_TEXT: characters starting at the offset |

Status 6 answers a GET of a parameter that has no value at present, for example a value of a USB-PD controller that does not answer or the measured current of a USB-C PD port. The value bytes of such a response are 0 and have no meaning; a value is only valid with status 0.

### Text parameters

Text is transferred in pieces.

- GET_TEXT returns up to 4 characters per Classic frame (60 per CAN FD frame) starting at the requested offset. A piece shorter than that ends the text.
- SET_TEXT sends pieces of up to 3 characters per Classic frame (59 per CAN FD frame) in ascending offset order. A piece that does not fill its frame completes the text and writes the parameter; a text whose length is a multiple of the piece size is completed by an empty piece.

### Example

Switch PD port 2 off on node 1 (`pd.enable` = group 3, item 2):

```
request   ID 0x101   02 03 02 02 00 00 00 00
response  ID 0x181   82 00 03 02
```

Read the supply voltage (`in.voltage` = group 2, item 1), answer 18.012 V = 18012 = 0x465C:

```
request   ID 0x101   01 02 01 00
response  ID 0x181   81 00 02 01 5C 46 00 00
```

## 3. Status broadcast

8 bytes, sent without a request.

| Byte | Content |
|---:|---|
| 0-1 | `sys.health`, lower 16 bits (the flags 16 to 19 are read with a GET of `sys.health`) |
| 2-3 | `in.voltage` in mV, measured; 0xFFFF = not available |
| 4-5 | `in.current` in mA, measured, signed; 0x8000 (-32768) = not available |
| 6 | `pd.enable`, bit 0 = port 1 |
| 7 | `pd.attached`, bit 0 = port 1; 0 for a port whose controller does not answer |

A measured voltage of 65535 mV or more is sent as 65534, a current of -32768 mA or less as -32767, so that a measurement cannot be taken for the marker.

## 4. Firmware transfer

The image file made by `tools/mkimage.py` is sent into the download slot of the firmware store and checked there. It is installed afterwards with a SET of `fw.install` (group 9, item 8) = 1. Requests are at least 4 bytes long; unused bytes are 0.

| Command | Request |
|---|---|
| FW_BEGIN 0x10 | `10 00 00 00` + file size (4 bytes) |
| FW_DATA 0x11 | `11`, sequence, n, n data bytes (n up to 5 in a Classic frame, up to 61 in a CAN FD frame) |
| FW_END 0x12 | `12 00 00 00` |
| FW_ABORT 0x13 | `13 00 00 00` |

Response to each of them:

| Byte | Content |
|---:|---|
| 0 | command + 0x80 |
| 1 | result, 0 = ok, otherwise a firmware result code (see Firmware update specification) |
| 2 | sequence number the device expects next |
| 3 | 0 |
| 4-7 | bytes accepted so far |

Rules:

- The sequence number starts at 0 after FW_BEGIN and is incremented with every accepted FW_DATA frame, modulo 256.
- The sender waits for the response before it sends the next frame. A response can take up to 3 s while the flash is being erased.
- A FW_DATA frame with an unexpected sequence number is not taken (result 11). The expected number in the response shows whether the previous frame has to be repeated or was already accepted.
- Data is collected into blocks of 256 bytes before it is written to the flash.
- FW_END checks size, header and CRC of the stored image. Only then is the image available for installation.
- A transfer without a frame for 10 s (`CFG_CAN_FW_TIMEOUT_MS`) is aborted. An aborted or rejected transfer leaves no installable image in the download slot.

## 5. Connector functions

| Function | Parameter | Default |
|---|---|---|
| 120 ohm termination | `can.termination` | on |
| Supply of the CAN connector | `can.supply` | off |
| Supply current / power | `can.current`, `can.power` (calculated from the supply voltage) | - |
| CAN device detected | `can.peer` | - |
| Level of the termination and supply outputs read back from the pins | `can.termination_state`, `can.supply_state` | - |
| Nominal and data bit rate | `can.nominal_bitrate`, `can.data_bitrate` | 0 = bit timing of the generated project (500 kbit/s, 2 Mbit/s) |
| Bit rates and sample points in use | `can.active_nominal_bitrate`, `can.active_data_bitrate`, `can.nominal_sample_point`, `can.data_sample_point` | - |
| Error state and counters | `can.bus_off`, `can.error_passive`, `can.error_warning`, `can.tx_errors`, `can.rx_errors`, `can.recoveries`, `can.rx_dropped` | - |

**Device detection**: a CAN device counts as detected while frames are received from the bus; `can.peer` returns to 0 when no frame has arrived for 3 s (`CFG_CAN_PEER_TIMEOUT_MS`). Any valid frame counts, also frames that are not addressed to this unit.

**Connector indicator** (`CAN_LINKDET`, active high): on while a device is detected; blinking with 500 ms on / 500 ms off while the connector supply is on and no device is detected; otherwise off. The signal is not connected on hardware revision 1.0.0.

**Bus-off**: reported as health flag `can_bus_off` and `can.bus_off`; the firmware restarts the controller, which rejoins the bus after the recovery sequence. `can.recoveries` counts the restarts.

**Bit rates**: a bit rate is accepted when the firmware finds a bit timing that gives it exactly at the kernel clock of the FDCAN (144 MHz in the current project); the nominal rate is limited to 1 Mbit/s, the data rate to 8 Mbit/s and must not be below the nominal rate. A change is stored and used at the next start, because the HAL accepts a new bit timing only before the controller is started; `sys.restart_required` is 1 until then. This behaviour is accepted. All nodes of a bus must use the same rates: after the change this unit cannot be reached with the old rates. When a stored rate cannot be set at the start, the generated timing is used, `can.bitrate_fallback` is 1 and the event log holds a message.

Operating ranges and their state of validation. Nothing has been run on the hardware; "calculated" means that the bit timing is covered by the PC-side test of `bsp_can_timing`.

| Range | State |
|---|---|
| 500 kbit/s nominal, 2 Mbit/s data (bit timing generated by STM32CubeMX2) | The only timing the project was generated for; not yet run on the hardware |
| Other nominal rates up to 1 Mbit/s | Calculated; not validated |
| Other data rates up to 2 Mbit/s | Calculated; not validated |
| Data rates above 2 Mbit/s up to 8 Mbit/s | Calculated; not validated, and not expected to work reliably: the generated project does not enable the transmitter delay compensation |
| Upper limit 8 Mbit/s | Taken as the limit of the transceiver TCAN1044AV; not checked against a local copy of its datasheet |

## 6. Not implemented

- A change of the bit rates without a restart (accepted).
- Transmitter delay compensation for high data bit rates (a setting of the STM32CubeMX2 project).
- Extended (29-bit) identifiers and a configurable receive filter; the filter is the one generated by STM32CubeMX2.
