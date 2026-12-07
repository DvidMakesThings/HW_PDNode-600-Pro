/**
 * @file    power_mon.c
 * @brief   Supply monitoring and analog multiplexer access.
 */

#include "power_mon.h"

#include <stddef.h>
#include <stdio.h>

#include "CONFIG.h"
#include "bsp_adc.h"
#include "bsp_gpio.h"
#include "bsp_system.h"
#include "calibration.h"
#include "health.h"
#include "mcp23017.h"
#include "FreeRTOS.h"
#include "semphr.h"

/** Latest measurements. */
static power_mon_data_t s_data;
/** Mutex protecting s_data, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;

/**
 * @brief  Convert an INA190A1 output voltage into a current.
 *
 * The amplifier output is referenced to +1V25_REF:
 * I = (Vout - Vref) / (gain * Rshunt).
 *
 * @param  diff_uv     Amplifier output minus reference in microvolts.
 * @param  shunt_uohm  Shunt resistance in micro-ohm.
 * @return Current in mA.
 */
static int32_t sense_current_ma(int32_t diff_uv, uint32_t shunt_uohm)
{
  return (int32_t)(((int64_t)diff_uv * 1000) / ((int64_t)CFG_SENSE_AMP_GAIN * (int64_t)shunt_uohm));
}

/**
 * @brief  Create the data mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void power_mon_init(void)
{
  s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_storage);
}

/**
 * @brief  Measure the voltage at the source side of one analog multiplexer
 *         input (divider already taken into account).
 *
 * Selects the input through the MCP23017, waits for the buffer to settle and
 * converts. Blocks for about CFG_MUX_SETTLE_MS. Requires the port expander to
 * be initialised (pd_ports_init()).
 *
 * @param  mux_channel  Multiplexer input 0..15.
 * @param  mv           Receives the voltage in mV.
 * @return true on success.
 */
bool power_mon_mux_read_mv(uint8_t mux_channel, uint32_t *mv)
{
  uint8_t select = 0U;
  uint32_t pin_mv = 0U;

  if ((mv == NULL) || (mux_channel > 15U))
  {
    return false;
  }

  /* Channel number bit n drives select input Sn; /E low enables the switch. */
  if ((mux_channel & 0x01U) != 0U) { select |= (uint8_t)(1U << CFG_MCP_GPA_MUX_S0_BIT); }
  if ((mux_channel & 0x02U) != 0U) { select |= (uint8_t)(1U << CFG_MCP_GPA_MUX_S1_BIT); }
  if ((mux_channel & 0x04U) != 0U) { select |= (uint8_t)(1U << CFG_MCP_GPA_MUX_S2_BIT); }
  if ((mux_channel & 0x08U) != 0U) { select |= (uint8_t)(1U << CFG_MCP_GPA_MUX_S3_BIT); }

  if (!mcp23017_write(MCP23017_PORT_A, CFG_MCP_GPA_OUTPUT_MASK, select))
  {
    return false;
  }
  bsp_delay_ms(CFG_MUX_SETTLE_MS);
  if (!bsp_adc_read_mv(BSP_ADC_PDB, &pin_mv))
  {
    return false;
  }
  *mv = (pin_mv * CFG_MUX_DIVIDER_NUM) / CFG_MUX_DIVIDER_DEN;
  return true;
}

/**
 * @brief  Calibrate a voltage reading.
 * @param  channel  Calibration channel.
 * @param  raw_mv   Reading in mV.
 * @return Calibrated reading in mV, not below 0.
 */
static uint32_t calibrated_mv(cal_channel_t channel, uint32_t raw_mv)
{
  int32_t value = calibration_apply(channel, (int32_t)raw_mv);

  return (value > 0) ? (uint32_t)value : 0U;
}

/**
 * @brief  Absolute value of a current.
 * @param  milliamp  Current in mA, either sign.
 * @return Magnitude in mA.
 */
static int32_t magnitude_ma(int32_t milliamp)
{
  return (milliamp < 0) ? -milliamp : milliamp;
}

/**
 * @brief  Take one set of measurements and update the health flags.
 *         Called periodically from the power task.
 * @param  None
 * @return None
 */
