/**
 * @file    mcp23017.c
 * @brief   Driver for the Microchip MCP23017 16-bit I2C port expander.
 */

#include "mcp23017.h"

#include <stddef.h>

#include "CONFIG.h"
#include "bsp_gpio.h"
#include "bsp_i2c.h"
#include "bsp_system.h"

/** @name Registers, IOCON.BANK = 0
 *  @{ */
#define REG_IODIRA  0x00U  /**< Direction port A, 1 = input. */
#define REG_IODIRB  0x01U  /**< Direction port B, 1 = input. */
#define REG_GPIOA   0x12U  /**< Pin levels port A. */
#define REG_GPIOB   0x13U  /**< Pin levels port B. */
#define REG_OLATA   0x14U  /**< Output latch port A. */
#define REG_OLATB   0x15U  /**< Output latch port B. */
/** @} */

/**
 * @brief  Write one register.
 * @param  reg    Register address.
 * @param  value  Value to write.
 * @return true on success.
 */
static bool write_reg(uint8_t reg, uint8_t value)
{
  return bsp_i2c_write_reg(CFG_MCP23017_I2C_ADDR, reg, &value, 1U);
}

/**
 * @brief  Read one register.
 * @param  reg    Register address.
 * @param  value  Receives the register content.
 * @return true on success.
 */
static bool read_reg(uint8_t reg, uint8_t *value)
{
  return bsp_i2c_read_reg(CFG_MCP23017_I2C_ADDR, reg, value, 1U);
}

/**
 * @brief  Pulse the hardware reset of the expander.
 * @param  None
 * @return None
 */
static void hardware_reset(void)
{
  bsp_gpio_set(BSP_SIG_MCP_RESET, true);
  bsp_delay_ms(CFG_RESET_PULSE_MS);
  bsp_gpio_set(BSP_SIG_MCP_RESET, false);
  bsp_delay_ms(CFG_RESET_RECOVERY_MS);
}

/**
 * @brief  Bring the expander into a defined configuration.
 *
 * Pins selected in an output mask become push-pull outputs with the given
 * level; all other pins are inputs.
 *
 * @param  out_mask_a  Port A pins that are outputs.
 * @param  out_val_a   Level of the port A outputs.
 * @param  out_mask_b  Port B pins that are outputs.
 * @param  out_val_b   Level of the port B outputs.
 * @return true when the device answered and accepted the configuration.
 */
bool mcp23017_init(uint8_t out_mask_a, uint8_t out_val_a, uint8_t out_mask_b, uint8_t out_val_b)
{
  bool ok;

  if (!bsp_i2c_probe(CFG_MCP23017_I2C_ADDR))
  {
    hardware_reset();
    if (!bsp_i2c_probe(CFG_MCP23017_I2C_ADDR))
    {
      return false;
    }
  }

  if (!bsp_i2c_lock())
  {
    return false;
  }
  /* Latches first, directions second: no intermediate output level. */
  ok = write_reg(REG_OLATA, (uint8_t)(out_val_a & out_mask_a)) &&
       write_reg(REG_OLATB, (uint8_t)(out_val_b & out_mask_b)) &&
       write_reg(REG_IODIRA, (uint8_t)~out_mask_a) &&
       write_reg(REG_IODIRB, (uint8_t)~out_mask_b);
  bsp_i2c_unlock();
  return ok;
}

/**
 * @brief  Change output pins of one port, leaving the other pins untouched.
 * @param  port   Port to change.
 * @param  mask   Pins to change.
 * @param  value  New level of the pins selected by @p mask.
 * @return true on success.
 */
bool mcp23017_write(mcp23017_port_t port, uint8_t mask, uint8_t value)
{
  uint8_t reg = (port == MCP23017_PORT_A) ? REG_OLATA : REG_OLATB;
  uint8_t latch = 0U;
  bool ok;

  if (!bsp_i2c_lock())
  {
    return false;
  }
  ok = read_reg(reg, &latch);
  if (ok)
  {
    latch = (uint8_t)((latch & (uint8_t)~mask) | (value & mask));
    ok = write_reg(reg, latch);
  }
  bsp_i2c_unlock();
  return ok;
}

/**
 * @brief  Read the output latch of one port.
 * @param  port   Port to read.
 * @param  value  Receives the latch content.
 * @return true on success.
 */
bool mcp23017_read_latch(mcp23017_port_t port, uint8_t *value)
{
  return (value != NULL) && read_reg((port == MCP23017_PORT_A) ? REG_OLATA : REG_OLATB, value);
}

/**
 * @brief  Read the pin levels of one port.
 * @param  port   Port to read.
 * @param  value  Receives the pin levels.
 * @return true on success.
 */
bool mcp23017_read_pins(mcp23017_port_t port, uint8_t *value)
{
  return (value != NULL) && read_reg((port == MCP23017_PORT_A) ? REG_GPIOA : REG_GPIOB, value);
}
