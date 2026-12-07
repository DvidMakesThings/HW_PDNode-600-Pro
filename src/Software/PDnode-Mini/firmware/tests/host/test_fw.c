/**
 * @file    test_fw.c
 * @brief   PC-side test of the firmware update path: fw_update.c, fw_store.c
 *          and fw_install.c on a simulated external flash and a simulated MCU
 *          flash.
 *
 * Command line, as built by run_tests.py:
 *   test_fw <good image> <running firmware binary> <image of another product> <output file>
 * The first three files are read. The fourth one is written: it receives the
 * content of the rollback slot, so that run_tests.py can check it with
 * tools/mkimage.py.
 *
 * This file is compiled with hostmem.h in front of every source, which sends
 * memcpy() to host_memcpy() below.
 *
 * Every check prints one line "PASS <name>" or "FAIL <name>". The exit code
 * is the number of failed checks, or 2 when an input file cannot be opened.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
#include <stddef.h>

#include "CONFIG.h"
#include "fw_update.h"
#include "fw_boot.h"
#include "bsp_flash.h"
#include "bsp_system.h"
#include "w25q128jv.h"
#include "syslog.h"
#include "settings.h"

/** Size of the simulated external flash in bytes. */
#define EXT_SIZE (16u * 1024u * 1024u)

/** Content of the simulated external flash, EXT_SIZE bytes. */
static uint8_t *g_ext;
/** Content of the simulated MCU flash. */
static uint8_t g_mcu[CFG_MCU_FLASH_SIZE];
/** Offset of the application partition in g_mcu. */
#define APP  CFG_PART_APP_OFFSET
/** Value returned by bsp_flash_running_image_size(). */
static uint32_t g_running_size;
/** Number of bsp_system_reset() calls. */
static int g_reset;
/** Bytes the MCU flash still accepts before programming fails; negative = no limit. */
static long g_mcu_budget = -1;
/** Number of bytes programmed into the external flash that needed a bit to change from 0 to 1. */
static int g_nor_violation;
/** Number of rule violations when programming the MCU flash: alignment, range, cell not erased. */
static int g_mcu_violation;
/** Number of settings_save_now() calls. */
static int g_saved;
/** Number of failed checks. */
static int fails;

/**
 * @brief  Translate an address of the MCU flash into the simulated MCU flash.
 * @param  p  Pointer used by the firmware code.
 * @return Pointer into g_mcu when p lies in the MCU flash address range,
 *         otherwise p unchanged.
 */
static const void *xlat(const void *p)
{
  uintptr_t a = (uintptr_t)p;
  return (a >= CFG_MCU_FLASH_BASE && a < CFG_MCU_FLASH_BASE + CFG_MCU_FLASH_SIZE) ? &g_mcu[a - CFG_MCU_FLASH_BASE] : p;
}

/**
 * @brief  Replacement of memcpy() in the sources of this test (see hostmem.h):
 *         a source address inside the MCU flash is read from g_mcu.
 * @param  d  Destination.
 * @param  s  Source, a PC address or an MCU flash address.
 * @param  n  Number of bytes.
 * @return The destination pointer.
 */
void *host_memcpy(void *d, const void *s, size_t n)
{
  return memmove(d, xlat(s), n);
}

/* CRC unit */

/** Running value of the CRC calculation. */
static uint32_t g_crc;

/**
 * @brief  Feed data into the running CRC-32/MPEG-2 calculation (polynomial
 *         0x04C11DB7, no bit reversal).
 * @param  p  Data to process.
 * @param  n  Number of bytes.
 * @return None
 */
static void crc_feed(const uint8_t *p, size_t n)
{
  while (n--)
  {
    g_crc ^= (uint32_t)*p++ << 24;
    for (int i = 0; i < 8; i++)
    {
      g_crc = (g_crc & 0x80000000u) ? (g_crc << 1) ^ 0x04C11DB7u : g_crc << 1;
    }
  }
}

