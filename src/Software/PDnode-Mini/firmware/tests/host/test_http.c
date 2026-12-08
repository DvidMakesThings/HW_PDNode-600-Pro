/**
 * @file    test_http.c
 * @brief   PC-side test of the HTTP server: web page, JSON API, Prometheus
 *          metrics, login, sessions and password change.
 *
 * interfaces/http/http_server.c is included as source text, so that the test
 * calls its static function serve() directly. The parameter registry, the
 * password protection with SHA-256 and the EEPROM record store are linked
 * unchanged. The socket layer is replaced by two buffers that hold one
 * request and one response; the EEPROM, the parameter table and the other
 * services are replaced by the stand-ins in this file.
 *
 * Command line, as built by run_tests.py:
 *   test_http <Base64 of "prometheus:" and the right password> <Base64 of "prometheus:" and a wrong password>
 *
 * Every check prints one line "PASS <name>" or "FAIL <name>"; a failed check
 * also prints the first 300 characters of the response. The exit code is the
 * number of failed checks.
 */

#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#include "http_server.c"
#include "at24c256.h"
#include "nvm_store.h"
#include "bsp_system.h"
#include "w25q128jv.h"

static bool history_busy;

/**
 * @brief  Supply a deterministic history page to exercise HTTP encoding.
 * @param  channel  Requested channel.
 * @param  cursor   Requested cursor.
 * @param  end      Snapshot end.
 * @param  recent   Recent history request.
 * @param  page     Output page.
 * @return false when the simulated store is busy.
 */
bool measurement_log_page(uint8_t channel, uint64_t cursor, uint64_t end, bool recent, meas_page_t *page)
{
  if (history_busy) return false;
  memset(page, 0, sizeof(*page));
  page->boot = 2;
  page->now_s = 42;
  page->next = UINT64_C(549755813800);
  page->end = page->next;
  page->count = 1;
  page->records[0] = (meas_record_t){2, 42, {5012, -1234, 6185, channel < 4 ? 1 : 7}};
  return true;
}

/**
 * @brief  Unused flash stand-in required by the real CSV formatter's module.
 * @param  address  Unused.
 * @param  data     Unused.
 * @param  len      Unused.
 * @return Bus error.
 */
w25q_status_t w25q_read(uint32_t address, uint8_t *data, size_t len)
{
  return W25Q_ERR_BUS;
}

/**
 * @brief  Unused flash stand-in.
 * @param  address  Unused.
 * @param  data     Unused.
 * @param  len      Unused.
 * @return Bus error.
 */
w25q_status_t w25q_program(uint32_t address, const uint8_t *data, size_t len)
{
  return W25Q_ERR_BUS;
}

/**
 * @brief  Unused flash stand-in.
 * @param  address  Unused.
 * @param  len      Unused.
 * @return Bus error.
 */
w25q_status_t w25q_erase(uint32_t address, size_t len)
{
  return W25Q_ERR_BUS;
}

/** Configuration seen by the web server: only the metrics switch is used. */
static settings_t g_set = { .metrics_enable = 1 };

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

/* Register diagnostics: one device "pac" with three registers, of which the
   second cannot be read. */

/**
 * @brief  Stand-in for the register diagnostics: only "pac" is known.
 * @param  n  Device name.
 * @param  d  Receives the device.
 * @return true for "pac".
 */
bool diag_device_parse(const char *n, diag_device_t *d)
{
  d->kind = DIAG_KIND_PAC;
  d->port = 0;
  return (n != NULL) && (strcmp(n, "pac") == 0);
}

/**
 * @brief  Stand-in for the register diagnostics: three registers.
 * @param  d  Device; not used.
 * @return 3.
 */
uint8_t diag_register_count(const diag_device_t *d)
{
  return 3;
}

/**
 * @brief  Stand-in for the register diagnostics: addresses 10, 11 and 12.
 * @param  d  Device; not used.
 * @param  p  Position.
 * @return Register address.
 */
uint8_t diag_register_address(const diag_device_t *d, uint8_t p)
{
  return (uint8_t)(10 + p);
}

/**
 * @brief  Stand-in for the register diagnostics: the value is the address
 *         plus 100; register 11 cannot be read.
 * @param  d  Device; not used.
 * @param  a  Register address.
 * @param  v  Receives the value.
 * @return false for register 11.
 */
bool diag_register_read(const diag_device_t *d, uint8_t a, uint16_t *v)
{
  *v = (uint16_t)(a + 100);
  return a != 11;
}

/* Network: one request in, one response out. */

