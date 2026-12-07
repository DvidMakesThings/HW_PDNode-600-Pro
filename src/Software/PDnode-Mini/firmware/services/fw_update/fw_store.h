/**
 * @file    fw_store.h
 * @brief   Firmware image store on the W25Q128JV.
 *
 * The first CFG_FWSTORE_SIZE bytes of the external flash are divided into
 * slots of CFG_FWSTORE_SLOT_SIZE. A slot holds one firmware image exactly as
 * it is distributed (file PDNMINI_Firmware_v<version>.bin): a 64-byte
 * header followed by the binary that is programmed into the MCU flash.
 *
 * Image file layout (all fields little endian):
 * | Offset | Size | Field          | Content                                   |
 * |-------:|-----:|----------------|-------------------------------------------|
 * |      0 |    4 | magic          | "PDNM" (0x4D4E4450)                       |
 * |      4 |    4 | header_version | 1                                         |
 * |      8 |    4 | image_size     | bytes after the header, multiple of 16    |
 * |     12 |    4 | image_crc      | CRC-32/MPEG-2 of the image                |
 * |     16 |    4 | fw_version     | 0x00MMmmpp                                |
 * |     20 |    4 | load_address   | CFG_FW_LOAD_ADDRESS                       |
 * |     24 |   16 | product        | CFG_DEVICE_NAME, zero padded              |
 * |     40 |   20 | reserved       | 0                                         |
 * |     60 |    4 | header_crc     | CRC-32/MPEG-2 of bytes 0..59              |
 * |     64 |    n | image          | firmware binary, padded with 0xFF         |
 *
 * The file is produced by tools/mkimage.py from the build output.
 */

#ifndef FW_STORE_H
#define FW_STORE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FW_IMAGE_MAGIC            0x4D4E4450UL  /**< "PDNM". */
#define FW_IMAGE_HEADER_VERSION   1U            /**< Layout version of the header. */
#define FW_IMAGE_HEADER_SIZE      64U           /**< Size of the header in bytes. */
#define FW_IMAGE_PRODUCT_MAX      16U           /**< Size of the product field. */

/** Header in front of a firmware image. */
typedef struct
{
  uint32_t magic;                          /**< ::FW_IMAGE_MAGIC. */
  uint32_t header_version;                 /**< ::FW_IMAGE_HEADER_VERSION. */
  uint32_t image_size;                     /**< Size of the image in bytes. */
  uint32_t image_crc;                      /**< CRC of the image. */
  uint32_t fw_version;                     /**< Firmware version 0x00MMmmpp. */
  uint32_t load_address;                   /**< Address the image is linked for. */
  char     product[FW_IMAGE_PRODUCT_MAX];  /**< Product name. */
  uint32_t reserved[5];                    /**< 0. */
  uint32_t header_crc;                     /**< CRC of the preceding 60 bytes. */
} fw_image_header_t;

/** Result codes of the firmware store and update functions. */
typedef enum
{
  FW_OK = 0,           /**< Success. */
  FW_ERR_BUSY,         /**< Another update operation is in progress. */
  FW_ERR_PARAM,        /**< Slot number or argument invalid. */
  FW_ERR_SIZE,         /**< Image too large, too small or not a multiple of 16. */
  FW_ERR_EXT_FLASH,    /**< The W25Q128JV reported an error. */
  FW_ERR_HEADER,       /**< Header missing, damaged or for another product. */
  FW_ERR_CRC,          /**< The image does not match its checksum. */
  FW_ERR_MARK,         /**< The installation mark could not be written to the external flash. */
  FW_ERR_MCU_FLASH,    /**< Erasing or programming the MCU flash failed. */
  FW_ERR_VERIFY,       /**< The programmed MCU flash differs from the image. */
  FW_ERR_BOOT,         /**< The bootloader did not carry out the requested installation. */
  FW_ERR_SEQUENCE      /**< Call not allowed in the current state. */
} fw_result_t;

#define FW_MARK_MAGIC             0x54534E49UL  /**< "INST": the slot carries an installation mark. */
#define FW_MARK_PENDING           0xFFFFFFFFUL  /**< State of a mark the bootloader has not finished. */

/** Callback reporting the progress of a long operation. */
typedef void (*fw_progress_cb_t)(uint32_t done, uint32_t total);

