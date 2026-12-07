/**
 * @file    bsp_heartbeat.h
 * @brief   Board support: heartbeat LED on TIM2 channel 4 (PA8).
 *
 * TIM2 and its channel 4 (PWM mode 1, active high) are initialised by
 * STM32CubeMX2 (mx_tim2.c). See CFG_HEARTBEAT_PWM_HZ in CONFIG.h for the two
 * ways the LED can be driven.
 */

#ifndef BSP_HEARTBEAT_H
#define BSP_HEARTBEAT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Start TIM2 and its channel 4 with the LED switched off.
 * @param  None
 * @return true when the timer was started.
 */
bool bsp_heartbeat_init(void);

/**
 * @brief  Set the LED brightness.
 *
 * With CFG_HEARTBEAT_PWM_HZ = 0 the LED is either off (below 500) or fully on.
 *
 * @param  permille  Brightness 0 (off) .. 1000 (fully on).
 * @return None
 */
void bsp_heartbeat_set(uint32_t permille);

#ifdef __cplusplus
}
#endif

#endif /* BSP_HEARTBEAT_H */
