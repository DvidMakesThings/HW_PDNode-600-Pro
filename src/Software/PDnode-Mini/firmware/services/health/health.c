/**
 * @file    health.c
 * @brief   Device health flags shared by all services and interfaces, their
 *          history since start-up, and the task list with the stack usage.
 */

#include "health.h"

#include <stddef.h>
#include <string.h>

#include "CONFIG.h"
#include "bsp_system.h"
#include "syslog.h"
#include "FreeRTOS.h"
#include "task.h"

/** A registered task. */
typedef struct
{
  TaskHandle_t      handle;     /**< Task, NULL = entry not used. */
  const char       *name;       /**< Name for the event log. */
  bool              supervised; /**< The watchdog depends on this task. */
  volatile uint32_t alive_ms;   /**< Time of the last progress report. */
} health_task_t;

/** Current health flags. */
static volatile uint32_t s_flags;
/** Flags that were set at least once since start-up. */
static volatile uint32_t s_history;
/** Record of every flag. */
static health_event_t s_events[HEALTH_FLAG_COUNT];
/** Cause of the last occurrence of every flag. */
static char s_details[HEALTH_FLAG_COUNT][HEALTH_DETAIL_MAX];
/** Registered tasks. */
static health_task_t s_tasks[HEALTH_TASKS_MAX];

/** An entry of the task list. */
typedef struct
{
  TaskHandle_t handle;                      /**< Task. */
  char         name[HEALTH_TASK_NAME_MAX];  /**< Name of the task. */
  uint32_t     stack_free_bytes;            /**< Smallest free stack since the task was started. */
} health_stack_t;

/** Task list. */
static health_stack_t s_stacks[HEALTH_STACKS_MAX];
/** Number of entries in the task list. */
static volatile uint8_t s_stack_count;
/** Time of the last reading of the task list. */
static uint32_t s_stacks_ms;
#if (configUSE_TRACE_FACILITY == 1)
/** Task states as the kernel reports them. */
static TaskStatus_t s_scan[HEALTH_STACKS_MAX];
#endif

/**
 * @brief  Write one entry of the task list. The scheduler is suspended.
 * @param  index       Position in the list.
 * @param  handle      Task.
 * @param  name        Name of the task.
 * @param  free_words  Smallest free stack in stack words.
 * @return None
 */
static void stack_entry(size_t index, TaskHandle_t handle, const char *name, uint32_t free_words)
{
  s_stacks[index].handle = handle;
  (void)strncpy(s_stacks[index].name, name, HEALTH_TASK_NAME_MAX - 1U);
  s_stacks[index].name[HEALTH_TASK_NAME_MAX - 1U] = '\0';
  s_stacks[index].stack_free_bytes = free_words * (uint32_t)sizeof(StackType_t);
}

/**
 * @brief  Bit number of a flag.
 * @param  flag  Flag with exactly one bit set.
 * @return Bit number, or HEALTH_FLAG_COUNT when the flag is not in use.
 */
static uint32_t flag_bit(health_flag_t flag)
{
  for (uint32_t bit = 0U; bit < HEALTH_FLAG_COUNT; bit++)
  {
    if ((uint32_t)flag == (1UL << bit))
    {
      return bit;
    }
  }
  return HEALTH_FLAG_COUNT;
}

/**
 * @brief  Set or clear a health flag. May be called from any task.
 * @param  flag    Flag to change.
 * @param  active  true = condition present.
 * @return None
 */
void health_set(health_flag_t flag, bool active)
{
  bool changed;
  uint32_t bit = flag_bit(flag);
  uint32_t now_s = bsp_uptime_s();
  const char *name = health_flag_name(bit);

  taskENTER_CRITICAL();
  uint32_t before = s_flags;
  if (active)
  {
    s_flags |= (uint32_t)flag;
  }
  else
  {
    s_flags &= ~(uint32_t)flag;
  }
  changed = (before != s_flags);
  if (changed && (bit < HEALTH_FLAG_COUNT))
  {
    if (active)
    {
      s_history |= (uint32_t)flag;
      s_events[bit].count++;
      s_events[bit].set_s = now_s;
    }
    else
    {
      s_events[bit].cleared_s = now_s;
    }
  }
  taskEXIT_CRITICAL();

  if (changed)
  {
    syslog_write(active ? SYSLOG_WARNING : SYSLOG_INFO, "health flag %s (0x%05lX) %s", (name != NULL) ? name : "?",
                 (unsigned long)flag, active ? "set" : "cleared");
  }
}

/**
 * @brief  Record the cause of a health flag. The text is kept after the flag
 *         is cleared.
 * @param  flag  Flag the text belongs to.
 * @param  text  Cause, terminated; cut to HEALTH_DETAIL_MAX - 1 characters.
 * @return None
 */
