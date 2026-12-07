/**
 * @file    bsp_flash.h
 * @brief   Board support: MCU flash access for the firmware installation.
 *
 * The MCU flash holds three partitions (CONFIG.h, CFG_PART_*): bootloader,
 * application and test firmware. The functions of this file erase and
 * program the application partition only; the other two partitions cannot
 * be written through them.
 */

#ifndef BSP_FLASH_H
#define BSP_FLASH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Size of the running firmware in the flash: code, constants and the
 *         initial values of the data.
 * @param  None
 * @return Number of bytes from the start of the partition the firmware runs
 *         from.
 */
uint32_t bsp_flash_running_image_size(void);

/**
 * @brief  Erase the application partition.
 * @param  None
 * @return true on success.
 */
bool bsp_flash_app_erase(void);

/**
 * @brief  Program data into the application partition. The range has to be
 *         erased.
 * @param  offset  Offset from the start of the partition, a multiple of
 *                 CFG_MCU_FLASH_PROGRAM_UNIT.
 * @param  data    Data, 32-bit aligned.
 * @param  len     Number of bytes, a multiple of CFG_MCU_FLASH_PROGRAM_UNIT.
 * @return true on success.
 */
bool bsp_flash_app_program(uint32_t offset, const uint32_t *data, uint32_t len);

/**
 * @brief  Read the version of the bootloader from its partition.
 * @param  version  Receives the version as 0x00MMmmpp.
 * @return true when the partition holds a bootloader with version
 *         information.
 */
bool bsp_flash_boot_version(uint32_t *version);

#ifdef __cplusplus
}
#endif

#endif /* BSP_FLASH_H */
