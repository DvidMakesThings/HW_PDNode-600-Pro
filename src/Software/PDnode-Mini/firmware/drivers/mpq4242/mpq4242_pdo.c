/**
 * @file    mpq4242_pdo.c
 * @brief   MPQ4242 power data objects: conversion between the registers
 *          00h..15h and physical units. No bus access, so the code can be
 *          tested on a PC.
 *
 * Register layout (datasheet, I2C register map):
 *
 *   00h PDO_SET1   D0..D5 = enable of PDO2..PDO7
 *   01h PDO_SET2   D0..D5 = type of PDO2..PDO7 (0 fixed, 1 APDO)
 *   02h HOST_SET   not part of the power data objects
 *   03h PDO_I1     current of PDO1, 20 mA per LSB
 *   04h + 3 * (n - 2), n = 2..7:
 *       PDO_Vn_L   fixed: voltage, 100 mV per LSB; APDO: minimum voltage
 *       PDO_Vn_H   fixed: 0;                       APDO: maximum voltage
 *       PDO_In     fixed: 20 mA per LSB;           APDO: 50 mA per LSB
 */

#include "mpq4242.h"

#include <stddef.h>

/** Position of the first register of PDO2 in the image. */
#define IMAGE_PDO2_OFFSET   ((uint8_t)MPQ4242_REG_PDO_V2_L)
/** Registers per object for PDO2..PDO7. */
#define IMAGE_PDO_STRIDE    3U
/** Bits of PDO_SET1 and PDO_SET2 that belong to PDO2..PDO7. */
#define PDO_SET_MASK        0x3FU

/**
 * @brief  Extract one power data object from a PDO image.
 * @param  image  MPQ4242_PDO_IMAGE_BYTES bytes read from the device or built
 *                with mpq4242_pdo_encode().
 * @param  index  PDO number 1..MPQ4242_PDO_COUNT.
 * @param  pdo    Receives the object. A disabled object has the type
 *                ::MPQ4242_PDO_OFF and the values stored in its registers.
 * @return true when the index is valid.
 */
bool mpq4242_pdo_decode(const uint8_t *image, uint8_t index, mpq4242_pdo_t *pdo)
{
  uint8_t bit;
  const uint8_t *regs;
  bool is_pps;

  if ((image == NULL) || (pdo == NULL) || (index < 1U) || (index > MPQ4242_PDO_COUNT))
  {
    return false;
  }

  if (index == 1U)
  {
    pdo->type = (uint8_t)MPQ4242_PDO_FIXED;
    pdo->voltage_mv = (uint16_t)MPQ4242_PDO1_VOLTAGE_MV;
    pdo->min_voltage_mv = 0U;
    pdo->current_ma = (uint16_t)((uint16_t)image[MPQ4242_REG_PDO_I1] * MPQ4242_FIXED_CURRENT_STEP_MA);
    return true;
  }

  bit = (uint8_t)(1U << (index - 2U));
  regs = &image[IMAGE_PDO2_OFFSET + ((index - 2U) * IMAGE_PDO_STRIDE)];
  is_pps = (image[MPQ4242_REG_PDO_SET2] & bit) != 0U;

  if (is_pps)
  {
    pdo->min_voltage_mv = (uint16_t)((uint16_t)regs[0] * MPQ4242_VOLTAGE_STEP_MV);
    pdo->voltage_mv = (uint16_t)((uint16_t)regs[1] * MPQ4242_VOLTAGE_STEP_MV);
    pdo->current_ma = (uint16_t)((uint16_t)regs[2] * MPQ4242_PPS_CURRENT_STEP_MA);
  }
  else
  {
    pdo->min_voltage_mv = 0U;
    pdo->voltage_mv = (uint16_t)((uint16_t)regs[0] * MPQ4242_VOLTAGE_STEP_MV);
    pdo->current_ma = (uint16_t)((uint16_t)regs[2] * MPQ4242_FIXED_CURRENT_STEP_MA);
  }

  if ((image[MPQ4242_REG_PDO_SET1] & bit) == 0U)
  {
    pdo->type = (uint8_t)MPQ4242_PDO_OFF;
  }
  else
  {
    pdo->type = (uint8_t)(is_pps ? MPQ4242_PDO_PPS : MPQ4242_PDO_FIXED);
  }
  return true;
}

