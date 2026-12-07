/**
 * @file    test_i2c_devices.c
 * @brief   I2C reachability: AT24C256C, MCP23017, TCA9548A (+ USB-PD controllers on configured channels), PAC1720.
 */
#include "tests.h"

#include "CONFIG.h"
#include "board.h"
#include "i2c_bus.h"

#define MCP23017_REG_IODIRA  0x00U
#define MCP23017_REG_IODIRB  0x01U
#define MCP23017_REG_IOCON   0x0AU
#define MCP23017_REG_GPIOB   0x13U
#define MCP23017_REG_OLATB   0x15U

static bool s_tca_ok;

/* Optional live scope traffic, enabled only by a debugger write after tests.
 * No PD register writes: address-only write probe and current-address byte read.
 * Setting enable back to zero disconnects the mux branch. */
volatile uint32_t g_pd_scope_enable;
volatile uint32_t g_pd_scope_cycles;
volatile uint32_t g_pd_scope_mux_ctrl;
volatile uint32_t g_pd_scope_write_status;
volatile uint32_t g_pd_scope_read_status;

void test_pd_scope_poll(void)
{
  static bool active;
  static uint32_t last_tick;
  if (!g_pd_scope_enable)
  {
    if (active)
    {
      (void)i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, 0U);
      active = false;
    }
    return;
  }
  if (!s_tca_ok || ((uint32_t)(HAL_GetTick() - last_tick) < 100U))
  {
    return;
  }
  last_tick = HAL_GetTick();
  active = true;
  uint8_t ctrl = 0xFFU;
  uint8_t value;
  const uint8_t mask = (uint8_t)(1U << CFG_PD_TCA_CHANNEL);
  bool selected = (i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, mask) == HAL_OK) &&
                  (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &ctrl) == HAL_OK) && (ctrl == mask);
  g_pd_scope_mux_ctrl = ctrl;
  if (selected)
  {
    g_pd_scope_write_status = i2c_probe(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR);
    g_pd_scope_read_status = i2c_read_byte(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR, &value);
    g_pd_scope_cycles++;
  }
}

/* One-shot read-only MPQ register snapshot requested through SWD.
 * Request = channel + 1. No EN/reset/PD configuration writes are performed.
 * STATUS1/2 (30/31) are read-to-clear per the datasheet; preserve every sample.
 * Sequence increments only after the data and mux restoration are complete. */
volatile uint32_t g_pd_snapshot_request;
volatile uint32_t g_pd_snapshot_sequence;
volatile uint32_t g_pd_snapshot_result;
volatile uint32_t g_pd_snapshot_channel;
volatile uint32_t g_pd_snapshot_tick;
volatile uint32_t g_pd_snapshot_mux_before;
volatile uint32_t g_pd_snapshot_mux_after;
volatile uint8_t g_pd_snapshot_raw[0x39];
volatile uint8_t g_pd_snapshot_valid[0x39];

void test_pd_snapshot_poll(void)
{
  uint32_t request = g_pd_snapshot_request;
  if (request == 0U) return;
  g_pd_snapshot_result = 0U;
  g_pd_snapshot_channel = request - 1U;
  g_pd_snapshot_tick = HAL_GetTick();
  g_pd_snapshot_mux_before = 0xFFU;
  g_pd_snapshot_mux_after = 0xFFU;
  for (unsigned r = 0U; r < 0x39U; r++)
  {
    g_pd_snapshot_raw[r] = 0xFFU;
    g_pd_snapshot_valid[r] = 0U;
  }
  if (!s_tca_ok || request > 8U || (CFG_PD_TCA_CHANNEL_MASK & (1U << (request - 1U))) == 0U)
  {
    g_pd_snapshot_result = 2U;
  }
  else
  {
    uint8_t before = 0xFFU, check = 0xFFU;
    bool saved = i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &before) == HAL_OK;
    g_pd_snapshot_mux_before = before;
    uint8_t mask = (uint8_t)(1U << (request - 1U));
    bool selected = saved && i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, mask) == HAL_OK &&
                    i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &check) == HAL_OK && check == mask;
    g_pd_snapshot_result = selected ? 1U : 3U;
    if (selected)
    {
      for (uint8_t r = 0U; r < 0x39U; r++)
      {
        uint8_t value = 0xFFU;
        bool ok = i2c_read_reg8(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR, r, &value, 1U) == HAL_OK;
        g_pd_snapshot_raw[r] = value;
        g_pd_snapshot_valid[r] = ok ? 1U : 0U;
        if (!ok) g_pd_snapshot_result = 4U;
      }
    }
    uint8_t restore = saved ? before : 0U;
    bool restored = i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, restore) == HAL_OK &&
                    i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &check) == HAL_OK && check == restore;
    g_pd_snapshot_mux_after = check;
    if (!restored) g_pd_snapshot_result = 5U;
  }
  g_pd_snapshot_request = 0U;
  g_pd_snapshot_sequence++;
}

