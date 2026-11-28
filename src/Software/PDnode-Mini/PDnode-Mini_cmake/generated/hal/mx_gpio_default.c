/**
  ******************************************************************************
  * @file           : mx_gpio_default.c
  * @brief          : gpio_default Peripheral initialization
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
#include "mx_gpio_default.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private functions ---------------------------------------------------------*/
/* Exported variables by reference -------------------------------------------*/

/******************************************************************************/
/* Exported functions for GPIO in HAL layer                                   */
/******************************************************************************/
system_status_t mx_gpio_default_init(void)
{
  hal_gpio_config_t  gpio_config;

  HAL_RCC_GPIOB_EnableClock();

  HAL_RCC_GPIOC_EnableClock();

  HAL_RCC_GPIOD_EnableClock();

  HAL_RCC_GPIOE_EnableClock();

  /*
    GPIO pin labels :
    PB0   ---------> ETH_NRST_MCU
    PB1   ---------> PHY_LINK_LED
    */
  /* Configure PB0, PB1 GPIO pins in input mode */
  gpio_config.mode            = HAL_GPIO_MODE_INPUT;
  gpio_config.pull            = HAL_GPIO_PULL_NO;
  if (HAL_GPIO_Init(HAL_GPIOB, ETH_NRST_MCU_PIN | PHY_LINK_LED_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  /*
    GPIO pin labels :
    PB4   ---------> MCP_RESET
    */
  /* Configure PB4 GPIO pin in input mode */
  gpio_config.mode            = HAL_GPIO_MODE_INPUT;
  gpio_config.pull            = HAL_GPIO_PULL_UP;
  if (HAL_GPIO_Init(MCP_RESET_PORT, MCP_RESET_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  /*
    GPIO pin labels :
    PC13  ---------> TCA_RST
    */
  /* Configure PC13 GPIO pin in input mode */
  gpio_config.mode            = HAL_GPIO_MODE_INPUT;
  gpio_config.pull            = HAL_GPIO_PULL_NO;
  if (HAL_GPIO_Init(TCA_RST_PORT, TCA_RST_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  /*
    GPIO pin labels :
    PD0   ---------> EN_PORT1
    PD1   ---------> EN_PORT2
    PD5   ---------> PAC_ALERT
    PD6   ---------> FAULT_PORT1
    PD7   ---------> FAULT_PORT2
    PD9   ---------> NUSB_MGMT_ATTACHED
    PD10  ---------> FAULT_HOST
    PD13  ---------> V_CAN_ENABLE
    PD14  ---------> CAN_LINKDET
    */
  /* Configure PD0, PD1, PD5, PD6, PD7, PD9, PD10, PD13, PD14 GPIO pins in input mode */
  gpio_config.mode            = HAL_GPIO_MODE_INPUT;
  gpio_config.pull            = HAL_GPIO_PULL_NO;
  if (HAL_GPIO_Init(HAL_GPIOD, EN_PORT1_PIN | EN_PORT2_PIN | PAC_ALERT_PIN | FAULT_PORT1_PIN | FAULT_PORT2_PIN | NUSB_MGMT_ATTACHED_PIN | FAULT_HOST_PIN | V_CAN_ENABLE_PIN | CAN_LINKDET_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  /*
    GPIO pin labels :
    PE3   ---------> PGOOD_COMBINED
    PE5   ---------> CAN_TERMINATION
    */
  /* Configure PE3, PE5 GPIO pins in input mode */
  gpio_config.mode            = HAL_GPIO_MODE_INPUT;
  gpio_config.pull            = HAL_GPIO_PULL_NO;
  if (HAL_GPIO_Init(HAL_GPIOE, PGOOD_COMBINED_PIN | CAN_TERMINATION_PIN, &gpio_config) != HAL_OK)
  {
    return SYSTEM_PERIPHERAL_ERROR;
  }

  return SYSTEM_OK;
}

system_status_t mx_gpio_default_deinit(void)
{
  /* De-initialize pins of GPIOB port */
  HAL_GPIO_DeInit(HAL_GPIOB, ETH_NRST_MCU_PIN | PHY_LINK_LED_PIN | MCP_RESET_PIN);

  /* De-initialize pins of GPIOC port */
  HAL_GPIO_DeInit(TCA_RST_PORT, TCA_RST_PIN);

  /* De-initialize pins of GPIOD port */
  HAL_GPIO_DeInit(HAL_GPIOD, EN_PORT1_PIN | EN_PORT2_PIN | PAC_ALERT_PIN | FAULT_PORT1_PIN | FAULT_PORT2_PIN | NUSB_MGMT_ATTACHED_PIN | FAULT_HOST_PIN | V_CAN_ENABLE_PIN | CAN_LINKDET_PIN);

  /* De-initialize pins of GPIOE port */
  HAL_GPIO_DeInit(HAL_GPIOE, PGOOD_COMBINED_PIN | CAN_TERMINATION_PIN);

  return SYSTEM_OK;
}