/**
 * @brief  Stand-in for the MCU CRC unit: start a calculation over several
 *         blocks with the initial value 0xFFFFFFFF.
 * @param  None
 * @return true.
 */
bool bsp_crc32_stream_begin(void)
{
  g_crc = 0xFFFFFFFFu;
  return true;
}

/**
 * @brief  Stand-in for the MCU CRC unit: add a block to the calculation.
 * @param  d  Data to process, a PC address or an MCU flash address.
 * @param  n  Number of bytes.
 * @return None
 */
void bsp_crc32_stream_update(const void *d, size_t n)
{
  crc_feed(xlat(d), n);
}

/**
 * @brief  Stand-in for the MCU CRC unit: end a calculation over several
 *         blocks.
 * @param  None
 * @return CRC value.
 */
uint32_t bsp_crc32_stream_end(void)
{
  return g_crc;
}

/**
 * @brief  Stand-in for the MCU CRC unit: CRC-32/MPEG-2 of one block.
 * @param  d  Data to process, a PC address or an MCU flash address.
 * @param  n  Number of bytes.
 * @return CRC value.
 */
uint32_t bsp_crc32(const void *d, size_t n)
{
  bsp_crc32_stream_begin();
  bsp_crc32_stream_update(d, n);
  return g_crc;
}

/* W25Q: NOR behaviour, programming can only clear bits */

/**
 * @brief  Stand-in for the external flash driver: read from the simulated
 *         flash.
 * @param  a  First byte to read.
 * @param  d  Receives the data.
 * @param  n  Number of bytes.
 * @return W25Q_OK, or an error code when the range ends behind the flash.
 */
w25q_status_t w25q_read(uint32_t a, uint8_t *d, size_t n)
{
  if (a + n > EXT_SIZE)
  {
    return 1;
  }
  memcpy(d, &g_ext[a], n);
  return W25Q_OK;
}

/**
 * @brief  Stand-in for the external flash driver: program the simulated flash
 *         the way a NOR flash does, bits can only change from 1 to 0. Every
 *         byte that would need a bit to change from 0 to 1 is counted in
 *         g_nor_violation.
 * @param  a  First byte to program.
 * @param  d  Data to program.
 * @param  n  Number of bytes.
 * @return W25Q_OK, or an error code when the range ends behind the flash.
 */
w25q_status_t w25q_program(uint32_t a, const uint8_t *d, size_t n)
{
  if (a + n > EXT_SIZE)
  {
    return 1;
  }
  for (size_t i = 0; i < n; i++)
  {
    if ((g_ext[a + i] & d[i]) != d[i])
    {
      g_nor_violation++;
    }
    g_ext[a + i] &= d[i];
  }
  return W25Q_OK;
}

/**
 * @brief  Stand-in for the external flash driver: erase a range of the
 *         simulated flash to 0xFF.
 * @param  a  First byte to erase, multiple of 4096.
 * @param  n  Number of bytes, multiple of 4096.
 * @return W25Q_OK, or an error code when address or length is not a multiple
 *         of 4096 or the range ends behind the flash.
 */
w25q_status_t w25q_erase(uint32_t a, size_t n)
{
  if ((a % 4096u) || (n % 4096u) || a + n > EXT_SIZE)
  {
    return 1;
  }
  memset(&g_ext[a], 0xFF, n);
  return W25Q_OK;
}

/* MCU flash */

/**
 * @brief  Stand-in for the MCU flash driver: size of the running firmware.
 * @param  None
 * @return Value set by the test.
 */
uint32_t bsp_flash_running_image_size(void)
{
  return g_running_size;
}

/**
 * @brief  Stand-in for the MCU flash driver: erase the application partition
 *         to 0xFF.
 * @param  None
 * @return true.
 */
bool bsp_flash_app_erase(void)
{
  memset(&g_mcu[APP], 0xFF, CFG_PART_APP_SIZE);
  return true;
}

