/**
 * @file    test_mcu.c
 * @brief   STM32C5A3VGT6 self identification (the code running at all proves SWD programming).
 */
#include "tests.h"

#include <stdbool.h>

#include "CONFIG.h"
#include "stm32_hal.h"

test_status_t test_mcu(char *detail, size_t len)
{
  uint32_t idcode   = DBGMCU->IDCODE;
  uint32_t dev_id   = idcode & DBGMCU_IDCODE_DEV_ID_Msk;
  uint32_t rev_id   = (idcode & DBGMCU_IDCODE_REV_ID_Msk) >> DBGMCU_IDCODE_REV_ID_Pos;
  uint32_t flash_kb = *(const volatile uint16_t *)FLASHSIZE_BASE;
  uint32_t sysclk   = HAL_RCC_GetSYSCLKFreq();
  bool     debugger = (DCB->DHCSR & DCB_DHCSR_C_DEBUGEN_Msk) != 0U;

  fmt_snprintf(detail, len, "DEV_ID=0x%03lX REV=0x%04lX Flash=%luKB SYSCLK=%luMHz", dev_id, rev_id, flash_kb,
               sysclk / 1000000UL);

  report_printf(REPORT_INDENT "UID=%08lX%08lX%08lX  SWD debugger attached: %s\r\n", LL_GetUID_Word2(),
                LL_GetUID_Word1(), LL_GetUID_Word0(), debugger ? "yes" : "no");

  if ((flash_kb != CFG_MCU_EXPECTED_FLASH_KB) || (sysclk != CFG_SYSCLK_HZ) || (dev_id == 0U))
  {
    return TEST_FAIL;
  }
  return TEST_PASS;
}
