/**
 * @file    http_server.c
 * @brief   Web interface: HTTP server on LwIP sockets.
 */

#include "http_server.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "CONFIG.h"
#include "auth.h"
#include "diag.h"
#include "fw_update.h"
#include "health.h"
#include "measurement_log.h"
#include "net.h"
#include "param.h"
#include "param_table.h"
#include "settings.h"
#include "syslog.h"
#include "web_assets.h"
#include "FreeRTOS.h"
#include "task.h"

#include "lwip/sockets.h"

/** Request buffer: header, and body of small requests. */
static char s_rx[CFG_HTTP_RX_BUFFER + 1U];
/** Response assembly buffer. */
static char s_tx[CFG_HTTP_TX_BUFFER];
static size_t s_tx_len;
/** Socket of the connection being served; -1 after a send error. */
static int s_sock;
/** Additional header lines of the next response ("Name: value\r\n"), or "". */
static const char *s_extra_header = "";
/** Buffer for a Set-Cookie header line. */
static char s_cookie_header[96];
/** Session token of the request being served (points into s_rx), or NULL. */
static const char *s_session;
/** Credentials of a Basic authorization header (points into s_rx), or NULL. */
static const char *s_basic;

/** Name of the session cookie, including the equals sign. */
#define SESSION_COOKIE  "pdnm_session="

/* ========================================================================== */
/* Output                                                                     */
/* ========================================================================== */

/**
 * @brief  Send a block completely.
 * @param  data  Data.
 * @param  len   Number of bytes.
 * @return None
 */
static void send_all(const void *data, size_t len)
{
  const uint8_t *cursor = data;

  while ((len > 0U) && (s_sock >= 0))
  {
    int sent = lwip_send(s_sock, cursor, len, 0);

    if (sent <= 0)
    {
      /* The client is gone; the rest of the response is discarded. */
      s_sock = -1;
      break;
    }
    cursor += sent;
    len -= (size_t)sent;
  }
}

/**
 * @brief  Send what is collected in the response buffer.
 * @param  None
 * @return None
 */
static void out_flush(void)
{
  send_all(s_tx, s_tx_len);
  s_tx_len = 0U;
}

/**
 * @brief  Declaration of out_printf() with the format attribute, so that the
 *         compiler checks the arguments against the format string.
 * @param  format  printf-style format string.
 * @return None
 */
static void out_printf(const char *format, ...) __attribute__((format(printf, 1, 2)));

/**
 * @brief  Format a text and append it to the response of the current request.
 * @param  format  printf-style format string, followed by its arguments; one
 *                 call must not produce more than 256 characters.
 * @return None
 */
static void out_printf(const char *format, ...)
{
  va_list args;
  int length;

  if ((sizeof(s_tx) - s_tx_len) < 256U)
  {
    out_flush();
  }
  va_start(args, format);
  length = vsnprintf(&s_tx[s_tx_len], sizeof(s_tx) - s_tx_len, format, args);
  va_end(args);
  if (length > 0)
  {
    size_t room = sizeof(s_tx) - s_tx_len - 1U;

    s_tx_len += ((size_t)length < room) ? (size_t)length : room;
  }
}

/**
 * @brief  Append a JSON string with quotes and escaping.
 * @param  text  Text, terminated.
 * @return None
 */
static void out_json_string(const char *text)
{
  out_printf("\"");
  for (; *text != '\0'; text++)
  {
    unsigned char c = (unsigned char)*text;

    if ((c == '"') || (c == '\\'))
    {
      out_printf("\\%c", (char)c);
    }
    else if (c < 0x20U)
    {
      out_printf("\\u%04x", (unsigned)c);
    }
    else
    {
      out_printf("%c", (char)c);
    }
  }
  out_printf("\"");
}

/**
 * @brief  Start a response.
 * @param  status        Status line text, for example "200 OK".
 * @param  content_type  Media type of the body.
 * @return None
 */
static void out_header(const char *status, const char *content_type)
{
  s_tx_len = 0U;
  out_printf("HTTP/1.1 %s\r\nContent-Type: %s\r\nCache-Control: no-store\r\n%sConnection: close\r\n\r\n", status,
             content_type, s_extra_header);
  s_extra_header = "";
}

/**
 * @brief  Send a complete JSON result object.
 * @param  status  Status line text.
 * @param  ok      Value of the "ok" member.
 * @param  error   Error text, or NULL.
 * @param  detail  Additional text (for example the parameter name), or NULL.
 * @return None
 */
static void send_result(const char *status, bool ok, const char *error, const char *detail)
{
  out_header(status, "application/json");
  out_printf("{\"ok\":%s", ok ? "true" : "false");
  if (error != NULL)
  {
    out_printf(",\"error\":");
    out_json_string(error);
  }
  if (detail != NULL)
  {
    out_printf(",\"name\":");
    out_json_string(detail);
  }
  out_printf("}");
  out_flush();
}

/* ========================================================================== */
/* API                                                                        */
/* ========================================================================== */

/**
 * @brief  Append the value of one parameter instance as JSON.
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @return None
 */
static void out_value(const param_desc_t *desc, uint8_t instance)
{
  param_value_t value;
  char text[CFG_PARAM_STR_MAX];

  if (param_get(desc, instance, &value) != PARAM_OK)
  {
    out_printf("null");
    return;
  }
  param_value_to_text(desc, &value, text, sizeof(text));
  if ((desc->type == PARAM_TYPE_STRING) || (desc->type == PARAM_TYPE_IP4))
  {
    out_json_string(text);
  }
  else
  {
    out_printf("%s", text);
  }
}

/**
 * @brief  Find the value of a field in a query string.
 * @param  query  Query string without the question mark, or NULL. A value
 *                that is found is terminated in place.
 * @param  name   Field name followed by "=", for example "p=".
 * @return Value of the field, or NULL when the query does not hold it.
 */