void health_set_detail(health_flag_t flag, const char *text)
{
  uint32_t bit = flag_bit(flag);

  if ((bit >= HEALTH_FLAG_COUNT) || (text == NULL))
  {
    return;
  }
  taskENTER_CRITICAL();
  (void)strncpy(s_details[bit], text, HEALTH_DETAIL_MAX - 1U);
  s_details[bit][HEALTH_DETAIL_MAX - 1U] = '\0';
  taskEXIT_CRITICAL();
}

/**
 * @brief  Read the cause recorded for a health flag.
 * @param  bit   Bit number of the flag, 0..HEALTH_FLAG_COUNT-1.
 * @param  text  Receives the cause; empty when none was recorded.
 * @param  size  Size of the buffer.
 * @return true when the bit is in use.
 */
bool health_detail_get(uint32_t bit, char *text, size_t size)
{
  if ((bit >= HEALTH_FLAG_COUNT) || (text == NULL) || (size == 0U))
  {
    return false;
  }
  taskENTER_CRITICAL();
  (void)strncpy(text, s_details[bit], size - 1U);
  taskEXIT_CRITICAL();
  text[size - 1U] = '\0';
  return true;
}

/**
 * @brief  Clear the fault history; a flag that is set keeps its cause and
 *         setting time and counts once.
 * @param  None
 * @return None
 */
void health_history_clear(void)
{
  taskENTER_CRITICAL();
  s_history = s_flags;
  for (uint32_t bit = 0U; bit < HEALTH_FLAG_COUNT; bit++)
  {
    if ((s_flags & (1UL << bit)) != 0U)
    {
      s_events[bit].count = 1U;
      s_events[bit].cleared_s = 0U;
    }
    else
    {
      (void)memset(&s_events[bit], 0, sizeof(s_events[bit]));
      s_details[bit][0] = '\0';
    }
  }
  taskEXIT_CRITICAL();
  syslog_write(SYSLOG_INFO, "fault history cleared");
}

/**
 * @brief  Read all health flags.
 * @param  None
 * @return Bit mask of ::health_flag_t values.
 */
uint32_t health_get(void)
{
  return s_flags;
}

/**
 * @brief  Flags that were set at least once since start-up.
 * @param  None
 * @return Bit mask of ::health_flag_t values.
 */
uint32_t health_history(void)
{
  return s_history;
}

/**
 * @brief  Read the record of one health flag.
 * @param  bit    Bit number of the flag, 0..HEALTH_FLAG_COUNT-1.
 * @param  event  Receives the record.
 * @return true when the bit is in use.
 */
bool health_event_get(uint32_t bit, health_event_t *event)
{
  if ((event == NULL) || (bit >= HEALTH_FLAG_COUNT))
  {
    return false;
  }
  taskENTER_CRITICAL();
  *event = s_events[bit];
  taskEXIT_CRITICAL();
  return true;
}

/**
 * @brief  Enter the calling task in the task list. The list is what the
 *         diagnostics show (free stack); a supervised task additionally has
 *         to call health_task_alive() at least every
 *         CFG_WATCHDOG_TASK_TIMEOUT_MS, otherwise the watchdog is no longer
 *         refreshed.
 * @param  name        Task name for the event log and the diagnostics. Must
 *                     stay valid.
 * @param  supervised  true = the watchdog depends on this task.
 * @return None
 */
void health_task_register(const char *name, bool supervised)
{
  TaskHandle_t self = xTaskGetCurrentTaskHandle();

  taskENTER_CRITICAL();
  for (size_t i = 0U; i < HEALTH_TASKS_MAX; i++)
  {
    if ((s_tasks[i].handle == NULL) || (s_tasks[i].handle == self))
    {
      s_tasks[i].name = name;
      s_tasks[i].supervised = supervised;
      s_tasks[i].alive_ms = bsp_millis();
      s_tasks[i].handle = self;
      break;
    }
  }
  taskEXIT_CRITICAL();
}

/**
 * @brief  Report that the calling task makes progress. Has no effect for a
 *         task that is not supervised, so it may be called from service
 *         functions that run in the context of different tasks.
 * @param  None
 * @return None
 */
void health_task_alive(void)
{
  TaskHandle_t self = xTaskGetCurrentTaskHandle();

  for (size_t i = 0U; i < HEALTH_TASKS_MAX; i++)
  {
    if (s_tasks[i].handle == self)
    {
      s_tasks[i].alive_ms = bsp_millis();
      break;
    }
  }
}

/**
 * @brief  Check the supervised tasks. Sets ::HEALTH_TASK_STALLED and writes a
 *         log entry when a task stopped reporting.
 * @param  None
 * @return true while every supervised task reported in time.
 */
