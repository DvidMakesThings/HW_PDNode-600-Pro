/**
 * @file    test_eth_phy.c
 * @brief   Cable-independent PHY detection using the ETH1 hardware MDIO controller.
 */
#include "tests.h"

#include "CONFIG.h"
#include "board.h"
#include "stm32_hal.h"
#include "stm32c5xx_ll_sbs.h"
#include <string.h>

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
static uint32_t s_tx_desc[256] __attribute__((aligned(32)));
static uint32_t s_rx_desc[256] __attribute__((aligned(32)));
static uint8_t s_rx_buf[4][1536] __attribute__((aligned(32)));
static uint8_t s_arp[60] __attribute__((aligned(32)));
static bool s_rx_used[4], s_arp_reply, s_phy_loopback, s_loopback_phase;
static unsigned s_rx_count, s_tx_count;
static uint32_t s_rx_errors, s_tx_errors;
static uint8_t s_local_mac[6], s_peer_mac[6];
static const uint8_t s_gateway[4] = CFG_ETH_GATEWAY_IPV4;

static void eth_rx_alloc(hal_eth_handle_t *eth, uint32_t channel, uint32_t size, void **buf, void **data)
{
  (void)eth; (void)channel;
  *buf = NULL; *data = NULL;
  if (size > sizeof(s_rx_buf[0])) return;
  for (unsigned i = 0; i < 4; i++) if (!s_rx_used[i])
  { s_rx_used[i] = true; *buf = s_rx_buf[i]; return; }
}

static hal_status_t eth_rx_done(hal_eth_handle_t *eth, uint32_t channel, void *buf, uint32_t size,
                                hal_eth_rx_cb_pkt_data_t meta)
{
  (void)eth; (void)channel;
  const uint8_t *p = buf;
  if (!(meta.status & HAL_ETH_RX_STATUS_INVALID))
  {
    s_rx_count++;
    s_rx_errors |= meta.errors;
    if (s_loopback_phase && !meta.errors && size >= sizeof(s_arp) && !memcmp(p,s_arp,sizeof(s_arp))) s_phy_loopback=true;
    if ((s_rx_count <= 12U || s_loopback_phase) && size >= 14U)
    {
      report_printf(REPORT_INDENT "RX frame %u len=%lu status=%08lX: ",s_rx_count,size,meta.status);
      for(unsigned j=0;j<size && j<64U;j++) report_printf("%02X",p[j]);
      report_printf("\r\n");
    }
    uint32_t full = HAL_ETH_RX_STATUS_FD | HAL_ETH_RX_STATUS_LD;
    if (!meta.errors && (meta.status & full) == full && size >= 42U &&
        !memcmp(p, s_local_mac, 6) && p[12] == 8U && p[13] == 6U &&
        p[14] == 0U && p[15] == 1U && p[16] == 8U && p[17] == 0U &&
        p[18] == 6U && p[19] == 4U && p[20] == 0U && p[21] == 2U &&
        !memcmp(p+28, s_gateway, 4) && !memcmp(p+32, s_local_mac, 6) &&
        !memcmp(p+6, p+22, 6) && !memcmp(p+38, s_arp+28, 4))
    { memcpy(s_peer_mac, p+22, 6); s_arp_reply = true; }
  }
  for (unsigned i = 0; i < 4; i++) if (buf == s_rx_buf[i]) s_rx_used[i] = false;
  return HAL_OK;
}

static hal_status_t eth_tx_done(hal_eth_handle_t *eth, uint32_t channel, void *buf, hal_eth_tx_cb_pkt_data_t meta)
{
  (void)eth; (void)channel; (void)buf;
  if (!(meta.status & HAL_ETH_TX_STATUS_INVALID)) { s_tx_count++; s_tx_errors |= meta.errors; }
  return HAL_OK;
}

