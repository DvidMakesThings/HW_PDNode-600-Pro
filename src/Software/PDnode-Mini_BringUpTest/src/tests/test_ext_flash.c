/**
 * @file    test_ext_flash.c
 * @brief   W25Q128JV reachability over XSPI1 (single-SPI, indirect mode): JEDEC ID, status, unique ID.
 */
#include "tests.h"

#include <string.h>

#include "CONFIG.h"
#include "board.h"
#include "stm32_hal.h"

#define W25Q_CMD_ENABLE_RESET   0x66U
#define W25Q_CMD_RESET          0x99U
#define W25Q_CMD_RELEASE_PD     0xABU
#define W25Q_CMD_JEDEC_ID       0x9FU
#define W25Q_CMD_READ_SR1       0x05U
#define W25Q_CMD_READ_SR2       0x35U
#define W25Q_CMD_UNIQUE_ID      0x4BU

static hal_xspi_handle_t s_xspi;

static bool xspi_setup(void)
{
  static const board_af_pin_t pins[] = CFG_XSPI_PINS;
  hal_xspi_config_t           cfg;

  HAL_RCC_XSPI1_EnableClock();
  if (HAL_RCC_XSPI1_SetKernelClkSource(HAL_RCC_XSPI1_CLK_SRC_HCLK) != HAL_OK)
  {
    return false;
  }
  if (HAL_XSPI_Init(&s_xspi, HAL_XSPI1) != HAL_OK)
  {
    return false;
  }

  cfg.memory.mode                  = HAL_XSPI_MEMORY_SINGLE;
  cfg.memory.type                  = HAL_XSPI_MEMORY_TYPE_MICRON;
  cfg.memory.size_bit              = HAL_XSPI_MEMORY_SIZE_128MBIT;
  cfg.memory.wrap_size_byte        = HAL_XSPI_WRAP_NOT_SUPPORTED;
  cfg.memory.cs_boundary           = HAL_XSPI_CS_BOUNDARY_NONE;
  cfg.timing.clk_prescaler         = CFG_XSPI_CLK_PRESCALER;
  cfg.timing.shift                 = HAL_XSPI_SAMPLE_SHIFT_NONE;
  cfg.timing.hold                  = HAL_XSPI_DELAY_HOLD_NONE;
  cfg.timing.cs_high_time_cycle    = 2U;
  cfg.timing.cs_refresh_time_cycle = 0U;
  cfg.timing.dlyb_state            = HAL_XSPI_DLYB_BYPASS;
  if (HAL_XSPI_SetConfig(&s_xspi, &cfg) != HAL_OK)
  {
    return false;
  }
  if ((HAL_XSPI_SetFifoThreshold(&s_xspi, 4U) != HAL_OK) ||
      (HAL_XSPI_SetMemorySelection(&s_xspi, HAL_XSPI_MEMORY_SELECTION_NCS1) != HAL_OK))
  {
    return false;
  }

  for (size_t i = 0; i < (sizeof(pins) / sizeof(pins[0])); i++)
  {
    board_gpio_af(pins[i].port, pins[i].pin, pins[i].af, HAL_GPIO_OUTPUT_PUSHPULL, pins[i].pull,
                  HAL_GPIO_SPEED_FREQ_HIGH);
  }
  return true;
}

/* Single-line command; optional 24-bit address + dummy cycles; optional read of @p rx_len bytes. */
static hal_status_t xspi_cmd(uint8_t instr, bool with_addr, uint32_t addr, uint32_t dummy, uint8_t *rx,
                             uint32_t rx_len)
{
  hal_xspi_regular_cmd_t cmd;
  hal_status_t           st;

  memset(&cmd, 0, sizeof(cmd));
  cmd.operation_type                  = HAL_XSPI_OPERATION_COMMON_CFG;
  cmd.io_select                       = HAL_XSPI_IO_3_0;
  cmd.instruction                     = instr;
  cmd.instruction_mode                = HAL_XSPI_INSTRUCTION_1LINE;
  cmd.instruction_width               = HAL_XSPI_INSTRUCTION_8BIT;
  cmd.instruction_dtr_mode_status     = HAL_XSPI_INSTRUCTION_DTR_DISABLED;
  cmd.addr                            = addr;
  cmd.addr_mode                       = with_addr ? HAL_XSPI_ADDR_1LINE : HAL_XSPI_ADDR_NONE;
  cmd.addr_width                      = HAL_XSPI_ADDR_24BIT;
  cmd.addr_dtr_mode_status            = HAL_XSPI_ADDR_DTR_DISABLED;
  cmd.alternate_bytes_mode            = HAL_XSPI_ALTERNATE_BYTES_NONE;
  cmd.alternate_bytes_width           = HAL_XSPI_ALTERNATE_BYTES_8BIT;
  cmd.alternate_bytes_dtr_mode_status = HAL_XSPI_ALTERNATE_BYTES_DTR_DISABLED;
  cmd.data_mode                       = (rx_len > 0U) ? HAL_XSPI_REGULAR_DATA_1LINE : HAL_XSPI_REGULAR_DATA_NONE;
  if (instr == 0x6BU) cmd.data_mode = HAL_XSPI_REGULAR_DATA_4LINES;
  cmd.data_dtr_mode_status            = HAL_XSPI_DATA_DTR_DISABLED;
  cmd.dummy_cycle                     = dummy;
  cmd.dqs_mode_status                 = HAL_XSPI_DQS_DISABLED;
  cmd.size_byte                       = rx_len;

  st = HAL_XSPI_SendRegularCmd(&s_xspi, &cmd, CFG_XSPI_TIMEOUT_MS);
  if ((st == HAL_OK) && (rx_len > 0U))
  {
    st = HAL_XSPI_Receive(&s_xspi, rx, CFG_XSPI_TIMEOUT_MS);
  }
  return st;
}

