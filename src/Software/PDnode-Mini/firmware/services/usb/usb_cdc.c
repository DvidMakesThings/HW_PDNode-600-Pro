/**
 * @file    usb_cdc.c
 * @brief   USB service: byte transport over the CDC ACM interface.
 *
 * The generated activation callbacks (mx_usbx_device_cdc_acm.c) do not keep
 * the class instance, so it is looked up in the interface list of the USBX
 * device stack whenever it is needed.
 */

#include "usb_cdc.h"

#include "CONFIG.h"
#include "usb_role.h"

#include "ux_api.h"
#include "ux_device_class_cdc_acm.h"

/** Instance the write time-out was last applied to. */
static UX_SLAVE_CLASS_CDC_ACM *s_configured_instance;

/**
 * @brief  Find the CDC ACM class instance of the configured device.
 * @param  None
 * @return Instance, or NULL when the interface is not configured.
 */
static UX_SLAVE_CLASS_CDC_ACM *cdc_instance(void)
{
  UX_SLAVE_DEVICE *device;
  UX_SLAVE_INTERFACE *interface_ptr;

  if ((usb_role_current() != USB_ROLE_DEVICE) || (_ux_system_slave == UX_NULL))
  {
    return NULL;
  }
  device = &_ux_system_slave->ux_system_slave_device;
  if (device->ux_slave_device_state != UX_DEVICE_CONFIGURED)
  {
    return NULL;
  }
  for (interface_ptr = device->ux_slave_device_first_interface; interface_ptr != UX_NULL;
       interface_ptr = interface_ptr->ux_slave_interface_next_interface)
  {
    UX_SLAVE_CLASS *class_ptr = interface_ptr->ux_slave_interface_class;

    if ((class_ptr != UX_NULL) && (class_ptr->ux_slave_class_entry_function == ux_device_class_cdc_acm_entry) &&
        (interface_ptr->ux_slave_interface_class_instance != UX_NULL))
    {
      return (UX_SLAVE_CLASS_CDC_ACM *)interface_ptr->ux_slave_interface_class_instance;
    }
  }
  return NULL;
}

/**
 * @brief  Tell whether the CDC ACM interface is configured by a host.
 * @param  None
 * @return true when data can be exchanged.
 */
bool usb_cdc_connected(void)
{
  return cdc_instance() != NULL;
}

/**
 * @brief  Wait for data from the host.
 * @param  data  Receives the data.
 * @param  max   Size of the buffer; at least 64 bytes.
 * @return Number of bytes received, 0 when the interface is not connected or
 *         was disconnected while waiting.
 */
size_t usb_cdc_read(uint8_t *data, size_t max)
{
  UX_SLAVE_CLASS_CDC_ACM *cdc = cdc_instance();
  ULONG actual = 0U;

  if ((cdc == NULL) || (data == NULL) || (max == 0U))
  {
    return 0U;
  }
  /* Returns with the next packet from the host, or with an error when the
     device is disconnected. */
  if (ux_device_class_cdc_acm_read(cdc, data, (ULONG)max, &actual) != UX_SUCCESS)
  {
    return 0U;
  }
  return (size_t)actual;
}

/**
 * @brief  Send data to the host. Waits at most CFG_USB_CDC_WRITE_TIMEOUT_MS
 *         for the host to take the data.
 * @param  data  Data to send.
 * @param  len   Number of bytes.
 * @return true when all bytes were sent.
 */
bool usb_cdc_write(const uint8_t *data, size_t len)
{
  UX_SLAVE_CLASS_CDC_ACM *cdc = cdc_instance();
  ULONG actual = 0U;

  if ((cdc == NULL) || (data == NULL))
  {
    return false;
  }
  if (cdc != s_configured_instance)
  {
    (void)ux_device_class_cdc_acm_ioctl(cdc, UX_SLAVE_CLASS_CDC_ACM_IOCTL_SET_WRITE_TIMEOUT,
                                        (VOID *)(ALIGN_TYPE)UX_MS_TO_TICK_NON_ZERO(CFG_USB_CDC_WRITE_TIMEOUT_MS));
    s_configured_instance = cdc;
  }
  if (len == 0U)
  {
    return true;
  }
  return (ux_device_class_cdc_acm_write(cdc, (UCHAR *)(uintptr_t)data, (ULONG)len, &actual) == UX_SUCCESS) &&
         (actual == (ULONG)len);
}
