/**
 * @file    usb_cdc.h
 * @brief   Minimal USB CDC-ACM (virtual COM port) device on the HAL2 PCD driver.
 */
#ifndef USB_CDC_H
#define USB_CDC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool   cdc_init(void);
bool   cdc_is_configured(void);
bool   cdc_is_open(void);            /* configured and terminal asserted DTR */
size_t cdc_write(const void *data, size_t len);
void   cdc_write_str(const char *s);
int    cdc_getc(void);               /* -1 when nothing received */
bool   cdc_crs_synced(void);

#endif /* USB_CDC_H */
