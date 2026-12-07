/**
 * @file    fw_install.h
 * @brief   Hand-over of a stored firmware image to the bootloader.
 */

#ifndef FW_INSTALL_H
#define FW_INSTALL_H

#include <stdint.h>

#include "fw_store.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Request the installation of the image of a slot: check the image,
 *         write the installation mark into the slot and restart the MCU.
 *         The bootloader carries out the installation. On success the
 *         function does not return.
 * @param  slot      Slot number of the image.
 * @param  progress  Progress callback of the check. May be NULL.
 * @return Error code; never ::FW_OK.
 */
fw_result_t fw_install_slot(uint8_t slot, fw_progress_cb_t progress);

#ifdef __cplusplus
}
#endif

#endif /* FW_INSTALL_H */
