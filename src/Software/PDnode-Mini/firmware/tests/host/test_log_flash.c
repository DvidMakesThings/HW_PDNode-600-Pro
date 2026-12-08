/**
 * @file    test_log_flash.c
 * @brief   Shared flash driver checks: busy probes, yielding, reset readiness,
 *          page boundaries and serialized commands.
 */
#include "FreeRTOS.h"
#include "semphr.h"
static int mutex_available = 1;
static uint32_t lock_wait;
#undef xSemaphoreTake
#define xSemaphoreTake(m, t) (lock_wait = (t), mutex_available)
#include "w25q128jv.c"
#include <stdio.h>
#include <string.h>

static uint32_t now_ms;
static uint32_t busy_until;
static bool wel;
static unsigned delays;
static unsigned commands;
static unsigned programs;
static unsigned failures;
#define CHECK(name, condition) do { bool pass = (condition); printf("%s %s\n", pass ? "PASS" : "FAIL", name); failures += !pass; } while (0)

/**
 * @brief  Simulated millisecond clock.
 * @param  None
 * @return Milliseconds.
 */
uint32_t bsp_millis(void) { return now_ms; }

/**
 * @brief  Simulate yielding while flash is internally busy.
 * @param  ms  Delay duration.
 * @return None
 */
void bsp_delay_ms(uint32_t ms) { now_ms += ms; ++delays; }

/**
 * @brief  Simulate status, ID and data reads; forbid data commands while busy.
 * @param  command  XSPI command.
 * @param  data     Destination.
 * @param  len      Length.
 * @return Success flag.
 */
bool bsp_xspi_read(const bsp_xspi_command_t *command, uint8_t *data, size_t len)
{
  ++commands;
  if (command->instruction == CMD_READ_STATUS1)
  {
    *data = (now_ms < busy_until ? STATUS1_BUSY : 0U) | (wel ? STATUS1_WEL : 0U);
    return true;
  }
  if (now_ms < busy_until) return false;
  if (command->instruction == CMD_READ_JEDEC_ID)
  {
    data[0] = CFG_W25Q_JEDEC_MANUFACTURER;
    data[1] = CFG_W25Q_JEDEC_MEMORY_TYPE;
    data[2] = CFG_W25Q_JEDEC_CAPACITY;
  }
  else
  {
    memset(data, 0xA5, len);
  }
  return true;
}

/**
 * @brief  Simulate write enable and erase; enforce idle state.
 * @param  command  XSPI command.
 * @return Success flag.
 */
bool bsp_xspi_command(const bsp_xspi_command_t *command)
{
  ++commands;
  if (now_ms < busy_until) return false;
  if (command->instruction == CMD_WRITE_ENABLE)
  {
    wel = true;
    return true;
  }
  if (!wel) return false;
  wel = false;
  busy_until = now_ms + 3U;
  return true;
}

/**
 * @brief  Simulate page programming, rejecting busy state and crossed pages.
 * @param  command  XSPI command.
 * @param  data     Source.
 * @param  len      Length.
 * @return Success flag.
 */
bool bsp_xspi_write(const bsp_xspi_command_t *command, const uint8_t *data, size_t len)
{
  ++commands;
  if (!wel || now_ms < busy_until ||
      command->address / 256U != (command->address + len - 1U) / 256U) return false;
  wel = false;
  ++programs;
  busy_until = now_ms + 2U;
  return true;
}

/**
 * @brief  Run flash driver arbitration and readiness checks.
 * @param  None
 * @return Failure count.
 */
int main(void)
{
  uint8_t data[512] = {0};
  w25q_init();
  mutex_available = 0;
  CHECK("power-task probe never waits for a logger/update mutex",
        w25q_probe(NULL) == W25Q_ERR_LOCK && lock_wait == 0 && commands == 0 && delays == 0);
  mutex_available = 1;
  busy_until = 100;
  CHECK("power-task probe never waits for internally busy flash",
        w25q_probe(NULL) == W25Q_ERR_LOCK && now_ms == 0 && delays == 0);
  CHECK("read after reset waits for ready and yields", w25q_read(0, data, 32) == W25Q_OK &&
        now_ms == 100 && delays == 100 && data[0] == 0xA5);
  CHECK("idle probe still identifies flash", w25q_probe(NULL) == W25Q_OK);
  busy_until = now_ms + 4;
  unsigned before = delays;
  CHECK("program waits for previous operation and yields during program",
        w25q_program(250, data, 32) == W25Q_OK && programs == 2 && delays - before == 8);
  busy_until = now_ms + 4;
  before = delays;
  CHECK("erase waits for previous operation and yields", w25q_erase(CFG_MEAS_BASE_ADDR, 4096) == W25Q_OK &&
        delays - before == 7);
  busy_until = now_ms + CFG_W25Q_BLOCK_ERASE_MS + 100;
  CHECK("stuck-busy read fails instead of treating data as erased", w25q_read(0, data, 32) == W25Q_ERR_TIMEOUT);
  return failures ? 1 : 0;
}