/**
 * @brief  Tell whether a file name follows CFG_FWUP_USB_FILE_NAME. The '*' of
 *         the pattern stands for one or more decimal digits (the version);
 *         letters are compared without regard to case.
 * @param  name  File name without path.
 * @return true when the name matches the pattern.
 */
bool fw_store_file_name_matches(const char *name);

/**
 * @brief  Check a header: magic, version, checksum, product, load address and
 *         image size.
 * @param  header  Header to check.
 * @return ::FW_OK, ::FW_ERR_HEADER or ::FW_ERR_SIZE.
 */
fw_result_t fw_store_check_header(const fw_image_header_t *header);

/**
 * @brief  Read and check the header of a slot. Does not check the image.
 * @param  slot    Slot number 0..CFG_FWSTORE_SLOT_COUNT-1.
 * @param  header  Receives the header.
 * @return ::FW_OK when the slot starts with a valid header.
 */
fw_result_t fw_store_read_header(uint8_t slot, fw_image_header_t *header);

/**
 * @brief  Check the complete content of a slot against its checksum.
 * @param  slot      Slot number.
 * @param  header    Receives the header. May be NULL.
 * @param  progress  Progress callback. May be NULL.
 * @return ::FW_OK when the slot holds an intact image.
 */
fw_result_t fw_store_verify(uint8_t slot, fw_image_header_t *header, fw_progress_cb_t progress);

/**
 * @brief  Erase a part of a slot.
 * @param  slot    Slot number.
 * @param  offset  First byte, multiple of the 64 KB block size.
 * @param  len     Number of bytes, rounded up to whole blocks.
 * @return ::FW_OK or an error code.
 */
fw_result_t fw_store_erase(uint8_t slot, uint32_t offset, uint32_t len);

/**
 * @brief  Write into an erased part of a slot.
 * @param  slot    Slot number.
 * @param  offset  Offset in the slot.
 * @param  data    Data to write.
 * @param  len     Number of bytes.
 * @return ::FW_OK or an error code.
 */
fw_result_t fw_store_write(uint8_t slot, uint32_t offset, const uint8_t *data, uint32_t len);

/**
 * @brief  Read from a slot.
 * @param  slot    Slot number.
 * @param  offset  Offset in the slot.
 * @param  data    Receives the data.
 * @param  len     Number of bytes.
 * @return ::FW_OK or an error code.
 */
fw_result_t fw_store_read(uint8_t slot, uint32_t offset, uint8_t *data, uint32_t len);

/**
 * @brief  Store a copy of the running firmware, with a header, in a slot.
 * @param  slot      Slot number.
 * @param  progress  Progress callback. May be NULL.
 * @return ::FW_OK or an error code.
 */
fw_result_t fw_store_capture_running(uint8_t slot, fw_progress_cb_t progress);

/**
 * @brief  Text for a result code.
 * @param  result  Result code.
 * @return Constant string.
 */
const char *fw_result_text(fw_result_t result);

/**
 * @brief  Write the installation mark of a slot: the image in the slot is
 *         valid and shall be installed by the bootloader. The mark is kept
 *         in the last sector of the slot.
 * @param  slot       Slot number.
 * @param  image_crc  Checksum of the image, from its header.
 * @return ::FW_OK, ::FW_ERR_PARAM or ::FW_ERR_MARK.
 */
fw_result_t fw_store_mark_write(uint8_t slot, uint32_t image_crc);

/**
 * @brief  Read the installation mark of a slot.
 * @param  slot       Slot number.
 * @param  image_crc  Receives the checksum of the image the mark was
 *                    written for.
 * @param  state      Receives ::FW_MARK_PENDING, or the result code the
 *                    bootloader stored.
 * @return true when the slot carries a mark.
 */
bool fw_store_mark_read(uint8_t slot, uint32_t *image_crc, uint32_t *state);

/**
 * @brief  Store the result of the installation in the mark of a slot.
 * @param  slot    Slot number.
 * @param  result  Result of the installation.
 * @return ::FW_OK, ::FW_ERR_PARAM or ::FW_ERR_EXT_FLASH.
 */
fw_result_t fw_store_mark_result(uint8_t slot, fw_result_t result);

/**
 * @brief  Remove the installation mark of a slot.
 * @param  slot  Slot number.
 * @return ::FW_OK, ::FW_ERR_PARAM or ::FW_ERR_EXT_FLASH.
 */
fw_result_t fw_store_mark_clear(uint8_t slot);

#ifdef __cplusplus
}
#endif

#endif /* FW_STORE_H */