/** Request that lwip_recv() delivers. */
static char g_req[4096];
/** Length of the request in g_req. */
static size_t g_req_len;
/** Number of request bytes already delivered. */
static size_t g_req_pos;
/** Response collected by lwip_send(), zero terminated. */
static char g_resp[65536];
/** Length of the response in g_resp. */
static size_t g_resp_len;

/**
 * @brief  Stand-in for the socket layer: deliver the next piece of the
 *         request in g_req, at most 700 bytes per call.
 * @param  s  Socket descriptor; not used.
 * @param  b  Receives the data.
 * @param  l  Size of the buffer in bytes.
 * @param  f  Flags; not used.
 * @return Number of bytes delivered, 0 when the request has been read
 *         completely.
 */
int lwip_recv(int s, void *b, size_t l, int f)
{
  size_t n = g_req_len - g_req_pos;
  if (n > l)
  {
    n = l;
  }
  if (n > 700)
  {
    n = 700;
  }
  memcpy(b, g_req + g_req_pos, n);
  g_req_pos += n;
  return (int)n;
}

/**
 * @brief  Stand-in for the socket layer: append the data to the response in
 *         g_resp. Data that does not fit into g_resp is left out.
 * @param  s  Socket descriptor; not used.
 * @param  b  Data to send.
 * @param  l  Number of bytes.
 * @param  f  Flags; not used.
 * @return l.
 */
int lwip_send(int s, const void *b, size_t l, int f)
{
  if (g_resp_len + l < sizeof g_resp)
  {
    memcpy(g_resp + g_resp_len, b, l);
    g_resp_len += l;
    g_resp[g_resp_len] = 0;
  }
  return (int)l;
}

/**
 * @brief  Stand-in for the socket layer: no effect. The server task does not
 *         run in this test.
 * @param  a  Address family; not used.
 * @param  b  Socket type; not used.
 * @param  c  Protocol; not used.
 * @return 1.
 */
int lwip_socket(int a, int b, int c)
{
  return 1;
}

/**
 * @brief  Stand-in for the socket layer: no effect.
 * @param  s  Socket descriptor; not used.
 * @param  a  Local address; not used.
 * @param  l  Size of the address; not used.
 * @return 0.
 */
int lwip_bind(int s, struct sockaddr *a, unsigned l)
{
  return 0;
}

/**
 * @brief  Stand-in for the socket layer: no effect.
 * @param  s  Socket descriptor; not used.
 * @return 0.
 */
int lwip_close(int s)
{
  return 0;
}

/**
 * @brief  Stand-in for the socket layer: no effect.
 * @param  s  Socket descriptor; not used.
 * @param  n  Length of the queue of pending connections; not used.
 * @return 0.
 */
int lwip_listen(int s, int n)
{
  return 0;
}

/**
 * @brief  Stand-in for the socket layer: there is no connection to accept.
 * @param  s  Socket descriptor; not used.
 * @param  a  Receives the address of the peer; not written.
 * @param  l  Size of the address buffer; not used.
 * @return -1.
 */
int lwip_accept(int s, void *a, void *l)
{
  return -1;
}

/**
 * @brief  Stand-in for the socket layer: no effect.
 * @param  s  Socket descriptor; not used.
 * @param  h  Direction; not used.
 * @return 0.
 */
int lwip_shutdown(int s, int h)
{
  return 0;
}

/**
 * @brief  Stand-in for the socket layer: no effect.
 * @param  s  Socket descriptor; not used.
 * @param  l  Option level; not used.
 * @param  o  Option name; not used.
 * @param  v  Option value; not used.
 * @param  n  Size of the option value; not used.
 * @return 0.
 */
int lwip_setsockopt(int s, int l, int o, const void *v, unsigned n)
{
  return 0;
}

/* Platform. */

/** Content of the simulated EEPROM. */
static uint8_t g_ee[CFG_EEPROM_SIZE_BYTES];
/** Value returned by bsp_millis(). */
static uint32_t g_now;
/** Value returned by bsp_uptime_s(). */
static uint32_t g_uptime;
/** State of the pseudo random generator behind bsp_random(). */
static uint32_t g_rand = 99;

/**
 * @brief  Stand-in for the EEPROM driver: read from the simulated EEPROM.
 * @param  a  First byte to read.
 * @param  d  Receives the data.
 * @param  n  Number of bytes.
 * @return true.
 */
bool at24c256_read(uint16_t a, uint8_t *d, size_t n)
{
  memcpy(d, &g_ee[a], n);
  return true;
}

/**
 * @brief  Stand-in for the EEPROM driver: write to the simulated EEPROM.
 * @param  a  First byte to write.
 * @param  d  Data to write.
 * @param  n  Number of bytes.
 * @return true.
 */
