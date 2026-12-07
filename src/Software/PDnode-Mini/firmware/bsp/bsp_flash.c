/**
 * @file    bsp_flash.c
 * @brief   Board support: MCU flash access for the firmware installation.
 *
 * Programming uses the HAL2 flash driver as configured by STM32CubeMX2
 * (quad-word programming). The generated HAL configuration does not enable
 * the HAL erase services (USE_HAL_FLASH_ERASE_PAGE = 0), therefore pages are
 * erased with the LL flash functions, following the sequence of the HAL
 * driver. The flash controller addresses a page by bank and page number;
 * the application partition extends over both banks.
 */

#include "bsp_flash.h"

#include "CONFIG.h"
#include "bsp_system.h"
#include "mx_flash.h"
#include <string.h>

#include "mx_hal_def.h"
#include "stm32c5xx_ll_flash.h"

/* Linker symbols of the running image. */
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;

/** Image header of this image. The linker script places the section in the
 *  last CFG_PART_DESCRIPTOR_BYTES of the partition; the build writes the
 *  header into it after linking (tools/mkimage.py). */
__attribute__((section(".pdnm_descriptor"), used))
static const uint8_t s_descriptor[CFG_PART_DESCRIPTOR_BYTES] = { [0 ... (CFG_PART_DESCRIPTOR_BYTES - 1U)] = 0xFFU };

/** Pages of one bank. */
#define PAGES_PER_BANK (CFG_MCU_FLASH_BANK_SIZE / CFG_MCU_FLASH_PAGE_SIZE)

/**
 * @brief  Wait until the flash controller is idle and check its error flags.
 * @param  timeout_ms  Longest time to wait.
 * @return true when the operation ended without error.
 */
static bool flash_wait(uint32_t timeout_ms)
{
  uint32_t start = bsp_millis();

  while (LL_FLASH_IsActiveFlag(FLASH, LL_FLASH_FLAG_STATUS_ALL) != 0U)
  {
    if ((bsp_millis() - start) > timeout_ms)
    {
      return false;
    }
  }
  if (LL_FLASH_ReadFlag(FLASH, LL_FLASH_FLAG_ERRORS_ALL) != 0U)
  {
    LL_FLASH_ClearFlag(FLASH, LL_FLASH_FLAG_ERRORS_ALL);
    return false;
  }
  LL_FLASH_ClearFlag_EOP(FLASH);
  return true;
}

/**
 * @brief  Size of the running firmware in the flash: code, constants and the
 *         initial values of the data.
 * @param  None
 * @return Number of bytes from the start of the partition the firmware runs
 *         from.
 */
uint32_t bsp_flash_running_image_size(void)
{
  uint32_t end = (uint32_t)&_sidata + ((uint32_t)&_edata - (uint32_t)&_sdata);

  return end - CFG_FW_LOAD_ADDRESS;
}

/**
 * @brief  Erase the application partition.
 * @param  None
 * @return true on success.
 */
bool bsp_flash_app_erase(void)
{
  uint32_t first = CFG_PART_APP_OFFSET / CFG_MCU_FLASH_PAGE_SIZE;
  uint32_t pages = CFG_PART_APP_SIZE / CFG_MCU_FLASH_PAGE_SIZE;
  bool ok = true;

  if (HAL_FLASH_ITF_Unlock(HAL_FLASH) != HAL_OK)
  {
    return false;
  }
  LL_FLASH_ClearFlag(FLASH, LL_FLASH_FLAG_ERRORS_ALL);
  for (uint32_t index = first; ok && (index < (first + pages)); index++)
  {
    uint32_t bank = (index < PAGES_PER_BANK) ? LL_FLASH_ERASE_BANK_1 : LL_FLASH_ERASE_BANK_2;

    ok = flash_wait(CFG_MCU_FLASH_PAGE_ERASE_MS);
    if (ok)
    {
      LL_FLASH_StartErasePage(FLASH, bank, LL_FLASH_ERASE_USER_AREA, index % PAGES_PER_BANK);
      ok = flash_wait(CFG_MCU_FLASH_PAGE_ERASE_MS);
    }
  }
  LL_FLASH_DisablePageErase(FLASH);
  (void)HAL_FLASH_ITF_Lock(HAL_FLASH);
  return ok;
}

/**
 * @brief  Program data into the application partition. The range has to be
 *         erased.
 * @param  offset  Offset from the start of the partition, a multiple of
 *                 CFG_MCU_FLASH_PROGRAM_UNIT.
 * @param  data    Data, 32-bit aligned.
 * @param  len     Number of bytes, a multiple of CFG_MCU_FLASH_PROGRAM_UNIT.
 * @return true on success.
 */
bool bsp_flash_app_program(uint32_t offset, const uint32_t *data, uint32_t len)
{
  bool ok;

  if ((data == NULL) || (len == 0U) || ((offset % CFG_MCU_FLASH_PROGRAM_UNIT) != 0U) ||
      ((len % CFG_MCU_FLASH_PROGRAM_UNIT) != 0U) || (offset >= CFG_PART_APP_SIZE) ||
      (len > (CFG_PART_APP_SIZE - offset)))
  {
    return false;
  }
  if (HAL_FLASH_ITF_Unlock(HAL_FLASH) != HAL_OK)
  {
    return false;
  }
  ok = (HAL_FLASH_ProgramByAddr(mx_flash_gethandle(), CFG_FW_LOAD_ADDRESS + offset, data, len, HAL_MAX_DELAY) ==
        HAL_OK);
  (void)HAL_FLASH_ITF_Lock(HAL_FLASH);
  return ok;
}

/**
 * @brief  Read the version of the bootloader from its partition.
 * @param  version  Receives the version as 0x00MMmmpp.
 * @return true when the partition holds a bootloader with version
 *         information.
 */
bool bsp_flash_boot_version(uint32_t *version)
{
  uint32_t info[2];

  (void)memcpy(info, (const void *)(CFG_MCU_FLASH_BASE + CFG_PART_BOOT_OFFSET + CFG_BOOT_INFO_OFFSET), sizeof(info));
  if ((version == NULL) || (info[0] != CFG_BOOT_INFO_MAGIC))
  {
    return false;
  }
  *version = info[1];
  return true;
}
