/**
 * @file    measurement_store.c
 * @brief   Seven independent NOR rings with CRC and a separate commit write.
 *
 * A sector is 32 header bytes followed by 127 records of 32 bytes. Integers
 * are explicitly little endian; no native structure is written to flash.
 * Each boot starts a fresh sector, avoiding all torn tail writes. A sector
 * is erased only when it is reused, and fully checked before its new header
 * is committed. No frequently rewritten index or metadata sector is needed.
 */
#include "measurement_store.h"
#include "CONFIG.h"
#include "w25q128jv.h"
#include <stdio.h>
#include <string.h>

#define STORE_MAGIC 0x31474C4DU /* MLG1 */
#define STORE_COMMIT 0x434F4D54U
#define STORE_BYTES 32U
#define STORE_SECTORS (CFG_MEAS_CHANNEL_BYTES / CFG_W25Q_SECTOR_BYTES)

/* Clearing erases whole blocks; they must not reach outside the rings. */
#if (CFG_MEAS_BASE_ADDR % CFG_W25Q_BLOCK_BYTES) || (CFG_MEAS_CHANNEL_BYTES % CFG_W25Q_BLOCK_BYTES)
#error "Measurement regions must align to 64 KiB erase blocks"
#endif

typedef struct
{
  uint32_t generation;
  uint16_t slot;
  bool new_sector;
} ring_t;

static ring_t s_rings[MEAS_CHANNELS];
static uint32_t s_boot;
static bool s_ready;

/**
 * @brief  Decode a little-endian word.
 * @param  p  Four input bytes.
 * @return Decoded word.
 */
