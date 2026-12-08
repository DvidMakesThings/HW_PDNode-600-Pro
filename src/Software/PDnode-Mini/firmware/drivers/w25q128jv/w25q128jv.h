/**
 * @file    w25q128jv.h
 * @brief   Driver for the Winbond W25Q128JV 128 Mbit serial NOR flash on XSPI1.
 *
 * The flash is used as data storage for firmware images and measurement history; no code is executed
 * from it. The ST part driver for this device requires the HAL SPI driver,
 * while the board connects the flash to the XSPI peripheral, hence this
 * driver on top of bsp_xspi.
 *
 * Commands used (standard SPI NOR command set): 9Fh read JEDEC ID, 05h read
 * status register 1, 06h write enable, 20h 4 KB sector erase, D8h 64 KB block
 * erase, 02h page program, 0Bh fast read with 8 dummy cycles.
 *
 * Reading uses "fast read" (0Bh): the XSPI clock is 72 MHz and "read data"
 * (03h) is limited to 50 MHz.
 *
 * All functions take a mutex and may be called from any task. The presence
 * probe never waits for the mutex or a busy flash, so acquisition can use it.
 */

#ifndef W25Q128JV_H
#define W25Q128JV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Result of a driver call. */
typedef enum
{
  W25Q_OK = 0,       /**< Success. */
  W25Q_ERR_BUS,      /**< XSPI transfer failed. */
  W25Q_ERR_ID,       /**< JEDEC ID does not match the W25Q128JV. */
  W25Q_ERR_TIMEOUT,  /**< The flash stayed busy longer than allowed. */
  W25Q_ERR_PARAM,    /**< Address range or argument invalid. */
  W25Q_ERR_VERIFY,   /**< Read-back after programming differs. */
  W25Q_ERR_LOCK      /**< The device mutex could not be obtained. */
} w25q_status_t;

/**
 * @brief  Create the device mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void w25q_init(void);

/**
 * @brief  Read and check the JEDEC ID of the flash.
 * @param  jedec_id  Receives manufacturer, memory type and capacity as
 *                   0x00MMTTCC. May be NULL.
 * @return ::W25Q_OK, ::W25Q_ERR_BUS, ::W25Q_ERR_ID or ::W25Q_ERR_LOCK.
 */
w25q_status_t w25q_probe(uint32_t *jedec_id);

/**
 * @brief  Read data.
 * @param  address  First byte to read.
 * @param  data     Receives the data.
 * @param  len      Number of bytes.
 * @return ::W25Q_OK or an error code.
 */
w25q_status_t w25q_read(uint32_t address, uint8_t *data, size_t len);

/**
 * @brief  Program data into erased memory. The range may span pages.
 * @param  address  First byte to program.
 * @param  data     Data to program.
 * @param  len      Number of bytes.
 * @return ::W25Q_OK or an error code.
 */
w25q_status_t w25q_program(uint32_t address, const uint8_t *data, size_t len);

/**
 * @brief  Erase a range. Start and length must be multiples of the 4 KB sector
 *         size; 64 KB block erases are used where the range allows it.
 *
 * The calling task sleeps between status polls, other tasks keep running.
 *
 * @param  address  First byte of the range.
 * @param  len      Length of the range in bytes.
 * @return ::W25Q_OK or an error code.
 */
w25q_status_t w25q_erase(uint32_t address, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* W25Q128JV_H */
