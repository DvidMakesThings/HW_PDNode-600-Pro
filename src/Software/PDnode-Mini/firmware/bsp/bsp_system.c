/**
 * @file    bsp_system.c
 * @brief   Board support: time base, reset, unique ID, watchdog and USB clock
 *          recovery.
 */

#include "bsp_system.h"

#include "CONFIG.h"
#include "mx_hal_def.h"
#include "stm32c5xx_ll_sbs.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/** Reset cause latched at start-up. */
static uint32_t s_reset_cause;
/** true once the independent watchdog runs. */
static bool s_watchdog_running;
/** Last value of the millisecond counter seen by bsp_uptime_s(). */
static uint32_t s_uptime_last_ms;
/** Milliseconds not yet accounted for in s_uptime_s. */
static uint32_t s_uptime_rest_ms;
/** Uptime in seconds. */
static uint32_t s_uptime_s;
/** Mutex reserving the CRC unit, statically allocated. */
static StaticSemaphore_t s_crc_mutex_storage;
static SemaphoreHandle_t s_crc_mutex;
/** Running value of a streamed CRC computation. */
static uint32_t s_crc_value;
/** true until the first piece of a streamed computation was processed. */
static bool s_crc_first;
/** true once the I/O compensation cell reported ready and its code is in use. */
static bool s_io_comp_ready;

/**
 * @brief  Enable the I/O compensation cell of VDD and use its code.
 *
 * The MCU datasheet gives the RMII timing with the compensation cell
 * enabled. Without the ready flag the code of the software register stays
 * selected, as after reset.
 *
 * @param  None
 * @return None
 */
static void io_compensation_enable(void)
{
  uint32_t start = HAL_GetTick();

  HAL_RCC_SBS_EnableClock();
  LL_SBS_EnableCompensationCell(LL_SBS_CCELL_VDDIO);
  while ((HAL_GetTick() - start) < CFG_IO_COMP_READY_TIMEOUT_MS)
  {
    if (LL_SBS_IsActiveFlag_RDY1() != 0U)
    {
      LL_SBS_SetCompensationCellCodeSrc(LL_SBS_CCELL_VDDIO, LL_SBS_CCELL_CODE_DEFAULT);
      s_io_comp_ready = true;
      return;
    }
  }
}

/**
 * @brief  Latch the reset cause and clear the MCU reset flags.
 *
 * Must be called once after mx_system_init() and before the scheduler starts.
 *
 * @param  None
 * @return None
 */
void bsp_system_init(void)
{
  uint32_t flags = HAL_RCC_GetResetSource();

  s_reset_cause = BSP_RESET_UNKNOWN;
  if ((flags & HAL_RCC_RESET_FLAG_PWR) != 0U)
  {
    s_reset_cause |= BSP_RESET_POWER;
  }
  if ((flags & HAL_RCC_RESET_FLAG_PIN) != 0U)
  {
    s_reset_cause |= BSP_RESET_PIN;
  }
  if ((flags & HAL_RCC_RESET_FLAG_SW) != 0U)
  {
    s_reset_cause |= BSP_RESET_SOFTWARE;
  }
  if ((flags & (HAL_RCC_RESET_FLAG_IWDG | HAL_RCC_RESET_FLAG_WWDG)) != 0U)
  {
    s_reset_cause |= BSP_RESET_WATCHDOG;
  }
  if ((flags & HAL_RCC_RESET_FLAG_LPWR) != 0U)
  {
    s_reset_cause |= BSP_RESET_LOW_POWER;
  }
  HAL_RCC_ClearResetFlags();

  io_compensation_enable();

  s_uptime_last_ms = HAL_GetTick();
  s_crc_mutex = xSemaphoreCreateMutexStatic(&s_crc_mutex_storage);
}

/**
 * @brief  Wait for a number of milliseconds.
 *
 * Blocks the calling task with vTaskDelay() when the scheduler is running and
 * falls back to the HAL time base (busy wait) before the scheduler is started.
 *
 * @param  ms  Time to wait in milliseconds.
 * @return None
 */
void bsp_delay_ms(uint32_t ms)
{
  if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
  {
    TickType_t ticks = pdMS_TO_TICKS(ms);
    vTaskDelay((ticks == 0U) ? 1U : ticks);
  }
  else
  {
    HAL_Delay(ms);
  }
}

/**
 * @brief  Milliseconds since start-up from the HAL time base (TIM1).
 * @param  None
 * @return Millisecond counter, wraps after about 49.7 days.
 */
uint32_t bsp_millis(void)
{
  return HAL_GetTick();
}

/**
 * @brief  Seconds since start-up, without the 49.7 day wrap of bsp_millis().
 *
 * Has to be called at least once per 49 days; the supervisor task does so.
 *
 * @param  None
 * @return Uptime in seconds.
 */
uint32_t bsp_uptime_s(void)
{
  uint32_t result;

  taskENTER_CRITICAL();
  uint32_t now = HAL_GetTick();
  uint32_t elapsed = (now - s_uptime_last_ms) + s_uptime_rest_ms;
  s_uptime_last_ms = now;
  s_uptime_s += elapsed / 1000U;
  s_uptime_rest_ms = elapsed % 1000U;
  result = s_uptime_s;
  taskEXIT_CRITICAL();

  return result;
}

/**
 * @brief  Cause of the last reset as latched by bsp_system_init().
 * @param  None
 * @return Bit mask of ::bsp_reset_cause_t values.
 */
uint32_t bsp_reset_cause(void)
{
  return s_reset_cause;
}

/**
 * @brief  Read the 96-bit unique device identifier of the MCU.
 * @param  uid  Receives the three identifier words.
 * @return None
 */
