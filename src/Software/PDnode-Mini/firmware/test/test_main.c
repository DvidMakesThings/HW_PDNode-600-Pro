/**
 * @file    test_main.c
 * @brief   Hardware test firmware: command interface on the USB serial port
 *          for testing the components of the board one by one.
 *
 * The test firmware is a separate image in the test partition of the flash.
 * It is built from the same driver sources as the application; this file
 * takes the place of the application layer. The bootloader starts it once
 * after the application has requested it (command "testmode" of the
 * application).
 *
 * Interface. One command per line. A test prints its values as
 * "name key=value ..." lines and ends with one line
 *   RESULT <test> PASS|FAIL|ERROR [text]
 * PASS: the component answered as expected. FAIL: it answered, the result is
 * wrong. ERROR: the test could not be carried out. Other commands answer
 * with "OK ..." or "ERROR ...".
 *
 * Protection. Writing tests of the EEPROM and of the external flash use the
 * regions CFG_NVM_ADDR_TEST and CFG_XSPI_TEST_ADDR only. They, and writes to
 * controller registers, need the command "auth <password>" with the password
 * of the web interface first. Settings, factory information, calibration and
 * firmware images are not written by this firmware.
 */

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "CONFIG.h"
#include "at24c256.h"
#include "auth.h"
#include "bsp_adc.h"
#include "bsp_can.h"
#include "bsp_gpio.h"
#include "bsp_heartbeat.h"
#include "bsp_i2c.h"
#include "bsp_smbus.h"
#include "bsp_system.h"
#include "mcp23017.h"
#include "mpq4242.h"
#include "mx_phy1.h"
#include "nvm_store.h"
#include "pac1720.h"
#include "power_mon.h"
#include "settings.h"
#include "syslog.h"
#include "tca9548a.h"
#include "usb_cdc.h"
#include "usb_msc.h"
#include "usb_role.h"
#include "w25q128jv.h"
#include "FreeRTOS.h"
#include "task.h"

/** Result of a test. */
typedef enum
{
  T_PASS = 0,  /**< The component answered as expected. */
  T_FAIL = 1,  /**< The component answered, the result is wrong. */
  T_ERROR = 2  /**< The test could not be carried out. */
} test_result_t;

/** An automated test. */
typedef struct
{
  const char *name;                /**< Name in the command "test <name>". */
  test_result_t (*run)(void);      /**< Test function. */
  bool in_sequence;                /**< Part of "test all". */
} test_entry_t;

#define LINE_MAX          96U      /**< Longest command line. */
#define DETAIL_MAX        80U      /**< Longest text behind a result. */
#define PATTERN_BYTES     64U      /**< Block size of the memory tests. */
#define WATCHDOG_MARK     0x57444754UL /**< Marker of a watchdog test in progress. */
#define WATCHDOG_WAIT_MS  60000U   /**< Longest wait for the watchdog reset. */
#define PD_ENABLE_MASK    ((uint8_t)((1U << CFG_PD_PORT_COUNT) - 1U)) /**< Enable outputs on port B of the expander. */

/** Word behind the boot request that survives the watchdog test reset. */
#define WATCHDOG_MARK_WORD  (*(volatile uint32_t *)(CFG_BOOT_REQUEST_ADDR + 4U))
/** Boot request word read by the bootloader. */
#define BOOT_REQUEST_WORD   (*(volatile uint32_t *)CFG_BOOT_REQUEST_ADDR)

static StackType_t s_usb_stack[CFG_TASK_USB_STACK];
static StaticTask_t s_usb_tcb;
static StackType_t s_console_stack[CFG_TASK_TEST_STACK];
static StaticTask_t s_console_tcb;

/** Text behind the result of the test that is running. */
static char s_detail[DETAIL_MAX];
/** true after a correct "auth" command. */
static bool s_authorised;
/** true when a USB stick was mounted since the start. */
static volatile bool s_stick_seen;
/** Watchdog test: 0 = not run, 1 = reset by the watchdog, 2 = other reset. */
static uint8_t s_watchdog_result;

/**
 * @brief  Declaration of out() with the format attribute, so that the
 *         compiler checks the arguments against the format string.
 * @param  format  printf format.
 * @return None
 */
static void out(const char *format, ...) __attribute__((format(printf, 1, 2)));

/**
 * @brief  Write formatted text to the USB serial port.
 * @param  format  printf format, followed by its arguments.
 * @return None
 */
static void out(const char *format, ...)
{
  char text[160];
  va_list args;
  int count;

  va_start(args, format);
  count = vsnprintf(text, sizeof(text), format, args);
  va_end(args);
  if (count > 0)
  {
    (void)usb_cdc_write((const uint8_t *)text, ((size_t)count < sizeof(text)) ? (size_t)count : (sizeof(text) - 1U));
  }
}

/**
 * @brief  Declaration of detail() with the format attribute, so that the
 *         compiler checks the arguments against the format string.
 * @param  format  printf format.
 * @return None
 */
static void detail(const char *format, ...) __attribute__((format(printf, 1, 2)));

/**
 * @brief  Set the text behind the result of the running test.
 * @param  format  printf format, followed by its arguments.
 * @return None
 */
static void detail(const char *format, ...)
{
  va_list args;

  va_start(args, format);
  (void)vsnprintf(s_detail, sizeof(s_detail), format, args);
  va_end(args);
}

