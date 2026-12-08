/**
 * @file    measurement_log.c
 * @brief   Queued persistence; no hardware acquisition in the logger or web server.
 */
#include "measurement_log.h"
#include "CONFIG.h"
#include "bsp_system.h"
#include "fw_update.h"
#include "health.h"
#include "pd_ports.h"
#include "power_mon.h"
#include "syslog.h"
#include "usba_ports.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"
#include <string.h>

/** Marker in meas_values_t.valid of a queued sample: the port output is off and
 *  the channel is not logged. Only used in RAM, never written to flash. */
#define SAMPLE_PORT_OFF 0x80000000U

typedef struct
{
  uint32_t uptime_s;
  meas_values_t values[MEAS_CHANNELS];
} sample_t;

static QueueHandle_t s_queue;
static SemaphoreHandle_t s_mutex;
static uint32_t s_dropped;
static uint32_t s_errors;
static uint32_t s_boot;
static uint32_t s_last_ms;
static bool s_ready;
static volatile bool s_clear_requested;
static volatile bool s_clearing;
/** Samples taken before a clear request (uptime in s) are not written after the clear. */
static volatile uint32_t s_discard_before_s;

/**
 * @brief  Check firmware update activity, which takes precedence over history I/O.
 * @param  None
 * @return true while the update service is idle.
 */
static bool flash_available(void)
{
  fwup_status_t status;
  fw_update_get_status(&status);
  return status.state == FWUP_STATE_IDLE;
}

/**
 * @brief  Write one queued sample, one channel at a time. Channels of ports
 *         whose output was off are skipped: nothing is logged for them.
 * @param  sample  Queued sample.
 * @return None
 */
static void log_sample(const sample_t *sample)
{
  if (sample->uptime_s < s_discard_before_s)
  {
    return;
  }
  for (uint8_t channel = 0U; channel < MEAS_CHANNELS; ++channel)
  {
    bool ok;
    if ((sample->values[channel].valid & SAMPLE_PORT_OFF) != 0U)
    {
      continue;
    }
    /* The driver arbitrates each flash operation with the update service.
       Do not pause for an entire upload: it can take arbitrarily long.
       Higher-priority update tasks run between our short operations. */
    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
    ok = meas_store_append(channel, sample->uptime_s, &sample->values[channel]);
    if (ok && !s_boot)
    {
      uint64_t begin, end;
      meas_record_t record;
      if (meas_store_bounds(channel, &begin, &end) &&
          (meas_store_read(channel, end - 1U, &record) == MEAS_READ_OK))
      {
        s_boot = record.boot;
      }
    }
    (void)xSemaphoreGive(s_mutex);
    if (!ok)
    {
      ++s_errors;
      if ((s_errors == 1U) || ((s_errors % 60U) == 0U))
      {
        syslog_write(SYSLOG_WARNING, "Measurement log: flash write failed, channel %u", (unsigned)channel + 1U);
      }
    }
    /* Let other flash consumers run between channels even after backlog. */
    vTaskDelay(pdMS_TO_TICKS(1U));
  }
}

/**
 * @brief  Recover the store, retrying once a second until it succeeds.
 * @param  None
 * @return None
 */
static void recover_store(void)
{
  while (!s_ready)
  {
    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_ready = meas_store_recover();
    (void)xSemaphoreGive(s_mutex);
    if (!s_ready)
    {
      ++s_errors;
      vTaskDelay(pdMS_TO_TICKS(1000U));
    }
  }
}

/**
 * @brief  Erase all measurement history, one block per flash lock, so readers
 *         (answered "busy" meanwhile) and the update service are not blocked
 *         for the whole clear. The running boot session continues afterwards.
 * @param  None
 * @return None
 */
static void clear_history(void)
{
  bool ok = true;
  s_clearing = true;
  s_clear_requested = false;
  s_dropped = 0U;
  s_errors = 0U;
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  meas_store_clear_begin();
  (void)xSemaphoreGive(s_mutex);
  for (uint32_t block = 0U; block < meas_store_clear_blocks(); ++block)
  {
    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
    ok = meas_store_clear_block(block) && ok;
    (void)xSemaphoreGive(s_mutex);
    vTaskDelay(pdMS_TO_TICKS(1U));
  }
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_ready = meas_store_clear_end();
  (void)xSemaphoreGive(s_mutex);
  s_boot = 0U;
  s_clearing = false;
  if (ok && s_ready)
  {
    syslog_write(SYSLOG_INFO, "Measurement history cleared");
  }
  else
  {
    ++s_errors;
    syslog_write(SYSLOG_WARNING, "Measurement history: clearing failed");
  }
}

/**
 * @brief  Persist queued samples at lower priority than acquisition and communications.
 * @param  argument  Unused.
 * @return None
 */
static void logger_task(void *argument)
{
  sample_t sample;
  (void)argument;
  health_task_register("measure-log", false);
  for (;;)
  {
    /* The timeout lets a clear request run even when no sample arrives. */
    bool received = xQueueReceive(s_queue, &sample, pdMS_TO_TICKS(1000U)) == pdTRUE;
    if (s_clear_requested)
    {
      clear_history();
    }
    recover_store();
    if (received)
    {
      log_sample(&sample);
    }
  }
}

/**
 * @brief  Allocate the worker and queue from the existing FreeRTOS heap.
 * @param  None
 * @return true on success.
 */
