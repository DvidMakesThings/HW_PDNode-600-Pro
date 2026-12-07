/**
 * @file    usb_msc.h
 * @brief   USB service: memory stick on the front USB-A connector.
 *
 * When a stick with a FAT volume is mounted, the root directory is searched
 * for firmware files named after CFG_FWUP_USB_FILE_NAME
 * (PDNMINI_Firmware_v<version>.bin). Of the files with a valid image header
 * the one with the highest version is taken. A file that differs from the
 * image already held in the download slot is copied into the firmware store
 * and checked. With CFG_FWUP_USB_AUTO_INSTALL the image is then installed,
 * otherwise it waits for an install command from any interface.
 */

#ifndef USB_MSC_H
#define USB_MSC_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Tell whether a memory stick is mounted.
 * @param  None
 * @return true when a FAT volume is available.
 */
bool usb_msc_mounted(void);

/**
 * @brief  Handle a newly mounted stick. Called every CFG_USB_POLL_PERIOD_MS
 *         from the USB task; blocks while a firmware file is copied.
 * @param  None
 * @return None
 */
void usb_msc_process(void);

#ifdef __cplusplus
}
#endif

#endif /* USB_MSC_H */
