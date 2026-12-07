/**
 * @file    usba_ports.c
 * @brief   Rear USB-A power ports.
 */

#include "usba_ports.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "CONFIG.h"
#include "bsp_gpio.h"
#include "bsp_system.h"
#include "calibration.h"
#include "fault_recovery.h"
#include "health.h"
#include "syslog.h"
#include "FreeRTOS.h"
#include "semphr.h"

/** Failed measurements in a row after which the PAC1720 counts as missing. */
#define MONITOR_MISS_LIMIT  3U

/** Enable output of each port. */
static const bsp_signal_t s_enable_signal[CFG_USBA_PORT_COUNT] = { BSP_SIG_USBA1_ENABLE, BSP_SIG_USBA2_ENABLE };
/** Fault input of each port. */
static const bsp_signal_t s_fault_signal[CFG_USBA_PORT_COUNT] = { BSP_SIG_USBA1_FAULT, BSP_SIG_USBA2_FAULT };

/** Port states. */
static usba_port_info_t s_ports[CFG_USBA_PORT_COUNT];
/** Fault recovery of the ports; written by the polling task only. */
static fault_recovery_t s_recovery[CFG_USBA_PORT_COUNT];
/** Clearing of the fault requested, protected by s_mutex. */
static bool s_clear_request[CFG_USBA_PORT_COUNT];
/** true = the monitor configuration of the port has to be written. */
static bool s_config_dirty[CFG_USBA_PORT_COUNT];
/** true = the last attempt to write the configuration failed (already logged). */
static bool s_config_failed[CFG_USBA_PORT_COUNT];
/** VSENSE sampling register the port was configured with. */
static uint8_t s_sense_config[CFG_USBA_PORT_COUNT];
/** true while the PAC1720 answers. */
static bool s_monitor_ok;
/** Failed measurements in a row. */
static uint8_t s_monitor_misses;
/** bsp_millis() of the last attempt to contact or configure the PAC1720. */
static uint32_t s_retry_ms;
/** Limit status registers 04h and 05h as read by the last pass. */
static uint8_t s_limit_raw[2];
/** bsp_millis() of the last pass in which the port was off; the limits are
 *  evaluated CFG_USBA_LIMIT_SETTLE_MS after the port was switched on. */
static uint32_t s_on_since_ms[CFG_USBA_PORT_COUNT];
/** Mutex protecting the data above, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;

/**
 * @brief  Create the data mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void usba_ports_init(void)
{
  s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_storage);
}

/**
 * @brief  State a port takes at start-up.
 * @param  behaviour  ::port_startup_t of the port.
 * @param  last       State stored when the port was last switched.
 * @return true = port on.
 */
static bool startup_state(uint8_t behaviour, bool last)
{
  if (behaviour == (uint8_t)PORT_STARTUP_OFF)
  {
    return false;
  }
  if (behaviour == (uint8_t)PORT_STARTUP_ON)
  {
    return true;
  }
  return last;
}

/**
 * @brief  Set the enable outputs according to the start-up behaviour of each
 *         port and detect the PAC1720. Called once from the power task.
 * @param  None
 * @return true when the PAC1720 answered.
 */
bool usba_ports_start(void)
{
  settings_t *settings = settings_edit();
  uint8_t mask = 0U;
  bool changed;

  for (uint8_t i = 0U; i < CFG_USBA_PORT_COUNT; i++)
  {
    bool enable = startup_state(settings->usba_startup[i], ((settings->usba_enable_mask >> i) & 1U) != 0U);

    bsp_gpio_set(s_enable_signal[i], enable);
    if (enable)
    {
      mask |= (uint8_t)(1U << i);
    }
    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_ports[i].enabled = enable;
    s_config_dirty[i] = true;
    (void)xSemaphoreGive(s_mutex);
  }
  changed = (settings->usba_enable_mask != mask);
  settings->usba_enable_mask = mask;
  settings_unlock(changed);

  s_monitor_ok = pac1720_identify();
  s_retry_ms = bsp_millis();
  health_set(HEALTH_POWER_MONITOR, !s_monitor_ok);
  if (!s_monitor_ok)
  {
    syslog_write(SYSLOG_ERROR, "USB-A: PAC1720 not found");
  }
  return s_monitor_ok;
}

