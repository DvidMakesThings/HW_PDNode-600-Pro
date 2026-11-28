/**
 * @file drivers/MPQ4242_driver.c
 * @brief MPQ4242GVE USB-PD source controller driver.
 *
 * All I2C transactions use TCA9548A_I2C_INSTANCE (i2c1).
 * The caller must select the correct TCA9548A channel before calling any
 * function in this driver.
 *
 * @project PDNode-600 Pro
 * @version 1.0.0
 */

#include "../CONFIG.h"
#include "MPQ4242_driver.h"
#include "i2c_bus.h"

#define MPQ4242_TAG     "[MPQ4242]"
#define MPQ4242_TIMEOUT 5000u   /* µs */

/* -------------------------------------------------------------------------- */
/*  Private helpers                                                           */
/* -------------------------------------------------------------------------- */

static bool mpq_write(uint8_t addr, uint8_t reg, uint8_t val) {
    return i2c_bus_write_reg8(TCA9548A_I2C_INSTANCE, addr, reg, val,
                              MPQ4242_TIMEOUT);
}

static bool mpq_read(uint8_t addr, uint8_t reg, uint8_t *out) {
    return i2c_bus_read_reg8(TCA9548A_I2C_INSTANCE, addr, reg, out,
                             MPQ4242_TIMEOUT);
}

/* -------------------------------------------------------------------------- */
/*  Public API                                                                */
/* -------------------------------------------------------------------------- */

bool MPQ4242_Probe(uint8_t addr) {
    uint8_t dummy = 0;
    return mpq_read(addr, MPQ4242_REG_MFR_ID, &dummy);
}

bool MPQ4242_Init(uint8_t addr) {
    /* Enable digital clock — must be done before modifying other registers.
     * Write-only register; no ACK error expected even if clock was already on. */
    mpq_write(addr, MPQ4242_REG_CLK_ON, 0x01u);

    /* Verify identity */
    uint8_t mfr = 0, dev = 0;
    if (!mpq_read(addr, MPQ4242_REG_MFR_ID, &mfr) ||
        !mpq_read(addr, MPQ4242_REG_DEV_ID, &dev)) {
        WARNING_PRINT("%s 0x%02X: not found\r\n", MPQ4242_TAG, addr);
        return false;
    }
    INFO_PRINT("%s 0x%02X: MFR=0x%02X DEV=0x%02X\r\n",
               MPQ4242_TAG, addr, mfr, dev);

    /* CTL_SYS2: enable I2C voltage control, configure GPIO1 as ATTACH status
     * output, configure GPIO2 as VCONN_EN for eMark cable 5 V supply. */
    uint8_t ctl2 = 0;
    mpq_read(addr, MPQ4242_REG_CTL_SYS2, &ctl2);
    ctl2 |= MPQ4242_SYS2_I2C_VOUT_EN |
            MPQ4242_SYS2_GPIO1_ATTACH_FLT |
            MPQ4242_SYS2_GPIO2_VCONN_IN;
    mpq_write(addr, MPQ4242_REG_CTL_SYS2, ctl2);

    /* PWR_CTL2: enable high-side VBUS switch (EN_VBUS). */
    uint8_t ctl2b = 0;
    mpq_read(addr, MPQ4242_REG_PWR_CTL2, &ctl2b);
    ctl2b |= MPQ4242_PCTL2_EN_VBUS;
    mpq_write(addr, MPQ4242_REG_PWR_CTL2, ctl2b);

    /* PWR_CTL1: assert EN bit — output also requires PMIC_EN/PD_ENABLE via MCP23017. */
    uint8_t pwr = 0;
    mpq_read(addr, MPQ4242_REG_PWR_CTL1, &pwr);
    pwr |= MPQ4242_PCTL1_EN;
    mpq_write(addr, MPQ4242_REG_PWR_CTL1, pwr);

    return true;
}

bool MPQ4242_ReadStatus(uint8_t addr, mpq4242_status_t *out) {
    if (!out) return false;
    memset(out, 0, sizeof(*out));

    uint8_t s1 = 0, s2 = 0, s3 = 0;
    if (!mpq_read(addr, MPQ4242_REG_STATUS1, &s1)) return false;
    /* S1 is latch-off — reading it clears all bits. Read S2 and S3 separately. */
    mpq_read(addr, MPQ4242_REG_STATUS2, &s2);
    mpq_read(addr, MPQ4242_REG_STATUS3, &s3);

    out->attached   = (s1 & MPQ4242_S1_ATTACHED) != 0;
    out->fault      = (s1 & MPQ4242_S1_FAULT)    != 0;
    out->cc_cv      = (s1 & MPQ4242_S1_CC_CV)    != 0;
    out->pdo_index  = (s2 >> 1) & 0x07u;   /* STATUS2 bits[3:1] */
    out->pdo_is_pps = (s2 & 0x01u) != 0;   /* STATUS2 bit[0]    */
    out->contract_w = (float)s3 * 0.5f;    /* 0.5 W per LSB     */
    return true;
}

bool MPQ4242_SetEnable(uint8_t addr, bool on) {
    uint8_t pwr = 0;
    if (!mpq_read(addr, MPQ4242_REG_PWR_CTL1, &pwr)) return false;
    if (on) pwr |=  MPQ4242_PCTL1_EN;
    else    pwr &= ~MPQ4242_PCTL1_EN;
    return mpq_write(addr, MPQ4242_REG_PWR_CTL1, pwr);
}

bool MPQ4242_SetVoltage(uint8_t addr, float volts) {
    uint16_t v = mpq4242_vout_encode(volts);
    /* VOUT_L: bits[2:0] of the 11-bit value */
    if (!mpq_write(addr, MPQ4242_REG_VOUT_L, (uint8_t)(v & 0x07u))) return false;
    /* VOUT_H: bits[10:3] */
    if (!mpq_write(addr, MPQ4242_REG_VOUT_H, (uint8_t)(v >> 3)))    return false;
    /* Pulse GO_BIT to apply the new voltage */
    return mpq_write(addr, MPQ4242_REG_CTL_SYS0, MPQ4242_SYS0_GO_BIT);
}

bool MPQ4242_SetCurrentLimit(uint8_t addr, float amps) {
    return mpq_write(addr, MPQ4242_REG_IOUT_LIM, mpq4242_ilim_encode(amps));
}
