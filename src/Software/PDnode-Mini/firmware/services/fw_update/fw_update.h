/**
 * @file    fw_update.h
 * @brief   Firmware update service.
 *
 * One service for every update path:
 *  - web UI:    the HTTP server streams the uploaded file into the service,
 *  - USB stick: the USB service streams the file named after
 *               CFG_FWUP_USB_FILE_NAME,
 *  - SWD:       needs no firmware support.
 *
 * A received image is stored in the download slot of the external flash and
 * checked. Installing is a separate request (fw_update_request_install()),
 * which any interface can issue; it is executed by fw_update_process() in the
 * power task. Besides the download slot, the rollback slot (copy of the
 * firmware that was running before the last installation) and the factory
 * slot can be installed the same way.
 */

#ifndef FW_UPDATE_H
#define FW_UPDATE_H

#include <stdbool.h>
#include <stdint.h>

#include "fw_store.h"

#ifdef __cplusplus
extern "C" {
#endif

/** State of the update service. */
typedef enum
{
  FWUP_STATE_IDLE = 0,    /**< Nothing in progress. */
  FWUP_STATE_RECEIVING,   /**< An image is being received. */
  FWUP_STATE_VERIFYING,   /**< The received image is being checked. */
  FWUP_STATE_COPYING,     /**< The running firmware is being copied to a slot. */
  FWUP_STATE_INSTALLING   /**< An image is being checked and handed to the bootloader. */
} fwup_state_t;

/** Status for reporting. */
typedef struct
{
  fwup_state_t state;        /**< Current state. */
  fw_result_t  last_result;  /**< Result of the last finished operation. */
  uint8_t      progress;     /**< Progress of the current operation in percent. */
} fwup_status_t;

/**
 * @brief  Create the service mutex. Must be called before the scheduler
 *         starts.
 * @param  None
 * @return None
 */
void fw_update_init(void);

/**
 * @brief  Start the reception of an image file into the download slot.
 * @param  total_bytes  Size of the file (header plus image).
 * @return ::FW_OK, ::FW_ERR_BUSY or ::FW_ERR_SIZE.
 */
fw_result_t fw_update_begin(uint32_t total_bytes);

/**
 * @brief  Append received data.
 * @param  data  Next bytes of the file.
 * @param  len   Number of bytes.
 * @return ::FW_OK or an error code; after an error the reception is aborted.
 */
fw_result_t fw_update_write(const uint8_t *data, uint32_t len);

/**
 * @brief  End the reception and check the image.
 * @param  None
 * @return ::FW_OK when the download slot holds a valid image.
 */
fw_result_t fw_update_finish(void);

/**
 * @brief  Abort a reception. The download slot is left invalid.
 * @param  None
 * @return None
 */
void fw_update_abort(void);

/**
 * @brief  Request the installation of the image in a slot. The device
 *         restarts when the installation succeeds.
 * @param  slot  Slot number.
 * @return ::FW_OK when the request was accepted.
 */
fw_result_t fw_update_request_install(uint8_t slot);

/**
 * @brief  Request a copy of the running firmware into a slot.
 * @param  slot  Slot number.
 * @return ::FW_OK when the request was accepted.
 */
fw_result_t fw_update_request_capture(uint8_t slot);

/**
 * @brief  Execute pending requests. Called periodically from the power task;
 *         blocks for the duration of an installation or copy.
 * @param  None
 * @return None
 */
void fw_update_process(void);

/**
 * @brief  Read the service status.
 * @param  out  Receives the status.
 * @return None
 */
void fw_update_get_status(fwup_status_t *out);

/**
 * @brief  Firmware version stored in a slot.
 * @param  slot     Slot number.
 * @param  version  Receives the version 0x00MMmmpp.
 * @return true when the slot starts with a valid header.
 */
bool fw_update_slot_version(uint8_t slot, uint32_t *version);

#ifdef __cplusplus
}
#endif

#endif /* FW_UPDATE_H */