/**
 * @brief  Try to contact a missing PAC1720 again. At most one attempt per
 *         CFG_USBA_MONITOR_RETRY_MS.
 * @param  None
 * @return None
 */
static void monitor_recover(void)
{
  uint32_t now = bsp_millis();

  if ((now - s_retry_ms) < CFG_USBA_MONITOR_RETRY_MS)
  {
    return;
  }
  s_retry_ms = now;
  if (pac1720_identify())
  {
    s_monitor_ok = true;
    s_monitor_misses = 0U;
    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
    for (uint8_t i = 0U; i < CFG_USBA_PORT_COUNT; i++)
    {
      s_config_dirty[i] = true;
    }
    (void)xSemaphoreGive(s_mutex);
    syslog_write(SYSLOG_INFO, "USB-A: PAC1720 answers again");
  }
}

/**
 * @brief  Write the stored monitor configuration of one port to the PAC1720
 *         when that was requested.
 * @param  index  Port index 0..CFG_USBA_PORT_COUNT-1.
 * @return None
 */
static void config_step(uint8_t index)
{
  pac1720_channel_config_t config;
  const settings_t *settings;
  bool dirty;
  bool ok;

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  dirty = s_config_dirty[index];
  (void)xSemaphoreGive(s_mutex);
  if (!dirty)
  {
    return;
  }

  settings = settings_lock();
  (void)usba_ports_config_from_settings(settings, (uint8_t)(index + 1U), &config);
  settings_unlock(false);

  ok = pac1720_configure(index, CFG_PAC_SHUNT_UOHM, &config);

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  if (ok)
  {
    s_config_dirty[index] = false;
    s_sense_config[index] = (uint8_t)((config.current_sample_time << 4) | (config.current_averaging << 2) |
                                      config.current_range);
  }
  s_ports[index].config_applied = ok;
  (void)xSemaphoreGive(s_mutex);

  if (!ok && !s_config_failed[index])
  {
    syslog_write(SYSLOG_WARNING, "USB-A port %u: monitor configuration not accepted", (unsigned)(index + 1U));
  }
  s_config_failed[index] = !ok;
}

/**
 * @brief  Run the fault recovery of one port: a fault of the load switch
 *         switches the output off; the stored settings decide when it is
 *         switched on again.
 * @param  index    Port index.
 * @param  enabled  Requested state of the port.
 * @param  fault    Level of the fault input.
 * @return None
 */
static void recovery_step(uint8_t index, bool enabled, bool fault)
{
  fault_recovery_t *recovery = &s_recovery[index];
  fault_recovery_config_t config;
  const settings_t *settings = settings_lock();
  unsigned port = (unsigned)index + 1U;
  uint8_t before = recovery->state;
  bool on;

  config.mode = settings->usba_fault_recovery[index];
  config.retry_limit = settings->usba_fault_retry_limit[index];
  config.retry_delay_s = settings->usba_fault_retry_delay_s[index];
  settings_unlock(false);

  on = fault_recovery_step(recovery, &config, enabled && fault, bsp_millis());
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  on = on && s_ports[index].enabled;
  (void)xSemaphoreGive(s_mutex);
  if (bsp_gpio_get(s_enable_signal[index]) != on)
  {
    bsp_gpio_set(s_enable_signal[index], on);
  }

  if (recovery->state == before)
  {
    return;
  }
  switch (recovery->state)
  {
    case FAULT_RECOVERY_WAITING:
      syslog_write(SYSLOG_WARNING, "USB-A port %u: fault, output off, retry %u in %u s", port,
                   (unsigned)recovery->retries + 1U, (unsigned)config.retry_delay_s);
      break;
    case FAULT_RECOVERY_LATCHED:
      syslog_write(SYSLOG_ERROR, "USB-A port %u: fault, output off until the fault is cleared", port);
      break;
    default:
      syslog_write(SYSLOG_INFO, "USB-A port %u: output on again after a fault, retry %u", port,
                   (unsigned)recovery->retries);
      break;
  }
}

