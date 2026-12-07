/**
 * @file    boot.c
 * @brief   Bootloader: firmware selection, validation and installation.
 *
 * The bootloader occupies the first partition of the MCU flash. After a
 * reset it
 *  - starts the test firmware, when the application left the request
 *    CFG_BOOT_REQUEST_TEST in the boot request word and the test firmware
 *    is valid; the request is cleared first;
 *  - installs the image of a firmware store slot that carries a pending
 *    installation mark into the application partition;
 *  - starts the application, when it is valid;
 *  - starts the test firmware, when the application is not valid;
 *  - stops, when no image is valid.
 * The work is done by services/fw_update/fw_boot.c.
 *
 * The bootloader is linked from the objects of the application and uses its
 * drivers: generated clock, flash, CRC and XSPI1 initialisation, W25Q128JV
 * driver, firmware store. It runs without the RTOS and without interrupts;
 * the HAL time base is taken from the SysTick counter by polling.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "CONFIG.h"
#include "fw_boot.h"
#include "mx_hal_def.h"
#include "w25q128jv.h"

/** Boot request word, kept over a reset. */
#define REQUEST    (*(volatile uint32_t *)CFG_BOOT_REQUEST_ADDR)

/** Entry in the vector table. */
typedef void (*handler_t)(void);

extern uint32_t __boot_stack_top;   /**< End of the RAM used by the images, from the linker script. */
extern uint32_t __boot_data_load;   /**< Initial values of the data in the flash, from the linker script. */
extern uint32_t __boot_data_start;  /**< Start of the data in the RAM, from the linker script. */
extern uint32_t __boot_data_end;    /**< End of the data in the RAM, from the linker script. */
extern uint32_t __boot_bss_start;   /**< Start of the zero-initialised data, from the linker script. */
extern uint32_t __boot_bss_end;     /**< End of the zero-initialised data, from the linker script. */

/**
 * @brief  Entry after a reset.
 * @param  None
 * @return None
 */
void Reset_Handler(void);

/**
 * @brief  Stop: no image to start, or an exception in the bootloader.
 * @param  None
 * @return None
 */
void Default_Handler(void);

/** Vector table of the bootloader. No interrupt is enabled. */
__attribute__((section(".vectors"), used))
static const handler_t s_vectors[16] =
{
  (handler_t)&__boot_stack_top, Reset_Handler,   Default_Handler, Default_Handler,
  Default_Handler,              Default_Handler, Default_Handler, Default_Handler,
  Default_Handler,              Default_Handler, Default_Handler, Default_Handler,
  Default_Handler,              Default_Handler, Default_Handler, Default_Handler
};

/** Bootloader information at CFG_BOOT_INFO_OFFSET, read by the application. */
__attribute__((section(".boot_info"), used))
static const uint32_t s_info[2] =
{
  CFG_BOOT_INFO_MAGIC,
  ((uint32_t)CFG_BOOT_VERSION_MAJOR << 16) | ((uint32_t)CFG_BOOT_VERSION_MINOR << 8) | (uint32_t)CFG_BOOT_VERSION_PATCH
};

static uint32_t s_tick; /**< HAL time base in milliseconds. */

/**
 * @brief  HAL time base without interrupt: SysTick counts one millisecond
 *         per period, HAL_GetTick() counts the periods.
 * @param  tick_freq      Not used, the time base is 1 kHz.
 * @param  tick_priority  Not used.
 * @return HAL_OK.
 */
hal_status_t HAL_InitTick(hal_tick_freq_t tick_freq, uint32_t tick_priority)
{
  (void)tick_freq;
  (void)tick_priority;
  SysTick->CTRL = 0U;
  SysTick->LOAD = (SystemCoreClock / 1000U) - 1U;
  SysTick->VAL = 0U;
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
  return HAL_OK;
}

/**
 * @brief  HAL time base. Has to be called at least once per millisecond to
 *         count every period; the wait loops of the drivers do that.
 * @param  None
 * @return Milliseconds since the initialisation.
 */
uint32_t HAL_GetTick(void)
{
  if ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) != 0U)
  {
    s_tick++;
  }
  return s_tick;
}

/**
 * @brief  Stop: no image to start, or an exception in the bootloader.
 * @param  None
 * @return None
 */
void Default_Handler(void)
{
  for (;;)
  {
  }
}

/**
 * @brief  Start an image: vector table, stack pointer, reset vector.
 * @param  base  Start of the partition that holds the image.
 * @return None
 */
static void image_start(uint32_t base)
{
  const uint32_t *vectors = (const uint32_t *)base;
  uint32_t stack = vectors[0];
  uint32_t entry = vectors[1];

  __set_BASEPRI(0U);
  SCB->VTOR = base;
  __asm volatile("msr msp, %0\n bx %1" : : "r" (stack), "r" (entry));
}

/**
 * @brief  Bootloader after the C environment is set up: initialise the
 *         hardware it uses, select the image, release the hardware and
 *         start the image.
 * @param  None
 * @return None
 */
static void boot_main(void)
{
  bool requested = (REQUEST == CFG_BOOT_REQUEST_TEST);
  fw_boot_target_t target = FW_BOOT_NONE;
  bool store;

  if (requested)
  {
    REQUEST = 0U;
  }
  if ((HAL_Init() == HAL_OK) && (mx_rcc_init() == SYSTEM_OK) && (mx_flash_init() != NULL) &&
      (mx_crc_init() != NULL))
  {
    store = (mx_xspi1_init() != NULL);
    if (store)
    {
      w25q_init();
      store = (w25q_probe(NULL) == W25Q_OK);
    }
    target = fw_boot_select(store, requested);
    mx_xspi1_deinit();
    mx_crc_deinit();
  }
  SysTick->CTRL = 0U;
  if (target == FW_BOOT_APPLICATION)
  {
    image_start(CFG_MCU_FLASH_BASE + CFG_PART_APP_OFFSET);
  }
  if (target == FW_BOOT_TEST)
  {
    image_start(CFG_MCU_FLASH_BASE + CFG_PART_TEST_OFFSET);
  }
  Default_Handler();
}

/**
 * @brief  Entry after a reset: FPU access, initial values of the data, zero
 *         the rest, then the bootloader.
 * @param  None
 * @return None
 */
void Reset_Handler(void)
{
  SCB->CPACR |= (0xFUL << 20U);
  (void)memcpy(&__boot_data_start, &__boot_data_load,
               (size_t)((uint8_t *)&__boot_data_end - (uint8_t *)&__boot_data_start));
  (void)memset(&__boot_bss_start, 0, (size_t)((uint8_t *)&__boot_bss_end - (uint8_t *)&__boot_bss_start));
  boot_main();
}
