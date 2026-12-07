/**
 * @file    test_snmp.c
 * @brief   PC-side test bench of the SNMP agent. The program reads SNMP
 *          requests from standard input, one per line as hexadecimal text,
 *          passes each one to the agent and prints the response as one line
 *          of hexadecimal text. A request that the agent drops gives an empty
 *          line.
 *
 * The checks are in snmp_client.py, which starts this program, builds the
 * requests and decodes the responses.
 *
 * interfaces/snmp/snmp_agent.c is included as source text, so that the test
 * reaches its static function process() and its packet buffers s_rx and
 * s_tx. The parameter registry services/param/param.c is linked unchanged;
 * the parameter table, the configuration and the network are replaced by the
 * stand-ins in this file.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "snmp_agent.c"

/* Stand-ins for the services behind the agent. */

/** Configuration returned by settings_get(); the parameter table of the test writes into it. */
static settings_t g_set = {
  .label = "Rack 3",
  .hostname = "pdnode-mini",
  .snmp_community_ro = "public",
  .snmp_community_rw = "private",
  .can_node_id = 1,
  .snmp_enable = 1,
};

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
 * @brief  Stand-in for the uptime counter: a fixed time.
 * @param  None
 * @return 1234 seconds.
 */
uint32_t bsp_uptime_s(void)
{
  return 1234;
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

/**
 * @brief  Stand-in for the socket layer: no socket is created. The agent task
 *         does not run in this test.
 * @param  a  Address family; not used.
 * @param  b  Socket type; not used.
 * @param  c  Protocol; not used.
 * @return -1.
 */
int lwip_socket(int a, int b, int c)
{
  return -1;
}

/**
 * @brief  Stand-in for the socket layer: binding fails.
 * @param  s  Socket descriptor; not used.
 * @param  a  Local address; not used.
 * @param  l  Size of the address; not used.
 * @return -1.
 */
int lwip_bind(int s, struct sockaddr *a, unsigned l)
{
  return -1;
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
 * @brief  Stand-in for the socket layer: nothing is received.
 * @param  s   Socket descriptor; not used.
 * @param  b   Receives the datagram; not written.
 * @param  l   Size of the buffer; not used.
 * @param  f   Flags; not used.
 * @param  a   Receives the address of the sender; not written.
 * @param  al  Size of the address buffer; not used.
 * @return -1.
 */
int lwip_recvfrom(int s, void *b, size_t l, int f, struct sockaddr *a, socklen_t *al)
{
  return -1;
}

/**
 * @brief  Stand-in for the socket layer: nothing is sent.
 * @param  s   Socket descriptor; not used.
 * @param  b   Datagram; not used.
 * @param  l   Number of bytes; not used.
 * @param  f   Flags; not used.
 * @param  a   Address of the receiver; not used.
 * @param  al  Size of the address; not used.
 * @return 0.
 */
int lwip_sendto(int s, const void *b, size_t l, int f, struct sockaddr *a, socklen_t al)
{
  return 0;
}

/* A parameter table with every parameter type. */

/** Parameter table of the test: every type, per-port, write-only (action) and secret parameters. */
const param_desc_t g_param_table[] = {
  { PARAM_ID(1, 1), "sys.name", "", PARAM_TYPE_STRING, PARAM_FLAG_READ, 0, 0, 0 },
  { PARAM_ID(1, 5), "sys.label", "", PARAM_TYPE_STRING, PARAM_FLAG_RW, 0, 0, 31 },
  { PARAM_ID(1, 12), "sys.reboot", "", PARAM_TYPE_BOOL, PARAM_FLAG_WRITE | PARAM_FLAG_ACTION, 0, 0, 1 },
  { PARAM_ID(2, 2), "in.current", "mA", PARAM_TYPE_I32, PARAM_FLAG_READ, 0, 0, 0 },
  { PARAM_ID(3, 2), "pd.enable", "", PARAM_TYPE_BOOL, PARAM_FLAG_RW, 4, 0, 1 },
  { PARAM_ID(3, 5), "pd.measured_voltage", "mV", PARAM_TYPE_U32, PARAM_FLAG_READ, 4, 0, 0 },
  { PARAM_ID(3, 37), "pd.measured_current", "mA", PARAM_TYPE_I32, PARAM_FLAG_READ, 4, 0, 0 },
  { PARAM_ID(6, 1), "can.node_id", "", PARAM_TYPE_U32, PARAM_FLAG_RW, 0, 1, 127 },
  { PARAM_ID(7, 2), "net.ip", "", PARAM_TYPE_IP4, PARAM_FLAG_RW, 0, 0, 0 },
  { PARAM_ID(8, 1), "snmp.community_ro", "", PARAM_TYPE_STRING, PARAM_FLAG_RW | PARAM_FLAG_SECRET, 0, 1, 23 },
  { PARAM_ID(8, 3), "snmp.enable", "", PARAM_TYPE_BOOL, PARAM_FLAG_RW, 0, 0, 1 },
};
/** Number of entries in g_param_table. */
const size_t g_param_table_count = sizeof(g_param_table) / sizeof(g_param_table[0]);

/** Value of pd.enable, indexed by the instance 1..4; element 0 is not used. */
static uint32_t en[5] = { 0, 1, 1, 0, 1 };
/** Value of net.ip. */
static uint8_t ip[4] = { 192, 168, 0, 100 };

/**
 * @brief  Read a parameter of the test table. sys.label and can.node_id come
 *         from g_set, pd.enable from en, net.ip from ip. pd.measured_voltage is 5000
 *         times the instance, and 3000000000 for instance 4, a value above
 *         the range of a signed 32-bit number. pd.measured_current has no
 *         value, as on the device.
 * @param  d  Parameter description.
 * @param  i  Instance.
 * @param  v  Receives the value.
 * @return PARAM_OK, PARAM_ERR_UNAVAILABLE for pd.measured_current, or
 *         PARAM_ERR_FAILED for a parameter without a value here.
 */
param_status_t param_table_read(const param_desc_t *d, uint8_t i, param_value_t *v)
{
  switch (d->id)
  {
    case PARAM_ID(1, 1):
      strcpy(v->str, "PDNode-Mini");
      break;
    case PARAM_ID(1, 5):
      strcpy(v->str, g_set.label);
      break;
    case PARAM_ID(2, 2):
      v->i32 = -300;
      break;
    case PARAM_ID(3, 2):
      v->u32 = en[i];
      break;
    case PARAM_ID(3, 5):
      v->u32 = (i == 4) ? 3000000000u : 5000u * i;
      break;
    case PARAM_ID(6, 1):
      v->u32 = g_set.can_node_id;
      break;
    case PARAM_ID(7, 2):
      memcpy(v->ip, ip, 4);
      break;
    case PARAM_ID(8, 1):
      strcpy(v->str, "public");
      break;
    case PARAM_ID(8, 3):
      v->u32 = g_set.snmp_enable;
      break;
    case PARAM_ID(3, 37):
      return PARAM_ERR_UNAVAILABLE;
    default:
      return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Write a parameter of the test table: sys.label, pd.enable,
 *         can.node_id, net.ip and snmp.enable are stored.
 * @param  d  Parameter description.
 * @param  i  Instance.
 * @param  v  Value to write.
 * @return PARAM_OK, or PARAM_ERR_ACCESS for any other parameter.
 */
param_status_t param_table_write(const param_desc_t *d, uint8_t i, const param_value_t *v)
{
  switch (d->id)
  {
    case PARAM_ID(1, 5):
      strcpy(g_set.label, v->str);
      break;
    case PARAM_ID(3, 2):
      en[i] = v->u32;
      break;
    case PARAM_ID(6, 1):
      g_set.can_node_id = (uint8_t)v->u32;
      break;
    case PARAM_ID(7, 2):
      memcpy(ip, v->ip, 4);
      break;
    case PARAM_ID(8, 3):
      g_set.snmp_enable = (uint8_t)v->u32;
      break;
    default:
      return PARAM_ERR_ACCESS;
  }
  return PARAM_OK;
}

/**
 * @brief  Read requests from standard input until it ends. Each line is
 *         converted from hexadecimal text into s_rx and processed by the
 *         agent; the response in s_tx is printed as hexadecimal text followed
 *         by a line feed, and the output is flushed so that the client
 *         receives it at once.
 * @param  None
 * @return 0.
 */
int main(void)
{
  static char line[4096];

  while (fgets(line, sizeof(line), stdin))
  {
    size_t n = 0;
    size_t start = 0;
    size_t len;

    for (char *p = line; p[0] && p[1] && p[0] != '\n'; p += 2)
    {
      unsigned b;
      sscanf(p, "%2x", &b);
      s_rx[n++] = (uint8_t)b;
    }
    len = process(n, &start);
    for (size_t i = 0; i < len; i++)
    {
      printf("%02x", s_tx[start + i]);
    }
    printf("\n");
    fflush(stdout);
  }
  return 0;
}
