/**
 * @file    bsp_smbus.h
 * @brief   Board support: I2C2 operated as SMBus host (PAC1720 power monitor).
 *
 * STM32CubeMX2 configures I2C2 as SMBus host (mx_i2c2.c). The HAL2 SMBus
 * driver only offers interrupt driven sequential transfers; this module wraps
 * them into blocking SMBus "read byte" / "write byte" protocol calls. The
 * calling task sleeps on a semaphore that is given from the SMBus interrupt.
 *
 * The functions must be called from a task (scheduler running).
 */

#ifndef BSP_SMBUS_H
#define BSP_SMBUS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Create the bus mutex and the transfer semaphore. Must be called
 *         before the scheduler starts.
 * @param  None
 * @return None
 */
void bsp_smbus_init(void);

/**
 * @brief  SMBus "read byte" protocol: read one register of a device.
 * @param  addr7  7-bit device address.
 * @param  reg    Command code (register address).
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool bsp_smbus_read_byte(uint8_t addr7, uint8_t reg, uint8_t *value);

/**
 * @brief  SMBus "write byte" protocol: write one register of a device.
 * @param  addr7  7-bit device address.
 * @param  reg    Command code (register address).
 * @param  value  Value to write.
 * @return true on success.
 */
bool bsp_smbus_write_byte(uint8_t addr7, uint8_t reg, uint8_t value);

/**
 * @brief  Number of failed transfers since start-up (diagnostics).
 * @param  None
 * @return Error counter.
 */
uint32_t bsp_smbus_error_count(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_SMBUS_H */
