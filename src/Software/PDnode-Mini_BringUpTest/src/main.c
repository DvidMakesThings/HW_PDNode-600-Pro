/**
 * @file    main.c
 * @brief   PDnode-Mini bring-up test: checks that the board is alive and every listed
 *          peripheral is reachable, then reports over USB CDC (USB-C management port).
 *
 * Open the virtual COM port with any terminal: the report is printed when the port is
 * opened (DTR asserted). Press 'r' to re-run all tests. Results are also kept in
 * g_test_results[] for inspection with the debugger.
 */
#include <stdbool.h>

#include "CONFIG.h"
#include "board.h"
#include "report.h"
#include "tests.h"
#include "usb_cdc.h"

typedef test_status_t (*test_fn_t)(char *detail, size_t len);

typedef struct
{
  const char *name;
  test_fn_t   fn;
  bool        enabled;
} test_entry_t;

static const test_entry_t s_tests[] = {
  { "MCU      STM32C5A3VGT6 (SWD)",        test_mcu,       CFG_TEST_MCU_ENABLE },
  { "FLASH    W25Q128JV (XSPI1)",          test_ext_flash, CFG_TEST_EXT_FLASH_ENABLE },
  { "EEPROM   AT24C256C (I2C1)",           test_eeprom,    CFG_TEST_EEPROM_ENABLE },
  { "GPIOEXP  MCP23017 (I2C1)",            test_mcp23017,  CFG_TEST_MCP23017_ENABLE },
  { "I2CMUX   TCA9548A (I2C1)",            test_tca9548a,  CFG_TEST_TCA9548A_ENABLE },
  { "USB-PD   MPQ4242 (TCA channels)", test_pd_ctrl,   CFG_TEST_PD_CTRL_ENABLE },
  { "PWRMON   PAC1720 (I2C2/SMBus)",       test_pac1720,   CFG_TEST_PAC1720_ENABLE },
  { "ETHPHY   KSZ8081RNA (RMII/MDIO)",     test_eth_phy,   CFG_TEST_ETH_PHY_ENABLE },
  { "ETHNET   gateway / RMII data",        test_eth_network, CFG_TEST_ETH_PHY_ENABLE && CFG_ETH_REQUIRE_GATEWAY },
  { "CAN      TCAN1044A (FDCAN1)",         test_can,       CFG_TEST_CAN_ENABLE },
  { "ADC      voltages / CAN supply",      test_analog,    CFG_TEST_ANALOG_ENABLE },
  { "PDBMUX   CD74HC4067 (MCP port A)",    test_pdb_mux,   CFG_TEST_PDB_MUX_ENABLE },
  { "USBPOWER AP22653 / PAC1720",          test_usb_power, CFG_TEST_USB_POWER_ENABLE },
  { "SIGNALS  PGOOD / TERM / HEARTBEAT",   test_controls,  CFG_TEST_CONTROL_ENABLE },
  { "USB-CDC  management connection",     test_usb_cdc,   CFG_TEST_USB_CDC_ENABLE },
};

#define TEST_COUNT (sizeof(s_tests) / sizeof(s_tests[0]))

test_result_t     g_test_results[TEST_COUNT];
volatile uint32_t g_test_run_count;
volatile uint32_t g_test_fail_count;

static const char *status_tag(test_status_t st)
{
  switch (st)
  {
    case TEST_PASS: return "[PASS]";
    case TEST_FAIL: return "[FAIL]";
    default:        return "[SKIP]";
  }
}

static void run_all_tests(void)
{
  uint32_t pass = 0U;
  uint32_t fail = 0U;
  uint32_t skip = 0U;

  report_clear();
  report_printf("\r\n==================================================================\r\n");
  report_printf(" %s v%s  -  %s\r\n", CFG_FW_NAME, CFG_FW_VERSION, CFG_BOARD_NAME);
  report_printf(" build %s %s, run #%lu, uptime %lu ms, CRS sync %s\r\n", __DATE__, __TIME__,
                g_test_run_count + 1U, HAL_GetTick(), cdc_crs_synced() ? "OK" : "pending");
  report_printf("==================================================================\r\n");

  for (size_t i = 0; i < TEST_COUNT; i++)
  {
    test_result_t *r = &g_test_results[i];

    r->name      = s_tests[i].name;
    r->detail[0] = '\0';

    report_capture_begin();
    if (s_tests[i].enabled)
    {
      r->status = s_tests[i].fn(r->detail, sizeof(r->detail));
    }
    else
    {
      r->status = TEST_SKIP;
      fmt_snprintf(r->detail, sizeof(r->detail), "disabled in CONFIG.h");
    }
    report_capture_end();

    report_printf("%s %-36s %s\r\n", status_tag(r->status), r->name, r->detail);
    report_capture_flush();

    pass += (r->status == TEST_PASS) ? 1U : 0U;
    fail += (r->status == TEST_FAIL) ? 1U : 0U;
    skip += (r->status == TEST_SKIP) ? 1U : 0U;
  }

  report_printf("------------------------------------------------------------------\r\n");
  report_printf(" RESULT: %lu PASS, %lu FAIL, %lu SKIP  =>  %s\r\n", pass, fail, skip,
                (fail == 0U) ? "CHECKS PASSED (see coverage notes)" : "CHECKS FAILED");
  report_printf(" Press '%c' to re-run.\r\n\r\n", CFG_CONSOLE_RERUN_KEY);

  g_test_fail_count = fail;
  g_test_run_count++;
}

static void send_report(void)
{
  (void)cdc_write(report_text(), report_length());
}

int main(void)
{
  if (!board_init())
  {
    for (;;)
    {
    }
  }

  (void)cdc_init();
  run_all_tests();

  bool was_open = false;
  for (;;)
  {
    test_usb_live_poll();
    test_pd_snapshot_poll();
    test_pd_power_poll();
    test_pd_scope_poll();
    bool open = cdc_is_open();
    if (open && !was_open)
    {
      HAL_Delay(50); /* let the terminal finish opening the port */
      send_report();
    }
    was_open = open;

    int c = cdc_getc();
    if (c == 'e') { cdc_write_str("CDC_ECHO_OK\r\n"); g_usb_echo_count++; }
    if ((c == CFG_CONSOLE_RERUN_KEY) || (c == (CFG_CONSOLE_RERUN_KEY - 'a' + 'A')))
    {
      cdc_write_str("\r\nRunning tests...\r\n");
      run_all_tests();
      send_report();
    }
  }
}
