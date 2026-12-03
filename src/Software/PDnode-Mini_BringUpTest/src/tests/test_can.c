/**
 * @file    test_can.c
 * @brief   TCAN1044A reachability via FDCAN1.
 *
 * The transceiver has no register interface, so it is tested electrically:
 *  1. RXD idles recessive (high) -> transceiver powered and driving RXD.
 *  2. One classic frame is sent with auto-retransmission off. The controller monitors
 *     its own bits through TXD -> transceiver -> RXD:
 *       - frame acknowledged         -> PASS (another node on the bus)
 *       - ACK error only             -> PASS (loop OK, simply no other node)
 *       - bit/stuff/form/CRC error   -> FAIL (TX or RX path broken)
 *       - controller never on bus    -> FAIL (RXD stuck dominant)
 */
#include "tests.h"

#include "CONFIG.h"
#include "board.h"
#include "stm32_hal.h"

#define CAN_MAX_TQ_PER_BIT   (1U + 256U + 128U)
#define CAN_MAX_PRESCALER    512U

static hal_fdcan_handle_t s_fdcan;

static const char *lec_name(hal_fdcan_protocol_error_code_t lec)
{
  switch (lec)
  {
    case HAL_FDCAN_PROTOCOL_ERROR_NONE:  return "none";
    case HAL_FDCAN_PROTOCOL_ERROR_STUFF: return "stuff";
    case HAL_FDCAN_PROTOCOL_ERROR_FORM:  return "form";
    case HAL_FDCAN_PROTOCOL_ERROR_ACK:   return "ack";
    case HAL_FDCAN_PROTOCOL_ERROR_BIT1:  return "bit1";
    case HAL_FDCAN_PROTOCOL_ERROR_BIT0:  return "bit0";
    case HAL_FDCAN_PROTOCOL_ERROR_CRC:   return "crc";
    default:                             return "-";
  }
}

static bool can_bit_timing(uint32_t clk_hz, hal_fdcan_nominal_bit_timing_t *bt)
{
  for (uint32_t presc = 1U; presc <= CAN_MAX_PRESCALER; presc++)
  {
    uint32_t div = presc * CFG_CAN_BITRATE_BPS;
    if ((clk_hz % div) != 0U)
    {
      continue;
    }
    uint32_t tq = clk_hz / div;
    if ((tq < 8U) || (tq > CAN_MAX_TQ_PER_BIT))
    {
      continue;
    }
    uint32_t seg1 = ((tq * CFG_CAN_SAMPLE_POINT_PCT) / 100U) - 1U;
    uint32_t seg2 = tq - 1U - seg1;
    if ((seg1 > 256U) || (seg2 > 128U) || (seg2 == 0U))
    {
      continue;
    }
    bt->nominal_prescaler  = presc;
    bt->nominal_time_seg1  = seg1;
    bt->nominal_time_seg2  = seg2;
    bt->nominal_jump_width = seg2;
    return true;
  }
  return false;
}

