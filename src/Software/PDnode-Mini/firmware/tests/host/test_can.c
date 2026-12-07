/**
 * @file    test_can.c
 * @brief   PC-side test of the CAN parameter protocol: GET, SET, GET_TEXT and
 *          SET_TEXT requests in Classic CAN and CAN FD frames and the status
 *          broadcast.
 *
 * interfaces/can/can_proto.c is included as source text, so that the test
 * calls its static functions handle_request() and send_status() directly.
 * The parameter registry services/param/param.c is linked unchanged; the
 * parameter table, the CAN controller and the other services behind the
 * protocol are replaced by the stand-ins in this file.
 *
 * Every check prints one line "PASS <name>" or "FAIL <name>". The exit code
 * is the number of failed checks.
 */

#include <stdio.h>
#include <string.h>

#include "can_proto.c"

/** Configuration returned by settings_get(); the parameter table of the test writes into it. */
static settings_t g_set = { .label = "Rack 3", .can_node_id = 1 };
/** Last frame passed to bsp_can_send(). */
static bsp_can_frame_t g_tx;
/** Number of bsp_can_send() calls. */
static int g_tx_count;

/**
 * @brief  Stand-in for the configuration service: return g_set.
 * @param  o  Receives the configuration.
 * @return None
 */
void settings_get(settings_t *o)
{
  *o = g_set;
}

/**
 * @brief  Stand-in for the configuration service: give access to g_set.
 * @param  None
 * @return The configuration of the test.
 */
const settings_t *settings_lock(void)
{
  return &g_set;
}

/**
 * @brief  Stand-in for the configuration service: no effect.
 * @param  c  Change flag; not used.
 * @return None
 */
void settings_unlock(bool c)
{
}

/**
 * @brief  Stand-in for the millisecond counter; the time stands still.
 * @param  None
 * @return 0.
 */
uint32_t bsp_millis(void)
{
  return 0;
}

/**
 * @brief  Stand-in for the CAN controller: keep the frame in g_tx and count it.
 * @param  f  Frame to send.
 * @return true.
 */
bool bsp_can_send(const bsp_can_frame_t *f)
{
  g_tx = *f;
  g_tx_count++;
  return true;
}

/**
 * @brief  Stand-in for the CAN controller: no frame is ever received. The
 *         test passes its requests to handle_request() directly.
 * @param  f  Receives the frame; not written.
 * @param  t  Maximum time to wait in milliseconds; not used.
 * @return false.
 */
bool bsp_can_receive(bsp_can_frame_t *f, uint32_t t)
{
  return false;
}

/**
 * @brief  Stand-in for the CAN bus service: no effect.
 * @param  None
 * @return true.
 */
bool can_bus_start(void)
{
  return true;
}

/**
 * @brief  Stand-in for the CAN bus service: no effect.
 * @param  s  Receives the controller state; not written.
 * @return None
 */
void can_bus_supervise(bsp_can_status_t *s)
{
}

/**
 * @brief  Stand-in for the task supervision: no effect.
 * @param  n  Task name; not used.
 * @param  s  Supervision request; not used.
 * @return None
 */
void health_task_register(const char *n, bool s)
{
}

/**
 * @brief  Stand-in for the task supervision: no effect.
 * @param  None
 * @return None
 */
void health_task_alive(void)
{
}

/**
 * @brief  Stand-in for the firmware update service: no effect.
 * @param  t  Size of the image file; not used.
 * @return FW_OK.
 */
fw_result_t fw_update_begin(uint32_t t)
{
  return FW_OK;
}

/**
 * @brief  Stand-in for the firmware update service: no effect.
 * @param  d  Image data; not used.
 * @param  n  Number of bytes; not used.
 * @return FW_OK.
 */
fw_result_t fw_update_write(const uint8_t *d, uint32_t n)
{
  return FW_OK;
}

/**
 * @brief  Stand-in for the firmware update service: no effect.
 * @param  None
 * @return FW_OK.
 */
fw_result_t fw_update_finish(void)
{
  return FW_OK;
}

/**
 * @brief  Stand-in for the firmware update service: no effect.
 * @param  None
 * @return None
 */
void fw_update_abort(void)
{
}

/**
 * @brief  Stand-in for the PD port service: there are no ports.
 * @param  None
 * @return 0.
 */
uint8_t pd_ports_count(void)
{
  return 0;
}

/**
 * @brief  Stand-in for the PD port service: there are no ports.
 * @param  p  Port number; not used.
 * @param  o  Receives the port state; not written.
 * @return false.
 */
bool pd_ports_get(uint8_t p, pd_port_info_t *o)
{
  return false;
}