bool at24c256_write(uint16_t a, const uint8_t *d, size_t n)
{
  memcpy(&g_ee[a], d, n);
  return true;
}

/**
 * @brief  Stand-in for the MCU CRC unit: CRC-32/MPEG-2 (polynomial 0x04C11DB7,
 *         initial value 0xFFFFFFFF, no bit reversal, no final XOR).
 * @param  data  Data to process.
 * @param  n     Number of bytes.
 * @return CRC value.
 */
uint32_t bsp_crc32(const void *data, size_t n)
{
  const uint8_t *p = data;
  uint32_t c = 0xFFFFFFFFu;
  while (n--)
  {
    c ^= (uint32_t)*p++ << 24;
    for (int i = 0; i < 8; i++)
    {
      c = (c & 0x80000000u) ? (c << 1) ^ 0x04C11DB7u : c << 1;
    }
  }
  return c;
}

/**
 * @brief  Stand-in for the millisecond counter; the test sets the time.
 * @param  None
 * @return g_now.
 */
uint32_t bsp_millis(void)
{
  return g_now;
}

/**
 * @brief  Stand-in for the uptime counter; the test sets the time.
 * @param  None
 * @return g_uptime.
 */
uint32_t bsp_uptime_s(void)
{
  return g_uptime;
}

/**
 * @brief  Stand-in for the random number generator: a linear congruential
 *         generator, so that every run uses the same numbers.
 * @param  o  Receives the bytes.
 * @param  n  Number of bytes.
 * @return true.
 */
bool bsp_random(void *o, size_t n)
{
  uint8_t *p = o;
  while (n--)
  {
    g_rand = g_rand * 1103515245u + 12345u;
    *p++ = (uint8_t)(g_rand >> 16);
  }
  return true;
}

/**
 * @brief  Stand-in for the event log: the message is discarded.
 * @param  l  Severity.
 * @param  f  printf format string, followed by its arguments.
 * @return None
 */
void syslog_write(syslog_level_t l, const char *f, ...)
{
}

/**
 * @brief  Stand-in for the event log: the log is empty.
 * @param  None
 * @return 0.
 */
uint32_t syslog_count(void)
{
  return 0;
}

/**
 * @brief  Stand-in for the event log: the log is empty.
 * @param  i  Index of the entry; not used.
 * @param  e  Receives the entry; not written.
 * @return false.
 */
bool syslog_read(uint32_t i, syslog_entry_t *e)
{
  return false;
}

/**
 * @brief  Stand-in for the health service: flags 1 and 14 are set.
 * @param  None
 * @return 0x4002.
 */
uint32_t health_get(void)
{
  return 0x4002;
}

/**
 * @brief  Stand-in for the health service: name of a health flag. Only the
 *         flags 0, 1, 2 and 14 have a name in this test.
 * @param  b  Bit number of the flag.
 * @return Name, or NULL for a flag without a name.
 */
const char *health_flag_name(uint32_t b)
{
  static const char *n[] = { "pgood_low", "vin_under", "vin_over" };
  return (b < 3) ? n[b] : (b == 14 ? "adc" : NULL);
}

/**
 * @brief  Stand-in for the network service: the network is started.
 * @param  None
 * @return true.
 */
bool net_is_started(void)
{
  return true;
}

/** Number of fw_update_begin() calls. */
static int g_fw_begin;

/**
 * @brief  Stand-in for the firmware update service: count the call.
 * @param  t  Size of the image file; not used.
 * @return FW_OK.
 */
fw_result_t fw_update_begin(uint32_t t)
{
  g_fw_begin++;
  return FW_OK;
}

/**
 * @brief  Stand-in for the firmware update service: the data is discarded.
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
 * @brief  Stand-in for the firmware update service: the same text for every
 *         result code.
 * @param  r  Result code; not used.
 * @return "x".
 */
const char *fw_result_text(fw_result_t r)
{
  return "x";
}

/** Tag of the page files. */
const char g_web_assets_tag[] = "tag123";

/**
 * @brief  Stand-in for the embedded files of the web interface: the page and
 *         one script file.
 * @param  path  Path of the request.
 * @return The file, or NULL when the path is neither of the two.
 */
const web_asset_t *web_asset_find(const char *path)
{
  static const web_asset_t page = { "/", "text/html; charset=utf-8", (const uint8_t *)"<html>page</html>", 17, false };
  static const web_asset_t script = { "/app.js", "text/javascript; charset=utf-8", (const uint8_t *)"script();", 9, true };

  if ((strcmp(path, "/") == 0) || (strcmp(path, "/index.html") == 0))
  {
    return &page;
  }
  return (strcmp(path, "/app.js") == 0) ? &script : NULL;
}

