/**
 * @file    at24c256.c
 * @brief   Driver for the Microchip AT24C256C 256 kbit I2C EEPROM.
 */

#include "at24c256.h"

#include "CONFIG.h"
#include "bsp_i2c.h"
#include "bsp_system.h"

/** Largest block read in one transfer. */
#define READ_CHUNK_BYTES  64U

/**
 * @brief  Check that a range lies inside the device.
 * @param  address  First byte.
 * @param  len      Length in bytes.
 * @return true when the range is valid.
 */
static bool range_valid(uint16_t address, size_t len)
{
  return ((uint32_t)address < CFG_EEPROM_SIZE_BYTES) &&
         (len <= (CFG_EEPROM_SIZE_BYTES - (uint32_t)address));
}

/**
 * @brief  Wait for the end of the internal write cycle by polling for an
 *         acknowledge.
 * @param  None
 * @return true when the device answered again in time.
 */
static bool wait_write_cycle(void)
{
  for (uint32_t i = 0U; i < (CFG_EEPROM_WRITE_CYCLE_MS * 4U); i++)
  {
    bsp_delay_ms(1U);
    if (bsp_i2c_probe(CFG_EEPROM_I2C_ADDR))
    {
      return true;
    }
  }
  return false;
}

/**
 * @brief  Check whether the EEPROM answers.
 * @param  None
 * @return true when the device acknowledged its address.
 */
bool at24c256_probe(void)
{
  return bsp_i2c_probe(CFG_EEPROM_I2C_ADDR);
}

/**
 * @brief  Read data.
 * @param  address  First byte to read.
 * @param  data     Receives the data.
 * @param  len      Number of bytes.
 * @return true on success.
 */
bool at24c256_read(uint16_t address, uint8_t *data, size_t len)
{
  bool ok = (data != NULL) && range_valid(address, len);

  while (ok && (len > 0U))
  {
    size_t chunk = (len > READ_CHUNK_BYTES) ? READ_CHUNK_BYTES : len;

    ok = bsp_i2c_read_mem16(CFG_EEPROM_I2C_ADDR, address, data, chunk);
    address = (uint16_t)(address + chunk);
    data += chunk;
    len -= chunk;
  }
  return ok;
}

/**
 * @brief  Write data. The range may span pages; the function waits for the
 *         internal write cycle after every page.
 * @param  address  First byte to write.
 * @param  data     Data to write.
 * @param  len      Number of bytes.
 * @return true on success.
 */
bool at24c256_write(uint16_t address, const uint8_t *data, size_t len)
{
  bool ok = (data != NULL) && range_valid(address, len);

  while (ok && (len > 0U))
  {
    /* A write must not cross a page boundary. */
    size_t room = CFG_EEPROM_PAGE_BYTES - ((size_t)address % CFG_EEPROM_PAGE_BYTES);
    size_t chunk = (len > room) ? room : len;

    ok = bsp_i2c_write_mem16(CFG_EEPROM_I2C_ADDR, address, data, chunk) && wait_write_cycle();
    address = (uint16_t)(address + chunk);
    data += chunk;
    len -= chunk;
  }
  return ok;
}
