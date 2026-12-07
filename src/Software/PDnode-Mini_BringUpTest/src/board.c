/**
 * @file    board.c
 * @brief   PDnode-Mini board bring-up: clocks, control GPIOs, timebase.
 */
#include "board.h"

#include "CONFIG.h"

static bool s_heartbeat_ready;

static bool board_clock_init(void)
{
  hal_rcc_bus_clk_config_t bus;
  hal_rcc_psi_config_t     psi;

  if (HAL_RCC_HSIS_Enable() != HAL_OK)
  {
    return false;
  }

  bus.hclk_prescaler  = HAL_RCC_HCLK_PRESCALER1;
  bus.pclk1_prescaler = HAL_RCC_PCLK_PRESCALER1;
  bus.pclk2_prescaler = HAL_RCC_PCLK_PRESCALER1;
  bus.pclk3_prescaler = HAL_RCC_PCLK_PRESCALER1;
  if (HAL_RCC_SetBusClockConfig(&bus) != HAL_OK)
  {
    return false;
  }

  HAL_FLASH_ITF_SetLatency(HAL_FLASH, HAL_FLASH_ITF_LATENCY_4);
  if (HAL_RCC_SetSYSCLKSource(HAL_RCC_SYSCLK_SRC_HSIS) != HAL_OK)
  {
    return false;
  }
  HAL_FLASH_ITF_SetProgrammingDelay(HAL_FLASH, HAL_FLASH_ITF_PROGRAM_DELAY_2);
  if (HAL_UpdateCoreClock() != HAL_OK)
  {
    return false;
  }

  /* USB 48 MHz kernel clock (HSI144 / 3) */
  if (HAL_RCC_HSIDIV3_Enable() != HAL_OK)
  {
    return false;
  }

  /* PSI 100 MHz for the Ethernet kernel clock */
  psi.psi_source = HAL_RCC_PSI_SRC_HSI_8MHz;
  psi.psi_ref    = HAL_RCC_PSI_REF_8MHZ;
  psi.psi_out    = HAL_RCC_PSI_OUT_100MHZ;
  if (HAL_RCC_PSI_SetConfig(&psi) != HAL_OK)
  {
    return false;
  }
  if (HAL_RCC_PSIS_Enable() != HAL_OK)
  {
    return false;
  }
  if (HAL_RCC_PSIK_Enable(HAL_RCC_PSIK_DIV1) != HAL_OK)
  {
    return false;
  }

  return (HAL_RCC_GetSYSCLKFreq() == CFG_SYSCLK_HZ);
}

void board_gpio_write(hal_gpio_t port, uint32_t pin, uint32_t level)
{
  HAL_GPIO_WritePin(port, pin, (level != 0U) ? HAL_GPIO_PIN_SET : HAL_GPIO_PIN_RESET);
}

void board_gpio_output(hal_gpio_t port, uint32_t pin, uint32_t level)
{
  hal_gpio_config_t cfg = { 0 };

  cfg.mode        = HAL_GPIO_MODE_OUTPUT;
  cfg.pull        = HAL_GPIO_PULL_NO;
  cfg.speed       = HAL_GPIO_SPEED_FREQ_LOW;
  cfg.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
  cfg.init_state  = (level != 0U) ? HAL_GPIO_PIN_SET : HAL_GPIO_PIN_RESET;
  (void)HAL_GPIO_Init(port, pin, &cfg);
}

void board_gpio_input(hal_gpio_t port, uint32_t pin, hal_gpio_pull_t pull)
{
  hal_gpio_config_t cfg = { 0 };

  cfg.mode = HAL_GPIO_MODE_INPUT;
  cfg.pull = pull;
  (void)HAL_GPIO_Init(port, pin, &cfg);
}

void board_gpio_af(hal_gpio_t port, uint32_t pin, hal_gpio_af_t af, hal_gpio_output_t otype,
                   hal_gpio_pull_t pull, hal_gpio_speed_freq_t speed)
{
  hal_gpio_config_t cfg = { 0 };

  cfg.mode        = HAL_GPIO_MODE_ALTERNATE;
  cfg.output_type = otype;
  cfg.pull        = pull;
  cfg.speed       = speed;
  cfg.alternate   = af;
  (void)HAL_GPIO_Init(port, pin, &cfg);
}

