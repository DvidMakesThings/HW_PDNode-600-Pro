/**
 * @file    test_canfw.c
 * @brief   PC-side test of the firmware transfer commands of the CAN
 *          protocol: FW_BEGIN, FW_DATA, FW_END and FW_ABORT in Classic CAN
 *          and CAN FD frames.
 *
 * interfaces/can/can_proto.c is included as source text, so that the test
 * calls its static function handle_request() directly. The firmware update
 * service is replaced by stand-ins that record what the protocol passes on;
 * the CAN controller and the other services behind the protocol are replaced
 * as well.
 *
 * Every check prints one line "PASS <name>" or "FAIL <name>". The exit code
 * is the number of failed checks.
 */

#include <stdio.h>
#include <string.h>

#include "can_proto.c"

/** Configuration returned by settings_get(). */
static settings_t g_set = { .can_node_id = 1 };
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

/** Value returned by bsp_millis(). */
static uint32_t g_now;

/**
 * @brief  Stand-in for the millisecond counter.
 * @param  None
 * @return g_now.
 */
uint32_t bsp_millis(void)
{
  return g_now;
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

/** Parameter table of the test: one entry, the transfer commands do not use parameters. */
const param_desc_t g_param_table[] = {
  { PARAM_ID(1, 7), "sys.health", "", PARAM_TYPE_U32, PARAM_FLAG_READ, 0, 0, 0 },
};
/** Number of entries in g_param_table. */
const size_t g_param_table_count = 1;

/**
 * @brief  Read a parameter of the test table: every value is 0.
 * @param  d  Parameter description; not used.
 * @param  i  Instance; not used.
 * @param  v  Receives the value.
 * @return PARAM_OK.
 */
param_status_t param_table_read(const param_desc_t *d, uint8_t i, param_value_t *v)
{
  v->u32 = 0;
  return PARAM_OK;
}

/**
 * @brief  Write a parameter of the test table: nothing is writable.
 * @param  d  Parameter description; not used.
 * @param  i  Instance; not used.
 * @param  v  Value to write; not used.
 * @return PARAM_ERR_ACCESS.
 */
param_status_t param_table_write(const param_desc_t *d, uint8_t i, const param_value_t *v)
{
  return PARAM_ERR_ACCESS;
}

/** Data received by fw_update_write(). */
static uint8_t g_fw[8192];
/** File size announced with fw_update_begin(). */
static uint32_t g_total;
/** Number of bytes in g_fw. */
static uint32_t g_len;
/** Number of fw_update_begin() calls. */
static int g_begin;
/** Number of fw_update_finish() calls. */
static int g_finish;
/** Number of fw_update_abort() calls. */
static int g_abort;
/** Number of fw_update_write() calls. */
static int g_writes;
/** Largest number of bytes passed in one fw_update_write() call. */
static int g_maxwrite;
/** Result that fw_update_write() returns; anything but FW_OK makes it fail without storing data. */
static fw_result_t g_write_result;

/**
 * @brief  Stand-in for the firmware update service: start a reception into
 *         g_fw and count the call.
 * @param  t  Announced file size in bytes.
 * @return FW_OK, or FW_ERR_SIZE for a size of 64 bytes or less.
 */
fw_result_t fw_update_begin(uint32_t t)
{
  g_begin++;
  g_total = t;
  g_len = 0;
  return (t > 64) ? FW_OK : FW_ERR_SIZE;
}

/**
 * @brief  Stand-in for the firmware update service: append data to g_fw.
 *         Counts the call and keeps the largest block size seen.
 * @param  d  Data.
 * @param  n  Number of bytes.
 * @return FW_OK, or g_write_result when the test set an error; no data is
 *         stored in that case.
 */
fw_result_t fw_update_write(const uint8_t *d, uint32_t n)
{
  g_writes++;
  if ((int)n > g_maxwrite)
  {
    g_maxwrite = (int)n;
  }
  if (g_write_result != FW_OK)
  {
    return g_write_result;
  }
  memcpy(g_fw + g_len, d, n);
  g_len += n;
  return FW_OK;
}

/**
 * @brief  Stand-in for the firmware update service: end the reception and
 *         count the call.
 * @param  None
 * @return FW_OK when as many bytes were received as announced, otherwise
 *         FW_ERR_SIZE.
 */
fw_result_t fw_update_finish(void)
{
  g_finish++;
  return (g_len == g_total) ? FW_OK : FW_ERR_SIZE;
}

/**
 * @brief  Stand-in for the firmware update service: count the call.
 * @param  None
 * @return None
 */
void fw_update_abort(void)
{
  g_abort++;
}

/** Number of failed checks. */
static int fails;

/** Evaluate the condition c once, print "PASS <n>" or "FAIL <n>" and count a failure. */
#define CHECK(n, c)                              \
  do                                             \
  {                                              \
    int ok_ = (c) ? 1 : 0;                       \
    printf("%s %s\n", ok_ ? "PASS" : "FAIL", n); \
    if (!ok_)                                    \
    {                                            \
      fails++;                                   \
    }                                            \
  } while (0)

/**
 * @brief  Pass a request frame to the protocol as node 1. The response uses
 *         the frame format of the request and is in g_tx afterwards.
 * @param  fd   true = CAN FD frame, false = Classic CAN frame.
 * @param  len  Frame length in bytes.
 * @param  d    Frame data, len bytes.
 * @return None
 */
static void rq(bool fd, uint8_t len, const uint8_t *d)
{
  bsp_can_frame_t f;
  memset(&f, 0, sizeof f);
  f.fd = fd;
  f.len = len;
  memcpy(f.data, d, len);
  handle_request(&f, 1, fd);
}

/**
 * @brief  Number of bytes accepted so far, as reported in the last response.
 * @param  None
 * @return Bytes 4 to 7 of the last transmitted frame as a 32-bit value.
 */
static uint32_t acked(void)
{
  uint32_t v;
  memcpy(&v, &g_tx.data[4], 4);
  return v;
}

/**
 * @brief  Send an FW_BEGIN request in a Classic CAN frame.
 * @param  size  File size to announce.
 * @return None
 */
static void begin(uint32_t size)
{
  uint8_t d[8] = { 0x10 };
  memcpy(&d[4], &size, 4);
  rq(false, 8, d);
}

/**
 * @brief  Send an FW_DATA request.
 * @param  fd   true = CAN FD frame, false = Classic CAN frame.
 * @param  seq  Sequence number.
 * @param  p    Data bytes.
 * @param  n    Number of data bytes.
 * @return None
 */
static void data(bool fd, uint8_t seq, const uint8_t *p, uint8_t n)
{
  uint8_t d[64] = { 0x11, seq, n };
  memcpy(&d[3], p, n);
  rq(fd, fd ? fd_length(3u + n) : (uint8_t)(3 + n), d);
}

/**
 * @brief  Send an image in FW_DATA frames, 5 bytes per Classic CAN frame or
 *         61 bytes per CAN FD frame, and check every response: command 0x91,
 *         result 0, next expected sequence number and number of accepted
 *         bytes. The transfer stops at the first response that differs.
 * @param  fd    true = CAN FD frames, false = Classic CAN frames.
 * @param  img   Image data.
 * @param  size  Number of bytes.
 * @return 1 when every frame was acknowledged as expected, otherwise 0.
 */
static int transfer(bool fd, const uint8_t *img, uint32_t size)
{
  uint8_t seq = 0;
  uint32_t off = 0;
  uint8_t chunk = fd ? 61 : 5;

  while (off < size)
  {
    uint8_t n = (size - off > chunk) ? chunk : (uint8_t)(size - off);
    data(fd, seq, img + off, n);
    if (g_tx.data[0] != 0x91 || g_tx.data[1] != 0 || g_tx.data[2] != (uint8_t)(seq + 1) || acked() != off + n)
    {
      return 0;
    }
    seq++;
    off += n;
  }
  return 1;
}

/**
 * @brief  Run the checks: a complete transfer in Classic CAN and in CAN FD
 *         frames, sequence errors, a wrong length field, abort, restart by a
 *         second FW_BEGIN, an error of the update service and an invalid
 *         file size.
 * @param  None
 * @return Number of failed checks.
 */
int main(void)
{
  static uint8_t img[3000];
  uint8_t end[4] = { 0x12 };
  uint8_t abort_[4] = { 0x13 };
  uint8_t bad[8] = { 0x11, 0, 9, 1, 2 };

  for (int i = 0; i < 3000; i++)
  {
    img[i] = (uint8_t)(i * 7 + (i >> 8));
  }
  data(false, 0, img, 5);
  CHECK("data without begin refused", g_tx.data[0] == 0x91 && g_tx.data[1] == FW_ERR_SEQUENCE && g_writes == 0);
  begin(3000);
  CHECK("begin",
        g_tx.id == 0x181 && g_tx.len == 8 && g_tx.data[0] == 0x90 && g_tx.data[1] == 0 && g_tx.data[2] == 0 &&
        acked() == 0 && g_begin == 1);
  CHECK("classic transfer acknowledged frame by frame (600 frames, sequence wraps)", transfer(false, img, 3000));
  rq(false, 4, end);
  CHECK("end",
        g_tx.data[0] == 0x92 && g_tx.data[1] == 0 && g_finish == 1 && g_len == 3000 && memcmp(g_fw, img, 3000) == 0);
  CHECK("written in blocks", g_writes == 12 && g_maxwrite == 256);
  data(false, 0, img, 5);
  CHECK("data after end refused", g_tx.data[1] == FW_ERR_SEQUENCE);

  begin(1000);
  data(false, 0, img, 5);
  data(false, 1, img + 5, 5);
  data(false, 1, img + 5, 5);
  CHECK("repeated frame not taken, expected sequence reported",
        g_tx.data[1] == FW_ERR_SEQUENCE && g_tx.data[2] == 2 && acked() == 10);
  data(false, 3, img + 15, 5);
  CHECK("skipped frame not taken", g_tx.data[1] == FW_ERR_SEQUENCE && g_tx.data[2] == 2 && acked() == 10);
  rq(false, 8, bad);
  CHECK("length field beyond the frame refused", g_tx.data[1] == FW_ERR_PARAM && acked() == 10);
  data(false, 2, img + 10, 5);
  CHECK("transfer continues", g_tx.data[1] == 0 && acked() == 15);
  rq(false, 4, abort_);
  CHECK("abort", g_tx.data[0] == 0x93 && g_tx.data[1] == 0 && g_abort == 1);

  g_writes = 0;
  begin(3000);
  CHECK("CAN FD transfer", transfer(true, img, 3000) && g_tx.fd);
  rq(true, 4, end);
  CHECK("CAN FD end", g_tx.data[1] == 0 && memcmp(g_fw, img, 3000) == 0);

  begin(3000);
  CHECK("restart by a second begin aborts the first", (begin(3000), g_abort == 2 && g_tx.data[1] == 0));
  g_write_result = FW_ERR_EXT_FLASH;
  CHECK("flash error reported", !transfer(true, img, 3000) && g_tx.data[1] == FW_ERR_EXT_FLASH);
  g_write_result = FW_OK;
  data(true, 0, img, 5);
  CHECK("transfer closed after the error", g_tx.data[1] == FW_ERR_SEQUENCE);
  begin(10);
  CHECK("begin with invalid size", g_tx.data[1] == FW_ERR_SIZE);
  data(false, 0, img, 5);
  CHECK("...leaves no open transfer", g_tx.data[1] == FW_ERR_SEQUENCE);
  printf("failures: %d\n", fails);
  return fails;
}
