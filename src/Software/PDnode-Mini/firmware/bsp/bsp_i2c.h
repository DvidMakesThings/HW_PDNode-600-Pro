/**
 * @file    bsp_i2c.h
 * @brief   Board support: I2C1 "local" bus (EEPROM, MCP23017, TCA9548A and the
 *          MPQ4242 controllers behind the TCA9548A).
 *
 * The bus uses the I2C1 handle initialised by STM32CubeMX2 (mx_i2c1.c). Every
 * transfer is serialised by a mutex. A caller that needs several transfers to
 * stay together (for example "select TCA9548A channel, then talk to the
 * device behind it") takes the bus with bsp_i2c_lock() around the sequence;
 * the mutex is recursive, so the transfer functions can be used inside.
 *
 * Device addresses are 7-bit addresses.
 */

#ifndef BSP_I2C_H
#define BSP_I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Create the bus mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void bsp_i2c_init(void);

/**
 * @brief  Take exclusive ownership of the bus.
 * @param  None
 * @return true when the bus was obtained within CFG_BUS_LOCK_TIMEOUT_MS.
 */
bool bsp_i2c_lock(void);

/**
 * @brief  Release the bus taken with bsp_i2c_lock().
 * @param  None
 * @return None
 */
void bsp_i2c_unlock(void);

/**
 * @brief  Check whether a device acknowledges its address.
 * @param  addr7  7-bit device address.
 * @return true when the device answered.
 */
bool bsp_i2c_probe(uint8_t addr7);

/**
 * @brief  Write raw bytes to a device.
 * @param  addr7  7-bit device address.
 * @param  data   Bytes to write.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_write(uint8_t addr7, const uint8_t *data, size_t len);

/**
 * @brief  Read raw bytes from a device.
 * @param  addr7  7-bit device address.
 * @param  data   Receives the bytes.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_read(uint8_t addr7, uint8_t *data, size_t len);

/**
 * @brief  Write to a device register with an 8-bit register address.
 * @param  addr7  7-bit device address.
 * @param  reg    Register address.
 * @param  data   Bytes to write.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_write_reg(uint8_t addr7, uint8_t reg, const uint8_t *data, size_t len);

/**
 * @brief  Read from a device register with an 8-bit register address.
 * @param  addr7  7-bit device address.
 * @param  reg    Register address.
 * @param  data   Receives the bytes.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_read_reg(uint8_t addr7, uint8_t reg, uint8_t *data, size_t len);

/**
 * @brief  Write to a memory device with a 16-bit memory address.
 * @param  addr7  7-bit device address.
 * @param  mem    Memory address.
 * @param  data   Bytes to write.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_write_mem16(uint8_t addr7, uint16_t mem, const uint8_t *data, size_t len);

/**
 * @brief  Read from a memory device with a 16-bit memory address.
 * @param  addr7  7-bit device address.
 * @param  mem    Memory address.
 * @param  data   Receives the bytes.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_read_mem16(uint8_t addr7, uint16_t mem, uint8_t *data, size_t len);

/**
 * @brief  Number of failed transfers since start-up (diagnostics).
 * @param  None
 * @return Error counter.
 */
uint32_t bsp_i2c_error_count(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_I2C_H */
