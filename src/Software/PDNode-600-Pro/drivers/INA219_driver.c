/**
 * @file drivers/INA219_driver.c
 * @brief INA219BIDCNT current/voltage monitor driver.
 *
 * All I2C transactions use TCA9548A_I2C_INSTANCE (i2c1).
 * The caller must select the correct TCA9548A channel before calling any
 * function in this driver.
 *
 * @project PDNode-600 Pro
 * @version 1.0.0
 */

#include "../CONFIG.h"
#include "INA219_driver.h"
#include "i2c_bus.h"

#define INA219_TAG     "[INA219]"
#define INA219_TIMEOUT 5000u   /* µs */

/* -------------------------------------------------------------------------- */
/*  Private helpers                                                           */
/* -------------------------------------------------------------------------- */

static bool ina_write16(uint8_t addr, uint8_t reg, uint16_t val) {
    uint8_t buf[3] = { reg, (uint8_t)(val >> 8), (uint8_t)(val & 0xFFu) };
    return i2c_bus_write_timeout_us(TCA9548A_I2C_INSTANCE, addr,
                                    buf, 3u, false, INA219_TIMEOUT) == 3;
}

static bool ina_read16(uint8_t addr, uint8_t reg, uint16_t *out) {
    uint8_t buf[2] = {0, 0};
    int ret = i2c_bus_write_read(TCA9548A_I2C_INSTANCE, addr,
                                 &reg, 1u, buf, 2u, INA219_TIMEOUT);
    if (ret != 2) return false;
    *out = ((uint16_t)buf[0] << 8) | buf[1];
    return true;
}

/* -------------------------------------------------------------------------- */
/*  Public API                                                                */
/* -------------------------------------------------------------------------- */

bool INA219_Probe(uint8_t addr) {
    uint16_t dummy = 0;
    return ina_read16(addr, INA219_REG_CONFIG, &dummy);
}

bool INA219_Init(uint8_t addr) {
    /* Reset then configure: ±320 mV shunt, 32 V bus, 12-bit, 128-sample avg,
     * continuous shunt+bus mode. */
    if (!ina_write16(addr, INA219_REG_CONFIG, INA219_CFG_DEFAULT)) {
        WARNING_PRINT("%s 0x%02X: init failed\r\n", INA219_TAG, addr);
        return false;
    }
    INFO_PRINT("%s 0x%02X: initialised\r\n", INA219_TAG, addr);
    return true;
}

bool INA219_Read(uint8_t addr, float r_shunt,
                 float *voltage_v, float *current_a) {
    bool ok = true;

    if (voltage_v) {
        *voltage_v = 0.0f;
        uint16_t raw = 0;
        if (ina_read16(addr, INA219_REG_BUS_V, &raw)) {
            /* bits[15:3] = 13-bit bus voltage, 4 mV/LSB */
            *voltage_v = (float)(raw >> 3) * 4.0f / 1000.0f;
        } else {
            ok = false;
        }
    }

    if (current_a) {
        *current_a = 0.0f;
        uint16_t raw = 0;
        if (ina_read16(addr, INA219_REG_SHUNT_V, &raw)) {
            /* Signed 16-bit, 10 µV/LSB */
            int16_t shunt_raw = (int16_t)raw;
            float shunt_uv    = (float)shunt_raw * INA219_SHUNT_UV_PER_LSB;
            float amps        = (shunt_uv / 1e6f) / r_shunt;
            *current_a = (amps > 0.0f) ? amps : 0.0f;   /* clamp negative */
        } else {
            ok = false;
        }
    }

    return ok;
}
