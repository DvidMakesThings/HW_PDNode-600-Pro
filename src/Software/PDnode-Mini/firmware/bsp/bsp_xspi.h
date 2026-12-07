/**
 * @file    bsp_xspi.h
 * @brief   Board support: command transport on XSPI1 (external serial flash).
 *
 * XSPI1 is initialised by STM32CubeMX2 (mx_xspi1.c: clock, chip-select timing,
 * delay block, memory size). This module issues single commands in regular
 * (indirect) mode: instruction on one line, optional 24-bit address on one
 * line, optional dummy cycles and an optional data phase on one or four lines.
 */

#ifndef BSP_XSPI_H
#define BSP_XSPI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Description of one flash command. */
typedef struct
{
  uint8_t  instruction;   /**< Instruction byte. */
  bool     has_address;   /**< true = a 24-bit address follows the instruction. */
  uint32_t address;       /**< Address, used when has_address is set. */
  uint8_t  dummy_cycles;  /**< Clock cycles between address and data. */
  uint8_t  data_lines;    /**< Lines used by the data phase: 1 or 4. */
} bsp_xspi_command_t;

/**
 * @brief  Send a command without data phase.
 * @param  command  Command description.
 * @return true on success.
 */
bool bsp_xspi_command(const bsp_xspi_command_t *command);

/**
 * @brief  Send a command and read its data phase.
 * @param  command  Command description.
 * @param  data     Receives the data.
 * @param  len      Number of bytes to read, at least 1.
 * @return true on success.
 */
bool bsp_xspi_read(const bsp_xspi_command_t *command, uint8_t *data, size_t len);

/**
 * @brief  Send a command and write its data phase.
 * @param  command  Command description.
 * @param  data     Data to write.
 * @param  len      Number of bytes to write, at least 1.
 * @return true on success.
 */
bool bsp_xspi_write(const bsp_xspi_command_t *command, const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* BSP_XSPI_H */
