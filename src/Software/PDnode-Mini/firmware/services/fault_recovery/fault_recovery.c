/**
 * @file    fault_recovery.c
 * @brief   Fault recovery of a power port: latching, manual recovery and
 *          automatic recovery with a retry limit and a retry delay.
 */

#include "fault_recovery.h"

#include "CONFIG.h"

/**
 * @brief  Clear a fault: the output may be switched on again and the retry
 *         counter starts at 0.
 * @param  recovery  Recovery data of the port.
 * @return None
 */
void fault_recovery_clear(fault_recovery_t *recovery)
{
  recovery->state = (uint8_t)FAULT_RECOVERY_IDLE;
  recovery->retries = 0U;
  recovery->since_ms = 0U;
}

/**
 * @brief  Advance the fault recovery of a port by one poll.
 * @param  recovery  Recovery data of the port.
 * @param  config    Recovery settings of the port.
 * @param  fault     true while the enabled port reports a fault.
 * @param  now_ms    Time in ms; may wrap.
 * @return true when the output may be on, false when it has to be off.
 */
bool fault_recovery_step(fault_recovery_t *recovery, const fault_recovery_config_t *config, bool fault,
                         uint32_t now_ms)
{
  bool automatic = (config->mode == (uint8_t)FAULT_RECOVERY_AUTOMATIC);

  switch (recovery->state)
  {
    case FAULT_RECOVERY_IDLE:
      if (fault)
      {
        bool retry = automatic && ((config->retry_limit == 0U) || (recovery->retries < config->retry_limit));

        recovery->state = (uint8_t)(retry ? FAULT_RECOVERY_WAITING : FAULT_RECOVERY_LATCHED);
        recovery->since_ms = now_ms;
      }
      else if ((recovery->retries != 0U) && ((now_ms - recovery->since_ms) >= CFG_FAULT_RETRY_RESET_MS))
      {
        recovery->retries = 0U;
      }
      else
      {
        /* Nothing to do. */
      }
      break;

    case FAULT_RECOVERY_WAITING:
      if (!automatic)
      {
        recovery->state = (uint8_t)FAULT_RECOVERY_LATCHED;
      }
      else if ((now_ms - recovery->since_ms) >= ((uint32_t)config->retry_delay_s * 1000U))
      {
        if (recovery->retries < UINT8_MAX)
        {
          recovery->retries++;
        }
        recovery->state = (uint8_t)FAULT_RECOVERY_IDLE;
        recovery->since_ms = now_ms;
      }
      else
      {
        /* The retry delay has not elapsed. */
      }
      break;

    default:
      /* Latched until fault_recovery_clear(). */
      break;
  }
  return recovery->state == (uint8_t)FAULT_RECOVERY_IDLE;
}