static char *query_value(char *query, const char *name)
{
  size_t len = strlen(name);
  char *item = query;

  while ((item != NULL) && (*item != '\0'))
  {
    char *next = strchr(item, '&');

    if (strncmp(item, name, len) == 0)
    {
      if (next != NULL)
      {
        *next = '\0';
      }
      return item + len;
    }
    item = (next != NULL) ? (next + 1) : NULL;
  }
  return NULL;
}

/**
 * @brief  Read a bounded decimal query field without modifying the query buffer.
 * @param  query  Query text or NULL.
 * @param  name   Field name including equals sign.
 * @param  value  Receives the number, zero when absent.
 * @return false for malformed, duplicate or out-of-range fields.
 */
static bool history_number(const char *query, const char *name, uint64_t *value)
{
  bool found = false;
  size_t len = strlen(name);
  *value = 0U;
  while (query && *query)
  {
    if (strncmp(query, name, len) == 0)
    {
      const char *p = query + len;
      if (found || (*p < '0') || (*p > '9'))
      {
        return false;
      }
      found = true;
      while ((*p >= '0') && (*p <= '9'))
      {
        *value = *value * 10U + (unsigned)(*p++ - '0');
        if (*value > ((uint64_t)UINT32_MAX + 1U) * MEAS_SECTOR_SLOTS)
        {
          return false;
        }
      }
      if (*p && (*p != '&'))
      {
        return false;
      }
    }
    query = strchr(query, '&');
    if (query)
    {
      ++query;
    }
  }
  return true;
}

/**
 * @brief  Format a cursor without requiring newlib-nano 64-bit printf support.
 * @param  value  Cursor to format.
 * @param  text   Output buffer of at least 21 bytes.
 * @return None
 */
static void history_cursor(uint64_t value, char *text)
{
  char reverse[21];
  unsigned count = 0U;
  do
  {
    reverse[count++] = (char)('0' + value % 10U);
    value /= 10U;
  } while (value);
  for (unsigned i = 0U; i < count; ++i)
  {
    text[i] = reverse[count - i - 1U];
  }
  text[count] = '\0';
}

/**
 * @brief  GET history as bounded JSON pages or firmware-converted CSV chunks.
 *         Authentication is checked by serve(). No flash lock covers a send.
 * @param  query  channel=0..6, cursor, end and recent=1 (all numbers).
 * @param  csv    true for the CSV download endpoint.
 * @return None
 */
static void api_history(const char *query, bool csv)
{
  uint64_t channel, cursor, end, recent;
  meas_page_t *page;
  char next_text[21], end_text[21];
  if (!history_number(query, "channel=", &channel) || (channel >= MEAS_CHANNELS) ||
      !history_number(query, "cursor=", &cursor) || !history_number(query, "end=", &end) ||
      !history_number(query, "recent=", &recent) || (recent > 1U) || (end && (cursor > end)))
  {
    send_result("400 Bad Request", false, "invalid history query", NULL);
    return;
  }
  page = pvPortMalloc(sizeof(*page));
  if (!page || !measurement_log_page((uint8_t)channel, cursor, end, recent != 0U, page))
  {
    if (page)
    {
      vPortFree(page);
    }
    send_result("503 Service Unavailable", false, "history busy or unavailable; retry shortly", NULL);
    return;
  }
  history_cursor(page->next, next_text);
  history_cursor(page->end, end_text);
  if (csv)
  {
    char headers[160];
    (void)snprintf(headers, sizeof(headers), "X-History-Next: %s\r\nX-History-End: %s\r\nX-History-Gaps: %lu\r\n",
                   next_text, end_text, (unsigned long)page->gaps);
    s_extra_header = headers;
    out_header("200 OK", "text/csv; charset=utf-8");
    if (!cursor)
    {
      out_printf("timestamp,boot_id,uptime_s,voltage_V,current_A,power_W\r\n");
    }
    for (unsigned i = 0U; (i < page->count) && (s_sock >= 0); ++i)
    {
      char row[128];
      (void)meas_record_csv(&page->records[i], row, sizeof(row));
      out_printf("%s", row);
    }
  }
  else
  {
    out_header("200 OK", "application/json");
    out_printf("{\"next\":%s,\"end\":%s,\"boot\":%lu,\"now\":%lu,\"dropped\":%lu,\"errors\":%lu,\"gaps\":%lu,\"records\":[",
               next_text, end_text, (unsigned long)page->boot, (unsigned long)page->now_s,
               (unsigned long)page->dropped, (unsigned long)page->errors, (unsigned long)page->gaps);
    for (unsigned i = 0U; (i < page->count) && (s_sock >= 0); ++i)
    {
      const meas_record_t *r = &page->records[i];
      out_printf("%s[%lu,%lu,", i ? "," : "", (unsigned long)r->boot, (unsigned long)r->uptime_s);
      if (r->values.valid & MEAS_VOLTAGE)
      {
        out_printf("%lu", (unsigned long)r->values.voltage_mv);
      }
      else
      {
        out_printf("null");
      }
      out_printf(",");
      if (r->values.valid & MEAS_CURRENT)
      {
        out_printf("%ld", (long)r->values.current_ma);
      }
      else
      {
        out_printf("null");
      }
      out_printf(",");
      if (r->values.valid & MEAS_POWER)
      {
        out_printf("%lu", (unsigned long)r->values.power_mw);
      }
      else
      {
        out_printf("null");
      }
      out_printf("]");
    }
    out_printf("]}");
  }
  vPortFree(page);
  out_flush();
}

