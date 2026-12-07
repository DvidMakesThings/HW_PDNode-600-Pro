/**
 * @file    test_conv.c
 * @brief   PC-side test of the conversion code that has no hardware access:
 *          MPQ4242 power data objects (drivers/mpq4242/mpq4242_pdo.c),
 *          PAC1720 conversions (drivers/pac1720/pac1720_conv.c) and the CAN
 *          bit timing calculation (bsp/bsp_can_timing.c).
 *
 * Every check prints one line "PASS <name>" or "FAIL <name>". The exit code
 * is the number of failed checks.
 */

#include <stdio.h>
#include <string.h>

#include "CONFIG.h"
#include "bsp_can_timing.h"
#include "fault_recovery.h"
#include "mpq4242.h"
#include "pac1720.h"

/** Number of failed checks. */
static int fails;

/** Print the result line of a check and count a failure. */
#define CHECK(n, c)                              \
  do                                             \
  {                                              \
    int ok_ = (c) ? 1 : 0;                       \
    printf("%s %s\n", ok_ ? "PASS" : "FAIL", n); \
    if (!ok_)                                    \
    {                                            \
      fails++;                                   \
    }                                            \
  } while (0)

/**
 * @brief  Store a power data object in a PDO image.
 * @param  image    PDO image.
 * @param  index    PDO number.
 * @param  type     ::mpq4242_pdo_type_t.
 * @param  voltage  Voltage, or maximum voltage of a PPS object, in mV.
 * @param  minimum  Minimum voltage of a PPS object in mV, otherwise 0.
 * @param  current  Current in mA.
 * @return Result of mpq4242_pdo_encode().
 */
static bool put(uint8_t *image, uint8_t index, uint8_t type, uint16_t voltage, uint16_t minimum, uint16_t current)
{
  mpq4242_pdo_t pdo = { type, voltage, minimum, current };

  return mpq4242_pdo_encode(image, index, &pdo);
}

/**
 * @brief  Checks of the MPQ4242 power data objects: register layout, value
 *         limits, comparison of images, largest power and contract values.
 * @param  None
 * @return None
 */
