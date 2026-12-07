/**
 * @file    usb_role.h
 * @brief   USB service: USBX bring-up and role management of the single
 *          USB full-speed controller.
 *
 * The board routes the USB data lines of the MCU through a multiplexer:
 *  - a host attached to the management USB-C port selects the USB-C port; the
 *    MCU then acts as USB device with a CDC ACM console,
 *  - otherwise the lines go to the front USB-A connector, which is powered by
 *    IC6; the MCU then acts as USB host for a memory stick.
 *
 * The role follows the debounced nUSB_MGMT_ATTACHED signal.
 */

#ifndef USB_ROLE_H
#define USB_ROLE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Role of the USB controller. */
typedef enum
{
  USB_ROLE_NONE = 0,  /**< Controller stopped. */
  USB_ROLE_DEVICE,    /**< Device on the management USB-C port. */
  USB_ROLE_HOST       /**< Host on the front USB-A connector. */
} usb_role_t;

/** USB state for status reporting. */
typedef struct
{
  usb_role_t role;           /**< Current role. */
  bool       device_ready;   /**< The USBX device stack was initialised. */
  bool       host_ready;     /**< The USBX host stack was initialised. */
  bool       mgmt_attached;  /**< A host is attached to the management port. */
  bool       console_open;   /**< The CDC ACM interface is configured. */
  bool       stick_mounted;  /**< A memory stick with a FAT volume is mounted. */
  bool       front_fault;    /**< The front USB-A power switch reports a fault. */
} usb_status_t;

/**
 * @brief  Keep the USB interrupt inactive until the stacks exist. Must be
 *         called before the scheduler starts.
 * @param  None
 * @return None
 */
void usb_role_init(void);

/**
 * @brief  Initialise USBX (device: CDC ACM, host: mass storage with FileX).
 *         Called once from the USB task.
 * @param  None
 * @return true when at least the device stack is available.
 */
bool usb_role_start(void);

/**
 * @brief  Follow the attach signal and switch the role. Called every
 *         CFG_USB_POLL_PERIOD_MS from the USB task.
 * @param  None
 * @return None
 */
void usb_role_process(void);

/**
 * @brief  Current role.
 * @param  None
 * @return Role of the controller.
 */
usb_role_t usb_role_current(void);

/**
 * @brief  Read the USB state.
 * @param  out  Receives the state.
 * @return None
 */
void usb_role_get_status(usb_status_t *out);

/**
 * @brief  Read the use of the USBX memory pool.
 * @param  size_bytes      Receives the size of the pool.
 * @param  free_bytes      Receives the free bytes of the pool.
 * @param  min_free_bytes  Receives the smallest number of free bytes since
 *                         start-up.
 * @param  min_free_valid  Receives true when min_free_bytes is available:
 *                         USBX only records it when the generated ux_user.h
 *                         defines UX_ENABLE_MEMORY_STATISTICS.
 * @return true when USBX was initialised.
 */
bool usb_role_pool_stats(uint32_t *size_bytes, uint32_t *free_bytes, uint32_t *min_free_bytes, bool *min_free_valid);

#ifdef __cplusplus
}
#endif

#endif /* USB_ROLE_H */
