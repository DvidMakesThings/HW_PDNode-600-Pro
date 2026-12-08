/**
 * @file    test_measurement.c
 * @brief   NOR simulator: wrap, independent partitions, torn writes/erases,
 *          reboot recovery, CRC rejection, timestamps and CSV availability.
 */
#include "measurement_store.c"
#include <stdlib.h>

static uint8_t flash[CFG_W25Q_SIZE_BYTES];
static int program_budget = -1;
static int erase_budget = -1;
static bool read_failure;
static unsigned erases;
static unsigned failures;
#define CHECK(name, condition) do { bool pass = (condition); printf("%s %s\n", pass ? "PASS" : "FAIL", name); failures += !pass; } while (0)

/**
 * @brief  Simulate flash reads, optionally failing the bus.
 * @param  address  Flash address.
 * @param  data     Destination.
 * @param  len      Length.
 * @return Driver status.
 */
w25q_status_t w25q_read(uint32_t address, uint8_t *data, size_t len)
{
  if (read_failure || address + len > sizeof(flash))
  {
    return W25Q_ERR_BUS;
  }
  memcpy(data, flash + address, len);
  return W25Q_OK;
}

/**
 * @brief  NOR programming with a byte-level power-cut budget and partition guards.
 * @param  address  Flash address.
 * @param  data     Source bytes.
 * @param  len      Length.
 * @return Driver status, timeout on simulated power loss.
 */
w25q_status_t w25q_program(uint32_t address, const uint8_t *data, size_t len)
{
  if (address < CFG_MEAS_BASE_ADDR || address + len > CFG_MEAS_BASE_ADDR + 7U * CFG_MEAS_CHANNEL_BYTES ||
      address / 256U != (address + len - 1U) / 256U)
  {
    abort();
  }
  for (size_t i = 0; i < len; ++i)
  {
    if (program_budget == 0)
    {
      return W25Q_ERR_TIMEOUT;
    }
    if ((flash[address + i] & data[i]) != data[i])
    {
      abort(); /* An unsafe attempt to rewrite programmed bits. */
    }
    flash[address + i] &= data[i];
    if (program_budget > 0)
    {
      --program_budget;
    }
  }
  return W25Q_OK;
}

/**
 * @brief  Sector erase with a byte-level partial erase simulation.
 * @param  address  Flash address.
 * @param  len      Exactly one sector.
 * @return Driver status.
 */
w25q_status_t w25q_erase(uint32_t address, size_t len)
{
  if (address < CFG_MEAS_BASE_ADDR || address + len > CFG_MEAS_BASE_ADDR + 7U * CFG_MEAS_CHANNEL_BYTES ||
      len != CFG_W25Q_SECTOR_BYTES || address % CFG_W25Q_SECTOR_BYTES)
  {
    abort();
  }
  ++erases;
  if (erase_budget >= 0)
  {
    memset(flash + address, 0xFF, (size_t)erase_budget);
    return W25Q_ERR_TIMEOUT;
  }
  memset(flash + address, 0xFF, len);
  return W25Q_OK;
}

/**
 * @brief  Count valid records and prove chronological boot/uptime order.
 * @param  channel  Ring to inspect.
 * @return Number of valid records, or UINT32_MAX for an ordering failure.
 */
static unsigned ordered_count(uint8_t channel)
{
  uint64_t begin, end;
  meas_record_t previous = {0}, record;
  unsigned count = 0U;
  meas_store_bounds(channel, &begin, &end);
  for (uint64_t cursor = begin; cursor < end; ++cursor)
  {
    if (meas_store_read(channel, cursor, &record) == MEAS_READ_OK)
    {
      if (count && (record.boot < previous.boot ||
          (record.boot == previous.boot && record.uptime_s <= previous.uptime_s)))
      {
        return UINT32_MAX;
      }
      previous = record;
      ++count;
    }
  }
  return count;
}

/**
 * @brief  Run recovery, wear, boundary, corruption and power-cut tests.
 * @param  None
 * @return Failure count.
 */