/**
 * @brief  Check a parameter name against the selection of a request.
 *
 * A selection holds lists separated by ";". A list is a group name, a dot and
 * item names separated by ",", for example "in.voltage,current;pd.name,contract_*".
 * An item that ends with "*" selects every item that starts with the text in
 * front of it.
 *
 * @param  filter  Selection, or NULL for all parameters.
 * @param  name    Parameter name: group, dot, item.
 * @return true when the parameter is selected.
 */
static bool filter_match(const char *filter, const char *name)
{
  const char *dot = strchr(name, '.');
  const char *list = filter;
  const char *item_name;
  size_t group_len;

  if (filter == NULL)
  {
    return true;
  }
  if (dot == NULL)
  {
    return false;
  }
  group_len = (size_t)(dot - name);
  item_name = dot + 1;

  while (*list != '\0')
  {
    size_t list_len = strcspn(list, ";");

    if ((list_len > group_len) && (list[group_len] == '.') && (strncmp(list, name, group_len) == 0))
    {
      const char *item = &list[group_len + 1U];
      const char *list_end = &list[list_len];

      while (item < list_end)
      {
        size_t len = strcspn(item, ",;");

        if ((len > 0U) && (item[len - 1U] == '*'))
        {
          if (strncmp(item_name, item, len - 1U) == 0)
          {
            return true;
          }
        }
        else if ((strlen(item_name) == len) && (strncmp(item_name, item, len) == 0))
        {
          return true;
        }
        item += len;
        if (*item == ',')
        {
          item++;
        }
      }
    }
    list += list_len;
    if (*list == ';')
    {
      list++;
    }
  }
  return false;
}

/**
 * @brief  GET /api/params[?p=<selection>]: values of the readable parameters.
 * @param  filter  Selection of the request, see filter_match(), or NULL for
 *                 all parameters.
 * @return None
 */
static void api_params(const char *filter)
{
  bool first_member = true;

  out_header("200 OK", "application/json");
  out_printf("{");
  for (size_t i = 0U; i < param_count(); i++)
  {
    const param_desc_t *desc = param_at(i);
    uint8_t first;
    uint8_t last;

    if (((desc->flags & PARAM_FLAG_READ) == 0U) || !filter_match(filter, desc->name))
    {
      continue;
    }
    out_printf("%s\"%s\":", first_member ? "" : ",", desc->name);
    first_member = false;

    param_instances(desc, &first, &last);
    if (desc->count == 0U)
    {
      out_value(desc, 0U);
    }
    else
    {
      out_printf("[");
      for (uint8_t instance = first; instance <= last; instance++)
      {
        out_printf("%s", (instance == first) ? "" : ",");
        out_value(desc, instance);
      }
      out_printf("]");
    }
  }
  out_printf("}");
  out_flush();
}

/**
 * @brief  GET /api/meta[?p=<selection>]: descriptions of the parameters.
 * @param  filter  Selection of the request, see filter_match(), or NULL for
 *                 all parameters.
 * @return None
 */
static void api_meta(const char *filter)
{
  bool first_member = true;

  out_header("200 OK", "application/json");
  out_printf("[");
  for (size_t i = 0U; i < param_count(); i++)
  {
    const param_desc_t *desc = param_at(i);

    if (!filter_match(filter, desc->name))
    {
      continue;
    }
    out_printf("%s{\"name\":\"%s\",\"id\":%u,\"unit\":\"%s\",\"type\":%u,\"flags\":%u,\"count\":%u,\"min\":%ld,"
               "\"max\":%ld}",
               first_member ? "" : ",", desc->name, (unsigned)desc->id, desc->unit, (unsigned)desc->type,
               (unsigned)desc->flags, (unsigned)desc->count, (long)desc->min, (long)desc->max);
    first_member = false;
  }
  out_printf("]");
  out_flush();
}

/**
 * @brief  GET /api/registers?dev=<device>: register read-out of a device for
 *         the diagnostics. Devices: pd1..pd<n>, pac, phy (see diag.h).
 *
 * Response: {"dev":"<device>","regs":[[address,value],...]}; the value of a
 * register that could not be read is null.
 *
 * @param  query  Query string of the request, or NULL.
 * @return None
 */
static void api_registers(const char *query)
{
  diag_device_t device;
  const char *name = ((query != NULL) && (strncmp(query, "dev=", 4U) == 0)) ? &query[4] : NULL;
  uint8_t count;

  if (!diag_device_parse(name, &device))
  {
    send_result("400 Bad Request", false, "unknown device", NULL);
    return;
  }
  count = diag_register_count(&device);
  out_header("200 OK", "application/json");
  out_printf("{\"dev\":");
  out_json_string(name);
  out_printf(",\"regs\":[");
  for (uint8_t position = 0U; position < count; position++)
  {
    uint8_t address = diag_register_address(&device, position);
    uint16_t value = 0U;

    if (diag_register_read(&device, address, &value))
    {
      out_printf("%s[%u,%u]", (position == 0U) ? "" : ",", (unsigned)address, (unsigned)value);
    }
    else
    {
      out_printf("%s[%u,null]", (position == 0U) ? "" : ",", (unsigned)address);
    }
  }
  out_printf("]}");
  out_flush();
}

/**
 * @brief  Tell whether the Prometheus endpoint is switched on (net.metrics).
 * @param  None
 * @return true when /metrics is served.
 */
static bool metrics_enabled(void)
{
  const settings_t *settings = settings_lock();
  bool enabled = (settings->metrics_enable != 0U);

  settings_unlock(false);
  return enabled;
}

/**
 * @brief  GET /api/log
 * @param  None
 * @return None
 */
