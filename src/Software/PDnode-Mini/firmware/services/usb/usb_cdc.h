/**
 * @file    usb_cdc.h
 * @brief   USB service: byte transport over the CDC ACM interface of the
 *          management port. Used by the command line interface.
 */

#ifndef USB_CDC_H
#define USB_CDC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Tell whether the CDC ACM interface is configured by a host.
 * @param  None
 * @return true when data can be exchanged.
 */
bool usb_cdc_connected(void);

/**
 * @brief  Wait for data from the host.
 * @param  data  Receives the data.
 * @param  max   Size of the buffer; at least 64 bytes.
 * @return Number of bytes received, 0 when the interface is not connected or
 *         was disconnected while waiting.
 */
size_t usb_cdc_read(uint8_t *data, size_t max);

/**
 * @brief  Send data to the host. Waits at most CFG_USB_CDC_WRITE_TIMEOUT_MS
 *         for the host to take the data.
 * @param  data  Data to send.
 * @param  len   Number of bytes.
 * @return true when all bytes were sent.
 */
bool usb_cdc_write(const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* USB_CDC_H */
