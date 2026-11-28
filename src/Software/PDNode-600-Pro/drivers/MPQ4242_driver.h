/**
 * @file drivers/MPQ4242_driver.h
 * @brief MPQ4242GVE USB-PD 3.0 source controller driver (I2C via TCA9548A).
 *
 * One MPQ4242 per PDCard slot. All share I2C address 0x61 (default OTP),
 * isolated per-slot by the TCA9548A 8-channel I2C mux.
 *
 * Always call TCA9548_SelectChannel(port) before any function in this driver,
 * and TCA9548_DisableAll() when done.
 *
 * @project PDNode-600 Pro
 */

#pragma once
#include "../CONFIG.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 7-bit I2C address (default OTP: I2C_SLAVE_ADDRESS = 0001b → 0b1100001) */
#define MPQ4242_I2C_ADDR        0x61u

/* -------------------------------------------------------------------------- */
/*  Register Map (MPQ4242 Rev. 1.0 datasheet)                                */
/* -------------------------------------------------------------------------- */
#define MPQ4242_REG_PWR_CTL1    0x18u   /* EN, MODE, FREQ, LINE_DROP_COMP    */
#define MPQ4242_REG_PWR_CTL2    0x19u   /* EN_VBUS, OTW thresholds           */
#define MPQ4242_REG_VOUT_L      0x1Au   /* VOUT bits[2:0] (11-bit encoding)  */
#define MPQ4242_REG_VOUT_H      0x1Bu   /* VOUT bits[10:3]                   */
#define MPQ4242_REG_IOUT_LIM    0x1Cu   /* CC current limit, 50 mA/LSB       */
#define MPQ4242_REG_CTL_SYS0    0x1Du   /* GO_BIT — apply VOUT/IOUT changes  */
#define MPQ4242_REG_CTL_SYS2    0x1Fu   /* GPIO1, GPIO2, I2C_CTL_VOUT_EN     */
#define MPQ4242_REG_STATUS1     0x30u   /* ATTACHED, FAULT, CC_CV (latch-off)*/
#define MPQ4242_REG_STATUS2     0x31u   /* OTW flags, PDO_INDEX (latch-off)  */
#define MPQ4242_REG_STATUS3     0x32u   /* CONTRACT_POWER (instantaneous)    */
#define MPQ4242_REG_MFR_ID      0x37u   /* Expected 0x09                     */
#define MPQ4242_REG_DEV_ID      0x38u   /* Expected 0x58                     */
#define MPQ4242_REG_CLK_ON      0x39u   /* Write 0x01 to enable digital clock*/

/* -------------------------------------------------------------------------- */
/*  Bit masks                                                                 */
/* -------------------------------------------------------------------------- */

/* STATUS1 (0x30) — latch-off, clears on read */
#define MPQ4242_S1_ATTACHED     (1u << 7)   /* Sink connected event          */
#define MPQ4242_S1_FAULT        (1u << 3)   /* OCP/OTP/short fault event     */
#define MPQ4242_S1_CC_CV        (1u << 1)   /* Output in CC current-limit    */

/* PWR_CTL1 (0x18) */
#define MPQ4242_PCTL1_EN        (1u << 7)   /* 1 = converter enabled         */

/* PWR_CTL2 (0x19) — D[7]=EN_VBUS, D[6]=PPS_MIN_SEL, D[5:3]=OTW1, D[2:0]=OTP */
#define MPQ4242_PCTL2_EN_VBUS   (1u << 7)   /* 1 = force-enable VBUS output */

/* CTL_SYS0 (0x1D) */
#define MPQ4242_SYS0_GO_BIT     (1u << 0)   /* Apply VOUT/IOUT_LIM changes  */

/* CTL_SYS2 (0x1F) — per datasheet register map:
 *   D[7:5] = GPIO1[2:0]  000=POWER_SHARE1  010=FAULT  100/101=ATTACH_FLT_ALT  111=IMON
 *   D[4:2] = GPIO2[2:0]  001=POL  010=NTC  011=VCONN_IN  101=ATTACH  110=POWER_SHARE2
 *   D[1]   = I2C_CTL_VOUT_EN
 *
 * GPIO1 ATTACH_FLT_ALT (100b→bits[7:5]): open-drain, pulls low 12µs on attach
 *   or stays low on fault. Useful for fault indication; attach pulse too short
 *   to catch by 500ms polling — use STATUS1.ATTACHED + VBUS threshold instead.
 * GPIO2 VCONN_IN (011b→bits[4:2]): external 5V/1.5W VCONN supply input.
 */
