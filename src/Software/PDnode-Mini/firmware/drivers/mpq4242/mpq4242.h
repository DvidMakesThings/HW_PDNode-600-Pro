/**
 * @file    mpq4242.h
 * @brief   Driver for the MPS MPQ4242 USB Type-C / USB-PD source controller
 *          with integrated buck-boost converter.
 *
 * Register names, addresses, units and bit positions follow the "I2C REGISTER
 * MAP" of the MPQ4242 datasheet rev. 1.0 (docs/Datasheets/MPQ4242GVE-AEC1.pdf).
 *
 * All MPQ4242 on the board share the I2C address 61h and sit behind separate
 * TCA9548A channels. The functions that access the bus address "the MPQ4242
 * that is currently reachable": the caller selects the channel and holds the
 * I2C bus lock around the calls.
 *
 * Bus access uses single-register transfers only. The datasheet documents the
 * single-register read (figure 21) and the multi-register write (figure 20),
 * but no multi-register read.
 *
 * What the controller does not provide: it has no register for the output
 * voltage or the output current. Telemetry is limited to the status flags, the
 * selected power data object and the contracted power.
 *
 * The functions in the section "Power data objects" work on a copy of the
 * registers 00h to 15h (the "PDO image") and do not access the bus; they are
 * implemented in mpq4242_pdo.c.
 */