/**
 * @brief  Stand-in for the MCU flash driver: program the application
 *         partition. Offset and length must be multiples of 16, the data
 *         32-bit aligned and the range inside the partition; otherwise the
 *         call is counted as a violation, as is programming a byte that is
 *         not erased. The call fails without a violation when the budget
 *         g_mcu_budget is used up, which stands for a loss of power.
 * @param  off  Offset from the start of the application partition.
 * @param  d    Data.
 * @param  n    Number of bytes.
 * @return true when the data was programmed.
 */
bool bsp_flash_app_program(uint32_t off, const uint32_t *d, uint32_t n)
{
  if ((off % 16u) || (n % 16u) || ((uintptr_t)d % 4u) || off + n > CFG_PART_APP_SIZE)
  {
    g_mcu_violation++;
    return false;
  }
  if (g_mcu_budget >= 0)
  {
    if ((long)n > g_mcu_budget)
    {
      return false;
    }
    g_mcu_budget -= (long)n;
  }
  for (uint32_t i = 0; i < n; i++)
  {
    if (g_mcu[APP + off + i] != 0xFF)
    {
      g_mcu_violation++;
    }
  }
  memcpy(&g_mcu[APP + off], d, n);
  return true;
}

/**
 * @brief  Stand-in for the MCU reset: count the call. A PC program cannot
 *         restart, so the function returns.
 * @param  None
 * @return None
 */
void bsp_system_reset(void)
{
  g_reset++;
}

/**
 * @brief  Write the image header of a partition of the simulated MCU flash,
 *         as the build does for an image programmed through SWD.
 * @param  offset  Offset of the partition.
 * @param  size    Size of the partition.
 * @param  bytes   Size of the image at the start of the partition.
 * @return None
 */
static void put_descriptor(uint32_t offset, uint32_t size, uint32_t bytes)
{
  fw_image_header_t h;

  memset(&h, 0, sizeof h);
  h.magic = FW_IMAGE_MAGIC;
  h.header_version = FW_IMAGE_HEADER_VERSION;
  h.image_size = bytes;
  h.image_crc = bsp_crc32(&g_mcu[offset], bytes);
  h.fw_version = CFG_FW_VERSION_U32;
  h.load_address = CFG_MCU_FLASH_BASE + offset;
  strncpy(h.product, CFG_DEVICE_NAME, sizeof h.product - 1);
  h.header_crc = bsp_crc32(&h, offsetof(fw_image_header_t, header_crc));
  memcpy(&g_mcu[offset + size - CFG_PART_DESCRIPTOR_BYTES], &h, sizeof h);
}

/**
 * @brief  Stand-in for the configuration service: count the request.
 * @param  None
 * @return None
 */
void settings_save_now(void)
{
  g_saved++;
}

/**
 * @brief  Stand-in for the configuration service: nothing is written.
 * @param  None
 * @return None
 */
void settings_process(void)
{
}

/**
 * @brief  Stand-in for the task supervision: no effect.
 * @param  None
 * @return None
 */
void health_task_alive(void)
{
}

/**
 * @brief  Stand-in for the event log: print the message, indented and with
 *         the prefix "log: ".
 * @param  l  Severity; not printed.
 * @param  f  printf format string, followed by its arguments.
 * @return None
 */
void syslog_write(syslog_level_t l, const char *f, ...)
{
  va_list a;
  va_start(a, f);
  printf("    log: ");
  vprintf(f, a);
  printf("\n");
  va_end(a);
}

/** Evaluate the condition c once, print "PASS <n>" or "FAIL <n>" and count a failure. */
#define CHECK(n, c)                              \
  do                                             \
  {                                              \
    int ok_ = (c) ? 1 : 0;                       \
    printf("%s %s\n", ok_ ? "PASS" : "FAIL", n); \
    if (!ok_)                                    \
    {                                            \
      fails++;                                   \
    }                                            \
  } while (0)

