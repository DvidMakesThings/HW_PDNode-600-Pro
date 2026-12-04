/**
 * @file    test_eth_phy.c
 * @brief   Cable-independent PHY detection over GPIO MDIO, plus MAC/RMII diagnostics.
 */
#include "tests.h"

#include "CONFIG.h"
#include "board.h"
#include "stm32_hal.h"

#define PHY_REG_BMCR    0x00U
#define PHY_REG_BMSR    0x01U
#define PHY_REG_ID1     0x02U
#define PHY_REG_ID2     0x03U
#define PHY_BMSR_LINK   0x0004U

typedef struct
{
  hal_gpio_t    port;
  uint32_t      pin;
  hal_gpio_af_t af;
} eth_pin_t;

static hal_eth_handle_t s_eth;

/* SysTick runs from HCLK. Waiting on its downcounter avoids compiler-dependent
 * busy-loop timing; interrupts can only lengthen an MDC phase. */
static void mdio_delay(void)
{
  uint32_t previous = SysTick->VAL;
  uint32_t elapsed = 0U;
  uint32_t period = SysTick->LOAD + 1U;
  uint32_t wanted = (SystemCoreClock / 1000000U) * CFG_ETH_MDIO_HALF_PERIOD_US;
  while (elapsed < wanted)
  {
    uint32_t now = SysTick->VAL;
    elapsed += previous >= now ? previous - now : previous + period - now;
    previous = now;
  }
}

static void mdio_gpio_init(void)
{
  hal_gpio_config_t cfg = { 0 };
  board_gpio_output(CFG_ETH_MDC_PORT, CFG_ETH_MDC_PIN, 0U);
  cfg.mode = HAL_GPIO_MODE_OUTPUT;
  cfg.output_type = HAL_GPIO_OUTPUT_OPENDRAIN;
  cfg.pull = HAL_GPIO_PULL_NO; /* use the board's MDIO pull-up */
  cfg.speed = HAL_GPIO_SPEED_FREQ_LOW;
  cfg.init_state = HAL_GPIO_PIN_SET; /* release MDIO, never drive it high */
  (void)HAL_GPIO_Init(CFG_ETH_MDIO_PORT, CFG_ETH_MDIO_PIN, &cfg);
}

static unsigned mdio_bit(unsigned bit)
{
  board_gpio_write(CFG_ETH_MDIO_PORT, CFG_ETH_MDIO_PIN, bit);
  mdio_delay();
  /* PHY output changes AFTER MDC rises (DS00002199F, tMD3). Sample
   * the current bit before that edge, not the next bit after the high delay. */
  unsigned value = HAL_GPIO_ReadPin(CFG_ETH_MDIO_PORT, CFG_ETH_MDIO_PIN) == HAL_GPIO_PIN_SET;
  board_gpio_write(CFG_ETH_MDC_PORT, CFG_ETH_MDC_PIN, 1U);
  mdio_delay();
  board_gpio_write(CFG_ETH_MDC_PORT, CFG_ETH_MDC_PIN, 0U);
  return value;
}

static void mdio_bits(uint32_t value, unsigned count)
{
  while (count > 0U)
  {
    count--;
    (void)mdio_bit((value >> count) & 1U);
  }
}

static bool gpio_mdio_read(uint8_t phy, uint8_t reg, uint16_t *value)
{
  mdio_bits(0xFFFFFFFFU, 32U); /* preamble, no suppression */
  mdio_bits(0x6U, 4U);        /* ST=01, OP=10 (Clause 22 read) */
  mdio_bits(phy, 5U);
  mdio_bits(reg, 5U);
  (void)mdio_bit(1U);         /* first turnaround bit: both sides release */
  bool ack = (mdio_bit(1U) == 0U); /* PHY drives second turnaround bit low */
  uint16_t data = 0U;
  for (unsigned i = 0U; i < 16U; i++)
  {
    data = (uint16_t)((data << 1) | mdio_bit(1U));
  }
  (void)mdio_bit(1U);         /* idle/release */
  *value = data;
  return ack;
}

