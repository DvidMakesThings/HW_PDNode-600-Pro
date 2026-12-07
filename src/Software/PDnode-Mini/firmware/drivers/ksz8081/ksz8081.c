/**
 * @file    ksz8081.c
 * @brief   Driver for the Microchip KSZ8081RNA 10/100 Ethernet PHY (RMII).
 */

#include "ksz8081.h"

#include <stddef.h>

/** Operation mode indication in PHY Control 1, bits 2:0. */
#define MODE_10_HALF    1U
#define MODE_100_HALF   2U
#define MODE_10_FULL    5U
#define MODE_100_FULL   6U

/**
 * @brief  Check that a driver instance can be used.
 * @param  phy  Driver instance.
 * @return true when the instance and its callbacks are set.
 */
static bool instance_valid(const ksz8081_t *phy)
{
  return (phy != NULL) && (phy->read != NULL) && (phy->write != NULL);
}

/**
 * @brief  Check the identity of the PHY and start auto-negotiation.
 *
 * The PHY is expected to be out of hardware reset. Its strap configuration
 * (RMII reference clock, PHY address) is left as it is.
 *
 * @param  phy  Driver instance.
 * @return ::KSZ8081_OK, ::KSZ8081_ERR_BUS, ::KSZ8081_ERR_ID or ::KSZ8081_ERR_PARAM.
 */
ksz8081_status_t ksz8081_init(const ksz8081_t *phy)
{
  uint16_t id1 = 0U;
  uint16_t id2 = 0U;
  uint16_t bmcr = 0U;

  if (!instance_valid(phy))
  {
    return KSZ8081_ERR_PARAM;
  }
  if (!phy->read(phy->context, phy->phy_addr, KSZ8081_REG_PHYID1, &id1) ||
      !phy->read(phy->context, phy->phy_addr, KSZ8081_REG_PHYID2, &id2))
  {
    return KSZ8081_ERR_BUS;
  }
  if ((id1 != phy->id1) || ((id2 & phy->id2_mask) != (phy->id2 & phy->id2_mask)))
  {
    return KSZ8081_ERR_ID;
  }

  /* Normal operation with auto-negotiation; a fresh negotiation is requested
     so that the link state is defined after an MCU-only reset as well. */
  if (!phy->read(phy->context, phy->phy_addr, KSZ8081_REG_BMCR, &bmcr))
  {
    return KSZ8081_ERR_BUS;
  }
  bmcr &= (uint16_t)~KSZ8081_BMCR_POWER_DOWN;
  bmcr |= (uint16_t)(KSZ8081_BMCR_AUTONEG_ENABLE | KSZ8081_BMCR_AUTONEG_RESTART);
  if (!phy->write(phy->context, phy->phy_addr, KSZ8081_REG_BMCR, bmcr))
  {
    return KSZ8081_ERR_BUS;
  }
  return KSZ8081_OK;
}

/**
 * @brief  Read the link state, speed and duplex mode.
 * @param  phy   Driver instance.
 * @param  link  Receives the link state. Reports "link down" on a bus error.
 * @return ::KSZ8081_OK, ::KSZ8081_ERR_BUS or ::KSZ8081_ERR_PARAM.
 */
ksz8081_status_t ksz8081_get_link(const ksz8081_t *phy, ksz8081_link_t *link)
{
  uint16_t bmsr = 0U;
  uint16_t ctrl1 = 0U;

  if (link == NULL)
  {
    return KSZ8081_ERR_PARAM;
  }
  link->link_up = false;
  link->full_duplex = false;
  link->speed = KSZ8081_SPEED_NONE;

  if (!instance_valid(phy))
  {
    return KSZ8081_ERR_PARAM;
  }

  /* The link bit latches a link failure until it is read; the second read
     returns the current state (IEEE 802.3 clause 22.2.4.2.13). */
  if (!phy->read(phy->context, phy->phy_addr, KSZ8081_REG_BMSR, &bmsr) ||
      !phy->read(phy->context, phy->phy_addr, KSZ8081_REG_BMSR, &bmsr))
  {
    return KSZ8081_ERR_BUS;
  }
  if ((bmsr & KSZ8081_BMSR_LINK_UP) == 0U)
  {
    return KSZ8081_OK;
  }
  if (!phy->read(phy->context, phy->phy_addr, KSZ8081_REG_PHYCTRL1, &ctrl1))
  {
    return KSZ8081_ERR_BUS;
  }

  switch (ctrl1 & KSZ8081_PHYCTRL1_MODE_MASK)
  {
    case MODE_10_HALF:
      link->speed = KSZ8081_SPEED_10;
      link->link_up = true;
      break;
    case MODE_100_HALF:
      link->speed = KSZ8081_SPEED_100;
      link->link_up = true;
      break;
    case MODE_10_FULL:
      link->speed = KSZ8081_SPEED_10;
      link->full_duplex = true;
      link->link_up = true;
      break;
    case MODE_100_FULL:
      link->speed = KSZ8081_SPEED_100;
      link->full_duplex = true;
      link->link_up = true;
      break;
    default:
      /* Auto-negotiation has not resolved a mode yet: treat as link down. */
      break;
  }
  return KSZ8081_OK;
}

/**
 * @brief  Put the PHY into or take it out of power-down mode.
 * @param  phy        Driver instance.
 * @param  power_down true = power down, false = normal operation.
 * @return ::KSZ8081_OK, ::KSZ8081_ERR_BUS or ::KSZ8081_ERR_PARAM.
 */
ksz8081_status_t ksz8081_set_power_down(const ksz8081_t *phy, bool power_down)
{
  uint16_t bmcr = 0U;

  if (!instance_valid(phy))
  {
    return KSZ8081_ERR_PARAM;
  }
  if (!phy->read(phy->context, phy->phy_addr, KSZ8081_REG_BMCR, &bmcr))
  {
    return KSZ8081_ERR_BUS;
  }
  if (power_down)
  {
    bmcr |= KSZ8081_BMCR_POWER_DOWN;
  }
  else
  {
    bmcr &= (uint16_t)~KSZ8081_BMCR_POWER_DOWN;
  }
  if (!phy->write(phy->context, phy->phy_addr, KSZ8081_REG_BMCR, bmcr))
  {
    return KSZ8081_ERR_BUS;
  }
  return KSZ8081_OK;
}

/**
 * @brief  Read a PHY register (diagnostics).
 * @param  phy    Driver instance.
 * @param  reg    Register address 0..31.
 * @param  value  Receives the register content.
 * @return ::KSZ8081_OK, ::KSZ8081_ERR_BUS or ::KSZ8081_ERR_PARAM.
 */
ksz8081_status_t ksz8081_read_reg(const ksz8081_t *phy, uint8_t reg, uint16_t *value)
{
  if (!instance_valid(phy) || (value == NULL) || (reg > 31U))
  {
    return KSZ8081_ERR_PARAM;
  }
  return phy->read(phy->context, phy->phy_addr, reg, value) ? KSZ8081_OK : KSZ8081_ERR_BUS;
}
