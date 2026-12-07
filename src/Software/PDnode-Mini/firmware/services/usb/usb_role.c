/**
 * @file    usb_role.c
 * @brief   USB service: USBX bring-up and role management.
 *
 * What STM32CubeMX2 generates and what is done here
 * -------------------------------------------------
 *  - mx_usb_drd_fs.c initialises the controller once as device (PCD) and once
 *    as host (HCD). Its interrupt handler calls the PCD and the HCD handler
 *    on every interrupt. Only one of them may act on the controller, so the
 *    interrupt entry of the handle that is not in use is replaced by an empty
 *    function.
 *  - mx_usbx_device.c / mx_usbx_host.c create the USBX stacks and register
 *    the CDC ACM and storage classes. They are used unchanged.
 *  - Binding the stacks to the controller (DCD / HCD registration), starting
 *    the controller and the memory pool are left to the application.
 *  - The generated device initialisation assigns a packet buffer to endpoint
 *    0 IN only. The buffers of endpoint 0 OUT and of the CDC endpoints are
 *    assigned here (addresses in CONFIG.h).
 */

#include "usb_role.h"

#include <stddef.h>

#include "CONFIG.h"
#include "bsp_gpio.h"
#include "health.h"
#include "syslog.h"
#include "usb_cdc.h"
#include "usb_msc.h"

#include "mx_hal_def.h"
#include "mx_usb_drd_fs.h"
#include "mx_filex_app.h"
#include "mx_usbx_device.h"
#include "mx_usbx_host.h"
#include "ux_api.h"
#include "ux_stm32_device_descriptors_config.h"
#include "ux_dcd_stm32.h"
#include "ux_hcd_stm32.h"

#if !defined(USE_HAL_HCD_USER_DATA) || (USE_HAL_HCD_USER_DATA != 1)
#warning "USB host (front USB-A) is disabled: the USBX host controller driver needs USE_HAL_HCD_USER_DATA = 1 in the HAL configuration"
#define USB_HOST_SUPPORTED 0
#else
#define USB_HOST_SUPPORTED 1
#endif

#if USB_HOST_SUPPORTED
/** Name under which the host controller is registered with USBX. */
static UCHAR s_hcd_name[] = "pdnm_usb_drd_fs";
#endif
/** USBX memory pool. */
static uint8_t s_pool[CFG_USBX_POOL_BYTES] __attribute__((aligned(8)));
/** Stack states. */
static bool s_device_ready;
static bool s_host_ready;
/** true once ux_system_initialize() succeeded. */
static bool s_pool_ready;
/** true once the device controller driver was bound to the device stack. */
static bool s_dcd_bound;
/** Current role. */
static volatile usb_role_t s_role;
/** Debounce of the attach input. */
static bool s_attached_last;
static uint32_t s_attached_stable_ms;
static bool s_attached;

/**
 * @brief  Interrupt entry of the device handle while the device role is off.
 * @param  hpcd  Not used.
 * @return None
 */
static void pcd_irq_idle(hal_pcd_handle_t *hpcd)
{
  (void)hpcd;
}

/**
 * @brief  Interrupt entry of the host handle while the host role is off.
 * @param  hhcd  Not used.
 * @return None
 */
static void hcd_irq_idle(hal_hcd_handle_t *hhcd)
{
  (void)hhcd;
}

/**
 * @brief  Start the device role on the management port.
 * @param  None
 * @return true on success.
 */
static bool device_enter(void)
{
  /* Re-initialises the controller in device mode and enables its interrupt. */
  hal_pcd_handle_t *hpcd = mx_usb_drd_fs_device_init();

  if (hpcd == NULL)
  {
    return false;
  }
  /* The generated code assigns a packet buffer to endpoint 0 IN only. The
     other endpoints would stay at address 0, on top of the buffer table. */
  if ((HAL_PCD_PMAConfig(hpcd, 0x00U, HAL_PCD_SNG_BUF, CFG_USB_PMA_EP0_OUT) != HAL_OK) ||
      (HAL_PCD_PMAConfig(hpcd, USBD_CDC_ACM_EPOUT_ADDR, HAL_PCD_SNG_BUF, CFG_USB_PMA_CDC_OUT) != HAL_OK) ||
      (HAL_PCD_PMAConfig(hpcd, USBD_CDC_ACM_EPIN_ADDR, HAL_PCD_SNG_BUF, CFG_USB_PMA_CDC_IN) != HAL_OK) ||
      (HAL_PCD_PMAConfig(hpcd, USBD_CDC_ACM_EPNTF_ADDR, HAL_PCD_SNG_BUF, CFG_USB_PMA_CDC_NTF) != HAL_OK))
  {
    return false;
  }
  if (!s_dcd_bound)
  {
    if (ux_dcd_stm32_initialize(0U, (ULONG)hpcd) != UX_SUCCESS)
    {
      return false;
    }
    s_dcd_bound = true;
  }
  return HAL_PCD_Start(hpcd) == HAL_OK;
}