/**
 * @brief  Connect one channel of the I2C switch. The bus stays locked until
 *         port_close().
 * @param  index  Port index 0..CFG_PD_PORT_COUNT-1.
 * @return true when the channel is connected.
 */
static bool port_open(uint8_t index)
{
  if (!bsp_i2c_lock())
  {
    return false;
  }
  if (tca9548a_select((uint8_t)(1U << index)))
  {
    return true;
  }
  bsp_i2c_unlock();
  return false;
}

/**
 * @brief  Disconnect all channels of the I2C switch and release the bus.
 * @param  None
 * @return None
 */
static void port_close(void)
{
  (void)tca9548a_select(0U);
  bsp_i2c_unlock();
}

/**
 * @brief  Put all outputs into their safe state: power ports, CAN supply and
 *         termination off, heartbeat off.
 * @param  None
 * @return None
 */
static void outputs_safe(void)
{
  (void)mcp23017_write(MCP23017_PORT_B, PD_ENABLE_MASK, 0U);
  bsp_gpio_set(BSP_SIG_USBA1_ENABLE, false);
  bsp_gpio_set(BSP_SIG_USBA2_ENABLE, false);
  bsp_gpio_set(BSP_SIG_CAN_SUPPLY, false);
  bsp_gpio_set(BSP_SIG_CAN_TERMINATION, false);
  bsp_heartbeat_set(0U);
}

/**
 * @brief  Initialise port expander and I2C switch with all power ports off.
 * @param  None
 * @return true when both devices answered.
 */
static bool expander_init(void)
{
  return mcp23017_init(CFG_MCP_GPA_OUTPUT_MASK, (uint8_t)(1U << CFG_MCP_GPA_MUX_NEN_BIT), PD_ENABLE_MASK, 0U) &&
         tca9548a_init();
}

/**
 * @brief  Test of the TCA9548A: detection and selection of every channel.
 * @param  None
 * @return Result.
 */
static test_result_t test_tca(void)
{
  bool all = true;

  if (!tca9548a_init())
  {
    detail("no answer");
    return T_ERROR;
  }
  for (uint8_t channel = 0U; channel < 8U; channel++)
  {
    bool ok = bsp_i2c_lock() && tca9548a_select((uint8_t)(1U << channel));

    (void)tca9548a_select(0U);
    bsp_i2c_unlock();
    out("tca channel=%u ack=%u\r\n", (unsigned)channel, ok ? 1U : 0U);
    all = all && ok;
  }
  return all ? T_PASS : T_FAIL;
}

/**
 * @brief  Test of the MCP23017: read output latches and pin levels of both
 *         ports.
 * @param  None
 * @return Result.
 */
static test_result_t test_mcp(void)
{
  uint8_t latch[2];
  uint8_t pins[2];

  if (!mcp23017_read_latch(MCP23017_PORT_A, &latch[0]) || !mcp23017_read_latch(MCP23017_PORT_B, &latch[1]) ||
      !mcp23017_read_pins(MCP23017_PORT_A, &pins[0]) || !mcp23017_read_pins(MCP23017_PORT_B, &pins[1]))
  {
    detail("no answer");
    return T_ERROR;
  }
  out("mcp port=A latch=0x%02X pins=0x%02X\r\n", latch[0], pins[0]);
  out("mcp port=B latch=0x%02X pins=0x%02X\r\n", latch[1], pins[1]);
  /* Outputs follow their latches. */
  if (((pins[0] ^ latch[0]) & CFG_MCP_GPA_OUTPUT_MASK) != 0U)
  {
    detail("port A outputs differ from the latch");
    return T_FAIL;
  }
  if (((pins[1] ^ latch[1]) & PD_ENABLE_MASK) != 0U)
  {
    detail("port B outputs differ from the latch");
    return T_FAIL;
  }
  return T_PASS;
}

/**
 * @brief  Test of the CD74HC4067: select every input and measure it.
 * @param  None
 * @return Result.
 */
static test_result_t test_mux(void)
{
  bool all = true;
  uint32_t mv;

  for (uint8_t channel = 0U; channel < 16U; channel++)
  {
    bool ok = power_mon_mux_read_mv(channel, &mv);

    out("mux channel=%u ok=%u mv=%lu\r\n", (unsigned)channel, ok ? 1U : 0U, ok ? (unsigned long)mv : 0UL);
    all = all && ok;
  }
  if (!all)
  {
    detail("conversion or channel selection failed");
  }
  return all ? T_PASS : T_ERROR;
}

/**
 * @brief  Test of the ADC: one conversion of every input.
 * @param  None
 * @return Result.
 */
static test_result_t test_adc(void)
{
  bool all = true;
  uint32_t mv;

  for (uint32_t input = 0U; input < (uint32_t)BSP_ADC_INPUT_COUNT; input++)
  {
    bool ok = bsp_adc_read_mv((bsp_adc_input_t)input, &mv);

    out("adc input=%lu ok=%u mv=%lu\r\n", (unsigned long)input, ok ? 1U : 0U, ok ? (unsigned long)mv : 0UL);
    all = all && ok;
  }
  if (!all)
  {
    detail("conversion failed");
  }
  return all ? T_PASS : T_ERROR;
}

/**
 * @brief  Test of the INA190 channels: raw amplifier outputs and the
 *         calculated currents.
 * @param  None
 * @return Result.
 */
