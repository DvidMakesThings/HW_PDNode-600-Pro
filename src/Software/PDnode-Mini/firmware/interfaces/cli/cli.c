/**
 * @file    cli.c
 * @brief   Command line interface on the USB-CDC console.
 */

#include "cli.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "CONFIG.h"
#include "auth.h"
#include "bsp_system.h"
#include "calibration.h"
#include "diag.h"
#include "identity.h"
#include "param.h"
#include "param_table.h"
#include "pd_ports.h"
#include "syslog.h"
#include "usb_cdc.h"
#include "FreeRTOS.h"
#include "task.h"

/** Line being typed. */
static char s_line[CFG_CLI_LINE_MAX];
static size_t s_line_len;
/** Output assembly buffer. */
static char s_out[CFG_CLI_TX_BUFFER];
/** Last character received, to treat CR LF as one line end. */
static char s_last_char;

/**
 * @brief  Declaration of cli_printf() with the format attribute, so that the
 *         compiler checks the arguments against the format string.
 * @param  format  printf-style format string.
 * @return None
 */
static void cli_printf(const char *format, ...) __attribute__((format(printf, 1, 2)));

/**
 * @brief  Format a text and send it to the console.
 *
 * The text is assembled in s_out and handed to the USB CDC service. Output
 * longer than the buffer is cut at the buffer size.
 *
 * @param  format  printf-style format string, followed by its arguments.
 * @return None
 */
static void cli_printf(const char *format, ...)
{
  va_list args;
  int length;

  va_start(args, format);
  length = vsnprintf(s_out, sizeof(s_out), format, args);
  va_end(args);

  if (length > 0)
  {
    size_t count = ((size_t)length < sizeof(s_out)) ? (size_t)length : (sizeof(s_out) - 1U);

    (void)usb_cdc_write((const uint8_t *)s_out, count);
  }
}

/**
 * @brief  Print one instance of a parameter as "name[.n] = value unit".
 * @param  desc      Parameter.
 * @param  instance  Instance number.
 * @return None
 */
static void print_param(const param_desc_t *desc, uint8_t instance)
{
  char text[CFG_PARAM_STR_MAX];
  char name[40];
  param_status_t status;

  if (desc->count == 0U)
  {
    (void)snprintf(name, sizeof(name), "%s", desc->name);
  }
  else
  {
    (void)snprintf(name, sizeof(name), "%s.%u", desc->name, (unsigned)instance);
  }

  if ((desc->flags & PARAM_FLAG_READ) == 0U)
  {
    cli_printf("%-24s (action)\r\n", name);
    return;
  }
  status = param_get_text(desc, instance, text, sizeof(text));
  if (status == PARAM_OK)
  {
    cli_printf("%-24s = %s %s%s\r\n", name, text, desc->unit, ((desc->flags & PARAM_FLAG_WRITE) != 0U) ? "  [rw]" : "");
  }
  else
  {
    cli_printf("%-24s : %s\r\n", name, param_status_text(status));
  }
}

/**
 * @brief  Print all instances of a parameter.
 * @param  desc  Parameter.
 * @return None
 */
static void print_param_all(const param_desc_t *desc)
{
  uint8_t first;
  uint8_t last;

  param_instances(desc, &first, &last);
  for (uint8_t instance = first; instance <= last; instance++)
  {
    print_param(desc, instance);
  }
}

/**
 * @brief  Command "list [prefix]".
 * @param  prefix  Name prefix, or NULL for all parameters.
 * @return None
 */
static void cmd_list(const char *prefix)
{
  size_t prefix_len = (prefix != NULL) ? strlen(prefix) : 0U;

  for (size_t i = 0U; i < param_count(); i++)
  {
    const param_desc_t *desc = param_at(i);

    if ((prefix_len == 0U) || (strncmp(desc->name, prefix, prefix_len) == 0))
    {
      print_param_all(desc);
    }
  }
}

