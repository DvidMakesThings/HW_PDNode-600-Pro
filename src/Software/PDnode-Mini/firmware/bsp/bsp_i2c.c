/**
 * @file    bsp_i2c.c
 * @brief   Board support: I2C1 "local" bus.
 */

#include "bsp_i2c.h"

#include "CONFIG.h"
#include "mx_hal_def.h"
#include "FreeRTOS.h"
#include "semphr.h"

/** Recursive mutex serialising bus access, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;
/** Number of failed transfers. */
static uint32_t s_errors;

/**
 * @brief  Convert a 7-bit address to the format expected by the HAL.
 * @param  addr7  7-bit device address.
 * @return Address shifted into bits 7:1.
 */
static uint32_t hal_addr(uint8_t addr7)
{
  return (uint32_t)addr7 << 1;
}

/**
 * @brief  Account for the result of a transfer and release the bus.
 * @param  status  HAL status of the transfer.
 * @return true when the transfer succeeded.
 */
static bool finish(hal_status_t status)
{
  if (status != HAL_OK)
  {
    s_errors++;
  }
  bsp_i2c_unlock();
  return status == HAL_OK;
}

/**
 * @brief  Create the bus mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void bsp_i2c_init(void)
{
  s_mutex = xSemaphoreCreateRecursiveMutexStatic(&s_mutex_storage);
}

/**
 * @brief  Take exclusive ownership of the bus.
 * @param  None
 * @return true when the bus was obtained within CFG_BUS_LOCK_TIMEOUT_MS.
 */
bool bsp_i2c_lock(void)
{
  if (xTaskGetSchedulerState() != taskSCHEDULER_RUNNING)
  {
    return true; /* single context before the scheduler runs */
  }
  return xSemaphoreTakeRecursive(s_mutex, pdMS_TO_TICKS(CFG_BUS_LOCK_TIMEOUT_MS)) == pdTRUE;
}

/**
 * @brief  Release the bus taken with bsp_i2c_lock().
 * @param  None
 * @return None
 */
void bsp_i2c_unlock(void)
{
  if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
  {
    (void)xSemaphoreGiveRecursive(s_mutex);
  }
}

/**
 * @brief  Check whether a device acknowledges its address.
 * @param  addr7  7-bit device address.
 * @return true when the device answered.
 */
bool bsp_i2c_probe(uint8_t addr7)
{
  bool present;

  if (!bsp_i2c_lock())
  {
    return false;
  }
  present = (HAL_I2C_MASTER_PollForSlaveReady(mx_i2c1_i2c_gethandle(), hal_addr(addr7),
                                              CFG_I2C_TIMEOUT_MS) == HAL_OK);
  bsp_i2c_unlock();
  return present;
}

/**
 * @brief  Write raw bytes to a device.
 * @param  addr7  7-bit device address.
 * @param  data   Bytes to write.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_write(uint8_t addr7, const uint8_t *data, size_t len)
{
  if (!bsp_i2c_lock())
  {
    return false;
  }
  return finish(HAL_I2C_MASTER_Transmit(mx_i2c1_i2c_gethandle(), hal_addr(addr7), data,
                                        (uint32_t)len, CFG_I2C_TIMEOUT_MS));
}

/**
 * @brief  Read raw bytes from a device.
 * @param  addr7  7-bit device address.
 * @param  data   Receives the bytes.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_read(uint8_t addr7, uint8_t *data, size_t len)
{
  if (!bsp_i2c_lock())
  {
    return false;
  }
  return finish(HAL_I2C_MASTER_Receive(mx_i2c1_i2c_gethandle(), hal_addr(addr7), data,
                                       (uint32_t)len, CFG_I2C_TIMEOUT_MS));
}

/**
 * @brief  Write to a device register with an 8-bit register address.
 * @param  addr7  7-bit device address.
 * @param  reg    Register address.
 * @param  data   Bytes to write.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_write_reg(uint8_t addr7, uint8_t reg, const uint8_t *data, size_t len)
{
  if (!bsp_i2c_lock())
  {
    return false;
  }
  return finish(HAL_I2C_MASTER_MemWrite(mx_i2c1_i2c_gethandle(), hal_addr(addr7), reg,
                                        HAL_I2C_MEM_ADDR_8BIT, data, (uint32_t)len,
                                        CFG_I2C_TIMEOUT_MS));
}

/**
 * @brief  Read from a device register with an 8-bit register address.
 * @param  addr7  7-bit device address.
 * @param  reg    Register address.
 * @param  data   Receives the bytes.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_read_reg(uint8_t addr7, uint8_t reg, uint8_t *data, size_t len)
{
  if (!bsp_i2c_lock())
  {
    return false;
  }
  return finish(HAL_I2C_MASTER_MemRead(mx_i2c1_i2c_gethandle(), hal_addr(addr7), reg,
                                       HAL_I2C_MEM_ADDR_8BIT, data, (uint32_t)len,
                                       CFG_I2C_TIMEOUT_MS));
}

/**
 * @brief  Write to a memory device with a 16-bit memory address.
 * @param  addr7  7-bit device address.
 * @param  mem    Memory address.
 * @param  data   Bytes to write.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_write_mem16(uint8_t addr7, uint16_t mem, const uint8_t *data, size_t len)
{
  if (!bsp_i2c_lock())
  {
    return false;
  }
  return finish(HAL_I2C_MASTER_MemWrite(mx_i2c1_i2c_gethandle(), hal_addr(addr7), mem,
                                        HAL_I2C_MEM_ADDR_16BIT, data, (uint32_t)len,
                                        CFG_I2C_TIMEOUT_MS));
}

/**
 * @brief  Read from a memory device with a 16-bit memory address.
 * @param  addr7  7-bit device address.
 * @param  mem    Memory address.
 * @param  data   Receives the bytes.
 * @param  len    Number of bytes.
 * @return true on success.
 */
bool bsp_i2c_read_mem16(uint8_t addr7, uint16_t mem, uint8_t *data, size_t len)
{
  if (!bsp_i2c_lock())
  {
    return false;
  }
  return finish(HAL_I2C_MASTER_MemRead(mx_i2c1_i2c_gethandle(), hal_addr(addr7), mem,
                                       HAL_I2C_MEM_ADDR_16BIT, data, (uint32_t)len,
                                       CFG_I2C_TIMEOUT_MS));
}

/**
 * @brief  Number of failed transfers since start-up (diagnostics).
 * @param  None
 * @return Error counter.
 */
uint32_t bsp_i2c_error_count(void)
{
  return s_errors;
}