/**
 * @brief  Store one power data object in a PDO image.
 *
 * Values are rounded down to the register resolution. Rejected: PDO1 with a
 * type other than fixed or a voltage other than 5 V; voltages and currents
 * outside the limits of the device (MPQ4242_*_MV, MPQ4242_CURRENT_MAX_MA); a
 * PPS object whose minimum is not below its maximum; an enabled object whose
 * voltage (PPS: highest voltage) times current exceeds MPQ4242_POWER_MAX_MW.
 *
 * A disabled object keeps the values given, so that they are still there
 * when the object is enabled again. Its kind follows from the minimum
 * voltage (0 = fixed); only the upper limits are checked for it.
 *
 * @param  image  MPQ4242_PDO_IMAGE_BYTES bytes, updated in place.
 * @param  index  PDO number 1..MPQ4242_PDO_COUNT.
 * @param  pdo    Object to store.
 * @return true when the object was accepted.
 */
bool mpq4242_pdo_encode(uint8_t *image, uint8_t index, const mpq4242_pdo_t *pdo)
{
  uint8_t bit;
  uint8_t *regs;
  bool is_pps;

  if ((image == NULL) || (pdo == NULL) || (index < 1U) || (index > MPQ4242_PDO_COUNT) ||
      (pdo->type > (uint8_t)MPQ4242_PDO_PPS) || (pdo->current_ma > MPQ4242_CURRENT_MAX_MA))
  {
    return false;
  }

  if (index == 1U)
  {
    if ((pdo->type != (uint8_t)MPQ4242_PDO_FIXED) || (pdo->voltage_mv != MPQ4242_PDO1_VOLTAGE_MV) ||
        (pdo->current_ma < MPQ4242_FIXED_CURRENT_STEP_MA))
    {
      return false;
    }
    image[MPQ4242_REG_PDO_I1] = (uint8_t)(pdo->current_ma / MPQ4242_FIXED_CURRENT_STEP_MA);
    return true;
  }

  is_pps = (pdo->type == (uint8_t)MPQ4242_PDO_PPS) ||
           ((pdo->type == (uint8_t)MPQ4242_PDO_OFF) && (pdo->min_voltage_mv != 0U));

  if ((pdo->voltage_mv > MPQ4242_VOLTAGE_MAX_MV) || (pdo->min_voltage_mv > MPQ4242_VOLTAGE_MAX_MV))
  {
    return false;
  }
  if ((pdo->type != (uint8_t)MPQ4242_PDO_OFF) &&
      ((((uint32_t)pdo->voltage_mv * (uint32_t)pdo->current_ma) / 1000U) > MPQ4242_POWER_MAX_MW))
  {
    /* Above the output power the device is specified for. */
    return false;
  }
  if (pdo->type == (uint8_t)MPQ4242_PDO_OFF)
  {
    /* Not advertised: the lower limits do not apply, the values are only
       kept for the time the object is enabled again. */
  }
  else if (is_pps)
  {
    if ((pdo->min_voltage_mv < MPQ4242_PPS_MIN_MV) || (pdo->min_voltage_mv >= pdo->voltage_mv) ||
        (pdo->current_ma < MPQ4242_PPS_CURRENT_STEP_MA))
    {
      return false;
    }
  }
  else
  {
    if ((pdo->voltage_mv < MPQ4242_FIXED_MIN_MV) || (pdo->current_ma < MPQ4242_FIXED_CURRENT_STEP_MA))
    {
      return false;
    }
  }

  bit = (uint8_t)(1U << (index - 2U));
  regs = &image[IMAGE_PDO2_OFFSET + ((index - 2U) * IMAGE_PDO_STRIDE)];

  if (is_pps)
  {
    regs[0] = (uint8_t)(pdo->min_voltage_mv / MPQ4242_VOLTAGE_STEP_MV);
    regs[1] = (uint8_t)(pdo->voltage_mv / MPQ4242_VOLTAGE_STEP_MV);
    regs[2] = (uint8_t)(pdo->current_ma / MPQ4242_PPS_CURRENT_STEP_MA);
    image[MPQ4242_REG_PDO_SET2] |= bit;
  }
  else
  {
    regs[0] = (uint8_t)(pdo->voltage_mv / MPQ4242_VOLTAGE_STEP_MV);
    regs[1] = 0U;
    regs[2] = (uint8_t)(pdo->current_ma / MPQ4242_FIXED_CURRENT_STEP_MA);
    image[MPQ4242_REG_PDO_SET2] &= (uint8_t)~bit;
  }

  if (pdo->type == (uint8_t)MPQ4242_PDO_OFF)
  {
    image[MPQ4242_REG_PDO_SET1] &= (uint8_t)~bit;
  }
  else
  {
    image[MPQ4242_REG_PDO_SET1] |= bit;
  }
  return true;
}