void board_reset_pulse(hal_gpio_t port, uint32_t pin, uint32_t active_level, uint32_t pulse_ms,
                       uint32_t recovery_ms)
{
  board_gpio_write(port, pin, active_level);
  HAL_Delay(pulse_ms);
  board_gpio_write(port, pin, active_level ^ 1U);
  HAL_Delay(recovery_ms);
}

bool board_usb_host_attached(void)
{
  return HAL_GPIO_ReadPin(CFG_USB_ATTACHED_PORT, CFG_USB_ATTACHED_PIN) == HAL_GPIO_PIN_RESET;
}

static void board_control_gpio_init(void)
{
  HAL_RCC_GPIOA_EnableClock();
  HAL_RCC_GPIOB_EnableClock();
  HAL_RCC_GPIOC_EnableClock();
  HAL_RCC_GPIOD_EnableClock();
  HAL_RCC_GPIOE_EnableClock();

  /* Reset lines start released so the devices run while the USB console comes up. */
  board_gpio_output(CFG_MCP23017_RST_PORT, CFG_MCP23017_RST_PIN, CFG_MCP23017_RST_ACTIVE_LEVEL ^ 1U);
  board_gpio_output(CFG_TCA9548A_RST_PORT, CFG_TCA9548A_RST_PIN, CFG_TCA9548A_RST_ACTIVE_LEVEL ^ 1U);
  board_gpio_output(CFG_ETH_RST_PORT, CFG_ETH_RST_PIN, CFG_ETH_RST_ACTIVE_LEVEL ^ 1U);

  board_gpio_input(CFG_USB_ATTACHED_PORT, CFG_USB_ATTACHED_PIN, HAL_GPIO_PULL_NO);
}

bool board_init(void)
{
  if (HAL_Init() != HAL_OK)
  {
    return false;
  }
  if (!board_clock_init())
  {
    return false;
  }
  board_control_gpio_init();
  HAL_RCC_TIM2_EnableClock();
  HAL_RCC_TIM2_Reset();
  board_gpio_af(CFG_HEARTBEAT_PORT, CFG_HEARTBEAT_PIN, CFG_HEARTBEAT_AF,
                HAL_GPIO_OUTPUT_PUSHPULL, HAL_GPIO_PULL_NO, HAL_GPIO_SPEED_FREQ_LOW);
  TIM2->PSC = CFG_SYSCLK_HZ / (CFG_HEARTBEAT_PWM_HZ * CFG_HEARTBEAT_PWM_STEPS) - 1U;
  TIM2->ARR = CFG_HEARTBEAT_PWM_STEPS - 1U;
  TIM2->CCR4 = 0U;
  TIM2->CCMR2 = (6U << TIM_CCMR2_OC4M_Pos) | TIM_CCMR2_OC4PE;
  TIM2->CCER = TIM_CCER_CC4E;
  TIM2->EGR = TIM_EGR_UG;
  TIM2->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
  s_heartbeat_ready = true;
  return true;
}

void SysTick_Handler(void)
{
  HAL_IncTick();
  if (s_heartbeat_ready)
  {
    uint32_t phase = HAL_GetTick() % (2U * CFG_HEARTBEAT_FADE_HALF_MS);
    uint32_t ramp = phase < CFG_HEARTBEAT_FADE_HALF_MS ? phase : 2U * CFG_HEARTBEAT_FADE_HALF_MS - phase;
    uint32_t linear = ramp * CFG_HEARTBEAT_PWM_STEPS / CFG_HEARTBEAT_FADE_HALF_MS;
    TIM2->CCR4 = linear * linear / CFG_HEARTBEAT_PWM_STEPS;
  }
}

void HardFault_Handler(void)
{
  for (;;)
  {
  }
}