/* A small parameter table. */

/** Value of sys.label. */
static char g_label[32] = "Rack 3";
/** Value of pd.enable, port 1 first. */
static uint32_t g_enable[4] = { 1, 0, 1, 1 };

/** Parameter table of the test: every type, per-port, per-slot and per-channel values, action and secret parameters. */
const param_desc_t g_param_table[] = {
  { PARAM_ID(1, 1),  "sys.name",      "",   PARAM_TYPE_STRING, PARAM_FLAG_READ, 0, 0, 0 },
  { PARAM_ID(1, 5),  "sys.label",     "",   PARAM_TYPE_STRING, PARAM_FLAG_RW, 0, 0, 31 },
  { PARAM_ID(1, 6),  "sys.uptime",    "s",  PARAM_TYPE_U32, PARAM_FLAG_READ, 0, 0, 0 },
  { PARAM_ID(1, 12), "sys.reboot",    "",   PARAM_TYPE_BOOL, PARAM_FLAG_WRITE | PARAM_FLAG_ACTION, 0, 0, 1 },
  { PARAM_ID(2, 2),  "in.current",    "mA", PARAM_TYPE_I32, PARAM_FLAG_READ, 0, 0, 0 },
  { PARAM_ID(3, 2),  "pd.enable",     "",   PARAM_TYPE_BOOL, PARAM_FLAG_RW, 4, 0, 1 },
  { PARAM_ID(3, 5),  "pd.measured_voltage",    "mV", PARAM_TYPE_U32, PARAM_FLAG_READ, 4, 0, 0 },
  { PARAM_ID(3, 10), "pd.fault_events", "", PARAM_TYPE_U32, PARAM_FLAG_READ, 4, 0, 0 },
  { PARAM_ID(7, 2),  "net.ip",        "",   PARAM_TYPE_IP4, PARAM_FLAG_RW, 0, 0, 0 },
  { PARAM_ID(8, 2),  "snmp.community_rw", "", PARAM_TYPE_STRING, PARAM_FLAG_RW | PARAM_FLAG_SECRET, 0, 1, 23 },
  { PARAM_ID(9, 7),  "fw.slot_version", "", PARAM_TYPE_STRING, PARAM_FLAG_READ, 4, 0, 0 },
  { PARAM_ID(10, 2), "cal.raw",       "",   PARAM_TYPE_I32, PARAM_FLAG_READ | PARAM_FLAG_NOSNMP, 2, 0, 0 },
};
/** Number of entries in g_param_table. */
const size_t g_param_table_count = sizeof g_param_table / sizeof g_param_table[0];

/**
 * @brief  Read a parameter of the test table. sys.label comes from g_label
 *         and pd.enable from g_enable; the other values are constants or
 *         derived from the instance. pd.measured_voltage of port 2 fails, which stands
 *         for a value that is not available.
 * @param  d  Parameter description.
 * @param  i  Instance.
 * @param  v  Receives the value.
 * @return PARAM_OK, or PARAM_ERR_FAILED for pd.measured_voltage of port 2 and for a
 *         parameter without a value here.
 */
