/**
 * @file    test_i2c_devices.c
 * @brief   I2C reachability: AT24C256C, MCP23017, TCA9548A (+ USB-PD controller on channel 0), PAC1720.
 */
#include "tests.h"

#include "CONFIG.h"
#include "board.h"
#include "i2c_bus.h"

#define MCP23017_REG_IODIRA  0x00U
#define MCP23017_REG_IODIRB  0x01U
#define MCP23017_REG_IOCON   0x0AU

static bool s_tca_ok;

static bool bus_up(i2c_bus_id_t bus, char *detail, size_t len)
{
  i2c_idle_levels_t lv = i2c_bus_idle_levels(bus);

  if (!lv.scl_high || !lv.sda_high)
  {
    fmt_snprintf(detail, len, "%s bus stuck low: SCL=%u SDA=%u (pull-ups/short?)", i2c_bus_name(bus),
                 lv.scl_high ? 1U : 0U, lv.sda_high ? 1U : 0U);
    return false;
  }
  if (!i2c_bus_init(bus))
  {
    fmt_snprintf(detail, len, "%s init failed", i2c_bus_name(bus));
    return false;
  }
  return true;
}

static void scan_bus(i2c_bus_id_t bus)
{
  uint32_t found = 0U;

  report_printf(REPORT_INDENT "%s scan:", i2c_bus_name(bus));
  for (uint8_t a = 0x08U; a < 0x78U; a++)
  {
    if (i2c_probe(bus, a) == HAL_OK)
    {
      report_printf(" 0x%02X", a);
      found++;
    }
  }
  report_printf("%s\r\n", (found == 0U) ? " no devices" : "");
}

/* Probe each branch separately. Devices before the mux remain visible on every
 * branch; '+' means an ACK absent from the all-channels-off baseline. A shared
 * address cannot reveal whether another device exists behind the mux. */
static bool scan_mux_channels(void)
{
  bool upstream[128] = { false };
  bool ok = true;
  uint8_t ctrl = 0xFFU;

  if ((i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, 0U) != HAL_OK) ||
      (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &ctrl) != HAL_OK) || ctrl != 0U)
  {
    report_printf(REPORT_INDENT "MUX scan: cannot establish channels-off baseline\r\n");
    return false;
  }
  report_printf(REPORT_INDENT "MUX off:");
  for (uint8_t a = 0x08U; a < 0x78U; a++)
  {
    upstream[a] = (i2c_probe(I2C_BUS_LOCAL, a) == HAL_OK);
    if (upstream[a])
    {
      report_printf(" 0x%02X", a);
    }
  }
  report_printf("\r\n" REPORT_INDENT "Scan 0x08..0x77; '+' = new ACK behind selected channel\r\n");
  for (uint8_t ch = 0U; ch < 8U; ch++)
  {
    uint8_t mask = (uint8_t)(1U << ch);
    bool selected = (i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, mask) == HAL_OK) &&
                    (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &ctrl) == HAL_OK) && (ctrl == mask);
    if (!selected)
    {
      report_printf(REPORT_INDENT "MUX ch%u: selection/readback failed\r\n", ch);
      ok = false;
    }
    else
    {
      uint32_t count = 0U;
      uint32_t added = 0U;
      report_printf(REPORT_INDENT "MUX ch%u CTRL=0x%02X:", ch, ctrl);
      for (uint8_t a = 0x08U; a < 0x78U; a++)
      {
        /* Stop a stuck branch early; release it with the independent reset pin. */
        if ((HAL_GPIO_ReadPin(CFG_I2C1_SCL_PORT, CFG_I2C1_SCL_PIN) == HAL_GPIO_PIN_RESET) ||
            (HAL_GPIO_ReadPin(CFG_I2C1_SDA_PORT, CFG_I2C1_SDA_PIN) == HAL_GPIO_PIN_RESET))
        {
          report_printf(" BUS STUCK LOW at 0x%02X", a);
          ok = false;
          break;
        }
        if (i2c_probe(I2C_BUS_LOCAL, a) == HAL_OK)
        {
          count++;
          added += upstream[a] ? 0U : 1U;
          report_printf(" 0x%02X%s", a, upstream[a] ? "" : "+");
        }
      }
      report_printf(" (%lu ACK, %lu new)\r\n", count, added);
    }
    if (i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, 0U) != HAL_OK)
    {
      board_reset_pulse(CFG_TCA9548A_RST_PORT, CFG_TCA9548A_RST_PIN,
                        CFG_TCA9548A_RST_ACTIVE_LEVEL, CFG_RESET_PULSE_MS, CFG_RESET_RECOVERY_MS);
      i2c_bus_deinit(I2C_BUS_LOCAL);
      if (!i2c_bus_init(I2C_BUS_LOCAL))
      {
        report_printf(REPORT_INDENT "MUX scan: I2C recovery failed\r\n");
        return false;
      }
      ok = false;
    }
  }
  bool off = (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &ctrl) == HAL_OK) && (ctrl == 0U);
  report_printf(REPORT_INDENT "MUX restored all channels off: %s\r\n", off ? "OK" : "FAIL");
  return ok && off;
}

