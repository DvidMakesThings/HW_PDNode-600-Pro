/**
 * @file    health.h
 * @brief   Device health flags shared by all services and interfaces.
 *
 * Every service reports the conditions it detects as one flag. The set of
 * flags is what the web UI, USB-CDC, CAN and SNMP present as "device status",
 * and what the heartbeat LED reflects.
 */

#ifndef HEALTH_H
#define HEALTH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Health flags. The numeric values are part of the external interfaces. */
typedef enum
{
  HEALTH_PGOOD_LOW       = 0x00000001UL, /**< PGOOD_COMBINED inactive: 3.3 V or 5 V rail not good. */
  HEALTH_VIN_UNDER       = 0x00000002UL, /**< Supply voltage below CFG_VIN_UNDERVOLTAGE_MV. */
  HEALTH_VIN_OVER        = 0x00000004UL, /**< Supply voltage above CFG_VIN_OVERVOLTAGE_MV. */
  HEALTH_PD_COMM         = 0x00000008UL, /**< A USB-PD controller does not answer. */
  HEALTH_PD_FAULT        = 0x00000010UL, /**< A USB-PD controller reports a fault. */
  HEALTH_USBA_FAULT      = 0x00000020UL, /**< A rear USB-A power switch reports a fault. */
  HEALTH_USB_HOST_FAULT  = 0x00000040UL, /**< The front USB-A power switch reports a fault. */
  HEALTH_EXPANDER        = 0x00000080UL, /**< MCP23017 or TCA9548A does not answer. */
  HEALTH_SETTINGS        = 0x00000100UL, /**< Settings could not be loaded or stored. */
  HEALTH_EXT_FLASH       = 0x00000200UL, /**< W25Q128JV not detected. */
  HEALTH_ETHERNET        = 0x00000400UL, /**< Network stack or PHY initialisation failed. */
  HEALTH_CAN_BUS_OFF     = 0x00000800UL, /**< CAN controller is bus-off. */
  HEALTH_USB_STACK       = 0x00001000UL, /**< USB stack could not be started. */
  HEALTH_POWER_MONITOR   = 0x00002000UL, /**< PAC1720 does not answer. */
  HEALTH_ADC             = 0x00004000UL, /**< An ADC conversion failed. */
  HEALTH_TASK_STALLED    = 0x00008000UL, /**< A supervised task stopped reporting progress. */
  HEALTH_PD_PROFILE      = 0x00010000UL, /**< A power profile could not be written to a USB-PD controller. */
  HEALTH_EEPROM          = 0x00020000UL, /**< AT24C256C does not answer. */
  HEALTH_PHY             = 0x00040000UL, /**< The Ethernet PHY does not answer on the management interface. */
  HEALTH_USBA_LIMIT      = 0x00080000UL  /**< A monitoring limit of an enabled rear USB-A port is violated. */
} health_flag_t;

/** Largest number of tasks in the task list. */
#define HEALTH_TASKS_MAX   8U
/** Largest number of tasks in the task list (application and middleware tasks). */
#define HEALTH_STACKS_MAX  24U
/** Size of a task name including the terminating zero. */
#define HEALTH_TASK_NAME_MAX 16U

/** Number of health flags in use: bits 0..HEALTH_FLAG_COUNT-1. */
#define HEALTH_FLAG_COUNT  20U

/** Size of the cause text of a health flag including the terminating zero. */
#define HEALTH_DETAIL_MAX  48U

/** Flags that make the heartbeat LED show the fault pattern. */
#define HEALTH_FAULT_MASK  (HEALTH_PGOOD_LOW | HEALTH_VIN_UNDER | HEALTH_VIN_OVER | HEALTH_PD_COMM | \
                            HEALTH_PD_FAULT | HEALTH_USBA_FAULT | HEALTH_USB_HOST_FAULT | HEALTH_EXPANDER | \
                            HEALTH_PD_PROFILE | HEALTH_USBA_LIMIT)

/** Record of one health flag since start-up. */
typedef struct
{
  uint32_t count;      /**< Number of times the flag was set. */
  uint32_t set_s;      /**< Uptime in s when the flag was set the last time. */
  uint32_t cleared_s;  /**< Uptime in s when the flag was cleared the last time. */
} health_event_t;

