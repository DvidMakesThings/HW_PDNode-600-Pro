/**
 * @file    bsp_adc.c
 * @brief   Board support: analog inputs on ADC3.
 */

#include "bsp_adc.h"

#include <stddef.h>

#include "CONFIG.h"
#include "mx_hal_def.h"
#include "FreeRTOS.h"
#include "semphr.h"

/** Mutex serialising ADC use, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;

/**
 * @brief  Translate an ADC3 channel number from CONFIG.h into the HAL value.
 * @param  number   Channel number (ADC3_INx).
 * @param  channel  Receives the HAL channel identifier.
 * @return true when the channel number is one used on this board.
 */
static bool hal_channel(uint32_t number, hal_adc_channel_t *channel)
{
  bool known = true;

  switch (number)
  {
    case 4U:  *channel = HAL_ADC_CHANNEL_4;  break;
    case 5U:  *channel = HAL_ADC_CHANNEL_5;  break;
    case 9U:  *channel = HAL_ADC_CHANNEL_9;  break;
    case 10U: *channel = HAL_ADC_CHANNEL_10; break;
    case 11U: *channel = HAL_ADC_CHANNEL_11; break;
    default:  known = false;                 break;
  }
  return known;
}

/**
 * @brief  ADC3 channel number of an analog input.
 * @param  input  Analog input.
 * @return Channel number, 0xFFFFFFFF for an unknown input.
 */
static uint32_t channel_number(bsp_adc_input_t input)
{
  uint32_t number;

  switch (input)
  {
    case BSP_ADC_REF_1V25:      number = CFG_ADC_CH_REF_1V25;      break;
    case BSP_ADC_INPUT_CURRENT: number = CFG_ADC_CH_INPUT_CURRENT; break;
    case BSP_ADC_VBUS_MGMT:     number = CFG_ADC_CH_VBUS_MGMT;     break;
    case BSP_ADC_PDB:           number = CFG_ADC_CH_PDB;           break;
    case BSP_ADC_CAN_CURRENT:   number = CFG_ADC_CH_CAN_CURRENT;   break;
    default:                    number = 0xFFFFFFFFUL;             break;
  }
  return number;
}

/**
 * @brief  Create the ADC mutex and put the two analog pins that the generated
 *         code leaves untouched (PE8, PE9) into analog mode. Must be called
 *         before the scheduler starts.
 * @param  None
 * @return None
 */
void bsp_adc_init(void)
{
  hal_gpio_config_t config;

  s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_storage);

  /* mx_adc3.c configures PE13..PE15 as analog inputs. PE8 (ADC3_IN4) and PE9
     (ADC3_IN5) are used as well and are put into analog mode here. */
  config.mode        = HAL_GPIO_MODE_ANALOG;
  config.pull        = HAL_GPIO_PULL_NO;
  config.speed       = HAL_GPIO_SPEED_FREQ_LOW;
  config.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
  config.alternate   = HAL_GPIO_AF_0;
  config.init_state  = HAL_GPIO_PIN_RESET;
  HAL_RCC_GPIOE_EnableClock();
  (void)HAL_GPIO_Init(HAL_GPIOE, HAL_GPIO_PIN_8 | HAL_GPIO_PIN_9, &config);
}

/**
 * @brief  Run one conversion and add its result to a sum. The channel in
 *         rank 1 of the regular sequence is converted.
 * @param  hadc  ADC handle, started.
 * @param  sum   Sum the 12-bit result is added to.
 * @return true on success.
 */
static bool convert_add(hal_adc_handle_t *hadc, uint32_t *sum)
{
  bool ok = (HAL_ADC_REG_StartConv(hadc) == HAL_OK) &&
            (HAL_ADC_REG_PollForConv(hadc, CFG_ADC_TIMEOUT_MS) == HAL_OK);

  if (ok)
  {
    *sum += (uint32_t)HAL_ADC_REG_ReadConversionData(hadc);
  }
  (void)HAL_ADC_REG_StopConv(hadc);
  return ok;
}

/**
 * @brief  Run conversions of one analog input, or of two inputs in turn, and
 *         add up the results. Two inputs are converted alternately in one
 *         start of the ADC, so both use the same calibration and a slow
 *         change affects both alike. Blocks for the duration of the
 *         conversions.
 * @param  input       Analog input to measure.
 * @param  second      Second analog input, BSP_ADC_INPUT_COUNT for none.
 * @param  samples     Conversions per input, 1..CFG_ADC_OVERSAMPLE_MAX.
 * @param  sum         Receives the sum of the 12-bit results of input.
 * @param  second_sum  Receives the sum of the results of second; may be NULL without a second input.
 * @return true on success.
 */