static bool fdcan_setup(void)
{
  hal_fdcan_config_t               cfg = { 0 };
  hal_fdcan_global_filter_config_t gf;

  HAL_RCC_FDCAN_EnableClock();
  if (HAL_FDCAN_Init(&s_fdcan, HAL_FDCAN1) != HAL_OK)
  {
    return false;
  }
  if (HAL_RCC_FDCAN_SetKernelClkSource(HAL_RCC_FDCAN_CLK_SRC_PCLK1) != HAL_OK)
  {
    return false;
  }
  if (!can_bit_timing(HAL_RCC_GetPCLK1Freq(), &cfg.nominal_bit_timing))
  {
    return false;
  }

  cfg.frame_format        = HAL_FDCAN_FRAME_FORMAT_CLASSIC_CAN;
  cfg.mode                = HAL_FDCAN_MODE_NORMAL;
  cfg.auto_retransmission = HAL_FDCAN_AUTO_RETRANSMISSION_DISABLE;
  cfg.transmit_pause      = HAL_FDCAN_TRANSMIT_PAUSE_DISABLE;
  cfg.protocol_exception  = HAL_FDCAN_PROTOCOL_EXCEPTION_ENABLE;
  cfg.std_filters_nbr     = 0U;
  cfg.ext_filters_nbr     = 0U;
  cfg.tx_fifo_queue_mode  = HAL_FDCAN_TX_MODE_FIFO;
  if ((HAL_FDCAN_SetConfig(&s_fdcan, &cfg) != HAL_OK) ||
      (HAL_FDCAN_SetClockDivider(&s_fdcan, HAL_FDCAN_CLOCK_DIV_1) != HAL_OK))
  {
    return false;
  }

  gf.acceptance_non_matching_std = HAL_FDCAN_NO_MATCH_TO_RX_FIFO_0;
  gf.acceptance_non_matching_ext = HAL_FDCAN_NO_MATCH_TO_RX_FIFO_0;
  gf.acceptance_remote_std       = HAL_FDCAN_REMOTE_REJECT;
  gf.acceptance_remote_ext       = HAL_FDCAN_REMOTE_REJECT;
  if (HAL_FDCAN_SetGlobalFilter(&s_fdcan, &gf) != HAL_OK)
  {
    return false;
  }

  board_gpio_af(CFG_CAN_RX_PORT, CFG_CAN_RX_PIN, CFG_CAN_AF, HAL_GPIO_OUTPUT_PUSHPULL, HAL_GPIO_PULL_NO,
                HAL_GPIO_SPEED_FREQ_LOW);
  board_gpio_af(CFG_CAN_TX_PORT, CFG_CAN_TX_PIN, CFG_CAN_AF, HAL_GPIO_OUTPUT_PUSHPULL, HAL_GPIO_PULL_NO,
                HAL_GPIO_SPEED_FREQ_LOW);
  return true;
}