void bsp_unique_id(uint32_t uid[3])
{
  uid[0] = LL_GetUID_Word0();
  uid[1] = LL_GetUID_Word1();
  uid[2] = LL_GetUID_Word2();
}

/**
 * @brief  Reset the MCU. Does not return.
 * @param  None
 * @return None
 */
void bsp_system_reset(void)
{
  NVIC_SystemReset();
}

/**
 * @brief  Leave the request for the test firmware in the boot request word
 *         and reset the MCU. The bootloader starts the test firmware once.
 *         Does not return.
 * @param  None
 * @return None
 */
void bsp_system_start_test_firmware(void)
{
  *(volatile uint32_t *)CFG_BOOT_REQUEST_ADDR = CFG_BOOT_REQUEST_TEST;
  NVIC_SystemReset();
}

/**
 * @brief  Start the independent watchdog with the window generated by
 *         STM32CubeMX2. The watchdog cannot be stopped afterwards.
 * @param  None
 * @return true when the watchdog was started.
 */
bool bsp_watchdog_start(void)
{
  if (!s_watchdog_running)
  {
    s_watchdog_running = (mx_iwdg_start() == HAL_OK);
  }
  return s_watchdog_running;
}

/**
 * @brief  Reload the independent watchdog. Has no effect before
 *         bsp_watchdog_start().
 * @param  None
 * @return None
 */
void bsp_watchdog_kick(void)
{
  if (s_watchdog_running)
  {
    (void)HAL_IWDG_Refresh(mx_iwdg_gethandle());
  }
}

/**
 * @brief  Start the clock recovery system so that the internal 48 MHz USB
 *         clock is trimmed from the USB start-of-frame signal.
 *
 * mx_crs_init() only loads the configuration; the frequency error counter and
 * the automatic trimming run after HAL_CRS_StartSync().
 *
 * @param  None
 * @return true when synchronisation was started.
 */
bool bsp_usb_clock_sync_start(void)
{
  return HAL_CRS_StartSync(mx_crs_gethandle()) == HAL_OK;
}

/**
 * @brief  Start a CRC-32 computation over data that arrives in pieces.
 *
 * The CRC unit stays reserved for the caller until bsp_crc32_stream_end().
 *
 * @param  None
 * @return true when the CRC unit was obtained.
 */
bool bsp_crc32_stream_begin(void)
{
  if ((xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) &&
      (xSemaphoreTake(s_crc_mutex, portMAX_DELAY) != pdTRUE))
  {
    return false;
  }
  s_crc_first = true;
  s_crc_value = 0xFFFFFFFFUL;
  return true;
}

/**
 * @brief  Add a piece of data to the computation started with
 *         bsp_crc32_stream_begin().
 * @param  data  Data to process.
 * @param  len   Number of bytes.
 * @return None
 */
void bsp_crc32_stream_update(const void *data, size_t len)
{
  if ((data == NULL) || (len == 0U))
  {
    return;
  }
  if (s_crc_first)
  {
    /* HAL_CRC_Calculate() restarts the unit from its initial value. */
    (void)HAL_CRC_Calculate(mx_crc_gethandle(), data, (uint32_t)len, &s_crc_value);
    s_crc_first = false;
  }
  else
  {
    (void)HAL_CRC_Accumulate(mx_crc_gethandle(), data, (uint32_t)len, &s_crc_value);
  }
}

/**
 * @brief  Finish a streamed computation and release the CRC unit.
 * @param  None
 * @return CRC value over all pieces.
 */
uint32_t bsp_crc32_stream_end(void)
{
  uint32_t value = s_crc_value;

  if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
  {
    (void)xSemaphoreGive(s_crc_mutex);
  }
  return value;
}

/**
 * @brief  CRC-32 of a block of data, computed by the MCU CRC unit as
 *         configured by STM32CubeMX2 (polynomial 0x04C11DB7, initial value
 *         0xFFFFFFFF, no bit reversal, no final XOR: "CRC-32/MPEG-2").
 * @param  data  Data to process.
 * @param  len   Number of bytes.
 * @return CRC value.
 */
uint32_t bsp_crc32(const void *data, size_t len)
{
  if (!bsp_crc32_stream_begin())
  {
    return 0U;
  }
  bsp_crc32_stream_update(data, len);
  return bsp_crc32_stream_end();
}

/**
 * @brief  Fill a buffer with random bytes from the MCU random number
 *         generator. Called from tasks only.
 * @param  out  Receives the random bytes.
 * @param  len  Number of bytes.
 * @return true when the buffer was filled.
 */
bool bsp_random(void *out, size_t len)
{
  uint8_t *bytes = (uint8_t *)out;

  while (len > 0U)
  {
    uint32_t word = 0U;
    bool ok = false;

    /* The generator is shared with the network stack: a request that finds
       it busy is repeated. */
    for (uint32_t attempt = 0U; (attempt < 5U) && !ok; attempt++)
    {
      ok = (HAL_RNG_GenerateRandomNumber(mx_rng_gethandle(), &word, 1U, CFG_RNG_TIMEOUT_MS) == HAL_OK);
      if (!ok)
      {
        vTaskDelay(1U);
      }
    }
    if (!ok)
    {
      return false;
    }
    for (size_t i = 0U; (i < sizeof(word)) && (len > 0U); i++)
    {
      *bytes = (uint8_t)(word >> (8U * i));
      bytes++;
      len--;
    }
  }
  return true;
}

/**
 * @brief  State of the I/O compensation cell.
 * @param  None
 * @return true when the cell reported ready and its code is in use.
 */
bool bsp_system_io_compensation_ready(void)
{
  return s_io_comp_ready;
}
