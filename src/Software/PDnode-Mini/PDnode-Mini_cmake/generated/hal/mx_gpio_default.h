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

/* GPIO pin aliases for PB0 */
#define ETH_NRST_MCU_PORT                               HAL_GPIOB
#define ETH_NRST_MCU_PIN                                HAL_GPIO_PIN_0

/* GPIO pin aliases for PB1 */
#define PHY_LINK_LED_PORT                               HAL_GPIOB
#define PHY_LINK_LED_PIN                                HAL_GPIO_PIN_1

/* GPIO pin aliases for PB4(NJTRST) */
#define MCP_RESET_PORT                                  HAL_GPIOB
#define MCP_RESET_PIN                                   HAL_GPIO_PIN_4

/* GPIO pin aliases for PC13 */
#define TCA_RST_PORT                                    HAL_GPIOC
#define TCA_RST_PIN                                     HAL_GPIO_PIN_13

/* GPIO pin aliases for PD0 */
#define EN_PORT1_PORT                                   HAL_GPIOD
#define EN_PORT1_PIN                                    HAL_GPIO_PIN_0

/* GPIO pin aliases for PD1 */
#define EN_PORT2_PORT                                   HAL_GPIOD
#define EN_PORT2_PIN                                    HAL_GPIO_PIN_1

/* GPIO pin aliases for PD5 */
#define PAC_ALERT_PORT                                  HAL_GPIOD
#define PAC_ALERT_PIN                                   HAL_GPIO_PIN_5

/* GPIO pin aliases for PD6 */
#define FAULT_PORT1_PORT                                HAL_GPIOD
#define FAULT_PORT1_PIN                                 HAL_GPIO_PIN_6

/* GPIO pin aliases for PD7 */
#define FAULT_PORT2_PORT                                HAL_GPIOD
#define FAULT_PORT2_PIN                                 HAL_GPIO_PIN_7

/* GPIO pin aliases for PD9 */
#define NUSB_MGMT_ATTACHED_PORT                         HAL_GPIOD
#define NUSB_MGMT_ATTACHED_PIN                          HAL_GPIO_PIN_9

/* GPIO pin aliases for PD10 */
#define FAULT_HOST_PORT                                 HAL_GPIOD
#define FAULT_HOST_PIN                                  HAL_GPIO_PIN_10

/* GPIO pin aliases for PD13 */
#define V_CAN_ENABLE_PORT                               HAL_GPIOD
#define V_CAN_ENABLE_PIN                                HAL_GPIO_PIN_13

/* GPIO pin aliases for PD14 */
#define CAN_LINKDET_PORT                                HAL_GPIOD
#define CAN_LINKDET_PIN                                 HAL_GPIO_PIN_14

/* GPIO pin aliases for PE3 */
#define PGOOD_COMBINED_PORT                             HAL_GPIOE
#define PGOOD_COMBINED_PIN                              HAL_GPIO_PIN_3

/* GPIO pin aliases for PE5 */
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
