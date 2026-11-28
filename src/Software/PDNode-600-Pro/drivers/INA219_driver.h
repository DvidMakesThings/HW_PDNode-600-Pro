/**
 * @file drivers/INA219_driver.h
 * @brief INA219BIDCNT current/voltage monitor driver (I2C via TCA9548A).
 *
 * One INA219 per PDCard slot. All share the same I2C address (default 0x40),
 * isolated per-slot by the TCA9548A 8-channel I2C mux on i2c1.
 *
 * Always call TCA9548_SelectChannel(port) before any function in this driver,
 * and TCA9548_DisableAll() when done.
 *
 * Current is derived directly from the shunt voltage register without using
 * the calibration/current registers, avoiding the need to program CAL.
 *
 * @project PDNode-600 Pro
 * @version 1.0.0
 */

#pragma once
#include "../CONFIG.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 7-bit I2C address (A0=GND, A1=GND) */
#define INA219_I2C_ADDR         0x40u

/* -------------------------------------------------------------------------- */
/*  Register Map                                                              */
/* -------------------------------------------------------------------------- */
#define INA219_REG_CONFIG       0x00u   /* Configuration register            */
#define INA219_REG_SHUNT_V      0x01u   /* Shunt voltage (10 µV/LSB signed)  */
#define INA219_REG_BUS_V        0x02u   /* Bus voltage (4 mV/LSB, bits[15:3])*/

/* -------------------------------------------------------------------------- */
/*  Configuration register value                                              */
/*  ±320 mV shunt range (PGA /8), 32 V bus, 12-bit, 128-sample average,     */
/*  continuous shunt+bus conversion.                                         */
/* -------------------------------------------------------------------------- */
#define INA219_CFG_DEFAULT      0x3FFFu

/* Shunt voltage LSB = 10 µV */
#define INA219_SHUNT_UV_PER_LSB 10.0f

/* -------------------------------------------------------------------------- */
/*  Public API                                                                */
/* -------------------------------------------------------------------------- */

/**
 * @brief Probe for INA219 presence by reading the config register.
 *
 * Non-destructive (read-only). Use this for card-presence detection.
 *
 * @param addr  7-bit I2C address
 * @return true if device ACKs and returns data
 */
bool INA219_Probe(uint8_t addr);

/**
 * @brief Initialise INA219 on the currently-selected TCA channel.
 *
 * Writes the configuration register for ±320 mV shunt range, 32 V bus,
 * 12-bit ADC with 128-sample averaging.
 *
 * @param addr  7-bit I2C address (INA219_I2C_ADDR = 0x40)
 * @return true on success
 */
bool INA219_Init(uint8_t addr);

/**
 * @brief Read VBUS and output current.
 *
 * Current is computed as: I(A) = Vshunt(µV) / 1e6 / R_shunt(Ω).
 * Pass INA219_RSENSE_OHM from CONFIG.h for R_shunt.
 *
 * @param addr      Device I2C address
 * @param r_shunt   Shunt resistor value in Ω (e.g. 0.005 for 5 mΩ)
 * @param voltage_v Output bus voltage in V (NULL to skip)
 * @param current_a Output current in A (NULL to skip)
 * @return true on success
 */
bool INA219_Read(uint8_t addr, float r_shunt,
                 float *voltage_v, float *current_a);

#ifdef __cplusplus
}
#endif
