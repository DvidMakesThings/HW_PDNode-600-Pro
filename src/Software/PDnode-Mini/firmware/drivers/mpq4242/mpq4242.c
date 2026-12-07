/**
 * @file    mpq4242.c
 * @brief   Driver for the MPS MPQ4242 USB Type-C / USB-PD source controller.
 */

#include "mpq4242.h"

#include <string.h>

#include <stddef.h>

#include "CONFIG.h"
#include "bsp_i2c.h"

/** @name STATUS1 bits
 *  @{ */
#define STATUS1_ATTACHED     0x80U
#define STATUS1_NTC2_ENTER   0x40U
#define STATUS1_POL          0x20U
#define STATUS1_SHORT_VBATT  0x10U
#define STATUS1_FAULT        0x08U
#define STATUS1_CC_CV        0x02U
#define STATUS1_NTC_ENTER    0x01U
/** @} */

/** @name STATUS2 bits
 *  @{ */
#define STATUS2_VBATT_LOW1   0x80U
#define STATUS2_VBATT_LOW2   0x40U
#define STATUS2_OTW1         0x20U
#define STATUS2_OTW2         0x10U
#define STATUS2_PDO_INDEX_SHIFT 1U
#define STATUS2_PDO_INDEX_MASK  0x07U
#define STATUS2_PDO_TYPE     0x01U
/** @} */

/** @name FW_REV bits
 *  @{ */
#define FW_REV_MISMATCH      0x80U
#define FW_REV_GIVEBACK      0x40U
#define FW_REV_CABLE_CAP     0x20U
#define FW_REV_REVISION_MASK 0x1FU
/** @} */

#define CONTRACT_POWER_MW_PER_LSB  500U   /**< STATUS3 unit. */
#define MAX_REQ_CUR_MA_PER_LSB     20U    /**< MAX_REQ_CUR unit. */
#define VOUT_MV_PER_LSB            10U    /**< VOUT resolution. */
#define VOUT_OFFSET_MV             2500U  /**< VOUT = V / 100 + 2.5 V (datasheet equation 2). */
#define CTL_SYS1_SEND_SRC_CAP       0x80U  /**< CTL_SYS1 D7: send the source capabilities again. */
#define PD_CTL2_HDRST               0x80U  /**< PD_CTL2 D7: send a hard reset; cleared by the controller. */
#define CTL_SYS17_VBUS_VOLTAGE_MASK 0x03U  /**< CTL_SYS17 D1..D0: voltage of PDO1, 5.00 V + code x 50 mV. */
#define PDO_SET_MASK               0x3FU  /**< Bits of PDO_SET1/PDO_SET2 in use; D7..D6 are reserved. */

/**
 * @brief  Read one register of the reachable controller.
 * @param  reg    Register address.
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool mpq4242_read_reg(uint8_t reg, uint8_t *value)
{
  return (value != NULL) && bsp_i2c_read_reg(CFG_MPQ4242_I2C_ADDR, reg, value, 1U);
}

/**
 * @brief  Switch the digital clock of the reachable controller on. Registers
 *         cannot be modified while the clock is off, which is the case when
 *         no sink is attached.
 * @param  None
 * @return true when the write was acknowledged.
 */
static bool clock_on(void)
{
  uint8_t one = 1U;

  return bsp_i2c_write_reg(CFG_MPQ4242_I2C_ADDR, MPQ4242_REG_CLK_ON, &one, 1U);
}

/**
 * @brief  Write one register of the reachable controller.
 *
 * Without a sink attached the device clock is stopped; CLK_ON is written
 * first so that the register write is accepted.
 *
 * @param  reg    Register address.
 * @param  value  Value to write.
 * @return true on success.
 */
bool mpq4242_write_reg(uint8_t reg, uint8_t value)
{
  (void)clock_on();
  return bsp_i2c_write_reg(CFG_MPQ4242_I2C_ADDR, reg, &value, 1U);
}

/**
 * @brief  Check manufacturer and device ID of the reachable controller.
 * @param  None
 * @return true when an MPQ4242 answered with the expected IDs.
 */