bool measurement_log_start(void)
{
  s_last_ms = bsp_millis();
  s_mutex = xSemaphoreCreateMutex();
  s_queue = xQueueCreate(CFG_MEAS_QUEUE_DEPTH, sizeof(sample_t));
  if ((s_mutex != NULL) && (s_queue != NULL) &&
      (xTaskCreate(logger_task, "measure-log", CFG_TASK_MEAS_STACK, NULL, CFG_TASK_MEAS_PRIO, NULL) == pdPASS))
  {
    return true;
  }
  if (s_queue != NULL)
  {
    vQueueDelete(s_queue);
    s_queue = NULL;
  }
  if (s_mutex != NULL)
  {
    vSemaphoreDelete(s_mutex);
    s_mutex = NULL;
  }
  syslog_write(SYSLOG_ERROR, "Measurement logging unavailable: insufficient RTOS heap");
  return false;
}

/**
 * @brief  Capture cached measurements at one-second intervals from the power task.
 * @param  None
 * @return None
 */
void measurement_log_capture(void)
{
  uint32_t now = bsp_millis();
  uint32_t intervals = (now - s_last_ms) / 1000U;
  sample_t sample = {0};
  power_mon_data_t input;
  if (!s_queue || !intervals)
  {
    return;
  }
  s_last_ms += intervals * 1000U;
  s_dropped += intervals - 1U;
  sample.uptime_s = bsp_uptime_s();
  for (uint8_t ch = 0U; ch < 4U; ++ch)
  {
    pd_port_info_t pd;
    if (!pd_ports_get(ch + 1U, &pd))
    {
      continue;
    }
    if (!pd_port_output_on(&pd))
    {
      sample.values[ch].valid = SAMPLE_PORT_OFF;
    }
    else if (pd.vbus_valid && ((now - pd.vbus_ms) <= CFG_MEAS_MAX_AGE_MS))
    {
      sample.values[ch].voltage_mv = pd.vbus_mv;
      sample.values[ch].valid = MEAS_VOLTAGE;
      /* HW 1.0.0 has no measured PD current/power. Never use contract data. */
    }
  }
  for (uint8_t ch = 0U; ch < 2U; ++ch)
  {
    usba_port_info_t usb;
    if (!usba_ports_get(ch + 1U, &usb))
    {
      continue;
    }
    if (!usba_port_output_on(&usb))
    {
      sample.values[ch + 4U].valid = SAMPLE_PORT_OFF;
    }
    else if (usb.meas_valid && ((now - usb.meas_ms) <= CFG_MEAS_MAX_AGE_MS))
    {
      sample.values[ch + 4U] = (meas_values_t){usb.voltage_mv, usb.current_ma, usb.power_mw, 7U};
    }
  }
  power_mon_get(&input);
  if (input.valid)
  {
    sample.values[6] = (meas_values_t){input.vin_mv, input.input_ma, input.input_mw, 7U};
  }
  if (xQueueSend(s_queue, &sample, 0U) != pdTRUE)
  {
    ++s_dropped;
  }
}

/**
 * @brief  Copy at most 64 cursor positions while holding the storage lock.
 * @param  channel  Channel number.
 * @param  cursor   Starting cursor or zero.
 * @param  end      Fixed snapshot end or zero.
 * @param  recent   Restrict catch-up to the latest 384 positions.
 * @param  page     Receives records and progress.
 * @return true on success; no network transmission happens under the lock.
 */
bool measurement_log_page(uint8_t channel, uint64_t cursor, uint64_t end, bool recent, meas_page_t *page)
{
  uint64_t begin, tail;
  bool ok = true;
  if (!s_mutex || !s_ready || !flash_available() ||
      (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(10U)) != pdTRUE))
  {
    return false;
  }
  if (!meas_store_bounds(channel, &begin, &tail) || (end > tail))
  {
    (void)xSemaphoreGive(s_mutex);
    return false;
  }
  memset(page, 0, sizeof(*page));
  if (!end)
  {
    end = tail;
    /* A cursor beyond the tail comes from before a clear: follow from the start again. */
    if (cursor > tail)
    {
      cursor = 0U;
    }
  }
  if (!cursor)
  {
    cursor = begin;
  }
  if (recent && (end > cursor + 384U))
  {
    cursor = end - 384U;
  }
  if (cursor < begin)
  {
    page->gaps = (uint32_t)(begin - cursor);
    cursor = begin;
  }
  for (unsigned scanned = 0U; (cursor < end) && (scanned < MEAS_PAGE_RECORDS); ++scanned, ++cursor)
  {
    meas_read_result_t result = meas_store_read(channel, cursor, &page->records[page->count]);
    if (result == MEAS_READ_IO)
    {
      ok = false;
      break;
    }
    if (result == MEAS_READ_OK)
    {
      ++page->count;
    }
    else if ((cursor % MEAS_SECTOR_SLOTS) != 0U)
    {
      ++page->gaps;
    }
  }
  page->next = cursor;
  page->end = end;
  page->boot = s_boot;
  page->now_s = bsp_uptime_s();
  page->dropped = s_dropped;
  page->errors = s_errors;
  (void)xSemaphoreGive(s_mutex);
  return ok;
}

/**
 * @brief  Request erasing all measurement history; the logger task performs it.
 * @param  None
 * @return true when the request was accepted (logging is running).
 */
bool measurement_log_request_clear(void)
{
  if (s_queue == NULL)
  {
    return false;
  }
  s_discard_before_s = bsp_uptime_s();
  s_clear_requested = true;
  return true;
}

/**
 * @brief  Tell whether a clear is requested or running.
 * @param  None
 * @return true until the history is cleared.
 */
bool measurement_log_clearing(void)
{
  return s_clear_requested || s_clearing;
}
