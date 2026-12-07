/**
 * @file    mcp23017.h
 * @brief   Driver for the Microchip MCP23017 16-bit I2C port expander.
 *
 * The device is used with its power-on register layout (IOCON.BANK = 0).
 * On PDNode-Mini port B drives the enable inputs of the USB-PD controllers
 * and port A drives the analog multiplexer.
 *
 * The expander keeps its output latches while the MCU restarts (MCP_RESET has
 * a pull-up and is not driven during an MCU reset). mcp23017_init() therefore
 * does not reset the device unless it fails to answer, and it loads the output
 * latches before the direction registers, so that outputs go straight to the
 * requested level.
 */

#ifndef MCP23017_H
#define MCP23017_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Port of the expander. */
typedef enum
{
  MCP23017_PORT_A = 0, /**< GPA7..GPA0. */
  MCP23017_PORT_B = 1  /**< GPB7..GPB0. */
} mcp23017_port_t;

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
bool mcp23017_init(uint8_t out_mask_a, uint8_t out_val_a, uint8_t out_mask_b, uint8_t out_val_b);

/**
 * @brief  Change output pins of one port, leaving the other pins untouched.
 * @param  port   Port to change.
 * @param  mask   Pins to change.
 * @param  value  New level of the pins selected by @p mask.
 * @return true on success.
 */
bool mcp23017_write(mcp23017_port_t port, uint8_t mask, uint8_t value);

/**
 * @brief  Read the output latch of one port.
 * @param  port   Port to read.
 * @param  value  Receives the latch content.
 * @return true on success.
 */
bool mcp23017_read_latch(mcp23017_port_t port, uint8_t *value);

/**
 * @brief  Read the pin levels of one port.
 * @param  port   Port to read.
 * @param  value  Receives the pin levels.
 * @return true on success.
 */
bool mcp23017_read_pins(mcp23017_port_t port, uint8_t *value);

#ifdef __cplusplus
}
#endif

#endif /* MCP23017_H */