static void api_log(void)
{
  uint32_t count = syslog_count();
  bool first = true;

  out_header("200 OK", "application/json");
  out_printf("[");
  for (uint32_t i = 0U; i < count; i++)
  {
    syslog_entry_t entry;

    if (syslog_read(i, &entry))
    {
      out_printf("%s{\"seq\":%lu,\"t\":%lu,\"level\":%u,\"text\":", first ? "" : ",", (unsigned long)entry.sequence,
                 (unsigned long)entry.uptime_s, (unsigned)entry.level);
      out_json_string(entry.text);
      out_printf("}");
      first = false;
    }
  }
  out_printf("]");
  out_flush();
}

/**
 * @brief  Decode a URL-encoded string in place.
 * @param  text  String, terminated.
 * @return None
 */
static void url_decode(char *text)
{
  char *out = text;

  for (const char *in = text; *in != '\0'; in++)
  {
    if (*in == '+')
    {
      *out = ' ';
    }
    else if ((*in == '%') && (in[1] != '\0') && (in[2] != '\0'))
    {
      char hex[3] = { in[1], in[2], '\0' };

      *out = (char)strtoul(hex, NULL, 16);
      in += 2;
    }
    else
    {
      *out = *in;
    }
    out++;
  }
  *out = '\0';
}

/**
 * @brief  POST /api/set
 * @param  body  Body "name=value&name=value", terminated; modified.
 * @return None
 */
static void api_set(char *body)
{
  char *save = NULL;

  for (char *pair = strtok_r(body, "&", &save); pair != NULL; pair = strtok_r(NULL, "&", &save))
  {
    char *value = strchr(pair, '=');
    const param_desc_t *desc;
    uint8_t instance = 0U;
    param_status_t status;

    if (value == NULL)
    {
      send_result("400 Bad Request", false, "name=value expected", pair);
      return;
    }
    *value = '\0';
    value++;
    url_decode(pair);
    url_decode(value);

    desc = param_by_name(pair, &instance);
    status = (desc != NULL) ? param_set_text(desc, instance, value) : PARAM_ERR_UNKNOWN;
    if (status != PARAM_OK)
    {
      send_result("400 Bad Request", false, param_status_text(status), pair);
      return;
    }
  }
  send_result("200 OK", true, NULL, NULL);
}

/**
 * @brief  POST /api/fw/upload: stream the body into the firmware store.
 * @param  body         Part of the body that arrived with the header.
 * @param  body_len     Number of bytes in body.
 * @param  content_len  Value of the Content-Length header.
 * @return None
 */
static void api_fw_upload(const char *body, size_t body_len, size_t content_len)
{
  fw_result_t result = fw_update_begin((uint32_t)content_len);
  size_t done = 0U;

  if (result != FW_OK)
  {
    send_result((result == FW_ERR_BUSY) ? "409 Conflict" : "400 Bad Request", false, fw_result_text(result), NULL);
    return;
  }
  if (body_len > content_len)
  {
    body_len = content_len;
  }
  if (body_len > 0U)
  {
    result = fw_update_write((const uint8_t *)body, (uint32_t)body_len);
    done = body_len;
  }
  while ((result == FW_OK) && (done < content_len))
  {
    size_t want = content_len - done;
    int got;

    if (want > CFG_HTTP_RX_BUFFER)
    {
      want = CFG_HTTP_RX_BUFFER;
    }
    got = lwip_recv(s_sock, s_rx, want, 0);
    if (got <= 0)
    {
      /* Connection lost or idle for too long. */
      fw_update_abort();
      return;
    }
    result = fw_update_write((const uint8_t *)s_rx, (uint32_t)got);
    done += (size_t)got;
  }
  if (result == FW_OK)
  {
    result = fw_update_finish();
  }
  if (result == FW_OK)
  {
    send_result("200 OK", true, NULL, NULL);
  }
  else
  {
    send_result("400 Bad Request", false, fw_result_text(result), NULL);
  }
}

/* ========================================================================== */
/* Prometheus metrics                                                         */
/* ========================================================================== */

/** Conversion of a parameter unit into the unit of the metric. */
typedef struct
{
  const char *unit;    /**< Unit in the parameter table. */
  const char *suffix;  /**< Suffix of the metric name. */
  bool        milli;   /**< true = the metric is the parameter value / 1000. */
} metric_unit_t;

/** Prometheus metrics use base units. */
static const metric_unit_t s_metric_units[] =
{
  { "mV",     "_volts",   true  },
  { "mA",     "_amperes", true  },
  { "mW",     "_watts",   true  },
  { "ms",     "_seconds", true  },
  { "s",      "_seconds", false },
  { "%",      "_percent", false },
  { "Mbit/s", "_mbps",    false },
  { "ppm",    "_ppm",     false },
  { "B",      "_bytes",   false },
  { "bit/s",  "_bits_per_second", false },
  { "permille", "_permille", false },
};

/**
 * @brief  Check whether a text ends with a given suffix.
 * @param  text    Text.
 * @param  suffix  Suffix.
 * @return true when text ends with suffix.
 */
static bool ends_with(const char *text, const char *suffix)
{
  size_t text_len = strlen(text);
  size_t suffix_len = strlen(suffix);

  return (text_len >= suffix_len) && (strcmp(&text[text_len - suffix_len], suffix) == 0);
}

/**
 * @brief  GET /metrics: all numeric parameters in the Prometheus text
 *         exposition format. Values are taken from the parameter registry,
 *         i.e. from the last measurement cycle; nothing is measured here.
 *
 * Metric name: "pdnode_" + parameter name with "_" instead of "." + unit
 * suffix. Per-port parameters carry the label port, firmware slots the label
 * slot, calibration channels the label channel, the records of the health
 * flags the label flag (bit number + 1) and task values the label task.
 * Event, frame and similar counters are of type counter (suffix "_total"),
 * everything else is a gauge. A value that is not available is left out; it
 * is never reported as 0.
 * @param  None
 * @return None
 */
