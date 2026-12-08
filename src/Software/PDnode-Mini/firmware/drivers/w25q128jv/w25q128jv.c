/**
 * @file    w25q128jv.c
 * @brief   Driver for the Winbond W25Q128JV 128 Mbit serial NOR flash on XSPI1.
 */

#include "w25q128jv.h"

#include "CONFIG.h"
#include "bsp_system.h"
#include "bsp_xspi.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

/** @name Instructions
 *  @{ */
#define CMD_WRITE_ENABLE      0x06U
#define CMD_READ_STATUS1      0x05U
#define CMD_PAGE_PROGRAM      0x02U
#define CMD_FAST_READ         0x0BU
#define CMD_SECTOR_ERASE_4K   0x20U
#define CMD_BLOCK_ERASE_64K   0xD8U
#define CMD_READ_JEDEC_ID     0x9FU
/** @} */

#define STATUS1_BUSY          0x01U  /**< Erase or program in progress. */
#define STATUS1_WEL           0x02U  /**< Write enable latch. */
#define FAST_READ_DUMMY       8U     /**< Dummy clocks of the fast read instruction. */
#define READ_CHUNK_BYTES      4096U  /**< Largest single read transfer. */

/** Device mutex, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;

/**
 * @brief  Take the device mutex.
 * @param  None
 * @return true when the mutex was obtained (or the scheduler is not running).
 */
static bool lock(void)
{
  if (xTaskGetSchedulerState() != taskSCHEDULER_RUNNING)
  {
    return true;
  }
  return xSemaphoreTake(s_mutex, pdMS_TO_TICKS(CFG_W25Q_BLOCK_ERASE_MS * 2U)) == pdTRUE;
}

/**
 * @brief  Release the device mutex.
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
 * @brief  Read status register 1.
 * @param  status  Receives the register.
 * @return true on success.
 */
static bool read_status(uint8_t *status)
{
  const bsp_xspi_command_t command = { .instruction = CMD_READ_STATUS1, .data_lines = 1U };

  return bsp_xspi_read(&command, status, 1U);
}

/**
 * @brief  Set the write enable latch and confirm that it is set.
 * @param  None
 * @return true on success.
 */
static bool write_enable(void)
{
  const bsp_xspi_command_t command = { .instruction = CMD_WRITE_ENABLE };
  uint8_t status = 0U;

  return bsp_xspi_command(&command) && read_status(&status) && ((status & STATUS1_WEL) != 0U);
}

/**
 * @brief  Wait until the flash finished an erase or program operation.
 * @param  timeout_ms  Longest time the operation may take.
 * @return ::W25Q_OK, ::W25Q_ERR_BUS or ::W25Q_ERR_TIMEOUT.
 */
static w25q_status_t wait_ready(uint32_t timeout_ms)
{
  uint32_t start = bsp_millis();
  uint8_t status = 0U;

  for (;;)
  {
    if (!read_status(&status))
    {
      return W25Q_ERR_BUS;
    }
    if ((status & STATUS1_BUSY) == 0U)
    {
      return W25Q_OK;
    }
    if ((bsp_millis() - start) > timeout_ms)
    {
      return W25Q_ERR_TIMEOUT;
    }
    if ((timeout_ms > 10U) || (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING))
    {
      bsp_delay_ms(1U); /* Let acquisition and communications run during flash busy time. */
    }
  }
}

/**
 * @brief  Check that a range lies inside the device.
 * @param  address  First byte.
 * @param  len      Length in bytes.
 * @return true when the range is valid.
 */
static bool range_valid(uint32_t address, size_t len)
{
  return (address < CFG_W25Q_SIZE_BYTES) && (len <= (CFG_W25Q_SIZE_BYTES - address));
}

/**
 * @brief  Create the device mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void w25q_init(void)
{
  s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_storage);
}

/**
 * @brief  Read and check the JEDEC ID of the flash.
 * @param  jedec_id  Receives manufacturer, memory type and capacity as
 *                   0x00MMTTCC. May be NULL.
 * @return ::W25Q_OK, ::W25Q_ERR_BUS, ::W25Q_ERR_ID or ::W25Q_ERR_LOCK.
 */
w25q_status_t w25q_probe(uint32_t *jedec_id)
{
  const bsp_xspi_command_t command = { .instruction = CMD_READ_JEDEC_ID, .data_lines = 1U };
  uint8_t id[3] = { 0U, 0U, 0U };
  uint8_t status = 0U;
  bool ok;

  /* The power task's presence check must never wait for a logger/update erase. */
  if ((xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) && (xSemaphoreTake(s_mutex, 0U) != pdTRUE))
  {
    return W25Q_ERR_LOCK;
  }
  if (!read_status(&status) || ((status & STATUS1_BUSY) != 0U))
  {
    unlock();
    return (status & STATUS1_BUSY) ? W25Q_ERR_LOCK : W25Q_ERR_BUS;
  }
  ok = bsp_xspi_read(&command, id, sizeof(id));
  unlock();

  if (!ok)
  {
    return W25Q_ERR_BUS;
  }
  if (jedec_id != NULL)
  {
    *jedec_id = ((uint32_t)id[0] << 16) | ((uint32_t)id[1] << 8) | (uint32_t)id[2];
  }
  if ((id[0] != CFG_W25Q_JEDEC_MANUFACTURER) || (id[1] != CFG_W25Q_JEDEC_MEMORY_TYPE) ||
      (id[2] != CFG_W25Q_JEDEC_CAPACITY))
  {
    return W25Q_ERR_ID;
  }
  return W25Q_OK;
}