static bool read_sums(bsp_adc_input_t input, bsp_adc_input_t second, uint32_t samples, uint32_t *sum,
                      uint32_t *second_sum)
{
  hal_adc_handle_t *hadc = mx_adc3_gethandle();
  ADC_TypeDef *instance = (ADC_TypeDef *)((uint32_t)hadc->instance);
  hal_adc_channel_config_t channel_config = { 0 };
  hal_adc_channel_t channel = HAL_ADC_CHANNEL_4;
  hal_adc_channel_t second_channel = HAL_ADC_CHANNEL_4;
  bool paired = second != BSP_ADC_INPUT_COUNT;
  uint32_t unused = 0U;
  bool ok;

  *sum = 0U;
  if (second_sum == NULL)
  {
    second_sum = &unused;
  }
  *second_sum = 0U;
  if ((samples == 0U) || (samples > CFG_ADC_OVERSAMPLE_MAX) || !hal_channel(channel_number(input), &channel) ||
      (paired && !hal_channel(channel_number(second), &second_channel)))
  {
    return false;
  }
  if ((xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) &&
      (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(CFG_BUS_LOCK_TIMEOUT_MS)) != pdTRUE))
  {
    return false;
  }

  channel_config.group          = HAL_ADC_GROUP_REGULAR;
  channel_config.sequencer_rank = 1U;
  channel_config.sampling_time  = CFG_ADC_SAMPLING_TIME;
  channel_config.input_mode     = HAL_ADC_IN_SINGLE_ENDED;

  /* The channels are configured while the ADC is stopped. HAL_ADC_Stop()
     puts the ADC into deep power-down, which discards the calibration, so the
     ADC is calibrated after every start. Configuring the second channel first
     sets its sampling time; rank 1 then holds the first one. */
  ok = (!paired || (HAL_ADC_SetConfigChannel(hadc, second_channel, &channel_config) == HAL_OK)) &&
       (HAL_ADC_SetConfigChannel(hadc, channel, &channel_config) == HAL_OK) &&
       (HAL_ADC_Start(hadc) == HAL_OK) &&
       (HAL_ADC_Calibrate(hadc) == HAL_OK);

  for (uint32_t i = 0U; ok && (i < samples); i++)
  {
    if (paired)
    {
      /* Allowed while the ADC is enabled and no conversion runs. */
      LL_ADC_REG_SetSequencerRanks(instance, LL_ADC_REG_RANK_1, (uint32_t)second_channel);
      ok = convert_add(hadc, second_sum);
      LL_ADC_REG_SetSequencerRanks(instance, LL_ADC_REG_RANK_1, (uint32_t)channel);
    }
    ok = ok && convert_add(hadc, sum);
  }
  (void)HAL_ADC_Stop(hadc);

  if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
  {
    (void)xSemaphoreGive(s_mutex);
  }
  return ok;
}

/**
 * @brief  Scale a sum of conversions to microvolts at the MCU pin.
 * @param  sum      Sum of 12-bit results, may be negative (difference of two sums).
 * @param  samples  Number of conversions in the sum.
 * @return Voltage in microvolts, rounded.
 */
static int32_t sum_to_uv(int64_t sum, uint32_t samples)
{
  int64_t divisor = (int64_t)samples * (int64_t)CFG_ADC_FULL_SCALE;
  int64_t scaled = sum * (int64_t)CFG_ADC_VREF_MV * 1000;

  return (int32_t)((scaled + ((scaled < 0) ? -(divisor / 2) : (divisor / 2))) / divisor);
}

/**
 * @brief  Measure one analog input.
 *
 * CFG_ADC_OVERSAMPLE conversions are averaged. The function blocks for the
 * duration of the conversions (well below one millisecond per conversion).
 *
 * @param  input  Analog input to measure.
 * @param  mv     Receives the voltage at the MCU pin in millivolts.
 * @return true on success.
 */
bool bsp_adc_read_mv(bsp_adc_input_t input, uint32_t *mv)
{
  uint32_t sum;
  uint32_t raw;

  if ((mv == NULL) || !read_sums(input, BSP_ADC_INPUT_COUNT, CFG_ADC_OVERSAMPLE, &sum, NULL))
  {
    return false;
  }
  raw = (sum + (CFG_ADC_OVERSAMPLE / 2U)) / CFG_ADC_OVERSAMPLE;
  *mv = ((raw * CFG_ADC_VREF_MV) + (CFG_ADC_FULL_SCALE / 2U)) / CFG_ADC_FULL_SCALE;
  return true;
}

/**
 * @brief  Measure the voltage between two analog inputs, for example an
 *         amplifier output and its reference. The two inputs are converted
 *         alternately in one start of the ADC: both use the same calibration
 *         and the mean of many conversions resolves steps below one ADC step.
 * @param  input         Analog input.
 * @param  reference     Analog input subtracted from input.
 * @param  samples       Conversions per input, 1..CFG_ADC_OVERSAMPLE_MAX.
 * @param  diff_uv       Receives input minus reference in microvolts.
 * @param  reference_uv  Receives the voltage of reference in microvolts; may be NULL.
 * @return true on success.
 */
bool bsp_adc_read_diff_uv(bsp_adc_input_t input, bsp_adc_input_t reference, uint32_t samples, int32_t *diff_uv,
                          uint32_t *reference_uv)
{
  uint32_t sum;
  uint32_t reference_sum;

  if ((diff_uv == NULL) || (reference == BSP_ADC_INPUT_COUNT) ||
      !read_sums(input, reference, samples, &sum, &reference_sum))
  {
    return false;
  }
  *diff_uv = sum_to_uv((int64_t)sum - (int64_t)reference_sum, samples);
  if (reference_uv != NULL)
  {
    *reference_uv = (uint32_t)sum_to_uv((int64_t)reference_sum, samples);
  }
  return true;
}