static void api_metrics(void)
{
  static const char *const identity[] = { "sys.name", "sys.vendor", "sys.hw_version", "sys.fw_version", "sys.serial",
                                          "sys.label" };
  char text[CFG_PARAM_STR_MAX];
  uint32_t health = health_get();

  out_header("200 OK", "text/plain; version=0.0.4; charset=utf-8");

  /* Identity as labels of a constant metric. */
  out_printf("# HELP pdnode_info Device identity.\n# TYPE pdnode_info gauge\npdnode_info{");
  for (size_t i = 0U; i < (sizeof(identity) / sizeof(identity[0])); i++)
  {
    const param_desc_t *desc = param_by_name(identity[i], NULL);

    text[0] = '\0';
    if (desc != NULL)
    {
      (void)param_get_text(desc, 0U, text, sizeof(text));
    }
    out_printf("%s%s=\"", (i == 0U) ? "" : ",", &identity[i][4]);
    /* Label values: backslash and quote are escaped, control characters are
       left out (the device label is free text). */
    for (const char *c = text; *c != '\0'; c++)
    {
      if ((*c == '"') || (*c == '\\'))
      {
        out_printf("\\%c", *c);
      }
      else if ((unsigned char)*c >= 0x20U)
      {
        out_printf("%c", *c);
      }
      else
      {
        /* Control character. */
      }
    }
    out_printf("\"");
  }
  out_printf("} 1\n");

  /* One sample per health flag. */
  out_printf("# HELP pdnode_health_flag Health flags, 1 = condition present.\n# TYPE pdnode_health_flag gauge\n");
  for (uint32_t bit = 0U; bit < 32U; bit++)
  {
    const char *name = health_flag_name(bit);

    if (name != NULL)
    {
      out_printf("pdnode_health_flag{flag=\"%s\"} %u\n", name, (unsigned)((health >> bit) & 1U));
    }
  }

  for (size_t i = 0U; i < param_count(); i++)
  {
    const param_desc_t *desc = param_at(i);
    const char *suffix = "";
    const char *label = "port";
    char name[80];
    bool milli = false;
    bool counter;
    uint8_t first;
    uint8_t last;
    size_t len;

    if (((desc->flags & PARAM_FLAG_READ) == 0U) || ((desc->flags & (PARAM_FLAG_SECRET | PARAM_FLAG_ACTION)) != 0U) ||
        (desc->type == PARAM_TYPE_STRING) || (desc->type == PARAM_TYPE_IP4))
    {
      continue;
    }
    for (size_t u = 0U; u < (sizeof(s_metric_units) / sizeof(s_metric_units[0])); u++)
    {
      if (strcmp(desc->unit, s_metric_units[u].unit) == 0)
      {
        suffix = s_metric_units[u].suffix;
        milli = s_metric_units[u].milli;
      }
    }
    counter = ends_with(desc->name, "_frames") || ends_with(desc->name, "_events") ||
              ends_with(desc->name, "fault_count") || ends_with(desc->name, "_writes") ||
              ends_with(desc->name, "recoveries") || ends_with(desc->name, "_dropped") ||
              ends_with(desc->name, "c_errors") || ends_with(desc->name, "smbus_errors");
    if (PARAM_GROUP(desc->id) == PG_FW)
    {
      label = "slot";
    }
    else if (PARAM_GROUP(desc->id) == PG_SYS)
    {
      label = (PARAM_ITEM(desc->id) >= 22U) ? "task" : "flag";
    }
    else if (PARAM_GROUP(desc->id) == PG_CAL)
    {
      label = "channel";
    }
    else
    {
      /* Ports. */
    }

    len = (size_t)snprintf(name, sizeof(name), "pdnode_%s%s%s", desc->name, suffix, counter ? "_total" : "");
    for (size_t c = 0U; (c < len) && (c < sizeof(name)); c++)
    {
      if (name[c] == '.')
      {
        name[c] = '_';
      }
    }
    out_printf("# HELP %s Parameter %s.\n# TYPE %s %s\n", name, desc->name, name, counter ? "counter" : "gauge");

    param_instances(desc, &first, &last);
    if (desc->count == 0U)
    {
      first = 0U;
      last = 0U;
    }
    for (uint8_t instance = first; instance <= last; instance++)
    {
      param_value_t value;
      int64_t number;

      if (param_get(desc, instance, &value) != PARAM_OK)
      {
        continue;
      }
      number = (desc->type == PARAM_TYPE_I32) ? (int64_t)value.i32 : (int64_t)value.u32;
      out_printf("%s", name);
      if (desc->count != 0U)
      {
        out_printf("{%s=\"%u\"}", label, (unsigned)instance);
      }
      if (milli)
      {
        uint32_t magnitude = (uint32_t)((number < 0) ? -number : number);

        out_printf(" %s%lu.%03lu\n", (number < 0) ? "-" : "", (unsigned long)(magnitude / 1000U),
                   (unsigned long)(magnitude % 1000U));
      }
      else
      {
        out_printf(" %ld\n", (long)number);
      }
    }
  }
  out_flush();
}

/* ========================================================================== */
/* Authentication                                                             */
/* ========================================================================== */

/**
 * @brief  Decode Base64 text up to the first character that is not part of
 *         the alphabet.
 * @param  text  Base64 text.
 * @param  out   Receives the decoded bytes and a terminator.
 * @param  size  Size of out.
 * @return Number of decoded bytes.
 */
