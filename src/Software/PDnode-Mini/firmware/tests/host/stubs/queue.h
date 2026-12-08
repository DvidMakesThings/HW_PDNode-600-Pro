/**
 * @file    queue.h
 * @brief   Queue API implemented by the measurement service host test.
 */
#ifndef TEST_QUEUE_H
#define TEST_QUEUE_H
#include <stddef.h>
#include <stdint.h>
typedef void *QueueHandle_t;
/**
 * @brief  Create the simulated queue.
 * @param  count  Capacity.
 * @param  bytes  Item size.
 * @return Queue handle.
 */
QueueHandle_t xQueueCreate(unsigned count, unsigned bytes);
/**
 * @brief  Queue one copied item.
 * @param  queue    Queue handle.
 * @param  item     Source item.
 * @param  timeout  Wait time.
 * @return Success flag.
 */
int xQueueSend(QueueHandle_t queue, const void *item, uint32_t timeout);
/**
 * @brief  Receive one item.
 * @param  queue    Queue handle.
 * @param  item     Destination.
 * @param  timeout  Wait time.
 * @return Success flag.
 */
int xQueueReceive(QueueHandle_t queue, void *item, uint32_t timeout);
/**
 * @brief  Delete the queue.
 * @param  queue  Queue handle.
 * @return None
 */
void vQueueDelete(QueueHandle_t queue);
#endif
