/**
 * @file    bsp_can_timing.h
 * @brief   Calculation of CAN bit timing from a bit rate. No hardware access,
 *          so the code can be tested on a PC.
 *
 * A CAN bit consists of 1 synchronisation quantum, bit segment 1 and bit
 * segment 2; the sample point lies between the two segments. One time quantum
 * lasts prescaler / clock.
 */

#ifndef BSP_CAN_TIMING_H
#define BSP_CAN_TIMING_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Bit timing in the form the FDCAN peripheral takes. */
typedef struct
{
  uint32_t prescaler;  /**< Divider of the FDCAN clock for one time quantum. */
  uint32_t seg1;       /**< Time quanta of bit segment 1. */
  uint32_t seg2;       /**< Time quanta of bit segment 2. */
} bsp_can_timing_t;

/** Value ranges of the peripheral for one bit timing. */
typedef struct
{
  uint32_t prescaler_max;  /**< Largest prescaler; the smallest is 1. */
  uint32_t seg1_min;       /**< Smallest bit segment 1. */
  uint32_t seg1_max;       /**< Largest bit segment 1. */
  uint32_t seg2_min;       /**< Smallest bit segment 2. */
  uint32_t seg2_max;       /**< Largest bit segment 2. */
} bsp_can_timing_limits_t;

/**
 * @brief  Bit rate that results from a bit timing.
 * @param  clock_hz  FDCAN clock in Hz.
 * @param  timing    Bit timing.
 * @return Bit rate in bit/s, 0 when the timing is not valid.
 */
uint32_t bsp_can_timing_bitrate(uint32_t clock_hz, const bsp_can_timing_t *timing);

/**
 * @brief  Position of the sample point of a bit timing.
 * @param  timing  Bit timing.
 * @return Sample point in 1/1000 of the bit time, 0 when the timing is not
 *         valid.
 */
uint32_t bsp_can_timing_sample_permille(const bsp_can_timing_t *timing);

/**
 * @brief  Find the bit timing for a bit rate.
 *
 * Only timings that produce the bit rate exactly are considered. Among them
 * the one with the most time quanta per bit is taken (smallest prescaler),
 * and its segments are chosen so that the sample point is as close as
 * possible to the requested position.
 *
 * @param  clock_hz         FDCAN clock in Hz.
 * @param  bitrate          Requested bit rate in bit/s.
 * @param  sample_permille  Requested sample point in 1/1000 of the bit time.
 * @param  limits           Value ranges of the peripheral.
 * @param  timing           Receives the bit timing.
 * @return true when a timing exists.
 */
bool bsp_can_timing_solve(uint32_t clock_hz, uint32_t bitrate, uint32_t sample_permille,
                          const bsp_can_timing_limits_t *limits, bsp_can_timing_t *timing);

#ifdef __cplusplus
}
#endif

#endif /* BSP_CAN_TIMING_H */