static test_result_t test_ina(void)
{
  power_mon_data_t data;
  uint32_t ref = 0U;
  uint32_t input = 0U;
  uint32_t can = 0U;

  if (!bsp_adc_read_mv(BSP_ADC_REF_1V25, &ref) || !bsp_adc_read_mv(BSP_ADC_INPUT_CURRENT, &input) ||
      !bsp_adc_read_mv(BSP_ADC_CAN_CURRENT, &can))
  {
    detail("conversion failed");
    return T_ERROR;
  }
  power_mon_poll();
  power_mon_get(&data);
  out("ina raw_ref_mv=%lu raw_input_mv=%lu raw_can_mv=%lu\r\n", (unsigned long)ref, (unsigned long)input,
      (unsigned long)can);
  if (!data.valid)
  {
    detail("no complete measurement");
    return T_ERROR;
  }
  out("ina input_ma=%ld can_ma=%ld vin_mv=%lu\r\n", (long)data.input_ma, (long)data.can_ma,
      (unsigned long)data.vin_mv);
  return T_PASS;
}

/**
 * @brief  Test of the PAC1720: identification and one measurement of both
 *         channels.
 * @param  None
 * @return Result.
 */
static test_result_t test_pac(void)
{
  pac1720_measurement_t measurement;

  if (!pac1720_identify())
  {
    detail("no answer or wrong identification");
    return T_ERROR;
  }
  for (uint8_t channel = 0U; channel < PAC1720_CHANNEL_COUNT; channel++)
  {
    if (!pac1720_measure(channel, CFG_PAC_SHUNT_UOHM, &measurement))
    {
      detail("measurement of channel %u failed", (unsigned)channel);
      return T_FAIL;
    }
    out("pac channel=%u voltage_mv=%lu current_ma=%ld full_scale_ma=%lu\r\n", (unsigned)channel,
        (unsigned long)measurement.voltage_mv, (long)measurement.current_ma,
        (unsigned long)measurement.full_scale_ma);
  }
  return T_PASS;
}

/**
 * @brief  Test of the EEPROM without writing: detection and reading.
 * @param  None
 * @return Result.
 */
static test_result_t test_eeprom(void)
{
  uint8_t data[8];

  if (!at24c256_probe())
  {
    detail("no answer");
    return T_ERROR;
  }
  if (!at24c256_read(CFG_NVM_ADDR_HEADER, data, sizeof(data)))
  {
    detail("read failed");
    return T_FAIL;
  }
  out("eeprom header=%02X%02X%02X%02X%02X%02X%02X%02X\r\n", data[0], data[1], data[2], data[3], data[4], data[5],
      data[6], data[7]);
  return T_PASS;
}

/**
 * @brief  Writing test of the EEPROM in the test region: two patterns are
 *         written and read back, then the region is set to FFh.
 * @param  None
 * @return Result.
 */
static test_result_t test_eeprom_write(void)
{
  uint8_t wanted[PATTERN_BYTES];
  uint8_t data[PATTERN_BYTES];

  for (uint8_t pass = 0U; pass < 3U; pass++)
  {
    for (uint16_t offset = 0U; offset < CFG_NVM_TEST_SIZE; offset += PATTERN_BYTES)
    {
      for (uint16_t i = 0U; i < PATTERN_BYTES; i++)
      {
        uint8_t value = (uint8_t)(offset + i);

        wanted[i] = (pass == 0U) ? value : ((pass == 1U) ? (uint8_t)~value : 0xFFU);
      }
      if (!at24c256_write((uint16_t)(CFG_NVM_ADDR_TEST + offset), wanted, PATTERN_BYTES) ||
          !at24c256_read((uint16_t)(CFG_NVM_ADDR_TEST + offset), data, PATTERN_BYTES))
      {
        detail("access failed at 0x%04X", (unsigned)(CFG_NVM_ADDR_TEST + offset));
        return T_ERROR;
      }
      if (memcmp(wanted, data, PATTERN_BYTES) != 0)
      {
        detail("data differs at 0x%04X, pass %u", (unsigned)(CFG_NVM_ADDR_TEST + offset), (unsigned)pass);
        return T_FAIL;
      }
    }
  }
  return T_PASS;
}

/**
 * @brief  Test of the external flash without writing: identification.
 * @param  None
 * @return Result.
 */
static test_result_t test_xspi(void)
{
  uint32_t id = 0U;
  w25q_status_t status = w25q_probe(&id);

  out("xspi jedec_id=0x%06lX status=%u\r\n", (unsigned long)id, (unsigned)status);
  if (status != W25Q_OK)
  {
    detail("identification failed");
    return T_ERROR;
  }
  return T_PASS;
}

/**
 * @brief  Compare the test sector of the external flash with a pattern.
 * @param  erased  true = every byte FFh, false = the counting pattern.
 * @return 0 = equal, 1 = different, 2 = read failed.
 */
static uint8_t xspi_compare(bool erased)
{
  uint8_t data[PATTERN_BYTES];

  for (uint32_t offset = 0U; offset < CFG_XSPI_TEST_SIZE; offset += PATTERN_BYTES)
  {
    if (w25q_read(CFG_XSPI_TEST_ADDR + offset, data, PATTERN_BYTES) != W25Q_OK)
    {
      return 2U;
    }
    for (uint32_t i = 0U; i < PATTERN_BYTES; i++)
    {
      if (data[i] != (erased ? 0xFFU : (uint8_t)((offset + i) ^ (offset >> 8))))
      {
        return 1U;
      }
    }
  }
  return 0U;
}

/**
 * @brief  Writing test of the external flash in the test sector: erase,
 *         program a pattern, read back, erase again.
 * @param  None
 * @return Result.
 */