/** Parameter table of the test: one text parameter and the numeric parameters the checks address. */
const param_desc_t g_param_table[] = {
  { PARAM_ID(1, 5), "sys.label", "", PARAM_TYPE_STRING, PARAM_FLAG_RW, 0, 0, 31 },
  { PARAM_ID(1, 7), "sys.health", "", PARAM_TYPE_U32, PARAM_FLAG_READ, 0, 0, 0 },
  { PARAM_ID(2, 1), "in.voltage", "mV", PARAM_TYPE_U32, PARAM_FLAG_READ, 0, 0, 0 },
  { PARAM_ID(2, 2), "in.current", "mA", PARAM_TYPE_I32, PARAM_FLAG_READ, 0, 0, 0 },
  { PARAM_ID(6, 1), "can.node_id", "", PARAM_TYPE_U32, PARAM_FLAG_RW, 0, 1, 127 },
};
/** Number of entries in g_param_table. */
const size_t g_param_table_count = 5;
/** True makes param_table_read() report the supply values as not available. */
static bool g_supply_unavailable;

/**
 * @brief  Read a parameter of the test table. sys.label and can.node_id come
 *         from g_set, the other values are constants. The supply values are
 *         not available while g_supply_unavailable is set.
 * @param  d  Parameter description.
 * @param  i  Instance; not used.
 * @param  v  Receives the value.
 * @return PARAM_OK, PARAM_ERR_UNAVAILABLE, or PARAM_ERR_FAILED for a parameter
 *         without a value here.
 */