/**
 * @brief  Append the cause of one port to a health flag cause text, for
 *         example "USBA-Port1 current above limit".
 * @param  text   Cause text of HEALTH_DETAIL_MAX bytes; extended, cut when full.
 * @param  index  Port index.
 * @param  cause  Cause of the port.
 * @return None
 */
static void detail_append(char *text, uint8_t index, const char *cause)
{
  size_t used = strlen(text);

  if (used < (HEALTH_DETAIL_MAX - 1U))
  {
    (void)snprintf(&text[used], HEALTH_DETAIL_MAX - used, "%sUSBA-Port%u %s", (used > 0U) ? "; " : "",
                   (unsigned)(index + 1U), cause);
  }
}

/**
 * @brief  Text of the first violated limit of a port.
 * @param  status  PAC1720_LIMIT_x bits of the port, not 0.
 * @return Constant text.
 */
static const char *limit_cause(uint8_t status)
{
  if ((status & PAC1720_LIMIT_CURRENT_HIGH) != 0U)
  {
    return "current above limit";
  }
  if ((status & PAC1720_LIMIT_CURRENT_LOW) != 0U)
  {
    return "current below limit";
  }
  if ((status & PAC1720_LIMIT_VOLTAGE_HIGH) != 0U)
  {
    return "voltage above limit";
  }
  return "voltage below limit";
}

/**
 * @brief  Compare the reported values of a port with its warning limits.
 *         The values are the ones the interfaces report: calibrated voltage
 *         and corrected current magnitude, so a lower current limit of 0 is
 *         never undershot by the measurement offset.
 * @param  index        Port index.
 * @param  measurement  Reported voltage and current of the port.
 * @return PAC1720_LIMIT_x bits of the violated limits whose kind is enabled
 *         in settings_t::usba_alert_enable.
 */
static uint8_t limit_check(uint8_t index, const pac1720_measurement_t *measurement)
{
  const settings_t *settings = settings_lock();
  uint8_t kinds = settings->usba_alert_enable[index];
  uint8_t status = 0U;

  if ((kinds & 0x01U) != 0U)
  {
    if (measurement->voltage_mv > settings->usba_voltage_high_mv[index])
    {
      status |= PAC1720_LIMIT_VOLTAGE_HIGH;
    }
    if (measurement->voltage_mv < settings->usba_voltage_low_mv[index])
    {
      status |= PAC1720_LIMIT_VOLTAGE_LOW;
    }
  }
  if ((kinds & 0x02U) != 0U)
  {
    if (measurement->current_ma > settings->usba_current_high_ma[index])
    {
      status |= PAC1720_LIMIT_CURRENT_HIGH;
    }
    if (measurement->current_ma < settings->usba_current_low_ma[index])
    {
      status |= PAC1720_LIMIT_CURRENT_LOW;
    }
  }
  settings_unlock(false);
  return status;
}

/**
 * @brief  One pass over both ports: read the fault inputs, keep the monitor
 *         configured, read measurements, check the warning limits of the
 *         ports that have been on for CFG_USBA_LIMIT_SETTLE_MS, keep the
 *         limit status registers of the monitor for the register read-out,
 *         try to contact a missing PAC1720 again, and update the health
 *         flags. Called periodically from the power task.
 * @param  None
 * @return None
 */
