/**
 * @file    test_measurement_service.c
 * @brief   Test central snapshot capture, queue bounds and bounded page readers.
 */
#include <stdlib.h>
#define pdPASS 1
#define xTaskCreate(function, name, stack, argument, priority, handle) pdPASS
#define xSemaphoreCreateMutex() ((SemaphoreHandle_t)malloc(sizeof(StaticSemaphore_t)))
#define vSemaphoreDelete(handle) free(handle)
#include "measurement_log.c"
#include "w25q128jv.h"
#include <stdio.h>

static uint8_t flash[CFG_W25Q_SIZE_BYTES];
static sample_t queued[CFG_MEAS_QUEUE_DEPTH];
static unsigned queued_count;
static uint32_t now_ms;
static unsigned flash_calls;
static unsigned snapshot_calls;
static bool stale;
static bool valid = true;
static bool update_active;
static bool flash_error;
static bool port_on = true;
static unsigned failures;
#define CHECK(name, condition) do { bool pass = (condition); printf("%s %s\n", pass ? "PASS" : "FAIL", name); failures += !pass; } while (0)

/**
 * @brief  Simulate queue allocation.
 * @param  count  Capacity.
 * @param  bytes  Sample size.
 * @return Queue handle.
 */
QueueHandle_t xQueueCreate(unsigned count, unsigned bytes)
{
  if (count != CFG_MEAS_QUEUE_DEPTH || bytes != sizeof(sample_t)) abort();
  return queued;
}

/**
 * @brief  Enqueue snapshots and enforce nonblocking operation.
 * @param  queue    Queue handle.
 * @param  item     Sample.
 * @param  timeout  Must be zero.
 * @return Success unless full.
 */
int xQueueSend(QueueHandle_t queue, const void *item, uint32_t timeout)
{
  if (timeout) abort();
  if (queued_count == CFG_MEAS_QUEUE_DEPTH) return 0;
  memcpy(&queued[queued_count++], item, sizeof(sample_t));
  return pdTRUE;
}

/**
 * @brief  Unused queue receive stub (worker is not scheduled in this test).
 * @param  queue    Unused.
 * @param  item     Unused.
 * @param  timeout  Unused.
 * @return Failure.
 */
int xQueueReceive(QueueHandle_t queue, void *item, uint32_t timeout) { return 0; }

/**
 * @brief  No-op queue deletion.
 * @param  queue  Unused.
 * @return None
 */
void vQueueDelete(QueueHandle_t queue) { }

/**
 * @brief  Test acquisition clock.
 * @param  None
 * @return Milliseconds.
 */
uint32_t bsp_millis(void) { return now_ms; }

/**
 * @brief  Test uptime clock.
 * @param  None
 * @return Seconds.
 */
uint32_t bsp_uptime_s(void) { return now_ms / 1000U; }

/**
 * @brief  Supply a PD cache snapshot with deliberately unrelated contract values.
 * @param  port  Port number.
 * @param  out   Snapshot.
 * @return true.
 */
bool pd_ports_get(uint8_t port, pd_port_info_t *out)
{
  ++snapshot_calls;
  memset(out, 0x55, sizeof(*out));
  out->enabled = port_on;
  out->output_valid = true;
  out->output_high = port_on;
  out->vbus_valid = valid;
  out->vbus_mv = 5000U + port;
  out->vbus_ms = stale ? now_ms - 3000U : now_ms;
  return true;
}

/**
 * @brief  Supply a USB-A cache snapshot.
 * @param  port  Port number.
 * @param  out   Snapshot.
 * @return true.
 */
bool usba_ports_get(uint8_t port, usba_port_info_t *out)
{
  ++snapshot_calls;
  memset(out, 0, sizeof(*out));
  out->enabled = port_on;
  out->output_active = port_on;
  out->meas_valid = valid;
  out->meas_ms = stale ? now_ms - 3000U : now_ms;
  out->voltage_mv = 5100;
  out->current_ma = -123;
  out->power_mw = 627;
  return true;
}

/**
 * @brief  Supply the input cache snapshot.
 * @param  out  Snapshot.
 * @return None
 */
void power_mon_get(power_mon_data_t *out)
{
  ++snapshot_calls;
  *out = (power_mon_data_t){.valid = valid, .vin_mv = 18000, .input_ma = 2000, .input_mw = 36000};
}

