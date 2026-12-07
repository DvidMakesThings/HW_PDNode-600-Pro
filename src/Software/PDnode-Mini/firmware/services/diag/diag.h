/**
 * @file    diag.h
 * @brief   Register diagnostics: read-out of the registers of the USB-PD
 *          controllers, the PAC1720 and the Ethernet PHY, shared by the web
 *          interface and the command line.
 *
 * Device names: "pd1".."pd<n>" (MPQ4242 of a port), "pac" (PAC1720), "phy"
 * (KSZ8081). Registers that the device clears when they are read are taken
 * from the last regular poll (pd_ports_read_reg(), usba_ports_read_reg()),
 * so that a read-out does not hide an event from the firmware.
 */

#ifndef DIAG_H
#define DIAG_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Kind of a device with readable registers. */
typedef enum
{
  DIAG_KIND_PD = 0,  /**< MPQ4242 of a USB-PD port. */
  DIAG_KIND_PAC,     /**< PAC1720 of the rear USB-A ports. */
  DIAG_KIND_PHY      /**< Ethernet PHY. */
} diag_kind_t;

/** A device selected for a register read-out. */
typedef struct
{
  uint8_t kind;  /**< ::diag_kind_t. */
  uint8_t port;  /**< Port number for ::DIAG_KIND_PD, otherwise 0. */
} diag_device_t;

/**
 * @brief  Find a device by name.
 * @param  name    "pd1".."pd<n>", "pac" or "phy".
 * @param  device  Receives the device.
 * @return true when the name is known.
 */
bool diag_device_parse(const char *name, diag_device_t *device);

/**
 * @brief  Number of registers in the read-out of a device.
 * @param  device  Device.
 * @return Register count.
 */
uint8_t diag_register_count(const diag_device_t *device);

/**
 * @brief  Address of a register in the read-out of a device.
 * @param  device    Device.
 * @param  position  Position 0..diag_register_count()-1.
 * @return Register address.
 */
uint8_t diag_register_address(const diag_device_t *device, uint8_t position);

/**
 * @brief  Read one register of a device.
 * @param  device   Device.
 * @param  address  Register address.
 * @param  value    Receives the register content (8 bit, PHY: 16 bit).
 * @return true on success.
 */
bool diag_register_read(const diag_device_t *device, uint8_t address, uint16_t *value);

#ifdef __cplusplus
}
#endif

#endif /* DIAG_H */