/**
 * @brief  Stop the device role.
 * @param  None
 * @return None
 */
static void device_leave(void)
{
  hal_pcd_handle_t *hpcd = mx_usb_drd_fs_device_gethandle();

  (void)HAL_PCD_Stop(hpcd);
  /* Ends the class instances; a blocked console read returns. */
  (void)ux_device_stack_disconnect();
  mx_usb_drd_fs_device_deinit();
  hpcd->p_irq_handler = pcd_irq_idle;
}

#if USB_HOST_SUPPORTED
/**
 * @brief  Start the host role on the front connector.
 * @param  None
 * @return true on success.
 */
static bool host_enter(void)
{
  /* Re-initialises the controller in host mode and enables its interrupt. */
  hal_hcd_handle_t *hhcd = mx_usb_drd_fs_host_init();

  if (hhcd == NULL)
  {
    return false;
  }
  if (ux_host_stack_hcd_register(s_hcd_name, _ux_hcd_stm32_initialize, 0U, (ULONG)hhcd) != UX_SUCCESS)
  {
    return false;
  }
  return HAL_HCD_Start(hhcd) == HAL_OK;
}

/**
 * @brief  Stop the host role.
 * @param  None
 * @return None
 */
static void host_leave(void)
{
  hal_hcd_handle_t *hhcd = mx_usb_drd_fs_host_gethandle();

  /* Removes the devices of this controller, which unmounts a memory stick. */
  (void)ux_host_stack_hcd_unregister(s_hcd_name, 0U, (ULONG)hhcd);
  (void)HAL_HCD_Stop(hhcd);
  mx_usb_drd_fs_host_deinit();
  hhcd->p_irq_handler = hcd_irq_idle;
}
#endif /* USB_HOST_SUPPORTED */

/**
 * @brief  Change the role.
 * @param  role  New role.
 * @return None
 */
static void set_role(usb_role_t role)
{
  static usb_role_t requested = USB_ROLE_NONE;
  bool ok = true;

  /* A role is entered once per request; a failed attempt is not repeated
     until the attach input changes. */
  if (role == requested)
  {
    return;
  }
  requested = role;

  if (s_role == USB_ROLE_DEVICE)
  {
    device_leave();
  }
#if USB_HOST_SUPPORTED
  if (s_role == USB_ROLE_HOST)
  {
    host_leave();
  }
#endif
  s_role = USB_ROLE_NONE;

  if ((role == USB_ROLE_DEVICE) && s_device_ready)
  {
    ok = device_enter();
    s_role = ok ? USB_ROLE_DEVICE : USB_ROLE_NONE;
  }
#if USB_HOST_SUPPORTED
  if ((role == USB_ROLE_HOST) && s_host_ready)
  {
    ok = host_enter();
    s_role = ok ? USB_ROLE_HOST : USB_ROLE_NONE;
  }
#endif
  if (!ok)
  {
    health_set(HEALTH_USB_STACK, true);
    syslog_write(SYSLOG_ERROR, "USB: role change failed");
  }
  else
  {
    syslog_write(SYSLOG_INFO, "USB: %s", (s_role == USB_ROLE_DEVICE) ? "device on management port"
                                         : (s_role == USB_ROLE_HOST) ? "host on front port" : "stopped");
  }
}

/**
 * @brief  Keep the USB interrupt inactive until the stacks exist. Must be
 *         called before the scheduler starts.
 * @param  None
 * @return None
 */
void usb_role_init(void)
{
  /* Both handles were initialised by the generated start-up code. Nothing
     may react to the controller before a role is selected. */
  HAL_CORTEX_NVIC_DisableIRQ(USB_DRD_FS_IRQn);
  mx_usb_drd_fs_device_gethandle()->p_irq_handler = pcd_irq_idle;
  mx_usb_drd_fs_host_gethandle()->p_irq_handler = hcd_irq_idle;
}

/**
 * @brief  Initialise USBX (device: CDC ACM, host: mass storage with FileX).
 *         Called once from the USB task.
 * @param  None
 * @return true when at least the device stack is available.
 */