bool health_tasks_ok(void)
{
  const char *stalled = NULL;
  uint32_t now = bsp_millis();

  for (size_t i = 0U; i < HEALTH_TASKS_MAX; i++)
  {
    if ((s_tasks[i].handle != NULL) && s_tasks[i].supervised &&
        ((now - s_tasks[i].alive_ms) > CFG_WATCHDOG_TASK_TIMEOUT_MS))
    {
      stalled = s_tasks[i].name;
      break;
    }
  }
  if ((stalled != NULL) && ((s_flags & (uint32_t)HEALTH_TASK_STALLED) == 0U))
  {
    syslog_write(SYSLOG_ERROR, "task %s stopped responding, watchdog is no longer refreshed", stalled);
    health_set_detail(HEALTH_TASK_STALLED, stalled);
  }
  health_set(HEALTH_TASK_STALLED, stalled != NULL);
  return stalled == NULL;
}

/**
 * @brief  Read the stack usage of all tasks into the task list. Does nothing
 *         until CFG_STACK_SCAN_PERIOD_MS has passed since the last reading.
 *         The list holds every task of the scheduler when the kernel is
 *         built with configUSE_TRACE_FACILITY, otherwise the registered
 *         tasks.
 * @param  None
 * @return None
 */
void health_stacks_update(void)
{
  uint32_t now = bsp_millis();
  size_t count = 0U;

  if ((s_stack_count != 0U) && ((now - s_stacks_ms) < CFG_STACK_SCAN_PERIOD_MS))
  {
    return;
  }
  s_stacks_ms = now;

  vTaskSuspendAll();
#if (configUSE_TRACE_FACILITY == 1)
  count = (size_t)uxTaskGetSystemState(s_scan, HEALTH_STACKS_MAX, NULL);
  /* In the order of creation, so that a task keeps its position. */
  for (size_t i = 1U; i < count; i++)
  {
    TaskStatus_t entry = s_scan[i];
    size_t k = i;

    while ((k > 0U) && (s_scan[k - 1U].xTaskNumber > entry.xTaskNumber))
    {
      s_scan[k] = s_scan[k - 1U];
      k--;
    }
    s_scan[k] = entry;
  }
  for (size_t i = 0U; i < count; i++)
  {
    stack_entry(i, s_scan[i].xHandle, s_scan[i].pcTaskName, (uint32_t)s_scan[i].usStackHighWaterMark);
  }
#endif
  if (count == 0U)
  {
    for (size_t i = 0U; i < HEALTH_TASKS_MAX; i++)
    {
      if (s_tasks[i].handle != NULL)
      {
        stack_entry(count, s_tasks[i].handle, s_tasks[i].name,
                    (uint32_t)uxTaskGetStackHighWaterMark(s_tasks[i].handle));
        count++;
      }
    }
  }
  s_stack_count = (uint8_t)count;
  (void)xTaskResumeAll();
}

/**
 * @brief  Number of tasks in the task list.
 * @param  None
 * @return Number of tasks.
 */
uint8_t health_task_count(void)
{
  return s_stack_count;
}

/**
 * @brief  Read the state of one task of the task list.
 * @param  index  Position in the task list, 0..health_task_count()-1.
 * @param  info   Receives the state.
 * @return true when the entry exists.
 */
bool health_task_get(uint8_t index, health_task_info_t *info)
{
  bool found = false;

  if (info == NULL)
  {
    return false;
  }
  taskENTER_CRITICAL();
  if (index < s_stack_count)
  {
    (void)memcpy(info->name, s_stacks[index].name, sizeof(info->name));
    info->stack_free_bytes = s_stacks[index].stack_free_bytes;
    info->supervised = false;
    info->alive_age_ms = 0U;
    for (size_t i = 0U; i < HEALTH_TASKS_MAX; i++)
    {
      if (s_tasks[i].handle == s_stacks[index].handle)
      {
        (void)strncpy(info->name, s_tasks[i].name, sizeof(info->name) - 1U);
        info->name[sizeof(info->name) - 1U] = '\0';
        info->supervised = s_tasks[i].supervised;
        info->alive_age_ms = bsp_millis() - s_tasks[i].alive_ms;
        break;
      }
    }
    found = true;
  }
  taskEXIT_CRITICAL();
  return found;
}

/**
 * @brief  Short name of a health flag, for metrics and diagnostics.
 * @param  bit  Bit number of the flag, 0 = ::HEALTH_PGOOD_LOW.
 * @return Name, or NULL when the bit is not used.
 */
const char *health_flag_name(uint32_t bit)
{
  static const char *const names[HEALTH_FLAG_COUNT] = {
    "pgood_low", "vin_under", "vin_over", "pd_comm", "pd_fault", "usba_fault", "usb_host_fault", "expander",
    "settings", "ext_flash", "ethernet", "can_bus_off", "usb_stack", "power_monitor", "adc", "task_stalled",
    "pd_profile", "eeprom", "phy", "usba_limit",
  };

  return (bit < HEALTH_FLAG_COUNT) ? names[bit] : NULL;
}
