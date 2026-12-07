/**
 * @file    pac1720.c
 * @brief   Driver for the Microchip PAC1720 dual current and voltage monitor:
 *          bus access. The conversions are in pac1720_conv.c.
 */

#include "pac1720.h"

#include <stddef.h>

#include "CONFIG.h"
#include "bsp_smbus.h"

#define PRODUCT_ID_PAC1720    0x57U  /**< Product ID register of the PAC1720. */
#define MANUFACTURER_ID_SMSC  0x5DU  /**< Manufacturer ID register. */

/**
 * @brief  Read a 16-bit result. Reading the high byte latches the low byte.
 * @param  reg    Address of the high byte.
 * @param  value  Receives the result.
 * @return true on success.
 */
static bool read_word(uint8_t reg, uint16_t *value)
{
  uint8_t high = 0U;
  uint8_t low = 0U;

  if (!bsp_smbus_read_byte(CFG_PAC1720_SMBUS_ADDR, reg, &high) ||
      !bsp_smbus_read_byte(CFG_PAC1720_SMBUS_ADDR, (uint8_t)(reg + 1U), &low))
  {
    return false;
  }
  *value = (uint16_t)(((uint16_t)high << 8) | low);
  return true;
}

/**
 * @brief  Write a register and read it back.
 * @param  reg    Register address.
 * @param  value  Value to write.
 * @return true when the register holds the value.
 */
static bool write_verified(uint8_t reg, uint8_t value)
{
  uint8_t back = 0U;

  return bsp_smbus_write_byte(CFG_PAC1720_SMBUS_ADDR, reg, value) &&
         bsp_smbus_read_byte(CFG_PAC1720_SMBUS_ADDR, reg, &back) && (back == value);
}

/**
 * @brief  Change some bits of a register and read the register back.
 * @param  reg    Register address.
 * @param  mask   Bits to change.
 * @param  value  New content of these bits.
 * @return true when the register holds the new content.
 */
static bool update_verified(uint8_t reg, uint8_t mask, uint8_t value)
{
  uint8_t current = 0U;

  if (!bsp_smbus_read_byte(CFG_PAC1720_SMBUS_ADDR, reg, &current))
  {
    return false;
  }
  return write_verified(reg, (uint8_t)((current & (uint8_t)~mask) | (value & mask)));
}

/**
 * @brief  Check product and manufacturer ID.
 * @param  None
 * @return true when a PAC1720 answered.
 */
bool pac1720_identify(void)
{
  uint8_t product = 0U;
  uint8_t manufacturer = 0U;

  return bsp_smbus_read_byte(CFG_PAC1720_SMBUS_ADDR, PAC1720_REG_PRODUCT_ID, &product) &&
         bsp_smbus_read_byte(CFG_PAC1720_SMBUS_ADDR, PAC1720_REG_MANUFACTURER_ID, &manufacturer) &&
         (product == PRODUCT_ID_PAC1720) && (manufacturer == MANUFACTURER_ID_SMSC);
}

/**
 * @brief  Read bus voltage and shunt current of one channel.
 * @param  channel      Channel 0 or 1.
 * @param  shunt_uohm   Shunt resistance in micro-ohm.
 * @param  measurement  Receives the measurement.
 * @return true on success.
 */
bool pac1720_measure(uint8_t channel, uint32_t shunt_uohm, pac1720_measurement_t *measurement)
{
  uint16_t source = 0U;
  uint16_t sense = 0U;
  uint8_t sense_config = 0U;

  if ((measurement == NULL) || (channel >= PAC1720_CHANNEL_COUNT) || (shunt_uohm == 0U))
  {
    return false;
  }
  if (!read_word((channel == 0U) ? PAC1720_REG_VSOURCE1_HIGH : PAC1720_REG_VSOURCE2_HIGH, &source) ||
      !read_word((channel == 0U) ? PAC1720_REG_VSENSE1_HIGH : PAC1720_REG_VSENSE2_HIGH, &sense) ||
      !bsp_smbus_read_byte(CFG_PAC1720_SMBUS_ADDR,
                           (channel == 0U) ? PAC1720_REG_VSENSE1_CONFIG : PAC1720_REG_VSENSE2_CONFIG, &sense_config))
  {
    return false;
  }

  measurement->voltage_mv = pac1720_source_mv(source);
  measurement->current_ma = pac1720_sense_ma(sense, sense_config, shunt_uohm);
  measurement->full_scale_ma = pac1720_full_scale_ma((uint8_t)(sense_config & 0x03U), shunt_uohm);
  measurement->sense_config = sense_config;
  return true;
}

/**
 * @brief  Write the sampling configuration, the limits and the alert mask of
 *         one channel and read them back.
 * @param  channel     Channel 0 or 1.
 * @param  shunt_uohm  Shunt resistance in micro-ohm.
 * @param  config      Configuration to write.
 * @return true when the device holds the configuration.
 */
