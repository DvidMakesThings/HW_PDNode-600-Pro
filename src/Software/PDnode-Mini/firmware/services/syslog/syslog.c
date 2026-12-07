/**
 * @file    syslog.c
 * @brief   Event log kept in RAM (ring buffer).
 */

#include "syslog.h"

#include <stdarg.h>
#include <stdio.h>

#include "bsp_system.h"
#include "FreeRTOS.h"
#include "semphr.h"

/** Log storage. */
static syslog_entry_t s_entries[CFG_SYSLOG_ENTRIES];
/** Index of the slot the next entry is written to. */
static uint32_t s_next;
/** Number of valid entries. */
static uint32_t s_count;
/** Running number of the last entry. */
static uint32_t s_sequence;
/** Mutex protecting the log, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;

/**
 * @brief  Take the log mutex when the scheduler runs.
 * @param  None
 * @return None
 */
static void lock(void)
{
  if ((s_mutex != NULL) && (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING))
  {
    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  }
}

/**
 * @brief  Release the log mutex when the scheduler runs.
 * @param  None
 * @return None
 */
static void unlock(void)
{
  if ((s_mutex != NULL) && (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING))
  {
    (void)xSemaphoreGive(s_mutex);
  }
}

/**
 * @brief  Create the log mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void syslog_init(void)
{
  s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_storage);
}

/**
 * @brief  Append a message to the log. Must not be called from an interrupt.
 * @param  level   Severity.
 * @param  format  printf-style format string (no floating point).
 * @param  ...     Arguments of the format string.
 * @return None
 */
void syslog_write(syslog_level_t level, const char *format, ...)
{
  va_list args;
  uint32_t uptime = bsp_uptime_s();

  lock();
  syslog_entry_t *entry = &s_entries[s_next];

  entry->sequence = ++s_sequence;
  entry->uptime_s = uptime;
  entry->level = level;
  va_start(args, format);
  (void)vsnprintf(entry->text, sizeof(entry->text), format, args);
  va_end(args);

  s_next = (s_next + 1U) % CFG_SYSLOG_ENTRIES;
  if (s_count < CFG_SYSLOG_ENTRIES)
  {
    s_count++;
  }
  unlock();
}

/**
 * @brief  Number of entries currently held.
 * @param  None
 * @return Entry count, at most CFG_SYSLOG_ENTRIES.
 */
uint32_t syslog_count(void)
{
  return s_count;
}

/**
 * @brief  Copy one entry out of the log.
 * @param  index  0 = oldest entry held, syslog_count() - 1 = newest.
 * @param  entry  Receives the entry.
 * @return true when the entry exists.
 */
bool syslog_read(uint32_t index, syslog_entry_t *entry)
{
  bool found = false;

  if (entry == NULL)
  {
    return false;
  }
  lock();
  if (index < s_count)
  {
    uint32_t oldest = (s_next + CFG_SYSLOG_ENTRIES - s_count) % CFG_SYSLOG_ENTRIES;

    *entry = s_entries[(oldest + index) % CFG_SYSLOG_ENTRIES];
    found = true;
  }
  unlock();
  return found;
}
