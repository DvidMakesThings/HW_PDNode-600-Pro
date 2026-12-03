/**
 * @file    test_eth_phy.c
 * @brief   KSZ8081RNA reachability: RMII REF_CLK presence (MAC soft reset completes) and MDIO PHY ID.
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

static void eth_clock_and_pins(void)
{
  static const eth_pin_t pins[] = CFG_ETH_RMII_PINS;

  HAL_RCC_ETH1_EnableClock();
  HAL_RCC_ETH1TX_EnableClock();
  HAL_RCC_ETH1RX_EnableClock();
  HAL_RCC_ETH1CK_EnableClock();
  HAL_RCC_SBS_EnableClock();
  (void)HAL_RCC_ETH1_SetKernelClkSource(HAL_RCC_ETH1_CLK_SRC_PSIK);
  (void)HAL_RCC_ETH1REF_SetKernelClkSource(HAL_RCC_ETH1REF_CLK_SRC_RMII);
  (void)HAL_RCC_ETH1_SetKernelClkPrescaler(HAL_RCC_ETH1_PRESCALER1);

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
  hal_eth_config_t cfg;
  uint16_t         id1  = 0xFFFFU;
  uint16_t         id2  = 0xFFFFU;
  uint16_t         bmcr = 0U;
  uint16_t         bmsr = 0U;
  test_status_t    result;

  board_reset_pulse(CFG_ETH_RST_PORT, CFG_ETH_RST_PIN, CFG_ETH_RST_ACTIVE_LEVEL, CFG_ETH_RST_PULSE_MS,
                    CFG_ETH_RST_RECOVERY_MS);

  eth_clock_and_pins();
  if (HAL_ETH_Init(&s_eth, HAL_ETH1) != HAL_OK)
  {
    fmt_snprintf(detail, len, "ETH1 HAL init failed");
    return TEST_FAIL;
  }

  cfg.mac_addr[0]     = 0x02U;
  cfg.mac_addr[1]     = 0x00U;
  cfg.mac_addr[2]     = (uint8_t)(LL_GetUID_Word0() >> 24);
  cfg.mac_addr[3]     = (uint8_t)(LL_GetUID_Word0() >> 16);
  cfg.mac_addr[4]     = (uint8_t)(LL_GetUID_Word0() >> 8);
  cfg.mac_addr[5]     = (uint8_t)LL_GetUID_Word0();
  cfg.media_interface = HAL_ETH_MEDIA_IF_RMII;

  /* The MAC soft reset only completes with the 50 MHz RMII REF_CLK coming from the PHY. */
  bool ref_clk_ok = (HAL_ETH_SetConfig(&s_eth, &cfg) == HAL_OK);
  if (!ref_clk_ok)
  {
    HAL_ETH_MDIO_UpdateClockRange(&s_eth);
  }

  uint8_t phy_addr = CFG_ETH_PHY_ADDR;
  bool    mdio_ok  = mdio_read(phy_addr, PHY_REG_ID1, &id1) && mdio_read(phy_addr, PHY_REG_ID2, &id2);
  bool    id_ok    = mdio_ok && phy_id_ok(id1, id2);

  if (!id_ok)
  {
    for (uint8_t a = 0U; a < 32U; a++)
    {
      uint16_t s1;
      uint16_t s2;
      if ((a != CFG_ETH_PHY_ADDR) && mdio_read(a, PHY_REG_ID1, &s1) && mdio_read(a, PHY_REG_ID2, &s2) &&
          (s1 != 0xFFFFU) && (s1 != 0x0000U))
      {
        report_printf(REPORT_INDENT "MDIO: PHY responds at address %u (ID=%04X:%04X)\r\n", a, s1, s2);
      }
    }
  }
  else
  {
    (void)mdio_read(phy_addr, PHY_REG_BMCR, &bmcr);
    (void)mdio_read(phy_addr, PHY_REG_BMSR, &bmsr); /* link bit is latched-low: read twice */
    (void)mdio_read(phy_addr, PHY_REG_BMSR, &bmsr);
    report_printf(REPORT_INDENT "BMCR=0x%04X BMSR=0x%04X link=%s (cable not required)\r\n", bmcr, bmsr,
                  ((bmsr & PHY_BMSR_LINK) != 0U) ? "up" : "down");
  }

  if (id_ok && ref_clk_ok)
  {
    fmt_snprintf(detail, len, "MDIO addr %u ID=%04X:%04X (KSZ8081), RMII REF_CLK OK", phy_addr, id1, id2);
    result = TEST_PASS;
  }
  else if (id_ok)
  {
    fmt_snprintf(detail, len, "MDIO ID=%04X:%04X OK, but no RMII REF_CLK (MAC reset timeout)", id1, id2);
    result = TEST_FAIL;
  }
  else
  {
    fmt_snprintf(detail, len, "MDIO addr %u ID=%04X:%04X (expected %04X:%04X)%s", phy_addr, id1, id2,
                 CFG_ETH_PHY_ID1, CFG_ETH_PHY_ID2, ref_clk_ok ? "" : ", no REF_CLK");
    result = TEST_FAIL;
  }

  HAL_ETH_DeInit(&s_eth);
  return result;
}