void power_mon_poll(void)
{
  power_mon_data_t data = { 0 };
  uint32_t ref_uv = 0U;
  int32_t input_uv = 0;
  int32_t can_uv = 0;
  uint32_t mgmt_pin_mv = 0U;
  bool adc_ok;
  bool vin_ok;

  data.pgood = bsp_gpio_get(BSP_SIG_PGOOD);

  /* Each amplifier output is read in turn with the reference in one start of
     the ADC, so both see the same calibration. */
  adc_ok = bsp_adc_read_diff_uv(BSP_ADC_INPUT_CURRENT, BSP_ADC_REF_1V25, CFG_SENSE_OVERSAMPLE, &input_uv, &ref_uv) &&
           bsp_adc_read_diff_uv(BSP_ADC_CAN_CURRENT, BSP_ADC_REF_1V25, CFG_SENSE_OVERSAMPLE, &can_uv, NULL) &&
           bsp_adc_read_mv(BSP_ADC_VBUS_MGMT, &mgmt_pin_mv);
  data.ref_mv = (ref_uv + 500U) / 1000U;
  vin_ok = power_mon_mux_read_mv(CFG_MUX_CH_VIN, &data.vin_mv);
  if (vin_ok)
  {
    data.vin_mv = calibrated_mv(CAL_VIN, data.vin_mv);
  }

  if (adc_ok)
  {
    /* The reference is subtracted first, then the calibration is applied. */
    /* The currents are reported as magnitudes: the sign only reflects the
       orientation of the sense amplifier and the offset around zero. */
    data.input_ma = magnitude_ma(calibration_apply(CAL_INPUT_CURRENT,
                                                   sense_current_ma(input_uv, CFG_INPUT_SHUNT_UOHM)));
    data.can_ma   = magnitude_ma(calibration_apply(CAL_CAN_CURRENT, sense_current_ma(can_uv, CFG_CAN_SHUNT_UOHM)));
    data.vbus_mgmt_mv = calibrated_mv(CAL_MGMT_VBUS,
                                      (mgmt_pin_mv * (CFG_VBUS_MGMT_DIV_TOP_OHM + CFG_VBUS_MGMT_DIV_BOTTOM_OHM)) /
                                      CFG_VBUS_MGMT_DIV_BOTTOM_OHM);
  }
  if (adc_ok && vin_ok && (data.input_ma > 0))
  {
    data.input_mw = (uint32_t)(((uint64_t)data.vin_mv * (uint64_t)data.input_ma) / 1000U);
  }
  data.valid = adc_ok && vin_ok;

  health_set(HEALTH_ADC, !adc_ok);
  health_set(HEALTH_PGOOD_LOW, !data.pgood);
  if (vin_ok)
  {
    bool under = data.vin_mv < CFG_VIN_UNDERVOLTAGE_MV;
    bool over = data.vin_mv > CFG_VIN_OVERVOLTAGE_MV;

    if (under || over)
    {
      char text[HEALTH_DETAIL_MAX];

      (void)snprintf(text, sizeof(text), "input %lu.%02lu V, limit %lu.%02lu V",
                     (unsigned long)(data.vin_mv / 1000U), (unsigned long)((data.vin_mv % 1000U) / 10U),
                     (unsigned long)((under ? CFG_VIN_UNDERVOLTAGE_MV : CFG_VIN_OVERVOLTAGE_MV) / 1000U),
                     (unsigned long)(((under ? CFG_VIN_UNDERVOLTAGE_MV : CFG_VIN_OVERVOLTAGE_MV) % 1000U) / 10U));
      health_set_detail(under ? HEALTH_VIN_UNDER : HEALTH_VIN_OVER, text);
    }
    health_set(HEALTH_VIN_UNDER, under);
    health_set(HEALTH_VIN_OVER, over);
  }

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_data = data;
  (void)xSemaphoreGive(s_mutex);
}

/**
 * @brief  Copy the latest measurements.
 * @param  out  Receives the snapshot.
 * @return None
 */
void power_mon_get(power_mon_data_t *out)
{
  if (out != NULL)
  {
    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
    *out = s_data;
    (void)xSemaphoreGive(s_mutex);
  }
}