/* The EN pull-ups to VIN are DNP on revision 1.0.0. Hi-Z is therefore OFF.
 * Set the latch before changing direction, preserve the expansion port bits,
 * and check both configuration and actual pin levels. Leave fitted ports on
 * for the subsequent PD test; the next MCP reset returns them to inputs. */
static bool enable_pd_ports(void)
{
  uint8_t dir, latch, before, pins, dir_read, latch_read;
  const uint8_t mask = CFG_PD_ENABLE_MASK;
  if ((i2c_read_reg8(I2C_BUS_LOCAL, CFG_MCP23017_I2C_ADDR, MCP23017_REG_IODIRB, &dir, 1U) != HAL_OK) ||
      (i2c_read_reg8(I2C_BUS_LOCAL, CFG_MCP23017_I2C_ADDR, MCP23017_REG_OLATB, &latch, 1U) != HAL_OK) ||
      (i2c_read_reg8(I2C_BUS_LOCAL, CFG_MCP23017_I2C_ADDR, MCP23017_REG_GPIOB, &before, 1U) != HAL_OK))
  {
    report_printf(REPORT_INDENT "PD EN: MCP23017 register read failed\r\n");
    return false;
  }
  latch |= mask;
  dir &= (uint8_t)~mask;
  if ((i2c_write_reg8(I2C_BUS_LOCAL, CFG_MCP23017_I2C_ADDR, MCP23017_REG_OLATB, &latch, 1U) != HAL_OK) ||
      (i2c_write_reg8(I2C_BUS_LOCAL, CFG_MCP23017_I2C_ADDR, MCP23017_REG_IODIRB, &dir, 1U) != HAL_OK))
  {
    report_printf(REPORT_INDENT "PD EN: MCP23017 write failed\r\n");
    return false;
  }
  HAL_Delay(CFG_PD_STARTUP_MS);
  if ((i2c_read_reg8(I2C_BUS_LOCAL, CFG_MCP23017_I2C_ADDR, MCP23017_REG_IODIRB, &dir_read, 1U) != HAL_OK) ||
      (i2c_read_reg8(I2C_BUS_LOCAL, CFG_MCP23017_I2C_ADDR, MCP23017_REG_OLATB, &latch_read, 1U) != HAL_OK) ||
      (i2c_read_reg8(I2C_BUS_LOCAL, CFG_MCP23017_I2C_ADDR, MCP23017_REG_GPIOB, &pins, 1U) != HAL_OK))
  {
    report_printf(REPORT_INDENT "PD EN: MCP23017 readback failed\r\n");
    return false;
  }
  bool ok = (dir_read == dir) && (latch_read == latch) && ((pins & mask) == mask);
  report_printf(REPORT_INDENT "PD EN mask=0x%02X: GPIOB before=0x%02X after=0x%02X, IODIRB=0x%02X OLATB=0x%02X %s\r\n",
                mask, before, pins, dir_read, latch_read, ok ? "OK" : "FAIL");
  return ok;
}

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
static const char *scan_status(hal_status_t status)
{
  switch (status)
  {
    case HAL_OK: return "OK";
    case HAL_ERROR: return "ERROR";
    case HAL_BUSY: return "BUSY";
    case HAL_TIMEOUT: return "TIMEOUT";
    default: return "OTHER";
  }
}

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
    uint8_t ignored;
    bool wr = (i2c_probe(I2C_BUS_LOCAL, a) == HAL_OK);
    bool rd = (i2c_read_byte(I2C_BUS_LOCAL, a, &ignored) == HAL_OK);
    upstream[a] = wr || rd;
    if (upstream[a])
    {
      report_printf(" 0x%02X", a);
    }
  }
  report_printf("\r\n" REPORT_INDENT "Scan 0x08..0x77; mask=0x%02X; W/R=HAL status; DATA=current-address read\r\n",
                CFG_TCA9548A_SCAN_CHANNEL_MASK);
  for (uint8_t ch = 0U; ch < 8U; ch++)
  {
    uint8_t mask = (uint8_t)(1U << ch);
    if ((mask & CFG_TCA9548A_SCAN_CHANNEL_MASK) == 0U)
    {
      continue;
    }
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
      report_printf(REPORT_INDENT "MUX ch%u CTRL=0x%02X verified; complete address log:\r\n", ch, ctrl);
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
        uint8_t value = 0U;
        hal_status_t wr = i2c_probe(I2C_BUS_LOCAL, a);
        hal_status_t rd = i2c_read_byte(I2C_BUS_LOCAL, a, &value);
        bool found = (wr == HAL_OK) || (rd == HAL_OK);
        report_printf(REPORT_INDENT "0x%02X W=%s R=%s DATA=", a, scan_status(wr), scan_status(rd));
        if (rd == HAL_OK)
        {
          report_printf("%02X", value);
        }
        else
        {
          report_printf("--");
        }
        report_printf("%s\r\n", found ? (upstream[a] ? " upstream" : " NEW") : "");
        if (found)
        {
          count++;
          added += upstream[a] ? 0U : 1U;
        }
      }
      report_printf(REPORT_INDENT "MUX ch%u: %lu responding addresses, %lu new\r\n", ch, count, added);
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
#if CFG_TCA9548A_SCAN_CHANNEL_MASK
  if (regs_ok && !enable_pd_ports())
  {
    fmt_snprintf(detail, len, "mux control tested, but PD EN setup failed before channel scan");
    return TEST_FAIL;
  }
  if (regs_ok && !scan_mux_channels())
  {
    s_tca_ok = false;
    fmt_snprintf(detail, len, "control/reset tested, but full channel scan or restore failed");
    return TEST_FAIL;
  }
