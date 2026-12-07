/**
 * @file    bsp_smbus.c
 * @brief   Board support: I2C2 operated as SMBus host.
 */

#include "bsp_smbus.h"

#include <stddef.h>

#include "CONFIG.h"
#include "mx_hal_def.h"
#include "FreeRTOS.h"
#include "semphr.h"

/** Outcome of the transfer step in progress, set from the interrupt. */
typedef enum
{
  XFER_PENDING = 0, /**< No completion event yet. */
  XFER_DONE,        /**< Step completed. */
  XFER_ERROR        /**< Bus error or abort. */
} xfer_result_t;

/** Mutex serialising bus access, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;
/** Binary semaphore given by the SMBus interrupt, statically allocated. */
static StaticSemaphore_t s_event_storage;
static SemaphoreHandle_t s_event;
/** Result of the current transfer step. */
static volatile xfer_result_t s_result;
/** Number of failed transfers. */
static uint32_t s_errors;

/**
 * @brief  Record the outcome of a transfer step and wake the waiting task.
 *         Runs in interrupt context.
 * @param  result  Outcome to record.
 * @return None
 */
static void signal_from_isr(xfer_result_t result)
{
  BaseType_t woken = pdFALSE;

  s_result = result;
  (void)xSemaphoreGiveFromISR(s_event, &woken);
  portYIELD_FROM_ISR(woken);
}

/**
 * @brief  HAL callback: host transmission step completed.
 * @param  hsmbus  SMBus handle.
 * @return None
 */
void HAL_SMBUS_MASTER_TxCpltCallback(hal_smbus_handle_t *hsmbus)
{
  (void)hsmbus;
  signal_from_isr(XFER_DONE);
}

/**
 * @brief  HAL callback: host reception step completed.
 * @param  hsmbus  SMBus handle.
 * @return None
 */
void HAL_SMBUS_MASTER_RxCpltCallback(hal_smbus_handle_t *hsmbus)
{
  (void)hsmbus;
  signal_from_isr(XFER_DONE);
}

/**
 * @brief  HAL callback: bus error (NACK, arbitration loss, time-out, ...).
 * @param  hsmbus  SMBus handle.
 * @return None
 */
void HAL_SMBUS_ErrorCallback(hal_smbus_handle_t *hsmbus)
{
  (void)hsmbus;
  signal_from_isr(XFER_ERROR);
}

/**
 * @brief  HAL callback: abort requested by the host completed.
 * @param  hsmbus  SMBus handle.
 * @return None
 */
void HAL_SMBUS_AbortCpltCallback(hal_smbus_handle_t *hsmbus)
{
  (void)hsmbus;
  signal_from_isr(XFER_ERROR);
}

/**
 * @brief  Wait for the completion of the transfer step that was just started.
 *
 * On a time-out the transfer is aborted so that the bus is released.
 *
 * @param  addr7  7-bit device address of the transfer, needed for the abort.
 * @return true when the step completed without error.
 */
static bool wait_step(uint8_t addr7)
{
  if (xSemaphoreTake(s_event, pdMS_TO_TICKS(CFG_SMBUS_TIMEOUT_MS)) != pdTRUE)
  {
    (void)HAL_SMBUS_MASTER_Abort_IT(mx_i2c2_smbus_gethandle(), (uint32_t)addr7 << 1);
    (void)xSemaphoreTake(s_event, pdMS_TO_TICKS(CFG_SMBUS_TIMEOUT_MS));
    return false;
  }
  return s_result == XFER_DONE;
}

/**
 * @brief  Take the bus and clear a stale completion event.
 * @param  None
 * @return true when the bus was obtained.
 */
static bool begin(void)
{
  if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(CFG_BUS_LOCK_TIMEOUT_MS)) != pdTRUE)
  {
    return false;
  }
  (void)xSemaphoreTake(s_event, 0U);
  s_result = XFER_PENDING;
  return true;
}

/**
 * @brief  Account for the result of a transfer and release the bus.
 * @param  ok  Result of the transfer.
 * @return The value of @p ok.
 */
static bool end(bool ok)
{
  if (!ok)
  {
    s_errors++;
  }
  (void)xSemaphoreGive(s_mutex);
  return ok;
}

/**
 * @brief  Create the bus mutex and the transfer semaphore. Must be called
 *         before the scheduler starts.
 * @param  None
 * @return None
 */
void bsp_smbus_init(void)
{
  s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_storage);
  s_event = xSemaphoreCreateBinaryStatic(&s_event_storage);
}

/**
 * @brief  SMBus "read byte" protocol: read one register of a device.
 * @param  addr7  7-bit device address.
 * @param  reg    Command code (register address).
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool bsp_smbus_read_byte(uint8_t addr7, uint8_t reg, uint8_t *value)
{
  hal_smbus_handle_t *hsmbus = mx_i2c2_smbus_gethandle();
  uint32_t addr = (uint32_t)addr7 << 1;
  uint8_t command = reg;
  uint8_t data = 0U;
  bool ok;

  if ((value == NULL) || !begin())
  {
    return false;
  }

  /* Command code without stop condition, then repeated start and one data
     byte terminated by NACK and stop. */
  ok = (HAL_SMBUS_MASTER_SEQ_Transmit_IT(hsmbus, addr, &command, 1U, HAL_SMBUS_XFER_FIRST_FRAME) == HAL_OK)
       && wait_step(addr7);
  if (ok)
  {
    s_result = XFER_PENDING;
    ok = (HAL_SMBUS_MASTER_SEQ_Receive_IT(hsmbus, addr, &data, 1U, HAL_SMBUS_XFER_LAST_FRAME_NO_PEC) == HAL_OK)
         && wait_step(addr7);
  }
  if (ok)
  {
    *value = data;
  }
  return end(ok);
}

/**
 * @brief  SMBus "write byte" protocol: write one register of a device.
 * @param  addr7  7-bit device address.
 * @param  reg    Command code (register address).
 * @param  value  Value to write.
 * @return true on success.
 */
bool bsp_smbus_write_byte(uint8_t addr7, uint8_t reg, uint8_t value)
{
  hal_smbus_handle_t *hsmbus = mx_i2c2_smbus_gethandle();
  uint8_t frame[2] = { reg, value };
  bool ok;

  if (!begin())
  {
    return false;
  }
  ok = (HAL_SMBUS_MASTER_SEQ_Transmit_IT(hsmbus, (uint32_t)addr7 << 1, frame, 2U,
                                         HAL_SMBUS_XFER_FIRST_AND_LAST_FRAME_NO_PEC) == HAL_OK)
       && wait_step(addr7);
  return end(ok);
}

/**
 * @brief  Number of failed transfers since start-up (diagnostics).
 * @param  None
 * @return Error counter.
 */
uint32_t bsp_smbus_error_count(void)
{
  return s_errors;
}