/**
 * @brief  Command "get <name>".
 * @param  name  Parameter name, optionally with instance.
 * @return None
 */
static void cmd_get(const char *name)
{
  uint8_t instance = 0U;
  const param_desc_t *desc = (name != NULL) ? param_by_name(name, &instance) : NULL;

  if (desc == NULL)
  {
    cli_printf("unknown parameter\r\n");
  }
  else if ((desc->count != 0U) && (instance == 0U))
  {
    print_param_all(desc);
  }
  else
  {
    print_param(desc, instance);
  }
}

/**
 * @brief  Command "set <name> <value>".
 * @param  name   Parameter name, optionally with instance.
 * @param  value  New value as text.
 * @return None
 */
static void cmd_set(const char *name, const char *value)
{
  uint8_t instance = 0U;
  const param_desc_t *desc = ((name != NULL) && (value != NULL)) ? param_by_name(name, &instance) : NULL;

  if (desc == NULL)
  {
    cli_printf("usage: set <name> <value>\r\n");
    return;
  }
  cli_printf("%s\r\n", param_status_text(param_set_text(desc, instance, value)));
}

/**
 * @brief  Command "log": print the event log, oldest entry first.
 * @param  None
 * @return None
 */
static void cmd_log(void)
{
  static const char level[] = { 'I', 'W', 'E' };
  uint32_t count = syslog_count();

  for (uint32_t i = 0U; i < count; i++)
  {
    syslog_entry_t entry;

    if (syslog_read(i, &entry))
    {
      cli_printf("%5lu %7lus %c %s\r\n", (unsigned long)entry.sequence, (unsigned long)entry.uptime_s,
                 ((unsigned)entry.level < sizeof(level)) ? level[entry.level] : '?', entry.text);
    }
  }
}

/**
 * @brief  Command "pdreg <port> <reg>".
 * @param  port_text  Port number as text.
 * @param  reg_text   Register address as text.
 * @return None
 */
static void cmd_pdreg(const char *port_text, const char *reg_text)
{
  uint8_t value = 0U;

  if ((port_text == NULL) || (reg_text == NULL))
  {
    cli_printf("usage: pdreg <port> <reg>\r\n");
  }
  else if (pd_ports_read_reg((uint8_t)strtoul(port_text, NULL, 0), (uint8_t)strtoul(reg_text, NULL, 0), &value))
  {
    cli_printf("0x%02X\r\n", (unsigned)value);
  }
  else
  {
    cli_printf("read failed\r\n");
  }
}

/**
 * @brief  Command "regs <device>": print the registers of a USB-PD
 *         controller (pd1..pd<n>), the PAC1720 (pac) or the Ethernet PHY
 *         (phy).
 * @param  name  Device name as text.
 * @return None
 */
static void cmd_regs(const char *name)
{
  diag_device_t device;
  uint8_t count;

  if (!diag_device_parse(name, &device))
  {
    cli_printf("usage: regs pd<port> | pac | phy\r\n");
    return;
  }
  count = diag_register_count(&device);
  for (uint8_t position = 0U; position < count; position++)
  {
    uint8_t address = diag_register_address(&device, position);
    uint16_t value = 0U;

    if (diag_register_read(&device, address, &value))
    {
      cli_printf("0x%02X = 0x%0*X\r\n", (unsigned)address, (device.kind == (uint8_t)DIAG_KIND_PHY) ? 4 : 2,
                 (unsigned)value);
    }
    else
    {
      cli_printf("0x%02X : read failed\r\n", (unsigned)address);
    }
  }
}

/**
 * @brief  Write 1 to an action parameter.
 * @param  name  Parameter name.
 * @return None
 */
static void do_action(const char *name)
{
  cli_printf("%s\r\n", param_status_text(param_set_text(param_by_name(name, NULL), 0U, "1")));
}

/**
 * @brief  Command "auth on|off|status": password protection of the web
 *         interface.
 * @param  mode  "on", "off" or "status"; NULL is taken as "status".
 * @return None
 */