void usba_ports_poll(void)
{
  uint8_t limits[PAC1720_CHANNEL_COUNT] = { 0U, 0U };
  uint8_t limit_raw[2] = { 0U, 0U };
  bool limits_ok;
  bool any_fault = false;
  bool any_limit = false;
  char fault_text[HEALTH_DETAIL_MAX] = "";
  char limit_text[HEALTH_DETAIL_MAX] = "";

  if (!s_monitor_ok)
  {
    monitor_recover();
  }
  limits_ok = s_monitor_ok && pac1720_read_limit_status(limits, limit_raw);

  for (uint8_t i = 0U; i < CFG_USBA_PORT_COUNT; i++)
  {
    pac1720_measurement_t measurement = { 0U, 0, 0U, 0U };
    bool enabled;
    bool fault = bsp_gpio_get(s_fault_signal[i]);
    bool output_active = bsp_gpio_get(s_enable_signal[i]);
    bool meas_ok;
    uint8_t limit_status;

    if (s_monitor_ok)
    {
      config_step(i);
    }
    meas_ok = s_monitor_ok && pac1720_measure(i, CFG_PAC_SHUNT_UOHM, &measurement);

    if (s_monitor_ok)
    {
      if (meas_ok)
      {
        s_monitor_misses = 0U;
      }
      else if (++s_monitor_misses >= MONITOR_MISS_LIMIT)
      {
        s_monitor_ok = false;
        s_retry_ms = bsp_millis();
        syslog_write(SYSLOG_ERROR, "USB-A: PAC1720 does not answer");
      }
      else
      {
        /* Tolerated miss. */
      }
    }

    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
    enabled = s_ports[i].enabled;
    if (s_clear_request[i])
    {
      s_clear_request[i] = false;
      fault_recovery_clear(&s_recovery[i]);
    }
    /* A device that was reset holds its power-on sampling configuration. */
    if (meas_ok && !s_config_dirty[i] && (measurement.sense_config != s_sense_config[i]))
    {
      s_config_dirty[i] = true;
      s_ports[i].config_applied = false;
    }
    (void)xSemaphoreGive(s_mutex);

    if (meas_ok)
    {
      int32_t voltage = calibration_apply((cal_channel_t)((uint32_t)CAL_USBA1_VOLTAGE + (2U * i)),
                                          (int32_t)measurement.voltage_mv);

      measurement.voltage_mv = (voltage > 0) ? (uint32_t)voltage : 0U;
      if (enabled)
      {
        /* Board-specific offset caused by the series resistors in the sense
           lines, see CFG_PAC_CURRENT_OFFSET_MA. */
        measurement.current_ma += CFG_PAC_CURRENT_OFFSET_MA;
        measurement.current_ma = calibration_apply((cal_channel_t)((uint32_t)CAL_USBA1_CURRENT + (2U * i)),
                                                   measurement.current_ma);
        /* Reported as a magnitude: the sign only reflects the orientation
           of the sense lines. */
        if (measurement.current_ma < 0)
        {
          measurement.current_ma = -measurement.current_ma;
        }
      }
      else
      {
        measurement.current_ma = 0;
      }
    }
    recovery_step(i, enabled, fault);
    if (!enabled)
    {
      s_on_since_ms[i] = bsp_millis();
    }
    limit_status = (meas_ok && enabled && ((bsp_millis() - s_on_since_ms[i]) >= CFG_USBA_LIMIT_SETTLE_MS))
                   ? limit_check(i, &measurement) : 0U;
    any_fault = any_fault || (enabled && (fault || (s_recovery[i].state != (uint8_t)FAULT_RECOVERY_IDLE)));
    any_limit = any_limit || (enabled && (limit_status != 0U));
    if (enabled && fault)
    {
      detail_append(fault_text, i, "overload, power switch fault");
    }
    else if (enabled && (s_recovery[i].state != (uint8_t)FAULT_RECOVERY_IDLE))
    {
      detail_append(fault_text, i, "off after a fault");
    }
    else
    {
      /* No fault on this port. */
    }
    if (enabled && (limit_status != 0U))
    {
      detail_append(limit_text, i, limit_cause(limit_status));
    }

    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
    if (fault && !s_ports[i].fault)
    {
      s_ports[i].fault_events++;
    }
    if ((limit_status != 0U) && (s_ports[i].limit_status == 0U))
    {
      s_ports[i].limit_events++;
    }
    s_ports[i].fault = fault;
    s_ports[i].fault_state = s_recovery[i].state;
    s_ports[i].fault_retries = s_recovery[i].retries;
    s_ports[i].output_active = output_active;
    s_ports[i].limit_status = limit_status;
    s_ports[i].meas_valid = meas_ok;
    if (meas_ok)
    {
      s_ports[i].meas_ms = bsp_millis();
      s_ports[i].voltage_mv = measurement.voltage_mv;
      s_ports[i].current_ma = measurement.current_ma;
      s_ports[i].full_scale_ma = measurement.full_scale_ma;
      s_ports[i].power_mw = (measurement.current_ma > 0)
                            ? (uint32_t)(((uint64_t)measurement.voltage_mv * (uint64_t)measurement.current_ma) / 1000U)
                            : 0U;
    }
    (void)xSemaphoreGive(s_mutex);
  }

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  if (limits_ok)
  {
    s_limit_raw[0] = limit_raw[0];
    s_limit_raw[1] = limit_raw[1];
  }
  (void)xSemaphoreGive(s_mutex);

  health_set(HEALTH_POWER_MONITOR, !s_monitor_ok);
  if (any_fault)
  {
    health_set_detail(HEALTH_USBA_FAULT, fault_text);
  }
  if (any_limit)
  {
    health_set_detail(HEALTH_USBA_LIMIT, limit_text);
  }
  health_set(HEALTH_USBA_FAULT, any_fault);
  health_set(HEALTH_USBA_LIMIT, any_limit);
}