test_status_t test_can(char *detail, size_t len)
{
  static const uint8_t payload[8] = { 'P', 'D', 'N', 'M', 'T', 'E', 'S', 'T' };
  hal_fdcan_tx_header_t hdr;
  hal_fdcan_protocol_status_t ps;
  hal_fdcan_error_counters_t  ec = { 0 };
  hal_fdcan_protocol_error_code_t lec = HAL_FDCAN_PROTOCOL_ERROR_NO_CHANGE;
  bool     acked  = false;
  bool     on_bus = false;
  uint32_t high   = 0U;
  test_status_t result;

  /* Step 1: TXD recessive, sample RXD */
  board_gpio_output(CFG_CAN_TX_PORT, CFG_CAN_TX_PIN, 1U);
  board_gpio_input(CFG_CAN_RX_PORT, CFG_CAN_RX_PIN, HAL_GPIO_PULL_NO);
  HAL_Delay(1);
  for (uint32_t i = 0; i < CFG_CAN_IDLE_SAMPLES; i++)
  {
    high += (HAL_GPIO_ReadPin(CFG_CAN_RX_PORT, CFG_CAN_RX_PIN) == HAL_GPIO_PIN_SET) ? 1U : 0U;
    for (volatile uint32_t d = 0; d < 200U; d++)
    {
    }
  }
  if (high != CFG_CAN_IDLE_SAMPLES)
  {
    fmt_snprintf(detail, len, "RXD not recessive at idle (%lu/%u samples high): transceiver unpowered?", high,
                 CFG_CAN_IDLE_SAMPLES);
    return TEST_FAIL;
  }

  /* Step 2: one-shot frame */
  if (!fdcan_setup())
  {
    fmt_snprintf(detail, len, "FDCAN1 init failed (bit timing %lu bps?)", CFG_CAN_BITRATE_BPS);
    HAL_FDCAN_DeInit(&s_fdcan);
    board_gpio_output(CFG_CAN_TX_PORT, CFG_CAN_TX_PIN, 1U);
    return TEST_FAIL;
  }

  hdr.d64                     = 0U;
  hdr.b.identifier            = (uint32_t)CFG_CAN_TEST_STD_ID << 18;
  hdr.b.identifier_type       = HAL_FDCAN_ID_STANDARD;
  hdr.b.frame_type            = HAL_FDCAN_FRAME_DATA;
  hdr.b.data_length           = HAL_FDCAN_DATA_LEN_CAN_FDCAN_8_BYTE;
  hdr.b.error_state_indicator = HAL_FDCAN_ERROR_STATE_IND_ACTIVE;
  hdr.b.bit_rate_switch       = HAL_FDCAN_BIT_RATE_SWITCH_OFF;
  hdr.b.frame_format          = HAL_FDCAN_HEADER_FRAME_FORMAT_CAN;
  hdr.b.event_fifo_control    = HAL_FDCAN_TX_EVENTS_FIFO_DISCARD;

  if ((HAL_FDCAN_Start(&s_fdcan) != HAL_OK) ||
      (HAL_FDCAN_ReqTransmitMsgFromFIFOQ(&s_fdcan, &hdr, payload) != HAL_OK))
  {
    fmt_snprintf(detail, len, "FDCAN1 start/transmit request failed");
    HAL_FDCAN_DeInit(&s_fdcan);
    board_gpio_output(CFG_CAN_TX_PORT, CFG_CAN_TX_PIN, 1U);
    return TEST_FAIL;
  }

  uint32_t start = HAL_GetTick();
  while ((HAL_GetTick() - start) < CFG_CAN_TX_TIMEOUT_MS)
  {
    if ((FDCAN1->TXBTO & FDCAN_TXBTO_TO) != 0U)
    {
      acked = true;
      break;
    }
    if (HAL_FDCAN_GetProtocolStatus(&s_fdcan, &ps) == HAL_OK)
    {
      if (ps.activity != HAL_FDCAN_COM_STATE_SYNC)
      {
        on_bus = true;
      }
      if ((ps.last_error_code != HAL_FDCAN_PROTOCOL_ERROR_NO_CHANGE) &&
          (ps.last_error_code != HAL_FDCAN_PROTOCOL_ERROR_NONE))
      {
        lec = ps.last_error_code;
        break;
      }
    }
  }
  (void)HAL_FDCAN_GetErrorCounters(&s_fdcan, &ec);
  (void)HAL_FDCAN_ReqAbortOfTxBuffer(&s_fdcan, FDCAN_TXBTO_TO);
  (void)HAL_FDCAN_Stop(&s_fdcan);
  HAL_FDCAN_DeInit(&s_fdcan);
  board_gpio_output(CFG_CAN_TX_PORT, CFG_CAN_TX_PIN, 1U);
  board_gpio_input(CFG_CAN_RX_PORT, CFG_CAN_RX_PIN, HAL_GPIO_PULL_NO);
  if (acked)
  {
    fmt_snprintf(detail, len, "RXD idle OK, frame 0x%03X ACKed by another node", CFG_CAN_TEST_STD_ID);
    result = TEST_PASS;
  }
  else if (lec == HAL_FDCAN_PROTOCOL_ERROR_ACK)
  {
    fmt_snprintf(detail, len, "RXD idle OK, TX->RX loop OK (ACK error: no other node on bus)");
    result = TEST_PASS;
  }
  else if (lec != HAL_FDCAN_PROTOCOL_ERROR_NO_CHANGE)
  {
    fmt_snprintf(detail, len, "bus error LEC=%s TEC=%lu: TXD/RXD path or CANH/CANL fault", lec_name(lec),
                 ec.tx_error_cnt);
    result = TEST_FAIL;
  }
  else
  {
    fmt_snprintf(detail, len, "no bus activity in %ums (%s)", CFG_CAN_TX_TIMEOUT_MS,
                 on_bus ? "frame not sent" : "controller never synchronised");
    result = TEST_FAIL;
  }

  report_printf(REPORT_INDENT "%lu bps, TEC=%lu REC=%lu\r\n", CFG_CAN_BITRATE_BPS, ec.tx_error_cnt,
                ec.rx_error_cnt);
  return result;
}