static void cmd_auth(const char *mode)
{
  if ((mode != NULL) && ((strcmp(mode, "on") == 0) || (strcmp(mode, "off") == 0)))
  {
    cli_printf("%s\r\n", auth_result_text(auth_set_enabled(strcmp(mode, "on") == 0)));
  }
  else if ((mode == NULL) || (strcmp(mode, "status") == 0))
  {
    cli_printf("protection %s, password %s\r\n", auth_enabled() ? "on" : "off",
               auth_password_is_set() ? "set" : "not set");
  }
  else
  {
    cli_printf("usage: auth on|off|status\r\n");
  }
}

/**
 * @brief  Start the hardware test firmware. Needs the activation string
 *         CFG_TEST_MODE_MAGIC and the password of the web interface; without
 *         a password set on the device the command is refused.
 * @param  magic     Activation string.
 * @param  password  Password.
 * @return None
 */
static void cmd_testmode(const char *magic, const char *password)
{
  if ((magic == NULL) || (password == NULL) || (strcmp(magic, CFG_TEST_MODE_MAGIC) != 0))
  {
    cli_printf("usage: testmode <activation string> <password>\r\n");
  }
  else if (!auth_password_is_set())
  {
    cli_printf("refused: no password has been set\r\n");
  }
  else if (!auth_verify_repeated(password))
  {
    cli_printf("refused: wrong password\r\n");
  }
  else
  {
    cli_printf("starting the test firmware\r\n");
    syslog_write(SYSLOG_WARNING, "test firmware requested on the USB serial port");
    vTaskDelay(pdMS_TO_TICKS(200U));
    bsp_system_start_test_firmware();
  }
}

/**
 * @brief  Command "mfg": manufacturing data, kept across factory resets.
 *         "mfg hwrev <revision>" stores the hardware revision in the factory
 *         information, "mfg calstore" stores the active calibration as the
 *         factory calibration.
 * @param  what  Sub-command.
 * @param  args  Remaining arguments; may be NULL.
 * @return None
 */
static void cmd_mfg(const char *what, char *args)
{
  if ((what != NULL) && (strcmp(what, "calstore") == 0))
  {
    cli_printf("%s\r\n", calibration_store_factory() ? "ok" : "failed");
  }
  else if ((what != NULL) && (strcmp(what, "hwrev") == 0) && (args != NULL))
  {
    cli_printf("%s\r\n", identity_store_revision(args) ? "ok" : "failed");
  }
  else
  {
    cli_printf("usage: mfg hwrev <revision> | mfg calstore\r\n");
  }
}

/**
 * @brief  Execute the line in s_line.
 * @param  None
 * @return None
 */