static void test_pdo(void)
{
  uint8_t image[MPQ4242_PDO_IMAGE_BYTES];
  uint8_t other[MPQ4242_PDO_IMAGE_BYTES];
  mpq4242_pdo_t pdo;
  mpq4242_status_t status;
  mpq4242_contract_t contract;

  memset(image, 0, sizeof image);
  CHECK("pdo1: 5 V 3 A accepted", put(image, 1, MPQ4242_PDO_FIXED, 5000, 0, 3000) && image[0x03] == 150);
  CHECK("pdo1: other voltage refused", !put(image, 1, MPQ4242_PDO_FIXED, 9000, 0, 3000));
  CHECK("pdo1: cannot be switched off", !put(image, 1, MPQ4242_PDO_OFF, 5000, 0, 3000));
  CHECK("pdo2: fixed 9 V 3 A in registers 04h..06h",
        put(image, 2, MPQ4242_PDO_FIXED, 9000, 0, 3000) && image[0x04] == 90 && image[0x05] == 0 &&
        image[0x06] == 150 && (image[0x00] & 0x01) == 0x01 && (image[0x01] & 0x01) == 0x00);
  CHECK("pdo7: fixed 20 V 2.25 A in registers 13h..15h",
        put(image, 7, MPQ4242_PDO_FIXED, 20000, 0, 2250) && image[0x13] == 200 && image[0x15] == 112 &&
        (image[0x00] & 0x20) == 0x20);
  CHECK("pdo3: pps 3.3-11 V 3 A, 50 mA steps",
        put(image, 3, MPQ4242_PDO_PPS, 11000, 3300, 3000) && image[0x07] == 33 && image[0x08] == 110 &&
        image[0x09] == 60 && (image[0x01] & 0x02) == 0x02);
  CHECK("decode fixed", mpq4242_pdo_decode(image, 7, &pdo) && pdo.type == MPQ4242_PDO_FIXED &&
        pdo.voltage_mv == 20000 && pdo.min_voltage_mv == 0 && pdo.current_ma == 2240);
  CHECK("decode pps", mpq4242_pdo_decode(image, 3, &pdo) && pdo.type == MPQ4242_PDO_PPS &&
        pdo.voltage_mv == 11000 && pdo.min_voltage_mv == 3300 && pdo.current_ma == 3000);
  CHECK("decode pdo1", mpq4242_pdo_decode(image, 1, &pdo) && pdo.type == MPQ4242_PDO_FIXED &&
        pdo.voltage_mv == 5000 && pdo.current_ma == 3000);
  CHECK("decode: index out of range", !mpq4242_pdo_decode(image, 0, &pdo) && !mpq4242_pdo_decode(image, 8, &pdo));

  CHECK("fixed below 5 V refused", !put(image, 4, MPQ4242_PDO_FIXED, 4900, 0, 1000));
  CHECK("voltage above the device limit refused", !put(image, 4, MPQ4242_PDO_FIXED, 23000, 0, 1000));
  CHECK("current above 5 A refused", !put(image, 4, MPQ4242_PDO_FIXED, 9000, 0, 5020));
  CHECK("voltage above the operating range refused", !put(image, 4, MPQ4242_PDO_FIXED, 22600, 0, 1000));
  CHECK("fixed 20 V 5 A (100 W) accepted", put(image, 4, MPQ4242_PDO_FIXED, 20000, 0, 5000) &&
        put(image, 4, MPQ4242_PDO_OFF, 0, 0, 0));
  CHECK("fixed above 100 W refused", !put(image, 4, MPQ4242_PDO_FIXED, 22500, 0, 4460));
  CHECK("pps above 100 W refused", !put(image, 4, MPQ4242_PDO_PPS, 21000, 3300, 5000));
  CHECK("switched off object above 100 W is kept, enabling it is refused",
        put(image, 4, MPQ4242_PDO_OFF, 22500, 0, 5000) && !put(image, 4, MPQ4242_PDO_FIXED, 22500, 0, 5000) &&
        put(image, 4, MPQ4242_PDO_OFF, 0, 0, 0));
  CHECK("pps minimum below 3.3 V refused", !put(image, 4, MPQ4242_PDO_PPS, 11000, 3200, 3000));
  CHECK("pps minimum not below maximum refused", !put(image, 4, MPQ4242_PDO_PPS, 9000, 9000, 3000));
  CHECK("refused object leaves the image unchanged", image[0x0A] == 0 && image[0x0B] == 0 && image[0x0C] == 0);

  CHECK("switched off object keeps its values",
        put(image, 2, MPQ4242_PDO_OFF, 9000, 0, 3000) && (image[0x00] & 0x01) == 0 && image[0x04] == 90 &&
        mpq4242_pdo_decode(image, 2, &pdo) && pdo.type == MPQ4242_PDO_OFF && pdo.voltage_mv == 9000);
  CHECK("fixed to pps: off, set values, then type",
        put(image, 2, MPQ4242_PDO_OFF, 16000, 5000, 2000) && put(image, 2, MPQ4242_PDO_PPS, 16000, 5000, 2000) &&
        mpq4242_pdo_decode(image, 2, &pdo) && pdo.type == MPQ4242_PDO_PPS && pdo.min_voltage_mv == 5000);
  CHECK("back to fixed", put(image, 2, MPQ4242_PDO_FIXED, 9000, 0, 3000));

  memcpy(other, image, sizeof other);
  other[0x02] = 0x55;
  other[0x00] |= 0xC0;
  CHECK("images equal: HOST_SET and reserved bits ignored", mpq4242_pdo_image_equal(image, other));
  other[0x06]++;
  CHECK("images differ in a current", !mpq4242_pdo_image_equal(image, other));
  CHECK("largest power: 20 V x 2.24 A", mpq4242_pdo_image_max_power_mw(image) == 44800);

  memset(&status, 0, sizeof status);
  mpq4242_contract(&status, image, &contract);
  CHECK("no contract", !contract.valid && !contract.voltage_valid);
  status.pdo_index = 7;
  status.contract_mw = 45000;
  mpq4242_contract(&status, image, &contract);
  CHECK("fixed contract: voltage of the object, current from the power",
        contract.valid && contract.voltage_valid && contract.voltage_mv == 20000 && contract.current_ma == 2250 &&
        contract.power_mw == 45000);
  status.pdo_index = 3;
  status.pdo_is_pps = true;
  status.contract_mw = 33000;
  mpq4242_contract(&status, image, &contract);
  CHECK("pps contract: no voltage, current of the object",
        contract.valid && !contract.voltage_valid && contract.current_ma == 3000);
  mpq4242_contract(&status, NULL, &contract);
  CHECK("contract without the registers: power only",
        contract.valid && !contract.voltage_valid && contract.power_mw == 33000 && contract.current_ma == 0);
}

