/**
  ******************************************************************************
  * @file           : mx_fdcan1.c
  * @brief          : FDCAN1 Peripheral initialization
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
#include "mx_fdcan1.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private functions prototype------------------------------------------------*/
/* Exported variables by reference--------------------------------------------*/
static hal_fdcan_handle_t hFDCAN1;
/******************************************************************************/
/* Exported functions for FDCAN1 in HAL layer                                 */
/******************************************************************************/
hal_fdcan_handle_t *mx_fdcan1_init(void)
{
  hal_fdcan_config_t fdcan_config;

  HAL_RCC_FDCAN_EnableClock();

  if (HAL_FDCAN_Init(&hFDCAN1, HAL_FDCAN1) != HAL_OK)
  {
    return NULL;
  }

  if (HAL_RCC_FDCAN_SetKernelClkSource(HAL_RCC_FDCAN_CLK_SRC_PCLK1) != HAL_OK)
  {
    return NULL;
  }

  /* FDCAN configuration */

  /* FDCAN clock Divider                      = 1 */
  /* FDCAN clock frequency after prescaler    = 144.000 MHz */

  /* Nominal bitrate                          = 500.000 kbps */
  /* Nominal time quanta                      = 6.94 ns */
  /* Nominal sample point                     = 79.86 % */

  hal_fdcan_nominal_bit_timing_t fdcan_nominal_bit_timing;
  fdcan_nominal_bit_timing.nominal_prescaler  = 1;
  fdcan_nominal_bit_timing.nominal_time_seg1  = 229;
  fdcan_nominal_bit_timing.nominal_time_seg2  = 58;
  fdcan_nominal_bit_timing.nominal_jump_width = 1;

  /* Data bitrate                             = 2000.000 kbps */
  /* Data time quanta                         = 13.89 ns */
  /* Data sample point                        = 75.00 % */

  hal_fdcan_data_bit_timing_t fdcan_data_bit_timing;
  fdcan_data_bit_timing.data_prescaler        = 2;
  fdcan_data_bit_timing.data_time_seg1        = 26;
  fdcan_data_bit_timing.data_time_seg2        = 9;
  fdcan_data_bit_timing.data_jump_width       = 1;

  fdcan_config.nominal_bit_timing   = fdcan_nominal_bit_timing;
  fdcan_config.data_bit_timing      = fdcan_data_bit_timing;

  fdcan_config.frame_format         = HAL_FDCAN_FRAME_FORMAT_FD_BRS;
  fdcan_config.mode                 = HAL_FDCAN_MODE_NORMAL;
  fdcan_config.auto_retransmission  = HAL_FDCAN_AUTO_RETRANSMISSION_ENABLE;
  fdcan_config.transmit_pause       = HAL_FDCAN_TRANSMIT_PAUSE_DISABLE;
  fdcan_config.protocol_exception   = HAL_FDCAN_PROTOCOL_EXCEPTION_ENABLE;
  fdcan_config.std_filters_nbr      = 0U;
  fdcan_config.ext_filters_nbr      = 0U;
  fdcan_config.tx_fifo_queue_mode   = HAL_FDCAN_TX_MODE_FIFO;

  if (HAL_FDCAN_SetConfig(&hFDCAN1, &fdcan_config) != HAL_OK)
  {
    return NULL;
  }

  if (HAL_FDCAN_SetClockDivider(&hFDCAN1, HAL_FDCAN_CLOCK_DIV_1) != HAL_OK)
  {
    return NULL;
  }

  /* Standard filters: No filters allocated */

  /* Extended filters: No filters allocated */

  /* Configure the global filter acceptance/rejection rules */
  hal_fdcan_global_filter_config_t global_filter_cfg;
  global_filter_cfg.acceptance_non_matching_std = HAL_FDCAN_NO_MATCH_TO_RX_FIFO_0;
  global_filter_cfg.acceptance_non_matching_ext = HAL_FDCAN_NO_MATCH_TO_RX_FIFO_0;
  global_filter_cfg.acceptance_remote_std       = HAL_FDCAN_REMOTE_REJECT;
  global_filter_cfg.acceptance_remote_ext       = HAL_FDCAN_REMOTE_REJECT;
  if (HAL_FDCAN_SetGlobalFilter(&hFDCAN1, &global_filter_cfg) != HAL_OK)
  {
    return NULL;
  }

  /* ### FDCAN1 GPIO Configuration ########################### */
  /* GPIO Clocks activation */
  HAL_RCC_GPIOB_EnableClock();

  hal_gpio_config_t  gpio_config;

  /**
    [GPIO Pin] ------> [Signal Name]

       PB8     ------>   FDCAN1_RX
       PB9     ------>   FDCAN1_TX
    **/
  gpio_config.mode        = HAL_GPIO_MODE_ALTERNATE;
  gpio_config.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
  gpio_config.pull        = HAL_GPIO_PULL_NO;
  gpio_config.speed       = HAL_GPIO_SPEED_FREQ_LOW;
  gpio_config.alternate   = HAL_GPIO_AF_9;
  HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_8 | HAL_GPIO_PIN_9, &gpio_config);

  /* Enable individual interrupts */
  if (HAL_FDCAN_EnableInterrupts(&hFDCAN1, HAL_FDCAN_IT_RX_FIFO_0_NEW_MSG) != HAL_OK)
  {
    return NULL;
  }

  /* Connect interrupt groups to interrupt line_0 */
  if (HAL_FDCAN_SetInterruptGroupsToLine(&hFDCAN1,
                                         HAL_FDCAN_IT_GROUP_RX_FIFO_0,
                                         HAL_FDCAN_IT_LINE_0) != HAL_OK)
  {
    return NULL;
  }

  if (HAL_FDCAN_EnableInterruptLines(&hFDCAN1, HAL_FDCAN_IT_LINE_0) != HAL_OK)
  {
    return NULL;
  }

  HAL_CORTEX_NVIC_SetPriority(FDCAN1_IT0_IRQn, HAL_CORTEX_NVIC_PREEMP_PRIORITY_5, HAL_CORTEX_NVIC_SUB_PRIORITY_0);
  HAL_CORTEX_NVIC_EnableIRQ(FDCAN1_IT0_IRQn);

  return &hFDCAN1;
}

void mx_fdcan1_deinit(void)
{
  /* Disable the FDCAN interrupt line 0 */
  HAL_CORTEX_NVIC_DisableIRQ(FDCAN1_IT0_IRQn);

  /* Deinitialize the FDCAN peripheral */
  (void)HAL_FDCAN_DeInit(&hFDCAN1);

  /* De-initialize all GPIOB pins associated with FDCAN1 */
  HAL_GPIO_DeInit(HAL_GPIOB, HAL_GPIO_PIN_8 | HAL_GPIO_PIN_9);
}

hal_fdcan_handle_t *mx_fdcan1_gethandle(void)
{
  return &hFDCAN1;
}

/******************************************************************************/
/*                             FDCAN1 Interrupt 0                             */
/******************************************************************************/
void FDCAN1_IT0_IRQHandler(void)
{
  HAL_FDCAN_Line0_IRQHandler(&hFDCAN1);
}