/**
 * @brief  Read a file into memory. The program ends with exit code 2 when the
 *         file cannot be opened.
 * @param  path  File name.
 * @param  size  Receives the file size in bytes.
 * @return Buffer with the file content, allocated with malloc() with 16 spare
 *         bytes behind the content.
 */
static uint8_t *load(const char *path, uint32_t *size)
{
  FILE *f = fopen(path, "rb");
  if (!f)
  {
    printf("cannot open %s\n", path);
    exit(2);
  }
  fseek(f, 0, SEEK_END);
  *size = (uint32_t)ftell(f);
  rewind(f);
  uint8_t *b = malloc(*size + 16);
  fread(b, 1, *size, f);
  fclose(f);
  return b;
}

/**
 * @brief  Pass an image file to the update service the way an upload does:
 *         begin, data in chunks, finish.
 * @param  img    File content.
 * @param  total  File size announced with fw_update_begin().
 * @param  sent   Number of bytes passed to fw_update_write().
 * @param  chunk  Largest number of bytes per fw_update_write() call.
 * @return Result of the first call that failed, otherwise the result of
 *         fw_update_finish().
 */
static fw_result_t upload(const uint8_t *img, uint32_t total, uint32_t sent, uint32_t chunk)
{
  fw_result_t r = fw_update_begin(total);
  if (r != FW_OK)
  {
    return r;
  }
  for (uint32_t off = 0; off < sent;)
  {
    uint32_t c = (sent - off > chunk) ? chunk : sent - off;
    r = fw_update_write(&img[off], c);
    if (r != FW_OK)
    {
      return r;
    }
    off += c;
  }
  return fw_update_finish();
}

/**
 * @brief  Run the checks: reception into the download slot, abort, repeated
 *         upload, installation request with a copy of the running firmware
 *         in the rollback slot, installation by the bootloader including a
 *         loss of power while it copies, rejection of corrupted, truncated,
 *         oversized and foreign images, and installation from the rollback
 *         slot.
 * @param  argc  Number of command line arguments; not checked.
 * @param  argv  argv[1] good image, argv[2] running firmware binary, argv[3]
 *               image of another product, argv[4] file that receives the
 *               content of the rollback slot.
 * @return Number of failed checks.
 */