static bool eth_gateway_probe(const uint8_t mac[6])
{
  uint16_t control = 0U;
  if (HAL_ETH_MDIO_C22ReadData(&s_eth, CFG_ETH_PHY_ADDR, 0x1EU, &control) != HAL_OK) return false;
  unsigned mode = control & 7U; /* KSZ8081 PHY Control 1 operation-mode indication */
  if (mode != 1U && mode != 2U && mode != 5U && mode != 6U) return false;
  hal_eth_link_config_t link = {0};
  link.speed = (mode & 2U) ? HAL_ETH_MAC_SPEED_100M : HAL_ETH_MAC_SPEED_10M;
  link.duplex_mode = (mode & 4U) ? HAL_ETH_MAC_FULL_DUPLEX_MODE : HAL_ETH_MAC_HALF_DUPLEX_MODE;
  if (HAL_ETH_UpdateConfigLink(&s_eth, &link) != HAL_OK) return false;
  report_printf(REPORT_INDENT "Negotiated %uMbps %s duplex, PHY1E=%04X\r\n", mode&2U?100U:10U, mode&4U?"full":"half",control);
  hal_eth_tx_channel_config_t tx;
  hal_eth_rx_channel_config_t rx;
  HAL_ETH_GetConfigTxChannel(&s_eth, HAL_ETH_TX_CHANNEL_0, &tx);
  HAL_ETH_GetConfigRxChannel(&s_eth, HAL_ETH_RX_CHANNEL_0, &rx);
  tx.max_app_buffers_num = 2U;
  rx.max_app_buffers_num = 4U;
  tx.req_desc_size_align_byte = rx.req_desc_size_align_byte = 32U;
  rx.dma_channel_config.rx_buffer_len_byte = sizeof(s_rx_buf[0]);
  if (HAL_ETH_SetConfigTxChannel(&s_eth, HAL_ETH_TX_CHANNEL_0, &tx) != HAL_OK ||
      HAL_ETH_SetConfigRxChannel(&s_eth, HAL_ETH_RX_CHANNEL_0, &rx) != HAL_OK ||
      HAL_ETH_RegisterChannelRxAllocateCallback(&s_eth, HAL_ETH_RX_CHANNEL_0, eth_rx_alloc) != HAL_OK ||
      HAL_ETH_RegisterChannelRxCptCallback(&s_eth, HAL_ETH_RX_CHANNEL_0, eth_rx_done) != HAL_OK ||
      HAL_ETH_RegisterChannelTxCptCallback(&s_eth, HAL_ETH_TX_CHANNEL_0, eth_tx_done) != HAL_OK) return false;
  hal_eth_channel_alloc_needs_t tn, rn;
  HAL_ETH_GetChannelAllocNeeds(&s_eth, HAL_ETH_TX_CHANNEL_0, &tn);
  HAL_ETH_GetChannelAllocNeeds(&s_eth, HAL_ETH_RX_CHANNEL_0, &rn);
  if (tn.mem_size_byte > sizeof(s_tx_desc) || rn.mem_size_byte > sizeof(s_rx_desc) ||
      tn.mem_addr_align_byte > 32U || rn.mem_addr_align_byte > 32U) return false;
  memset(s_rx_used,0,sizeof(s_rx_used));
  s_arp_reply=false; s_phy_loopback=false; s_loopback_phase=false;
  s_rx_count=0; s_tx_count=0; s_rx_errors=0; s_tx_errors=0;
  memcpy(s_local_mac,mac,6);
  if (HAL_ETH_StartChannel(&s_eth,HAL_ETH_RX_CHANNEL_0,s_rx_desc,sizeof(s_rx_desc)) != HAL_OK) return false;
  if (HAL_ETH_StartChannel(&s_eth,HAL_ETH_TX_CHANNEL_0,s_tx_desc,sizeof(s_tx_desc)) != HAL_OK)
  { (void)HAL_ETH_StopChannel(&s_eth,HAL_ETH_RX_CHANNEL_0); return false; }
  memset(s_arp,0,sizeof(s_arp));
  memset(s_arp,0xFF,6); memcpy(s_arp+6,mac,6);
  s_arp[12]=8; s_arp[13]=6; s_arp[15]=1; s_arp[16]=8;
  s_arp[18]=6; s_arp[19]=4; s_arp[21]=1;
  memcpy(s_arp+22,mac,6); memcpy(s_arp+38,s_gateway,4);
  report_printf(REPORT_INDENT "TX frame: ");
  for(unsigned j=0;j<sizeof(s_arp);j++)report_printf("%02X",s_arp[j]);
  report_printf("\r\n");
  /* Sender IP 0.0.0.0: an ARP probe, no unallocated local IP is claimed. */
  hal_eth_buffer_t buffer = {s_arp,sizeof(s_arp)};
  hal_eth_tx_pkt_config_t packet = {0};
  packet.attributes = HAL_ETH_TX_PKT_CTRL_CRCPAD;
  packet.crc_pad_ctrl = HAL_ETH_TX_PKT_CRC_PAD_INSERT;
  uint32_t start=HAL_GetTick(), next=0U;
  unsigned requests=0U;
  while (HAL_GetTick()-start < CFG_ETH_ARP_TIMEOUT_MS && !s_arp_reply)
  {
    uint32_t pending=0U;
    (void)HAL_ETH_ExecDataHandler(&s_eth,HAL_ETH_RX_CHANNEL_0|HAL_ETH_TX_CHANNEL_0,&pending);
    if (HAL_GetTick()-start >= next && HAL_ETH_GetChannelBufferInUseCount(&s_eth,HAL_ETH_TX_CHANNEL_0)==0U)
    {
      if(HAL_ETH_RequestTx(&s_eth,HAL_ETH_TX_CHANNEL_0,&buffer,1U,&packet)==HAL_OK) requests++;
      next+=1000U;
    }
    HAL_Delay(1U);
  }
  report_printf(REPORT_INDENT "ARP probe 0.0.0.0 -> %u.%u.%u.%u: requests=%u TX=%u RX=%u TXerr=%08lX RXerr=%08lX reply=%s\r\n",
                s_gateway[0],s_gateway[1],s_gateway[2],s_gateway[3],requests,s_tx_count,s_rx_count,s_tx_errors,s_rx_errors,s_arp_reply?"YES":"NO");
  if(s_arp_reply) report_printf(REPORT_INDENT "Gateway MAC=%02X:%02X:%02X:%02X:%02X:%02X; RMII TX/RX exercised\r\n",
                               s_peer_mac[0],s_peer_mac[1],s_peer_mac[2],s_peer_mac[3],s_peer_mac[4],s_peer_mac[5]);
  bool gateway_ok=s_arp_reply && s_tx_count && !s_tx_errors && !s_rx_errors;
  if(!gateway_ok)
  {
    uint16_t bmcr=0U;
    if(HAL_ETH_MDIO_C22ReadData(&s_eth,CFG_ETH_PHY_ADDR,0U,&bmcr)==HAL_OK &&
       HAL_ETH_MDIO_C22WriteData(&s_eth,CFG_ETH_PHY_ADDR,0U,0x6100U)==HAL_OK)
    {
      s_loopback_phase=true;
      HAL_Delay(200U);
      uint32_t pending=0U;
      (void)HAL_ETH_ExecDataHandler(&s_eth,HAL_ETH_RX_CHANNEL_0|HAL_ETH_TX_CHANNEL_0,&pending);
      bool sent=HAL_ETH_RequestTx(&s_eth,HAL_ETH_TX_CHANNEL_0,&buffer,1U,&packet)==HAL_OK;
      start=HAL_GetTick();
      while(!s_phy_loopback && HAL_GetTick()-start<1000U)
      {
        (void)HAL_ETH_ExecDataHandler(&s_eth,HAL_ETH_RX_CHANNEL_0|HAL_ETH_TX_CHANNEL_0,&pending);
        HAL_Delay(1U);
      }
      bool restored=HAL_ETH_MDIO_C22WriteData(&s_eth,CFG_ETH_PHY_ADDR,0U,bmcr)==HAL_OK;
      s_loopback_phase=false;
      report_printf(REPORT_INDENT "Diagnostic PHY digital loopback: sent=%u identical RX=%u BMCR restored=%u; MACCR=%08lX\r\n",sent,s_phy_loopback,restored,ETH1->MACCR);
      if(!restored)gateway_ok=false;
      if(!s_phy_loopback)
      {
        hal_eth_mac_config_t saved, internal;
        HAL_ETH_MAC_GetConfig(&s_eth,&saved); internal=saved;
        internal.loopback_mode=HAL_ETH_MAC_LOOPBACK_ENABLE;
        bool configured=HAL_ETH_MAC_SetConfig(&s_eth,&internal)==HAL_OK;
        s_loopback_phase=true; s_phy_loopback=false;
        sent=configured && HAL_ETH_RequestTx(&s_eth,HAL_ETH_TX_CHANNEL_0,&buffer,1U,&packet)==HAL_OK;
        start=HAL_GetTick();
        while(!s_phy_loopback && HAL_GetTick()-start<1000U)
        {
          (void)HAL_ETH_ExecDataHandler(&s_eth,HAL_ETH_RX_CHANNEL_0|HAL_ETH_TX_CHANNEL_0,&pending);
          HAL_Delay(1U);
        }
        s_loopback_phase=false;
        restored=HAL_ETH_MAC_SetConfig(&s_eth,&saved)==HAL_OK;
        report_printf(REPORT_INDENT "Diagnostic MAC internal loopback: sent=%u identical RX=%u config restored=%u\r\n",sent,s_phy_loopback,restored);
      }
    }
  }
  (void)HAL_ETH_StopChannel(&s_eth,HAL_ETH_TX_CHANNEL_0);
  (void)HAL_ETH_StopChannel(&s_eth,HAL_ETH_RX_CHANNEL_0);
  return gateway_ok;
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
  LL_SBS_SetCompensationCellCodeSrc(LL_SBS_CCELL_VDDIO, 0U);
  LL_SBS_EnableVddIOCompensationCell();
  uint32_t compensation_start=HAL_GetTick();
  while(!LL_SBS_IsActiveFlag_RDY1() && HAL_GetTick()-compensation_start<10U) { }
  report_printf(REPORT_INDENT "VDD IO compensation ready=%lu\r\n",LL_SBS_IsActiveFlag_RDY1());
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

/* All transactions below remain on ETH1 AF10, including the pull-up experiment.
 * HAL_OK means completion, not a valid PHY response: always validate both IDs. */
static unsigned mdio_id_repeats(const char *label, uint32_t cr, hal_gpio_pull_t pull)
{
  if ((ETH1->MACMDIOAR & ETH_MACMDIOAR_MB) != 0U)
  {
    report_printf(REPORT_INDENT "%s: controller still busy, skipped\r\n", label);
    return 0U;
  }
  board_gpio_af(CFG_ETH_MDIO_PORT, CFG_ETH_MDIO_PIN, HAL_GPIO_AF_10,
                HAL_GPIO_OUTPUT_PUSHPULL, pull, HAL_GPIO_SPEED_FREQ_HIGH);
  STM32_MODIFY_REG(ETH1->MACMDIOAR, ETH_MACMDIOAR_CR, cr);
  HAL_Delay(1U);
  report_printf(REPORT_INDENT "%s: CR=%lu PA2_MODER=%lu AFR=%lu PUPDR=%lu\r\n",
                label, (ETH1->MACMDIOAR & ETH_MACMDIOAR_CR) >> ETH_MACMDIOAR_CR_Pos,
                (GPIOA->MODER >> 4) & 3U, (GPIOA->AFR[0] >> 8) & 15U, (GPIOA->PUPDR >> 4) & 3U);
  unsigned good = 0U;
  uint16_t first1 = 0U, first2 = 0U;
  for (unsigned i = 0U; i < 8U; i++)
  {
    uint16_t id1 = 0xFFFFU, id2 = 0xFFFFU;
    bool ok1 = mdio_read(CFG_ETH_PHY_ADDR, PHY_REG_ID1, &id1);
    bool ok2 = mdio_read(CFG_ETH_PHY_ADDR, PHY_REG_ID2, &id2);
    if (i == 0U) { first1 = id1; first2 = id2; }
    bool valid = ok1 && ok2 && phy_id_ok(id1, id2) && id1 == first1 && id2 == first2;
    good += valid ? 1U : 0U;
    report_printf(REPORT_INDENT "  %u/8 PHY%u HAL=%s/%s ID=%04X:%04X %s AR=%08lX\r\n",
                  i + 1U, CFG_ETH_PHY_ADDR, ok1 ? "OK" : "ERROR", ok2 ? "OK" : "ERROR",
                  id1, id2, valid ? "MATCH" : "INVALID", ETH1->MACMDIOAR);
    HAL_Delay(2U);
  }
  report_printf(REPORT_INDENT "%s: %u/8 stable expected IDs\r\n", label, good);
  return good;
}

static bool s_phy_ready;

test_status_t test_eth_phy(char *detail, size_t len)
{
  s_phy_ready = false;
  hal_eth_config_t cfg = { 0 };
  board_gpio_output(CFG_PHY_LINK_LED_PORT, CFG_PHY_LINK_LED_PIN, 0U);
  eth_clock_and_pins();
  board_reset_pulse(CFG_ETH_RST_PORT, CFG_ETH_RST_PIN, CFG_ETH_RST_ACTIVE_LEVEL, CFG_ETH_RST_PULSE_MS,
                    CFG_ETH_RST_RECOVERY_MS);
  report_printf(REPORT_INDENT "ETH1 native Clause 22 MDIO only; reset recovery %ums\r\n",
                CFG_ETH_RST_RECOVERY_MS);
  if (HAL_ETH_Init(&s_eth, HAL_ETH1) != HAL_OK)
  {
    fmt_snprintf(detail, len, "ETH1 HAL init failed");
    return TEST_FAIL;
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
  if (!mac_ok)
  {
    fmt_snprintf(detail, len, "MAC/RMII configuration failed, native MDIO not tested");
    (void)HAL_ETH_DeInit(&s_eth);
    return TEST_FAIL;
  }

  HAL_ETH_MDIO_SetOpAttributes(&s_eth, 0U); /* full preamble, no back-to-back */
  const uint32_t original_cr = ETH1->MACMDIOAR & ETH_MACMDIOAR_CR;
  report_printf(REPORT_INDENT "HCLK=%lu Hz, initial MDIOAR=%08lX; PHY address %u\r\n",
                HAL_RCC_GetHCLKFreq(), ETH1->MACMDIOAR, CFG_ETH_PHY_ADDR);
  unsigned baseline = mdio_id_repeats("Baseline HAL divider / no internal pull", original_cr, HAL_GPIO_PULL_NO);
  if (baseline != 8U)
  {
    /* Diagnostics must never turn a failing baseline into a PASS. */
    (void)mdio_id_repeats("Diagnostic /102 / no internal pull", 4U << ETH_MACMDIOAR_CR_Pos, HAL_GPIO_PULL_NO);
    (void)mdio_id_repeats("Diagnostic /324 / no internal pull", 7U << ETH_MACMDIOAR_CR_Pos, HAL_GPIO_PULL_NO);
    (void)mdio_id_repeats("Diagnostic HAL divider / internal pull-up", original_cr, HAL_GPIO_PULL_UP);
    (void)mdio_id_repeats("Diagnostic /324 / internal pull-up", 7U << ETH_MACMDIOAR_CR_Pos, HAL_GPIO_PULL_UP);
  }
  unsigned restored = mdio_id_repeats("Restored baseline", original_cr, HAL_GPIO_PULL_NO);
  if (baseline == 8U && restored == 8U)
  {
    static const uint8_t regs[] = { PHY_REG_BMCR, PHY_REG_BMSR, 0x17U, 0x1EU, 0x1FU };
    for (size_t i = 0U; i < sizeof(regs); i++)
    {
      uint16_t value = 0U;
      if (regs[i] == PHY_REG_BMSR) { (void)mdio_read(CFG_ETH_PHY_ADDR, regs[i], &value); }
      bool ok = mdio_read(CFG_ETH_PHY_ADDR, regs[i], &value);
      report_printf(REPORT_INDENT "Native PHY%u reg %02X=%04X HAL=%s",
                    CFG_ETH_PHY_ADDR, regs[i], value, ok ? "OK" : "ERROR");
      if (regs[i] == PHY_REG_BMSR && ok)
      {
        report_printf(" link=%s (cable not required)", value & PHY_BMSR_LINK ? "up" : "down");
      }
      report_printf("\r\n");
    }
  }
  s_phy_ready = baseline == 8U && restored == 8U;
  fmt_snprintf(detail, len, "Native MDIO %u/16 expected IDs; network tested separately", baseline + restored);
  if (!s_phy_ready || !CFG_ETH_REQUIRE_GATEWAY) (void)HAL_ETH_DeInit(&s_eth);
  return s_phy_ready ? TEST_PASS : TEST_FAIL;
}

test_status_t test_eth_network(char *detail, size_t len)
{
  if (!s_phy_ready) { fmt_snprintf(detail,len,"PHY setup failed"); return TEST_FAIL; }
  hal_eth_config_t cfg = {0};
  HAL_ETH_GetConfig(&s_eth, &cfg);
  uint16_t link_status = 0U;
  uint32_t link_start = HAL_GetTick();
  bool link = false;
  if (s_phy_ready)
  {
    do
    {
      (void)mdio_read(CFG_ETH_PHY_ADDR, PHY_REG_BMSR, &link_status);
      if (mdio_read(CFG_ETH_PHY_ADDR, PHY_REG_BMSR, &link_status)) link = (link_status & PHY_BMSR_LINK) != 0U;
      if (!link) HAL_Delay(100U);
    } while (!link && HAL_GetTick() - link_start < CFG_ETH_LINK_TIMEOUT_MS);
  }
  board_gpio_write(CFG_PHY_LINK_LED_PORT, CFG_PHY_LINK_LED_PIN, link ? CFG_PHY_LINK_LED_ACTIVE_LEVEL : 0U);
  report_printf(REPORT_INDENT "Cable link=%s BMSR=%04X PHY_LINK_LED PB1=%u\r\n", link ? "UP" : "DOWN", link_status, link ? 1U : 0U);
  bool gateway = link && eth_gateway_probe(cfg.mac_addr);
  fmt_snprintf(detail, len, "link=%s gateway ARP=%s; see loopback diagnostics", link?"UP":"DOWN",gateway?"OK":"FAIL");
  (void)HAL_ETH_DeInit(&s_eth);
  s_phy_ready = false;
  return gateway ? TEST_PASS : TEST_FAIL;
}