static uint32_t get32(const uint8_t *p)
{
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/**
 * @brief  Encode a little-endian word.
 * @param  p      Four output bytes.
 * @param  value  Word to encode.
 * @return None
 */
static void put32(uint8_t *p, uint32_t value)
{
  for (unsigned i = 0U; i < 4U; ++i)
  {
    p[i] = (uint8_t)(value >> (8U * i));
  }
}

/**
 * @brief  Compute the CRC32 of the payload of a header or record.
 * @param  data  The first 24 bytes of a record.
 * @return CRC32/ISO-HDLC.
 */
static uint32_t crc32(const uint8_t *data)
{
  uint32_t crc = UINT32_MAX;
  for (unsigned i = 0U; i < 24U; ++i)
  {
    crc ^= data[i];
    for (unsigned bit = 0U; bit < 8U; ++bit)
    {
      crc = (crc >> 1) ^ ((crc & 1U) ? 0xEDB88320U : 0U);
    }
  }
  return ~crc;
}

/**
 * @brief  Validate the commit word and CRC of a header or record.
 * @param  data  The complete record.
 * @return true for a committed, intact payload.
 */
static bool committed(const uint8_t *data)
{
  return (get32(data + 28) == STORE_COMMIT) && (get32(data + 24) == crc32(data));
}

/**
 * @brief  Locate a generation within its channel's region.
 * @param  channel     Zero-based channel.
 * @param  generation  Nonzero generation.
 * @return Sector address.
 */
static uint32_t sector_address(uint8_t channel, uint32_t generation)
{
  return CFG_MEAS_BASE_ADDR + channel * CFG_MEAS_CHANNEL_BYTES +
         ((generation - 1U) % STORE_SECTORS) * CFG_W25Q_SECTOR_BYTES;
}

/**
 * @brief  Check a sector header and its physical location.
 * @param  data     Header bytes.
 * @param  channel  Expected channel.
 * @param  sector   Physical sector index in that channel.
 * @return true when all fields, CRC and commit match.
 */
static bool header_valid(const uint8_t *data, uint8_t channel, uint32_t sector)
{
  uint32_t gen = get32(data + 8);
  return committed(data) && (get32(data) == STORE_MAGIC) &&
         (get32(data + 4) == channel) && (gen != 0U) &&
         (((gen - 1U) % STORE_SECTORS) == sector) && (get32(data + 12) != 0U);
}

/**
 * @brief  Write and verify the payload before writing its commit word.
 * @param  address  Erased record address, aligned to 32 bytes.
 * @param  data     Payload buffer, completed with CRC and commit here.
 * @return true only after a fully verified commit.
 */
static bool commit_record(uint32_t address, uint8_t *data)
{
  uint8_t check[STORE_BYTES];
  put32(data + 24, crc32(data));
  put32(data + 28, STORE_COMMIT);
  return (w25q_program(address, data, 28U) == W25Q_OK) &&
         (w25q_read(address, check, 28U) == W25Q_OK) && (memcmp(data, check, 28U) == 0) &&
         (w25q_program(address + 28U, data + 28U, 4U) == W25Q_OK) &&
         (w25q_read(address, check, sizeof(check)) == W25Q_OK) &&
         (memcmp(data, check, sizeof(check)) == 0);
}

/**
 * @brief  Recover the newest generation and boot ID without writing flash.
 * @param  None
 * @return true when every sector header was read successfully.
 */
bool meas_store_recover(void)
{
  uint8_t data[STORE_BYTES];
  s_ready = false;
  s_boot = 0U;
  memset(s_rings, 0, sizeof(s_rings));
  for (uint8_t ch = 0U; ch < MEAS_CHANNELS; ++ch)
  {
    for (uint32_t sector = 0U; sector < STORE_SECTORS; ++sector)
    {
      uint32_t address = CFG_MEAS_BASE_ADDR + ch * CFG_MEAS_CHANNEL_BYTES + sector * CFG_W25Q_SECTOR_BYTES;
      if (w25q_read(address, data, sizeof(data)) != W25Q_OK)
      {
        return false;
      }
      if (header_valid(data, ch, sector))
      {
        uint32_t gen = get32(data + 8);
        uint32_t boot = get32(data + 12);
        if (gen > s_rings[ch].generation)
        {
          s_rings[ch].generation = gen;
        }
        if (boot > s_boot)
        {
          s_boot = boot;
        }
      }
    }
    /* Include all slots of the old tail in export; uncommitted slots are gaps.
       Never write into a sector that might have been interrupted by reset. */
    s_rings[ch].slot = MEAS_SECTOR_SLOTS;
    s_rings[ch].new_sector = true;
  }
  if (s_boot == UINT32_MAX)
  {
    return false;
  }
  ++s_boot;
  s_ready = true;
  return true;
}

/**
 * @brief  Erase and verify the next sector, then commit its generation header.
 * @param  ch  Channel to advance.
 * @return true after a verified header commit.
 */
static bool advance(uint8_t ch)
{
  ring_t *ring = &s_rings[ch];
  uint8_t data[256];
  uint32_t gen = ring->generation + 1U;
  uint32_t address;
  if (gen == 0U)
  {
    return false;
  }
  address = sector_address(ch, gen);
  if (w25q_erase(address, CFG_W25Q_SECTOR_BYTES) != W25Q_OK)
  {
    return false;
  }
  for (uint32_t offset = 0U; offset < CFG_W25Q_SECTOR_BYTES; offset += sizeof(data))
  {
    if (w25q_read(address + offset, data, sizeof(data)) != W25Q_OK)
    {
      return false;
    }
    for (unsigned i = 0U; i < sizeof(data); ++i)
    {
      if (data[i] != 0xFFU)
      {
        return false;
      }
    }
  }
  memset(data, 0, STORE_BYTES);
  put32(data, STORE_MAGIC);
  put32(data + 4, ch);
  put32(data + 8, gen);
  put32(data + 12, s_boot);
  if (!commit_record(address, data))
  {
    return false;
  }
  ring->generation = gen;
  ring->slot = 1U;
  ring->new_sector = false;
  return true;
}

/**
 * @brief  Append a raw snapshot to its independent ring.
 * @param  channel   Channel number.
 * @param  uptime_s  Original acquisition time.
 * @param  values    Measurements with validity flags.
 * @return true after commit verification.
 */
bool meas_store_append(uint8_t channel, uint32_t uptime_s, const meas_values_t *values)
{
  uint8_t data[STORE_BYTES] = {0};
  ring_t *ring;
  bool ok;
  if (!s_ready || (channel >= MEAS_CHANNELS) || (values == NULL))
  {
    return false;
  }
  ring = &s_rings[channel];
  if ((ring->new_sector || (ring->slot == MEAS_SECTOR_SLOTS)) && !advance(channel))
  {
    return false;
  }
  put32(data, uptime_s);
  put32(data + 4, values->voltage_mv);
  put32(data + 8, (uint32_t)values->current_ma);
  put32(data + 12, values->power_mw);
  put32(data + 16, values->valid & 7U);
  ok = commit_record(sector_address(channel, ring->generation) + ring->slot * STORE_BYTES, data);
  /* Even an ambiguous failed write consumes the slot. Never reprogram it. */
  ++ring->slot;
  return ok;
}

/**
 * @brief  Return oldest possible and committed high-water cursors.
 * @param  channel  Channel number.
 * @param  begin    Receives inclusive lower bound.
 * @param  end      Receives exclusive upper bound.
 * @return true when initialized.
 */
bool meas_store_bounds(uint8_t channel, uint64_t *begin, uint64_t *end)
{
  const ring_t *ring;
  if (!s_ready || (channel >= MEAS_CHANNELS))
  {
    return false;
  }
  ring = &s_rings[channel];
  *begin = (uint64_t)((ring->generation > STORE_SECTORS) ?
                     ring->generation - STORE_SECTORS + 1U : 1U) * MEAS_SECTOR_SLOTS + 1U;
  *end = ring->generation ? (uint64_t)ring->generation * MEAS_SECTOR_SLOTS + ring->slot : *begin;
  return true;
}

/**
 * @brief  Read an exact historical generation and slot.
 * @param  channel  Channel number.
 * @param  cursor   Generation and slot cursor.
 * @param  record   Receives a decoded record.
 * @return OK, GAP, or IO.
 */
meas_read_result_t meas_store_read(uint8_t channel, uint64_t cursor, meas_record_t *record)
{
  uint8_t data[STORE_BYTES];
  uint64_t gen64 = cursor / MEAS_SECTOR_SLOTS;
  uint32_t gen = (uint32_t)gen64;
  uint32_t slot = (uint32_t)(cursor % MEAS_SECTOR_SLOTS);
  uint32_t address;
  if (!s_ready || (channel >= MEAS_CHANNELS) || !gen || (gen64 > UINT32_MAX) || !slot)
  {
    return MEAS_READ_GAP;
  }
  address = sector_address(channel, gen);
  if (w25q_read(address, data, sizeof(data)) != W25Q_OK)
  {
    return MEAS_READ_IO;
  }
  if (!header_valid(data, channel, (gen - 1U) % STORE_SECTORS) || (get32(data + 8) != gen))
  {
    return MEAS_READ_GAP;
  }
  record->boot = get32(data + 12);
  if (w25q_read(address + slot * STORE_BYTES, data, sizeof(data)) != W25Q_OK)
  {
    return MEAS_READ_IO;
  }
  if (!committed(data) || ((get32(data + 16) & ~7U) != 0U))
  {
    return MEAS_READ_GAP;
  }
  record->uptime_s = get32(data);
  record->values.voltage_mv = get32(data + 4);
  record->values.current_ma = (int32_t)get32(data + 8);
  record->values.power_mw = get32(data + 12);
  record->values.valid = get32(data + 16);
  return MEAS_READ_OK;
}

/**
 * @brief  Start clearing all rings; appends and reads are refused meanwhile.
 * @param  None
 * @return None
 */
void meas_store_clear_begin(void)
{
  s_ready = false;
}

/**
 * @brief  Number of erase blocks of the seven rings.
 * @param  None
 * @return Block count.
 */
uint32_t meas_store_clear_blocks(void)
{
  return (MEAS_CHANNELS * CFG_MEAS_CHANNEL_BYTES) / CFG_W25Q_BLOCK_BYTES;
}

/**
 * @brief  Erase one block of the rings, skipping a block that reads blank.
 * @param  index  Block index within the rings.
 * @return true when the block is blank or was erased.
 */
bool meas_store_clear_block(uint32_t index)
{
  uint8_t data[256];
  uint32_t address = CFG_MEAS_BASE_ADDR + index * CFG_W25Q_BLOCK_BYTES;
  if (index >= meas_store_clear_blocks())
  {
    return false;
  }
  for (uint32_t offset = 0U; offset < CFG_W25Q_BLOCK_BYTES; offset += sizeof(data))
  {
    if (w25q_read(address + offset, data, sizeof(data)) != W25Q_OK)
    {
      return false;
    }
    for (unsigned i = 0U; i < sizeof(data); ++i)
    {
      if (data[i] != 0xFFU)
      {
        return w25q_erase(address, CFG_W25Q_BLOCK_BYTES) == W25Q_OK;
      }
    }
  }
  return true;
}

/**
 * @brief  Recover the cleared rings, keeping the boot ID of the running session.
 * @param  None
 * @return true when recovered.
 */
bool meas_store_clear_end(void)
{
  uint32_t boot = s_boot;
  if (!meas_store_recover())
  {
    return false;
  }
  /* An empty store would restart at boot 1; the running session continues. */
  if (s_boot < boot)
  {
    s_boot = boot;
  }
  return true;
}

/**
 * @brief  Format a value in thousandths without floating-point printf.
 * @param  text   Output buffer (at least 24 bytes).
 * @param  value  Signed or unsigned value promoted to int64.
 * @param  valid  Availability flag.
 * @return None
 */
static void csv_value(char *text, int64_t value, bool valid)
{
  uint64_t magnitude = (uint64_t)((value < 0) ? -value : value);
  text[0] = '\0';
  if (valid)
  {
    (void)snprintf(text, 24U, "%s%lu.%03lu", value < 0 ? "-" : "",
                   (unsigned long)(magnitude / 1000U), (unsigned long)(magnitude % 1000U));
  }
}

/**
 * @brief  Format one CSV row with a boot-relative timestamp and SI units.
 * @param  record  Original record.
 * @param  text    Output buffer.
 * @param  size    Output capacity.
 * @return Formatted length, or zero when truncated.
 */
size_t meas_record_csv(const meas_record_t *record, char *text, size_t size)
{
  char voltage[24], current[24], power[24];
  int len;
  csv_value(voltage, record->values.voltage_mv, record->values.valid & MEAS_VOLTAGE);
  csv_value(current, record->values.current_ma, record->values.valid & MEAS_CURRENT);
  csv_value(power, record->values.power_mw, record->values.valid & MEAS_POWER);
  len = snprintf(text, size, "boot-%lu+%lus,%lu,%lu,%s,%s,%s\r\n",
                 (unsigned long)record->boot, (unsigned long)record->uptime_s,
                 (unsigned long)record->boot, (unsigned long)record->uptime_s, voltage, current, power);
  return (len > 0 && (size_t)len < size) ? (size_t)len : 0U;
}