param_status_t param_table_read(const param_desc_t *d, uint8_t i, param_value_t *v)
{
  switch (d->id)
  {
    case PARAM_ID(1, 1):
      strcpy(v->str, "PDNode-Mini");
      break;
    case PARAM_ID(1, 5):
      strcpy(v->str, g_label);
      break;
    case PARAM_ID(1, 6):
      v->u32 = 4242;
      break;
    case PARAM_ID(2, 2):
      v->i32 = -1234;
      break;
    case PARAM_ID(3, 2):
      v->u32 = g_enable[i - 1];
      break;
    case PARAM_ID(3, 5):
      if (i == 2)
      {
        return PARAM_ERR_FAILED;
      }
      v->u32 = 5000u * i + 7;
      break;
    case PARAM_ID(3, 10):
      v->u32 = i;
      break;
    case PARAM_ID(7, 2):
      v->ip[0] = 10;
      v->ip[1] = 0;
      v->ip[2] = 0;
      v->ip[3] = 7;
      break;
    case PARAM_ID(8, 2):
      strcpy(v->str, "topsecret");
      break;
    case PARAM_ID(9, 7):
      strcpy(v->str, "1.0.0");
      break;
    case PARAM_ID(10, 2):
      v->i32 = -5 * i;
      break;
    default:
      return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Write a parameter of the test table: sys.label is stored in g_label
 *         and pd.enable in g_enable.
 * @param  d  Parameter description.
 * @param  i  Instance.
 * @param  v  Value to write.
 * @return PARAM_OK, or PARAM_ERR_ACCESS for any other parameter.
 */
param_status_t param_table_write(const param_desc_t *d, uint8_t i, const param_value_t *v)
{
  if (d->id == PARAM_ID(1, 5))
  {
    strcpy(g_label, v->str);
  }
  else if (d->id == PARAM_ID(3, 2))
  {
    g_enable[i - 1] = v->u32;
  }
  else
  {
    return PARAM_ERR_ACCESS;
  }
  return PARAM_OK;
}

/* Helpers. */

/** Number of failed checks. */
static int fails;

/**
 * Evaluate the condition c once, print "PASS <n>" or "FAIL <n>" and count a failure. A failed check also prints
 * the first 300 characters of the last response.
 */
#define CHECK(n, c)                              \
  do                                             \
  {                                              \
    int ok_ = (c) ? 1 : 0;                       \
    printf("%s %s\n", ok_ ? "PASS" : "FAIL", n); \
    if (!ok_)                                    \
    {                                            \
      fails++;                                   \
      printf("   response: %.300s\n", g_resp);   \
    }                                            \
  } while (0)

/**
 * @brief  Search the last response for a text.
 * @param  t  Text to look for.
 * @return 1 when the response contains the text, otherwise 0.
 */
static int has(const char *t)
{
  return strstr(g_resp, t) != NULL;
}

/**
 * @brief  Check the status code of the last response.
 * @param  code  Expected HTTP status code.
 * @return 1 when the response starts with "HTTP/1.1 <code> ", otherwise 0.
 */
static int status(int code)
{
  char b[16];
  snprintf(b, sizeof b, "HTTP/1.1 %d ", code);
  return strncmp(g_resp, b, strlen(b)) == 0;
}

/**
 * @brief  Send one HTTP request to the server and collect the response in
 *         g_resp. The request carries a Host header, the given header lines
 *         and a Content-Length header.
 * @param  method   Request method.
 * @param  path     Request path.
 * @param  headers  Additional header lines, each one ended by CR LF, or NULL.
 * @param  body     Request body, or NULL for none.
 * @return None
 */
static void http(const char *method, const char *path, const char *headers, const char *body)
{
  g_req_len = (size_t)snprintf(g_req, sizeof g_req, "%s %s HTTP/1.1\r\nHost: pdnode\r\n%sContent-Length: %u\r\n\r\n%s",
                               method, path, headers ? headers : "", (unsigned)strlen(body ? body : ""),
                               body ? body : "");
  g_req_pos = 0;
  g_resp_len = 0;
  g_resp[0] = 0;
  s_sock = 1;
  s_tx_len = 0;
  serve();
}

/**
 * @brief  Run the checks: page, parameter and metadata API, Prometheus
 *         metrics, writing parameters, error responses, switching the
 *         protection on, refusal of every protected path without a login,
 *         login with throttling, session cookie, Basic authentication of the
 *         metrics, password change, session expiry, logout and an oversized
 *         request header.
 * @param  argc  Number of command line arguments; not checked.
 * @param  argv  argv[1] Base64 text of "prometheus:" followed by the right
 *               password, argv[2] the same with a wrong password.
 * @return Number of failed checks.
 */
int main(int argc, char **argv)
{
  char cookie[128];
  char cookie2[160];
  char basic[160];
  char token[40];
  const char *p;

  memset(g_ee, 0xFF, sizeof g_ee);
  nvm_store_init();
  auth_init();
  auth_load();

  http("GET", "/api/history?channel=0&cursor=129&end=200&recent=1", NULL, NULL);
  CHECK("history JSON preserves nulls and large cursors", status(200) && has("\"next\":549755813800") &&
        has("[2,42,5012,null,null]"));
  http("GET", "/api/history?channel=6", NULL, NULL);
  CHECK("history JSON preserves signed measured current", status(200) && has("[2,42,5012,-1234,6185]"));
  http("GET", "/api/history.csv?channel=0", NULL, NULL);
  CHECK("CSV download has headers, timestamps and empty unavailable fields", status(200) && has("text/csv") &&
        has("X-History-End: 549755813800") && has("timestamp,boot_id,uptime_s,voltage_V,current_A,power_W\r\n") &&
        has("boot-2+42s,2,42,5.012,,\r\n"));
  http("GET", "/api/history.csv?channel=6&cursor=129", NULL, NULL);
  CHECK("CSV continuation omits duplicate header", status(200) && !has("timestamp,boot_id") &&
        has("boot-2+42s,2,42,5.012,-1.234,6.185"));
  const char *bad_history[] = {"channel=7", "channel=-1", "cursor=999999999999999999999999", "cursor=1x",
                              "channel=1&channel=2", "recent=2", "cursor=4&end=3"};
  bool malformed_ok = true;
  for (unsigned i = 0; i < sizeof(bad_history) / sizeof(*bad_history); ++i)
  {
    char url[128];
    snprintf(url, sizeof(url), "/api/history?%s", bad_history[i]);
    http("GET", url, NULL, NULL);
    malformed_ok &= status(400);
  }
  CHECK("invalid history cursors and channels are rejected", malformed_ok);
  history_busy = true;
  http("GET", "/api/history?channel=0", NULL, NULL);
  CHECK("busy history returns retryable 503", status(503));
  history_busy = false;

  /* Protection off. */
  http("GET", "/", "Accept-Encoding: gzip, deflate\r\n", NULL);
  CHECK("page", status(200) && has("<html>page</html>") && has("text/html") && has("Content-Encoding: gzip"));
  http("GET", "/", NULL, NULL);
  CHECK("page is not sent to a client without gzip", status(406) && !has("<html>page</html>"));
  CHECK("page is checked by the browser at every load", (http("GET", "/", "Accept-Encoding: gzip\r\n", NULL), 1) &&
        has("Cache-Control: no-cache") && has("ETag: \"tag123\""));
  http("GET", "/app.js?v=tag123", "Accept-Encoding: gzip\r\n", NULL);
  CHECK("script file with the tag in its address may be kept by the browser",
        status(200) && has("script();") && has("text/javascript") && has("immutable"));
  http("GET", "/", "Accept-Encoding: gzip\r\nIf-None-Match: \"tag123\"\r\n", NULL);
  CHECK("page the browser already holds is not sent again", status(304) && !has("<html>page</html>"));
  http("GET", "/", "Accept-Encoding: gzip\r\nIf-None-Match: \"other\"\r\n", NULL);
  CHECK("page with another tag is sent", status(200) && has("<html>page</html>"));
  http("GET", "/other.js", "Accept-Encoding: gzip\r\n", NULL);
  CHECK("unknown file", status(404));
  http("GET", "/api/params?p=in.current;pd.measured_*", NULL, NULL);
  CHECK("selection: only the selected parameters are sent",
        status(200) && has("{\"in.current\":-1234,\"pd.measured_voltage\":[5007,null,15007,20007]}"));
  http("GET", "/api/params?p=pd.enable,fault_events;sys.label", NULL, NULL);
  CHECK("selection: several items of one group",
        has("\"pd.enable\"") && has("\"pd.fault_events\"") && has("\"sys.label\"") &&
        !has("\"pd.measured_voltage\"") && !has("\"sys.name\""));
  http("GET", "/api/params?p=pd.ena;sys;label;in.current2;x.*", NULL, NULL);
  CHECK("selection: a part of a name selects nothing", status(200) && has("{}"));
  http("GET", "/api/meta?p=net.*", NULL, NULL);
  CHECK("selection: descriptions", status(200) && has("[{\"name\":\"net.ip\"") && !has("\"sys.name\""));
  http("GET", "/api/params", NULL, NULL);
  CHECK("params JSON",
        status(200) && has("\"sys.label\":\"Rack 3\"") && has("\"pd.enable\":[1,0,1,1]") &&
        has("\"pd.measured_voltage\":[5007,null,15007,20007]") && has("\"in.current\":-1234") &&
        has("\"net.ip\":\"10.0.0.7\""));
  http("GET", "/api/meta", NULL, NULL);
  CHECK("meta", status(200) && has("\"name\":\"pd.measured_voltage\"") && has("\"unit\":\"mV\""));
  http("GET", "/metrics", NULL, NULL);
  CHECK("metrics: content type and identity",
        status(200) && has("text/plain; version=0.0.4") && has("pdnode_info{name=\"PDNode-Mini\"") &&
        has("label=\"Rack 3\"} 1\n"));
  CHECK("metrics: base units and labels",
        has("# TYPE pdnode_pd_measured_voltage_volts gauge\n") && has("pdnode_pd_measured_voltage_volts{port=\"1\"} 5.007\n") &&
        has("pdnode_pd_measured_voltage_volts{port=\"4\"} 20.007\n") && has("pdnode_in_current_amperes -1.234\n") &&
        has("pdnode_sys_uptime_seconds 4242\n"));
  CHECK("metrics: unavailable value left out, not reported as 0", !has("pdnode_pd_measured_voltage_volts{port=\"2\"}"));
  CHECK("metrics: counters, slots and channels",
        has("# TYPE pdnode_pd_fault_events_total counter\n") && has("pdnode_pd_fault_events_total{port=\"3\"} 3\n") &&
        has("pdnode_cal_raw{channel=\"2\"} -10\n") && has("pdnode_pd_enable{port=\"2\"} 0\n"));
  CHECK("metrics: health flags",
        has("pdnode_health_flag{flag=\"vin_under\"} 1\n") && has("pdnode_health_flag{flag=\"pgood_low\"} 0\n") &&
        has("pdnode_health_flag{flag=\"adc\"} 1\n"));
  CHECK("metrics: no text, secret or action parameters",
        !has("topsecret") && !has("community") && !has("reboot") && !has("slot_version") && !has("net_ip"));
  g_set.metrics_enable = 0;
  http("GET", "/metrics", NULL, NULL);
  CHECK("metrics switched off", status(404));
  g_set.metrics_enable = 1;
  http("GET", "/api/registers?dev=pac", NULL, NULL);
  CHECK("register read-out, unreadable register is null",
        status(200) && has("{\"dev\":\"pac\",\"regs\":[[10,110],[11,null],[12,112]]}"));
  http("GET", "/api/registers?dev=nothing", NULL, NULL);
  CHECK("register read-out of an unknown device", status(400));
  http("POST", "/api/set", NULL, "sys.label=Rack%204&pd.enable.2=1");
  CHECK("set", status(200) && has("{\"ok\":true}") && strcmp(g_label, "Rack 4") == 0 && g_enable[1] == 1);
  http("POST", "/api/set", NULL, "pd.enable.9=1");
  CHECK("set with invalid instance", status(400) && has("\"ok\":false"));
  http("GET", "/nothing", NULL, NULL);
  CHECK("unknown path", status(404));
  http("PUT", "/api/set", NULL, NULL);
  CHECK("unknown method", status(405));
  http("GET", "/api/auth", NULL, NULL);
  CHECK("auth state: off",
        status(200) && has("{\"enabled\":false,\"password_set\":false,\"authenticated\":true}"));
  http("POST", "/api/auth/enable", NULL, "enable=1");
  CHECK("protection needs a password first", status(400) && !auth_enabled());
  http("POST", "/api/auth/password", NULL, "new=short");
  CHECK("short password refused", status(400));
  http("POST", "/api/auth/password", NULL, "new=long%20password1");
  CHECK("password set", status(200) && auth_password_is_set());
  http("POST", "/api/auth/enable", NULL, "enable=1");
  CHECK("protection on", status(200) && auth_enabled());

  /* Protection on, no login. */
  http("GET", "/", "Accept-Encoding: gzip\r\n", NULL);
  CHECK("page still served (it shows the login form)", status(200));
  http("GET", "/api/params", NULL, NULL);
  CHECK("API refused without login", status(401) && !has("Rack"));
  http("GET", "/api/meta", NULL, NULL);
  CHECK("meta refused", status(401));
  http("GET", "/api/log", NULL, NULL);
  CHECK("log refused", status(401));
  http("POST", "/api/set", NULL, "sys.label=Evil");
  CHECK("set refused, nothing changed", status(401) && strcmp(g_label, "Rack 4") == 0);
  http("POST", "/api/fw/upload", NULL, "xxxxxxxx");
  CHECK("firmware upload refused before any data is taken", status(401) && g_fw_begin == 0);
  http("POST", "/api/auth/enable", NULL, "enable=0");
  CHECK("switching protection off refused", status(401) && auth_enabled());
  http("POST", "/api/auth/password", NULL, "current=long%20password1&new=whatever123");
  CHECK("password change refused without login", status(401));
  http("GET", "/metrics", NULL, NULL);
  CHECK("metrics refused, Basic challenge", status(401) && has("WWW-Authenticate: Basic realm=\"PDNode-Mini\""));
  http("GET", "/api/auth", NULL, NULL);
  CHECK("auth state: login needed", has("{\"enabled\":true,\"password_set\":true,\"authenticated\":false}"));
  http("GET", "/api/history?channel=0", NULL, NULL);
  CHECK("history JSON requires authentication", status(401));
  http("GET", "/api/history.csv?channel=0", NULL, NULL);
  CHECK("history CSV requires authentication", status(401));

  /* Login and session cookie. */
  http("POST", "/api/login", NULL, "password=wrong");
  CHECK("wrong password", status(401) && !has("Set-Cookie"));
  http("POST", "/api/login", NULL, "password=long%20password1");
  CHECK("throttled right after a failure", status(429) && !has("Set-Cookie"));
  g_now += CFG_AUTH_FAIL_DELAY_MS + 1;
  http("POST", "/api/login", NULL, "password=long%20password1");
  p = strstr(g_resp, "Set-Cookie: pdnm_session=");
  CHECK("login", status(200) && p != NULL && has("; Path=/; HttpOnly; SameSite=Strict\r\n"));
  memcpy(token, p ? p + 25 : "", 32);
  token[32] = 0;
  snprintf(cookie, sizeof cookie, "Cookie: pdnm_session=%s\r\n", token);
  snprintf(cookie2, sizeof cookie2, "Cookie: theme=dark; pdnm_session=%s; x=1\r\n", token);
  http("GET", "/api/params", cookie, NULL);
  CHECK("API with session cookie", status(200) && has("Rack 4"));
  http("GET", "/api/params", cookie2, NULL);
  CHECK("cookie among other cookies", status(200));
  http("GET", "/api/params", "Cookie: pdnm_session=0123456789abcdef0123456789abcdef\r\n", NULL);
  CHECK("foreign token refused", status(401));
  http("GET", "/api/params", "X-Other: pdnm_session=x\r\n", NULL);
  CHECK("token outside the cookie header ignored", status(401));
  http("POST", "/api/set", cookie, "sys.label=Rack%205");
  CHECK("set with session", status(200) && strcmp(g_label, "Rack 5") == 0);
  http("GET", "/api/auth", cookie, NULL);
  CHECK("auth state: logged in", has("\"authenticated\":true"));
  http("GET", "/metrics", cookie, NULL);
  CHECK("metrics with session", status(200) && has("pdnode_info"));

  /* Basic authentication of the metrics. */
  snprintf(basic, sizeof basic, "Authorization: Basic %s\r\n", argv[1]);
  http("GET", "/metrics", basic, NULL);
  CHECK("metrics with Basic password", status(200) && has("pdnode_info"));
  http("GET", "/metrics", basic, NULL);
  CHECK("metrics with Basic password, repeated", status(200));
  snprintf(basic, sizeof basic, "Authorization: Basic %s\r\n", argv[2]);
  http("GET", "/metrics", basic, NULL);
  CHECK("metrics with wrong Basic password", status(401));
  g_now += CFG_AUTH_FAIL_DELAY_MS + 1;

  /* Password change, session expiry and logout. */
  http("POST", "/api/auth/password", cookie, "current=nope&new=another%20pass9");
  CHECK("change needs the current password", status(403) && has("\"name\":\"current\""));
  g_now += CFG_AUTH_FAIL_DELAY_MS + 1;
  http("POST", "/api/auth/password", cookie, "current=long%20password1&new=another%20pass9");
  CHECK("password changed", status(200));
  http("GET", "/api/params", cookie, NULL);
  CHECK("sessions end with the password change", status(401));
  http("POST", "/api/login", NULL, "password=long%20password1");
  CHECK("old password no longer works", status(401));
  g_now += CFG_AUTH_FAIL_DELAY_MS + 1;
  http("POST", "/api/login", NULL, "password=another%20pass9");
  p = strstr(g_resp, "Set-Cookie: pdnm_session=");
  memcpy(token, p ? p + 25 : "", 32);
  snprintf(cookie, sizeof cookie, "Cookie: pdnm_session=%s\r\n", token);
  http("GET", "/api/params", cookie, NULL);
  CHECK("login with the new password", status(200));
  g_uptime += CFG_AUTH_SESSION_IDLE_S + 1;
  http("GET", "/api/params", cookie, NULL);
  CHECK("session expired after the idle time", status(401));
  http("POST", "/api/login", NULL, "password=another%20pass9");
  p = strstr(g_resp, "Set-Cookie: pdnm_session=");
  memcpy(token, p ? p + 25 : "", 32);
  snprintf(cookie, sizeof cookie, "Cookie: pdnm_session=%s\r\n", token);
  http("POST", "/api/logout", cookie, NULL);
  CHECK("logout", status(200) && has("Max-Age=0"));
  http("GET", "/api/params", cookie, NULL);
  CHECK("session ended by logout", status(401));

  {
    /* A header line of nearly 3000 characters. */
    static char big[3000];

    memset(big, 'a', sizeof big - 1);
    memcpy(big, "X-Big: ", 7);
    big[sizeof big - 3] = '\r';
    big[sizeof big - 2] = '\n';
    http("GET", "/api/params", big, NULL);
    CHECK("oversized header", status(431));
  }
  printf("failures: %d\n", fails);
  return fails;
}