/* Hold the device in reset (must NACK), release it (must ACK). */
static bool reset_line_check(hal_gpio_t port, uint32_t pin, uint32_t active, uint8_t addr7, bool *nack_in_reset)
{
  board_gpio_write(port, pin, active);
  HAL_Delay(CFG_RESET_PULSE_MS);
  *nack_in_reset = (i2c_probe(I2C_BUS_LOCAL, addr7) != HAL_OK);
  board_gpio_write(port, pin, active ^ 1U);
  HAL_Delay(CFG_RESET_RECOVERY_MS);
  return i2c_probe(I2C_BUS_LOCAL, addr7) == HAL_OK;
}

test_status_t test_eeprom(char *detail, size_t len)
{
  uint8_t buf[CFG_EEPROM_TEST_READ_LEN];

  if (!bus_up(I2C_BUS_LOCAL, detail, len))
  {
    return TEST_FAIL;
  }
  if (i2c_probe(I2C_BUS_LOCAL, CFG_EEPROM_I2C_ADDR) != HAL_OK)
  {
    fmt_snprintf(detail, len, "no ACK at 0x%02X", CFG_EEPROM_I2C_ADDR);
    return TEST_FAIL;
  }
  if (i2c_read_mem16(I2C_BUS_LOCAL, CFG_EEPROM_I2C_ADDR, CFG_EEPROM_TEST_MEM_ADDR, buf, sizeof(buf)) != HAL_OK)
  {
    fmt_snprintf(detail, len, "ACK at 0x%02X but random read failed", CFG_EEPROM_I2C_ADDR);
    return TEST_FAIL;
  }

  fmt_snprintf(detail, len, "ACK at 0x%02X, read %u B @0x%04X OK", CFG_EEPROM_I2C_ADDR, (unsigned)sizeof(buf),
               CFG_EEPROM_TEST_MEM_ADDR);
  report_printf(REPORT_INDENT "data:");
  for (size_t i = 0; i < sizeof(buf); i++)
  {
    report_printf(" %02X", buf[i]);
  }
  report_printf("\r\n");
  return TEST_PASS;
}

test_status_t test_mcp23017(char *detail, size_t len)
{
  uint8_t iodir[2] = { 0 };
  uint8_t iocon    = 0xFFU;
  bool    nack_in_reset;

  if (!bus_up(I2C_BUS_LOCAL, detail, len))
  {
    return TEST_FAIL;
  }
  if (!reset_line_check(CFG_MCP23017_RST_PORT, CFG_MCP23017_RST_PIN, CFG_MCP23017_RST_ACTIVE_LEVEL,
                        CFG_MCP23017_I2C_ADDR, &nack_in_reset))
  {
    fmt_snprintf(detail, len, "no ACK at 0x%02X after reset release", CFG_MCP23017_I2C_ADDR);
    return TEST_FAIL;
  }
  if ((i2c_read_reg8(I2C_BUS_LOCAL, CFG_MCP23017_I2C_ADDR, MCP23017_REG_IODIRA, iodir, 2U) != HAL_OK) ||
      (i2c_read_reg8(I2C_BUS_LOCAL, CFG_MCP23017_I2C_ADDR, MCP23017_REG_IOCON, &iocon, 1U) != HAL_OK))
  {
    fmt_snprintf(detail, len, "ACK at 0x%02X but register read failed", CFG_MCP23017_I2C_ADDR);
    return TEST_FAIL;
  }

  bool defaults = (iodir[0] == 0xFFU) && (iodir[1] == 0xFFU) && (iocon == 0x00U);
  fmt_snprintf(detail, len, "ACK at 0x%02X, IODIRA=0x%02X IODIRB=0x%02X IOCON=0x%02X, MCP_RESET %s",
               CFG_MCP23017_I2C_ADDR, iodir[0], iodir[1], iocon, nack_in_reset ? "OK" : "NO EFFECT");
  return (defaults && nack_in_reset) ? TEST_PASS : TEST_FAIL;
}

