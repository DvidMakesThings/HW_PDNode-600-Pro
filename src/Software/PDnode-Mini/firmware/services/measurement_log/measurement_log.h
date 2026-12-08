/**
 * @file    measurement_log.h
 * @brief   Background persistence fed exclusively by the central power task.
 */
#ifndef MEASUREMENT_LOG_H
#define MEASUREMENT_LOG_H
#include "measurement_store.h"

#define MEAS_PAGE_RECORDS 64U

/** Bounded history page. Allocate outside static SRAM (HTTP uses the RTOS heap). */
typedef struct
{
  uint64_t next;
  uint64_t end;
  uint32_t boot;
  uint32_t now_s;
  uint32_t dropped;
  uint32_t errors;
  uint32_t gaps;
  unsigned count;
  meas_record_t records[MEAS_PAGE_RECORDS];
} meas_page_t;

/**
 * @brief  Create the bounded sample queue and low-priority worker after settings load.
 * @param  None
 * @return true when resources were allocated; failures are reported in syslog.
 */
bool measurement_log_start(void);

/**
 * @brief  Queue one sample each second after central acquisition, without flash I/O.
 * @param  None
 * @return None
 */
void measurement_log_capture(void);

/**
 * @brief  Copy a bounded page, releasing all locks before network transmission.
 * @param  channel  Zero-based channel.
 * @param  cursor   Zero begins a snapshot, otherwise a returned next cursor.
 * @param  end      Zero follows the current tail, otherwise a fixed snapshot end.
 * @param  recent   On initial request, start near the latest five minutes.
 * @param  page     Receives samples, next cursor, snapshot end and logger status.
 * @return true on success; false means retry later (startup, update or flash error).
 */
bool measurement_log_page(uint8_t channel, uint64_t cursor, uint64_t end, bool recent, meas_page_t *page);

/**
 * @brief  Request erasing all measurement history in the external flash. The
 *         low-priority logger task erases the rings block by block; history
 *         reads answer "busy" meanwhile. Samples taken before the request are
 *         not written afterwards; the running boot session continues.
 * @param  None
 * @return true when the request was accepted.
 */
bool measurement_log_request_clear(void);

/**
 * @brief  Tell whether a clear is requested or running.
 * @param  None
 * @return true until the history is cleared.
 */
bool measurement_log_clearing(void);

#endif
