/**
 * @file    i2c_bus.c
 * @brief   Blocking I2C helpers for the PDnode-Mini I2C1 (local) and I2C2 (SMBus) buses.
 */
#include "i2c_bus.h"

#include "CONFIG.h"
#include "board.h"
#include "stm32_utils_i2c.h"

typedef struct
{
  const char    *name;
  hal_i2c_t      instance;
  hal_gpio_t     scl_port;
  uint32_t       scl_pin;
  hal_gpio_t     sda_port;
  uint32_t       sda_pin;
  hal_gpio_af_t  af;
  uint32_t       speed_hz;
} i2c_bus_cfg_t;

static const i2c_bus_cfg_t s_bus_cfg[I2C_BUS_COUNT] = {
  [I2C_BUS_LOCAL] = { "I2C1", HAL_I2C1, CFG_I2C1_SCL_PORT, CFG_I2C1_SCL_PIN, CFG_I2C1_SDA_PORT,
                      CFG_I2C1_SDA_PIN, CFG_I2C1_AF, CFG_I2C1_SPEED_HZ },
  [I2C_BUS_SMBUS] = { "I2C2", HAL_I2C2, CFG_I2C2_SCL_PORT, CFG_I2C2_SCL_PIN, CFG_I2C2_SDA_PORT,
                      CFG_I2C2_SDA_PIN, CFG_I2C2_AF, CFG_I2C2_SPEED_HZ },
};

static hal_i2c_handle_t s_i2c[I2C_BUS_COUNT];
static bool             s_ready[I2C_BUS_COUNT];

const char *i2c_bus_name(i2c_bus_id_t bus)
{
  return s_bus_cfg[bus].name;
}

i2c_idle_levels_t i2c_bus_idle_levels(i2c_bus_id_t bus)
{
  const i2c_bus_cfg_t *c = &s_bus_cfg[bus];
  i2c_idle_levels_t    lv;

  i2c_bus_deinit(bus);
  board_gpio_input(c->scl_port, c->scl_pin, HAL_GPIO_PULL_NO);
  board_gpio_input(c->sda_port, c->sda_pin, HAL_GPIO_PULL_NO);
  HAL_Delay(1);
  lv.scl_high = HAL_GPIO_ReadPin(c->scl_port, c->scl_pin) == HAL_GPIO_PIN_SET;
  lv.sda_high = HAL_GPIO_ReadPin(c->sda_port, c->sda_pin) == HAL_GPIO_PIN_SET;
  return lv;
}

static void i2c_enable_clock(i2c_bus_id_t bus)
{
  if (bus == I2C_BUS_LOCAL)
  {
    HAL_RCC_I2C1_EnableClock();
    (void)HAL_RCC_I2C1_SetKernelClkSource(HAL_RCC_I2C1_CLK_SRC_PCLK1);
  }
  else
  {
    HAL_RCC_I2C2_EnableClock();
    (void)HAL_RCC_I2C2_SetKernelClkSource(HAL_RCC_I2C2_CLK_SRC_PCLK1);
  }
}

bool i2c_bus_init(i2c_bus_id_t bus)
{
  const i2c_bus_cfg_t                  *c = &s_bus_cfg[bus];
  stm32_utils_i2c_timing_basic_config_t tcfg;
  hal_i2c_config_t                      cfg;
  uint32_t                              timing = 0U;

  if (s_ready[bus])
  {
    return true;
  }

  i2c_enable_clock(bus);
  if (HAL_I2C_Init(&s_i2c[bus], c->instance) != HAL_OK)
  {
    return false;
  }

  tcfg.clock_src_freq_hz = HAL_RCC_GetPCLK1Freq();
  tcfg.i2c_freq_hz       = c->speed_hz;
  if (STM32_UTILS_I2C_ComputeTimingBasic(&tcfg, &timing) != STM32_UTILS_I2C_OK)
  {
    return false;
  }

  cfg.timing          = timing;
  cfg.addressing_mode = HAL_I2C_ADDRESSING_7BIT;
  cfg.own_address1    = 0U;
  if (HAL_I2C_SetConfig(&s_i2c[bus], &cfg) != HAL_OK)
  {
    return false;
  }
  (void)HAL_I2C_EnableAnalogFilter(&s_i2c[bus]);

  board_gpio_af(c->scl_port, c->scl_pin, c->af, HAL_GPIO_OUTPUT_OPENDRAIN, HAL_GPIO_PULL_NO,
                HAL_GPIO_SPEED_FREQ_LOW);
  board_gpio_af(c->sda_port, c->sda_pin, c->af, HAL_GPIO_OUTPUT_OPENDRAIN, HAL_GPIO_PULL_NO,
                HAL_GPIO_SPEED_FREQ_LOW);

  s_ready[bus] = true;
  return true;
}

void i2c_bus_deinit(i2c_bus_id_t bus)
{
  if (s_ready[bus])
  {
    HAL_I2C_DeInit(&s_i2c[bus]);
    s_ready[bus] = false;
  }
}

hal_status_t i2c_probe(i2c_bus_id_t bus, uint8_t addr7)
{
  hal_status_t st = HAL_ERROR;

  for (uint32_t i = 0; (i < CFG_I2C_PROBE_TRIALS) && (st != HAL_OK); i++)
  {
    st = HAL_I2C_MASTER_PollForSlaveReady(&s_i2c[bus], (uint32_t)addr7 << 1, CFG_I2C_TIMEOUT_MS);
  }
  return st;
}

hal_status_t i2c_read_reg8(i2c_bus_id_t bus, uint8_t addr7, uint8_t reg, uint8_t *data, uint32_t len)
{
  return HAL_I2C_MASTER_MemRead(&s_i2c[bus], (uint32_t)addr7 << 1, reg, HAL_I2C_MEM_ADDR_8BIT, data, len,
                                CFG_I2C_TIMEOUT_MS);
}

hal_status_t i2c_write_reg8(i2c_bus_id_t bus, uint8_t addr7, uint8_t reg, const uint8_t *data, uint32_t len)
{
  return HAL_I2C_MASTER_MemWrite(&s_i2c[bus], (uint32_t)addr7 << 1, reg, HAL_I2C_MEM_ADDR_8BIT, data, len,
                                 CFG_I2C_TIMEOUT_MS);
}

hal_status_t i2c_read_mem16(i2c_bus_id_t bus, uint8_t addr7, uint16_t mem, uint8_t *data, uint32_t len)
{
  return HAL_I2C_MASTER_MemRead(&s_i2c[bus], (uint32_t)addr7 << 1, mem, HAL_I2C_MEM_ADDR_16BIT, data, len,
                                CFG_I2C_TIMEOUT_MS);
}

hal_status_t i2c_write_byte(i2c_bus_id_t bus, uint8_t addr7, uint8_t value)
{
  return HAL_I2C_MASTER_Transmit(&s_i2c[bus], (uint32_t)addr7 << 1, &value, 1U, CFG_I2C_TIMEOUT_MS);
}

hal_status_t i2c_read_byte(i2c_bus_id_t bus, uint8_t addr7, uint8_t *value)
{
  return HAL_I2C_MASTER_Receive(&s_i2c[bus], (uint32_t)addr7 << 1, value, 1U, CFG_I2C_TIMEOUT_MS);
}