static size_t base64_decode(const char *text, char *out, size_t size)
{
  uint32_t accumulator = 0U;
  uint32_t bits = 0U;
  size_t len = 0U;

  for (; *text != '\0'; text++)
  {
    char c = *text;
    uint32_t value;

    if ((c >= 'A') && (c <= 'Z'))
    {
      value = (uint32_t)(c - 'A');
    }
    else if ((c >= 'a') && (c <= 'z'))
    {
      value = (uint32_t)(c - 'a') + 26U;
    }
    else if ((c >= '0') && (c <= '9'))
    {
      value = (uint32_t)(c - '0') + 52U;
    }
    else if (c == '+')
    {
      value = 62U;
    }
    else if (c == '/')
    {
      value = 63U;
    }
    else
    {
      break;
    }
    accumulator = (accumulator << 6) | value;
    bits += 6U;
    if (bits >= 8U)
    {
      bits -= 8U;
      if ((len + 1U) < size)
      {
        out[len] = (char)((accumulator >> bits) & 0xFFU);
        len++;
      }
    }
  }
  out[len] = '\0';
  return len;
}

/**
 * @brief  Decide whether the request being served may use the API: always
 *         when the password protection is off, otherwise with a valid session
 *         cookie or with the password in a Basic authorization header (any
 *         user name; meant for a metrics scraper).
 * @param  None
 * @return true when the request is authorized.
 */
static bool request_authorized(void)
{
  if (!auth_enabled() || auth_session_valid(s_session))
  {
    return true;
  }
  if (s_basic != NULL)
  {
    char credentials[CFG_AUTH_PASSWORD_MAX + 34U];
    const char *password;

    (void)base64_decode(s_basic, credentials, sizeof(credentials));
    password = strchr(credentials, ':');
    if ((password != NULL) && auth_verify_repeated(password + 1))
    {
      return true;
    }
  }
  return false;
}

/**
 * @brief  Split a form body "name=value&name=value" into decoded fields.
 * @param  body    Body, terminated; modified.
 * @param  names   Receives the field names.
 * @param  values  Receives the field values.
 * @param  max     Size of names and values.
 * @return Number of fields found.
 */
static size_t form_parse(char *body, char *names[], char *values[], size_t max)
{
  char *save = NULL;
  size_t count = 0U;

  for (char *pair = strtok_r(body, "&", &save); (pair != NULL) && (count < max); pair = strtok_r(NULL, "&", &save))
  {
    char *value = strchr(pair, '=');

    if (value != NULL)
    {
      *value = '\0';
      value++;
      url_decode(pair);
      url_decode(value);
      names[count] = pair;
      values[count] = value;
      count++;
    }
  }
  return count;
}

/**
 * @brief  Look up a field of a parsed form.
 * @param  names   Field names.
 * @param  values  Field values.
 * @param  count   Number of fields.
 * @param  name    Wanted field.
 * @return Value of the field, or "" when it is missing.
 */
static const char *form_get(char *names[], char *values[], size_t count, const char *name)
{
  for (size_t i = 0U; i < count; i++)
  {
    if (strcmp(names[i], name) == 0)
    {
      return values[i];
    }
  }
  return "";
}

/**
 * @brief  GET /api/auth: state of the password protection for this client.
 * @param  None
 * @return None
 */
static void api_auth_state(void)
{
  out_header("200 OK", "application/json");
  out_printf("{\"enabled\":%s,\"password_set\":%s,\"authenticated\":%s}", auth_enabled() ? "true" : "false",
             auth_password_is_set() ? "true" : "false", request_authorized() ? "true" : "false");
  out_flush();
}

/**
 * @brief  POST /api/login, body "password=...": open a session and hand the
 *         token to the browser as a cookie.
 * @param  body  Body, terminated; modified.
 * @return None
 */
static void api_login(char *body)
{
  char *names[2];
  char *values[2];
  char token[AUTH_TOKEN_CHARS + 1U];
  size_t count = form_parse(body, names, values, 2U);
  auth_result_t result = auth_login(form_get(names, values, count, "password"), token);

  if (result == AUTH_OK)
  {
    /* HttpOnly: not readable by scripts. SameSite=Strict: not sent with
       requests that other sites trigger. */
    (void)snprintf(s_cookie_header, sizeof(s_cookie_header),
                   "Set-Cookie: " SESSION_COOKIE "%s; Path=/; HttpOnly; SameSite=Strict\r\n", token);
    s_extra_header = s_cookie_header;
    send_result("200 OK", true, NULL, NULL);
  }
  else
  {
    send_result((result == AUTH_ERR_THROTTLED) ? "429 Too Many Requests" : "401 Unauthorized", false,
                auth_result_text(result), NULL);
  }
}

/**
 * @brief  POST /api/logout: end the session of the request.
 * @param  None
 * @return None
 */
static void api_logout(void)
{
  auth_logout(s_session);
  s_extra_header = "Set-Cookie: " SESSION_COOKIE "; Path=/; Max-Age=0\r\n";
  send_result("200 OK", true, NULL, NULL);
}

/**
 * @brief  POST /api/auth/password, body "current=...&new=...": set or change
 *         the password. The current password is required once one exists.
 * @param  body  Body, terminated; modified.
 * @return None
 */
static void api_auth_password(char *body)
{
  char *names[3];
  char *values[3];
  size_t count = form_parse(body, names, values, 3U);
  auth_result_t result = AUTH_OK;

  if (auth_password_is_set())
  {
    result = auth_verify(form_get(names, values, count, "current"));
  }
  if (result != AUTH_OK)
  {
    send_result("403 Forbidden", false, auth_result_text(result), "current");
    return;
  }
  result = auth_set_password(form_get(names, values, count, "new"));
  if (result == AUTH_OK)
  {
    send_result("200 OK", true, NULL, NULL);
  }
  else
  {
    send_result("400 Bad Request", false, auth_result_text(result), "new");
  }
}

