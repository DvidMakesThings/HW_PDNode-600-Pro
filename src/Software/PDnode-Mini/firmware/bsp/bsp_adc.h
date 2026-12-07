/**
 * @file    bsp_adc.h
 * @brief   Board support: analog inputs on ADC3.
 *
 * ADC3 is initialised by STM32CubeMX2 (mx_adc3.c: 12 bit, software trigger,
 * single conversion, one channel in the sequence). This module selects the
 * channel, runs the conversions and scales the result to millivolts at the
 * MCU pin.
 */

#ifndef BSP_ADC_H
#define BSP_ADC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Analog inputs of the board. */
typedef enum
{
  BSP_ADC_REF_1V25 = 0,    /**< +1V25_REF, reference of both INA190A1 outputs. */
  BSP_ADC_INPUT_CURRENT,   /**< INA190A1 output, supply input current. */
  BSP_ADC_VBUS_MGMT,       /**< Divided VBUS of the management USB-C port. */
  BSP_ADC_PDB,             /**< Output of the analog multiplexer (PD VBUS, VIN). */
  BSP_ADC_CAN_CURRENT,     /**< INA190A1 output, CAN connector supply current. */
  BSP_ADC_INPUT_COUNT      /**< Number of analog inputs. */
} bsp_adc_input_t;

/**
 * @brief  Create the ADC mutex and put the two analog pins that the generated
 *         code leaves untouched (PE8, PE9) into analog mode. Must be called
 *         before the scheduler starts.
 * @param  None
 * @return None
 */
void bsp_adc_init(void);

/**
 * @brief  Measure one analog input.
 *
 * CFG_ADC_OVERSAMPLE conversions are averaged. The function blocks for the
 * duration of the conversions (well below one millisecond per conversion).
 *
 * @param  input  Analog input to measure.
 * @param  mv     Receives the voltage at the MCU pin in millivolts.
 * @return true on success.
 */
bool bsp_adc_read_mv(bsp_adc_input_t input, uint32_t *mv);

#ifdef __cplusplus
}
#endif

#endif /* BSP_ADC_H */