/** State of one task. */
typedef struct
{
  char        name[HEALTH_TASK_NAME_MAX]; /**< Task name. */
  bool        supervised;        /**< The watchdog depends on this task. */
  uint32_t    stack_free_bytes;  /**< Smallest free stack since the task was started, in bytes. */
  uint32_t    alive_age_ms;      /**< Time since the last progress report (supervised tasks only). */
} health_task_info_t;

/**
 * @brief  Set or clear a health flag. May be called from any task.
 * @param  flag    Flag to change.
 * @param  active  true = condition present.
 * @return None
 */
void health_set(health_flag_t flag, bool active);

/**
 * @brief  Record the cause of a health flag, for example which port reports
 *         the fault and why. The text is kept after the flag is cleared, so
 *         the fault history shows the cause of the last occurrence. May be
 *         called from any task; call it while the condition is present.
 * @param  flag  Flag the text belongs to.
 * @param  text  Cause, terminated; cut to HEALTH_DETAIL_MAX - 1 characters.
 * @return None
 */
void health_set_detail(health_flag_t flag, const char *text);

/**
 * @brief  Read the cause recorded for a health flag.
 * @param  bit   Bit number of the flag, 0..HEALTH_FLAG_COUNT-1.
 * @param  text  Receives the cause; empty when none was recorded.
 * @param  size  Size of the buffer.
 * @return true when the bit is in use.
 */
bool health_detail_get(uint32_t bit, char *text, size_t size);

/**
 * @brief  Clear the fault history: count, times and cause of every flag that
 *         is not set, and the record of past flags (health_history()). A flag
 *         that is set keeps its cause and its setting time and counts once.
 *         May be called from any task.
 * @param  None
 * @return None
 */
void health_history_clear(void);

/**
 * @brief  Read all health flags.
 * @param  None
 * @return Bit mask of ::health_flag_t values.
 */
uint32_t health_get(void);

/**
 * @brief  Short name of a health flag, for metrics and diagnostics.
 * @param  bit  Bit number of the flag, 0 = ::HEALTH_PGOOD_LOW.
 * @return Name, or NULL when the bit is not used.
 */
const char *health_flag_name(uint32_t bit);

/**
 * @brief  Flags that were set at least once since start-up.
 * @param  None
 * @return Bit mask of ::health_flag_t values.
 */
uint32_t health_history(void);

/**
 * @brief  Read the record of one health flag.
 * @param  bit    Bit number of the flag, 0..HEALTH_FLAG_COUNT-1.
 * @param  event  Receives the record.
 * @return true when the bit is in use.
 */
bool health_event_get(uint32_t bit, health_event_t *event);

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
void health_task_register(const char *name, bool supervised);

/**
 * @brief  Read the stack usage of all tasks into the task list. Does nothing
 *         until CFG_STACK_SCAN_PERIOD_MS has passed since the last reading.
 *         The list holds every task of the scheduler when the kernel is
 *         built with configUSE_TRACE_FACILITY, otherwise the registered
 *         tasks.
 * @param  None
 * @return None
 */
void health_stacks_update(void);

/**
 * @brief  Number of tasks in the task list.
 * @param  None
 * @return Number of tasks.
 */
uint8_t health_task_count(void);

/**
 * @brief  Read the state of one task of the task list.
 * @param  index  Position in the task list, 0..health_task_count()-1.
 * @param  info   Receives the state.
 * @return true when the entry exists.
 */
bool health_task_get(uint8_t index, health_task_info_t *info);

/**
 * @brief  Report that the calling task makes progress. Has no effect for a
 *         task that is not supervised, so it may be called from service
 *         functions that run in the context of different tasks.
 * @param  None
 * @return None
 */
void health_task_alive(void);

/**
 * @brief  Check the supervised tasks. Sets ::HEALTH_TASK_STALLED and writes a
 *         log entry when a task stopped reporting.
 * @param  None
 * @return true while every supervised task reported in time.
 */
bool health_tasks_ok(void);

#ifdef __cplusplus
}
#endif

#endif /* HEALTH_H */