static void execute(void)
{
  char *save = NULL;
  char *command = strtok_r(s_line, " \t", &save);
  char *arg1 = strtok_r(NULL, " \t", &save);
  char *arg2 = (arg1 != NULL) ? save : NULL;

  /* The second argument is the rest of the line, so that a label may
     contain spaces. */
  while ((arg2 != NULL) && ((*arg2 == ' ') || (*arg2 == '\t')))
  {
    arg2++;
  }
  if ((arg2 != NULL) && (*arg2 == '\0'))
  {
    arg2 = NULL;
  }

  if (command == NULL)
  {
    /* Empty line. */
  }
  else if (strcmp(command, "help") == 0)
  {
    cli_printf("help | status | list [prefix] | get <name> | set <name> <value>\r\n"
               "log | save | reboot | factory | pdreg <port> <reg> | regs pd<port>|pac|phy\r\n"
               "passwd <new password> | auth on|off|status\r\n"
               "mfg hwrev <revision> | mfg calstore\r\n"
               "testmode <activation string> <password>\r\n"
               "names: <group>.<item>[.<port>], see \"list\"\r\n");
  }
  else if (strcmp(command, "status") == 0)
  {
    cmd_list("sys.");
    cmd_list("in.");
    cmd_get("pd.enable");
    cmd_get("pd.attached");
    cmd_get("pd.measured_voltage");
    cmd_get("pd.contract_voltage");
    cmd_get("pd.contract_power");
    cmd_list("usba.");
    cmd_list("net.active");
  }
  else if (strcmp(command, "list") == 0)
  {
    cmd_list(arg1);
  }
  else if (strcmp(command, "get") == 0)
  {
    cmd_get(arg1);
  }
  else if (strcmp(command, "set") == 0)
  {
    cmd_set(arg1, arg2);
  }
  else if (strcmp(command, "log") == 0)
  {
    cmd_log();
  }
  else if (strcmp(command, "save") == 0)
  {
    do_action("sys.save");
  }
  else if (strcmp(command, "testmode") == 0)
  {
    cmd_testmode(arg1, arg2);
  }
  else if (strcmp(command, "reboot") == 0)
  {
    do_action("sys.reboot");
  }
  else if (strcmp(command, "factory") == 0)
  {
    do_action("sys.factory_reset");
  }
  else if (strcmp(command, "pdreg") == 0)
  {
    cmd_pdreg(arg1, arg2);
  }
  else if (strcmp(command, "regs") == 0)
  {
    cmd_regs(arg1);
  }
  else if (strcmp(command, "passwd") == 0)
  {
    /* The USB port needs physical access: no current password is asked. */
    if (arg1 == NULL)
    {
      cli_printf("usage: passwd <new password>\r\n");
    }
    else if (arg2 != NULL)
    {
      /* Arguments are separated by spaces, so a password with spaces would
         be cut short without notice. */
      cli_printf("a password with spaces can only be set on the web page\r\n");
    }
    else
    {
      cli_printf("%s\r\n", auth_result_text(auth_set_password(arg1)));
    }
  }
  else if (strcmp(command, "auth") == 0)
  {
    cmd_auth(arg1);
  }
  else if (strcmp(command, "mfg") == 0)
  {
    cmd_mfg(arg1, arg2);
  }
  else
  {
    cli_printf("unknown command, try \"help\"\r\n");
  }
}

/**
 * @brief  Process one received character: line editing and execution.
 * @param  c  Character.
 * @return None
 */
static void input(char c)
{
  if ((c == '\r') || (c == '\n'))
  {
    if ((c == '\n') && (s_last_char == '\r'))
    {
      /* Second half of CR LF. */
    }
    else
    {
      cli_printf("\r\n");
      s_line[s_line_len] = '\0';
      execute();
      s_line_len = 0U;
      cli_printf("> ");
    }
  }
  else if ((c == '\b') || (c == 0x7F))
  {
    if (s_line_len > 0U)
    {
      s_line_len--;
      cli_printf("\b \b");
    }
  }
  else if ((c >= 0x20) && (c < 0x7F) && (s_line_len < (sizeof(s_line) - 1U)))
  {
    s_line[s_line_len] = c;
    s_line_len++;
    cli_printf("%c", c);
  }
  else
  {
    /* Other control characters are ignored. */
  }
  s_last_char = c;
}

/**
 * @brief  Task function of the command line interface. Never returns.
 * @param  argument  Not used.
 * @return None
 */
void cli_task(void *argument)
{
  static uint8_t rx[64];

  (void)argument;
  for (;;)
  {
    size_t count;

    if (!usb_cdc_connected())
    {
      s_line_len = 0U;
      vTaskDelay(pdMS_TO_TICKS(100U));
      continue;
    }
    /* Blocks until the PC sends something or the port is disconnected. */
    count = usb_cdc_read(rx, sizeof(rx));
    if (count == 0U)
    {
      vTaskDelay(pdMS_TO_TICKS(20U));
    }
    for (size_t i = 0U; i < count; i++)
    {
      input((char)rx[i]);
    }
  }
}
