/**
 * @file    pac1720.h
 * @brief   Driver for the Microchip PAC1720 dual high-side current and voltage
 *          monitor (SMBus).
 *
 * Source: datasheet DS20005386C (docs/Datasheets/PAC1710-PAC1720-DataSheet.pdf),
 * register set table 6-1 and registers 6-1 to 6-26.
 *
 * Channel numbers of the driver are 0 and 1 (channel 1 and 2 of the device).
 * The conversion functions (pac1720_conv.c) have no bus access and can be
 * tested on a PC.
 */

#ifndef PAC1720_H
#define PAC1720_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PAC1720_CHANNEL_COUNT  2U  /**< Measurement channels of the device. */

/** @name Registers
 *  @{ */
#define PAC1720_REG_CONFIG             0x00U  /**< Configuration. */
#define PAC1720_REG_CONVERSION_RATE    0x01U  /**< Conversion rate. */
#define PAC1720_REG_ONE_SHOT           0x02U  /**< One-shot. */
#define PAC1720_REG_CHANNEL_MASK       0x03U  /**< Alert mask: bit0 C1 VSOURCE, bit1 C1 VSENSE, bit2 C2 VSOURCE, bit3 C2 VSENSE. */
#define PAC1720_REG_HIGH_LIMIT_STATUS  0x04U  /**< High-limit status, cleared when read. Bits as in the channel mask. */
#define PAC1720_REG_LOW_LIMIT_STATUS   0x05U  /**< Low-limit status, cleared when read. Bits as in the channel mask. */
#define PAC1720_REG_VSOURCE_CONFIG     0x0AU  /**< VSOURCE sampling: C2 time 7:6, C2 averaging 5:4, C1 time 3:2, C1 averaging 1:0. */
#define PAC1720_REG_VSENSE1_CONFIG     0x0BU  /**< Channel 1 VSENSE sampling: time 6:4, averaging 3:2, range 1:0. */
#define PAC1720_REG_VSENSE2_CONFIG     0x0CU  /**< Channel 2 VSENSE sampling. */
#define PAC1720_REG_VSENSE1_HIGH       0x0DU  /**< Channel 1 sense voltage, high byte (low byte follows). */
#define PAC1720_REG_VSENSE2_HIGH       0x0FU  /**< Channel 2 sense voltage, high byte. */
#define PAC1720_REG_VSOURCE1_HIGH      0x11U  /**< Channel 1 source voltage, high byte. */
#define PAC1720_REG_VSOURCE2_HIGH      0x13U  /**< Channel 2 source voltage, high byte. */
#define PAC1720_REG_VSENSE1_LIMIT_HIGH 0x19U  /**< Channel 1 sense voltage high limit. */
#define PAC1720_REG_VSENSE2_LIMIT_HIGH 0x1AU  /**< Channel 2 sense voltage high limit. */
#define PAC1720_REG_VSENSE1_LIMIT_LOW  0x1BU  /**< Channel 1 sense voltage low limit. */
#define PAC1720_REG_VSENSE2_LIMIT_LOW  0x1CU  /**< Channel 2 sense voltage low limit. */
#define PAC1720_REG_VSOURCE1_LIMIT_HIGH 0x1DU /**< Channel 1 source voltage high limit. */
#define PAC1720_REG_VSOURCE2_LIMIT_HIGH 0x1EU /**< Channel 2 source voltage high limit. */
#define PAC1720_REG_VSOURCE1_LIMIT_LOW 0x1FU  /**< Channel 1 source voltage low limit. */
#define PAC1720_REG_VSOURCE2_LIMIT_LOW 0x20U  /**< Channel 2 source voltage low limit. */
#define PAC1720_REG_PRODUCT_ID         0xFDU  /**< Product ID. */
#define PAC1720_REG_MANUFACTURER_ID    0xFEU  /**< Manufacturer ID. */
#define PAC1720_REG_REVISION           0xFFU  /**< Revision. */
/** @} */

