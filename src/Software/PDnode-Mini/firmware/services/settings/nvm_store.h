/**
 * @file    nvm_store.h
 * @brief   Record storage in the AT24C256C EEPROM.
 *
 * Every kind of persistent data (user configuration, factory information,
 * factory calibration, authentication) is kept as one record in an area of
 * its own. The areas are listed in CONFIG.h, section B5 (EEPROM memory map).
 *
 * A record is stored in two alternating copies:
 *
 * | Offset | Size | Field    | Content                                        |
 * |-------:|-----:|----------|------------------------------------------------|
 * |      0 |    4 | magic    | identifies the kind of record                  |
 * |      4 |    2 | version  | layout version of the payload                  |
 * |      6 |    2 | size     | payload size in bytes when it was written      |
 * |      8 |    4 | sequence | incremented with every write, newest copy wins |
 * |     12 |    n | payload  | the data                                       |
 * | 12 + n |    4 | crc      | CRC-32/MPEG-2 of all preceding bytes           |
 *
 * All fields are little endian. A write always replaces the older copy and is
 * read back, so an interrupted write leaves the previous record intact.
 *
 * Layout changes: a payload structure only ever grows at its end and its
 * version is incremented when it does. A record written by an older firmware
 * is therefore shorter; it is accepted and the members it does not contain
 * keep the defaults the caller filled in before loading. A record with a
 * higher version than the firmware knows is rejected.
 */

#ifndef NVM_STORE_H
#define NVM_STORE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** One record: where it is stored and what it looks like. */
typedef struct
{
  uint16_t address_a;     /**< EEPROM address of copy A. */
  uint16_t address_b;     /**< EEPROM address of copy B. */
  uint16_t area_size;     /**< Bytes reserved for each copy. */
  uint32_t magic;         /**< Record identifier. */
  uint16_t version;       /**< Current layout version of the payload. */
  uint16_t payload_size;  /**< Current size of the payload in bytes. */
  uint32_t sequence;      /**< State: sequence number of the newest copy. */
  bool     newest_is_a;   /**< State: copy A is the newest one. */
  bool     present;       /**< State: a valid record exists in the EEPROM. */
} nvm_store_t;

/**
 * @brief  Create the mutex of the record storage. Call once before the
 *         scheduler starts.
 * @param  None
 * @return None
 */
void nvm_store_init(void);

/**
 * @brief  Check the header of the EEPROM memory map and write it when the
 *         EEPROM is new.
 * @param  None
 * @return true when the EEPROM carries the memory map this firmware uses.
 */
bool nvm_store_check_map(void);

/**
 * @brief  Load the newest valid copy of a record.
 * @param  store    Record description; its state members are updated.
 * @param  payload  Buffer of store->payload_size bytes, filled with defaults
 *                  by the caller. Overwritten with the stored data; when the
 *                  stored record is shorter, the remaining defaults stay.
 * @return true when a valid record was loaded.
 */
bool nvm_store_load(nvm_store_t *store, void *payload);

/**
 * @brief  Write a record to the older of its two copies and verify it.
 * @param  store    Record description; its state members are updated.
 * @param  payload  Data of store->payload_size bytes.
 * @return true when the record was written and read back correctly.
 */
bool nvm_store_save(nvm_store_t *store, const void *payload);

#ifdef __cplusplus
}
#endif

#endif /* NVM_STORE_H */