int main(void)
{
  meas_values_t value = {20001U, -1234, 24681U, 7U};
  meas_record_t record;
  uint64_t begin, end;
  char csv[128];
  uint8_t baseline[4096];
  bool all_ok = true;
  memset(flash, 0xFF, sizeof(flash));
  memset(flash, 0xA5, CFG_FWSTORE_SIZE);
  memset(flash + 0xB00000, 0x5A, 0x500000);
  CHECK("blank recovery does not erase", meas_store_recover() && erases == 0);
  for (uint8_t channel = 0; channel < 7; ++channel)
  {
    all_ok &= meas_store_append(channel, 1, &value);
  }
  CHECK("all seven regions accept independent samples", all_ok && erases == 7);
  meas_store_bounds(6, &begin, &end);
  CHECK("sample contains original signed measurements and boot time",
        meas_store_read(6, begin, &record) == MEAS_READ_OK && record.boot == 1 && record.uptime_s == 1 &&
        record.values.current_ma == -1234 && record.values.voltage_mv == 20001);
  meas_record_csv(&record, csv, sizeof(csv));
  CHECK("CSV contains units-scaled original measurements", strcmp(csv, "boot-1+1s,1,1,20.001,-1.234,24.681\r\n") == 0);
  record.values.valid = MEAS_VOLTAGE;
  meas_record_csv(&record, csv, sizeof(csv));
  CHECK("unavailable PD current and power are empty CSV fields", strcmp(csv, "boot-1+1s,1,1,20.001,,\r\n") == 0);
  record.values = (meas_values_t){0, 0, 0, 7};
  meas_record_csv(&record, csv, sizeof(csv));
  CHECK("valid zero is distinct from unavailable", strstr(csv, ",0.000,0.000,0.000\r\n") != NULL);

  memcpy(baseline, flash + CFG_MEAS_BASE_ADDR, sizeof(baseline));
  all_ok = true;
  for (int cut = 0; cut <= 32; ++cut)
  {
    memcpy(flash + CFG_MEAS_BASE_ADDR, baseline, sizeof(baseline));
    memset(flash + CFG_MEAS_BASE_ADDR + 4096, 0xFF, 8192);
    meas_store_recover();
    /* Simulate a cut at every byte of a new sector header and its commit. */
    program_budget = cut;
    (void)meas_store_append(0, 2, &value);
    program_budget = -1;
    all_ok &= meas_store_recover() && ordered_count(0) == 1;
    all_ok &= meas_store_append(0, 3, &value) && ordered_count(0) == 2;
  }
  CHECK("every header/commit byte interruption preserves old history and permits restart", all_ok);

  all_ok = true;
  for (int cut = 0; cut <= 32; ++cut)
  {
    memcpy(flash + CFG_MEAS_BASE_ADDR, baseline, sizeof(baseline));
    memset(flash + CFG_MEAS_BASE_ADDR + 4096, 0xFF, CFG_MEAS_CHANNEL_BYTES - 4096);
    meas_store_recover();
    all_ok &= meas_store_append(0, 2, &value);
    program_budget = cut;
    (void)meas_store_append(0, 3, &value);
    program_budget = -1;
    all_ok &= meas_store_recover() && ordered_count(0) == (cut == 32 ? 3U : 2U);
    all_ok &= meas_store_append(0, 1, &value);
    all_ok &= ordered_count(0) == (cut == 32 ? 4U : 3U);
  }
  CHECK("every record/commit byte interruption rejects torn tails across reboot", all_ok);

  memset(flash + CFG_MEAS_BASE_ADDR, 0xFF, CFG_MEAS_CHANNEL_BYTES);
  meas_store_recover();
  unsigned erase_start = erases;
  all_ok = true;
  for (unsigned i = 1; i <= 32512U; ++i)
  {
    all_ok &= meas_store_append(0, i, &value);
  }
  CHECK("full 1 MiB ring holds 32512 samples with one erase per 127 records",
        all_ok && ordered_count(0) == 32512U && erases - erase_start == 256U);
  meas_store_bounds(0, &begin, &end);
  uint64_t old_cursor = begin;
  all_ok = meas_store_append(0, 32513, &value);
  CHECK("wrap discards only the oldest sector, remains chronological",
        all_ok && ordered_count(0) == 32386U && meas_store_read(0, old_cursor, &record) == MEAS_READ_GAP);
  CHECK("wrapping one ring leaves all other channels unchanged", ordered_count(1) == 1 && ordered_count(6) == 1);
  CHECK("reboot recovers wrapped history without writes", meas_store_recover() && ordered_count(0) == 32386U);

  /* The next sector to recycle is sector 1. Save it, then cut its erase at
     many boundaries; surviving sectors must remain ordered and appendable. */
  uint8_t *region = malloc(CFG_MEAS_CHANNEL_BYTES);
  memcpy(region, flash + CFG_MEAS_BASE_ADDR, CFG_MEAS_CHANNEL_BYTES);
  all_ok = true;
  for (int cut = 0; cut <= 4096; cut += 128)
  {
    memcpy(flash + CFG_MEAS_BASE_ADDR, region, CFG_MEAS_CHANNEL_BYTES);
    meas_store_recover();
    erase_budget = cut;
    (void)meas_store_append(0, 1, &value);
    erase_budget = -1;
    all_ok &= meas_store_recover();
    unsigned count = ordered_count(0);
    all_ok &= count != UINT32_MAX && count >= 32259U;
    all_ok &= meas_store_append(0, 2, &value) && ordered_count(0) != UINT32_MAX;
  }
  free(region);
  CHECK("partial erase during wrap preserves all other sectors and recovers", all_ok);
  meas_store_bounds(0, &begin, &end);
  uint32_t tail_address = sector_address(0, (uint32_t)((end - 1U) / 128U)) + 32U;
  flash[tail_address + 4] ^= 0x40;
  CHECK("CRC rejects a corrupted committed record", meas_store_read(0, end - 1U, &record) == MEAS_READ_GAP);
  read_failure = true;
  CHECK("bus failure is distinct from a missing record", meas_store_read(1, 129, &record) == MEAS_READ_IO);
  CHECK("recovery fails closed on a read error", !meas_store_recover() && !meas_store_append(1, 5, &value));
  read_failure = false;
  CHECK("recovery retries without clearing history", meas_store_recover() && ordered_count(1) == 1);
  all_ok = true;
  for (unsigned i = 0; i < CFG_FWSTORE_SIZE; ++i) all_ok &= flash[i] == 0xA5;
  for (unsigned i = 0xB00000; i < sizeof(flash); ++i) all_ok &= flash[i] == 0x5A;
  CHECK("firmware update and future/test regions remain byte-for-byte unchanged", all_ok);
  return failures ? 1 : 0;
}
