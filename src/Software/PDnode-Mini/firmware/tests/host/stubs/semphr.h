/**
 * @file    semphr.h
 * @brief   Stand-in for the FreeRTOS semaphore header in the PC-side tests.
 *          The tests run in one thread, so a mutex is always free: taking and
 *          giving it succeed without any effect.
 */

#ifndef SEMPHR_H
#define SEMPHR_H

/** Storage of a statically allocated mutex. */
typedef int StaticSemaphore_t;
/** Handle of a mutex. */
typedef int *SemaphoreHandle_t;

#define portMAX_DELAY 0xFFFFFFFFu /**< Block time "wait without limit". */
#define pdTRUE 1                  /**< Success value of the kernel functions. */

/** Create a mutex in the given storage; the handle is the address of the storage. */
#define xSemaphoreCreateMutexStatic(p) (p)
/** Take a mutex; always succeeds. */
#define xSemaphoreTake(m, t) (pdTRUE)
/** Give a mutex back; always succeeds. */
#define xSemaphoreGive(m) (pdTRUE)

#endif /* SEMPHR_H */