#define MPQ4242_SYS2_GPIO1_ATTACH_FLT  (4u << 5)  /* GPIO1 = ATTACH_FLT_ALT  */
#define MPQ4242_SYS2_GPIO2_VCONN_IN    (3u << 2)  /* GPIO2 = VCONN_IN 5V     */
#define MPQ4242_SYS2_I2C_VOUT_EN       (1u << 1)  /* Enable I2C voltage ctrl */

/* -------------------------------------------------------------------------- */
/*  Encoding helpers                                                          */
/* -------------------------------------------------------------------------- */

/**
 * Encode target voltage to 11-bit VOUT register value.
 * VOUT(V) = raw / 100 + 2.5  →  raw = (V - 2.5) × 100
 * Range: 3.3 V (raw=80) to 22.5 V (raw=2000). Clamped to [0, 2047].
 */
static inline uint16_t mpq4242_vout_encode(float volts) {
    int v = (int)((volts - 2.5f) * 100.0f + 0.5f);
    if (v < 0)    v = 0;
    if (v > 2047) v = 2047;
    return (uint16_t)v;
}

/**
 * Encode current limit to IOUT_LIM register value.
 * limit(A) = raw × 0.05 A/LSB.  Range: 1.0 A (0x14) to 6.35 A (0x7F).
 */
static inline uint8_t mpq4242_ilim_encode(float amps) {
    int v = (int)(amps / 0.05f + 0.5f);
    if (v < 0x14) v = 0x14;
    if (v > 0x7F) v = 0x7F;
    return (uint8_t)v;
}

/* -------------------------------------------------------------------------- */
/*  Status snapshot                                                           */
/* -------------------------------------------------------------------------- */

/**
 * @brief Polled status from STATUS1 / STATUS2 / STATUS3.
 *
 * STATUS1 and STATUS2 are latch-off registers (cleared by read).
 * @c attached and @c fault indicate events that occurred since the previous
 * read, not necessarily the current steady-state.
 * STATUS3.contract_w is instantaneous (non-latch).
 */
typedef struct {
    bool    attached;       /**< Sink-connect event since last read (S1 latch)*/
    bool    fault;          /**< Fault event since last read (S1 latch)        */
    bool    cc_cv;          /**< Output currently in CC current-limit mode     */
    uint8_t pdo_index;      /**< Selected PDO 1-7; 0 = no PD contract (S2)    */
    bool    pdo_is_pps;     /**< true = APDO/PPS, false = fixed PDO            */
    float   contract_w;     /**< PD contracted power in Watts (S3, live)       */
} mpq4242_status_t;

/* -------------------------------------------------------------------------- */
/*  Public API                                                                */
/* -------------------------------------------------------------------------- */

/**
 * @brief Probe for MPQ4242 presence by reading the MFR_ID register.
 *
 * Non-destructive (read-only). Use this for card-presence detection.
 *
 * @param addr  7-bit I2C address
 * @return true if device ACKs and returns data
 */
bool MPQ4242_Probe(uint8_t addr);

/**
 * @brief Initialise MPQ4242 on the currently-selected TCA channel.
 *
 * Enables the digital clock, verifies MFR/DEV IDs, enables I2C voltage
 * control, and asserts the EN bit.
 *
 * @param addr  7-bit I2C address (MPQ4242_I2C_ADDR = 0x61)
 * @return true on success
 */
bool MPQ4242_Init(uint8_t addr);

/**
 * @brief Read live status from STATUS1 / STATUS2 / STATUS3.
 *
 * STATUS1 and STATUS2 are latch-off; see @c mpq4242_status_t notes.
 *
 * @param addr  Device I2C address
 * @param out   Status struct to populate
 * @return true on success
 */
bool MPQ4242_ReadStatus(uint8_t addr, mpq4242_status_t *out);

/**
 * @brief Set the EN bit in PWR_CTL1.
 *
 * Full port enable also requires PMIC_EN and PD_ENABLE via MCP23017.
 *
 * @param addr  Device I2C address
 * @param on    true = enable converter, false = disable
 * @return true on success
 */
bool MPQ4242_SetEnable(uint8_t addr, bool on);

/**
 * @brief Set output voltage via I2C (requires I2C_CTL_VOUT_EN from init).
 *
 * Writes VOUT_L / VOUT_H then pulses GO_BIT.
 *
 * @param addr   Device I2C address
 * @param volts  Target voltage in V (3.3 – 22.5 V)
 * @return true on success
 */
bool MPQ4242_SetVoltage(uint8_t addr, float volts);

/**
 * @brief Set the CC output current limit.
 *
 * @param addr  Device I2C address
 * @param amps  Current limit in A (1.0 – 6.35 A)
 * @return true on success
 */
bool MPQ4242_SetCurrentLimit(uint8_t addr, float amps);

#ifdef __cplusplus
}
#endif
