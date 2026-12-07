/**
 * @file    can_bus.c
 * @brief   CAN bus service: connector supply, termination and controller
 *          supervision.
 */

#include "can_bus.h"

#include <stddef.h>

#include "CONFIG.h"
#include "bsp_gpio.h"
#include "bsp_system.h"
#include "health.h"
#include "settings.h"
#include "syslog.h"

/** State of the supply output. */
static bool s_supply;
/** State of the termination output. */
static bool s_termination;
/** true while frames from another CAN device arrive. */
static volatile bool s_peer_detected;
/** Receive counter at the last supervision pass. */
static uint32_t s_rx_frames_seen;
/** Time of the last received frame. */
static uint32_t s_last_rx_ms;
/** Number of bus-off recoveries started since start-up. */
static uint32_t s_recoveries;
/** true = the stored bit rates could not be set; the generated bit timing is in use. */
static bool s_bitrate_fallback;

/**
 * @brief  Drive the indicator of the CAN connector: on while a CAN device is
 *         detected, blinking while only the connector supply is on, otherwise
 *         off. Detection has priority over the supply indication.
 * @param  None
 * @return None
 */
static void update_indicator(void)
{
  bool on = false;

  if (s_peer_detected)
  {
    on = true;
  }
  else if (s_supply)
  {
    on = ((bsp_millis() / CFG_CAN_INDICATOR_BLINK_MS) % 2U) == 0U;
  }
  else
  {
    /* Off. */
  }
  bsp_gpio_set(BSP_SIG_CAN_INDICATOR, on);
}

/**
 * @brief  Apply the stored supply and termination states and the stored bit
 *         rates, then start the CAN controller. Called once from the CAN task.
 * @param  None
 * @return true when the controller was started.
 */
bool can_bus_start(void)
{
  const settings_t *settings = settings_lock();
  uint32_t nominal = settings->can_nominal_bitrate;
  uint32_t data = settings->can_data_bitrate;
  bool started;

  s_supply = (settings->can_supply != 0U);
  s_termination = (settings->can_termination != 0U);
  settings_unlock(false);
  bsp_gpio_set(BSP_SIG_CAN_SUPPLY, s_supply);
  bsp_gpio_set(BSP_SIG_CAN_TERMINATION, s_termination);

  /* Stored bit rates replace the generated bit timing; 0 keeps it. */
  if (((nominal != 0U) || (data != 0U)) && !bsp_can_set_bitrates(nominal, data))
  {
    s_bitrate_fallback = true;
    syslog_write(SYSLOG_ERROR, "CAN: bit rates %lu / %lu bit/s cannot be set, generated bit timing in use",
                 (unsigned long)nominal, (unsigned long)data);
  }

  started = bsp_can_start();
  if (!started)
  {
    syslog_write(SYSLOG_ERROR, "CAN: controller could not be started");
  }
  return started;
}

/**
 * @brief  Switch the supply on the CAN connector and store the state.
 * @param  on  true = supply on.
 * @return None
 */
void can_bus_set_supply(bool on)
{
  settings_t *settings;
  bool changed;

  bsp_gpio_set(BSP_SIG_CAN_SUPPLY, on);
  s_supply = on;
  settings = settings_edit();
  changed = (settings->can_supply != (on ? 1U : 0U));
  settings->can_supply = on ? 1U : 0U;
  settings_unlock(changed);
  syslog_write(SYSLOG_INFO, "CAN supply %s", on ? "on" : "off");
}

/**
 * @brief  Connect or disconnect the bus termination and store the state.
 * @param  on  true = termination connected.
 * @return None
 */
void can_bus_set_termination(bool on)
{
  settings_t *settings;
  bool changed;

  bsp_gpio_set(BSP_SIG_CAN_TERMINATION, on);
  s_termination = on;
  settings = settings_edit();
  changed = (settings->can_termination != (on ? 1U : 0U));
  settings->can_termination = on ? 1U : 0U;
  settings_unlock(changed);
  syslog_write(SYSLOG_INFO, "CAN termination %s", on ? "on" : "off");
}

/**
 * @brief  State of the connector supply output.
 * @param  None
 * @return true when the supply is switched on.
 */
bool can_bus_supply(void)
{
  return s_supply;
}

/**
 * @brief  State of the termination output.
 * @param  None
 * @return true when the termination is connected.
 */
bool can_bus_termination(void)
{
  return s_termination;
}

/**
 * @brief  Level of the connector supply output read back from the pin.
 * @param  None
 * @return true when the pin drives the supply on.
 */
bool can_bus_supply_actual(void)
{
  return bsp_gpio_get(BSP_SIG_CAN_SUPPLY);
}

/**
 * @brief  Level of the termination output read back from the pin.
 * @param  None
 * @return true when the pin connects the termination.
 */
bool can_bus_termination_actual(void)
{
  return bsp_gpio_get(BSP_SIG_CAN_TERMINATION);
}

/**
 * @brief  Number of bus-off recoveries started since start-up.
 * @param  None
 * @return Recovery count.
 */
uint32_t can_bus_recoveries(void)
{
  return s_recoveries;
}

/**
 * @brief  Result of applying the stored bit rates at start-up.
 * @param  None
 * @return true when the stored bit rates could not be set and the generated
 *         bit timing is in use instead.
 */
bool can_bus_bitrate_fallback(void)
{
  return s_bitrate_fallback;
}

/**
 * @brief  Supervise the controller: update the bus-off health flag, restart
 *         communication after a bus-off, detect CAN devices and drive the
 *         indicator of the CAN connector. Called periodically from the
 *         CAN task.
 * @param  status  Receives the controller state. May be NULL.
 * @return None
 */
void can_bus_supervise(bsp_can_status_t *status)
{
  bsp_can_status_t local;

  bsp_can_get_status(&local);
  health_set(HEALTH_CAN_BUS_OFF, local.bus_off);

  /* A CAN device is present while frames keep arriving from the bus. */
  if (local.rx_frames != s_rx_frames_seen)
  {
    s_rx_frames_seen = local.rx_frames;
    s_last_rx_ms = bsp_millis();
    s_peer_detected = true;
  }
  else if ((bsp_millis() - s_last_rx_ms) > CFG_CAN_PEER_TIMEOUT_MS)
  {
    s_peer_detected = false;
  }
  else
  {
    /* Within the detection time. */
  }
  update_indicator();
  if (local.bus_off)
  {
    /* Rejoin the bus; the controller waits for the recovery sequence
       (129 x 11 recessive bits) before it transmits again. */
    if (bsp_can_recover())
    {
      s_recoveries++;
    }
  }
  if (status != NULL)
  {
    *status = local;
  }
}

/**
 * @brief  Presence of another CAN device. A device counts as detected while
 *         frames from the bus were received within CFG_CAN_PEER_TIMEOUT_MS.
 * @param  None
 * @return true while a CAN device is detected.
 */
bool can_bus_peer_detected(void)
{
  return s_peer_detected;
}
