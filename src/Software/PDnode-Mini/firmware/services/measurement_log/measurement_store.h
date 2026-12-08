/**
 * @file    measurement_store.h
 * @brief   Sector-journaled measurement rings. All cursors are physical generations,
 *          so a concurrent wrap can be detected instead of returning newer data.
 */
#ifndef MEASUREMENT_STORE_H
#define MEASUREMENT_STORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MEAS_CHANNELS 7U
#define MEAS_VOLTAGE 1U
#define MEAS_CURRENT 2U
#define MEAS_POWER   4U
#define MEAS_SECTOR_SLOTS 128U
#define MEAS_RECORDS_PER_SECTOR 127U

/** Raw calibrated snapshot; validity is independent for every quantity. */
typedef struct
{
  uint32_t voltage_mv;
  int32_t current_ma;
  uint32_t power_mw;
  uint32_t valid;
} meas_values_t;

/** Decoded persistent record, with an explicit boot-relative timestamp. */
typedef struct
{
  uint32_t boot;
  uint32_t uptime_s;
  meas_values_t values;
} meas_record_t;

typedef enum
{
  MEAS_READ_OK,
  MEAS_READ_GAP,
  MEAS_READ_IO
} meas_read_result_t;

/**
 * @brief  Recover sector generations and reserve a new boot identity in RAM.
 *         Only the logger calls this; no writes or bulk erases are performed.
 * @param  None
 * @return true on successful recovery of all seven rings.
 */
bool meas_store_recover(void);

/**
 * @brief  Append an unsmoothed sample; the caller serializes access with readers.
 * @param  channel   Zero-based channel: PD1..4, USB-A1..2, supply.
 * @param  uptime_s  Acquisition time since boot in seconds.
 * @param  values    Measurements and availability flags.
 * @return true after the record commit has been read back and verified.
 */
bool meas_store_append(uint8_t channel, uint32_t uptime_s, const meas_values_t *values);

/**
 * @brief  Capture immutable cursor bounds for an export (end is exclusive).
 * @param  channel  Zero-based channel.
 * @param  begin    Receives the oldest possible cursor.
 * @param  end      Receives the committed high-water cursor.
 * @return true when recovery is complete and the channel exists.
 */
bool meas_store_bounds(uint8_t channel, uint64_t *begin, uint64_t *end);

/**
 * @brief  Read one exact cursor. Corruption, empty slots and overwritten sectors
 *         return GAP; callers must never silently replace them with newer records.
 * @param  channel  Zero-based channel.
 * @param  cursor   Generation * 128 + slot (slot 1..127).
 * @param  record   Receives the decoded record.
 * @return OK, GAP, or IO for a flash read failure.
 */
meas_read_result_t meas_store_read(uint8_t channel, uint64_t cursor, meas_record_t *record);

/**
 * @brief  Format one record as CSV; missing quantities are empty fields.
 * @param  record  Record to format.
 * @param  text    Output buffer.
 * @param  size    Buffer capacity (at least 128 bytes).
 * @return Number of bytes formatted, excluding the terminating zero.
 */
size_t meas_record_csv(const meas_record_t *record, char *text, size_t size);

/**
 * @brief  Start clearing all rings: appends and reads are refused until
 *         meas_store_clear_end(). The caller serializes access with readers.
 * @param  None
 * @return None
 */
void meas_store_clear_begin(void);

/**
 * @brief  Number of erase blocks meas_store_clear_block() walks through.
 * @param  None
 * @return Blocks of all seven rings.
 */
uint32_t meas_store_clear_blocks(void);

/**
 * @brief  Erase one block of the rings unless it is blank already. One call
 *         takes at most one block erase, so the caller can release the flash
 *         between blocks.
 * @param  index  Block, 0..meas_store_clear_blocks() - 1.
 * @return true when the block is blank or was erased.
 */
bool meas_store_clear_block(uint32_t index);

/**
 * @brief  Finish clearing: recover the (now empty) rings and keep the boot ID
 *         of the running session, so new samples continue it.
 * @param  None
 * @return true when the rings were recovered.
 */
bool meas_store_clear_end(void);

#endif