#endif
  return (regs_ok && nack_in_reset) ? TEST_PASS : TEST_FAIL;
}

/* Independent slow I2C path. The vendor timing calculator only accepts the
 * standard 100k/400k/1M bands, so 50us GPIO phases implement ~10kHz instead.
 * Both lines are open drain, with bounded clock stretching and explicit STOP. */
static bool s_slow_clock_timeout;

static void slow_delay(void)
{
  uint32_t previous = SysTick->VAL, elapsed = 0U;
  uint32_t period = SysTick->LOAD + 1U;
  uint32_t wanted = (SystemCoreClock / 1000000U) * 50U;
  while (elapsed < wanted)
  {
    uint32_t now = SysTick->VAL;
    elapsed += previous >= now ? previous - now : previous + period - now;
    previous = now;
  }
}

static void slow_sda(unsigned level)
{
  board_gpio_write(CFG_I2C1_SDA_PORT, CFG_I2C1_SDA_PIN, level);
}

static void slow_scl_low(void)
{
  board_gpio_write(CFG_I2C1_SCL_PORT, CFG_I2C1_SCL_PIN, 0U);
}

static bool slow_scl_high(void)
{
  board_gpio_write(CFG_I2C1_SCL_PORT, CFG_I2C1_SCL_PIN, 1U);
  uint32_t started = HAL_GetTick();
  while (HAL_GPIO_ReadPin(CFG_I2C1_SCL_PORT, CFG_I2C1_SCL_PIN) == HAL_GPIO_PIN_RESET)
  {
    if ((uint32_t)(HAL_GetTick() - started) >= CFG_I2C_TIMEOUT_MS)
    {
      s_slow_clock_timeout = true;
      return false;
    }
  }
  return true;
}

static bool slow_start(void)
{
  slow_sda(1U);
  slow_delay();
  if (!slow_scl_high()) return false;
  slow_delay();
  if (HAL_GPIO_ReadPin(CFG_I2C1_SDA_PORT, CFG_I2C1_SDA_PIN) == HAL_GPIO_PIN_RESET) return false;
  slow_sda(0U);
  slow_delay();
  slow_scl_low();
  return true;
}

static void slow_stop(void)
{
  slow_scl_low();
  slow_sda(0U);
  slow_delay();
  (void)slow_scl_high();
  slow_delay();
  slow_sda(1U);
  slow_delay();
}

static bool slow_bit(unsigned out, unsigned *in)
{
  slow_sda(out);
  slow_delay();
  if (!slow_scl_high()) return false;
  slow_delay();
  *in = HAL_GPIO_ReadPin(CFG_I2C1_SDA_PORT, CFG_I2C1_SDA_PIN) == HAL_GPIO_PIN_SET;
  slow_scl_low();
  return true;
}

static bool slow_write(uint8_t value)
{
  unsigned sample;
  for (int bit = 7; bit >= 0; bit--)
  {
    if (!slow_bit((value >> bit) & 1U, &sample)) return false;
  }
  return slow_bit(1U, &sample) && (sample == 0U);
}