bool mpq4242_identify(void)
{
  uint8_t mfr = 0U;
  uint8_t dev = 0U;

  return mpq4242_read_reg(MPQ4242_REG_MFR_ID, &mfr) &&
         mpq4242_read_reg(MPQ4242_REG_DEV_ID, &dev) &&
         (mfr == MPQ4242_MFR_ID) && (dev == MPQ4242_DEV_ID);
}

/**
 * @brief  Read the OTP identification of the reachable controller.
 * @param  otp_suffix    Receives ID1: 0 = MPQ4242-0000, 1 = MPQ4242-0001.
 * @param  otp_revision  Receives ID2: revision of the OTP content.
 * @return true on success.
 */
bool mpq4242_read_identity(uint8_t *otp_suffix, uint8_t *otp_revision)
{
  return (otp_suffix != NULL) && (otp_revision != NULL) &&
         mpq4242_read_reg(MPQ4242_REG_ID1, otp_suffix) &&
         mpq4242_read_reg(MPQ4242_REG_ID2, otp_revision);
}

/**
 * @brief  Read and decode the status registers of the reachable controller.
 *
 * STATUS1 and STATUS2 hold latched events that the device clears when they
 * are read; an event is therefore reported by exactly one call.
 *
 * @param  status  Receives the decoded state.
 * @return true on success.
 */
bool mpq4242_read_status(mpq4242_status_t *status)
{
  uint8_t status1 = 0U;
  uint8_t status2 = 0U;
  uint8_t status3 = 0U;
  uint8_t fw_rev = 0U;
  uint8_t max_cur = 0U;
  uint8_t vout_l = 0U;
  uint8_t vout_h = 0U;
  uint8_t iout_lim = 0U;
  uint32_t vout_code;

  if (status == NULL)
  {
    return false;
  }
  (void)memset(status, 0, sizeof(*status));

  if (!mpq4242_read_reg(MPQ4242_REG_STATUS1, &status1) ||
      !mpq4242_read_reg(MPQ4242_REG_STATUS2, &status2) ||
      !mpq4242_read_reg(MPQ4242_REG_STATUS3, &status3) ||
      !mpq4242_read_reg(MPQ4242_REG_FW_REV, &fw_rev) ||
      !mpq4242_read_reg(MPQ4242_REG_MAX_REQ_CUR, &max_cur) ||
      !mpq4242_read_reg(MPQ4242_REG_VOUT_L, &vout_l) ||
      !mpq4242_read_reg(MPQ4242_REG_VOUT_H, &vout_h) ||
      !mpq4242_read_reg(MPQ4242_REG_IOUT_LIM, &iout_lim))
  {
    return false;
  }

  status->attached      = (status1 & STATUS1_ATTACHED) != 0U;
  status->cc2_selected  = (status1 & STATUS1_POL) != 0U;
  status->fault         = (status1 & STATUS1_FAULT) != 0U;
  status->short_vbatt   = (status1 & STATUS1_SHORT_VBATT) != 0U;
  status->current_limit = (status1 & STATUS1_CC_CV) != 0U;
  status->ntc_event     = (status1 & (STATUS1_NTC_ENTER | STATUS1_NTC2_ENTER)) != 0U;

  status->vin_low1      = (status2 & STATUS2_VBATT_LOW1) != 0U;
  status->vin_low2      = (status2 & STATUS2_VBATT_LOW2) != 0U;
  status->otw1          = (status2 & STATUS2_OTW1) != 0U;
  status->otw2          = (status2 & STATUS2_OTW2) != 0U;
  status->pdo_index     = (uint8_t)((status2 >> STATUS2_PDO_INDEX_SHIFT) & STATUS2_PDO_INDEX_MASK);
  status->pdo_is_pps    = (status2 & STATUS2_PDO_TYPE) != 0U;

  status->contract_mw   = (uint32_t)status3 * CONTRACT_POWER_MW_PER_LSB;

  status->mismatch      = (fw_rev & FW_REV_MISMATCH) != 0U;
  status->giveback      = (fw_rev & FW_REV_GIVEBACK) != 0U;
  status->cable_5a      = (fw_rev & FW_REV_CABLE_CAP) != 0U;
  status->firmware_rev  = (uint8_t)(fw_rev & FW_REV_REVISION_MASK);

  /* Datasheet, MAX_REQ_CUR: "only valid when GIVEBACK_FLAG = 0 and fixed PDO
     is selected"; it is the current requested with the mismatch bit set. */
  status->max_request_ma    = (uint32_t)max_cur * MAX_REQ_CUR_MA_PER_LSB;
  status->max_request_valid = status->mismatch && !status->giveback && !status->pdo_is_pps &&
                              (status->pdo_index != 0U);

  vout_code = ((uint32_t)vout_h << 3) | ((uint32_t)vout_l & 0x07U);
  status->vout_register_mv = (vout_code * VOUT_MV_PER_LSB) + VOUT_OFFSET_MV;
  /* Datasheet, IOUT_LIM: D[6:0] in 50 mA units. */
  status->iout_limit_ma = ((uint32_t)iout_lim & 0x7FU) * 50U;

  status->raw[0] = status1;
  status->raw[1] = status2;
  status->raw[2] = status3;
  status->raw[3] = fw_rev;
  return true;
}