/**
 * @brief  Checks of the PAC1720 conversions: results, limits and the check of
 *         a channel configuration. The shunt is the one of the board.
 * @param  None
 * @return None
 */
static void test_pac(void)
{
  pac1720_channel_config_t config = { 5, 0, 3, 2, 0, true, true, 39843, 0, 3970, -4002 };
  pac1720_channel_config_t changed;

  CHECK("source voltage: datasheet example 7.4 V", pac1720_source_mv(0x2F40) == 7383);
  CHECK("source voltage: zero and full scale",
        pac1720_source_mv(0) == 0 && pac1720_source_mv(0xFFE0) == 39980);
  CHECK("sense: full scale positive, 80 mV range, 20 mOhm",
        pac1720_sense_ma(0x7FF0, 0x53, CFG_PAC_SHUNT_UOHM) == 4000);
  CHECK("sense: full scale negative", pac1720_sense_ma(0x8010, 0x53, CFG_PAC_SHUNT_UOHM) == -4000);
  CHECK("sense: half scale, 10 mV range", pac1720_sense_ma(0x4000, 0x50, CFG_PAC_SHUNT_UOHM) == 250);
  CHECK("sense: 2.5 ms sampling, sign + 6 bits", pac1720_sense_ma(0x7E00, 0x03, CFG_PAC_SHUNT_UOHM) == 4000);
  CHECK("full scale current of the ranges",
        pac1720_full_scale_ma(0, CFG_PAC_SHUNT_UOHM) == 500 && pac1720_full_scale_ma(3, CFG_PAC_SHUNT_UOHM) == 4000);

  CHECK("voltage limit codes", pac1720_voltage_limit_code(0) == 0 && pac1720_voltage_limit_code(5000) == 0x20 &&
        pac1720_voltage_limit_code(20000) == 0x80 && pac1720_voltage_limit_code(60000) == 0xFF);
  CHECK("voltage limit of a code", pac1720_voltage_limit_mv(0x20) == 5000 && pac1720_voltage_limit_mv(0xFF) == 39843);
  CHECK("power-on voltage limits match the defaults",
        pac1720_voltage_limit_code(CFG_USBA_VOLTAGE_HIGH_DEFAULT_MV) == 0xFF &&
        pac1720_voltage_limit_code(CFG_USBA_VOLTAGE_LOW_DEFAULT_MV) == 0x00);
  CHECK("power-on current limits match the defaults",
        pac1720_current_limit_code(CFG_USBA_CURRENT_HIGH_DEFAULT_MA, 3, CFG_PAC_SHUNT_UOHM) == 127 &&
        pac1720_current_limit_code(CFG_USBA_CURRENT_LOW_DEFAULT_MA, 3, CFG_PAC_SHUNT_UOHM) == -128);
  CHECK("current limit of a code",
        pac1720_current_limit_ma(127, 3, CFG_PAC_SHUNT_UOHM) == 3970 &&
        pac1720_current_limit_ma(-128, 3, CFG_PAC_SHUNT_UOHM) == -4001 &&
        pac1720_current_limit_ma(64, 0, CFG_PAC_SHUNT_UOHM) == 250);
  CHECK("current limit codes are limited to the register",
        pac1720_current_limit_code(9000, 3, CFG_PAC_SHUNT_UOHM) == 127 &&
        pac1720_current_limit_code(-9000, 3, CFG_PAC_SHUNT_UOHM) == -128);
  CHECK("2 A limit", pac1720_current_limit_code(2000, 3, CFG_PAC_SHUNT_UOHM) == 64);

  CHECK("default configuration valid", pac1720_config_valid(&config, CFG_PAC_SHUNT_UOHM));
  changed = config;
  changed.current_range = 2;
  CHECK("limits outside a smaller range refused", !pac1720_config_valid(&changed, CFG_PAC_SHUNT_UOHM));
  changed.current_high_ma = 1500;
  changed.current_low_ma = -1500;
  CHECK("limits inside the smaller range accepted", pac1720_config_valid(&changed, CFG_PAC_SHUNT_UOHM));
  changed = config;
  changed.voltage_low_mv = 39843;
  CHECK("low limit not below high limit refused", !pac1720_config_valid(&changed, CFG_PAC_SHUNT_UOHM));
  changed = config;
  changed.current_sample_time = 8;
  CHECK("register code out of range refused", !pac1720_config_valid(&changed, CFG_PAC_SHUNT_UOHM));
}

