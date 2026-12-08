/**
 * @file    usba_ports.h
 * @brief   Rear USB-A power ports: AP22653 load switches (enable, fault) and
 *          PAC1720 voltage and current monitoring.
 *
 * Port numbers are 1-based. Port n uses PAC1720 channel n.
 *
 * All electrical values of these ports are measurements of the PAC1720; a
 * USB-A port has no negotiated contract.
 *
 * Monitor configuration. Sampling times, averaging, sense range, limits and
 * the alert mask of each channel are stored in the settings. They are written
 * to the PAC1720 at start-up, after every change (usba_ports_apply_config())
 * and again when the device is found to have lost them.
 *
 * The AP22653 fault inputs are read on every pass, whether or not the
 * PAC1720 answers.
 */

#ifndef USBA_PORTS_H
#define USBA_PORTS_H

#include <stdbool.h>
#include <stdint.h>

#include "pac1720.h"
#include "settings.h"

#ifdef __cplusplus
extern "C" {
#endif

/** State of one USB-A power port. */
typedef struct
{
  bool     enabled;        /**< Requested state of the load switch. */
  bool     output_active;  /**< Level of the enable output read back from the pin. */
  bool     fault;          /**< Load switch reports over-current or over-temperature. */
  bool     meas_valid;     /**< The measurement members hold a measurement. */
  uint32_t meas_ms;        /**< bsp_millis() of the last measurement. */
  uint32_t voltage_mv;     /**< Measured port voltage in mV. */
  int32_t  current_ma;     /**< Measured port current in mA. */
  uint32_t power_mw;       /**< Port power in mW: measured voltage x measured current. */
  uint32_t full_scale_ma;  /**< Current that corresponds to the selected sense range. */
  uint8_t  limit_status;   /**< PAC1720_LIMIT_* bits of the last pass. */
  uint32_t limit_events;   /**< Number of times a limit violation began since start-up. */
  uint32_t fault_events;   /**< Number of times the load switch fault began since start-up. */
  uint8_t  fault_state;    /**< ::fault_recovery_state_t. */
  uint8_t  fault_retries;  /**< Automatic retries since the counter was cleared. */
  bool     config_applied; /**< The PAC1720 holds the stored monitor configuration. */
} usba_port_info_t;

/**
 * @brief  Tell whether the output of a port is on: requested on and the enable
 *         pin reads back high. A port held off by fault recovery is off.
 *         Measurements of a port that is off are reported as 0 and not logged.
 * @param  port  Snapshot from usba_ports_get().
 * @return true while the output is on.
 */
static inline bool usba_port_output_on(const usba_port_info_t *port)
{
  return port->enabled && port->output_active;
}

/**
 * @brief  Create the data mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void usba_ports_init(void);

/**
 * @brief  Set the enable outputs according to the start-up behaviour of each
 *         port and detect the PAC1720. Called once from the power task.
 * @param  None
 * @return true when the PAC1720 answered.
 */
bool usba_ports_start(void);

/**
 * @brief  One pass over both ports: read the fault inputs, keep the monitor
 *         configured, read measurements and limit status, try to contact a
 *         missing PAC1720 again, and update the health flags. Called
 *         periodically from the power task.
 * @param  None
 * @return None
 */
void usba_ports_poll(void);

/**
 * @brief  Number of rear USB-A power ports.
 * @param  None
 * @return Port count.
 */
uint8_t usba_ports_count(void);

/**
 * @brief  Copy the state of one port.
 * @param  port  Port number 1..usba_ports_count().
 * @param  out   Receives the state.
 * @return true when the port exists.
 */
bool usba_ports_get(uint8_t port, usba_port_info_t *out);

/**
 * @brief  Switch a port on or off and store the new state in the settings.
 * @param  port    Port number 1..usba_ports_count().
 * @param  enable  true = port enabled.
 * @return true when the port exists.
 */
bool usba_ports_set_enable(uint8_t port, bool enable);

/**
 * @brief  Clear the fault of a port (manual recovery): the output returns to
 *         the requested state at the next pass and the retry counter starts
 *         at 0. Switching the port with usba_ports_set_enable() does the
 *         same.
 * @param  port  Port number 1..CFG_USBA_PORT_COUNT.
 * @return true when the request was accepted.
 */
bool usba_ports_fault_clear(uint8_t port);

/**
 * @brief  Build the PAC1720 channel configuration of a port from the
 *         settings. The current limits are converted for the uncorrected
 *         reading the monitor compares with: they are lowered by
 *         CFG_PAC_CURRENT_OFFSET_MA and kept inside the limit register range.
 * @param  settings  Configuration to read.
 * @param  port      Port number 1..usba_ports_count().
 * @param  config    Receives the channel configuration.
 * @return true when the port exists.
 */
bool usba_ports_config_from_settings(const settings_t *settings, uint8_t port, pac1720_channel_config_t *config);

/**
 * @brief  Request that the stored monitor configuration of a port is written
 *         to the PAC1720. The write is done by usba_ports_poll().
 * @param  port  Port number 1..usba_ports_count().
 * @return true when the port exists.
 */
bool usba_ports_apply_config(uint8_t port);

/**
 * @brief  State of the PAC1720 alert output.
 * @param  None
 * @return true while the alert is asserted.
 */
bool usba_ports_alert(void);

/**
 * @brief  Communication state of the PAC1720.
 * @param  None
 * @return true while the device answers.
 */
bool usba_ports_monitor_ok(void);

/**
 * @brief  Read a register of the PAC1720 (diagnostics). The limit status
 *         registers 04h and 05h are returned as read by the last pass,
 *         because the device clears them when they are read.
 * @param  reg    Register address.
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool usba_ports_read_reg(uint8_t reg, uint8_t *value);

#ifdef __cplusplus
}
#endif

#endif /* USBA_PORTS_H */
