/**
 * @file    tca9548a.h
 * @brief   Driver for the Texas Instruments TCA9548A 8-channel I2C switch.
 *
 * On PDNode-Mini every USB-PD controller sits behind its own channel because
 * all MPQ4242 share one I2C address. A caller selects a channel and talks to
 * the device behind it while holding the I2C bus lock (bsp_i2c_lock()).
 */

#ifndef TCA9548A_H
#define TCA9548A_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Check that the switch answers; pulse its reset line when it does
 *         not, then disconnect all channels.
 * @param  None
 * @return true when the switch answered.
 */
bool tca9548a_init(void);

/**
 * @brief  Connect the upstream bus to a set of channels.
 * @param  channel_mask  Bit n set = channel n connected, 0 = all disconnected.
 * @return true when the control register was written and read back.
 */
bool tca9548a_select(uint8_t channel_mask);

/**
 * @brief  Reset the switch through its reset pin. Releases a downstream bus
 *         that a device holds low.
 * @param  None
 * @return None
 */
void tca9548a_reset(void);

#ifdef __cplusplus
}
#endif

#endif /* TCA9548A_H */
