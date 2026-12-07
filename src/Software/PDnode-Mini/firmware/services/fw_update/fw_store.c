/**
 * @file    fw_store.c
 * @brief   Firmware image store on the W25Q128JV.
 *
 * The functions use one work buffer and are therefore not re-entrant. They
 * are only called by the firmware update service, which allows a single
 * operation at a time.
 */

#include "fw_store.h"

#include <stddef.h>
#include <string.h>

#include "CONFIG.h"
#include "bsp_flash.h"
#include "bsp_system.h"
#include "w25q128jv.h"

/** Work buffer for copying and checking, 32-bit aligned. */
static uint32_t s_buffer[CFG_FWUP_BUFFER_BYTES / 4U];

/** Offset of the installation mark in a slot: the last sector. */
#define MARK_OFFSET (CFG_FWSTORE_SLOT_SIZE - CFG_W25Q_SECTOR_BYTES)

/**
 * @brief  Address of a slot offset in the external flash.
 * @param  slot    Slot number.
 * @param  offset  Offset in the slot.
 * @return Flash address.
 */
static uint32_t slot_address(uint8_t slot, uint32_t offset)
{
  return CFG_FWSTORE_BASE_ADDR + ((uint32_t)slot * CFG_FWSTORE_SLOT_SIZE) + offset;
}

/**
 * @brief  Check a slot number and a range inside the slot.
 * @param  slot    Slot number.
 * @param  offset  Offset in the slot.
 * @param  len     Number of bytes.
 * @return true when the range lies inside the slot.
 */
static bool range_ok(uint8_t slot, uint32_t offset, uint32_t len)
{
  return (slot < CFG_FWSTORE_SLOT_COUNT) && (offset <= CFG_FWSTORE_SLOT_SIZE) &&
         (len <= (CFG_FWSTORE_SLOT_SIZE - offset));
}

/**
 * @brief  Convert an ASCII letter to lower case.
 * @param  c  Character.
 * @return Lower-case letter, or the character itself.
 */
static char lower(char c)
{
  return ((c >= 'A') && (c <= 'Z')) ? (char)(c + ('a' - 'A')) : c;
}

/**
 * @brief  Tell whether a file name follows CFG_FWUP_USB_FILE_NAME. The '*' of
 *         the pattern stands for one or more decimal digits (the version);
 *         letters are compared without regard to case.
 * @param  name  File name without path.
 * @return true when the name matches the pattern.
 */
bool fw_store_file_name_matches(const char *name)
{
  const char *pattern = CFG_FWUP_USB_FILE_NAME;
  uint32_t digits = 0U;

  if (name == NULL)
  {
    return false;
  }
  while ((*pattern != '\0') && (*pattern != '*'))
  {
    if (lower(*name) != lower(*pattern))
    {
      return false;
    }
    name++;
    pattern++;
  }
  if (*pattern == '*')
  {
    pattern++;
    while ((*name >= '0') && (*name <= '9'))
    {
      name++;
      digits++;
    }
    if (digits == 0U)
    {
      return false;
    }
  }
  while (*pattern != '\0')
  {
    if (lower(*name) != lower(*pattern))
    {
      return false;
    }
    name++;
    pattern++;
  }
  return *name == '\0';
}

/**
 * @brief  Check a header: magic, version, checksum, product, load address and
 *         image size.
 * @param  header  Header to check.
 * @return ::FW_OK, ::FW_ERR_HEADER or ::FW_ERR_SIZE.
 */
fw_result_t fw_store_check_header(const fw_image_header_t *header)
{
  char product[FW_IMAGE_PRODUCT_MAX];

  if (header == NULL)
  {
    return FW_ERR_PARAM;
  }
  (void)memset(product, 0, sizeof(product));
  (void)strncpy(product, CFG_DEVICE_NAME, sizeof(product) - 1U);

  if ((header->magic != FW_IMAGE_MAGIC) || (header->header_version != FW_IMAGE_HEADER_VERSION) ||
      (bsp_crc32(header, offsetof(fw_image_header_t, header_crc)) != header->header_crc) ||
      (memcmp(header->product, product, sizeof(product)) != 0) || (header->load_address != CFG_FW_LOAD_ADDRESS))
  {
    return FW_ERR_HEADER;
  }
  if ((header->image_size == 0U) || (header->image_size > CFG_FW_IMAGE_MAX_BYTES) ||
      ((header->image_size % CFG_MCU_FLASH_PROGRAM_UNIT) != 0U))
  {
    return FW_ERR_SIZE;
  }
  return FW_OK;
}

