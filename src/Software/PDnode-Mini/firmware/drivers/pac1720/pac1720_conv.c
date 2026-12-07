/**
 * @file    pac1720_conv.c
 * @brief   PAC1720 conversions between register contents and physical units.
 *          No bus access, so the code can be tested on a PC.
 *
 * Datasheet DS20005386C:
 *  - VSOURCE result: 11 bits, left-aligned in two registers, full scale 40 V
 *    (section 4.5, table 4-2);
 *  - VSENSE result: sign and 6 to 11 data bits depending on the sampling time,
 *    left-aligned, full scale = selected range of 10, 20, 40 or 80 mV
 *    (tables 4-5, 4-6);
 *  - VSOURCE limit: 8 bits, 156.25 mV per step (registers 6-20 to 6-23);
 *  - VSENSE limit: 8-bit two's complement, bit weights 16 to 1024 relative to
 *    the 2047 steps of the sense range (registers 6-16 to 6-19).
 */

#include "pac1720.h"

#include <stddef.h>

#define VSOURCE_DENOMINATOR   2048U   /**< 11-bit source voltage. */
#define VSOURCE_LIMIT_STEPS   256U    /**< 8-bit source voltage limit. */
#define VSENSE_BASE_RANGE_UV  10000U  /**< Smallest sense range: +/-10 mV. */
#define VSENSE_DENOMINATOR    2047    /**< Steps of the sense range at 11 data bits. */
#define VSENSE_LIMIT_WEIGHT   16      /**< Weight of the lowest bit of a sense limit. */

/**
 * @brief  Full-scale sense voltage of a range code.
 * @param  range  Range code; only the two lowest bits are used.
 * @return Full-scale sense voltage in microvolt.
 */
static int64_t range_uv(uint8_t range)
{
  return (int64_t)VSENSE_BASE_RANGE_UV << (range & 0x03U);
}

/**
 * @brief  Convert a source voltage result to mV.
 * @param  raw  Content of the two result registers, high byte first.
 * @return Voltage in mV.
 */
uint32_t pac1720_source_mv(uint16_t raw)
{
  return ((((uint32_t)raw >> 5) * PAC1720_VSOURCE_FULL_SCALE_MV) + (VSOURCE_DENOMINATOR / 2U)) / VSOURCE_DENOMINATOR;
}

/**
 * @brief  Convert a sense voltage result to the current through the shunt.
 * @param  raw           Content of the two result registers, high byte first.
 * @param  sense_config  VSENSE sampling configuration register of the channel.
 * @param  shunt_uohm    Shunt resistance in micro-ohm, not 0.
 * @return Current in mA; positive from SENSE+ to SENSE-.
 */
int32_t pac1720_sense_ma(uint16_t raw, uint8_t sense_config, uint32_t shunt_uohm)
{
  uint32_t sample_sel = ((uint32_t)sense_config >> 4) & 0x07U;
  uint32_t data_bits = (sample_sel < 5U) ? (6U + sample_sel) : 11U;
  int32_t denominator = (int32_t)((1UL << data_bits) - 1U);
  int32_t code = (int32_t)(int16_t)raw;

  if (shunt_uohm == 0U)
  {
    return 0;
  }
  /* The result is left-aligned: sign and data bits are the upper bits. */
  code /= (int32_t)(1L << (16U - (data_bits + 1U)));
  return (int32_t)(((int64_t)code * range_uv(sense_config) * 1000) / ((int64_t)denominator * (int64_t)shunt_uohm));
}

/**
 * @brief  Current that corresponds to the full-scale sense voltage of a range.
 * @param  range       Range code 0..PAC1720_CURRENT_RANGE_MAX.
 * @param  shunt_uohm  Shunt resistance in micro-ohm, not 0.
 * @return Full-scale current in mA.
 */
uint32_t pac1720_full_scale_ma(uint8_t range, uint32_t shunt_uohm)
{
  if (shunt_uohm == 0U)
  {
    return 0U;
  }
  return (uint32_t)((range_uv(range) * 1000) / (int64_t)shunt_uohm);
}

/**
 * @brief  Register code of a voltage limit. One step is 156.25 mV; the value
 *         is rounded to the nearest step and limited to the register range.
 * @param  millivolt  Limit in mV.
 * @return Code for a VSOURCE limit register.
 */
