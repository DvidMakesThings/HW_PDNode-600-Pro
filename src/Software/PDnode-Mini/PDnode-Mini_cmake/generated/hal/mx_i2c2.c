/**
  ******************************************************************************
  * @file           : mx_i2c2.c
  * @brief          : I2C2 Peripheral initialization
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
#include "mx_i2c2.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private functions prototype------------------------------------------------*/
/* Exported variables by reference--------------------------------------------*/
static hal_smbus_handle_t hI2C2;

/******************************************************************************/
/* Exported functions for I2C2 in HAL layer */
/******************************************************************************/
hal_smbus_handle_t *mx_i2c2_smbus_init(void)
{
  hal_smbus_config_t smbus_config;

  if (HAL_SMBUS_Init(&hI2C2, HAL_SMBUS2) != HAL_OK)
  {
    return NULL;
  }

  HAL_RCC_I2C2_EnableClock();

  /*
    Timing automatically calculated with:
     - I2C2 input clock at 144000000 Hz
     - I2C clock speed at 1000000 Hz
  */
  smbus_config.timing           = 0x20500C16;
  smbus_config.own_address1     = 0 << 1U;
  smbus_config.device_mode      = HAL_SMBUS_PERIPHERAL_MODE_HOST;
  if (HAL_SMBUS_SetConfig(&hI2C2, &smbus_config) != HAL_OK)
  {
    return NULL;
  }

  HAL_SMBUS_EnableAnalogFilter(&hI2C2);
  /* ### I2C2 GPIO Configuration ########################### */
  /* GPIO Clocks activation */
  HAL_RCC_GPIOB_EnableClock();

  hal_gpio_config_t  gpio_config;

  /**
    [GPIO Pin] ------> [Signal Name]

       PB3     ------>   I2C2_SDA
    **/
  gpio_config.mode        = HAL_GPIO_MODE_ALTERNATE;
  gpio_config.output_type = HAL_GPIO_OUTPUT_OPENDRAIN;
  gpio_config.pull        = HAL_GPIO_PULL_NO;
  gpio_config.speed       = HAL_GPIO_SPEED_FREQ_VERY_HIGH;
  gpio_config.alternate   = HAL_GPIO_AF_4;
  HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_3, &gpio_config);

  /**
    [GPIO Pin] ------> [Signal Name]

       PB10    ------>   I2C2_SCL
    **/
  gpio_config.mode        = HAL_GPIO_MODE_ALTERNATE;
  gpio_config.output_type = HAL_GPIO_OUTPUT_OPENDRAIN;
  gpio_config.pull        = HAL_GPIO_PULL_NO;
  gpio_config.speed       = HAL_GPIO_SPEED_FREQ_LOW;
  gpio_config.alternate   = HAL_GPIO_AF_4;
  HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_10, &gpio_config);

  if (HAL_RCC_I2C2_SetKernelClkSource(HAL_RCC_I2C2_CLK_SRC_HSIK) != HAL_OK)
  {
    return NULL;
  }

  return &hI2C2;
}

void mx_i2c2_smbus_deinit(void)
{
  (void)HAL_SMBUS_DeInit(&hI2C2);

  HAL_RCC_I2C2_Reset();

  HAL_RCC_I2C2_DisableClock();

  /* De-initialize all GPIOB pins associated with I2C2 */
  HAL_GPIO_DeInit(HAL_GPIOB, HAL_GPIO_PIN_3 | HAL_GPIO_PIN_10);
}

hal_smbus_handle_t *mx_i2c2_smbus_gethandle(void)
{
  return &hI2C2;
}
