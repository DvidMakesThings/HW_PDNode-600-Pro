/**
 * @file    i2c_bus.h
 * @brief   Blocking I2C helpers for the PDnode-Mini I2C1 (local) and I2C2 (SMBus) buses.
 */
#ifndef I2C_BUS_H
#define I2C_BUS_H

#include <stdbool.h>
#include <stdint.h>

#include "stm32_hal.h"

typedef enum
{
  I2C_BUS_LOCAL = 0, /* I2C1: EEPROM, MCP23017, TCA9548A (+ downstream channels) */
  I2C_BUS_SMBUS,     /* I2C2: PAC1720 */
  I2C_BUS_COUNT
} i2c_bus_id_t;

typedef struct
{
  bool scl_high;
  bool sda_high;
} i2c_idle_levels_t;

/* Sample SCL/SDA as plain inputs (must be high when idle with pull-ups). */
i2c_idle_levels_t i2c_bus_idle_levels(i2c_bus_id_t bus);

bool         i2c_bus_init(i2c_bus_id_t bus);
void         i2c_bus_deinit(i2c_bus_id_t bus);
const char  *i2c_bus_name(i2c_bus_id_t bus);

/* 7-bit addresses everywhere. */
hal_status_t i2c_probe(i2c_bus_id_t bus, uint8_t addr7);
hal_status_t i2c_read_reg8(i2c_bus_id_t bus, uint8_t addr7, uint8_t reg, uint8_t *data, uint32_t len);
hal_status_t i2c_write_reg8(i2c_bus_id_t bus, uint8_t addr7, uint8_t reg, const uint8_t *data, uint32_t len);
hal_status_t i2c_read_mem16(i2c_bus_id_t bus, uint8_t addr7, uint16_t mem, uint8_t *data, uint32_t len);
hal_status_t i2c_write_byte(i2c_bus_id_t bus, uint8_t addr7, uint8_t value);
hal_status_t i2c_read_byte(i2c_bus_id_t bus, uint8_t addr7, uint8_t *value);

#endif /* I2C_BUS_H */
