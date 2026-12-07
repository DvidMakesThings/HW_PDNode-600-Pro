/**
 * @file    fw_update.c
 * @brief   Firmware update service: reception, checking and installation
 *          requests.
 */

#include "fw_update.h"

#include <stddef.h>

#include "CONFIG.h"
#include "fw_install.h"
#include "health.h"
#include "syslog.h"
#include "FreeRTOS.h"
#include "semphr.h"

/** Request waiting for fw_update_process(). */
typedef enum
{
  REQUEST_NONE = 0,  /**< Nothing requested. */
  REQUEST_INSTALL,   /**< Install the image of s_request_slot. */
  REQUEST_CAPTURE    /**< Copy the running firmware to s_request_slot. */
} request_t;

/** Mutex protecting the variables below, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;
/** Current state. */
static fwup_state_t s_state;
/** Result of the last finished operation. */
static fw_result_t s_last_result;
/** Progress of the current operation in percent. */
static volatile uint8_t s_progress;
/** Pending request and its slot. */
static request_t s_request;
static uint8_t s_request_slot;
/** Size of the file being received and number of bytes stored so far. */
static uint32_t s_rx_total;
static uint32_t s_rx_done;
/** End of the erased area of the download slot. */
static uint32_t s_rx_erased;
static bool s_marks_checked;

/**
 * @brief  Progress callback of the store and install functions.
 * @param  done   Units finished.
 * @param  total  Units in total.
 * @return None
 */
static void on_progress(uint32_t done, uint32_t total)
{
  s_progress = (total != 0U) ? (uint8_t)(((uint64_t)done * 100U) / total) : 0U;
  /* Long transfers and installations keep the calling task alive for the
     watchdog supervision. */
  health_task_alive();
}

/**
 * @brief  Change the state when the current state allows it.
 * @param  from  Required current state.
 * @param  to    New state.
 * @return true when the state was changed.
 */
static bool transition(fwup_state_t from, fwup_state_t to)
{
  bool ok;

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  ok = (s_state == from);
  if (ok)
  {
    s_state = to;
    s_progress = 0U;
  }
  (void)xSemaphoreGive(s_mutex);
  return ok;
}

/**
 * @brief  Return to the idle state and record a result.
 * @param  result  Result of the finished operation.
 * @return The result.
 */
static fw_result_t finish(fw_result_t result)
{
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_state = FWUP_STATE_IDLE;
  s_last_result = result;
  (void)xSemaphoreGive(s_mutex);
  return result;
}

/**
 * @brief  Make the download slot invalid after a failed or aborted reception,
 *         so that a partial image is never offered for installation.
 * @param  None
 * @return None
 */
static void discard_download(void)
{
  (void)fw_store_erase(CFG_FWSTORE_SLOT_DOWNLOAD, 0U, CFG_W25Q_BLOCK_BYTES);
}

/**
 * @brief  Create the service mutex. Must be called before the scheduler
 *         starts.
 * @param  None
 * @return None
 */
void fw_update_init(void)
{
  s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_storage);
  s_marks_checked = false;
}

/**
 * @brief  Take over the result the bootloader left in an installation mark
 *         and remove the mark. A mark that is still pending means that the
 *         bootloader did not act on it.
 * @param  None
 * @return None
 */