/**
 * @brief  Number of rear USB-A power ports.
 * @param  None
 * @return Port count.
 */
uint8_t usba_ports_count(void)
{
  return (uint8_t)CFG_USBA_PORT_COUNT;
}

/**
 * @brief  Copy the state of one port.
 * @param  port  Port number 1..usba_ports_count().
 * @param  out   Receives the state.
 * @return true when the port exists.
 */
bool usba_ports_get(uint8_t port, usba_port_info_t *out)
{
  if ((out == NULL) || (port < 1U) || (port > CFG_USBA_PORT_COUNT))
  {
    return false;
  }
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  *out = s_ports[port - 1U];
  (void)xSemaphoreGive(s_mutex);
  return true;
}

/**
 * @brief  Switch a port on or off and store the new state in the settings.
 * @param  port    Port number 1..usba_ports_count().
 * @param  enable  true = port enabled.
 * @return true when the port exists.
 */
bool usba_ports_set_enable(uint8_t port, bool enable)
{
  settings_t *settings;
  uint8_t bit;
  uint8_t mask;

  if ((port < 1U) || (port > CFG_USBA_PORT_COUNT))
  {
    return false;
  }
  bit = (uint8_t)(1U << (port - 1U));
  bsp_gpio_set(s_enable_signal[port - 1U], enable);

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_ports[port - 1U].enabled = enable;
  s_clear_request[port - 1U] = true;
  (void)xSemaphoreGive(s_mutex);

  settings = settings_edit();
  mask = (uint8_t)(enable ? (settings->usba_enable_mask | bit) : (settings->usba_enable_mask & (uint8_t)~bit));
  if (mask != settings->usba_enable_mask)
  {
    settings->usba_enable_mask = mask;
    settings_unlock(true);
  }
  else
  {
    settings_unlock(false);
  }
  syslog_write(SYSLOG_INFO, "USB-A port %u %s", (unsigned)port, enable ? "enabled" : "disabled");
  return true;
}

/**
 * @brief  Clear the fault of a port (manual recovery): the output returns to
 *         the requested state at the next pass and the retry counter starts
 *         at 0. Switching the port with usba_ports_set_enable() does the
 *         same.
 * @param  port  Port number 1..CFG_USBA_PORT_COUNT.
 * @return true when the request was accepted.
 */
bool usba_ports_fault_clear(uint8_t port)
{
  if ((port < 1U) || (port > CFG_USBA_PORT_COUNT))
  {
    return false;
  }
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_clear_request[port - 1U] = true;
  (void)xSemaphoreGive(s_mutex);
  syslog_write(SYSLOG_INFO, "USB-A port %u: fault cleared", (unsigned)port);
  return true;
}