/**
 * @brief  Read and check the header of a slot. Does not check the image.
 * @param  slot    Slot number 0..CFG_FWSTORE_SLOT_COUNT-1.
 * @param  header  Receives the header.
 * @return ::FW_OK when the slot starts with a valid header.
 */
fw_result_t fw_store_read_header(uint8_t slot, fw_image_header_t *header)
{
  if ((header == NULL) || (slot >= CFG_FWSTORE_SLOT_COUNT))
  {
    return FW_ERR_PARAM;
  }
  if (w25q_read(slot_address(slot, 0U), (uint8_t *)header, sizeof(*header)) != W25Q_OK)
  {
    return FW_ERR_EXT_FLASH;
  }
  return fw_store_check_header(header);
}

/**
 * @brief  Check the complete content of a slot against its checksum.
 * @param  slot      Slot number.
 * @param  header    Receives the header. May be NULL.
 * @param  progress  Progress callback. May be NULL.
 * @return ::FW_OK when the slot holds an intact image.
 */
fw_result_t fw_store_verify(uint8_t slot, fw_image_header_t *header, fw_progress_cb_t progress)
{
  fw_image_header_t local;
  fw_result_t result = fw_store_read_header(slot, &local);
  uint32_t done = 0U;
  uint32_t crc;

  if (result != FW_OK)
  {
    return result;
  }
  if (!bsp_crc32_stream_begin())
  {
    return FW_ERR_BUSY;
  }
  while ((done < local.image_size) && (result == FW_OK))
  {
    uint32_t chunk = local.image_size - done;

    if (chunk > sizeof(s_buffer))
    {
      chunk = sizeof(s_buffer);
    }
    if (w25q_read(slot_address(slot, FW_IMAGE_HEADER_SIZE + done), (uint8_t *)s_buffer, chunk) != W25Q_OK)
    {
      result = FW_ERR_EXT_FLASH;
    }
    else
    {
      bsp_crc32_stream_update(s_buffer, chunk);
      done += chunk;
      if (progress != NULL)
      {
        progress(done, local.image_size);
      }
    }
  }
  crc = bsp_crc32_stream_end();

  if ((result == FW_OK) && (crc != local.image_crc))
  {
    result = FW_ERR_CRC;
  }
  if ((result == FW_OK) && (header != NULL))
  {
    *header = local;
  }
  return result;
}

/**
 * @brief  Erase a part of a slot.
 * @param  slot    Slot number.
 * @param  offset  First byte, multiple of the 64 KB block size.
 * @param  len     Number of bytes, rounded up to whole blocks.
 * @return ::FW_OK or an error code.
 */
fw_result_t fw_store_erase(uint8_t slot, uint32_t offset, uint32_t len)
{
  uint32_t blocks = (len + CFG_W25Q_BLOCK_BYTES - 1U) / CFG_W25Q_BLOCK_BYTES;

  if (((offset % CFG_W25Q_BLOCK_BYTES) != 0U) || !range_ok(slot, offset, blocks * CFG_W25Q_BLOCK_BYTES))
  {
    return FW_ERR_PARAM;
  }
  return (w25q_erase(slot_address(slot, offset), blocks * CFG_W25Q_BLOCK_BYTES) == W25Q_OK) ? FW_OK
                                                                                           : FW_ERR_EXT_FLASH;
}

/**
 * @brief  Write into an erased part of a slot.
 * @param  slot    Slot number.
 * @param  offset  Offset in the slot.
 * @param  data    Data to write.
 * @param  len     Number of bytes.
 * @return ::FW_OK or an error code.
 */
