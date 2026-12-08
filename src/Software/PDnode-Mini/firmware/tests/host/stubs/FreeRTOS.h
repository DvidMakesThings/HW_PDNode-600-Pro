/**
 * @file    FreeRTOS.h
 * @brief   Stand-in for the FreeRTOS kernel header in the PC-side tests. Only
 *          the definitions used by the firmware sources under test are present.
 */

#ifndef FREERTOS_H
#define FREERTOS_H

#include <stdint.h>
#include <stdlib.h>

#define pvPortMalloc malloc
#define vPortFree free

/** Milliseconds to kernel ticks; the tests have no tick, the value is passed through. */
#define pdMS_TO_TICKS(x) (x)
#define pdTRUE 1                  /**< Success value of the kernel functions. */
#define portMAX_DELAY 0xFFFFFFFFu /**< Block time "wait without limit". */

#endif /* FREERTOS_H */