bool usb_role_start(void)
{
  if (ux_system_initialize(s_pool, sizeof(s_pool), UX_NULL, 0U) != UX_SUCCESS)
  {
    health_set(HEALTH_USB_STACK, true);
    syslog_write(SYSLOG_ERROR, "USB: USBX initialisation failed");
    return false;
  }
  s_pool_ready = true;

  s_device_ready = (app_usbx_device_init() == UX_SUCCESS);
  if (!s_device_ready)
  {
    syslog_write(SYSLOG_ERROR, "USB: device stack failed (memory pool too small?)");
  }

#if USB_HOST_SUPPORTED
  s_host_ready = (app_filex_init() == FX_SUCCESS) && (app_usbx_host_init() == UX_SUCCESS);
  if (!s_host_ready)
  {
    syslog_write(SYSLOG_ERROR, "USB: host stack failed (memory pool too small?)");
  }
#else
  syslog_write(SYSLOG_WARNING, "USB: host unavailable, HAL HCD user data is disabled");
#endif

  health_set(HEALTH_USB_STACK, !s_device_ready || (USB_HOST_SUPPORTED && !s_host_ready));

  /* Start from the present state of the attach input. */
  s_attached = bsp_gpio_get(BSP_SIG_USB_MGMT_ATTACHED);
  s_attached_last = s_attached;
  set_role(s_attached ? USB_ROLE_DEVICE : USB_ROLE_HOST);
  return s_device_ready;
}

/**
 * @brief  Follow the attach signal and switch the role. Called every
 *         CFG_USB_POLL_PERIOD_MS from the USB task.
 * @param  None
 * @return None
 */
void usb_role_process(void)
{
  bool attached = bsp_gpio_get(BSP_SIG_USB_MGMT_ATTACHED);

  if (attached != s_attached_last)
  {
    s_attached_last = attached;
    s_attached_stable_ms = 0U;
  }
  else if (s_attached_stable_ms < CFG_USB_ROLE_DEBOUNCE_MS)
  {
    s_attached_stable_ms += CFG_USB_POLL_PERIOD_MS;
  }
  else
  {
    s_attached = attached;
  }

  set_role(s_attached ? USB_ROLE_DEVICE : USB_ROLE_HOST);
  health_set(HEALTH_USB_HOST_FAULT, bsp_gpio_get(BSP_SIG_FAULT_HOST));
}

/**
 * @brief  Current role.
 * @param  None
 * @return Role of the controller.
 */
usb_role_t usb_role_current(void)
{
  return s_role;
}

/**
 * @brief  Read the USB state.
 * @param  out  Receives the state.
 * @return None
 */
void usb_role_get_status(usb_status_t *out)
{
  if (out == NULL)
  {
    return;
  }
  out->role = s_role;
  out->device_ready = s_device_ready;
  out->host_ready = s_host_ready;
  out->mgmt_attached = bsp_gpio_get(BSP_SIG_USB_MGMT_ATTACHED);
  out->console_open = usb_cdc_connected();
  out->stick_mounted = usb_msc_mounted();
  out->front_fault = bsp_gpio_get(BSP_SIG_FAULT_HOST);
}

/**
 * @brief  Read the use of the USBX memory pool.
 * @param  size_bytes      Receives the size of the pool.
 * @param  free_bytes      Receives the free bytes of the pool.
 * @param  min_free_bytes  Receives the smallest number of free bytes since
 *                         start-up.
 * @param  min_free_valid  Receives true when min_free_bytes is available:
 *                         USBX only records it when it is built with
 *                         UX_ENABLE_MEMORY_STATISTICS.
 * @return true when USBX was initialised.
 */
bool usb_role_pool_stats(uint32_t *size_bytes, uint32_t *free_bytes, uint32_t *min_free_bytes, bool *min_free_valid)
{
  const UX_MEMORY_BYTE_POOL *pool;

  if ((size_bytes == NULL) || (free_bytes == NULL) || (min_free_bytes == NULL) || (min_free_valid == NULL) ||
      !s_pool_ready ||
      (_ux_system == UX_NULL))
  {
    return false;
  }
  pool = _ux_system->ux_system_memory_byte_pool[UX_MEMORY_BYTE_POOL_REGULAR];
  *free_bytes = (uint32_t)pool->ux_byte_pool_available;
  *size_bytes = (uint32_t)pool->ux_byte_pool_size;
#ifdef UX_ENABLE_MEMORY_STATISTICS
  *min_free_bytes = (uint32_t)pool->ux_byte_pool_min_free;
  *min_free_valid = true;
#else
  *min_free_bytes = 0U;
  *min_free_valid = false;
#endif
  return true;
}