/**
 * @brief  Convert a current limit of the settings into the limit the PAC1720
 *         compares with: the monitor sees the uncorrected reading, which is
 *         CFG_PAC_CURRENT_OFFSET_MA below the reported current, so the limit
 *         is shifted the same way and kept inside the limit register range of
 *         the selected sense range.
 * @param  limit_ma  Limit for the reported current in mA.
 * @param  range     Sense range code of the port.
 * @return Limit for the uncorrected reading in mA.
 */
static int32_t raw_current_limit(int32_t limit_ma, uint8_t range)
{
  int32_t raw = limit_ma - CFG_PAC_CURRENT_OFFSET_MA;
  int32_t top = pac1720_current_limit_ma(127, range, CFG_PAC_SHUNT_UOHM);
  int32_t bottom = pac1720_current_limit_ma(-128, range, CFG_PAC_SHUNT_UOHM);

  if (raw > top)
  {
    return top;
  }
  return (raw < bottom) ? bottom : raw;
}

/**
 * @brief  Build the PAC1720 channel configuration of a port from the
 *         settings. The current limits are converted for the uncorrected
 *         reading the monitor compares with, see raw_current_limit().
 * @param  settings  Configuration to read.
 * @param  port      Port number 1..usba_ports_count().
 * @param  config    Receives the channel configuration.
 * @return true when the port exists.
 */
bool usba_ports_config_from_settings(const settings_t *settings, uint8_t port, pac1720_channel_config_t *config)
{
  uint8_t index;

  if ((settings == NULL) || (config == NULL) || (port < 1U) || (port > CFG_USBA_PORT_COUNT))
  {
    return false;
  }
  index = (uint8_t)(port - 1U);
  config->current_sample_time = settings->usba_current_sample_time[index];
  config->current_averaging = settings->usba_current_averaging[index];
  config->current_range = settings->usba_current_range[index];
  config->voltage_sample_time = settings->usba_voltage_sample_time[index];
  config->voltage_averaging = settings->usba_voltage_averaging[index];
  config->alert_voltage = (settings->usba_alert_enable[index] & 0x01U) != 0U;
  config->alert_current = (settings->usba_alert_enable[index] & 0x02U) != 0U;
  config->voltage_high_mv = settings->usba_voltage_high_mv[index];
  config->voltage_low_mv = settings->usba_voltage_low_mv[index];
  config->current_high_ma = (int16_t)raw_current_limit(settings->usba_current_high_ma[index], config->current_range);
  config->current_low_ma = (int16_t)raw_current_limit(settings->usba_current_low_ma[index], config->current_range);
  return true;
}

/**
 * @brief  Request that the stored monitor configuration of a port is written
 *         to the PAC1720. The write is done by usba_ports_poll().
 * @param  port  Port number 1..usba_ports_count().
 * @return true when the port exists.
 */
bool usba_ports_apply_config(uint8_t port)
{
  if ((port < 1U) || (port > CFG_USBA_PORT_COUNT))
  {
    return false;
  }
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_config_dirty[port - 1U] = true;
  (void)xSemaphoreGive(s_mutex);
  return true;
}

/**
 * @brief  State of the PAC1720 alert output.
 * @param  None
 * @return true while the alert is asserted.
 */
bool usba_ports_alert(void)
{
  return bsp_gpio_get(BSP_SIG_PAC_ALERT);
}

/**
 * @brief  Communication state of the PAC1720.
 * @param  None
 * @return true while the device answers.
 */
bool usba_ports_monitor_ok(void)
{
  return s_monitor_ok;
}

/**
 * @brief  Read a register of the PAC1720 (diagnostics). The limit status
 *         registers 04h and 05h are returned as read by the last pass,
 *         because the device clears them when they are read.
 * @param  reg    Register address.
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool usba_ports_read_reg(uint8_t reg, uint8_t *value)
{
  if (value == NULL)
  {
    return false;
  }
  if ((reg == PAC1720_REG_HIGH_LIMIT_STATUS) || (reg == PAC1720_REG_LOW_LIMIT_STATUS))
  {
    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
    *value = s_limit_raw[reg - PAC1720_REG_HIGH_LIMIT_STATUS];
    (void)xSemaphoreGive(s_mutex);
    return s_monitor_ok;
  }
  return pac1720_read_reg(reg, value);
}
