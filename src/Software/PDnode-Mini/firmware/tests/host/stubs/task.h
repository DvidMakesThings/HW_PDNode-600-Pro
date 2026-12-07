/**
 * @file    task.h
 * @brief   Stand-in for the FreeRTOS task header in the PC-side tests. The
 *          tests run in one thread without a scheduler: critical sections and
 *          delays have no effect.
 */

#ifndef TASK_H
#define TASK_H

#define taskSCHEDULER_RUNNING 2 /**< Scheduler state "running". */

/** State of the scheduler; always reported as running, so the code paths that take a mutex are executed. */
#define xTaskGetSchedulerState() (taskSCHEDULER_RUNNING)
/** Enter a critical section; no effect in the tests. */
#define taskENTER_CRITICAL() ((void)0)
/** Leave a critical section; no effect in the tests. */
#define taskEXIT_CRITICAL() ((void)0)
/** Delay the calling task; returns at once in the tests. */
#define vTaskDelay(x) ((void)0)

#endif /* TASK_H */