static void report_marks(void)
{
  for (uint8_t slot = 0U; slot < CFG_FWSTORE_SLOT_COUNT; slot++)
  {
    uint32_t image_crc;
    uint32_t state;

    if (fw_store_mark_read(slot, &image_crc, &state))
    {
      fw_result_t result = (state == FW_MARK_PENDING) ? FW_ERR_BOOT : (fw_result_t)state;

      syslog_write((result == FW_OK) ? SYSLOG_INFO : SYSLOG_ERROR, "FW: installation from slot %u: %s",
                   (unsigned)slot, fw_result_text(result));
      (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
      s_last_result = result;
      (void)xSemaphoreGive(s_mutex);
      (void)fw_store_mark_clear(slot);
    }
  }
}

/**
 * @brief  Start the reception of an image file into the download slot.
 * @param  total_bytes  Size of the file (header plus image).
 * @return ::FW_OK, ::FW_ERR_BUSY or ::FW_ERR_SIZE.
 */
fw_result_t fw_update_begin(uint32_t total_bytes)
{
  if ((total_bytes <= FW_IMAGE_HEADER_SIZE) || (total_bytes > (FW_IMAGE_HEADER_SIZE + CFG_FW_IMAGE_MAX_BYTES)))
  {
    return FW_ERR_SIZE;
  }
  if (!transition(FWUP_STATE_IDLE, FWUP_STATE_RECEIVING))
  {
    return FW_ERR_BUSY;
  }
  s_rx_total = total_bytes;
  s_rx_done = 0U;
  s_rx_erased = 0U;
  (void)fw_store_mark_clear(CFG_FWSTORE_SLOT_DOWNLOAD);
  return FW_OK;
}

/**
 * @brief  Append received data.
 * @param  data  Next bytes of the file.
 * @param  len   Number of bytes.
 * @return ::FW_OK or an error code; after an error the reception is aborted.
 */
fw_result_t fw_update_write(const uint8_t *data, uint32_t len)
{
  fw_result_t result = FW_OK;

  if (s_state != FWUP_STATE_RECEIVING)
  {
    return FW_ERR_SEQUENCE;
  }
  if ((data == NULL) || (len > (s_rx_total - s_rx_done)))
  {
    result = FW_ERR_SIZE;
  }
  /* Erase block by block, just ahead of the data. */
  while ((result == FW_OK) && ((s_rx_done + len) > s_rx_erased))
  {
    result = fw_store_erase(CFG_FWSTORE_SLOT_DOWNLOAD, s_rx_erased, CFG_W25Q_BLOCK_BYTES);
    s_rx_erased += CFG_W25Q_BLOCK_BYTES;
  }
  if (result == FW_OK)
  {
    result = fw_store_write(CFG_FWSTORE_SLOT_DOWNLOAD, s_rx_done, data, len);
  }
  if (result != FW_OK)
  {
    syslog_write(SYSLOG_ERROR, "FW: reception failed: %s", fw_result_text(result));
    discard_download();
    return finish(result);
  }
  s_rx_done += len;
  on_progress(s_rx_done, s_rx_total);
  return FW_OK;
}

/**
 * @brief  End the reception and check the image.
 * @param  None
 * @return ::FW_OK when the download slot holds a valid image.
 */
fw_result_t fw_update_finish(void)
{
  fw_image_header_t header;
  fw_result_t result;

  if (!transition(FWUP_STATE_RECEIVING, FWUP_STATE_VERIFYING))
  {
    return FW_ERR_SEQUENCE;
  }
  if (s_rx_done != s_rx_total)
  {
    result = FW_ERR_SIZE;
  }
  else
  {
    result = fw_store_verify(CFG_FWSTORE_SLOT_DOWNLOAD, &header, on_progress);
    if ((result == FW_OK) && ((FW_IMAGE_HEADER_SIZE + header.image_size) != s_rx_total))
    {
      result = FW_ERR_SIZE;
    }
  }
  if (result == FW_OK)
  {
    syslog_write(SYSLOG_INFO, "FW: image %u.%u.%u received, %u bytes", (unsigned)((header.fw_version >> 16) & 0xFFU),
                 (unsigned)((header.fw_version >> 8) & 0xFFU), (unsigned)(header.fw_version & 0xFFU),
                 (unsigned)header.image_size);
  }
  else
  {
    syslog_write(SYSLOG_ERROR, "FW: received image rejected: %s", fw_result_text(result));
    discard_download();
  }
  return finish(result);
}

/**
 * @brief  Abort a reception. The download slot is left invalid.
 * @param  None
 * @return None
 */
void fw_update_abort(void)
{
  if (transition(FWUP_STATE_RECEIVING, FWUP_STATE_IDLE))
  {
    discard_download();
    (void)finish(FW_ERR_SEQUENCE);
    syslog_write(SYSLOG_WARNING, "FW: reception aborted");
  }
}

/**
 * @brief  Store a request for fw_update_process().
 * @param  request  Requested operation.
 * @param  slot     Slot number.
 * @return ::FW_OK, ::FW_ERR_PARAM or ::FW_ERR_BUSY.
 */
static fw_result_t post_request(request_t request, uint8_t slot)
{
  fw_result_t result = FW_OK;

  if (slot >= CFG_FWSTORE_SLOT_COUNT)
  {
    return FW_ERR_PARAM;
  }
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  if ((s_state != FWUP_STATE_IDLE) || (s_request != REQUEST_NONE))
  {
    result = FW_ERR_BUSY;
  }
  else
  {
    s_request = request;
    s_request_slot = slot;
  }
  (void)xSemaphoreGive(s_mutex);
  return result;
}

/**
 * @brief  Request the installation of the image in a slot. The device
 *         restarts when the installation succeeds.
 * @param  slot  Slot number.
 * @return ::FW_OK when the request was accepted.
 */
fw_result_t fw_update_request_install(uint8_t slot)
{
  fw_image_header_t header;
  fw_result_t result;

  /* Quick plausibility check, so that the caller gets an immediate answer;
     the complete check is part of the installation. */
  result = fw_store_read_header(slot, &header);
  return (result == FW_OK) ? post_request(REQUEST_INSTALL, slot) : result;
}

/**
 * @brief  Request a copy of the running firmware into a slot.
 * @param  slot  Slot number.
 * @return ::FW_OK when the request was accepted.
 */
fw_result_t fw_update_request_capture(uint8_t slot)
{
  return post_request(REQUEST_CAPTURE, slot);
}

/**
 * @brief  Execute pending requests. Called periodically from the power task;
 *         blocks for the duration of an installation or copy.
 * @param  None
 * @return None
 */
void fw_update_process(void)
{
  request_t request;
  uint8_t slot;
  fw_result_t result;

  if (!s_marks_checked)
  {
    s_marks_checked = true;
    report_marks();
  }
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  request = s_request;
  slot = s_request_slot;
  if ((request != REQUEST_NONE) && (s_state == FWUP_STATE_IDLE))
  {
    s_request = REQUEST_NONE;
    s_state = (request == REQUEST_INSTALL) ? FWUP_STATE_INSTALLING : FWUP_STATE_COPYING;
    s_progress = 0U;
  }
  else
  {
    request = REQUEST_NONE;
  }
  (void)xSemaphoreGive(s_mutex);

  if (request == REQUEST_CAPTURE)
  {
    result = fw_store_capture_running(slot, on_progress);
    syslog_write((result == FW_OK) ? SYSLOG_INFO : SYSLOG_ERROR, "FW: copy of running firmware to slot %u: %s",
                 (unsigned)slot, fw_result_text(result));
    (void)finish(result);
  }
  else if (request == REQUEST_INSTALL)
  {
    result = FW_OK;
#if CFG_FWUP_KEEP_ROLLBACK_IMAGE
    if (slot != CFG_FWSTORE_SLOT_ROLLBACK)
    {
      result = fw_store_capture_running(CFG_FWSTORE_SLOT_ROLLBACK, on_progress);
      if (result != FW_OK)
      {
        syslog_write(SYSLOG_ERROR, "FW: rollback copy failed: %s", fw_result_text(result));
      }
    }
#endif
    if (result == FW_OK)
    {
      /* Does not return when the image is handed to the bootloader. */
      result = fw_install_slot(slot, on_progress);
      syslog_write(SYSLOG_ERROR, "FW: installation not started: %s", fw_result_text(result));
    }
    (void)finish(result);
  }
  else
  {
    /* Nothing to do. */
  }
}

/**
 * @brief  Read the service status.
 * @param  out  Receives the status.
 * @return None
 */
void fw_update_get_status(fwup_status_t *out)
{
  if (out == NULL)
  {
    return;
  }
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  out->state = s_state;
  out->last_result = s_last_result;
  out->progress = s_progress;
  (void)xSemaphoreGive(s_mutex);
}

/**
 * @brief  Firmware version stored in a slot.
 * @param  slot     Slot number.
 * @param  version  Receives the version 0x00MMmmpp.
 * @return true when the slot starts with a valid header.
 */
bool fw_update_slot_version(uint8_t slot, uint32_t *version)
{
  fw_image_header_t header;
  bool idle;

  if (version == NULL)
  {
    return false;
  }
  /* While an operation runs, the slots are in use by it. */
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  idle = (s_state == FWUP_STATE_IDLE);
  (void)xSemaphoreGive(s_mutex);

  if (!idle || (fw_store_read_header(slot, &header) != FW_OK))
  {
    return false;
  }
  *version = header.fw_version;
  return true;
}