int main(int argc, char **argv)
{
  uint32_t good_size;
  uint32_t run_size;
  uint32_t wrong_size;
  fwup_status_t st;
  uint32_t ver = 0;
  uint32_t mark_crc = 0;
  uint32_t mark_state = 0;
  uint32_t slot = CFG_FWSTORE_SLOT_SIZE;
  uint8_t *good = load(argv[1], &good_size);
  uint8_t *run = load(argv[2], &run_size);
  uint8_t *wrong = load(argv[3], &wrong_size);

  /* External flash full of old data. */
  g_ext = malloc(EXT_SIZE);
  memset(g_ext, 0x5A, EXT_SIZE);
  /* Bootloader and test firmware partition hold a pattern, the application
     partition the running firmware with its header. The running firmware
     differs from the image in one byte. */
  run[1000] ^= 0xFF;
  memset(g_mcu, 0x33, sizeof g_mcu);
  memset(&g_mcu[APP], 0xFF, CFG_PART_APP_SIZE);
  memcpy(&g_mcu[APP], run, run_size);
  g_running_size = run_size;
  put_descriptor(CFG_PART_APP_OFFSET, CFG_PART_APP_SIZE, (run_size + 15u) & ~15u);
  fw_update_init();

  CHECK("running application is valid for the bootloader",
        fw_boot_image_valid(CFG_PART_APP_OFFSET, CFG_PART_APP_SIZE));
  CHECK("partition without image header is not valid", !fw_boot_image_valid(CFG_PART_TEST_OFFSET, CFG_PART_TEST_SIZE));
  CHECK("bootloader without installation mark starts the application",
        fw_boot_select(true, false) == FW_BOOT_APPLICATION && memcmp(&g_mcu[APP], run, run_size) == 0);
  CHECK("test request without valid test firmware starts the application",
        fw_boot_select(true, true) == FW_BOOT_APPLICATION);
  CHECK("version text holds digits and dots only",
        strspn(CFG_FW_VERSION_STRING, "0123456789.") == strlen(CFG_FW_VERSION_STRING));
  CHECK("file name of the build", fw_store_file_name_matches("PDNMINI_Firmware_v100.bin"));
  CHECK("file name, other case", fw_store_file_name_matches("pdnmini_firmware_V2310.BIN"));
  CHECK("file name without version", !fw_store_file_name_matches("PDNMINI_Firmware_v.bin"));
  CHECK("file name with text as version", !fw_store_file_name_matches("PDNMINI_Firmware_v1a0.bin"));
  CHECK("file name with other ending", !fw_store_file_name_matches("PDNMINI_Firmware_v100.hex"));
  CHECK("file name with text behind", !fw_store_file_name_matches("PDNMINI_Firmware_v100.bin.bak"));
  CHECK("file name with text in front", !fw_store_file_name_matches("xPDNMINI_Firmware_v100.bin"));
  CHECK("old file name", !fw_store_file_name_matches("PDNMINI.BIN"));
  CHECK("empty file name", !fw_store_file_name_matches("") && !fw_store_file_name_matches(NULL));

  CHECK("write without begin", fw_update_write(good, 16) == FW_ERR_SEQUENCE);
  CHECK("begin too large", fw_update_begin(64u + CFG_FW_IMAGE_MAX_BYTES + 1u) == FW_ERR_SIZE);
  CHECK("begin header only", fw_update_begin(64u) == FW_ERR_SIZE);
  CHECK("upload good image (1460-byte chunks)", upload(good, good_size, good_size, 1460) == FW_OK);
  CHECK("download slot equals file", memcmp(&g_ext[CFG_FWSTORE_BASE_ADDR], good, good_size) == 0);
  CHECK("no programming of unerased flash", g_nor_violation == 0);
  CHECK("neighbour slot untouched", g_ext[CFG_FWSTORE_BASE_ADDR + slot] == 0x5A);
  fw_update_get_status(&st);
  CHECK("status idle/ok/100", st.state == FWUP_STATE_IDLE && st.last_result == FW_OK && st.progress == 100);
  CHECK("slot version", fw_update_slot_version(CFG_FWSTORE_SLOT_DOWNLOAD, &ver) && ver == CFG_FW_VERSION_U32);
  CHECK("empty slot has no version", !fw_update_slot_version(CFG_FWSTORE_SLOT_SPARE, &ver));

  CHECK("begin twice is busy", fw_update_begin(good_size) == FW_OK && fw_update_begin(good_size) == FW_ERR_BUSY);
  fw_update_abort();
  fw_update_get_status(&st);
  CHECK("abort returns to idle", st.state == FWUP_STATE_IDLE);
  CHECK("aborted reception leaves no image in the download slot",
        !fw_update_slot_version(CFG_FWSTORE_SLOT_DOWNLOAD, &ver));

  CHECK("upload again over old content (7-byte tail chunks)",
        upload(good, good_size, good_size, 4099) == FW_OK && g_nor_violation == 0);

  CHECK("install request accepted", fw_update_request_install(CFG_FWSTORE_SLOT_DOWNLOAD) == FW_OK);
  fw_update_process();
  CHECK("restart for the bootloader reached once", g_reset == 1 && g_saved == 1);
  CHECK("installation mark written, pending",
        fw_store_mark_read(CFG_FWSTORE_SLOT_DOWNLOAD, &mark_crc, &mark_state) && mark_state == FW_MARK_PENDING);
  CHECK("application does not write the MCU flash", memcmp(&g_mcu[APP], run, run_size) == 0);
  CHECK("rollback slot holds running firmware",
        fw_store_verify(CFG_FWSTORE_SLOT_ROLLBACK, NULL, NULL) == FW_OK &&
        memcmp(&g_ext[CFG_FWSTORE_BASE_ADDR + slot + 64], run, run_size) == 0);
  {
    /* Content of the rollback slot for the check with tools/mkimage.py. */
    FILE *f = fopen(argv[4], "wb");
    fwrite(&g_ext[CFG_FWSTORE_BASE_ADDR + slot], 1, 64 + ((run_size + 15u) & ~15u), f);
    fclose(f);
  }

  /* Bootloader after the restart. The first run loses power while it copies. */
  g_mcu_budget = 65536;
  CHECK("interrupted installation leaves no application that would be started",
        fw_boot_select(true, false) == FW_BOOT_NONE && !fw_boot_image_valid(CFG_PART_APP_OFFSET, CFG_PART_APP_SIZE));
  CHECK("...and the mark stays pending",
        fw_store_mark_read(CFG_FWSTORE_SLOT_DOWNLOAD, &mark_crc, &mark_state) && mark_state == FW_MARK_PENDING);
  g_mcu_budget = -1;
  CHECK("bootloader repeats the installation and starts the application",
        fw_boot_select(true, false) == FW_BOOT_APPLICATION);
  CHECK("application partition equals image",
        memcmp(&g_mcu[APP], good + 64, good_size - 64) == 0 && g_mcu_violation == 0);
  CHECK("bootloader and test firmware partition untouched",
        g_mcu[0] == 0x33 && g_mcu[APP - 1] == 0x33 && g_mcu[CFG_PART_TEST_OFFSET] == 0x33 &&
        g_mcu[CFG_MCU_FLASH_SIZE - 1] == 0x33);
  CHECK("mark holds the result",
        fw_store_mark_read(CFG_FWSTORE_SLOT_DOWNLOAD, &mark_crc, &mark_state) && mark_state == (uint32_t)FW_OK);
  CHECK("bootloader does not install a finished mark again",
        fw_boot_select(true, false) == FW_BOOT_APPLICATION && g_mcu_violation == 0);

  /* Application after the restart. */
  fw_update_init();
  fw_update_process();
  fw_update_get_status(&st);
  CHECK("application reports the result and removes the mark",
        st.last_result == FW_OK && !fw_store_mark_read(CFG_FWSTORE_SLOT_DOWNLOAD, &mark_crc, &mark_state));
  CHECK("staged image still in the download slot", fw_update_slot_version(CFG_FWSTORE_SLOT_DOWNLOAD, &ver));

  good[64 + 200000] ^= 0x01;
  g_reset = 0;
  CHECK("corrupted image rejected", upload(good, good_size, good_size, 1460) == FW_ERR_CRC);
  good[64 + 200000] ^= 0x01;
  fw_update_get_status(&st);
  CHECK("status after rejection", st.state == FWUP_STATE_IDLE && st.last_result == FW_ERR_CRC);
  CHECK("rejected image is not offered for installation", !fw_update_slot_version(CFG_FWSTORE_SLOT_DOWNLOAD, &ver));
  CHECK("install of rejected image refused", fw_update_request_install(CFG_FWSTORE_SLOT_DOWNLOAD) == FW_ERR_HEADER);

  /* An image that was received correctly and is damaged in the flash afterwards. */
  CHECK("upload for the damage test", upload(good, good_size, good_size, 1460) == FW_OK);
  g_ext[CFG_FWSTORE_BASE_ADDR + 64 + 200000] ^= 0x01;
  CHECK("install request of a damaged slot (header intact) accepted",
        fw_update_request_install(CFG_FWSTORE_SLOT_DOWNLOAD) == FW_OK);
  fw_update_process();
  fw_update_get_status(&st);
  CHECK("...fails before the restart, no mark is written",
        g_reset == 0 && st.last_result == FW_ERR_CRC &&
        !fw_store_mark_read(CFG_FWSTORE_SLOT_DOWNLOAD, &mark_crc, &mark_state));

  /* An image that is damaged after the application checked it. */
  g_ext[CFG_FWSTORE_BASE_ADDR + 64 + 200000] ^= 0x01;
  CHECK("install request of the intact image accepted",
        fw_update_request_install(CFG_FWSTORE_SLOT_DOWNLOAD) == FW_OK);
  fw_update_process();
  CHECK("...restart reached", g_reset == 1);
  g_ext[CFG_FWSTORE_BASE_ADDR + 64 + 200000] ^= 0x01;
  CHECK("bootloader refuses the damaged image and keeps the application",
        fw_boot_select(true, false) == FW_BOOT_APPLICATION &&
        memcmp(&g_mcu[APP], good + 64, good_size - 64) == 0 &&
        fw_store_mark_read(CFG_FWSTORE_SLOT_DOWNLOAD, &mark_crc, &mark_state) && mark_state == (uint32_t)FW_ERR_CRC);
  fw_update_init();
  fw_update_process();
  fw_update_get_status(&st);
  CHECK("application reports the refusal", st.last_result == FW_ERR_CRC);
  CHECK("bootloader without external flash starts the application", fw_boot_select(false, false) == FW_BOOT_APPLICATION);

  CHECK("truncated upload rejected", upload(good, good_size, good_size - 1000, 1460) == FW_ERR_SIZE);
  CHECK("more data than announced rejected",
        fw_update_begin(good_size - 16) == FW_OK && fw_update_write(good, good_size - 16) == FW_OK &&
        fw_update_write(good, 16) == FW_ERR_SIZE);
  CHECK("announced size differs from header", upload(good, good_size - 16, good_size - 16, 1460) != FW_OK);
  CHECK("image for another product rejected", upload(wrong, wrong_size, wrong_size, 1460) == FW_ERR_HEADER);
  CHECK("not an image rejected", upload(run, run_size, run_size, 1460) == FW_ERR_HEADER);

  g_reset = 0;
  CHECK("install from rollback slot", fw_update_request_install(CFG_FWSTORE_SLOT_ROLLBACK) == FW_OK);
  fw_update_process();
  CHECK("...restart reached, mark in the rollback slot",
        g_reset == 1 && fw_store_mark_read(CFG_FWSTORE_SLOT_ROLLBACK, &mark_crc, &mark_state) &&
        mark_state == FW_MARK_PENDING);
  CHECK("...bootloader programs the previous firmware",
        fw_boot_select(true, false) == FW_BOOT_APPLICATION &&
        memcmp(&g_mcu[APP], &g_ext[CFG_FWSTORE_BASE_ADDR + slot + 64], run_size) == 0 && g_mcu_violation == 0 &&
        fw_store_mark_read(CFG_FWSTORE_SLOT_ROLLBACK, &mark_crc, &mark_state) && mark_state == (uint32_t)FW_OK);

  /* Test firmware with a valid header. */
  memcpy(&g_mcu[CFG_PART_TEST_OFFSET], run, 4096);
  g_mcu[CFG_PART_TEST_OFFSET + 4] = 0x01;
  g_mcu[CFG_PART_TEST_OFFSET + 5] = 0x84;
  g_mcu[CFG_PART_TEST_OFFSET + 6] = 0x0D;
  g_mcu[CFG_PART_TEST_OFFSET + 7] = 0x08;
  put_descriptor(CFG_PART_TEST_OFFSET, CFG_PART_TEST_SIZE, 4096);
  CHECK("test request starts a valid test firmware", fw_boot_select(true, true) == FW_BOOT_TEST);
  CHECK("without request the application is started", fw_boot_select(true, false) == FW_BOOT_APPLICATION);
  g_mcu[APP + 2000] ^= 0x01;
  CHECK("damaged application is not started, test firmware instead", fw_boot_select(true, false) == FW_BOOT_TEST);
  g_mcu[APP + 2000] ^= 0x01;
  CHECK("invalid slot number", fw_update_request_install(CFG_FWSTORE_SLOT_COUNT) == FW_ERR_PARAM);
  printf("failures: %d\n", fails);
  return fails;
}