static bool slow_read_reg(uint8_t addr, uint8_t reg, uint8_t *value, unsigned *phase)
{
  bool ok = false;
  unsigned sample;
  s_slow_clock_timeout = false;
  *phase = 0U;
  if (!slow_start()) goto done;
  *phase = 1U;
  if (!slow_write((uint8_t)(addr << 1))) goto done;
  *phase = 2U;
  if (!slow_write(reg)) goto done;
  *phase = 3U;
  if (!slow_start() || !slow_write((uint8_t)((addr << 1) | 1U))) goto done;
  *phase = 4U;
  *value = 0U;
  for (unsigned bit = 0U; bit < 8U; bit++)
  {
    if (!slow_bit(1U, &sample)) goto done;
    *value = (uint8_t)((*value << 1) | sample);
  }
  ok = slow_bit(1U, &sample); /* master NACK ends the one-byte read */
done:
  slow_stop();
  return ok && !s_slow_clock_timeout;
}

static bool pd_slow_id_retry(uint8_t channel)
{
  bool match = false;
  uint8_t ctrl = 0xFFU;
  uint8_t mask = (uint8_t)(1U << channel);
  bool selected = (i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, mask) == HAL_OK) &&
                  (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &ctrl) == HAL_OK) && (ctrl == mask);
  report_printf(REPORT_INDENT "Slow retry: GPIO I2C ~10kHz, TCA CTRL=0x%02X %s\r\n", ctrl,
                selected ? "verified" : "SETUP FAILED");
  if (selected)
  {
    i2c_bus_deinit(I2C_BUS_LOCAL);
    hal_gpio_config_t cfg = { 0 };
    cfg.mode = HAL_GPIO_MODE_OUTPUT;
    cfg.output_type = HAL_GPIO_OUTPUT_OPENDRAIN;
    cfg.pull = HAL_GPIO_PULL_NO;
    cfg.speed = HAL_GPIO_SPEED_FREQ_LOW;
    cfg.init_state = HAL_GPIO_PIN_SET;
    (void)HAL_GPIO_Init(CFG_I2C1_SDA_PORT, CFG_I2C1_SDA_PIN, &cfg);
    (void)HAL_GPIO_Init(CFG_I2C1_SCL_PORT, CFG_I2C1_SCL_PIN, &cfg);
    uint8_t control = 0xFFU;
    unsigned phase;
    /* A known-good upstream register validates the independent GPIO engine. */
    bool selfcheck = slow_read_reg(CFG_MCP23017_I2C_ADDR, MCP23017_REG_IODIRB, &control, &phase);
    report_printf(REPORT_INDENT "GPIO I2C self-check MCP IODIRB: %s 0x%02X phase=%u\r\n",
                  selfcheck ? "OK" : "FAIL", control, phase);
    for (unsigned attempt = 1U; attempt <= 3U; attempt++)
    {
      uint8_t mfr = 0xFFU, dev = 0xFFU;
      HAL_Delay(100U);
      /* No address-only precondition: attempt complete pointer+repeated-START reads. */
      unsigned pm, pd;
      bool sm = slow_read_reg(CFG_PD_I2C_ADDR, CFG_MPQ4242_REG_MFR_ID, &mfr, &pm);
      bool tm = s_slow_clock_timeout;
      bool sd = slow_read_reg(CFG_PD_I2C_ADDR, CFG_MPQ4242_REG_DEV_ID, &dev, &pd);
      report_printf(REPORT_INDENT "Slow ID %u: reg37 %s=0x%02X phase=%u; reg38 %s=0x%02X phase=%u (1=address-W)\r\n",
                    attempt, sm ? "OK" : (tm ? "SCL_TIMEOUT" : "FAIL"), mfr, pm,
                    sd ? "OK" : (s_slow_clock_timeout ? "SCL_TIMEOUT" : "FAIL"), dev, pd);
      if (selfcheck && sm && sd && (mfr == CFG_MPQ4242_MFR_ID) && (dev == CFG_MPQ4242_DEV_ID))
      {
        match = true;
        break;
      }
    }
  }
  bool restored = i2c_bus_init(I2C_BUS_LOCAL);
  report_printf(REPORT_INDENT "I2C1 hardware mode restored: %s\r\n", restored ? "OK" : "FAIL");
  return match && restored;
}