fw_result_t fw_store_write(uint8_t slot, uint32_t offset, const uint8_t *data, uint32_t len)
{
  if ((data == NULL) || !range_ok(slot, offset, len))
  {
    return FW_ERR_PARAM;
  }
  return (w25q_program(slot_address(slot, offset), data, len) == W25Q_OK) ? FW_OK : FW_ERR_EXT_FLASH;
}

/**
 * @brief  Read from a slot.
 * @param  slot    Slot number.
 * @param  offset  Offset in the slot.
 * @param  data    Receives the data.
 * @param  len     Number of bytes.
 * @return ::FW_OK or an error code.
 */
fw_result_t fw_store_read(uint8_t slot, uint32_t offset, uint8_t *data, uint32_t len)
{
  if ((data == NULL) || !range_ok(slot, offset, len))
  {
    return FW_ERR_PARAM;
  }
  return (w25q_read(slot_address(slot, offset), data, len) == W25Q_OK) ? FW_OK : FW_ERR_EXT_FLASH;
}

/**
 * @brief  Store a copy of the running firmware, with a header, in a slot.
 * @param  slot      Slot number.
 * @param  progress  Progress callback. May be NULL.
 * @return ::FW_OK or an error code.
 */
fw_result_t fw_store_capture_running(uint8_t slot, fw_progress_cb_t progress)
{
  fw_image_header_t header;
  uint32_t used = bsp_flash_running_image_size();
  uint32_t size = ((used + CFG_MCU_FLASH_PROGRAM_UNIT - 1U) / CFG_MCU_FLASH_PROGRAM_UNIT) * CFG_MCU_FLASH_PROGRAM_UNIT;
  uint32_t done = 0U;
  fw_result_t result;

  if (slot >= CFG_FWSTORE_SLOT_COUNT)
  {
    return FW_ERR_PARAM;
  }
  if ((used == 0U) || (size > CFG_FW_IMAGE_MAX_BYTES))
  {
    return FW_ERR_SIZE;
  }
  result = fw_store_erase(slot, 0U, FW_IMAGE_HEADER_SIZE + size);
  if (result != FW_OK)
  {
    return result;
  }
  if (!bsp_crc32_stream_begin())
  {
    return FW_ERR_BUSY;
  }
  while ((done < size) && (result == FW_OK))
  {
    uint32_t chunk = size - done;
    uint32_t valid;

    if (chunk > sizeof(s_buffer))
    {
      chunk = sizeof(s_buffer);
    }
    /* Only the bytes that belong to the firmware are read from the MCU
       flash; the padding up to the programming unit is 0xFF. */
    valid = ((done + chunk) > used) ? (used - done) : chunk;
    (void)memset(s_buffer, 0xFF, chunk);
    (void)memcpy(s_buffer, (const void *)(CFG_FW_LOAD_ADDRESS + done), valid);

    bsp_crc32_stream_update(s_buffer, chunk);
    result = fw_store_write(slot, FW_IMAGE_HEADER_SIZE + done, (const uint8_t *)s_buffer, chunk);
    done += chunk;
    if (progress != NULL)
    {
      progress(done, size);
    }
  }

  (void)memset(&header, 0, sizeof(header));
  header.image_crc = bsp_crc32_stream_end();
  if (result != FW_OK)
  {
    return result;
  }
  header.magic = FW_IMAGE_MAGIC;
  header.header_version = FW_IMAGE_HEADER_VERSION;
  header.image_size = size;
  header.fw_version = CFG_FW_VERSION_U32;
  header.load_address = CFG_FW_LOAD_ADDRESS;
  (void)strncpy(header.product, CFG_DEVICE_NAME, sizeof(header.product) - 1U);
  header.header_crc = bsp_crc32(&header, offsetof(fw_image_header_t, header_crc));

  /* The header is written last: an interrupted copy leaves an invalid slot. */
  result = fw_store_write(slot, 0U, (const uint8_t *)&header, sizeof(header));
  if (result == FW_OK)
  {
    result = fw_store_verify(slot, NULL, NULL);
  }
  return result;
}

/**
 * @brief  Write the installation mark of a slot: the image in the slot is
 *         valid and shall be installed by the bootloader. The mark is kept
 *         in the last sector of the slot.
 * @param  slot       Slot number.
 * @param  image_crc  Checksum of the image, from its header.
 * @return ::FW_OK, ::FW_ERR_PARAM or ::FW_ERR_MARK.
 */
