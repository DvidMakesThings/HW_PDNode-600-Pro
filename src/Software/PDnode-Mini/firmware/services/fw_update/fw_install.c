/**
 * @file    fw_install.c
 * @brief   Hand-over of a stored firmware image to the bootloader.
 */

#include "fw_install.h"

#include <stddef.h>

#include "CONFIG.h"
#include "bsp_system.h"
#include "settings.h"
#include "syslog.h"

/**
 * @brief  Request the installation of the image of a slot.
 *
 * Sequence:
 *  -# check the image in the slot against its header and checksum,
 *  -# write the installation mark into the slot,
 *  -# restart the MCU.
 *
 * The bootloader finds the mark, checks the image again, erases the
 * application partition, copies and verifies the image and starts it
 * (services/fw_update/fw_boot.c). The application does not write the MCU
 * flash. When a step fails the function returns and the running firmware
 * stays in use. On success the function does not return.
 *
 * @param  slot      Slot number of the image.
 * @param  progress  Progress callback of the check. May be NULL.
 * @return Error code; never ::FW_OK.
 */
fw_result_t fw_install_slot(uint8_t slot, fw_progress_cb_t progress)
{
  fw_image_header_t header;
  fw_result_t result = fw_store_verify(slot, &header, progress);

  if (result != FW_OK)
  {
    return result;
  }
  result = fw_store_mark_write(slot, header.image_crc);
  if (result != FW_OK)
  {
    return result;
  }
  syslog_write(SYSLOG_INFO, "FW: %u.%u.%u in slot %u is ready, restarting for the installation",
               (unsigned)((header.fw_version >> 16) & 0xFFU), (unsigned)((header.fw_version >> 8) & 0xFFU),
               (unsigned)(header.fw_version & 0xFFU), (unsigned)slot);
  /* Bring pending setting changes to the EEPROM before the restart. */
  settings_save_now();
  settings_process();
  bsp_system_reset();
  return FW_ERR_BOOT;
}
