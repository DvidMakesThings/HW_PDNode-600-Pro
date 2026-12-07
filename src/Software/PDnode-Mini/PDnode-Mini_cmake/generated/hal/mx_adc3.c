/**
  ******************************************************************************
  * @file           : mx_adc3.c
  * @brief          : ADC3 Peripheral initialization
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the mx_stm32c5xx_hal_drivers_license.md file
  * in the same directory as the generated code.
  * If no mx_stm32c5xx_hal_drivers_license.md file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "mx_adc3.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private functions prototype------------------------------------------------*/
/* Exported variables by reference--------------------------------------------*/
static hal_adc_handle_t hADC3;

/******************************************************************************/
/* Exported functions for ADC3 in HAL layer */
/******************************************************************************/
hal_adc_handle_t *mx_adc3_init(void)
{
  if (HAL_ADC_Init(&hADC3, HAL_ADC3) != HAL_OK)
  {
    return NULL;
  }

    HAL_RCC_ADC3_EnableClock();

  if (HAL_RCC_ADCDAC_SetKernelClkSource(HAL_RCC_ADCDAC_CLK_SRC_PSIS) != HAL_OK)
  {
    return NULL;
  }

  hal_adc_config_t adc_config;

  adc_config.resolution          = HAL_ADC_RESOLUTION_12_BIT;
  adc_config.sampling_mode       = HAL_ADC_SAMPLING_MODE_NORMAL;
  if (HAL_ADC_SetConfig(&hADC3, &adc_config) != HAL_OK)
  {
    return NULL;
  }

  /****************************************************************************/
  /* Configuration of basic features (mandatory)                              */
  /****************************************************************************/

  /* ==================== Group Regular ====================*/
  hal_adc_reg_config_t reg_config;
  reg_config.trigger_src        = HAL_ADC_REG_TRIG_SOFTWARE;
  reg_config.sequencer_length   = 1;
  reg_config.sequencer_discont  = HAL_ADC_REG_SEQ_DISCONT_DISABLE;
  reg_config.continuous         = HAL_ADC_REG_CONV_SINGLE;
  reg_config.overrun            = HAL_ADC_REG_OVR_DATA_OVERWRITTEN;
  if (HAL_ADC_REG_SetConfig(&hADC3, &reg_config) != HAL_OK)
  {
    return NULL;
  }

/* Section commented due to information missing in CubeMX2 interface
  adc_channel_config.group           = ...; // Channel has not been added in sequencer
  adc_channel_config.sequencer_rank  = ...; // Channel has not been added in sequencer
  adc_channel_config.sampling_time   = ...; // Channel has not been added in sequencer
  adc_channel_config.input_mode      = ...; // Channel has not been added in sequencer
  if (HAL_ADC_SetConfigChannel(&hADC3, HAL_ADC_CHANNEL_x , &adc_channel_config) != HAL_OK)
  {
    return NULL;
  }
*/

  /****************************************************************************/
  /* Configuration of additional features (optional)                          */
  /****************************************************************************/

  /* ### ADC3 GPIO Configuration ########################### */
  /* GPIO Clocks activation */
  HAL_RCC_GPIOE_EnableClock();

  hal_gpio_config_t  gpio_config;

  /**
    [GPIO Pin] ------> [Signal Name]

       PE15    ------>   ADC3_IN11
       PE14    ------>   ADC3_IN10
       PE13    ------>   ADC3_IN9
    **/
  gpio_config.mode        = HAL_GPIO_MODE_ANALOG;
  gpio_config.pull        = HAL_GPIO_PULL_NO;
  HAL_GPIO_Init(HAL_GPIOE, HAL_GPIO_PIN_15 | HAL_GPIO_PIN_14 | HAL_GPIO_PIN_13, &gpio_config);

  return &hADC3;
}

void mx_adc3_deinit(void)
{
  (void)HAL_ADC_DeInit(&hADC3);

  HAL_RCC_ADC3_DisableClock();

  HAL_RCC_ADC3_Reset();

  /* De-initialize all GPIOE pins associated with ADC3 */
  HAL_GPIO_DeInit(HAL_GPIOE, HAL_GPIO_PIN_13 | HAL_GPIO_PIN_14 | HAL_GPIO_PIN_15);
}

hal_adc_handle_t *mx_adc3_gethandle(void)
{
  return &hADC3;
}
