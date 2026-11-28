/**
  ******************************************************************************
  * @file           : mx_gpio_default.h
  * @brief          : Header for mx_gpio_default.c file.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef MX_GPIO_DEFAULT_H
#define MX_GPIO_DEFAULT_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* Includes ------------------------------------------------------------------*/
#include "stm32_hal.h"
#include "mx_def.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/******************************************************************************/
/* Exported defines for gpio_default in HAL layer                             */
/******************************************************************************/

/* Primary aliases for GPIO PB0 pin */
#define ETH_NRST_MCU_PORT                               HAL_GPIOB
#define ETH_NRST_MCU_PIN                                HAL_GPIO_PIN_0

/* Primary aliases for GPIO PB1 pin */
#define PHY_LINK_LED_PORT                               HAL_GPIOB
#define PHY_LINK_LED_PIN                                HAL_GPIO_PIN_1

/* Primary aliases for GPIO PB4(NJTRST) pin */
#define MCP_RESET_PORT                                  HAL_GPIOB
#define MCP_RESET_PIN                                   HAL_GPIO_PIN_4

/* Primary aliases for GPIO PC13 pin */
#define TCA_RST_PORT                                    HAL_GPIOC
#define TCA_RST_PIN                                     HAL_GPIO_PIN_13

/* Primary aliases for GPIO PD0 pin */
#define EN_PORT1_PORT                                   HAL_GPIOD
#define EN_PORT1_PIN                                    HAL_GPIO_PIN_0

/* Primary aliases for GPIO PD1 pin */
#define EN_PORT2_PORT                                   HAL_GPIOD
#define EN_PORT2_PIN                                    HAL_GPIO_PIN_1

/* Primary aliases for GPIO PD5 pin */
#define PAC_ALERT_PORT                                  HAL_GPIOD
#define PAC_ALERT_PIN                                   HAL_GPIO_PIN_5

/* Primary aliases for GPIO PD6 pin */
#define FAULT_PORT1_PORT                                HAL_GPIOD
#define FAULT_PORT1_PIN                                 HAL_GPIO_PIN_6

/* Primary aliases for GPIO PD7 pin */
#define FAULT_PORT2_PORT                                HAL_GPIOD
#define FAULT_PORT2_PIN                                 HAL_GPIO_PIN_7

/* Primary aliases for GPIO PD9 pin */
#define NUSB_MGMT_ATTACHED_PORT                         HAL_GPIOD
#define NUSB_MGMT_ATTACHED_PIN                          HAL_GPIO_PIN_9

/* Primary aliases for GPIO PD10 pin */
#define FAULT_HOST_PORT                                 HAL_GPIOD
#define FAULT_HOST_PIN                                  HAL_GPIO_PIN_10

/* Primary aliases for GPIO PD13 pin */
#define V_CAN_ENABLE_PORT                               HAL_GPIOD
#define V_CAN_ENABLE_PIN                                HAL_GPIO_PIN_13

/* Primary aliases for GPIO PD14 pin */
#define CAN_LINKDET_PORT                                HAL_GPIOD
#define CAN_LINKDET_PIN                                 HAL_GPIO_PIN_14

/* Primary aliases for GPIO PE3 pin */
#define PGOOD_COMBINED_PORT                             HAL_GPIOE
#define PGOOD_COMBINED_PIN                              HAL_GPIO_PIN_3

/* Primary aliases for GPIO PE5 pin */
#define CAN_TERMINATION_PORT                            HAL_GPIOE
#define CAN_TERMINATION_PIN                             HAL_GPIO_PIN_5

/* Exported macros -----------------------------------------------------------*/
/* Exported variables --------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */
/******************************************************************************/
/* Exported functions for gpio_default in HAL layer                           */
/******************************************************************************/
/**
  * @brief mx_gpio_default init function
  * This function configures the hardware resources used in this example
  * @retval 0  GPIO group correctly initialized
  * @retval -1 Issue detected during GPIO group initialization
  */
system_status_t mx_gpio_default_init(void);

/**
  * @brief  De-initialize gpio_default instance.
  */
system_status_t mx_gpio_default_deinit(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MX_GPIO_DEFAULT_H */