/**
 * @brief  Simulate update activity.
 * @param  out  Status.
 * @return None
 */
void fw_update_get_status(fwup_status_t *out)
{
  out->state = update_active ? FWUP_STATE_RECEIVING : FWUP_STATE_IDLE;
}

/**
 * @brief  No-op task registration.
 * @param  name        Unused.
 * @param  supervised  Unused.
 * @return None
 */
void health_task_register(const char *name, bool supervised) { }

/**
 * @brief  No-op diagnostic output.
 * @param  level   Unused.
 * @param  format  Unused.
 * @return None
 */
void syslog_write(syslog_level_t level, const char *format, ...) { }

/**
 * @brief  Simulate flash reads and count all hardware access.
 * @param  address  Address.
 * @param  data     Destination.
 * @param  len      Length.
 * @return Status.
 */
w25q_status_t w25q_read(uint32_t address, uint8_t *data, size_t len)
{
  ++flash_calls;
  if (flash_error) return W25Q_ERR_BUS;
  memcpy(data, flash + address, len);
  return W25Q_OK;
}

/**
 * @brief  Simulate NOR programming.
 * @param  address  Address.
 * @param  data     Source.
 * @param  len      Length.
 * @return Status.
 */
w25q_status_t w25q_program(uint32_t address, const uint8_t *data, size_t len)
{
  ++flash_calls;
  for (size_t i = 0; i < len; ++i) flash[address + i] &= data[i];
  return W25Q_OK;
}

/**
 * @brief  Simulate erase.
 * @param  address  Address.
 * @param  len      Length.
 * @return Status.
 */
w25q_status_t w25q_erase(uint32_t address, size_t len)
{
  ++flash_calls;
  memset(flash + address, 0xFF, len);
  return W25Q_OK;
}

/**
 * @brief  Run acquisition, overflow, pagination and update contention checks.
 * @param  None
 * @return Failure count.
 */