/**
 * @brief  Compare the power data objects of two PDO images. HOST_SET and the
 *         reserved bits are ignored.
 * @param  first   First image.
 * @param  second  Second image.
 * @return true when both describe the same objects.
 */
bool mpq4242_pdo_image_equal(const uint8_t *first, const uint8_t *second)
{
  if ((first == NULL) || (second == NULL))
  {
    return false;
  }
  if (((first[MPQ4242_REG_PDO_SET1] ^ second[MPQ4242_REG_PDO_SET1]) & PDO_SET_MASK) != 0U)
  {
    return false;
  }
  if (((first[MPQ4242_REG_PDO_SET2] ^ second[MPQ4242_REG_PDO_SET2]) & PDO_SET_MASK) != 0U)
  {
    return false;
  }
  for (uint8_t reg = MPQ4242_REG_PDO_I1; reg < MPQ4242_PDO_IMAGE_BYTES; reg++)
  {
    if (first[reg] != second[reg])
    {
      return false;
    }
  }
  return true;
}

/**
 * @brief  Largest power of the objects that are enabled in a PDO image.
 * @param  image  MPQ4242_PDO_IMAGE_BYTES bytes.
 * @return Voltage x current of the strongest enabled object in mW.
 */
uint32_t mpq4242_pdo_image_max_power_mw(const uint8_t *image)
{
  uint32_t largest = 0U;

  for (uint8_t index = 1U; index <= MPQ4242_PDO_COUNT; index++)
  {
    mpq4242_pdo_t pdo;

    if (mpq4242_pdo_decode(image, index, &pdo) && (pdo.type != (uint8_t)MPQ4242_PDO_OFF))
    {
      uint32_t power = ((uint32_t)pdo.voltage_mv * (uint32_t)pdo.current_ma) / 1000U;

      if (power > largest)
      {
        largest = power;
      }
    }
  }
  return largest;
}

/**
 * @brief  Derive the contract values from a status and the PDO registers.
 *
 * The device reports the number of the selected object and the contract
 * power. For a fixed object the contract power is voltage x maximum current,
 * so the current follows from the power and the voltage of the object. For a
 * PPS object the contract power is maximum voltage x maximum current; the
 * voltage the sink requested inside the range is not reported.
 *
 * @param  status    Status read with mpq4242_read_status().
 * @param  image     PDO image read from the same device, or NULL when it is
 *                   not known.
 * @param  contract  Receives the contract values.
 * @return None
 */
void mpq4242_contract(const mpq4242_status_t *status, const uint8_t *image, mpq4242_contract_t *contract)
{
  mpq4242_pdo_t pdo;

  if (contract == NULL)
  {
    return;
  }
  contract->valid = false;
  contract->voltage_valid = false;
  contract->voltage_mv = 0U;
  contract->current_ma = 0U;
  contract->power_mw = 0U;

  if ((status == NULL) || (status->pdo_index == 0U))
  {
    return;
  }
  contract->valid = true;
  contract->power_mw = status->contract_mw;

  if ((image == NULL) || !mpq4242_pdo_decode(image, status->pdo_index, &pdo) || (pdo.voltage_mv == 0U))
  {
    return;
  }
  contract->current_ma = (uint32_t)(((uint64_t)status->contract_mw * 1000U) / pdo.voltage_mv);
  if (!status->pdo_is_pps)
  {
    contract->voltage_valid = true;
    contract->voltage_mv = pdo.voltage_mv;
  }
}