uint8_t pac1720_voltage_limit_code(uint32_t millivolt)
{
  uint32_t code;

  if (millivolt >= PAC1720_VSOURCE_FULL_SCALE_MV)
  {
    return 0xFFU;
  }
  code = ((millivolt * VSOURCE_LIMIT_STEPS) + (PAC1720_VSOURCE_FULL_SCALE_MV / 2U)) / PAC1720_VSOURCE_FULL_SCALE_MV;
  return (code > 0xFFU) ? 0xFFU : (uint8_t)code;
}

/**
 * @brief  Voltage of a voltage limit register code.
 * @param  code  Content of a VSOURCE limit register.
 * @return Limit in mV.
 */
uint32_t pac1720_voltage_limit_mv(uint8_t code)
{
  return ((uint32_t)code * PAC1720_VSOURCE_FULL_SCALE_MV) / VSOURCE_LIMIT_STEPS;
}

/**
 * @brief  Register code of a current limit. One step is 16/2047 of the sense
 *         range; the value is rounded to the nearest step and limited to the
 *         register range.
 * @param  milliamp    Limit in mA.
 * @param  range       Range code 0..PAC1720_CURRENT_RANGE_MAX.
 * @param  shunt_uohm  Shunt resistance in micro-ohm, not 0.
 * @return Code for a VSENSE limit register (two's complement).
 */
int8_t pac1720_current_limit_code(int32_t milliamp, uint8_t range, uint32_t shunt_uohm)
{
  /* mA x micro-ohm = nanovolt across the shunt. */
  int64_t sense_nv = (int64_t)milliamp * (int64_t)shunt_uohm;
  int64_t step_nv_x2047 = (int64_t)VSENSE_LIMIT_WEIGHT * range_uv(range) * 1000;
  int64_t numerator = sense_nv * VSENSE_DENOMINATOR;
  int64_t code;

  /* Round to the nearest step, away from zero. */
  if (numerator >= 0)
  {
    code = (numerator + (step_nv_x2047 / 2)) / step_nv_x2047;
  }
  else
  {
    code = (numerator - (step_nv_x2047 / 2)) / step_nv_x2047;
  }
  if (code > 127)
  {
    code = 127;
  }
  if (code < -128)
  {
    code = -128;
  }
  return (int8_t)code;
}

/**
 * @brief  Current of a current limit register code.
 * @param  code        Content of a VSENSE limit register (two's complement).
 * @param  range       Range code 0..PAC1720_CURRENT_RANGE_MAX.
 * @param  shunt_uohm  Shunt resistance in micro-ohm, not 0.
 * @return Limit in mA.
 */
int32_t pac1720_current_limit_ma(int8_t code, uint8_t range, uint32_t shunt_uohm)
{
  if (shunt_uohm == 0U)
  {
    return 0;
  }
  return (int32_t)(((int64_t)code * VSENSE_LIMIT_WEIGHT * range_uv(range) * 1000) /
                   ((int64_t)VSENSE_DENOMINATOR * (int64_t)shunt_uohm));
}

/**
 * @brief  Check a channel configuration.
 * @param  config      Configuration to check.
 * @param  shunt_uohm  Shunt resistance in micro-ohm, not 0.
 * @return true when every register code is in range, each low limit is below
 *         its high limit and the current limits can be represented in the
 *         limit registers at the selected sense range.
 */
bool pac1720_config_valid(const pac1720_channel_config_t *config, uint32_t shunt_uohm)
{
  if ((config == NULL) || (shunt_uohm == 0U) ||
      (config->current_sample_time > PAC1720_CURRENT_SAMPLE_TIME_MAX) ||
      (config->current_averaging > PAC1720_AVERAGING_MAX) ||
      (config->current_range > PAC1720_CURRENT_RANGE_MAX) ||
      (config->voltage_sample_time > PAC1720_VOLTAGE_SAMPLE_TIME_MAX) ||
      (config->voltage_averaging > PAC1720_AVERAGING_MAX) ||
      (config->voltage_high_mv > PAC1720_VSOURCE_FULL_SCALE_MV) ||
      (config->voltage_low_mv >= config->voltage_high_mv) ||
      (config->current_low_ma >= config->current_high_ma))
  {
    return false;
  }
  /* The limit registers cover -128..127 steps; one more mA is accepted for
     the rounding of the end values. */
  return (config->current_high_ma <= (pac1720_current_limit_ma(127, config->current_range, shunt_uohm) + 1)) &&
         (config->current_low_ma >= (pac1720_current_limit_ma(-128, config->current_range, shunt_uohm) - 1));
}
