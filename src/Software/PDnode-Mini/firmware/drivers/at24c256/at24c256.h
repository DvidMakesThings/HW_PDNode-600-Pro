/**
 * @file    at24c256.h
 * @brief   Driver for the Microchip AT24C256C 256 kbit I2C EEPROM.
 */

#ifndef AT24C256_H
#define AT24C256_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Check whether the EEPROM answers.
 * @param  None
 * @return true when the device acknowledged its address.
 */
bool at24c256_probe(void);

/**
 * @brief  Read data.
 * @param  address  First byte to read.
 * @param  data     Receives the data.
 * @param  len      Number of bytes.
 * @return true on success.
 */
bool at24c256_read(uint16_t address, uint8_t *data, size_t len);

/**
 * @brief  Write data. The range may span pages; the function waits for the
 *         internal write cycle after every page.
 * @param  address  First byte to write.
 * @param  data     Data to write.
 * @param  len      Number of bytes.
 * @return true on success.
 */
bool at24c256_write(uint16_t address, const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* AT24C256_H */
