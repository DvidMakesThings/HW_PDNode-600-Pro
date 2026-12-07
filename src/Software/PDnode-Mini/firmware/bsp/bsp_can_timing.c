/**
 * @file    bsp_can_timing.c
 * @brief   Calculation of CAN bit timing from a bit rate.
 */

#include "bsp_can_timing.h"

#include <stddef.h>

/**
 * @brief  Bit rate that results from a bit timing.
 * @param  clock_hz  FDCAN clock in Hz.
 * @param  timing    Bit timing.
 * @return Bit rate in bit/s, 0 when the timing is not valid.
 */
uint32_t bsp_can_timing_bitrate(uint32_t clock_hz, const bsp_can_timing_t *timing)
{
  if ((timing == NULL) || (timing->prescaler == 0U))
  {
    return 0U;
  }
  return clock_hz / (timing->prescaler * (1U + timing->seg1 + timing->seg2));
}

/**
 * @brief  Position of the sample point of a bit timing.
 * @param  timing  Bit timing.
 * @return Sample point in 1/1000 of the bit time, 0 when the timing is not
 *         valid.
 */
uint32_t bsp_can_timing_sample_permille(const bsp_can_timing_t *timing)
{
  if (timing == NULL)
  {
    return 0U;
  }
  return ((1U + timing->seg1) * 1000U) / (1U + timing->seg1 + timing->seg2);
}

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
                          const bsp_can_timing_limits_t *limits, bsp_can_timing_t *timing)
{
  uint32_t quanta_min;
  uint32_t quanta_max;

  if ((limits == NULL) || (timing == NULL) || (bitrate == 0U) || (clock_hz == 0U) || (sample_permille >= 1000U) ||
      ((clock_hz % bitrate) != 0U))
  {
    return false;
  }
  quanta_min = 1U + limits->seg1_min + limits->seg2_min;
  quanta_max = 1U + limits->seg1_max + limits->seg2_max;

  for (uint32_t prescaler = 1U; prescaler <= limits->prescaler_max; prescaler++)
  {
    uint32_t per_bit = clock_hz / bitrate;
    uint32_t quanta;
    uint32_t seg1;
    uint32_t seg2;

    if ((per_bit % prescaler) != 0U)
    {
      continue;
    }
    quanta = per_bit / prescaler;
    if (quanta < quanta_min)
    {
      /* A larger prescaler only gives fewer quanta. */
      break;
    }
    if (quanta > quanta_max)
    {
      continue;
    }

    /* Sample point after 1 + seg1 quanta, rounded to the nearest quantum. */
    seg1 = (((quanta * sample_permille) + 500U) / 1000U);
    seg1 = (seg1 > 1U) ? (seg1 - 1U) : 0U;
    if (seg1 < limits->seg1_min)
    {
      seg1 = limits->seg1_min;
    }
    if (seg1 > limits->seg1_max)
    {
      seg1 = limits->seg1_max;
    }
    seg2 = quanta - 1U - seg1;
    if (seg2 > limits->seg2_max)
    {
      seg2 = limits->seg2_max;
      seg1 = quanta - 1U - seg2;
    }
    if (seg2 < limits->seg2_min)
    {
      seg2 = limits->seg2_min;
      seg1 = quanta - 1U - seg2;
    }
    if ((seg1 < limits->seg1_min) || (seg1 > limits->seg1_max))
    {
      continue;
    }
    timing->prescaler = prescaler;
    timing->seg1 = seg1;
    timing->seg2 = seg2;
    return true;
  }
  return false;
}