/**
 * @brief  Checks of the CAN bit timing calculation with the clock and the
 *         value ranges of the FDCAN peripheral.
 * @param  None
 * @return None
 */
static void test_can_timing(void)
{
  const bsp_can_timing_limits_t nominal = { 512, 2, 256, 2, 128 };
  const bsp_can_timing_limits_t data = { 32, 1, 32, 1, 16 };
  const bsp_can_timing_t generated_nominal = { 1, 229, 58 };
  const bsp_can_timing_t generated_data = { 2, 26, 9 };
  const uint32_t clock = 144000000;
  bsp_can_timing_t timing;

  CHECK("generated nominal timing: 500 kbit/s, 79.8 %",
        bsp_can_timing_bitrate(clock, &generated_nominal) == 500000 &&
        bsp_can_timing_sample_permille(&generated_nominal) == 798);
  CHECK("generated data timing: 2 Mbit/s, 75 %",
        bsp_can_timing_bitrate(clock, &generated_data) == 2000000 &&
        bsp_can_timing_sample_permille(&generated_data) == 750);
  CHECK("500 kbit/s gives the generated timing",
        bsp_can_timing_solve(clock, 500000, 798, &nominal, &timing) && timing.prescaler == 1 &&
        timing.seg1 == 229 && timing.seg2 == 58);
  CHECK("2 Mbit/s gives the generated timing",
        bsp_can_timing_solve(clock, 2000000, 750, &data, &timing) && timing.prescaler == 2 && timing.seg1 == 26 &&
        timing.seg2 == 9);
  CHECK("250 kbit/s", bsp_can_timing_solve(clock, 250000, 798, &nominal, &timing) &&
        bsp_can_timing_bitrate(clock, &timing) == 250000 && timing.prescaler == 2 &&
        bsp_can_timing_sample_permille(&timing) >= 795 && bsp_can_timing_sample_permille(&timing) <= 801);
  CHECK("125 kbit/s and 1 Mbit/s",
        bsp_can_timing_solve(clock, 125000, 798, &nominal, &timing) &&
        bsp_can_timing_bitrate(clock, &timing) == 125000 &&
        bsp_can_timing_solve(clock, 1000000, 798, &nominal, &timing) &&
        bsp_can_timing_bitrate(clock, &timing) == 1000000 && timing.prescaler == 1);
  CHECK("8 Mbit/s data: 18 quanta",
        bsp_can_timing_solve(clock, 8000000, 750, &data, &timing) && timing.prescaler == 1 &&
        (1 + timing.seg1 + timing.seg2) == 18 && timing.seg2 >= 1);
  CHECK("4 Mbit/s data", bsp_can_timing_solve(clock, 4000000, 750, &data, &timing) &&
        bsp_can_timing_bitrate(clock, &timing) == 4000000 && timing.seg1 <= 32 && timing.seg2 <= 16);
  CHECK("bit rate that does not divide the clock refused", !bsp_can_timing_solve(clock, 333333, 798, &nominal, &timing));
  CHECK("bit rate too low for the peripheral refused", !bsp_can_timing_solve(clock, 500, 798, &nominal, &timing));
  CHECK("bit rate 0 refused", !bsp_can_timing_solve(clock, 0, 798, &nominal, &timing));
  CHECK("segments stay inside their ranges at an extreme sample point",
        bsp_can_timing_solve(clock, 500000, 990, &nominal, &timing) && timing.seg1 <= 256 && timing.seg2 >= 2 &&
        bsp_can_timing_bitrate(clock, &timing) == 500000);
}