/** @name Largest register codes of the sampling configuration
 *  @{ */
#define PAC1720_CURRENT_SAMPLE_TIME_MAX  7U  /**< 0..7: 2.5, 5, 10, 20, 40, 80, 160, 320 ms. */
#define PAC1720_VOLTAGE_SAMPLE_TIME_MAX  3U  /**< 0..3: 2.5, 5, 10, 20 ms. */
#define PAC1720_AVERAGING_MAX            3U  /**< 0..3: 1, 2, 4, 8 samples. */
#define PAC1720_CURRENT_RANGE_MAX        3U  /**< 0..3: +/-10, 20, 40, 80 mV across the shunt. */
/** @} */

#define PAC1720_VSOURCE_FULL_SCALE_MV  40000U  /**< Full-scale range of the source voltage. */

/** @name Limit status of one channel (pac1720_read_limit_status())
 *  @{ */
#define PAC1720_LIMIT_VOLTAGE_HIGH  0x01U  /**< Source voltage at or above its high limit. */
#define PAC1720_LIMIT_VOLTAGE_LOW   0x02U  /**< Source voltage below its low limit. */
#define PAC1720_LIMIT_CURRENT_HIGH  0x04U  /**< Sense voltage at or above its high limit. */
#define PAC1720_LIMIT_CURRENT_LOW   0x08U  /**< Sense voltage below its low limit. */
/** @} */

/** One measurement of a channel. */
typedef struct
{
  uint32_t voltage_mv;     /**< Bus voltage at SENSE+ in mV. */
  int32_t  current_ma;     /**< Current through the shunt in mA, before board offset correction. */
  uint32_t full_scale_ma;  /**< Current that corresponds to the selected sense range. */
  uint8_t  sense_config;   /**< VSENSE sampling configuration register the result was scaled with. */
} pac1720_measurement_t;

/** Configuration of one channel. */
typedef struct
{
  uint8_t  current_sample_time;  /**< 0..PAC1720_CURRENT_SAMPLE_TIME_MAX. */
  uint8_t  current_averaging;    /**< 0..PAC1720_AVERAGING_MAX. */
  uint8_t  current_range;        /**< 0..PAC1720_CURRENT_RANGE_MAX. */
  uint8_t  voltage_sample_time;  /**< 0..PAC1720_VOLTAGE_SAMPLE_TIME_MAX. */
  uint8_t  voltage_averaging;    /**< 0..PAC1720_AVERAGING_MAX. */
  bool     alert_voltage;        /**< The voltage limits may assert the ALERT output. */
  bool     alert_current;        /**< The current limits may assert the ALERT output. */
  uint16_t voltage_high_mv;      /**< Voltage high limit. */
  uint16_t voltage_low_mv;       /**< Voltage low limit. */
  int16_t  current_high_ma;      /**< Current high limit. */
  int16_t  current_low_ma;       /**< Current low limit. */
} pac1720_channel_config_t;

/**
 * @brief  Convert a source voltage result to mV.
 * @param  raw  Content of the two result registers, high byte first.
 * @return Voltage in mV.
 */
uint32_t pac1720_source_mv(uint16_t raw);

/**
 * @brief  Convert a sense voltage result to the current through the shunt.
 * @param  raw           Content of the two result registers, high byte first.
 * @param  sense_config  VSENSE sampling configuration register of the channel.
 * @param  shunt_uohm    Shunt resistance in micro-ohm, not 0.
 * @return Current in mA; positive from SENSE+ to SENSE-.
 */
int32_t pac1720_sense_ma(uint16_t raw, uint8_t sense_config, uint32_t shunt_uohm);

/**
 * @brief  Current that corresponds to the full-scale sense voltage of a range.
 * @param  range       Range code 0..PAC1720_CURRENT_RANGE_MAX.
 * @param  shunt_uohm  Shunt resistance in micro-ohm, not 0.
 * @return Full-scale current in mA.
 */