/**
 * @brief  Read the registers 00h..15h of the reachable controller.
 * @param  image  Receives MPQ4242_PDO_IMAGE_BYTES bytes.
 * @return true on success.
 */
bool mpq4242_read_pdo_image(uint8_t *image)
{
  if (image == NULL)
  {
    return false;
  }
  for (uint8_t reg = 0U; reg < MPQ4242_PDO_IMAGE_BYTES; reg++)
  {
    if (!mpq4242_read_reg(reg, &image[reg]))
    {
      return false;
    }
  }
  return true;
}

/**
 * @brief  Write the power data objects of the reachable controller and read
 *         them back.
 *
 * Order: clock on, voltage and current registers, type register, enable
 * register. HOST_SET (02h) and the reserved bits of 00h and 01h are not
 * changed. The new objects are advertised to an attached sink only after
 * mpq4242_send_source_capabilities().
 *
 * @param  image  MPQ4242_PDO_IMAGE_BYTES bytes, see mpq4242_pdo_encode().
 * @return true when all registers were written and read back with the
 *         requested content.
 */
bool mpq4242_write_pdo_image(const uint8_t *image)
{
  uint8_t current[MPQ4242_PDO_IMAGE_BYTES];
  uint8_t set1;
  uint8_t set2;

  if ((image == NULL) || !clock_on() || !mpq4242_read_pdo_image(current))
  {
    return false;
  }

  for (uint8_t reg = MPQ4242_REG_PDO_I1; reg < MPQ4242_PDO_IMAGE_BYTES; reg++)
  {
    if ((current[reg] != image[reg]) && !bsp_i2c_write_reg(CFG_MPQ4242_I2C_ADDR, reg, &image[reg], 1U))
    {
      return false;
    }
  }

  set2 = (uint8_t)((current[MPQ4242_REG_PDO_SET2] & (uint8_t)~PDO_SET_MASK) | (image[MPQ4242_REG_PDO_SET2] & PDO_SET_MASK));
  set1 = (uint8_t)((current[MPQ4242_REG_PDO_SET1] & (uint8_t)~PDO_SET_MASK) | (image[MPQ4242_REG_PDO_SET1] & PDO_SET_MASK));
  if (!bsp_i2c_write_reg(CFG_MPQ4242_I2C_ADDR, MPQ4242_REG_PDO_SET2, &set2, 1U) ||
      !bsp_i2c_write_reg(CFG_MPQ4242_I2C_ADDR, MPQ4242_REG_PDO_SET1, &set1, 1U))
  {
    return false;
  }

  return mpq4242_read_pdo_image(current) && mpq4242_pdo_image_equal(current, image);
}

/**
 * @brief  Read all protection settings of the reachable controller.
 * @param  codes  Receives MPQ4242_PROTECTION_COUNT codes.
 * @return true when every register was read.
 */
bool mpq4242_read_protection(uint8_t *codes)
{
  uint8_t value;

  if (codes == NULL)
  {
    return false;
  }
  for (uint8_t field = 0U; field < MPQ4242_PROTECTION_COUNT; field++)
  {
    if (!mpq4242_read_reg(mpq4242_protection_reg(field), &value))
    {
      return false;
    }
    codes[field] = mpq4242_protection_get(field, value);
  }
  return true;
}

