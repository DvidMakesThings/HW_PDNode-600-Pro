/**
 * @file    syslog.h
 * @brief   Event log kept in RAM (ring buffer), readable through every
 *          interface.
 */

#ifndef SYSLOG_H
#define SYSLOG_H

#include <stdbool.h>
#include <stdint.h>

#include "CONFIG.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Severity of a log entry. */
typedef enum
{
  SYSLOG_INFO = 0,  /**< Normal event. */
  SYSLOG_WARNING,   /**< Abnormal condition, operation continues. */
  SYSLOG_ERROR      /**< Function not available. */
} syslog_level_t;

/** One log entry. */
typedef struct
{
  uint32_t       sequence;                  /**< Running number of the entry, starts at 1. */
  uint32_t       uptime_s;                  /**< Uptime when the entry was written. */
  syslog_level_t level;                     /**< Severity. */
  char           text[CFG_SYSLOG_TEXT_MAX]; /**< Message, zero terminated. */
} syslog_entry_t;

/**
 * @brief  Create the log mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void syslog_init(void);

/**
 * @brief  Append a message to the log. Must not be called from an interrupt.
 * @param  level   Severity.
 * @param  format  printf-style format string (no floating point).
 * @param  ...     Arguments of the format string.
 * @return None
 */
void syslog_write(syslog_level_t level, const char *format, ...) __attribute__((format(printf, 2, 3)));

/**
 * @brief  Number of entries currently held.
 * @param  None
 * @return Entry count, at most CFG_SYSLOG_ENTRIES.
 */
uint32_t syslog_count(void);

/**
 * @brief  Copy one entry out of the log.
 * @param  index  0 = oldest entry held, syslog_count() - 1 = newest.
 * @param  entry  Receives the entry.
 * @return true when the entry exists.
 */
bool syslog_read(uint32_t index, syslog_entry_t *entry);

#ifdef __cplusplus
}
#endif

#endif /* SYSLOG_H */
