/**
 * @file    nvm_store.c
 * @brief   Record storage in the AT24C256C EEPROM.
 */

#include "nvm_store.h"

#include <stddef.h>
#include <string.h>

#include "CONFIG.h"
#include "at24c256.h"
#include "bsp_system.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#define RECORD_HEADER_SIZE  12U           /**< magic, version, size, sequence. */
#define RECORD_CRC_SIZE     4U            /**< Checksum behind the payload. */
#define MAP_MAGIC           0x454E4450UL  /**< "PDNE", marks the memory map header. */

/** Header of the EEPROM memory map. */
typedef struct
{
  uint32_t magic;    /**< ::MAP_MAGIC. */
  uint32_t version;  /**< CFG_NVM_MAP_VERSION. */
  uint32_t crc;      /**< CRC-32 of the preceding members. */
} map_header_t;

/** Work buffer for one record. */
static uint8_t s_work[CFG_NVM_RECORD_MAX_BYTES];
/** Mutex protecting the work buffer, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;

/**
 * @brief  Take the storage mutex when the scheduler runs.
 * @param  None
 * @return None
 */
static void lock(void)
{
  if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
  {
    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  }
}

/**
 * @brief  Release the storage mutex when the scheduler runs.
 * @param  None
 * @return None
 */
static void unlock(void)
{
  if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
  {
    (void)xSemaphoreGive(s_mutex);
  }
}

/**
 * @brief  Read a little-endian value from the work buffer.
 * @param  offset  Position in the work buffer.
 * @param  size    Number of bytes, 2 or 4.
 * @return The value.
 */
static uint32_t work_get(size_t offset, size_t size)
{
  uint32_t value = 0U;

  for (size_t i = 0U; i < size; i++)
  {
    value |= (uint32_t)s_work[offset + i] << (8U * i);
  }
  return value;
}

/**
 * @brief  Store a little-endian value in the work buffer.
 * @param  offset  Position in the work buffer.
 * @param  size    Number of bytes, 2 or 4.
 * @param  value   The value.
 * @return None
 */
static void work_put(size_t offset, size_t size, uint32_t value)
{
  for (size_t i = 0U; i < size; i++)
  {
    s_work[offset + i] = (uint8_t)(value >> (8U * i));
  }
}

/**
 * @brief  Read one copy into the work buffer and validate it.
 * @param  store     Record description.
 * @param  address   EEPROM address of the copy.
 * @param  sequence  Receives the sequence number of the copy.
 * @param  size      Receives the payload size of the copy.
 * @return true when the copy is intact and readable by this firmware.
 */
static bool read_copy(const nvm_store_t *store, uint16_t address, uint32_t *sequence, uint16_t *size)
{
  uint16_t stored_size;
  size_t total;

  if (!at24c256_read(address, s_work, RECORD_HEADER_SIZE))
  {
    return false;
  }
  stored_size = (uint16_t)work_get(6U, 2U);
  if ((work_get(0U, 4U) != store->magic) || (work_get(4U, 2U) == 0U) || (work_get(4U, 2U) > store->version) ||
      (stored_size == 0U) || (stored_size > store->payload_size))
  {
    return false;
  }
  total = RECORD_HEADER_SIZE + (size_t)stored_size + RECORD_CRC_SIZE;
  if (!at24c256_read((uint16_t)(address + RECORD_HEADER_SIZE), &s_work[RECORD_HEADER_SIZE],
                     total - RECORD_HEADER_SIZE))
  {
    return false;
  }
  if (bsp_crc32(s_work, total - RECORD_CRC_SIZE) != work_get(total - RECORD_CRC_SIZE, 4U))
  {
    return false;
  }
  *sequence = work_get(8U, 4U);
  *size = stored_size;
  return true;
}

/**
 * @brief  Create the mutex of the record storage. Call once before the
 *         scheduler starts.
 * @param  None
 * @return None
 */
void nvm_store_init(void)
{
  s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_storage);
}

/**
 * @brief  Check the header of the EEPROM memory map and write it when the
 *         EEPROM is new.
 * @param  None
 * @return true when the EEPROM carries the memory map this firmware uses.
 */