static test_result_t test_xspi_write(void)
{
  uint8_t data[PATTERN_BYTES];
  uint8_t state;

  if ((w25q_erase(CFG_XSPI_TEST_ADDR, CFG_XSPI_TEST_SIZE) != W25Q_OK) || (xspi_compare(true) == 2U))
  {
    detail("erase or read failed");
    return T_ERROR;
  }
  if (xspi_compare(true) != 0U)
  {
    detail("sector not blank after erase");
    return T_FAIL;
  }
  for (uint32_t offset = 0U; offset < CFG_XSPI_TEST_SIZE; offset += PATTERN_BYTES)
  {
    for (uint32_t i = 0U; i < PATTERN_BYTES; i++)
    {
      data[i] = (uint8_t)((offset + i) ^ (offset >> 8));
    }
    if (w25q_program(CFG_XSPI_TEST_ADDR + offset, data, PATTERN_BYTES) != W25Q_OK)
    {
      detail("program failed at 0x%06lX", (unsigned long)(CFG_XSPI_TEST_ADDR + offset));
      return T_ERROR;
    }
  }
  state = xspi_compare(false);
  if (w25q_erase(CFG_XSPI_TEST_ADDR, CFG_XSPI_TEST_SIZE) != W25Q_OK)
  {
    detail("final erase failed");
    return T_ERROR;
  }
  if (state != 0U)
  {
    detail((state == 1U) ? "data differs after programming" : "read failed");
    return (state == 1U) ? T_FAIL : T_ERROR;
  }
  return T_PASS;
}

/**
 * @brief  Test of the KSZ8081: reset, identification over MDIO, link status.
 * @param  None
 * @return Result.
 */
static test_result_t test_phy(void)
{
  uint16_t id1 = 0U;
  uint16_t id2 = 0U;
  uint16_t status = 0U;

  if (mx_phy1_init() != MX_PHY_STATUS_OK)
  {
    detail("no answer or wrong identification");
    return T_ERROR;
  }
  if (!mx_phy1_read_reg(2U, &id1) || !mx_phy1_read_reg(3U, &id2) || !mx_phy1_read_reg(1U, &status) ||
      !mx_phy1_read_reg(1U, &status))
  {
    detail("register read failed");
    return T_FAIL;
  }
  out("phy id1=0x%04X id2=0x%04X status=0x%04X link=%u\r\n", id1, id2, status, ((status & 0x0004U) != 0U) ? 1U : 0U);
  return T_PASS;
}

/**
 * @brief  Test of the CAN interface: one Classic CAN frame and one CAN FD
 *         frame are sent; frames received meanwhile are printed. The test
 *         needs a second node on the bus that acknowledges the frames.
 * @param  None
 * @return Result.
 */
static test_result_t test_can(void)
{
  static bool started;
  bsp_can_frame_t frame;
  bsp_can_status_t before;
  bsp_can_status_t after;
  bool sent;

  if (!started)
  {
    started = bsp_can_start();
  }
  if (!started)
  {
    detail("controller could not be started");
    return T_ERROR;
  }
  (void)bsp_can_recover();
  bsp_can_get_status(&before);

  (void)memset(&frame, 0, sizeof(frame));
  frame.id = 0x7F0U;
  frame.len = 8U;
  for (uint8_t i = 0U; i < 16U; i++)
  {
    frame.data[i] = (uint8_t)(0xA0U + i);
  }
  sent = bsp_can_send(&frame);
  frame.id = 0x7F1U;
  frame.fd = true;
  frame.brs = true;
  frame.len = 16U;
  sent = bsp_can_send(&frame) && sent;

  while (bsp_can_receive(&frame, 300U))
  {
    out("can rx id=0x%lX fd=%u len=%u\r\n", (unsigned long)frame.id, frame.fd ? 1U : 0U, (unsigned)frame.len);
  }
  bsp_can_get_status(&after);
  out("can tx_frames=%lu rx_frames=%lu tx_errors=%lu rx_errors=%lu bus_off=%u error_passive=%u\r\n",
      (unsigned long)(after.tx_frames - before.tx_frames), (unsigned long)(after.rx_frames - before.rx_frames),
      (unsigned long)after.tx_errors, (unsigned long)after.rx_errors, after.bus_off ? 1U : 0U,
      after.error_passive ? 1U : 0U);
  if (!sent)
  {
    detail("frames not accepted by the controller");
    return T_ERROR;
  }
  if (after.bus_off || (after.tx_errors > before.tx_errors))
  {
    detail("frames not acknowledged: second node missing or bus fault");
    return T_FAIL;
  }
  return T_PASS;
}

/**
 * @brief  Switch an output on and off and compare the level read back.
 * @param  signal  Output.
 * @return true when the level followed both times.
 */
static bool output_follows(bsp_signal_t signal)
{
  bool high;
  bool low;

  bsp_gpio_set(signal, true);
  bsp_delay_ms(20U);
  high = bsp_gpio_get(signal);
  bsp_gpio_set(signal, false);
  bsp_delay_ms(20U);
  low = bsp_gpio_get(signal);
  return high && !low;
}

/**
 * @brief  Test of the CAN termination control.
 * @param  None
 * @return Result.
 */
static test_result_t test_canterm(void)
{
  if (!output_follows(BSP_SIG_CAN_TERMINATION))
  {
    detail("output does not follow");
    return T_FAIL;
  }
  return T_PASS;
}

