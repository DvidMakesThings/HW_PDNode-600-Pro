/**
 * @file    power_mon.h
 * @brief   Supply monitoring: input voltage and current, rail power-good,
 *          management-port VBUS, CAN supply current, and access to the analog
 *          multiplexer that carries the VBUS dividers of the USB-PD ports.
 */

#ifndef POWER_MON_H
#define POWER_MON_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Snapshot of the supply measurements. */
typedef struct
{
  bool     valid;         /**< false until the first complete measurement. */
  uint32_t vin_mv;        /**< Supply input voltage in mV. */
  int32_t  input_ma;      /**< Supply input current in mA. */
  uint32_t input_mw;      /**< Supply input power in mW. */
  bool     pgood;         /**< 3.3 V and 5 V rails good. */
  uint32_t vbus_mgmt_mv;  /**< VBUS on the management USB-C port in mV. */
  int32_t  can_ma;        /**< Current drawn from the CAN connector supply in mA. */
  uint32_t ref_mv;        /**< Measured +1V25_REF in mV. */
} power_mon_data_t;

/**
 * @brief  Create the data mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void power_mon_init(void);

/**
 * @brief  Take one set of measurements and update the health flags.
 *         Called periodically from the power task.
 * @param  None
 * @return None
 */
void power_mon_poll(void);

/**
 * @brief  Copy the latest measurements.
 * @param  out  Receives the snapshot.
 * @return None
 */
void power_mon_get(power_mon_data_t *out);

/**
 * @brief  Measure the voltage at the source side of one analog multiplexer
 *         input (divider already taken into account).
 *
 * Selects the input through the MCP23017, waits for the buffer to settle and
 * converts. Blocks for about CFG_MUX_SETTLE_MS. Requires the port expander to
 * be initialised (pd_ports_init()).
 *
 * @param  mux_channel  Multiplexer input 0..15.
 * @param  mv           Receives the voltage in mV.
 * @return true on success.
 */
bool power_mon_mux_read_mv(uint8_t mux_channel, uint32_t *mv);

#ifdef __cplusplus
}
#endif

#endif /* POWER_MON_H */
