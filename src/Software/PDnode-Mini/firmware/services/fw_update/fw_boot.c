/**
 * @file    fw_boot.c
 * @brief   Bootloader functions: validation of the images in the MCU flash,
 *          installation from the firmware store, selection of the image to
 *          start.
 */

#include "fw_boot.h"

#include <stddef.h>
#include <string.h>

#include "CONFIG.h"
#include "bsp_flash.h"
#include "bsp_system.h"

/** Copy buffer, 32-bit aligned as required by the flash driver. */
static uint32_t s_buffer[CFG_FWUP_BUFFER_BYTES / 4U];

/**
 * @brief  Checksum of a range of the MCU flash.
 * @param  address  First address.
 * @param  size     Number of bytes.
 * @return CRC value.
 */
static uint32_t flash_crc(uint32_t address, uint32_t size)
{
  uint32_t done = 0U;

  if (!bsp_crc32_stream_begin())
  {
    return 0U;
  }
  while (done < size)
  {
    uint32_t chunk = size - done;

    if (chunk > sizeof(s_buffer))
    {
      chunk = sizeof(s_buffer);
    }
    (void)memcpy(s_buffer, (const void *)(address + done), chunk);
    bsp_crc32_stream_update(s_buffer, chunk);
    done += chunk;
  }
  return bsp_crc32_stream_end();
}

/**
 * @brief  Check the image of a partition against the image header stored in
 *         the last CFG_PART_DESCRIPTOR_BYTES of the partition.
 * @param  offset  Offset of the partition from the start of the MCU flash.
 * @param  size    Size of the partition.
 * @return true when the header is valid, belongs to this partition, the
 *         checksum of the image matches and the vector table is plausible.
 */
bool fw_boot_image_valid(uint32_t offset, uint32_t size)
{
  uint32_t base = CFG_MCU_FLASH_BASE + offset;
  fw_image_header_t header;
  uint32_t vectors[2];

  (void)memcpy(&header, (const void *)(base + size - CFG_PART_DESCRIPTOR_BYTES), sizeof(header));
  if ((header.magic != FW_IMAGE_MAGIC) || (header.header_version != FW_IMAGE_HEADER_VERSION) ||
      (bsp_crc32(&header, offsetof(fw_image_header_t, header_crc)) != header.header_crc) ||
      (header.load_address != base) || (header.image_size == 0U) ||
      (header.image_size > (size - CFG_PART_DESCRIPTOR_BYTES)))
  {
    return false;
  }
  (void)memcpy(vectors, (const void *)base, sizeof(vectors));
  if (((vectors[0] & 3U) != 0U) || (vectors[0] <= CFG_MCU_RAM_BASE) ||
      (vectors[0] > (CFG_MCU_RAM_BASE + CFG_MCU_RAM_SIZE)) || ((vectors[1] & 1U) == 0U) ||
      (vectors[1] <= base) || (vectors[1] >= (base + header.image_size)))
  {
    return false;
  }
  return flash_crc(base, header.image_size) == header.image_crc;
}

/**
 * @brief  Install the image of a slot into the application partition.
 *
 * Sequence:
 *  -# check the image in the slot against its header and checksum,
 *  -# erase the application partition,
 *  -# copy the image,
 *  -# compare the checksum of the application partition with the header,
 *  -# write the header to the end of the partition, which marks the
 *     application as complete.
 *
 * @param  slot       Slot number.
 * @param  image_crc  Checksum of the image the installation was requested
 *                    for; another image in the slot is refused.
 * @return ::FW_OK or the error of the step that failed.
 */
fw_result_t fw_boot_install(uint8_t slot, uint32_t image_crc)
{
  fw_image_header_t header;
  fw_result_t result = fw_store_verify(slot, &header, NULL);
  uint32_t done = 0U;

  if (result != FW_OK)
  {
    return result;
  }
  if (header.image_crc != image_crc)
  {
    return FW_ERR_CRC;
  }
  if (!bsp_flash_app_erase())
  {
    return FW_ERR_MCU_FLASH;
  }
  while (done < header.image_size)
  {
    uint32_t chunk = header.image_size - done;

    if (chunk > sizeof(s_buffer))
    {
      chunk = sizeof(s_buffer);
    }
    result = fw_store_read(slot, FW_IMAGE_HEADER_SIZE + done, (uint8_t *)s_buffer, chunk);
    if (result != FW_OK)
    {
      return result;
    }
    if (!bsp_flash_app_program(done, s_buffer, chunk))
    {
      return FW_ERR_MCU_FLASH;
    }
    done += chunk;
  }
  if (flash_crc(CFG_FW_LOAD_ADDRESS, header.image_size) != header.image_crc)
  {
    return FW_ERR_VERIFY;
  }
  (void)memcpy(s_buffer, &header, sizeof(header));
  if (!bsp_flash_app_program(CFG_PART_APP_SIZE - CFG_PART_DESCRIPTOR_BYTES, s_buffer, sizeof(header)))
  {
    return FW_ERR_MCU_FLASH;
  }
  return fw_boot_image_valid(CFG_PART_APP_OFFSET, CFG_PART_APP_SIZE) ? FW_OK : FW_ERR_VERIFY;
}

/**
 * @brief  Carry out the installation of the first slot that holds a pending
 *         installation mark. The result is written to the mark, except when
 *         the installation failed after the application partition was
 *         erased: the mark then stays pending and the installation is
 *         repeated after the next reset.
 * @param  None
 * @return None
 */
static void install_pending(void)
{
  for (uint8_t slot = 0U; slot < CFG_FWSTORE_SLOT_COUNT; slot++)
  {
    uint32_t image_crc;
    uint32_t state;

    if (fw_store_mark_read(slot, &image_crc, &state) && (state == FW_MARK_PENDING))
    {
      fw_result_t result = FW_ERR_MCU_FLASH;

      for (uint32_t attempt = 0U; (attempt < CFG_BOOT_INSTALL_ATTEMPTS) && (result != FW_OK); attempt++)
      {
        result = fw_boot_install(slot, image_crc);
      }
      if ((result == FW_OK) || fw_boot_image_valid(CFG_PART_APP_OFFSET, CFG_PART_APP_SIZE))
      {
        (void)fw_store_mark_result(slot, result);
      }
      return;
    }
  }
}

/**
 * @brief  Carry out a pending installation and select the image to start.
 * @param  store_present   true when the external flash can be used.
 * @param  test_requested  true when the application asked for the test
 *                         firmware.
 * @return Image to start.
 */
fw_boot_target_t fw_boot_select(bool store_present, bool test_requested)
{
  bool test = fw_boot_image_valid(CFG_PART_TEST_OFFSET, CFG_PART_TEST_SIZE);

  if (test_requested && test)
  {
    return FW_BOOT_TEST;
  }
  if (store_present)
  {
    install_pending();
  }
  if (fw_boot_image_valid(CFG_PART_APP_OFFSET, CFG_PART_APP_SIZE))
  {
    return FW_BOOT_APPLICATION;
  }
  return test ? FW_BOOT_TEST : FW_BOOT_NONE;
}