/**
 * @brief  Read data.
 * @param  address  First byte to read.
 * @param  data     Receives the data.
 * @param  len      Number of bytes.
 * @return ::W25Q_OK or an error code.
 */
w25q_status_t w25q_read(uint32_t address, uint8_t *data, size_t len)
{
  w25q_status_t result = W25Q_OK;

  if ((data == NULL) || !range_valid(address, len))
  {
    return W25Q_ERR_PARAM;
  }
  if (!lock())
  {
    return W25Q_ERR_LOCK;
  }
  /* A reset or a timed-out caller may leave the device internally busy. */
  result = wait_ready(CFG_W25Q_BLOCK_ERASE_MS);
  while ((len > 0U) && (result == W25Q_OK))
  {
    size_t chunk = (len > READ_CHUNK_BYTES) ? READ_CHUNK_BYTES : len;
    const bsp_xspi_command_t command =
    {
      .instruction  = CMD_FAST_READ,
      .has_address  = true,
      .address      = address,
      .dummy_cycles = FAST_READ_DUMMY,
      .data_lines   = 1U,
    };

    if (!bsp_xspi_read(&command, data, chunk))
    {
      result = W25Q_ERR_BUS;
    }
    address += (uint32_t)chunk;
    data += chunk;
    len -= chunk;
  }
  unlock();
  return result;
}

/**
 * @brief  Program data into erased memory. The range may span pages.
 * @param  address  First byte to program.
 * @param  data     Data to program.
 * @param  len      Number of bytes.
 * @return ::W25Q_OK or an error code.
 */
w25q_status_t w25q_program(uint32_t address, const uint8_t *data, size_t len)
{
  w25q_status_t result = W25Q_OK;

  if ((data == NULL) || !range_valid(address, len))
  {
    return W25Q_ERR_PARAM;
  }
  if (!lock())
  {
    return W25Q_ERR_LOCK;
  }
  result = wait_ready(CFG_W25Q_BLOCK_ERASE_MS);
  while ((len > 0U) && (result == W25Q_OK))
  {
    /* A page program must not cross a page boundary. */
    size_t room = CFG_W25Q_PAGE_BYTES - (address % CFG_W25Q_PAGE_BYTES);
    size_t chunk = (len > room) ? room : len;
    const bsp_xspi_command_t command =
    {
      .instruction = CMD_PAGE_PROGRAM,
      .has_address = true,
      .address     = address,
      .data_lines  = 1U,
    };

    if (!write_enable() || !bsp_xspi_write(&command, data, chunk))
    {
      result = W25Q_ERR_BUS;
    }
    else
    {
      result = wait_ready(CFG_W25Q_PAGE_PROGRAM_MS + 2U);
    }
    address += (uint32_t)chunk;
    data += chunk;
    len -= chunk;
  }
  unlock();
  return result;
}

/**
 * @brief  Erase a range. Start and length must be multiples of the 4 KB sector
 *         size; 64 KB block erases are used where the range allows it.
 *
 * The calling task sleeps between status polls, other tasks keep running.
 *
 * @param  address  First byte of the range.
 * @param  len      Length of the range in bytes.
 * @return ::W25Q_OK or an error code.
 */
w25q_status_t w25q_erase(uint32_t address, size_t len)
{
  w25q_status_t result = W25Q_OK;

  if (!range_valid(address, len) || ((address % CFG_W25Q_SECTOR_BYTES) != 0U) ||
      ((len % CFG_W25Q_SECTOR_BYTES) != 0U))
  {
    return W25Q_ERR_PARAM;
  }
  while ((len > 0U) && (result == W25Q_OK))
  {
    bool block = ((address % CFG_W25Q_BLOCK_BYTES) == 0U) && (len >= CFG_W25Q_BLOCK_BYTES);
    uint32_t unit = block ? CFG_W25Q_BLOCK_BYTES : CFG_W25Q_SECTOR_BYTES;
    const bsp_xspi_command_t command =
    {
      .instruction = block ? CMD_BLOCK_ERASE_64K : CMD_SECTOR_ERASE_4K,
      .has_address = true,
      .address     = address,
    };

    /* The mutex is taken per erase unit so that readers are not locked out
       for the duration of a multi-megabyte erase. */
    if (!lock())
    {
      return W25Q_ERR_LOCK;
    }
    result = wait_ready(CFG_W25Q_BLOCK_ERASE_MS);
    if (result != W25Q_OK)
    {
      unlock();
      return result;
    }
    if (!write_enable() || !bsp_xspi_command(&command))
    {
      result = W25Q_ERR_BUS;
    }
    else
    {
      result = wait_ready(block ? CFG_W25Q_BLOCK_ERASE_MS : CFG_W25Q_SECTOR_ERASE_MS);
    }
    unlock();

    address += unit;
    len -= unit;
  }
  return result;
}