/**
 * @brief  Test of the CAN connector supply: control and current monitoring.
 * @param  None
 * @return Result.
 */
static test_result_t test_cansupply(void)
{
  power_mon_data_t data;
  uint32_t raw = 0U;
  bool on;
  bool off;

  bsp_gpio_set(BSP_SIG_CAN_SUPPLY, true);
  bsp_delay_ms(100U);
  on = bsp_gpio_get(BSP_SIG_CAN_SUPPLY);
  power_mon_poll();
  power_mon_get(&data);
  (void)bsp_adc_read_mv(BSP_ADC_CAN_CURRENT, &raw);
  bsp_gpio_set(BSP_SIG_CAN_SUPPLY, false);
  bsp_delay_ms(20U);
  off = !bsp_gpio_get(BSP_SIG_CAN_SUPPLY);
  out("cansupply on=%u off=%u raw_mv=%lu can_ma=%ld valid=%u\r\n", on ? 1U : 0U, off ? 1U : 0U, (unsigned long)raw,
      (long)data.can_ma, data.valid ? 1U : 0U);
  if (!on || !off)
  {
    detail("output does not follow");
    return T_FAIL;
  }
  if (!data.valid)
  {
    detail("no current measurement");
    return T_ERROR;
  }
  return T_PASS;
}

/**
 * @brief  Test of the USB serial port: the command arrived over it.
 * @param  None
 * @return Result.
 */
static test_result_t test_cdc(void)
{
  if (!usb_cdc_connected())
  {
    detail("port not open");
    return T_FAIL;
  }
  return T_PASS;
}

/**
 * @brief  Test of the USB host port with a memory stick. Host and device
 *         role share one controller: the stick is mounted while no host is
 *         attached to the management port, and the result is read afterwards.
 * @param  None
 * @return Result.
 */
static test_result_t test_msc(void)
{
  if (!s_stick_seen)
  {
    detail("no stick mounted since the start: plug it in while the management port is not connected");
    return T_FAIL;
  }
  return T_PASS;
}

/**
 * @brief  Test of the MCU signals: print every level; the supply monitor
 *         input has to be active.
 * @param  None
 * @return Result.
 */
static test_result_t test_gpio(void)
{
  for (uint32_t signal = 0U; signal < (uint32_t)BSP_SIG_COUNT; signal++)
  {
    out("gpio signal=%lu level=%u\r\n", (unsigned long)signal, bsp_gpio_get((bsp_signal_t)signal) ? 1U : 0U);
  }
  if (!bsp_gpio_get(BSP_SIG_PGOOD))
  {
    detail("PGOOD not active");
    return T_FAIL;
  }
  return T_PASS;
}

/**
 * @brief  Test of the heartbeat PWM on TIM2: off, half and full brightness
 *         for one second each. The light has to be judged by the operator.
 * @param  None
 * @return Result.
 */
static test_result_t test_tim2(void)
{
  static const uint16_t steps[] = { 0U, 500U, 1000U, 0U };

  if (!bsp_heartbeat_init())
  {
    detail("timer could not be started");
    return T_ERROR;
  }
  for (size_t i = 0U; i < (sizeof(steps) / sizeof(steps[0])); i++)
  {
    bsp_heartbeat_set(steps[i]);
    out("tim2 permille=%u\r\n", (unsigned)steps[i]);
    bsp_delay_ms(1000U);
  }
  detail("timer runs; brightness to be checked by eye");
  return T_PASS;
}

/**
 * @brief  Test of the watchdog. The first call starts the watchdog and stops
 *         serving it; the reset brings the test firmware back. The next call
 *         reports whether the reset came from the watchdog.
 * @param  None
 * @return Result.
 */
static test_result_t test_wdg(void)
{
  uint32_t start = bsp_millis();

  if (s_watchdog_result != 0U)
  {
    bool ok = (s_watchdog_result == 1U);

    s_watchdog_result = 0U;
    detail(ok ? "reset by the watchdog" : "reset had another cause");
    return ok ? T_PASS : T_FAIL;
  }
  if (!bsp_watchdog_start())
  {
    detail("watchdog could not be started");
    return T_ERROR;
  }
  /* The bootloader starts the test firmware again after the reset. */
  WATCHDOG_MARK_WORD = WATCHDOG_MARK;
  BOOT_REQUEST_WORD = CFG_BOOT_REQUEST_TEST;
  out("wdg waiting for the reset; repeat the command after the port is back\r\n");
  while ((bsp_millis() - start) < WATCHDOG_WAIT_MS)
  {
    vTaskDelay(pdMS_TO_TICKS(100U));
  }
  WATCHDOG_MARK_WORD = 0U;
  BOOT_REQUEST_WORD = 0U;
  detail("no reset within %u s; the watchdog keeps running", (unsigned)(WATCHDOG_WAIT_MS / 1000U));
  return T_FAIL;
}

/**
 * @brief  Test of the MPQ4242 of every port: the port is switched on, the
 *         controller identified and its status read; then the port is
 *         switched off again.
 * @param  None
 * @return Result.
 */