/**
 * @brief  POST /api/auth/enable, body "enable=0|1": switch the password
 *         protection.
 * @param  body  Body, terminated; modified.
 * @return None
 */
static void api_auth_enable(char *body)
{
  char *names[2];
  char *values[2];
  size_t count = form_parse(body, names, values, 2U);
  auth_result_t result = auth_set_enabled(form_get(names, values, count, "enable")[0] == '1');

  if (result == AUTH_OK)
  {
    send_result("200 OK", true, NULL, NULL);
  }
  else
  {
    send_result("400 Bad Request", false, auth_result_text(result), NULL);
  }
}

/* ========================================================================== */
/* Connection handling                                                        */
/* ========================================================================== */

/**
 * @brief  Find a header field, ignoring case.
 * @param  header  Request header, terminated.
 * @param  name    Field name including the colon, lower case.
 * @return Start of the value, or NULL.
 */
static const char *find_field(const char *header, const char *name)
{
  size_t name_len = strlen(name);

  for (const char *line = strstr(header, "\r\n"); line != NULL; line = strstr(line, "\r\n"))
  {
    size_t i = 0U;

    line += 2;
    while ((i < name_len) && (line[i] != '\0') &&
           ((char)((((line[i] >= 'A') && (line[i] <= 'Z')) ? (line[i] + ('a' - 'A')) : line[i])) == name[i]))
    {
      i++;
    }
    if (i == name_len)
    {
      const char *value = &line[name_len];

      while (*value == ' ')
      {
        value++;
      }
      return value;
    }
  }
  return NULL;
}

/**
 * @brief  Set the receive timeout of the connection that is served.
 * @param  ms  Timeout in ms.
 * @return None
 */
