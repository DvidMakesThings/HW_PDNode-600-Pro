/**
 * @file    diag.c
 * @brief   Register diagnostics of the USB-PD controllers, the PAC1720 and
 *          the Ethernet PHY.
 */

#include "diag.h"

#include <stddef.h>
#include <string.h>

#include "CONFIG.h"
#include "mpq4242.h"
#include "mx_phy1.h"
#include "pac1720.h"
#include "pd_ports.h"
#include "usba_ports.h"

/** Registers of the MPQ4242: 00h..MPQ4242_REG_LAST. */
#define PD_REGISTER_COUNT   ((uint8_t)(MPQ4242_REG_LAST + 1U))
/** Registers of the PHY: 0..31 (IEEE 802.3 clause 22). */
#define PHY_REGISTER_COUNT  32U
/** Registers of the PAC1720: 00h..05h, 0Ah..20h, FDh..FFh. */
#define PAC_BLOCK1_COUNT    6U
#define PAC_BLOCK2_FIRST    0x0AU
#define PAC_BLOCK2_COUNT    23U
#define PAC_BLOCK3_FIRST    0xFDU
#define PAC_BLOCK3_COUNT    3U

/**
 * @brief  Find a device by name.
 * @param  name    "pd1".."pd<n>", "pac" or "phy".
 * @param  device  Receives the device.
 * @return true when the name is known.
 */
bool diag_device_parse(const char *name, diag_device_t *device)
{
  if ((name == NULL) || (device == NULL))
  {
    return false;
  }
  device->port = 0U;
  if (strcmp(name, "pac") == 0)
  {
    device->kind = (uint8_t)DIAG_KIND_PAC;
    return true;
  }
  if (strcmp(name, "phy") == 0)
  {
    device->kind = (uint8_t)DIAG_KIND_PHY;
    return true;
  }
  if ((strncmp(name, "pd", 2U) == 0) && (name[2] >= '1') && (name[2] <= '9') && (name[3] == '\0'))
  {
    device->kind = (uint8_t)DIAG_KIND_PD;
    device->port = (uint8_t)(name[2] - '0');
    return device->port <= pd_ports_count();
  }
  return false;
}

/**
 * @brief  Number of registers in the read-out of a device.
 * @param  device  Device.
 * @return Register count.
 */
uint8_t diag_register_count(const diag_device_t *device)
{
  if (device == NULL)
  {
    return 0U;
  }
  switch ((diag_kind_t)device->kind)
  {
    case DIAG_KIND_PD:  return PD_REGISTER_COUNT;
    case DIAG_KIND_PAC: return (uint8_t)(PAC_BLOCK1_COUNT + PAC_BLOCK2_COUNT + PAC_BLOCK3_COUNT);
    case DIAG_KIND_PHY: return PHY_REGISTER_COUNT;
    default:            return 0U;
  }
}

/**
 * @brief  Address of a register in the read-out of a device.
 * @param  device    Device.
 * @param  position  Position 0..diag_register_count()-1.
 * @return Register address.
 */
uint8_t diag_register_address(const diag_device_t *device, uint8_t position)
{
  if ((device == NULL) || (device->kind != (uint8_t)DIAG_KIND_PAC) || (position < PAC_BLOCK1_COUNT))
  {
    return position;
  }
  if (position < (PAC_BLOCK1_COUNT + PAC_BLOCK2_COUNT))
  {
    return (uint8_t)(PAC_BLOCK2_FIRST + (position - PAC_BLOCK1_COUNT));
  }
  return (uint8_t)(PAC_BLOCK3_FIRST + (position - PAC_BLOCK1_COUNT - PAC_BLOCK2_COUNT));
}

/**
 * @brief  Read one register of a device.
 * @param  device   Device.
 * @param  address  Register address.
 * @param  value    Receives the register content (8 bit, PHY: 16 bit).
 * @return true on success.
 */
bool diag_register_read(const diag_device_t *device, uint8_t address, uint16_t *value)
{
  uint8_t byte = 0U;
  bool ok;

  if ((device == NULL) || (value == NULL))
  {
    return false;
  }
  switch ((diag_kind_t)device->kind)
  {
    case DIAG_KIND_PD:
      ok = pd_ports_read_reg(device->port, address, &byte);
      *value = byte;
      break;
    case DIAG_KIND_PAC:
      ok = usba_ports_read_reg(address, &byte);
      *value = byte;
      break;
    case DIAG_KIND_PHY:
      ok = mx_phy1_read_reg(address, value);
      break;
    default:
      ok = false;
      break;
  }
  return ok;
}
