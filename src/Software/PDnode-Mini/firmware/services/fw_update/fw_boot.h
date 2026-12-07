/**
 * @file    fw_boot.h
 * @brief   Bootloader functions: validation of the images in the MCU flash,
 *          installation from the firmware store, selection of the image to
 *          start.
 *
 * Used by the bootloader (boot/boot.c). The functions run without the RTOS.
 */

#ifndef FW_BOOT_H
#define FW_BOOT_H

#include <stdbool.h>
#include <stdint.h>

#include "fw_store.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Image the bootloader starts. */
typedef enum
{
  FW_BOOT_NONE = 0,     /**< No valid image. */
  FW_BOOT_APPLICATION,  /**< Application. */
  FW_BOOT_TEST          /**< Test firmware. */
} fw_boot_target_t;

/**
 * @brief  Check the image of a partition against the image header stored in
 *         the last CFG_PART_DESCRIPTOR_BYTES of the partition.
 * @param  offset  Offset of the partition from the start of the MCU flash.
 * @param  size    Size of the partition.
 * @return true when the header is valid, belongs to this partition, the
 *         checksum of the image matches and the vector table is plausible.
 */
bool fw_boot_image_valid(uint32_t offset, uint32_t size);

/**
 * @brief  Install the image of a slot into the application partition.
 *
 * Sequence:
 *  -# check the image in the slot against its header and checksum,
 *  -# erase the application partition,
 *  -# copy the image,
 *  -# compare the checksum of the application partition with the header,
 *  -# write the header to the end of the partition, which marks the
 *     application as complete.
 *
 * @param  slot       Slot number.
 * @param  image_crc  Checksum of the image the installation was requested
 *                    for; another image in the slot is refused.
 * @return ::FW_OK or the error of the step that failed.
 */
fw_result_t fw_boot_install(uint8_t slot, uint32_t image_crc);

/**
 * @brief  Carry out a pending installation and select the image to start.
 * @param  store_present   true when the external flash can be used.
 * @param  test_requested  true when the application asked for the test
 *                         firmware.
 * @return Image to start.
 */
fw_boot_target_t fw_boot_select(bool store_present, bool test_requested);

#ifdef __cplusplus
}
#endif

#endif /* FW_BOOT_H */