static void eth_clock_and_pins(void)
{
  static const eth_pin_t pins[] = CFG_ETH_RMII_PINS;

  /* The kernel source/divider may only be changed with ETH1 clock disabled. */
  HAL_RCC_ETH1CK_DisableClock();
  HAL_RCC_ETH1TX_DisableClock();
  HAL_RCC_ETH1RX_DisableClock();
  HAL_RCC_ETH1_DisableClock();
  HAL_RCC_SBS_EnableClock();
  (void)HAL_RCC_ETH1_SetConfigKernelClk(HAL_RCC_ETH1_CLK_SRC_PSIK, HAL_RCC_ETH1_PRESCALER1);
  (void)HAL_RCC_ETH1REF_SetKernelClkSource(HAL_RCC_ETH1REF_CLK_SRC_RMII);
  report_printf(REPORT_INDENT "ETH clock source readback=%s, RCC_CCIPR3=0x%08lX\r\n",
                HAL_RCC_ETH1_GetKernelClkSource() == HAL_RCC_ETH1_CLK_SRC_PSIK ? "PSIK" : "UNEXPECTED", RCC->CCIPR3);
  HAL_RCC_ETH1_EnableClock();
  HAL_RCC_ETH1TX_EnableClock();
  HAL_RCC_ETH1RX_EnableClock();
  HAL_RCC_ETH1CK_EnableClock();

  for (size_t i = 0; i < (sizeof(pins) / sizeof(pins[0])); i++)
  {
    board_gpio_af(pins[i].port, pins[i].pin, pins[i].af, HAL_GPIO_OUTPUT_PUSHPULL, HAL_GPIO_PULL_NO,
                  HAL_GPIO_SPEED_FREQ_HIGH);
  }
}

static bool mdio_read(uint8_t phy, uint8_t reg, uint16_t *val)
{
  return HAL_ETH_MDIO_C22ReadData(&s_eth, phy, reg, val) == HAL_OK;
}

static bool phy_id_ok(uint16_t id1, uint16_t id2)
{
  return (id1 == CFG_ETH_PHY_ID1) && ((id2 & CFG_ETH_PHY_ID2_MASK) == CFG_ETH_PHY_ID2);
}