static void set_recv_timeout(uint32_t ms)
{
  struct timeval timeout;

  timeout.tv_sec = (long)(ms / 1000U);
  timeout.tv_usec = (long)((ms % 1000U) * 1000U);
  (void)lwip_setsockopt(s_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
}

/**
 * @brief  Serve one connection: read the request and send the response.
 * @param  None
 * @return None
 */
static void serve(void)
{
  size_t received = 0U;
  char *header_end = NULL;
  char *method;
  char *path;
  char *save = NULL;
  char *query;
  const char *field;
  char *body;
  size_t body_len;
  size_t content_len = 0U;
  bool accepts_gzip = false;
  bool not_modified = false;

  /* Read until the end of the header. A connection that sends nothing (a
     browser opens spare connections in advance) is given up after
     CFG_HTTP_IDLE_TIMEOUT_MS, so it does not hold the server; once data
     arrives the normal timeout applies. */
  set_recv_timeout(CFG_HTTP_IDLE_TIMEOUT_MS);
  while ((header_end == NULL) && (received < CFG_HTTP_RX_BUFFER))
  {
    int got = lwip_recv(s_sock, &s_rx[received], CFG_HTTP_RX_BUFFER - received, 0);

    if (got <= 0)
    {
      return;
    }
    if (received == 0U)
    {
      set_recv_timeout(CFG_HTTP_RECV_TIMEOUT_MS);
    }
    received += (size_t)got;
    s_rx[received] = '\0';
    header_end = strstr(s_rx, "\r\n\r\n");
  }
  if (header_end == NULL)
  {
    send_result("431 Request Header Fields Too Large", false, "header too large", NULL);
    return;
  }
  body = header_end + 4;
  body_len = received - (size_t)(body - s_rx);
  *header_end = '\0';

  field = find_field(s_rx, "content-length:");
  if (field != NULL)
  {
    content_len = (size_t)strtoul(field, NULL, 10);
  }

  /* Credentials of the request: session cookie or Basic authorization. The
     pointers stay valid until a firmware upload reuses the request buffer. */
  s_session = NULL;
  s_basic = NULL;
  field = find_field(s_rx, "cookie:");
  if (field != NULL)
  {
    const char *line_end = strstr(field, "\r\n");
    const char *cookie = strstr(field, SESSION_COOKIE);

    if ((cookie != NULL) && ((line_end == NULL) || (cookie < line_end)))
    {
      s_session = cookie + (sizeof(SESSION_COOKIE) - 1U);
    }
  }
  field = find_field(s_rx, "accept-encoding:");
  if (field != NULL)
  {
    const char *line_end = strstr(field, "\r\n");
    const char *gzip = strstr(field, "gzip");

    accepts_gzip = (gzip != NULL) && ((line_end == NULL) || (gzip < line_end));
  }
  field = find_field(s_rx, "if-none-match:");
  if (field != NULL)
  {
    const char *line_end = strstr(field, "\r\n");
    const char *tag = strstr(field, g_web_assets_tag);

    not_modified = (tag != NULL) && ((line_end == NULL) || (tag < line_end));
  }
  field = find_field(s_rx, "authorization:");
  if ((field != NULL) && (strncmp(field, "Basic ", 6U) == 0))
  {
    s_basic = field + 6;
  }

  method = strtok_r(s_rx, " ", &save);
  path = strtok_r(NULL, " ", &save);
  if ((method == NULL) || (path == NULL))
  {
    send_result("400 Bad Request", false, "malformed request", NULL);
    return;
  }
  query = strchr(path, '?');
  if (query != NULL)
  {
    *query = '\0';
  }

  if (strcmp(method, "GET") == 0)
  {
    const web_asset_t *asset = web_asset_find(path);
    char *filter = query_value((query != NULL) ? (query + 1) : NULL, "p=");

    if (asset != NULL)
    {
      /* The files of the page hold no device data; the page shows the login
         form when the API answers "401". They are stored gzip-compressed and
         can only be delivered to a client that accepts this encoding. A file
         the browser already holds is not sent again. */
      if (!accepts_gzip)
      {
        send_result("406 Not Acceptable", false, "the page needs a client that accepts gzip", NULL);
      }
      else if (not_modified)
      {
        s_tx_len = 0U;
        out_printf("HTTP/1.1 304 Not Modified\r\nETag: \"%s\"\r\nConnection: close\r\n\r\n", g_web_assets_tag);
        out_flush();
      }
      else
      {
        s_tx_len = 0U;
        out_printf("HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Encoding: gzip\r\nContent-Length: %lu\r\n"
                   "ETag: \"%s\"\r\nCache-Control: %s\r\nConnection: close\r\n\r\n",
                   asset->type, (unsigned long)asset->size, g_web_assets_tag,
                   asset->versioned ? "max-age=31536000, immutable" : "no-cache");
        out_flush();
        send_all(asset->data, asset->size);
      }
    }
    else if (strcmp(path, "/api/auth") == 0)
    {
      api_auth_state();
    }
    else if ((strcmp(path, "/metrics") == 0) && !metrics_enabled())
    {
      send_result("404 Not Found", false, "metrics are switched off", NULL);
    }
    else if (strcmp(path, "/metrics") == 0)
    {
      if (request_authorized())
      {
        api_metrics();
      }
      else
      {
        s_extra_header = "WWW-Authenticate: Basic realm=\"" CFG_DEVICE_NAME "\"\r\n";
        send_result("401 Unauthorized", false, "login required", NULL);
      }
    }
    else if (!request_authorized())
    {
      send_result("401 Unauthorized", false, "login required", NULL);
    }
    else if (strcmp(path, "/api/params") == 0)
    {
      api_params(filter);
    }
    else if (strcmp(path, "/api/meta") == 0)
    {
      api_meta(filter);
    }
    else if (strcmp(path, "/api/log") == 0)
    {
      api_log();
    }
    else if ((strcmp(path, "/api/history") == 0) || (strcmp(path, "/api/history.csv") == 0))
    {
      api_history(query ? query + 1 : NULL, strcmp(path, "/api/history.csv") == 0);
    }
    else if (strcmp(path, "/api/registers") == 0)
    {
      api_registers((query != NULL) ? (query + 1) : NULL);
    }
    else
    {
      send_result("404 Not Found", false, "not found", NULL);
    }
  }
  else if (strcmp(method, "POST") == 0)
  {
    if (strcmp(path, "/api/fw/upload") == 0)
    {
      /* Checked before the body is received: it overwrites the request
         buffer. */
      if (request_authorized())
      {
        api_fw_upload(body, body_len, content_len);
      }
      else
      {
        send_result("401 Unauthorized", false, "login required", NULL);
      }
      return;
    }

    /* The body of every other request has to fit into the request buffer. */
    if (content_len > (CFG_HTTP_RX_BUFFER - (size_t)(body - s_rx)))
    {
      send_result("413 Content Too Large", false, "request too large", NULL);
      return;
    }
    while (body_len < content_len)
    {
      int got = lwip_recv(s_sock, &body[body_len], content_len - body_len, 0);

      if (got <= 0)
      {
        return;
      }
      body_len += (size_t)got;
    }
    body[content_len] = '\0';

    if (strcmp(path, "/api/login") == 0)
    {
      api_login(body);
    }
    else if (strcmp(path, "/api/logout") == 0)
    {
      api_logout();
    }
    else if (!request_authorized())
    {
      send_result("401 Unauthorized", false, "login required", NULL);
    }
    else if (strcmp(path, "/api/set") == 0)
    {
      api_set(body);
    }
    else if (strcmp(path, "/api/auth/password") == 0)
    {
      api_auth_password(body);
    }
    else if (strcmp(path, "/api/auth/enable") == 0)
    {
      api_auth_enable(body);
    }
    else
    {
      send_result("404 Not Found", false, "not found", NULL);
    }
  }
  else
  {
    send_result("405 Method Not Allowed", false, "method not allowed", NULL);
  }
}

/**
 * @brief  Task function of the web server. Never returns.
 * @param  argument  Not used.
 * @return None
 */
void http_server_task(void *argument)
{
  struct sockaddr_in address;
  int listener = -1;

  (void)argument;

  /* The network task brings up the stack. */
  while (!net_is_started())
  {
    vTaskDelay(pdMS_TO_TICKS(200U));
  }

  for (;;)
  {
    struct timeval timeout;
    int client;

    if (listener < 0)
    {
      listener = lwip_socket(AF_INET, SOCK_STREAM, 0);
      (void)memset(&address, 0, sizeof(address));
      address.sin_family = AF_INET;
      address.sin_port = lwip_htons(CFG_HTTP_PORT);
      address.sin_addr.s_addr = INADDR_ANY;
      if ((listener < 0) || (lwip_bind(listener, (struct sockaddr *)&address, sizeof(address)) < 0) ||
          (lwip_listen(listener, CFG_HTTP_BACKLOG) < 0))
      {
        if (listener >= 0)
        {
          (void)lwip_close(listener);
          listener = -1;
        }
        vTaskDelay(pdMS_TO_TICKS(1000U));
        continue;
      }
    }

    client = lwip_accept(listener, NULL, NULL);
    if (client < 0)
    {
      (void)lwip_close(listener);
      listener = -1;
      continue;
    }

    timeout.tv_sec = (long)(CFG_HTTP_RECV_TIMEOUT_MS / 1000U);
    timeout.tv_usec = (long)((CFG_HTTP_RECV_TIMEOUT_MS % 1000U) * 1000U);
    (void)lwip_setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    (void)lwip_setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

    s_sock = client;
    s_tx_len = 0U;
    serve();
    (void)lwip_shutdown(client, SHUT_WR);
    (void)lwip_close(client);
  }
}