uint32_t pac1720_full_scale_ma(uint8_t range, uint32_t shunt_uohm);

/**
 * @brief  Register code of a voltage limit. One step is 156.25 mV; the value
 *         is rounded to the nearest step and limited to the register range.
 * @param  millivolt  Limit in mV.
 * @return Code for a VSOURCE limit register.
 */
uint8_t pac1720_voltage_limit_code(uint32_t millivolt);

/**
 * @brief  Voltage of a voltage limit register code.
 * @param  code  Content of a VSOURCE limit register.
 * @return Limit in mV.
 */
uint32_t pac1720_voltage_limit_mv(uint8_t code);

/**
 * @brief  Register code of a current limit. One step is 16/2047 of the sense
 *         range; the value is rounded to the nearest step and limited to the
 *         register range.
 * @param  milliamp    Limit in mA.
 * @param  range       Range code 0..PAC1720_CURRENT_RANGE_MAX.
 * @param  shunt_uohm  Shunt resistance in micro-ohm, not 0.
 * @return Code for a VSENSE limit register (two's complement).
 */
int8_t pac1720_current_limit_code(int32_t milliamp, uint8_t range, uint32_t shunt_uohm);

/**
 * @brief  Current of a current limit register code.
 * @param  code        Content of a VSENSE limit register (two's complement).
 * @param  range       Range code 0..PAC1720_CURRENT_RANGE_MAX.
 * @param  shunt_uohm  Shunt resistance in micro-ohm, not 0.
 * @return Limit in mA.
 */
int32_t pac1720_current_limit_ma(int8_t code, uint8_t range, uint32_t shunt_uohm);

/**
 * @brief  Check a channel configuration.
 * @param  config      Configuration to check.
 * @param  shunt_uohm  Shunt resistance in micro-ohm, not 0.
 * @return true when every register code is in range, each low limit is below
 *         its high limit and the current limits can be represented in the
 *         limit registers at the selected sense range.
 */
bool pac1720_config_valid(const pac1720_channel_config_t *config, uint32_t shunt_uohm);

/**
 * @brief  Check product and manufacturer ID.
 * @param  None
 * @return true when a PAC1720 answered.
 */
bool pac1720_identify(void);

/**
 * @brief  Read bus voltage and shunt current of one channel.
 * @param  channel      Channel 0 or 1.
 * @param  shunt_uohm   Shunt resistance in micro-ohm.
 * @param  measurement  Receives the measurement.
 * @return true on success.
 */
bool pac1720_measure(uint8_t channel, uint32_t shunt_uohm, pac1720_measurement_t *measurement);

/**
 * @brief  Write the sampling configuration, the limits and the alert mask of
 *         one channel and read them back.
 * @param  channel     Channel 0 or 1.
 * @param  shunt_uohm  Shunt resistance in micro-ohm.
 * @param  config      Configuration to write.
 * @return true when the device holds the configuration.
 */
bool pac1720_configure(uint8_t channel, uint32_t shunt_uohm, const pac1720_channel_config_t *config);

/**
 * @brief  Read both limit status registers. The device clears them when they
 *         are read; a limit that is still violated is set again after the
 *         next conversion.
 * @param  status  Receives the PAC1720_LIMIT_* bits of channel 0 and 1.
 * @param  raw     Receives the content of registers 04h and 05h. May be NULL.
 * @return true on success.
 */
bool pac1720_read_limit_status(uint8_t status[PAC1720_CHANNEL_COUNT], uint8_t raw[2]);

/**
 * @brief  Read one register (diagnostics). Reading register 04h or 05h clears
 *         the limit status.
 * @param  reg    Register address.
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool pac1720_read_reg(uint8_t reg, uint8_t *value);

#ifdef __cplusplus
}
#endif

#endif /* PAC1720_H */