param_status_t param_table_read(const param_desc_t *d, uint8_t i, param_value_t *v)
{
  if (g_supply_unavailable && (PARAM_GROUP(d->id) == 2U))
  {
    return PARAM_ERR_UNAVAILABLE;
  }
  switch (d->id)
  {
    case PARAM_ID(1, 5):
      strcpy(v->str, g_set.label);
      break;
    case PARAM_ID(1, 7):
      v->u32 = 0x12345;
      break;
    case PARAM_ID(2, 1):
      v->u32 = 18050;
      break;
    case PARAM_ID(2, 2):
      v->i32 = -1234;
      break;
    case PARAM_ID(6, 1):
      v->u32 = g_set.can_node_id;
      break;
    default:
      return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Write a parameter of the test table: sys.label and can.node_id are
 *         stored in g_set.
 * @param  d  Parameter description.
 * @param  i  Instance; not used.
 * @param  v  Value to write.
 * @return PARAM_OK, or PARAM_ERR_ACCESS for any other parameter.
 */
param_status_t param_table_write(const param_desc_t *d, uint8_t i, const param_value_t *v)
{
  if (d->id == PARAM_ID(1, 5))
  {
    strcpy(g_set.label, v->str);
  }
  else if (d->id == PARAM_ID(6, 1))
  {
    g_set.can_node_id = (uint8_t)v->u32;
  }
  else
  {
    return PARAM_ERR_ACCESS;
  }
  return PARAM_OK;
}

/** Number of failed checks. */
static int fails;

/** Print "PASS <n>" or "FAIL <n>" and count a failure. The condition c is evaluated twice. */
#define CHECK(n, c)                              \
  do                                             \
  {                                              \
    printf("%s %s\n", (c) ? "PASS" : "FAIL", n); \
    if (!(c))                                    \
    {                                            \
      fails++;                                   \
    }                                            \
  } while (0)

/**
 * @brief  Pass a request frame to the protocol as node 1. The response is in
 *         g_tx afterwards.
 * @param  fd     true = the request is a CAN FD frame.
 * @param  len    Frame length in bytes.
 * @param  d      Frame data, len bytes.
 * @param  tx_fd  Transmit format of the response, true = CAN FD.
 * @return None
 */
static void rq(bool fd, uint8_t len, const uint8_t *d, bool tx_fd)
{
  bsp_can_frame_t f;
  memset(&f, 0, sizeof f);
  f.fd = fd;
  f.len = len;
  memcpy(f.data, d, len);
  handle_request(&f, 1, tx_fd);
}

/**
 * @brief  Write the text parameter sys.label with SET_TEXT requests: 3
 *         characters per Classic CAN frame, 59 per CAN FD frame. A piece
 *         that does not fill its frame ends the text; a text whose length is
 *         a multiple of the piece size is ended by an empty piece.
 * @param  s   Text to write.
 * @param  fd  true = CAN FD requests and responses, false = Classic CAN.
 * @return None
 */
static void set_text(const char *s, bool fd)
{
  size_t chunk = fd ? 59 : 3;
  size_t n = strlen(s);
  size_t off = 0;

  for (;;)
  {
    uint8_t d[64] = { 4, 1, 5, 0, (uint8_t)off };
    size_t c = (n - off > chunk) ? chunk : n - off;
    memcpy(&d[5], s + off, c);
    rq(fd, fd ? fd_length(5 + c) : (uint8_t)(5 + c), d, fd);
    off += c;
    if (c < chunk)
    {
      break;
    }
  }
}

/**
 * @brief  Read the text parameter sys.label with GET_TEXT requests until a
 *         response carries fewer characters than a full piece (4 in a
 *         Classic CAN frame, 60 in a CAN FD frame).
 * @param  out  Receives the text and the terminating zero.
 * @param  fd   Transmit format of the responses, true = CAN FD. The requests
 *              are Classic CAN frames.
 * @return None
 */
static void get_text(char *out, bool fd)
{
  size_t chunk = fd ? 60 : 4;
  size_t off = 0;

  for (;;)
  {
    uint8_t d[8] = { 3, 1, 5, 0, (uint8_t)off };
    rq(false, 5, d, fd);
    size_t c = strnlen((char *)&g_tx.data[4], g_tx.len - 4);
    memcpy(out + off, &g_tx.data[4], c);
    off += c;
    if (c < chunk)
    {
      break;
    }
  }
  out[off] = 0;
}

/**
 * @brief  Run the checks: GET and SET of numbers, range and unknown-parameter
 *         errors, text transfer in both frame formats and the content of the
 *         status broadcast.
 * @param  None
 * @return Number of failed checks.
 */
int main(void)
{
  char text[64];
  uint8_t g[4] = { 1, 2, 2, 0 };
  uint8_t s[8] = { 2, 6, 1, 0, 42, 0, 0, 0 };
  uint8_t bad[8] = { 2, 6, 1, 0, 200, 0, 0, 0 };
  uint8_t unk[4] = { 1, 9, 9, 0 };

  rq(false, 4, g, false);
  int32_t v;
  memcpy(&v, &g_tx.data[4], 4);
  CHECK("get i32",
        g_tx.id == 0x181 && !g_tx.fd && g_tx.len == 8 && g_tx.data[0] == 0x81 && g_tx.data[1] == 0 &&
        g_tx.data[2] == 2 && g_tx.data[3] == 2 && v == -1234);
  rq(false, 8, s, false);
  CHECK("set u32", g_tx.data[0] == 0x82 && g_tx.data[1] == 0 && g_set.can_node_id == 42 && g_tx.len == 4);
  rq(false, 8, bad, false);
  CHECK("set out of range", g_tx.data[1] == PARAM_ERR_VALUE && g_set.can_node_id == 42);
  rq(false, 4, unk, false);
  CHECK("unknown parameter", g_tx.data[1] == PARAM_ERR_UNKNOWN);

  get_text(text, false);
  CHECK("get text classic", strcmp(text, "Rack 3") == 0);
  set_text("Rack 12", false);
  CHECK("set text classic 7", strcmp(g_set.label, "Rack 12") == 0 && g_tx.data[1] == 0);
  set_text("Rack12", false);
  CHECK("set text classic 6 (multiple of 3)", strcmp(g_set.label, "Rack12") == 0);
  set_text("", false);
  CHECK("set text empty", strcmp(g_set.label, "") == 0);
  s_tx_brs = true;
  set_text("Server room B, rack 4, unit 17", true);
  CHECK("set text fd", strcmp(g_set.label, "Server room B, rack 4, unit 17") == 0 && g_tx.fd && g_tx.brs);
  s_tx_brs = false;
  get_text(text, true);
  CHECK("fd without bit-rate switching", g_tx.fd && !g_tx.brs);
  get_text(text, true);
  CHECK("get text fd", strcmp(text, "Server room B, rack 4, unit 17") == 0);
  get_text(text, false);
  CHECK("get text classic long", strcmp(text, "Server room B, rack 4, unit 17") == 0);
  set_text("0123456789012345678901234567890123456789", false);
  CHECK("set text too long rejected", strcmp(g_set.label, "Server room B, rack 4, unit 17") == 0);

  send_status(1, false);
  CHECK("status frame",
        g_tx.id == 0x201 && g_tx.len == 8 && g_tx.data[0] == 0x45 && g_tx.data[1] == 0x23 &&
        (g_tx.data[2] | (g_tx.data[3] << 8)) == 18050 && (int16_t)(g_tx.data[4] | (g_tx.data[5] << 8)) == -1234);
  g_supply_unavailable = true;
  send_status(1, false);
  CHECK("status frame marks unavailable supply values",
        (g_tx.data[2] | (g_tx.data[3] << 8)) == 0xFFFF && (g_tx.data[4] | (g_tx.data[5] << 8)) == 0x8000);
  rq(false, 4, g, false);
  CHECK("get of an unavailable value returns status 6", g_tx.data[0] == 0x81 && g_tx.data[1] == 6);
  g_supply_unavailable = false;
  printf("failures: %d\n", fails);
  return fails;
}
