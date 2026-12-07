/*
 * Linker script of the bootloader. Addresses and sizes are passed by the
 * build (firmware/cmake/firmware.cmake) from firmware/CONFIG.h:
 *   __boot_org       start of the bootloader partition
 *   __boot_len       size of the bootloader partition
 *   __boot_info_org  address of the bootloader information
 *   __ram_len        RAM without the boot request word at its end
 */

ENTRY(Reset_Handler)

MEMORY
{
  ROM (rx)  : org = __boot_org, len = __boot_len
  RAM (xrw) : org = 0x20000000, len = __ram_len
}

SECTIONS
{
  .vectors :
  {
    KEEP(*(.vectors))
  } > ROM

  .boot_info __boot_info_org :
  {
    KEEP(*(.boot_info))
  } > ROM

  .text :
  {
    *(.text*)
    *(.rodata*)
    . = ALIGN(4);
  } > ROM

  .ARM.exidx :
  {
    *(.ARM.exidx*)
    *(.ARM.extab*)
    . = ALIGN(4);
  } > ROM

  __boot_data_load = LOADADDR(.data);

  .data :
  {
    __boot_data_start = .;
    *(.data*)
    . = ALIGN(4);
    __boot_data_end = .;
  } > RAM AT > ROM

  .bss (NOLOAD) :
  {
    __boot_bss_start = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    __boot_bss_end = .;
  } > RAM

  __boot_stack_top = ORIGIN(RAM) + LENGTH(RAM);

  ASSERT(SIZEOF(.vectors) == __boot_info_org - __boot_org, "the bootloader information must follow the vector table")
}
