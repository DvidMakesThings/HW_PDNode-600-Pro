/**
 * @file    calibration.h
 * @brief   Calibration of the measurement channels.
 *
 * Every calibrated channel has two coefficients:
 *
 *     calibrated = raw * gain_ppm / 1000000 + offset
 *
 * "raw" is the value the measurement service calculated from the hardware
 * (divider ratio, shunt, amplifier gain, reference subtraction); gain is in
 * parts per million, offset in the unit of the channel (mV or mA).
 *
 * The measurement services (power_mon, usba_ports) call calibration_apply()
 * for every reading, so all interfaces see the same calibrated values. The
 * raw value of the last reading is kept for the calibration procedure.
 *
 * Storage
 *  - Active coefficients: part of the user configuration (settings).
 *  - Factory calibration: a record of its own in the EEPROM that a factory
 *    reset does not touch. calibration_restore_factory() copies it into the
 *    active coefficients; calibration_store_factory() writes the active
 *    coefficients as the new factory calibration (manufacturing step).
 *
 * The VBUS voltage of the USB-PD ports 1..4, which the MCU measures through
 * the analog multiplexer, is calibrated (CAL_PD1_VOLTAGE..CAL_PD4_VOLTAGE).
 * Values delivered by the USB-PD controllers are not calibrated; they are
 * passed on as the controllers report them.
 */

#ifndef CALIBRATION_H
#define CALIBRATION_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Calibrated measurement channels. The order is part of the stored data. */
typedef enum
{
  CAL_VIN = 0,           /**< Supply input voltage, mV. */
  CAL_INPUT_CURRENT,     /**< Supply input current, mA. */
  CAL_CAN_CURRENT,       /**< CAN connector supply current, mA. */
  CAL_MGMT_VBUS,         /**< VBUS of the management USB-C port, mV. */
  CAL_USBA1_VOLTAGE,     /**< Rear USB-A port 1 voltage, mV. */
  CAL_USBA1_CURRENT,     /**< Rear USB-A port 1 current, mA. */
  CAL_USBA2_VOLTAGE,     /**< Rear USB-A port 2 voltage, mV. */
  CAL_USBA2_CURRENT,     /**< Rear USB-A port 2 current, mA. */
  CAL_PD1_VOLTAGE,       /**< VBUS of USB-PD port 1 measured by the ADC, mV. Ports 2..4 follow. */
  CAL_PD2_VOLTAGE,       /**< VBUS of USB-PD port 2, mV. */
  CAL_PD3_VOLTAGE,       /**< VBUS of USB-PD port 3, mV. */
  CAL_PD4_VOLTAGE,       /**< VBUS of USB-PD port 4, mV. */
  CAL_CHANNEL_COUNT      /**< Number of channels. */
} cal_channel_t;

/** State of one calibration channel. */
typedef struct
{
  const char *name;      /**< Channel name. */
  const char *unit;      /**< Unit of raw value, calibrated value and offset. */
  int32_t     raw;       /**< Last reading before calibration. */
  int32_t     value;     /**< Last reading after calibration. */
  int32_t     gain_ppm;  /**< Active gain. */
  int32_t     offset;    /**< Active offset. */
} cal_info_t;

/**
 * @brief  Take the active coefficients from the loaded configuration and
 *         load the factory calibration record. Called from a task after
 *         settings_load().
 * @param  None
 * @return None
 */
void calibration_start(void);

/**
 * @brief  Calibrate a reading and remember it for calibration_get().
 * @param  channel  Channel.
 * @param  raw      Reading before calibration.
 * @return Calibrated reading.
 */
int32_t calibration_apply(cal_channel_t channel, int32_t raw);

/**
 * @brief  Read the state of a channel.
 * @param  channel  Channel.
 * @param  out      Receives the state.
 * @return true when the channel exists.
 */
bool calibration_get(cal_channel_t channel, cal_info_t *out);

/**
 * @brief  Change the active coefficients of a channel. They take effect with
 *         the next reading and are stored with the user configuration.
 * @param  channel   Channel.
 * @param  gain_ppm  Gain, CFG_CAL_GAIN_MIN_PPM..CFG_CAL_GAIN_MAX_PPM.
 * @param  offset    Offset, -CFG_CAL_OFFSET_MAX..CFG_CAL_OFFSET_MAX.
 * @return true when the values were accepted.
 */
bool calibration_set(cal_channel_t channel, int32_t gain_ppm, int32_t offset);

/**
 * @brief  Replace the active coefficients by the factory calibration, or by
 *         gain 1 and offset 0 when the device has no factory calibration.
 * @param  None
 * @return None
 */
void calibration_restore_factory(void);

/**
 * @brief  Store the active coefficients as the factory calibration.
 * @param  None
 * @return true when the record was written.
 */
bool calibration_store_factory(void);

/**
 * @brief  Existence of a factory calibration record.
 * @param  None
 * @return true when the EEPROM holds a factory calibration.
 */
bool calibration_factory_present(void);

#ifdef __cplusplus
}
#endif

#endif /* CALIBRATION_H */
