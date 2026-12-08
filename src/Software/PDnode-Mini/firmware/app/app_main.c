/**
 * @file    app_main.c
 * @brief   Entry point of the PDNode-Mini application: start-up sequence and
 *          RTOS tasks.
 *
 * Tasks (priorities and stack sizes: CONFIG.h, section B1)
 * | Task       | Function                                                    |
 * |------------|-------------------------------------------------------------|
 * | supervisor | watchdog (refreshed only while the power, CAN, USB and      |
 * |            | network tasks report progress), heartbeat LED, restarts     |
 * | power      | start-up of the power hardware, then cyclic measurement of  |
 * |            | all ports, settings storage, firmware installation          |
 * | can        | CAN protocol (interfaces/can)                               |
 * | usb        | USB role (device/host), memory stick                        |
 * | net        | LwIP and Ethernet bring-up, link supervision                |
 * | http       | web interface (interfaces/http)                             |
 * | snmp       | SNMP agent (interfaces/snmp)                                |
 * | cli        | command line on USB-CDC (interfaces/cli)                    |
 * | measure-log | queued measurement persistence, independent of interfaces |
 *
 * Every task enters itself in the task list of the health service, which
 * reports the free stack of each task; the power, CAN, USB and network tasks
 * are supervised in addition.
 *
 * The existing tasks are allocated statically. The measurement writer and
 * its bounded queue use the existing RTOS heap (see RAM budget). The supervisor and power tasks are
 * created before the scheduler starts; the power task creates the others
 * after the stored settings were loaded, because they depend on them.
 */

#include "app_main.h"

#include "CONFIG.h"
#include "at24c256.h"
#include "auth.h"
#include "bsp_adc.h"
#include "bsp_can.h"
#include "bsp_gpio.h"
#include "bsp_heartbeat.h"
#include "bsp_i2c.h"
#include "bsp_smbus.h"
#include "bsp_system.h"
#include "calibration.h"
#include "can_proto.h"
#include "cli.h"
#include "fw_update.h"
#include "health.h"
#include "http_server.h"
#include "identity.h"
#include "measurement_log.h"
#include "net.h"
#include "nvm_store.h"
#include "param_table.h"
#include "pd_ports.h"
#include "power_mon.h"
#include "settings.h"
#include "snmp_agent.h"
#include "syslog.h"
#include "usb_msc.h"
#include "usb_role.h"
#include "usba_ports.h"
#include "w25q128jv.h"

#include "FreeRTOS.h"
#include "task.h"

/** Longest wait for the settings to be stored before a requested restart. */
#define APP_RESTART_WAIT_MS   3000U
/** Period of the link supervision in the network task. */
#define APP_NET_PERIOD_MS     1000U

/** Define stack and control block of a task. */
#define APP_TASK_STORAGE(name, words) \
  static StackType_t  s_##name##_stack[words]; \
  static StaticTask_t s_##name##_tcb

APP_TASK_STORAGE(supervisor, CFG_TASK_SUPERVISOR_STACK);
APP_TASK_STORAGE(power, CFG_TASK_POWER_STACK);
APP_TASK_STORAGE(can, CFG_TASK_CAN_STACK);
APP_TASK_STORAGE(usb, CFG_TASK_USB_STACK);
APP_TASK_STORAGE(net, CFG_TASK_NET_STACK);
APP_TASK_STORAGE(http, CFG_TASK_HTTP_STACK);
APP_TASK_STORAGE(snmp, CFG_TASK_SNMP_STACK);
APP_TASK_STORAGE(cli, CFG_TASK_CLI_STACK);

/** Failed presence checks of the external flash in a row, see peripherals_check(). */
static uint8_t s_flash_misses;