/**
 * @brief  Write the protection settings that differ to the reachable
 *         controller and read them back. The registers are volatile: the
 *         controller loads its own values when it starts.
 * @param  codes    MPQ4242_PROTECTION_COUNT codes.
 * @param  written  Set to true when a register was written.
 * @return true when the controller holds all codes.
 */
bool mpq4242_write_protection(const uint8_t *codes, bool *written)
{
  uint8_t value;
  uint8_t wanted;

  if ((codes == NULL) || (written == NULL))
  {
    return false;
  }
  for (uint8_t field = 0U; field < MPQ4242_PROTECTION_COUNT; field++)
  {
    uint8_t reg = mpq4242_protection_reg(field);

    if (!mpq4242_protection_valid(field, codes[field]) || !mpq4242_read_reg(reg, &value))
    {
      return false;
    }
    if (mpq4242_protection_get(field, value) != codes[field])
    {
      wanted = mpq4242_protection_put(field, value, codes[field]);
      *written = true;
      if (!mpq4242_write_reg(reg, wanted) || !mpq4242_read_reg(reg, &value) || (value != wanted))
      {
        return false;
      }
    }
  }
  return true;
}

/**
 * @brief  Make the reachable controller send its source capabilities again
 *         (CTL_SYS1.SEND_SRC_CAP). The other bits of the register, which
 *         include the I2C address, are kept.
 * @param  None
 * @return true on success.
 */
bool mpq4242_send_source_capabilities(void)
{
  uint8_t value = 0U;

  if (!clock_on() || !mpq4242_read_reg(MPQ4242_REG_CTL_SYS1, &value))
  {
    return false;
  }
  value |= CTL_SYS1_SEND_SRC_CAP;
  return bsp_i2c_write_reg(CFG_MPQ4242_I2C_ADDR, MPQ4242_REG_CTL_SYS1, &value, 1U);
}

/**
 * @brief  Send a USB PD hard reset to the attached device
 *         (PD_CTL2.HDRST). The other bits of the register are kept; the
 *         controller clears HDRST when the message is sent.
 * @param  None
 * @return true on success.
 */
bool mpq4242_send_hard_reset(void)
{
  uint8_t value = 0U;

  if (!mpq4242_read_reg(MPQ4242_REG_PD_CTL2, &value))
  {
    return false;
  }
  return mpq4242_write_reg(MPQ4242_REG_PD_CTL2, (uint8_t)(value | PD_CTL2_HDRST));
}

/**
 * @brief  Read the voltage of PDO1 of the reachable controller
 *         (CTL_SYS17.VBUS_VOLTAGE).
 * @param  code  Receives the field: 0 = 5.00 V, 1 = 5.05 V, 2 = 5.10 V, 3 = 5.15 V.
 * @return true on success.
 */
bool mpq4242_get_pdo1_voltage(uint8_t *code)
{
  uint8_t value = 0U;

  if ((code == NULL) || !mpq4242_read_reg(MPQ4242_REG_CTL_SYS17, &value))
  {
    return false;
  }
  *code = value & CTL_SYS17_VBUS_VOLTAGE_MASK;
  return true;
}

/**
 * @brief  Set the voltage of PDO1 of the reachable controller
 *         (CTL_SYS17.VBUS_VOLTAGE). The other bits of the register are kept.
 *         Takes effect with the next source capabilities.
 * @param  code  0 = 5.00 V, 1 = 5.05 V, 2 = 5.10 V, 3 = 5.15 V.
 * @return true when written and read back.
 */
bool mpq4242_set_pdo1_voltage(uint8_t code)
{
  uint8_t value = 0U;

  if ((code > CTL_SYS17_VBUS_VOLTAGE_MASK) || !mpq4242_read_reg(MPQ4242_REG_CTL_SYS17, &value))
  {
    return false;
  }
  value = (uint8_t)((value & (uint8_t)~CTL_SYS17_VBUS_VOLTAGE_MASK) | code);
  return mpq4242_write_reg(MPQ4242_REG_CTL_SYS17, value) && mpq4242_read_reg(MPQ4242_REG_CTL_SYS17, &value) &&
         ((value & CTL_SYS17_VBUS_VOLTAGE_MASK) == code);
}