int main(void)
{
  CHECK("background logger allocates successfully", measurement_log_start());
  for (now_ms = 0; now_ms < 2000; now_ms += 100) measurement_log_capture();
  CHECK("central capture queues exactly once a second with no flash access",
        queued_count == 1 && flash_calls == 0 && snapshot_calls == 7 && queued[0].uptime_s == 1);
  CHECK("PD snapshots contain measured voltage only, never contract current/power",
        queued[0].values[0].valid == MEAS_VOLTAGE && queued[0].values[0].voltage_mv == 5001 &&
        queued[0].values[0].current_ma == 0 && queued[0].values[0].power_mw == 0);
  CHECK("USB-A and supply preserve original signed values",
        queued[0].values[4].current_ma == -123 && queued[0].values[6].power_mw == 36000);
  stale = true;
  measurement_log_capture();
  CHECK("stale cached port measurements are unavailable", queued[1].values[0].valid == 0 && queued[1].values[4].valid == 0);
  valid = false;
  now_ms = 3000;
  measurement_log_capture();
  CHECK("invalid acquisition marks supply unavailable", queued[2].values[6].valid == 0);
  now_ms = 6000;
  measurement_log_capture();
  CHECK("missed acquisition periods are counted without fabricating samples", s_dropped == 2 && queued_count == 4);
  for (unsigned i = 0; i < CFG_MEAS_QUEUE_DEPTH; ++i)
  {
    now_ms += 1000;
    measurement_log_capture();
  }
  CHECK("queue overflow is nonblocking and reported", queued_count == CFG_MEAS_QUEUE_DEPTH && s_dropped == 6);
  CHECK("capture remains independent of flash and UI activity", flash_calls == 0);
  memset(flash, 0xFF, sizeof(flash));
  s_ready = meas_store_recover();
  for (unsigned i = 0; i < 500; ++i) meas_store_append(0, i, &queued[0].values[0]);
  meas_page_t page;
  CHECK("page is bounded to 64 cursor positions", measurement_log_page(0, 0, 0, false, &page) && page.count == 64);
  uint64_t end = page.end, cursor = page.next;
  unsigned count = page.count;
  meas_store_append(0, 500, &queued[0].values[0]);
  while (cursor < end)
  {
    if (!measurement_log_page(0, cursor, end, false, &page)) abort();
    cursor = page.next;
    count += page.count;
  }
  CHECK("snapshot excludes samples appended after export began", count == 500 && cursor == end);
  CHECK("recent view skips old cursors after a long browser absence",
        measurement_log_page(0, 129, 0, true, &page) && page.next >= page.end - 320);
  unsigned before = flash_calls;
  update_active = true;
  CHECK("history reads yield to firmware upload without touching flash",
        !measurement_log_page(0, 0, 0, false, &page) && flash_calls == before);
  update_active = false;
  flash_error = true;
  CHECK("read errors do not return a successful partial history page", !measurement_log_page(0, 0, 0, false, &page));
  flash_error = false;
  valid = true;
  stale = false;
  port_on = false;
  queued_count = 0;
  now_ms += 1000;
  measurement_log_capture();
  CHECK("ports with the output off are marked as not logged, supply still captured",
        queued_count == 1 && queued[0].values[0].valid == SAMPLE_PORT_OFF &&
        queued[0].values[3].valid == SAMPLE_PORT_OFF && queued[0].values[4].valid == SAMPLE_PORT_OFF &&
        queued[0].values[5].valid == SAMPLE_PORT_OFF && queued[0].values[6].valid == 7U);
  uint64_t pd_begin, pd_end, usb_begin, usb_end, in_begin, in_end, after;
  meas_store_bounds(0, &pd_begin, &pd_end);
  meas_store_bounds(4, &usb_begin, &usb_end);
  meas_store_bounds(6, &in_begin, &in_end);
  log_sample(&queued[0]);
  bool pd_same = meas_store_bounds(0, &pd_begin, &after) && after == pd_end;
  bool usb_same = meas_store_bounds(4, &usb_begin, &after) && after == usb_end;
  CHECK("nothing is logged for ports that are off; supply is logged",
        pd_same && usb_same && meas_store_bounds(6, &in_begin, &after) && after > in_end);
  port_on = true;
  queued_count = 0;
  now_ms += 1000;
  measurement_log_capture();
  log_sample(&queued[0]);
  CHECK("logging resumes when the port is switched on",
        meas_store_bounds(0, &pd_begin, &after) && after > pd_end && queued[0].values[0].valid == MEAS_VOLTAGE);
  meas_record_t before_clear;
  uint64_t old_cursor;
  meas_store_bounds(6, &in_begin, &old_cursor);
  CHECK("supply history exists before clearing", meas_store_read(6, old_cursor - 1U, &before_clear) == MEAS_READ_OK);
  flash[CFG_MEAS_BASE_ADDR - 1U] = 0x5A;
  flash[CFG_MEAS_BASE_ADDR + MEAS_CHANNELS * CFG_MEAS_CHANNEL_BYTES] = 0xA5;
  sample_t old_sample = queued[0];
  now_ms += 5000;
  CHECK("a clear request is accepted and reported as running",
        measurement_log_request_clear() && measurement_log_clearing());
  clear_history();
  bool blank = true;
  for (uint32_t i = 0; i < MEAS_CHANNELS * CFG_MEAS_CHANNEL_BYTES; ++i) blank = blank && flash[CFG_MEAS_BASE_ADDR + i] == 0xFF;
  CHECK("clearing erases all seven rings and nothing outside them",
        blank && !measurement_log_clearing() && flash[CFG_MEAS_BASE_ADDR - 1U] == 0x5A &&
        flash[CFG_MEAS_BASE_ADDR + MEAS_CHANNELS * CFG_MEAS_CHANNEL_BYTES] == 0xA5);
  bool empty = true;
  for (uint8_t ch = 0; ch < MEAS_CHANNELS; ++ch) empty = empty && meas_store_bounds(ch, &in_begin, &in_end) && in_begin == in_end;
  CHECK("all channels are empty after clearing", empty);
  log_sample(&old_sample);
  CHECK("samples taken before the request are not written after the clear",
        meas_store_bounds(6, &in_begin, &in_end) && in_begin == in_end);
  queued_count = 0;
  measurement_log_capture();
  log_sample(&queued[0]);
  meas_record_t after_clear;
  CHECK("new samples continue the running boot session",
        meas_store_bounds(6, &in_begin, &in_end) && meas_store_read(6, in_end - 1U, &after_clear) == MEAS_READ_OK &&
        after_clear.boot == before_clear.boot);
  CHECK("a reader cursor from before the clear restarts at the new history",
        measurement_log_page(6, old_cursor, 0, true, &page) && page.count == 1);
  return failures ? 1 : 0;
}