/** Create a task from its storage. */
#define APP_TASK_CREATE(name, function, words, priority) \
  (void)xTaskCreateStatic((function), #name, (words), NULL, (priority), s_##name##_stack, &s_##name##_tcb)

/**
 * @brief  Drive the heartbeat LED: slow cycle in normal operation, fast cycle
 *         while a fault flag is set.
 * @param  None
 * @return None
 */
static void heartbeat_update(void)
{
#if CFG_HEARTBEAT_ENABLE
  uint32_t period = ((health_get() & HEALTH_FAULT_MASK) != 0U) ? CFG_HEARTBEAT_FAULT_PERIOD_MS : CFG_HEARTBEAT_PERIOD_MS;
  uint32_t phase = ((bsp_millis() % period) * 1000U) / period;

#if CFG_HEARTBEAT_PWM_HZ > 0U
  /* Breathing: brightness rises in the first half of the cycle and falls in
     the second. */
  bsp_heartbeat_set((phase < 500U) ? (phase * 2U) : ((1000U - phase) * 2U));
#else
  bsp_heartbeat_set((phase < 500U) ? 1000U : 0U);
#endif
#endif
}

/**
 * @brief  Supervisor task: watchdog, uptime, heartbeat and restart requests.
 * @param  argument  Not used.
 * @return None
 */
static void supervisor_task(void *argument)
{
  uint32_t restart_since = 0U;

  (void)argument;
  health_task_register("supervisor", false);

#if CFG_WATCHDOG_ENABLE
  (void)bsp_watchdog_start();
#endif
#if CFG_HEARTBEAT_ENABLE
  (void)bsp_heartbeat_init();
#endif

  for (;;)
  {
    /* The watchdog is refreshed only while the supervised tasks make
       progress; a stalled task therefore ends in a watchdog reset. */
    if (health_tasks_ok())
    {
      bsp_watchdog_kick();
    }
    (void)bsp_uptime_s();
    heartbeat_update();
    health_stacks_update();

    /* A restart requested over an interface waits until the reply is out
       and the settings are in the EEPROM. */
    if (param_table_reboot_requested())
    {
      if (restart_since == 0U)
      {
        restart_since = bsp_millis() | 1U;
      }
      else if ((!settings_pending() && ((bsp_millis() - restart_since) > 500U)) ||
               ((bsp_millis() - restart_since) > APP_RESTART_WAIT_MS))
      {
        bsp_system_reset();
      }
      else
      {
        /* Keep waiting. */
      }
    }
    vTaskDelay(pdMS_TO_TICKS(CFG_SUPERVISOR_PERIOD_MS));
  }
}

/**
 * @brief  Network task: bring up LwIP and Ethernet, then report link and
 *         address changes.
 * @param  argument  Not used.
 * @return None
 */
static void net_task(void *argument)
{
  bool link = false;
  bool address = false;

  (void)argument;
  health_task_register("net", true);
  (void)net_start();

  for (;;)
  {
    net_status_t status;

    health_task_alive();
    net_get_status(&status);
    if (status.link_up != link)
    {
      link = status.link_up;
      if (link)
      {
        syslog_write(SYSLOG_INFO, "NET: link up, %u Mbit/s %s duplex", (unsigned)status.speed_mbps,
                     status.full_duplex ? "full" : "half");
      }
      else
      {
        syslog_write(SYSLOG_WARNING, "NET: link down");
      }
    }
    if (status.has_address != address)
    {
      address = status.has_address;
      if (address)
      {
        syslog_write(SYSLOG_INFO, "NET: address %u.%u.%u.%u", (unsigned)status.ip[0], (unsigned)status.ip[1],
                     (unsigned)status.ip[2], (unsigned)status.ip[3]);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(APP_NET_PERIOD_MS));
  }
}

/**
 * @brief  USB task: USBX bring-up, role switching and memory stick handling.
 * @param  argument  Not used.
 * @return None
 */
static void usb_task(void *argument)
{
  (void)argument;

  /* Trim the 48 MHz oscillator to the USB start-of-frame signal. */
  health_task_register("usb", true);
  (void)bsp_usb_clock_sync_start();
  (void)usb_role_start();

  for (;;)
  {
    health_task_alive();
    usb_role_process();
    usb_msc_process();
    vTaskDelay(pdMS_TO_TICKS(CFG_USB_POLL_PERIOD_MS));
  }
}

/**
 * @brief  Web server task: enter the task in the task list, then run the web
 *         server.
 * @param  argument  Passed on to http_server_task().
 * @return None
 */
static void http_task(void *argument)
{
  health_task_register("http", false);
  http_server_task(argument);
}

/**
 * @brief  SNMP task: enter the task in the task list, then run the SNMP
 *         agent.
 * @param  argument  Passed on to snmp_agent_task().
 * @return None
 */
static void snmp_task(void *argument)
{
  health_task_register("snmp", false);
  snmp_agent_task(argument);
}

/**
 * @brief  Command line task: enter the task in the task list, then run the
 *         command line.
 * @param  argument  Passed on to cli_task().
 * @return None
 */
static void console_task(void *argument)
{
  health_task_register("cli", false);
  cli_task(argument);
}

/**
 * @brief  Check that the EEPROM and the external flash still answer and
 *         update ::HEALTH_EEPROM and ::HEALTH_EXT_FLASH. The check runs every
 *         CFG_PERIPH_CHECK_PERIOD_MS; calls in between return at once.
 *
 * A flag is set after two failed checks in a row: the EEPROM does not answer
 * during its write cycle, so a single miss can coincide with a write by
 * another task. A flash that is busy with an erase or a program operation of
 * another task (::W25Q_ERR_LOCK) is not counted as a failure.
 *
 * @param  None
 * @return None
 */
static void peripherals_check(void)
{
  static uint32_t last_ms;
  static uint8_t eeprom_misses;
  uint32_t jedec = 0U;
  uint32_t now = bsp_millis();
  w25q_status_t flash;

  if ((last_ms != 0U) && ((now - last_ms) < CFG_PERIPH_CHECK_PERIOD_MS))
  {
    return;
  }
  last_ms = now | 1U;

  if (at24c256_probe())
  {
    eeprom_misses = 0U;
  }
  else if (eeprom_misses < 2U)
  {
    eeprom_misses++;
  }
  else
  {
    /* Already counted twice. */
  }
  health_set(HEALTH_EEPROM, eeprom_misses >= 2U);

  flash = w25q_probe(&jedec);
  if (flash == W25Q_OK)
  {
    s_flash_misses = 0U;
  }
  else if ((flash != W25Q_ERR_LOCK) && (s_flash_misses < 2U))
  {
    s_flash_misses++;
  }
  else
  {
    /* Busy, or already counted twice. */
  }
  health_set(HEALTH_EXT_FLASH, s_flash_misses >= 2U);
}

/**
 * @brief  Power task: start-up of the power hardware and cyclic processing.
 * @param  argument  Not used.
 * @return None
 */
static void power_task(void *argument)
{
  TickType_t wake;
  uint32_t jedec = 0U;
  bool flash_ok;

  (void)argument;
  health_task_register("power", true);

  syslog_write(SYSLOG_INFO, "%s firmware %s, reset cause 0x%02X", CFG_DEVICE_NAME, CFG_FW_VERSION_STRING,
               (unsigned)bsp_reset_cause());

  /* Stored settings first: everything below depends on them. */
  if (!settings_load())
  {
    health_set_detail(HEALTH_SETTINGS, "no valid settings stored, defaults in use");
    health_set(HEALTH_SETTINGS, true);
  }
  (void)identity_load();
  calibration_start();
  (void)auth_load();

  flash_ok = (w25q_probe(&jedec) == W25Q_OK);
  health_set(HEALTH_EXT_FLASH, !flash_ok);
  if (!flash_ok)
  {
    s_flash_misses = 2U;
    syslog_write(SYSLOG_ERROR, "W25Q128JV not found (JEDEC 0x%06lX)", (unsigned long)jedec);
  }

  /* Port enables are applied from the settings. */
  (void)pd_ports_start();
  (void)usba_ports_start();

  /* The remaining tasks use the loaded settings. */
  APP_TASK_CREATE(can, can_proto_task, CFG_TASK_CAN_STACK, CFG_TASK_CAN_PRIO);
  APP_TASK_CREATE(usb, usb_task, CFG_TASK_USB_STACK, CFG_TASK_USB_PRIO);
  APP_TASK_CREATE(net, net_task, CFG_TASK_NET_STACK, CFG_TASK_NET_PRIO);
  APP_TASK_CREATE(http, http_task, CFG_TASK_HTTP_STACK, CFG_TASK_HTTP_PRIO);
  APP_TASK_CREATE(snmp, snmp_task, CFG_TASK_SNMP_STACK, CFG_TASK_SNMP_PRIO);
  APP_TASK_CREATE(cli, console_task, CFG_TASK_CLI_STACK, CFG_TASK_CLI_PRIO);
  (void)measurement_log_start();

  wake = xTaskGetTickCount();
  for (;;)
  {
    health_task_alive();
    power_mon_poll();
    pd_ports_poll();
    usba_ports_poll();
    measurement_log_capture();
    peripherals_check();
    settings_process();
    fw_update_process();
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(CFG_POWER_POLL_PERIOD_MS));
  }
}

/**
 * @brief  Start the application: bring up the board support layer, create the
 *         RTOS tasks and start the FreeRTOS scheduler.
 *
 * Called from main() after mx_system_init() succeeded. Does not return.
 * The test firmware is built from the same sources and brings its own
 * app_main() (test/test_main.c), which takes the place of this one.
 *
 * @param  None
 * @return None
 */
__attribute__((weak)) void app_main(void)
{
  /* Board signals in their safe state, then the objects (mutexes, queues)
     that must exist before the first task runs. */
  bsp_system_init();
  bsp_gpio_init();
  bsp_i2c_init();
  bsp_smbus_init();
  bsp_adc_init();
  bsp_can_init();
  w25q_init();
  usb_role_init();

  syslog_init();
  if (!bsp_system_io_compensation_ready())
  {
    syslog_write(SYSLOG_WARNING, "I/O compensation cell not ready");
  }
  nvm_store_init();
  settings_init();
  auth_init();
  power_mon_init();
  pd_ports_init();
  usba_ports_init();
  fw_update_init();

  APP_TASK_CREATE(supervisor, supervisor_task, CFG_TASK_SUPERVISOR_STACK, CFG_TASK_SUPERVISOR_PRIO);
  APP_TASK_CREATE(power, power_task, CFG_TASK_POWER_STACK, CFG_TASK_POWER_PRIO);

  vTaskStartScheduler();

  /* The scheduler only returns when it could not be started. */
  for (;;)
  {
  }
}
