
/**
  ******************************************************************************
  * @file           : mx_adc3.h
  * @brief          : Header for mx_adc3.c file.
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
#ifndef MX_ADC3_H
#define MX_ADC3_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* Includes ------------------------------------------------------------------*/
#include "stm32_hal.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/

/** Primary aliases for ADC3_IN10 pin */
#define PDB_ADC_PORT                          HAL_GPIOE
#define PDB_ADC_PIN                           HAL_GPIO_PIN_14

/** Primary aliases for ADC3_IN9 pin */
#define ADC_VBUS_MGMT_PORT                    HAL_GPIOE
#define ADC_VBUS_MGMT_PIN                     HAL_GPIO_PIN_13

/* Exported macros -----------------------------------------------------------*/
/* Exported variables --------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */
/******************************************************************************/
/* Exported functions for ADC in HAL layer */
/******************************************************************************/
/**
  * @brief mx_adc3 init function
  * This function configures the hardware resources used in this example
  * @retval pointer to handle or NULL in case of failure
  */
hal_adc_handle_t *mx_adc3_init(void);

/**
  * @brief  De-initialize adc3 instance and return it.
  */
void mx_adc3_deinit(void);

/**
  * @brief  Get the ADC3 object.
  * @retval Pointer on the ADC3 Handle
  */
hal_adc_handle_t *mx_adc3_gethandle(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* MX_ADC3_H */