test_status_t test_tca9548a(char *detail, size_t len)
{
  uint8_t ctrl_reset = 0xFFU;
  uint8_t ctrl_set   = 0U;
  uint8_t ctrl_clr   = 0xFFU;
  bool    nack_in_reset;
  uint8_t pattern    = (uint8_t)(1U << CFG_PD_TCA_CHANNEL);

  s_tca_ok = false;
  if (!bus_up(I2C_BUS_LOCAL, detail, len))
  {
    return TEST_FAIL;
  }
  if (!reset_line_check(CFG_TCA9548A_RST_PORT, CFG_TCA9548A_RST_PIN, CFG_TCA9548A_RST_ACTIVE_LEVEL,
                        CFG_TCA9548A_I2C_ADDR, &nack_in_reset))
  {
    fmt_snprintf(detail, len, "no ACK at 0x%02X after reset release", CFG_TCA9548A_I2C_ADDR);
    return TEST_FAIL;
  }

  bool io_ok = (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &ctrl_reset) == HAL_OK) &&
               (i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, pattern) == HAL_OK) &&
               (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &ctrl_set) == HAL_OK) &&
               (i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, 0x00U) == HAL_OK) &&
               (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &ctrl_clr) == HAL_OK);
  if (!io_ok)
  {
    fmt_snprintf(detail, len, "ACK at 0x%02X but control register access failed", CFG_TCA9548A_I2C_ADDR);
    return TEST_FAIL;
  }

  bool regs_ok = (ctrl_reset == 0x00U) && (ctrl_set == pattern) && (ctrl_clr == 0x00U);
  fmt_snprintf(detail, len, "ACK at 0x%02X, CTRL rst=0x%02X wr/rd=0x%02X clr=0x%02X, TCA_RST %s",
               CFG_TCA9548A_I2C_ADDR, ctrl_reset, ctrl_set, ctrl_clr, nack_in_reset ? "OK" : "NO EFFECT");
  s_tca_ok = regs_ok;
#if CFG_TCA9548A_SCAN_ALL_CHANNELS
  if (regs_ok && !scan_mux_channels())
  {
    s_tca_ok = false;
    fmt_snprintf(detail, len, "control/reset tested, but full channel scan or restore failed");
    return TEST_FAIL;
  }
#endif
  return (regs_ok && nack_in_reset) ? TEST_PASS : TEST_FAIL;
}