#ifndef MPQ4242_H
#define MPQ4242_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @name Register addresses
 *  @{ */
#define MPQ4242_REG_PDO_SET1    0x00U  /**< D0..D5 = enable of PDO2..PDO7. */
#define MPQ4242_REG_PDO_SET2    0x01U  /**< D0..D5 = type of PDO2..PDO7, 0 = fixed, 1 = APDO (PPS). */
#define MPQ4242_REG_HOST_SET    0x02U  /**< Host capabilities; not changed by this driver. */
#define MPQ4242_REG_PDO_I1      0x03U  /**< PDO1 current, 20 mA per LSB. */
#define MPQ4242_REG_PDO_V2_L    0x04U  /**< First of 3 registers of PDO2: V_L, V_H, I. PDO3..7 follow. */
#define MPQ4242_REG_PDO_I7      0x15U  /**< Last register of the PDO block. */
#define MPQ4242_REG_PD_CTL2     0x17U  /**< D7 = HDRST: send a hard reset to the sink. */
#define MPQ4242_REG_PWR_CTL1    0x18U  /**< D7 = EN. */
#define MPQ4242_REG_PWR_CTL2    0x19U  /**< D7 = EN_VBUS, over-temperature thresholds. */
#define MPQ4242_REG_VOUT_L      0x1AU  /**< VOUT[2:0]. */
#define MPQ4242_REG_VOUT_H      0x1BU  /**< VOUT[10:3]. */
#define MPQ4242_REG_IOUT_LIM    0x1CU  /**< Output current limit threshold. */
#define MPQ4242_REG_CTL_SYS1    0x1EU  /**< D7 = SEND_SRC_CAP; D3..D0 = I2C address bits. */
#define MPQ4242_REG_CTL_SYS5    0x22U  /**< D5..D4 = CC_BLANK_TIMER. */
#define MPQ4242_REG_CTL_SYS6    0x23U  /**< VBATT_LOW1_PDP, 0.5 W per LSB. */
#define MPQ4242_REG_CTL_SYS8    0x25U  /**< VBATT_LOW2_PDP, 0.5 W per LSB. */
#define MPQ4242_REG_CTL_SYS10   0x27U  /**< OTW1_PDP, 0.5 W per LSB. */
#define MPQ4242_REG_CTL_SYS12   0x29U  /**< OTW2_NTC_PDP, 0.5 W per LSB. */
#define MPQ4242_REG_CTL_SYS14   0x2BU  /**< D7..D4 = VBATT_LOW_THLD1, D3..D0 = VBATT_LOW_THLD2. */
#define MPQ4242_REG_CTL_SYS15   0x2CU  /**< D7..D4 = VBATT_LOW_THLD3, D3..D2 = VBATT_LOW_BLK. */
#define MPQ4242_REG_CTL_SYS16   0x2DU  /**< D3..D1 = OTW2_THRESHOLD. */
#define MPQ4242_REG_CTL_SYS17   0x2EU  /**< D7..D6 = PEAK_CL. */
#define MPQ4242_REG_STATUS1     0x30U  /**< Status 1, cleared by reading. */
#define MPQ4242_REG_STATUS2     0x31U  /**< Status 2, cleared by reading. */
#define MPQ4242_REG_STATUS3     0x32U  /**< Contract power, 0.5 W per LSB. */
#define MPQ4242_REG_ID1         0x33U  /**< OTP suffix code: 00h = MPQ4242-0000, 01h = MPQ4242-0001. */
#define MPQ4242_REG_ID2         0x34U  /**< OTP software revision. */
#define MPQ4242_REG_FW_REV      0x35U  /**< Mismatch, give-back, cable capability, firmware revision. */
#define MPQ4242_REG_MAX_REQ_CUR 0x36U  /**< Maximum requested current, 20 mA per LSB. */
#define MPQ4242_REG_MFR_ID      0x37U  /**< Manufacturer ID, reads 09h. */
#define MPQ4242_REG_DEV_ID      0x38U  /**< Device ID, reads 58h. */
#define MPQ4242_REG_CLK_ON      0x39U  /**< Write 1 to enable the clock. */
#define MPQ4242_REG_LAST        0x39U  /**< Highest register address. */
/** @} */

#define MPQ4242_MFR_ID          0x09U  /**< Expected content of MFR_ID. */
#define MPQ4242_DEV_ID          0x58U  /**< Expected content of DEV_ID. */

/** @name Power data objects (datasheet, registers 00h to 15h)
 *  @{ */
#define MPQ4242_PDO_COUNT            7U      /**< PDO1 (fixed 5 V, always present) and PDO2..PDO7. */
#define MPQ4242_PDO_IMAGE_BYTES      22U     /**< Registers 00h..15h. */
#define MPQ4242_PDO1_VOLTAGE_MV      5000U   /**< PDO1 is fixed as a 5 V object. */
#define MPQ4242_VOLTAGE_STEP_MV      100U    /**< Unit of all PDO voltage registers. */
#define MPQ4242_FIXED_CURRENT_STEP_MA 20U    /**< Unit of the current register of a fixed PDO. */
#define MPQ4242_PPS_CURRENT_STEP_MA  50U     /**< Unit of the current register of an APDO. */
#define MPQ4242_FIXED_MIN_MV         5000U   /**< Lowest fixed voltage accepted: the 5 V of PDO1. */
#define MPQ4242_VOLTAGE_MAX_MV       22500U  /**< Recommended operating conditions: output voltage up to 22.5 V. */
#define MPQ4242_PPS_MIN_MV           3300U   /**< Lowest PPS voltage (PPS_MIN_SEL, 3.3 V applications). */
#define MPQ4242_CURRENT_MAX_MA       5000U   /**< Output current rating of the device: 5 A. */
#define MPQ4242_POWER_MAX_MW         100000UL /**< Recommended operating conditions: output "5A or 100W peak". */
#define MPQ4242_CABLE_3A_LIMIT_MA    3000U   /**< Above 3 A the device needs a cable rated for 5 A. */
/** @} */

/** Type of a power data object. */
typedef enum
{
  MPQ4242_PDO_OFF = 0,   /**< Not advertised. */
  MPQ4242_PDO_FIXED = 1, /**< Fixed supply. */
  MPQ4242_PDO_PPS = 2    /**< Augmented PDO: programmable power supply. */
} mpq4242_pdo_type_t;

/** One power data object in physical units. */
typedef struct
{
  uint8_t  type;            /**< ::mpq4242_pdo_type_t. */
  uint16_t voltage_mv;      /**< Fixed: output voltage. PPS: maximum voltage. */
  uint16_t min_voltage_mv;  /**< PPS: minimum voltage. Fixed: 0. */
  uint16_t current_ma;      /**< Maximum current. */
} mpq4242_pdo_t;

/** Decoded state of one controller. */
typedef struct
{
  bool     attached;        /**< STATUS1.ATTACHED: a sink is connected. */
  bool     cc2_selected;    /**< STATUS1.POL: CC2 is the active CC line (plug flipped). */
  bool     fault;           /**< STATUS1.FAULT: OCP, OTP or short to the supply occurred. */
  bool     short_vbatt;     /**< STATUS1.SHORT_VBATT: a connector pin is shorted to the supply. */
  bool     current_limit;   /**< STATUS1.CC_CV: output is in constant-current limit. */
  bool     ntc_event;       /**< STATUS1.NTC_ENTER or NTC2_ENTER: NTC event occurred. */
  bool     vin_low1;        /**< STATUS2.VBATT_LOW1_FLAG: input below first threshold. */
  bool     vin_low2;        /**< STATUS2.VBATT_LOW2_FLAG: input below second threshold. */
  bool     otw1;            /**< STATUS2.OTW1: over-temperature warning 1. */
  bool     otw2;            /**< STATUS2.OTW2: over-temperature warning 2. */
  uint8_t  pdo_index;       /**< STATUS2.SELECTED_PDO_INDEX: 0 = no contract, 1..7 = PDO number. */
  bool     pdo_is_pps;      /**< STATUS2.PDO_TYPE: selected PDO is a programmable supply. */
  uint32_t contract_mw;     /**< STATUS3: contracted power in mW. Without a contract the device
                                 reports 7.5 W or 15 W depending on the Type-C current advertisement. */
  bool     mismatch;        /**< FW_REV.MISMATCH: sink set the capability mismatch bit. */
  bool     giveback;        /**< FW_REV.GIVEBACK_FLAG. */
  bool     cable_5a;        /**< FW_REV.CABLE_CAP: cable is rated for 5 A. */
  uint8_t  firmware_rev;    /**< FW_REV.FIRMWARE_REVISION. */
  bool     max_request_valid; /**< max_request_ma is meaningful: mismatch set, no give-back, fixed PDO. */
  uint32_t max_request_ma;  /**< MAX_REQ_CUR in mA: current the sink asked for with the mismatch bit. */
  uint32_t vout_register_mv; /**< Content of VOUT_H/VOUT_L converted to mV. A setting, not a measurement. */
  uint32_t iout_limit_ma;   /**< IOUT_LIM in mA: constant-current limit of the converter in effect. A setting. */
  uint8_t  raw[4];          /**< STATUS1, STATUS2, STATUS3, FW_REV as read. */
} mpq4242_status_t;

/** Contract values derived from the status and the PDO registers. */
typedef struct
{
  bool     valid;          /**< A PD contract exists. */
  bool     voltage_valid;  /**< voltage_mv is known: fixed PDO. For PPS the device does not report
                                the voltage requested by the sink. */
  uint32_t voltage_mv;     /**< Voltage of the selected fixed PDO. */
  uint32_t current_ma;     /**< Contract power divided by the PDO voltage (PPS: by the maximum voltage). */
  uint32_t power_mw;       /**< Contract power as reported by STATUS3. */
} mpq4242_contract_t;

/* -- Bus access ------------------------------------------------------------- */

/**
 * @brief  Check manufacturer and device ID of the reachable controller.
 * @param  None
 * @return true when an MPQ4242 answered with the expected IDs.
 */
bool mpq4242_identify(void);

/**
 * @brief  Read the OTP identification of the reachable controller.
 * @param  otp_suffix    Receives ID1: 0 = MPQ4242-0000, 1 = MPQ4242-0001.
 * @param  otp_revision  Receives ID2: revision of the OTP content.
 * @return true on success.
 */
bool mpq4242_read_identity(uint8_t *otp_suffix, uint8_t *otp_revision);

/**
 * @brief  Read and decode the status registers of the reachable controller.
 *
 * STATUS1 and STATUS2 hold latched events that the device clears when they
 * are read; an event is therefore reported by exactly one call.
 *
 * @param  status  Receives the decoded state.
 * @return true on success.
 */
bool mpq4242_read_status(mpq4242_status_t *status);

/**
 * @brief  Read one register of the reachable controller.
 * @param  reg    Register address.
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool mpq4242_read_reg(uint8_t reg, uint8_t *value);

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
bool mpq4242_write_reg(uint8_t reg, uint8_t value);

/**
 * @brief  Read the registers 00h..15h of the reachable controller.
 * @param  image  Receives MPQ4242_PDO_IMAGE_BYTES bytes.
 * @return true on success.
 */
bool mpq4242_read_pdo_image(uint8_t *image);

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
bool mpq4242_write_pdo_image(const uint8_t *image);

/**
 * @brief  Make the reachable controller send its source capabilities again
 *         (CTL_SYS1.SEND_SRC_CAP). The other bits of the register, which
 *         include the I2C address, are kept.
 * @param  None
 * @return true on success.
 */
bool mpq4242_send_source_capabilities(void);

/**
 * @brief  Send a USB PD hard reset to the attached device
 *         (PD_CTL2.HDRST). The other bits of the register are kept; the
 *         controller clears HDRST when the message is sent.
 * @param  None
 * @return true on success.
 */
bool mpq4242_send_hard_reset(void);

/**
 * @brief  Read the voltage of PDO1 of the reachable controller
 *         (CTL_SYS17.VBUS_VOLTAGE).
 * @param  code  Receives the field: 0 = 5.00 V, 1 = 5.05 V, 2 = 5.10 V, 3 = 5.15 V.
 * @return true on success.
 */
bool mpq4242_get_pdo1_voltage(uint8_t *code);

/**
 * @brief  Set the voltage of PDO1 of the reachable controller
 *         (CTL_SYS17.VBUS_VOLTAGE). The other bits of the register are kept.
 *         Takes effect with the next source capabilities.
 * @param  code  0 = 5.00 V, 1 = 5.05 V, 2 = 5.10 V, 3 = 5.15 V.
 * @return true when written and read back.
 */
bool mpq4242_set_pdo1_voltage(uint8_t code);

/* -- Power data objects (no bus access) ------------------------------------- */

/**
 * @brief  Extract one power data object from a PDO image.
 * @param  image  MPQ4242_PDO_IMAGE_BYTES bytes read from the device or built
 *                with mpq4242_pdo_encode().
 * @param  index  PDO number 1..MPQ4242_PDO_COUNT.
 * @param  pdo    Receives the object. A disabled object has the type
 *                ::MPQ4242_PDO_OFF and the values stored in its registers.
 * @return true when the index is valid.
 */
bool mpq4242_pdo_decode(const uint8_t *image, uint8_t index, mpq4242_pdo_t *pdo);

/**
 * @brief  Store one power data object in a PDO image.
 *
 * Values are rounded down to the register resolution. Rejected: PDO1 with a
 * type other than fixed or a voltage other than 5 V; voltages and currents
 * outside the limits of the device (MPQ4242_*_MV, MPQ4242_CURRENT_MAX_MA); a
 * PPS object whose minimum is not below its maximum; an enabled object whose
 * voltage (PPS: highest voltage) times current exceeds MPQ4242_POWER_MAX_MW.
 *
 * @param  image  MPQ4242_PDO_IMAGE_BYTES bytes, updated in place.
 * @param  index  PDO number 1..MPQ4242_PDO_COUNT.
 * @param  pdo    Object to store.
 * @return true when the object was accepted.
 */
bool mpq4242_pdo_encode(uint8_t *image, uint8_t index, const mpq4242_pdo_t *pdo);

/**
 * @brief  Compare the power data objects of two PDO images. HOST_SET and the
 *         reserved bits are ignored.
 * @param  first   First image.
 * @param  second  Second image.
 * @return true when both describe the same objects.
 */
bool mpq4242_pdo_image_equal(const uint8_t *first, const uint8_t *second);

/**
 * @brief  Largest power of the objects that are enabled in a PDO image.
 * @param  image  MPQ4242_PDO_IMAGE_BYTES bytes.
 * @return Voltage x current of the strongest enabled object in mW.
 */
uint32_t mpq4242_pdo_image_max_power_mw(const uint8_t *image);

/**
 * @brief  Derive the contract values from a status and the PDO registers.
 * @param  status    Status read with mpq4242_read_status().
 * @param  image     PDO image read from the same device, or NULL when it is
 *                   not known.
 * @param  contract  Receives the contract values.
 * @return None
 */
void mpq4242_contract(const mpq4242_status_t *status, const uint8_t *image, mpq4242_contract_t *contract);

/** Protection settings of the controller that can be written over I2C. The
 *  value of a setting is the code of its register field. */
typedef enum
{
  MPQ4242_PROT_OTP_THRESHOLD = 0,   /**< Thermal shutdown: 0..3 = 155, 165, 175, 185 degC. */
  MPQ4242_PROT_OTW1_THRESHOLD = 1,  /**< First temperature warning: 0 = off, 1..7 = 105..165 degC in 10 degC steps. */
  MPQ4242_PROT_OTW2_THRESHOLD = 2,  /**< Second temperature warning: 0 = off, 1..7 = 105..165 degC in 10 degC steps. */
  MPQ4242_PROT_CC_BLANK_TIMER = 3,  /**< Blank time of the output current limit: 0..3 = none, 2, 16, 32 ms. */
  MPQ4242_PROT_PEAK_CL = 4,         /**< Peak current limit in boost mode: 0..3 = 8, 12, 16, 20 A. */
  MPQ4242_PROT_VIN_LOW_THLD1 = 5,   /**< First input threshold: 0 = off, 1..15 = 12.6 V..7.0 V in 0.4 V steps. */
  MPQ4242_PROT_VIN_LOW_THLD2 = 6,   /**< Second input threshold: 0 = off, 1..15 = 11.8 V..6.2 V in 0.4 V steps. */
  MPQ4242_PROT_VIN_LOW_THLD3 = 7,   /**< Shutdown input threshold: 0 = off, 1..15 = 9.8 V..4.2 V in 0.4 V steps. */
  MPQ4242_PROT_VIN_LOW_BLK = 8,     /**< Blank time of the input thresholds: 0..3 = 10, 160, 320, 640 ms. */
  MPQ4242_PROT_VIN_LOW1_PDP = 9,    /**< Power below the first input threshold, 0.5 W per LSB. */
  MPQ4242_PROT_VIN_LOW2_PDP = 10,   /**< Power below the second input threshold, 0.5 W per LSB. */
  MPQ4242_PROT_OTW1_PDP = 11,       /**< Power above the first temperature warning, 0.5 W per LSB. */
  MPQ4242_PROT_OTW2_PDP = 12        /**< Power above the second temperature warning, 0.5 W per LSB. */
} mpq4242_protection_t;

#define MPQ4242_PROTECTION_COUNT  13U  /**< Number of protection settings. */

/**
 * @brief  Register that holds a protection setting.
 * @param  field  ::mpq4242_protection_t.
 * @return Register address.
 */
uint8_t mpq4242_protection_reg(uint8_t field);

/**
 * @brief  Default code of a protection setting according to the datasheet.
 * @param  field  ::mpq4242_protection_t.
 * @return Code.
 */
uint8_t mpq4242_protection_default(uint8_t field);

/**
 * @brief  Check a code of a protection setting against the codes the
 *         controller defines.
 * @param  field  ::mpq4242_protection_t.
 * @param  code   Code to check.
 * @return true when the controller defines the code.
 */
bool mpq4242_protection_valid(uint8_t field, uint8_t code);

/**
 * @brief  Take the code of a protection setting out of its register.
 * @param  field  ::mpq4242_protection_t.
 * @param  value  Content of the register.
 * @return Code.
 */
uint8_t mpq4242_protection_get(uint8_t field, uint8_t value);

/**
 * @brief  Put the code of a protection setting into its register. The other
 *         bits of the register are kept.
 * @param  field  ::mpq4242_protection_t.
 * @param  value  Present content of the register.
 * @param  code   Code to store.
 * @return New content of the register.
 */
uint8_t mpq4242_protection_put(uint8_t field, uint8_t value, uint8_t code);

/**
 * @brief  Read all protection settings of the reachable controller.
 * @param  codes  Receives MPQ4242_PROTECTION_COUNT codes.
 * @return true when every register was read.
 */
bool mpq4242_read_protection(uint8_t *codes);

/**
 * @brief  Write the protection settings that differ to the reachable
 *         controller and read them back. The registers are volatile: the
 *         controller loads its own values when it starts.
 * @param  codes    MPQ4242_PROTECTION_COUNT codes.
 * @param  written  Set to true when a register was written.
 * @return true when the controller holds all codes.
 */
bool mpq4242_write_protection(const uint8_t *codes, bool *written);

#ifdef __cplusplus
}
#endif

#endif /* MPQ4242_H */