/**
 * @brief  Check the register fields of the protection settings.
 * @param  None
 * @return None
 */
static void test_protection(void)
{
  bool ok = true;

  CHECK("OTP threshold: bits 2..0 of 19h, default 175 degC",
        mpq4242_protection_reg(MPQ4242_PROT_OTP_THRESHOLD) == 0x19 &&
        mpq4242_protection_default(MPQ4242_PROT_OTP_THRESHOLD) == 2 &&
        mpq4242_protection_get(MPQ4242_PROT_OTP_THRESHOLD, 0xA2) == 2);
  CHECK("OTW1 threshold: bits 5..3 of 19h, other bits kept",
        mpq4242_protection_get(MPQ4242_PROT_OTW1_THRESHOLD, 0xA2) == 4 &&
        mpq4242_protection_put(MPQ4242_PROT_OTW1_THRESHOLD, 0xA2, 7) == 0xBA);
  CHECK("OTW2 threshold: bits 3..1 of 2Dh", mpq4242_protection_put(MPQ4242_PROT_OTW2_THRESHOLD, 0x81, 5) == 0x8B);
  CHECK("input thresholds 1 and 2 share 2Bh",
        mpq4242_protection_put(MPQ4242_PROT_VIN_LOW_THLD1, 0x48, 1) == 0x18 &&
        mpq4242_protection_put(MPQ4242_PROT_VIN_LOW_THLD2, 0x48, 15) == 0x4F);
  CHECK("peak current limit: bits 7..6 of 2Eh", mpq4242_protection_get(MPQ4242_PROT_PEAK_CL, 0xD2) == 3);
  CHECK("reserved thermal shutdown codes refused",
        mpq4242_protection_valid(MPQ4242_PROT_OTP_THRESHOLD, 3) && !mpq4242_protection_valid(MPQ4242_PROT_OTP_THRESHOLD, 4));
  CHECK("power 0 refused, 0.5 W..127.5 W accepted",
        !mpq4242_protection_valid(MPQ4242_PROT_OTW1_PDP, 0) && mpq4242_protection_valid(MPQ4242_PROT_OTW1_PDP, 1) &&
        mpq4242_protection_valid(MPQ4242_PROT_OTW1_PDP, 255));
  for (uint8_t field = 0; field < MPQ4242_PROTECTION_COUNT; field++)
  {
    uint8_t code = mpq4242_protection_default(field);

    ok = ok && mpq4242_protection_valid(field, code) &&
         mpq4242_protection_get(field, mpq4242_protection_put(field, 0xFF, code)) == code &&
         mpq4242_protection_get(field, mpq4242_protection_put(field, 0x00, code)) == code;
  }
  CHECK("every default is a defined code and survives the register", ok);
  CHECK("defaults: 45 W and 15 W at low input, 45 W and 30 W at the warnings",
        mpq4242_protection_default(MPQ4242_PROT_VIN_LOW1_PDP) == 90 && mpq4242_protection_default(MPQ4242_PROT_VIN_LOW2_PDP) == 30 &&
        mpq4242_protection_default(MPQ4242_PROT_OTW1_PDP) == 90 && mpq4242_protection_default(MPQ4242_PROT_OTW2_PDP) == 60);
}

/**
 * @brief  Advance the fault recovery by one poll.
 * @param  recovery  Recovery data.
 * @param  config    Recovery settings.
 * @param  fault     Fault reported in this poll.
 * @param  now_ms    Time in ms.
 * @return true when the output may be on.
 */