test_status_t test_pd_ctrl(char *detail, size_t len)
{
  uint8_t       mfr = 0U;
  uint8_t       dev = 0U;
  uint8_t       reg0 = 0U;
  uint8_t       mux_ctrl = 0U;
  test_status_t result = TEST_FAIL;

  if (!s_tca_ok)
  {
    fmt_snprintf(detail, len, "skipped: TCA9548A not working");
    return TEST_SKIP;
  }
  if (!bus_up(I2C_BUS_LOCAL, detail, len))
  {
    return TEST_FAIL;
  }

  /* With every mux channel off the PD controller must not be visible on the main bus. */
  if ((i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, 0x00U) != HAL_OK) ||
      (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &mux_ctrl) != HAL_OK) || (mux_ctrl != 0U))
  {
    fmt_snprintf(detail, len, "cannot confirm all TCA9548A channels off");
    return TEST_FAIL;
  }
  bool visible_unmuxed = (i2c_probe(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR) == HAL_OK);

  if ((i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, (uint8_t)(1U << CFG_PD_TCA_CHANNEL)) != HAL_OK) ||
      (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &mux_ctrl) != HAL_OK) ||
      (mux_ctrl != (uint8_t)(1U << CFG_PD_TCA_CHANNEL)))
  {
    (void)i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, 0x00U);
    fmt_snprintf(detail, len, "cannot select TCA9548A channel %u", CFG_PD_TCA_CHANNEL);
    return TEST_FAIL;
  }
  report_printf(REPORT_INDENT "TCA ch%u selected, CTRL=0x%02X verified\r\n", CFG_PD_TCA_CHANNEL, mux_ctrl);

  if (i2c_probe(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR) != HAL_OK)
  {
    fmt_snprintf(detail, len, "no ACK at 0x%02X on TCA ch%u (needs +24V VIN, EN high)", CFG_PD_I2C_ADDR,
                 CFG_PD_TCA_CHANNEL);
    report_printf(REPORT_INDENT "Visible addresses with TCA ch%u enabled (includes upstream devices):\r\n",
                  CFG_PD_TCA_CHANNEL);
    scan_bus(I2C_BUS_LOCAL);
  }
  else if (i2c_read_reg8(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR, 0x00U, &reg0, 1U) != HAL_OK)
  {
    fmt_snprintf(detail, len, "ACK at 0x%02X but register read failed", CFG_PD_I2C_ADDR);
  }
  else
  {
    bool is_mpq = (i2c_read_reg8(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR, CFG_MPQ4242_REG_MFR_ID, &mfr, 1U) == HAL_OK) &&
                  (i2c_read_reg8(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR, CFG_MPQ4242_REG_DEV_ID, &dev, 1U) == HAL_OK) &&
                  (mfr == CFG_MPQ4242_MFR_ID) && (dev == CFG_MPQ4242_DEV_ID);
    if (is_mpq)
    {
      fmt_snprintf(detail, len, "ch%u ACK at 0x%02X: MPQ4242 (MFR_ID=0x%02X DEV_ID=0x%02X)", CFG_PD_TCA_CHANNEL,
                   CFG_PD_I2C_ADDR, mfr, dev);
    }
    else
    {
      fmt_snprintf(detail, len, "ch%u ACK at 0x%02X: SC87580Q (no MPQ4242 ID), REG00=0x%02X", CFG_PD_TCA_CHANNEL,
                   CFG_PD_I2C_ADDR, reg0);
    }
    result = TEST_PASS;
  }

  (void)i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, 0x00U);

  if (visible_unmuxed)
  {
    report_printf(REPORT_INDENT "WARNING: 0x%02X also ACKs with all mux channels off\r\n", CFG_PD_I2C_ADDR);
    result = TEST_FAIL;
  }
  return result;
}

test_status_t test_pac1720(char *detail, size_t len)
{
  uint8_t pid = 0U;
  uint8_t mid = 0U;
  uint8_t rev = 0U;

  if (!bus_up(I2C_BUS_SMBUS, detail, len))
  {
    return TEST_FAIL;
  }
  if (i2c_probe(I2C_BUS_SMBUS, CFG_PAC1720_I2C_ADDR) != HAL_OK)
  {
    fmt_snprintf(detail, len, "no ACK at 0x%02X", CFG_PAC1720_I2C_ADDR);
    scan_bus(I2C_BUS_SMBUS);
    return TEST_FAIL;
  }
  if ((i2c_read_reg8(I2C_BUS_SMBUS, CFG_PAC1720_I2C_ADDR, CFG_PAC1720_REG_PRODUCT_ID, &pid, 1U) != HAL_OK) ||
      (i2c_read_reg8(I2C_BUS_SMBUS, CFG_PAC1720_I2C_ADDR, CFG_PAC1720_REG_MANUF_ID, &mid, 1U) != HAL_OK) ||
      (i2c_read_reg8(I2C_BUS_SMBUS, CFG_PAC1720_I2C_ADDR, CFG_PAC1720_REG_REVISION, &rev, 1U) != HAL_OK))
  {
    fmt_snprintf(detail, len, "ACK at 0x%02X but ID register read failed", CFG_PAC1720_I2C_ADDR);
    return TEST_FAIL;
  }

  bool match = (pid == CFG_PAC1720_PRODUCT_ID) && (mid == CFG_PAC1720_MANUF_ID);
  fmt_snprintf(detail, len, "ACK at 0x%02X, PID=0x%02X MID=0x%02X REV=0x%02X%s", CFG_PAC1720_I2C_ADDR, pid, mid,
               rev, match ? "" : " (unexpected ID)");
  return match ? TEST_PASS : TEST_FAIL;
}
