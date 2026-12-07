/**
 * @file    fault_recovery.h
 * @brief   Fault recovery of a power port: latching, manual recovery and
 *          automatic recovery with a retry limit and a retry delay.
 *
 * A fault of an enabled port switches its output off. In manual mode the
 * output stays off (latched) until the fault is cleared. In automatic mode
 * the output is switched on again after the retry delay; when the number of
 * retries has reached the retry limit the next fault is latched. The retry
 * counter starts again at 0 after CFG_FAULT_RETRY_RESET_MS without a fault
 * and when the fault is cleared.
 */

#ifndef FAULT_RECOVERY_H
#define FAULT_RECOVERY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Recovery mode of a port (stored setting). */
typedef enum
{
  FAULT_RECOVERY_MANUAL = 0,    /**< A fault is latched until it is cleared. */
  FAULT_RECOVERY_AUTOMATIC = 1  /**< The output is switched on again after the retry delay. */
} fault_recovery_mode_t;

/** Recovery state of a port. */
typedef enum
{
  FAULT_RECOVERY_IDLE = 0,     /**< No fault action in effect. */
  FAULT_RECOVERY_WAITING = 1,  /**< Output off, waiting for the retry delay. */
  FAULT_RECOVERY_LATCHED = 2   /**< Output off until the fault is cleared. */
} fault_recovery_state_t;

/** Recovery settings of a port. */
typedef struct
{
  uint8_t  mode;           /**< ::fault_recovery_mode_t. */
  uint8_t  retry_limit;    /**< Largest number of automatic retries, 0 = no limit. */
  uint16_t retry_delay_s;  /**< Time the output stays off before a retry, in s. */
} fault_recovery_config_t;

/** Recovery data of a port. */
typedef struct
{
  uint8_t  state;     /**< ::fault_recovery_state_t. */
  uint8_t  retries;   /**< Automatic retries since the counter was cleared. */
  uint32_t since_ms;  /**< Time of the fault while waiting, otherwise of the last retry. */
} fault_recovery_t;

/**
 * @brief  Clear a fault: the output may be switched on again and the retry
 *         counter starts at 0.
 * @param  recovery  Recovery data of the port.
 * @return None
 */
void fault_recovery_clear(fault_recovery_t *recovery);

/**
 * @brief  Advance the fault recovery of a port by one poll.
 * @param  recovery  Recovery data of the port.
 * @param  config    Recovery settings of the port.
 * @param  fault     true while the enabled port reports a fault.
 * @param  now_ms    Time in ms; may wrap.
 * @return true when the output may be on, false when it has to be off.
 */
bool fault_recovery_step(fault_recovery_t *recovery, const fault_recovery_config_t *config, bool fault,
                         uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* FAULT_RECOVERY_H */