test_status_t test_eth_phy(char *detail, size_t len)
{
  hal_eth_config_t cfg = { 0 };
  uint16_t id1 = 0xFFFFU;
  uint16_t id2 = 0xFFFFU;
  uint8_t phy_addr = CFG_ETH_PHY_ADDR;
  uint32_t matches = 0U;
  uint32_t responders = 0U;

  mdio_gpio_init();
  board_reset_pulse(CFG_ETH_RST_PORT, CFG_ETH_RST_PIN, CFG_ETH_RST_ACTIVE_LEVEL, CFG_ETH_RST_PULSE_MS,
                    CFG_ETH_RST_RECOVERY_MS);
  report_printf(REPORT_INDENT "GPIO MDIO: reset recovery %ums, MDIO idle=%u, scan PHY 0..31\r\n",
                CFG_ETH_RST_RECOVERY_MS,
                HAL_GPIO_ReadPin(CFG_ETH_MDIO_PORT, CFG_ETH_MDIO_PIN) == HAL_GPIO_PIN_SET ? 1U : 0U);
  for (uint8_t a = 0U; a < 32U; a++)
  {
    uint16_t a1, a2;
    bool ack1 = gpio_mdio_read(a, PHY_REG_ID1, &a1);
    bool ack2 = gpio_mdio_read(a, PHY_REG_ID2, &a2);
    if (ack1 || ack2)
    {
      responders++;
      report_printf(REPORT_INDENT "GPIO PHY %u: TA=%u/%u ID=%04X:%04X%s\r\n", a,
                    ack1 ? 1U : 0U, ack2 ? 1U : 0U, a1, a2,
                    ack1 && ack2 && phy_id_ok(a1, a2) ? " KSZ8081" : " (not confirmed)");
    }
    if (ack1 && ack2 && phy_id_ok(a1, a2))
    {
      matches++;
      if (matches == 1U || a == CFG_ETH_PHY_ADDR)
      {
        phy_addr = a;
        id1 = a1;
        id2 = a2;
      }
    }
  }
  report_printf(REPORT_INDENT "GPIO scan: %lu turnaround responders, %lu matching PHY IDs\r\n", responders, matches);
  bool id_ok = matches > 0U;
  if (id_ok)
  {
    uint16_t check1, check2;
    id_ok = gpio_mdio_read(phy_addr, PHY_REG_ID1, &check1) &&
            gpio_mdio_read(phy_addr, PHY_REG_ID2, &check2) && check1 == id1 && check2 == id2;
    report_printf(REPORT_INDENT "PHY %u ID repeat: %s\r\n", phy_addr, id_ok ? "stable" : "FAIL");
    static const uint8_t regs[] = { PHY_REG_BMCR, PHY_REG_BMSR, 0x17U, 0x1EU, 0x1FU };
    for (size_t i = 0U; i < sizeof(regs); i++)
    {
      uint16_t value = 0U;
      if (regs[i] == PHY_REG_BMSR)
      {
        (void)gpio_mdio_read(phy_addr, regs[i], &value); /* clear latch-low */
      }
      bool ack = gpio_mdio_read(phy_addr, regs[i], &value);
      report_printf(REPORT_INDENT "PHY %u reg 0x%02X = 0x%04X TA=%u", phy_addr, regs[i], value, ack ? 1U : 0U);
      if (regs[i] == PHY_REG_BMSR && ack)
      {
        report_printf(" link=%s (cable not required)", value & PHY_BMSR_LINK ? "up" : "down");
      }
      report_printf("\r\n");
    }
  }

  /* Restore alternate functions and assess the MAC separately from PHY presence. */
  eth_clock_and_pins();
  if (HAL_ETH_Init(&s_eth, HAL_ETH1) != HAL_OK)
  {
    fmt_snprintf(detail, len, "GPIO PHY %s; ETH1 HAL init failed", id_ok ? "detected" : "not detected");
    return id_ok ? TEST_PASS : TEST_FAIL;
  }

  /* UID storage requires word accesses. The non-volatile LL getter followed
   * by byte extraction can compile to LDRB and cause a precise bus fault. */
  const uint32_t uid0 = *(volatile const uint32_t *)UID_BASE;
  cfg.mac_addr[0]     = 0x02U;
  cfg.mac_addr[1]     = 0x00U;
  cfg.mac_addr[2]     = (uint8_t)(uid0 >> 24);
  cfg.mac_addr[3]     = (uint8_t)(uid0 >> 16);
  cfg.mac_addr[4]     = (uint8_t)(uid0 >> 8);
  cfg.mac_addr[5]     = (uint8_t)uid0;
  cfg.media_interface = HAL_ETH_MEDIA_IF_RMII;

  bool mac_ok = (HAL_ETH_SetConfig(&s_eth, &cfg) == HAL_OK);
  report_printf(REPORT_INDENT "MAC/RMII: init=%s DMAMR=0x%08lX; cable/link state is not a pass criterion\r\n",
                mac_ok ? "OK" : "FAIL (check clocks/reset/interface)", ETH1->DMAMR);
  if (mac_ok)
  {
    uint16_t h1 = 0xFFFFU, h2 = 0xFFFFU;
    bool h_ok = mdio_read(phy_addr, PHY_REG_ID1, &h1) && mdio_read(phy_addr, PHY_REG_ID2, &h2);
    report_printf(REPORT_INDENT "HAL MDIO PHY %u: status=%s ID=%04X:%04X\r\n",
                  phy_addr, h_ok ? "OK" : "ERROR", h1, h2);
  }
  else
  {
    report_printf(REPORT_INDENT "HAL MDIO skipped: MAC not configured; timeout alone does not prove a missing REF_CLK\r\n");
  }
  if (id_ok)
  {
    fmt_snprintf(detail, len, "GPIO MDIO addr %u ID=%04X:%04X stable, PHY detected%s", phy_addr, id1, id2,
                 mac_ok ? "" : "; WARN MAC init failed");
  }
  else
  {
    fmt_snprintf(detail, len, "no stable KSZ8081 ID on GPIO MDIO addresses 0..31 (%lu TA responders)", responders);
  }

  HAL_ETH_DeInit(&s_eth);
  return id_ok ? TEST_PASS : TEST_FAIL;
}