test_status_t test_ext_flash(char *detail, size_t len)
{
  uint8_t       jedec[3] = { 0 };
  uint8_t       sr1      = 0U;
  uint8_t       sr2      = 0U;
  uint8_t       uid[8]   = { 0 };
  test_status_t result   = TEST_FAIL;

  if (!xspi_setup())
  {
    fmt_snprintf(detail, len, "XSPI1 init failed");
    HAL_XSPI_DeInit(&s_xspi);
    return TEST_FAIL;
  }

  /* Bring the flash to a known state: software reset, then leave deep power-down. */
  (void)xspi_cmd(W25Q_CMD_ENABLE_RESET, false, 0U, 0U, NULL, 0U);
  (void)xspi_cmd(W25Q_CMD_RESET, false, 0U, 0U, NULL, 0U);
  HAL_Delay(1);
  (void)xspi_cmd(W25Q_CMD_RELEASE_PD, false, 0U, 0U, NULL, 0U);
  HAL_Delay(1);

  if (xspi_cmd(W25Q_CMD_JEDEC_ID, false, 0U, 0U, jedec, sizeof(jedec)) != HAL_OK)
  {
    fmt_snprintf(detail, len, "XSPI transfer error (JEDEC ID)");
  }
  else
  {
    (void)xspi_cmd(W25Q_CMD_READ_SR1, false, 0U, 0U, &sr1, 1U);
    (void)xspi_cmd(W25Q_CMD_READ_SR2, false, 0U, 0U, &sr2, 1U);
    /* Unique ID: instruction + 4 dummy bytes (24-bit dummy address + 8 dummy clocks) + 8 data bytes */
    (void)xspi_cmd(W25Q_CMD_UNIQUE_ID, true, 0U, 8U, uid, sizeof(uid));

    bool match = (jedec[0] == CFG_FLASH_JEDEC_MANUF_ID) && (jedec[1] == CFG_FLASH_JEDEC_MEM_TYPE) &&
                 (jedec[2] == CFG_FLASH_JEDEC_CAPACITY);
    bool stuck = ((jedec[0] == 0xFFU) && (jedec[1] == 0xFFU) && (jedec[2] == 0xFFU)) ||
                 ((jedec[0] == 0x00U) && (jedec[1] == 0x00U) && (jedec[2] == 0x00U));

    fmt_snprintf(detail, len, "JEDEC=%02X %02X %02X%s SR1=0x%02X SR2=0x%02X", jedec[0], jedec[1], jedec[2],
                 match ? " (W25Q128JV)" : (stuck ? " (no response: IO1/CS/CLK?)" : " (unexpected)"), sr1, sr2);
    if (match)
    {
      report_printf(REPORT_INDENT "Unique ID=%02X%02X%02X%02X%02X%02X%02X%02X\r\n", uid[0], uid[1], uid[2], uid[3],
                    uid[4], uid[5], uid[6], uid[7]);
      result = TEST_PASS;
      if ((sr2 & 2U) != 0U)
      {
        static const uint32_t offsets[] = {0U, 0x1000U, 0x800000U, 0xFFFF00U};
        uint8_t single[256], quad[256];
        unsigned varied = 0U;
        for (unsigned k = 0; k < sizeof(offsets)/sizeof(offsets[0]); k++)
        {
          bool ok = xspi_cmd(0x03U, true, offsets[k], 0U, single, sizeof(single)) == HAL_OK &&
                    xspi_cmd(0x6BU, true, offsets[k], 8U, quad, sizeof(quad)) == HAL_OK &&
                    memcmp(single, quad, sizeof(single)) == 0;
          if (!ok) result = TEST_FAIL;
          if (ok) for (unsigned j = 0; j < sizeof(single); j++) if (single[j] != 0xFFU) varied++;
          report_printf(REPORT_INDENT "XSPI single/quad read @%06lX 256B: %s\r\n", offsets[k], ok ? "MATCH" : "FAIL");
        }
        report_printf(REPORT_INDENT "Read-only quad comparison: non-FF bytes=%u; %s\r\n", varied,
                      varied ? "no write/erase performed" : "blank data limits IO2/IO3 stuck-high detection");
      }
      else
      {
        report_printf(REPORT_INDENT "Quad read NOT TESTED: QE=0; flash status not modified\r\n");
      }
    }
  }

  HAL_XSPI_DeInit(&s_xspi);
  return result;
}