bool nvm_store_check_map(void)
{
  map_header_t header;
  bool ok = false;

  lock();
  if (at24c256_read(CFG_NVM_ADDR_HEADER, (uint8_t *)&header, sizeof(header)))
  {
    if ((header.magic == MAP_MAGIC) && (header.crc == bsp_crc32(&header, offsetof(map_header_t, crc))))
    {
      ok = (header.version == CFG_NVM_MAP_VERSION);
    }
    else
    {
      /* New or foreign EEPROM content: start the memory map. */
      header.magic = MAP_MAGIC;
      header.version = CFG_NVM_MAP_VERSION;
      header.crc = bsp_crc32(&header, offsetof(map_header_t, crc));
      ok = at24c256_write(CFG_NVM_ADDR_HEADER, (const uint8_t *)&header, sizeof(header));
    }
  }
  unlock();
  return ok;
}

/**
 * @brief  Load the newest valid copy of a record.
 * @param  store    Record description; its state members are updated.
 * @param  payload  Buffer of store->payload_size bytes, filled with defaults
 *                  by the caller. Overwritten with the stored data; when the
 *                  stored record is shorter, the remaining defaults stay.
 * @return true when a valid record was loaded.
 */
bool nvm_store_load(nvm_store_t *store, void *payload)
{
  uint32_t sequence_a = 0U;
  uint32_t sequence_b = 0U;
  uint16_t size = 0U;
  bool valid_a;
  bool valid_b;
  bool loaded = false;

  if ((store == NULL) || (payload == NULL) ||
      (((size_t)store->payload_size + RECORD_HEADER_SIZE + RECORD_CRC_SIZE) > sizeof(s_work)))
  {
    return false;
  }

  lock();
  valid_a = read_copy(store, store->address_a, &sequence_a, &size);
  valid_b = read_copy(store, store->address_b, &sequence_b, &size);

  /* The work buffer now holds copy B. Copy A is read again when it is the
     newer one. */
  if (valid_a && (!valid_b || ((int32_t)(sequence_a - sequence_b) > 0)))
  {
    loaded = read_copy(store, store->address_a, &sequence_a, &size);
    store->newest_is_a = true;
    store->sequence = sequence_a;
  }
  else if (valid_b)
  {
    loaded = true;
    store->newest_is_a = false;
    store->sequence = sequence_b;
  }
  else
  {
    /* No valid copy: the next write goes to copy A. */
    store->newest_is_a = false;
    store->sequence = 0U;
  }
  if (loaded)
  {
    (void)memcpy(payload, &s_work[RECORD_HEADER_SIZE], size);
  }
  store->present = loaded;
  unlock();
  return loaded;
}

/**
 * @brief  Write a record to the older of its two copies and verify it.
 * @param  store    Record description; its state members are updated.
 * @param  payload  Data of store->payload_size bytes.
 * @return true when the record was written and read back correctly.
 */
bool nvm_store_save(nvm_store_t *store, const void *payload)
{
  size_t total;
  uint16_t address;
  uint32_t sequence;
  uint32_t crc;
  uint32_t read_sequence = 0U;
  uint16_t read_size = 0U;
  bool ok;

  if ((store == NULL) || (payload == NULL))
  {
    return false;
  }
  total = RECORD_HEADER_SIZE + (size_t)store->payload_size + RECORD_CRC_SIZE;
  if ((total > sizeof(s_work)) || (total > store->area_size))
  {
    return false;
  }

  lock();
  address = store->newest_is_a ? store->address_b : store->address_a;
  sequence = store->sequence + 1U;

  work_put(0U, 4U, store->magic);
  work_put(4U, 2U, store->version);
  work_put(6U, 2U, store->payload_size);
  work_put(8U, 4U, sequence);
  (void)memcpy(&s_work[RECORD_HEADER_SIZE], payload, store->payload_size);
  crc = bsp_crc32(s_work, total - RECORD_CRC_SIZE);
  work_put(total - RECORD_CRC_SIZE, 4U, crc);

  ok = at24c256_write(address, s_work, total) && read_copy(store, address, &read_sequence, &read_size) &&
       (read_sequence == sequence) && (read_size == store->payload_size) &&
       (work_get(total - RECORD_CRC_SIZE, 4U) == crc);
  if (ok)
  {
    store->sequence = sequence;
    store->newest_is_a = !store->newest_is_a;
    store->present = true;
  }
  unlock();
  return ok;
}