fw_result_t fw_store_mark_write(uint8_t slot, uint32_t image_crc)
{
  uint32_t mark[2] = { FW_MARK_MAGIC, image_crc };

  if (slot >= CFG_FWSTORE_SLOT_COUNT)
  {
    return FW_ERR_PARAM;
  }
  if ((w25q_erase(slot_address(slot, MARK_OFFSET), CFG_W25Q_SECTOR_BYTES) != W25Q_OK) ||
      (w25q_program(slot_address(slot, MARK_OFFSET), (const uint8_t *)mark, sizeof(mark)) != W25Q_OK))
  {
    return FW_ERR_MARK;
  }
  return FW_OK;
}

/**
 * @brief  Read the installation mark of a slot.
 * @param  slot       Slot number.
 * @param  image_crc  Receives the checksum of the image the mark was
 *                    written for.
 * @param  state      Receives ::FW_MARK_PENDING, or the result code the
 *                    bootloader stored.
 * @return true when the slot carries a mark.
 */
bool fw_store_mark_read(uint8_t slot, uint32_t *image_crc, uint32_t *state)
{
  uint32_t mark[3];

  if ((slot >= CFG_FWSTORE_SLOT_COUNT) || (image_crc == NULL) || (state == NULL) ||
      (w25q_read(slot_address(slot, MARK_OFFSET), (uint8_t *)mark, sizeof(mark)) != W25Q_OK) ||
      (mark[0] != FW_MARK_MAGIC))
  {
    return false;
  }
  *image_crc = mark[1];
  *state = mark[2];
  return true;
}

/**
 * @brief  Store the result of the installation in the mark of a slot.
 * @param  slot    Slot number.
 * @param  result  Result of the installation.
 * @return ::FW_OK, ::FW_ERR_PARAM or ::FW_ERR_EXT_FLASH.
 */
fw_result_t fw_store_mark_result(uint8_t slot, fw_result_t result)
{
  uint32_t state = (uint32_t)result;

  if (slot >= CFG_FWSTORE_SLOT_COUNT)
  {
    return FW_ERR_PARAM;
  }
  return (w25q_program(slot_address(slot, MARK_OFFSET + (2U * sizeof(uint32_t))), (const uint8_t *)&state,
                       sizeof(state)) == W25Q_OK) ? FW_OK : FW_ERR_EXT_FLASH;
}

/**
 * @brief  Remove the installation mark of a slot.
 * @param  slot  Slot number.
 * @return ::FW_OK, ::FW_ERR_PARAM or ::FW_ERR_EXT_FLASH.
 */
fw_result_t fw_store_mark_clear(uint8_t slot)
{
  uint32_t mark[3];

  if (slot >= CFG_FWSTORE_SLOT_COUNT)
  {
    return FW_ERR_PARAM;
  }
  if (w25q_read(slot_address(slot, MARK_OFFSET), (uint8_t *)mark, sizeof(mark)) != W25Q_OK)
  {
    return FW_ERR_EXT_FLASH;
  }
  if ((mark[0] == 0xFFFFFFFFUL) && (mark[1] == 0xFFFFFFFFUL) && (mark[2] == 0xFFFFFFFFUL))
  {
    return FW_OK;
  }
  return (w25q_erase(slot_address(slot, MARK_OFFSET), CFG_W25Q_SECTOR_BYTES) == W25Q_OK) ? FW_OK : FW_ERR_EXT_FLASH;
}

/**
 * @brief  Text for a result code.
 * @param  result  Result code.
 * @return Constant string.
 */
const char *fw_result_text(fw_result_t result)
{
  static const char *const text[] = {
    "ok",
    "busy",
    "invalid argument",
    "invalid image size",
    "external flash error",
    "invalid image header",
    "image checksum error",
    "installation request could not be stored",
    "MCU flash erase or program error",
    "MCU flash verification failed",
    "bootloader did not install the image",
    "not allowed in this state",
  };

  return ((size_t)result < (sizeof(text) / sizeof(text[0]))) ? text[result] : "unknown";
}