static test_result_t test_mpq(void)
{
  mpq4242_status_t status;
  uint8_t suffix = 0U;
  uint8_t revision = 0U;
  uint8_t failed = 0U;

  if (!mcp23017_write(MCP23017_PORT_B, PD_ENABLE_MASK, PD_ENABLE_MASK))
  {
    detail("port expander does not answer");
    return T_ERROR;
  }
  bsp_delay_ms(CFG_PD_CONTROLLER_START_MS);
  for (uint8_t index = 0U; index < CFG_PD_PORT_COUNT; index++)
  {
    bool ok = port_open(index);

    if (ok)
    {
      ok = mpq4242_identify() && mpq4242_read_identity(&suffix, &revision) && mpq4242_read_status(&status);
      port_close();
    }
    if (ok)
    {
      out("mpq port=%u otp_suffix=%u otp_revision=%u attached=%u fault=%u contract_mw=%lu\r\n",
          (unsigned)(index + 1U), (unsigned)suffix, (unsigned)revision, status.attached ? 1U : 0U,
          status.fault ? 1U : 0U, (unsigned long)status.contract_mw);
    }
    else
    {
      out("mpq port=%u answer=0\r\n", (unsigned)(index + 1U));
      failed++;
    }
  }
  (void)mcp23017_write(MCP23017_PORT_B, PD_ENABLE_MASK, 0U);
  if (failed != 0U)
  {
    detail("%u of %u controllers did not answer", (unsigned)failed, (unsigned)CFG_PD_PORT_COUNT);
    return T_FAIL;
  }
  return T_PASS;
}

/** Automated tests. The tests that write or reset are not part of "test all". */
static const test_entry_t s_tests[] =
{
  { "tca",          test_tca,          true },
  { "mcp",          test_mcp,          true },
  { "mux",          test_mux,          true },
  { "adc",          test_adc,          true },
  { "ina",          test_ina,          true },
  { "pac",          test_pac,          true },
  { "mpq",          test_mpq,          true },
  { "eeprom",       test_eeprom,       true },
  { "xspi",         test_xspi,         true },
  { "phy",          test_phy,          true },
  { "can",          test_can,          true },
  { "canterm",      test_canterm,      true },
  { "cansupply",    test_cansupply,    true },
  { "cdc",          test_cdc,          true },
  { "msc",          test_msc,          true },
  { "gpio",         test_gpio,         true },
  { "tim2",         test_tim2,         true },
  { "eeprom-write", test_eeprom_write, false },
  { "xspi-write",   test_xspi_write,   false },
  { "wdg",          test_wdg,          false }
};

/**
 * @brief  Run one test and print its result line.
 * @param  entry  Test.
 * @return true when the test passed.
 */
static bool run_test(const test_entry_t *entry)
{
  static const char *const text[] = { "PASS", "FAIL", "ERROR" };
  test_result_t result;

  s_detail[0] = '\0';
  result = entry->run();
  out("RESULT %s %s%s%s\r\n", entry->name, text[result], (s_detail[0] != '\0') ? " " : "", s_detail);
  return result == T_PASS;
}

/**
 * @brief  Command "test <name>|all": run one test or the sequence.
 * @param  name  Test name, "all" or NULL.
 * @return None
 */
static void cmd_test(const char *name)
{
  unsigned passed = 0U;
  unsigned count = 0U;

  if (name == NULL)
  {
    out("ERROR usage: test <name>|all\r\n");
    return;
  }
  for (size_t i = 0U; i < (sizeof(s_tests) / sizeof(s_tests[0])); i++)
  {
    bool all = (strcmp(name, "all") == 0) && s_tests[i].in_sequence;

    if (all || (strcmp(name, s_tests[i].name) == 0))
    {
      if (!s_tests[i].in_sequence && !s_authorised && (s_tests[i].run != test_wdg))
      {
        out("RESULT %s ERROR not authorised\r\n", s_tests[i].name);
      }
      else if (run_test(&s_tests[i]))
      {
        passed++;
      }
      else
      {
        /* Counted as not passed. */
      }
      count++;
    }
  }
  if (count == 0U)
  {
    out("ERROR unknown test\r\n");
  }
  else if (strcmp(name, "all") == 0)
  {
    out("SUMMARY passed=%u failed=%u\r\n", passed, count - passed);
  }
  else
  {
    /* Single test: its result line is the answer. */
  }
}

/**
 * @brief  Command "reg <device> rd|wr ...": register access.
 *         "reg mpq <port> rd <reg>", "reg mpq <port> wr <reg> <value>",
 *         "reg pac rd <reg>", "reg phy rd <reg>", "reg mcp rd a|b",
 *         "reg mcp wr a|b <mask> <value>", "reg tca <mask>".
 * @param  args  Rest of the command line.
 * @return None
 */
