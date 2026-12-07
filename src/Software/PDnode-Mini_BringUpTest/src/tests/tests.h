/**
 * @file    tests.h
 * @brief   PDnode-Mini reachability tests.
 *
 * Each test fills a one-line @p detail summary and may add indented extra lines
 * to the report via report_printf().
 */
#ifndef TESTS_H
#define TESTS_H

#include <stddef.h>

#include "report.h"

#define REPORT_INDENT "         "

test_status_t test_mcu(char *detail, size_t len);
test_status_t test_ext_flash(char *detail, size_t len);
test_status_t test_eeprom(char *detail, size_t len);
test_status_t test_mcp23017(char *detail, size_t len);
test_status_t test_tca9548a(char *detail, size_t len);
test_status_t test_pd_ctrl(char *detail, size_t len);
void test_pd_scope_poll(void);
void test_pd_snapshot_poll(void);
void test_pd_power_poll(void);
test_status_t test_pac1720(char *detail, size_t len);
test_status_t test_eth_phy(char *detail, size_t len);
test_status_t test_eth_network(char *detail, size_t len);
test_status_t test_can(char *detail, size_t len);

test_status_t test_analog(char *detail, size_t len);
test_status_t test_pdb_mux(char *detail, size_t len);
test_status_t test_usb_power(char *detail, size_t len);
test_status_t test_controls(char *detail, size_t len);
test_status_t test_usb_cdc(char *detail, size_t len);
void test_usb_live_poll(void);
extern volatile uint32_t g_usb_echo_count;

#endif /* TESTS_H */