static bool step(fault_recovery_t *recovery, const fault_recovery_config_t *config, bool fault, uint32_t now_ms)
{
  return fault_recovery_step(recovery, config, fault, now_ms);
}

/**
 * @brief  Check the fault recovery: latching, manual clearing, automatic
 *         retries with limit and delay, reset of the retry counter.
 * @param  None
 * @return None
 */
static void test_fault_recovery(void)
{
  const fault_recovery_config_t manual = { FAULT_RECOVERY_MANUAL, 3, 5 };
  const fault_recovery_config_t automatic = { FAULT_RECOVERY_AUTOMATIC, 2, 5 };
  const fault_recovery_config_t endless = { FAULT_RECOVERY_AUTOMATIC, 0, 1 };
  const uint32_t wrap = 0xFFFFF000UL;
  fault_recovery_t r;
  uint32_t now = 0;

  fault_recovery_clear(&r);
  CHECK("no fault: output stays on", step(&r, &manual, false, 0) && r.state == FAULT_RECOVERY_IDLE);
  CHECK("manual: a fault latches the output off", !step(&r, &manual, true, 100) && r.state == FAULT_RECOVERY_LATCHED);
  CHECK("manual: stays latched without a fault", !step(&r, &manual, false, 1000000) && r.state == FAULT_RECOVERY_LATCHED);
  fault_recovery_clear(&r);
  CHECK("manual: output on again after clearing", step(&r, &manual, false, 1000100));

  CHECK("automatic: a fault switches off and waits", !step(&r, &automatic, true, 1000) && r.state == FAULT_RECOVERY_WAITING);
  CHECK("automatic: still off before the delay", !step(&r, &automatic, false, 5999));
  CHECK("automatic: on again after the delay", step(&r, &automatic, false, 6000) && r.retries == 1);
  CHECK("automatic: second fault, second retry",
        !step(&r, &automatic, true, 6100) && !step(&r, &automatic, false, 11099) &&
        step(&r, &automatic, false, 11100) && r.retries == 2);
  CHECK("automatic: latched when the retry limit is reached",
        !step(&r, &automatic, true, 11200) && r.state == FAULT_RECOVERY_LATCHED && !step(&r, &automatic, false, 100000));
  fault_recovery_clear(&r);
  CHECK("clearing starts the retry counter at 0", r.retries == 0 && step(&r, &automatic, false, 100100));

  (void)step(&r, &automatic, true, 200000);
  (void)step(&r, &automatic, false, 205000);
  CHECK("retry counter kept before the fault-free time",
        step(&r, &automatic, false, 205000 + CFG_FAULT_RETRY_RESET_MS - 1) && r.retries == 1);
  CHECK("retry counter starts again after the fault-free time",
        step(&r, &automatic, false, 205000 + CFG_FAULT_RETRY_RESET_MS) && r.retries == 0);

  (void)step(&r, &automatic, true, 400000);
  CHECK("change to manual while waiting latches", !step(&r, &manual, false, 400001) && r.state == FAULT_RECOVERY_LATCHED);

  fault_recovery_clear(&r);
  for (int i = 0; i < 300; i++)
  {
    (void)step(&r, &endless, true, now);
    now += 1000;
    (void)step(&r, &endless, false, now);
    now += 10;
  }
  CHECK("no limit: retries continue, counter stops at 255", r.state == FAULT_RECOVERY_IDLE && r.retries == 255);

  fault_recovery_clear(&r);
  (void)step(&r, &automatic, true, wrap);
  CHECK("delay across the wrap of the time counter",
        !step(&r, &automatic, false, wrap + 4999U) && step(&r, &automatic, false, wrap + 5000U));
}

/**
 * @brief  Run all checks.
 * @param  None
 * @return Number of failed checks.
 */
int main(void)
{
  test_pdo();
  test_pac();
  test_can_timing();
  test_fault_recovery();
  test_protection();
  printf("failures: %d\n", fails);
  return fails;
}