static void cmd_reg(char *args)
{
  char *save = NULL;
  const char *device = strtok_r(args, " ", &save);
  const char *a = strtok_r(NULL, " ", &save);
  const char *b = strtok_r(NULL, " ", &save);
  const char *c = strtok_r(NULL, " ", &save);
  const char *d = strtok_r(NULL, " ", &save);
  uint32_t n1 = (b != NULL) ? strtoul(b, NULL, 0) : 0U;
  uint32_t n2 = (c != NULL) ? strtoul(c, NULL, 0) : 0U;
  uint32_t n3 = (d != NULL) ? strtoul(d, NULL, 0) : 0U;
  uint16_t word = 0U;
  uint8_t byte = 0U;
  bool ok = false;

  if ((device == NULL) || (a == NULL))
  {
    out("ERROR usage: reg mpq|pac|phy|mcp|tca ...\r\n");
  }
  else if ((strcmp(device, "mpq") == 0) && (b != NULL) && (c != NULL))
  {
    uint32_t port = strtoul(a, NULL, 0);
    bool write = (strcmp(b, "wr") == 0);

    if ((port < 1U) || (port > CFG_PD_PORT_COUNT) || (n2 > MPQ4242_REG_LAST) || (write && (d == NULL)))
    {
      out("ERROR port, register or value\r\n");
    }
    else if (write && !s_authorised)
    {
      out("ERROR not authorised\r\n");
    }
    else if (!port_open((uint8_t)(port - 1U)))
    {
      out("ERROR I2C switch\r\n");
    }
    else
    {
      ok = write ? mpq4242_write_reg((uint8_t)n2, (uint8_t)n3) : true;
      ok = ok && mpq4242_read_reg((uint8_t)n2, &byte);
      port_close();
      out(ok ? "OK reg=0x%02lX value=0x%02X\r\n" : "ERROR no answer (port on?)\r\n", (unsigned long)n2, byte);
    }
  }
  else if ((strcmp(device, "pac") == 0) && (b != NULL))
  {
    ok = pac1720_read_reg((uint8_t)n1, &byte);
    out(ok ? "OK reg=0x%02lX value=0x%02X\r\n" : "ERROR no answer\r\n", (unsigned long)n1, byte);
  }
  else if ((strcmp(device, "phy") == 0) && (b != NULL))
  {
    ok = (n1 < 32U) && mx_phy1_read_reg((uint8_t)n1, &word);
    out(ok ? "OK reg=%lu value=0x%04X\r\n" : "ERROR no answer (run test phy first)\r\n", (unsigned long)n1, word);
  }
  else if ((strcmp(device, "mcp") == 0) && (b != NULL))
  {
    mcp23017_port_t port = ((b[0] == 'b') || (b[0] == 'B')) ? MCP23017_PORT_B : MCP23017_PORT_A;

    if (strcmp(a, "wr") == 0)
    {
      ok = (d != NULL) && mcp23017_write(port, (uint8_t)n2, (uint8_t)n3);
    }
    else
    {
      ok = true;
    }
    ok = ok && mcp23017_read_pins(port, &byte);
    out(ok ? "OK pins=0x%02X\r\n" : "ERROR no answer or arguments\r\n", byte);
  }
  else if (strcmp(device, "tca") == 0)
  {
    ok = bsp_i2c_lock() && tca9548a_select((uint8_t)strtoul(a, NULL, 0));
    bsp_i2c_unlock();
    out(ok ? "OK\r\n" : "ERROR no answer\r\n");
  }
  else
  {
    out("ERROR usage: reg mpq|pac|phy|mcp|tca ...\r\n");
  }
}

/**
 * @brief  Command "meas [count] [period ms]": continuous acquisition of the
 *         supply measurements.
 * @param  args  Rest of the command line.
 * @return None
 */
static void cmd_meas(char *args)
{
  char *save = NULL;
  const char *a = (args != NULL) ? strtok_r(args, " ", &save) : NULL;
  const char *b = (a != NULL) ? strtok_r(NULL, " ", &save) : NULL;
  uint32_t count = (a != NULL) ? strtoul(a, NULL, 0) : 1U;
  uint32_t period = (b != NULL) ? strtoul(b, NULL, 0) : 500U;
  power_mon_data_t data;

  for (uint32_t i = 0U; i < count; i++)
  {
    power_mon_poll();
    power_mon_get(&data);
    out("meas valid=%u vin_mv=%lu input_ma=%ld input_mw=%lu can_ma=%ld vbus_mgmt_mv=%lu ref_mv=%lu pgood=%u\r\n",
        data.valid ? 1U : 0U, (unsigned long)data.vin_mv, (long)data.input_ma, (unsigned long)data.input_mw,
        (long)data.can_ma, (unsigned long)data.vbus_mgmt_mv, (unsigned long)data.ref_mv, data.pgood ? 1U : 0U);
    if ((i + 1U) < count)
    {
      vTaskDelay(pdMS_TO_TICKS(period));
    }
  }
  out("OK\r\n");
}

/**
 * @brief  Command "out <target> <number> <value>": direct output control.
 *         "out gpio <signal> 0|1", "out pd <port> 0|1", "out hb <permille>".
 * @param  args  Rest of the command line.
 * @return None
 */
static void cmd_out(char *args)
{
  char *save = NULL;
  const char *target = (args != NULL) ? strtok_r(args, " ", &save) : NULL;
  const char *a = (target != NULL) ? strtok_r(NULL, " ", &save) : NULL;
  const char *b = (a != NULL) ? strtok_r(NULL, " ", &save) : NULL;
  uint32_t number = (a != NULL) ? strtoul(a, NULL, 0) : 0U;
  bool on = (b != NULL) && (strtoul(b, NULL, 0) != 0U);
  bool ok = false;

  if ((target != NULL) && (strcmp(target, "gpio") == 0) && (b != NULL) && (number < (uint32_t)BSP_SIG_PAC_ALERT))
  {
    bsp_gpio_set((bsp_signal_t)number, on);
    ok = true;
  }
  else if ((target != NULL) && (strcmp(target, "pd") == 0) && (b != NULL) && (number >= 1U) &&
           (number <= CFG_PD_PORT_COUNT))
  {
    uint8_t bit = (uint8_t)(1U << (number - 1U));

    ok = mcp23017_write(MCP23017_PORT_B, bit, on ? bit : 0U);
  }
  else if ((target != NULL) && (strcmp(target, "hb") == 0) && (a != NULL) && (number <= 1000U))
  {
    ok = bsp_heartbeat_init();
    bsp_heartbeat_set(number);
  }
  else
  {
    /* Unknown target or wrong arguments. */
  }
  out(ok ? "OK\r\n" : "ERROR usage: out gpio <signal> 0|1 | out pd <port> 0|1 | out hb <permille>\r\n");
}