/** Place and code range of a protection setting. */
typedef struct
{
  uint8_t reg;       /**< Register address. */
  uint8_t shift;     /**< Position of the lowest bit. */
  uint8_t mask;      /**< Mask of the field at bit 0. */
  uint8_t min;       /**< Lowest code the controller defines. */
  uint8_t max;       /**< Highest code the controller defines. */
  uint8_t standard;  /**< Default according to the datasheet. */
} protection_field_t;

/** Protection settings in the order of ::mpq4242_protection_t. */
static const protection_field_t s_protection[MPQ4242_PROTECTION_COUNT] =
{
  { MPQ4242_REG_PWR_CTL2,  0U, 0x07U, 0U, 3U,   2U },
  { MPQ4242_REG_PWR_CTL2,  3U, 0x07U, 0U, 7U,   4U },
  { MPQ4242_REG_CTL_SYS16, 1U, 0x07U, 0U, 7U,   6U },
  { MPQ4242_REG_CTL_SYS5,  4U, 0x03U, 0U, 3U,   2U },
  { MPQ4242_REG_CTL_SYS17, 6U, 0x03U, 0U, 3U,   3U },
  { MPQ4242_REG_CTL_SYS14, 4U, 0x0FU, 0U, 15U,  4U },
  { MPQ4242_REG_CTL_SYS14, 0U, 0x0FU, 0U, 15U,  8U },
  { MPQ4242_REG_CTL_SYS15, 4U, 0x0FU, 0U, 15U,  10U },
  { MPQ4242_REG_CTL_SYS15, 2U, 0x03U, 0U, 3U,   2U },
  { MPQ4242_REG_CTL_SYS6,  0U, 0xFFU, 1U, 255U, 0x5AU },
  { MPQ4242_REG_CTL_SYS8,  0U, 0xFFU, 1U, 255U, 0x1EU },
  { MPQ4242_REG_CTL_SYS10, 0U, 0xFFU, 1U, 255U, 0x5AU },
  { MPQ4242_REG_CTL_SYS12, 0U, 0xFFU, 1U, 255U, 0x3CU }
};

/**
 * @brief  Register that holds a protection setting.
 * @param  field  ::mpq4242_protection_t.
 * @return Register address.
 */
uint8_t mpq4242_protection_reg(uint8_t field)
{
  return s_protection[field % MPQ4242_PROTECTION_COUNT].reg;
}

/**
 * @brief  Default code of a protection setting according to the datasheet.
 * @param  field  ::mpq4242_protection_t.
 * @return Code.
 */
uint8_t mpq4242_protection_default(uint8_t field)
{
  return s_protection[field % MPQ4242_PROTECTION_COUNT].standard;
}

/**
 * @brief  Check a code of a protection setting against the codes the
 *         controller defines.
 * @param  field  ::mpq4242_protection_t.
 * @param  code   Code to check.
 * @return true when the controller defines the code.
 */
bool mpq4242_protection_valid(uint8_t field, uint8_t code)
{
  return (field < MPQ4242_PROTECTION_COUNT) && (code >= s_protection[field].min) && (code <= s_protection[field].max);
}

/**
 * @brief  Take the code of a protection setting out of its register.
 * @param  field  ::mpq4242_protection_t.
 * @param  value  Content of the register.
 * @return Code.
 */
uint8_t mpq4242_protection_get(uint8_t field, uint8_t value)
{
  const protection_field_t *item = &s_protection[field % MPQ4242_PROTECTION_COUNT];

  return (uint8_t)((value >> item->shift) & item->mask);
}

/**
 * @brief  Put the code of a protection setting into its register. The other
 *         bits of the register are kept.
 * @param  field  ::mpq4242_protection_t.
 * @param  value  Present content of the register.
 * @param  code   Code to store.
 * @return New content of the register.
 */
uint8_t mpq4242_protection_put(uint8_t field, uint8_t value, uint8_t code)
{
  const protection_field_t *item = &s_protection[field % MPQ4242_PROTECTION_COUNT];
  uint8_t mask = (uint8_t)(item->mask << item->shift);

  return (uint8_t)((value & (uint8_t)~mask) | ((uint8_t)(code << item->shift) & mask));
}