test_status_t test_pd_ctrl(char *detail, size_t len)
{
  uint8_t mux_ctrl = 0xFFU;
  uint8_t matched = 0U;
  bool all_ok = true;
  if (!s_tca_ok)
  {
    fmt_snprintf(detail, len, "skipped: TCA9548A not working");
    return TEST_SKIP;
  }
  if (!bus_up(I2C_BUS_LOCAL, detail, len)) return TEST_FAIL;
  if ((i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, 0U) != HAL_OK) ||
      (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &mux_ctrl) != HAL_OK) || mux_ctrl != 0U)
  {
    fmt_snprintf(detail, len, "cannot confirm all TCA9548A channels off");
    return TEST_FAIL;
  }
  if (!enable_pd_ports())
  {
    fmt_snprintf(detail, len, "PD EN setup/readback failed on MCP23017");
    return TEST_FAIL;
  }
  if (i2c_probe(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR) == HAL_OK)
  {
    fmt_snprintf(detail, len, "unexpected PD address 0x%02X with mux off", CFG_PD_I2C_ADDR);
    return TEST_FAIL;
  }
  for (uint8_t channel = 0U; channel < 8U; channel++)
  {
    uint8_t mask = (uint8_t)(1U << channel);
    if ((CFG_PD_TCA_CHANNEL_MASK & mask) == 0U) continue;
    bool selected = (i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, mask) == HAL_OK) &&
                    (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &mux_ctrl) == HAL_OK) &&
                    mux_ctrl == mask;
    report_printf(REPORT_INDENT "Port%u / TCA ch%u: CTRL=0x%02X %s\r\n",
                  channel + 1U, channel, mux_ctrl, selected ? "verified" : "SELECT FAIL");
    bool channel_ok = selected;
    if (selected)
    {
      bool ack = i2c_probe(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR) == HAL_OK;
      if (!ack)
      {
        report_printf(REPORT_INDENT "ch%u: no ACK at 0x%02X; slow retry is diagnostic only\r\n",
                      channel, CFG_PD_I2C_ADDR);
        (void)pd_slow_id_retry(channel);
        channel_ok = false;
      }
      else
      {
        for (unsigned attempt = 1U; attempt <= 3U; attempt++)
        {
          uint8_t mfr = 0xFFU, dev = 0xFFU;
          bool m_ok = i2c_read_reg8(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR, CFG_MPQ4242_REG_MFR_ID, &mfr, 1U) == HAL_OK;
          bool d_ok = i2c_read_reg8(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR, CFG_MPQ4242_REG_DEV_ID, &dev, 1U) == HAL_OK;
          bool ids_ok = m_ok && d_ok && mfr == CFG_MPQ4242_MFR_ID && dev == CFG_MPQ4242_DEV_ID;
          report_printf(REPORT_INDENT "ch%u ID %u/3 @0x%02X: MFR=%02X (%s) DEV=%02X (%s) %s\r\n",
                        channel, attempt, CFG_PD_I2C_ADDR, mfr, m_ok ? "OK" : "ERROR",
                        dev, d_ok ? "OK" : "ERROR", ids_ok ? "MPQ4242 MATCH" : "FAIL");
          channel_ok = channel_ok && ids_ok;
        }
      }
    }
    bool isolated = (i2c_write_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, 0U) == HAL_OK) &&
                    (i2c_read_byte(I2C_BUS_LOCAL, CFG_TCA9548A_I2C_ADDR, &mux_ctrl) == HAL_OK) && mux_ctrl == 0U;
    if (!isolated)
    {
      board_reset_pulse(CFG_TCA9548A_RST_PORT, CFG_TCA9548A_RST_PIN,
                        CFG_TCA9548A_RST_ACTIVE_LEVEL, CFG_RESET_PULSE_MS, CFG_RESET_RECOVERY_MS);
      report_printf(REPORT_INDENT "ch%u isolation failed; mux reset asserted/released\r\n", channel);
      all_ok = false;
      break;
    }
    if (i2c_probe(I2C_BUS_LOCAL, CFG_PD_I2C_ADDR) == HAL_OK)
    {
      report_printf(REPORT_INDENT "ch%u: PD still visible after disconnect\r\n", channel);
      channel_ok = false;
    }
    report_printf(REPORT_INDENT "Port%u: %s; mux disconnected\r\n", channel + 1U, channel_ok ? "PASS" : "FAIL");
    if (channel_ok) matched |= mask;
    all_ok = all_ok && channel_ok;
  }
  fmt_snprintf(detail, len, "MPQ4242 hardware I2C ID 09:58 x3: expected mask=%02X matched=%02X; mux off",
               CFG_PD_TCA_CHANNEL_MASK, matched);
  return all_ok && matched == CFG_PD_TCA_CHANNEL_MASK ? TEST_PASS : TEST_FAIL;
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
