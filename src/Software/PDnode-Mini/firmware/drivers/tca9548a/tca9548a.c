/**
 * @file    tca9548a.c
 * @brief   Driver for the Texas Instruments TCA9548A 8-channel I2C switch.
 */

#include "tca9548a.h"

#include "CONFIG.h"
#include "bsp_gpio.h"
#include "bsp_i2c.h"
#include "bsp_system.h"

/**
 * @brief  Reset the switch through its reset pin. Releases a downstream bus
 *         that a device holds low.
 * @param  None
 * @return None
 */
void tca9548a_reset(void)
{
  bsp_gpio_set(BSP_SIG_TCA_RESET, true);
  bsp_delay_ms(CFG_RESET_PULSE_MS);
  bsp_gpio_set(BSP_SIG_TCA_RESET, false);
  bsp_delay_ms(CFG_RESET_RECOVERY_MS);
}

/**
 * @brief  Check that the switch answers; pulse its reset line when it does
 *         not, then disconnect all channels.
 * @param  None
 * @return true when the switch answered.
 */
bool tca9548a_init(void)
{
  if (!bsp_i2c_probe(CFG_TCA9548A_I2C_ADDR))
  {
    tca9548a_reset();
    if (!bsp_i2c_probe(CFG_TCA9548A_I2C_ADDR))
    {
      return false;
    }
  }
  return tca9548a_select(0U);
}

/**
 * @brief  Connect the upstream bus to a set of channels.
 * @param  channel_mask  Bit n set = channel n connected, 0 = all disconnected.
 * @return true when the control register was written and read back.
 */
bool tca9548a_select(uint8_t channel_mask)
{
  uint8_t readback = 0xFFU;
  bool ok;

  if (!bsp_i2c_lock())
  {
    return false;
  }
  ok = bsp_i2c_write(CFG_TCA9548A_I2C_ADDR, &channel_mask, 1U) &&
       bsp_i2c_read(CFG_TCA9548A_I2C_ADDR, &readback, 1U) &&
       (readback == channel_mask);
  bsp_i2c_unlock();
  return ok;
}
