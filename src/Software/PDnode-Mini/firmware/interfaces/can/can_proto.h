/**
 * @file    can_proto.h
 * @brief   CAN interface: parameter access and status broadcast.
 *
 * Identifiers (11 bit, node = can.node_id):
 *  - request   CFG_CAN_ID_REQUEST_BASE  + node   controller -> device
 *  - response  CFG_CAN_ID_RESPONSE_BASE + node   device -> controller
 *  - status    CFG_CAN_ID_STATUS_BASE   + node   device, every can.status_period
 *
 * Requests are accepted as Classic CAN and as CAN FD frames. Responses and
 * the status broadcast use the format selected by can.tx_fd.
 *
 * Request
 * | Byte | GET (0x01)  | SET (0x02)      | GET_TEXT (0x03) | SET_TEXT (0x04)   |
 * |-----:|-------------|-----------------|-----------------|-------------------|
 * |    0 | 0x01        | 0x02            | 0x03            | 0x04              |
 * |    1 | group       | group           | group           | group             |
 * |    2 | item        | item            | item            | item              |
 * |    3 | instance    | instance        | instance        | instance          |
 * |    4 | -           | value, 4 bytes  | offset          | offset            |
 * |   5+ | -           | little endian   | -               | characters        |
 *
 * Group, item and instance are those of the parameter registry
 * (services/param). Numbers, booleans and IPv4 addresses are transferred as
 * four bytes (IPv4: first octet first).
 *
 * Response
 * | Byte | Content                                                          |
 * |-----:|------------------------------------------------------------------|
 * |    0 | request command + 0x80                                           |
 * |    1 | status: 0 = ok, otherwise a param_status_t code                  |
 * |    2 | group                                                            |
 * |    3 | item                                                             |
 * |   4+ | GET: value, 4 bytes. GET_TEXT: characters from the offset on     |
 *
 * Text is transferred in pieces. GET_TEXT returns up to 4 characters per
 * Classic frame (60 per CAN FD frame) starting at the offset; a piece shorter
 * than that ends the text. SET_TEXT collects pieces (3 characters per Classic
 * frame, 59 per CAN FD frame) in ascending offset order; a piece that does not
 * fill its frame completes the text and writes the parameter.
 *
 * Firmware transfer
 * The image file (tools/mkimage.py) is sent to the download slot of the
 * firmware store and checked there; it is installed afterwards by writing
 * the parameter fw.install. Requests are at least 4 bytes long; unused bytes
 * are 0.
 * | Command         | Request                                              |
 * |-----------------|------------------------------------------------------|
 * | FW_BEGIN (0x10) | [0x10, 0, 0, 0, file size (4 bytes, little endian)]  |
 * | FW_DATA  (0x11) | [0x11, sequence, n, n data bytes]                    |
 * | FW_END   (0x12) | [0x12, 0, 0, 0]                                      |
 * | FW_ABORT (0x13) | [0x13, 0, 0, 0]                                      |
 *
 * A DATA frame carries up to 5 bytes in a Classic frame and up to 61 bytes
 * in a CAN FD frame. The sequence number starts at 0 after BEGIN and is
 * incremented with every accepted DATA frame (modulo 256).
 *
 * Every request is answered: [command + 0x80, result, expected sequence, 0,
 * bytes accepted so far (4 bytes, little endian)]. "result" is a fw_result_t
 * code (0 = ok). The sender waits for the response before it sends the next
 * frame; a response can take up to 3 s while the flash is being erased. A
 * DATA frame with an unexpected sequence number is not taken (result 11,
 * "not allowed in this state"); the expected number in the response shows
 * whether the previous frame has to be repeated or was already accepted.
 * A transfer without a frame for CFG_CAN_FW_TIMEOUT_MS is aborted.
 *
 * Status broadcast (8 bytes, little endian)
 * | Byte | Content                                  |
 * |-----:|------------------------------------------|
 * |  0-1 | sys.health, lower 16 bits                |
 * |  2-3 | in.voltage in mV                         |
 * |  4-5 | in.current in mA, signed                 |
 * |    6 | pd.enable, bit 0 = port 1                |
 * |    7 | pd.attached, bit 0 = port 1              |
 */

#ifndef CAN_PROTO_H
#define CAN_PROTO_H

#ifdef __cplusplus
extern "C" {
#endif

#define CAN_PROTO_CMD_GET        0x01U  /**< Read a numeric parameter. */
#define CAN_PROTO_CMD_SET        0x02U  /**< Write a numeric parameter. */
#define CAN_PROTO_CMD_GET_TEXT   0x03U  /**< Read a piece of a text parameter. */
#define CAN_PROTO_CMD_SET_TEXT   0x04U  /**< Write a piece of a text parameter. */
#define CAN_PROTO_CMD_FW_BEGIN   0x10U  /**< Start a firmware transfer. */
#define CAN_PROTO_CMD_FW_DATA    0x11U  /**< Firmware data. */
#define CAN_PROTO_CMD_FW_END     0x12U  /**< Finish a firmware transfer and check the image. */
#define CAN_PROTO_CMD_FW_ABORT   0x13U  /**< Abort a firmware transfer. */
#define CAN_PROTO_RESPONSE_FLAG  0x80U  /**< Added to the command in a response. */

/**
 * @brief  Task function of the CAN interface. Never returns.
 * @param  argument  Not used.
 * @return None
 */
void can_proto_task(void *argument);

#ifdef __cplusplus
}
#endif

#endif /* CAN_PROTO_H */