/**
 * @brief  Execute one command line.
 * @param  line  Command line; is modified.
 * @return None
 */
static void execute(char *line)
{
  char *save = NULL;
  const char *command = strtok_r(line, " ", &save);
  char *args = strtok_r(NULL, "", &save);

  if (command == NULL)
  {
    return;
  }
  if (strcmp(command, "help") == 0)
  {
    out("info | auth <password> | test <name>|all | reg ... | meas [count] [period ms] | out ... | init | exit\r\n");
    out("tests:");
    for (size_t i = 0U; i < (sizeof(s_tests) / sizeof(s_tests[0])); i++)
    {
      out(" %s", s_tests[i].name);
    }
    out("\r\nOK\r\n");
  }
  else if (strcmp(command, "info") == 0)
  {
    out("OK firmware=test version=%s hardware=%s reset_cause=0x%02lX authorised=%u\r\n", CFG_FW_VERSION_STRING,
        CFG_HW_VERSION, (unsigned long)bsp_reset_cause(), s_authorised ? 1U : 0U);
  }
  else if (strcmp(command, "auth") == 0)
  {
    s_authorised = (args != NULL) && auth_password_is_set() && auth_verify_repeated(args);
    out(s_authorised ? "OK\r\n" : "ERROR wrong password, or no password has been set in the application\r\n");
  }
  else if (strcmp(command, "test") == 0)
  {
    cmd_test((args != NULL) ? strtok_r(args, " ", &save) : NULL);
  }
  else if ((strcmp(command, "reg") == 0) && (args != NULL))
  {
    cmd_reg(args);
  }
  else if (strcmp(command, "meas") == 0)
  {
    cmd_meas(args);
  }
  else if (strcmp(command, "out") == 0)
  {
    cmd_out(args);
  }
  else if (strcmp(command, "init") == 0)
  {
    tca9548a_reset();
    out(expander_init() ? "OK\r\n" : "ERROR port expander or I2C switch does not answer\r\n");
  }
  else if (strcmp(command, "exit") == 0)
  {
    outputs_safe();
    out("OK restarting the application\r\n");
    vTaskDelay(pdMS_TO_TICKS(200U));
    BOOT_REQUEST_WORD = 0U;
    bsp_system_reset();
  }
  else
  {
    out("ERROR unknown command\r\n");
  }
}

/**
 * @brief  USB task: role handling of the controller; notes a mounted stick.
 * @param  argument  Not used.
 * @return None
 */
static void usb_task(void *argument)
{
  (void)argument;
  (void)bsp_usb_clock_sync_start();
  (void)usb_role_start();
  for (;;)
  {
    usb_role_process();
    if (usb_msc_mounted())
    {
      s_stick_seen = true;
    }
    vTaskDelay(pdMS_TO_TICKS(CFG_USB_POLL_PERIOD_MS));
  }
}

/**
 * @brief  Console task: device start-up, then command lines from the USB
 *         serial port.
 * @param  argument  Not used.
 * @return None
 */
static void console_task(void *argument)
{
  static char line[LINE_MAX];
  size_t used = 0U;
  uint8_t rx[32];

  (void)argument;
  if (WATCHDOG_MARK_WORD == WATCHDOG_MARK)
  {
    WATCHDOG_MARK_WORD = 0U;
    s_watchdog_result = ((bsp_reset_cause() & (uint32_t)BSP_RESET_WATCHDOG) != 0U) ? 1U : 2U;
  }
  (void)expander_init();
  outputs_safe();
  (void)auth_load();

  for (;;)
  {
    size_t count = usb_cdc_read(rx, sizeof(rx));

    for (size_t i = 0U; i < count; i++)
    {
      if ((rx[i] == '\r') || (rx[i] == '\n'))
      {
        line[used] = '\0';
        used = 0U;
        execute(line);
      }
      else if (used < (LINE_MAX - 1U))
      {
        line[used] = (char)rx[i];
        used++;
      }
      else
      {
        /* Line too long: the rest is dropped. */
      }
    }
    if (count == 0U)
    {
      vTaskDelay(pdMS_TO_TICKS(10U));
    }
  }
}

/**
 * @brief  Entry of the test firmware, called from main() in place of the
 *         application: create the objects and tasks, start the scheduler.
 * @param  None
 * @return None
 */
void app_main(void)
{
  bsp_system_init();
  bsp_gpio_init();
  bsp_i2c_init();
  bsp_smbus_init();
  bsp_adc_init();
  bsp_can_init();
  w25q_init();
  usb_role_init();
  syslog_init();
  nvm_store_init();
  settings_init();
  auth_init();
  power_mon_init();

  (void)xTaskCreateStatic(usb_task, "usb", CFG_TASK_USB_STACK, NULL, CFG_TASK_USB_PRIO, s_usb_stack, &s_usb_tcb);
  (void)xTaskCreateStatic(console_task, "test", CFG_TASK_TEST_STACK, NULL, CFG_TASK_TEST_PRIO, s_console_stack,
                          &s_console_tcb);
  vTaskStartScheduler();
  for (;;)
  {
  }
}