bool pac1720_configure(uint8_t channel, uint32_t shunt_uohm, const pac1720_channel_config_t *config)
{
  uint8_t sense_config;
  uint8_t source_config;
  uint8_t source_shift;
  uint8_t mask_shift;
  uint8_t mask_bits = 0U;

  if ((channel >= PAC1720_CHANNEL_COUNT) || (shunt_uohm == 0U) || !pac1720_config_valid(config, shunt_uohm))
  {
    return false;
  }

  sense_config = (uint8_t)((config->current_sample_time << 4) | (config->current_averaging << 2) |
                           config->current_range);
  source_config = (uint8_t)((config->voltage_sample_time << 2) | config->voltage_averaging);
  source_shift = (channel == 0U) ? 0U : 4U;
  mask_shift = (channel == 0U) ? 0U : 2U;

  /* A set mask bit keeps the measurement from asserting ALERT. */
  if (!config->alert_voltage)
  {
    mask_bits |= 0x01U;
  }
  if (!config->alert_current)
  {
    mask_bits |= 0x02U;
  }

  return write_verified((channel == 0U) ? PAC1720_REG_VSENSE1_CONFIG : PAC1720_REG_VSENSE2_CONFIG, sense_config) &&
         update_verified(PAC1720_REG_VSOURCE_CONFIG, (uint8_t)(0x0FU << source_shift),
                         (uint8_t)(source_config << source_shift)) &&
         write_verified((channel == 0U) ? PAC1720_REG_VSENSE1_LIMIT_HIGH : PAC1720_REG_VSENSE2_LIMIT_HIGH,
                        (uint8_t)pac1720_current_limit_code(config->current_high_ma, config->current_range,
                                                            shunt_uohm)) &&
         write_verified((channel == 0U) ? PAC1720_REG_VSENSE1_LIMIT_LOW : PAC1720_REG_VSENSE2_LIMIT_LOW,
                        (uint8_t)pac1720_current_limit_code(config->current_low_ma, config->current_range,
                                                            shunt_uohm)) &&
         write_verified((channel == 0U) ? PAC1720_REG_VSOURCE1_LIMIT_HIGH : PAC1720_REG_VSOURCE2_LIMIT_HIGH,
                        pac1720_voltage_limit_code(config->voltage_high_mv)) &&
         write_verified((channel == 0U) ? PAC1720_REG_VSOURCE1_LIMIT_LOW : PAC1720_REG_VSOURCE2_LIMIT_LOW,
                        pac1720_voltage_limit_code(config->voltage_low_mv)) &&
         update_verified(PAC1720_REG_CHANNEL_MASK, (uint8_t)(0x03U << mask_shift), (uint8_t)(mask_bits << mask_shift));
}

/**
 * @brief  Read both limit status registers. The device clears them when they
 *         are read; a limit that is still violated is set again after the
 *         next conversion.
 * @param  status  Receives the PAC1720_LIMIT_* bits of channel 0 and 1.
 * @param  raw     Receives the content of registers 04h and 05h. May be NULL.
 * @return true on success.
 */
bool pac1720_read_limit_status(uint8_t status[PAC1720_CHANNEL_COUNT], uint8_t raw[2])
{
  uint8_t high = 0U;
  uint8_t low = 0U;

  if ((status == NULL) || !bsp_smbus_read_byte(CFG_PAC1720_SMBUS_ADDR, PAC1720_REG_HIGH_LIMIT_STATUS, &high) ||
      !bsp_smbus_read_byte(CFG_PAC1720_SMBUS_ADDR, PAC1720_REG_LOW_LIMIT_STATUS, &low))
  {
    return false;
  }
  for (uint8_t channel = 0U; channel < PAC1720_CHANNEL_COUNT; channel++)
  {
    uint8_t shift = (uint8_t)(channel * 2U);
    uint8_t bits = 0U;

    /* Per channel: bit0 = VSOURCE, bit1 = VSENSE. */
    if (((high >> shift) & 0x01U) != 0U)
    {
      bits |= PAC1720_LIMIT_VOLTAGE_HIGH;
    }
    if (((low >> shift) & 0x01U) != 0U)
    {
      bits |= PAC1720_LIMIT_VOLTAGE_LOW;
    }
    if (((high >> shift) & 0x02U) != 0U)
    {
      bits |= PAC1720_LIMIT_CURRENT_HIGH;
    }
    if (((low >> shift) & 0x02U) != 0U)
    {
      bits |= PAC1720_LIMIT_CURRENT_LOW;
    }
    status[channel] = bits;
  }
  if (raw != NULL)
  {
    raw[0] = high;
    raw[1] = low;
  }
  return true;
}

/**
 * @brief  Read one register (diagnostics). Reading register 04h or 05h clears
 *         the limit status.
 * @param  reg    Register address.
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool pac1720_read_reg(uint8_t reg, uint8_t *value)
{
  return (value != NULL) && bsp_smbus_read_byte(CFG_PAC1720_SMBUS_ADDR, reg, value);
}
