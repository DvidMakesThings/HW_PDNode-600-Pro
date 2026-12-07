/**
 * @file    can_bus.h
 * @brief   CAN bus service: connector supply, termination and controller
 *          supervision. The application protocol on top of the bus is in
 *          interfaces/can.
 */

#ifndef CAN_BUS_H
#define CAN_BUS_H

#include <stdbool.h>
#include <stdint.h>

#include "bsp_can.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Apply the stored supply and termination states and the stored bit
 *         rates, then start the CAN controller. Called once from the CAN task.
 * @param  None
 * @return true when the controller was started.
 */
bool can_bus_start(void);

/**
 * @brief  Switch the supply on the CAN connector and store the state.
 * @param  on  true = supply on.
 * @return None
 */
void can_bus_set_supply(bool on);

/**
 * @brief  Connect or disconnect the bus termination and store the state.
 * @param  on  true = termination connected.
 * @return None
 */
void can_bus_set_termination(bool on);

/**
 * @brief  State of the connector supply output.
 * @param  None
 * @return true when the supply is switched on.
 */
bool can_bus_supply(void);

/**
 * @brief  State of the termination output.
 * @param  None
 * @return true when the termination is connected.
 */
bool can_bus_termination(void);

/**
 * @brief  Level of the connector supply output read back from the pin.
 * @param  None
 * @return true when the pin drives the supply on.
 */
bool can_bus_supply_actual(void);

/**
 * @brief  Level of the termination output read back from the pin.
 * @param  None
 * @return true when the pin connects the termination.
 */
bool can_bus_termination_actual(void);

/**
 * @brief  Number of bus-off recoveries started since start-up.
 * @param  None
 * @return Recovery count.
 */
uint32_t can_bus_recoveries(void);

/**
 * @brief  Result of applying the stored bit rates at start-up.
 * @param  None
 * @return true when the stored bit rates could not be set and the generated
 *         bit timing is in use instead.
 */
bool can_bus_bitrate_fallback(void);

/**
 * @brief  Presence of another CAN device. A device counts as detected while
 *         frames from the bus were received within CFG_CAN_PEER_TIMEOUT_MS.
 * @param  None
 * @return true while a CAN device is detected.
 */
bool can_bus_peer_detected(void);

/**
 * @brief  Supervise the controller: update the bus-off health flag, restart
 *         communication after a bus-off, detect CAN devices and drive the
 *         indicator of the CAN connector. Called periodically from the
 *         CAN task.
 * @param  status  Receives the controller state. May be NULL.
 * @return None
 */
void can_bus_supervise(bsp_can_status_t *status);

#ifdef __cplusplus
}
#endif

#endif /* CAN_BUS_H */
