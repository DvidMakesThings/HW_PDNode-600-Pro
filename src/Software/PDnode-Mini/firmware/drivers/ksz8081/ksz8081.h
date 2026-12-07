/**
 * @file    ksz8081.h
 * @brief   Driver for the Microchip KSZ8081RNA 10/100 Ethernet PHY (RMII).
 *
 * The driver is independent of the MCU: register access goes through two
 * callbacks supplied by the caller (IEEE 802.3 clause 22 MDIO).
 *
 * Registers used:
 *  - 0..5: IEEE 802.3 clause 22 standard registers,
 *  - 1Bh:  Interrupt Control/Status (link-up and link-down interrupt),
 *  - 1Eh:  PHY Control 1, bits 2:0 report the operation mode,
 *  - 1Fh:  PHY Control 2.
 */

#ifndef KSZ8081_H
#define KSZ8081_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @name Register addresses
 *  @{ */
#define KSZ8081_REG_BMCR            0x00U  /**< Basic control. */
#define KSZ8081_REG_BMSR            0x01U  /**< Basic status. */
#define KSZ8081_REG_PHYID1          0x02U  /**< PHY identifier 1. */
#define KSZ8081_REG_PHYID2          0x03U  /**< PHY identifier 2. */
#define KSZ8081_REG_ANAR            0x04U  /**< Auto-negotiation advertisement. */
#define KSZ8081_REG_ANLPAR          0x05U  /**< Auto-negotiation link partner ability. */
#define KSZ8081_REG_INTERRUPT       0x1BU  /**< Interrupt control (15:8) and status (7:0). */
#define KSZ8081_REG_PHYCTRL1        0x1EU  /**< PHY control 1. */
#define KSZ8081_REG_PHYCTRL2        0x1FU  /**< PHY control 2. */
/** @} */

/** @name Register bits
 *  @{ */
#define KSZ8081_BMCR_RESET          0x8000U  /**< Software reset, self-clearing. */
#define KSZ8081_BMCR_AUTONEG_ENABLE 0x1000U  /**< Enable auto-negotiation. */
#define KSZ8081_BMCR_POWER_DOWN     0x0800U  /**< Power-down mode. */
#define KSZ8081_BMCR_AUTONEG_RESTART 0x0200U /**< Restart auto-negotiation, self-clearing. */
#define KSZ8081_BMSR_AUTONEG_DONE   0x0020U  /**< Auto-negotiation complete. */
#define KSZ8081_BMSR_LINK_UP        0x0004U  /**< Link up (latches low). */
#define KSZ8081_PHYCTRL1_MODE_MASK  0x0007U  /**< Operation mode indication. */
#define KSZ8081_INT_LINK_DOWN_EN    0x0400U  /**< Enable link-down interrupt. */
#define KSZ8081_INT_LINK_UP_EN      0x0100U  /**< Enable link-up interrupt. */
/** @} */

/** Result of a driver call. */
typedef enum
{
  KSZ8081_OK = 0,        /**< Success. */
  KSZ8081_ERR_BUS,       /**< MDIO access failed. */
  KSZ8081_ERR_ID,        /**< The device does not identify as KSZ8081. */
  KSZ8081_ERR_PARAM      /**< Invalid argument. */
} ksz8081_status_t;

/** Negotiated link speed. */
typedef enum
{
  KSZ8081_SPEED_NONE = 0,    /**< No link or negotiation in progress. */
  KSZ8081_SPEED_10   = 10,   /**< 10BASE-T. */
  KSZ8081_SPEED_100  = 100   /**< 100BASE-TX. */
} ksz8081_speed_t;

/** Link state as reported by the PHY. */
typedef struct
{
  bool            link_up;      /**< true when the link is established. */
  bool            full_duplex;  /**< true for full duplex. Valid when link_up. */
  ksz8081_speed_t speed;        /**< Negotiated speed. Valid when link_up. */
} ksz8081_link_t;

/**
 * @brief  MDIO read callback.
 * @param  context   Caller context from ::ksz8081_t.
 * @param  phy_addr  PHY address on the MDIO bus.
 * @param  reg       Register address 0..31.
 * @param  value     Receives the register content.
 * @return true on success.
 */
typedef bool (*ksz8081_read_fn)(void *context, uint8_t phy_addr, uint8_t reg, uint16_t *value);

/**
 * @brief  MDIO write callback.
 * @param  context   Caller context from ::ksz8081_t.
 * @param  phy_addr  PHY address on the MDIO bus.
 * @param  reg       Register address 0..31.
 * @param  value     Value to write.
 * @return true on success.
 */
typedef bool (*ksz8081_write_fn)(void *context, uint8_t phy_addr, uint8_t reg, uint16_t value);

/** Driver instance. Filled by the caller before ksz8081_init(). */
typedef struct
{
  ksz8081_read_fn  read;      /**< MDIO read access. */
  ksz8081_write_fn write;     /**< MDIO write access. */
  void            *context;   /**< Passed to the callbacks unchanged. */
  uint8_t          phy_addr;  /**< PHY address 0..31. */
  uint16_t         id1;       /**< Expected identifier 1. */
  uint16_t         id2;       /**< Expected identifier 2, masked with id2_mask. */
  uint16_t         id2_mask;  /**< Bits of identifier 2 that are compared. */
} ksz8081_t;

/**
 * @brief  Check the identity of the PHY and start auto-negotiation.
 *
 * The PHY is expected to be out of hardware reset. Its strap configuration
 * (RMII reference clock, PHY address) is left as it is.
 *
 * @param  phy  Driver instance.
 * @return ::KSZ8081_OK, ::KSZ8081_ERR_BUS, ::KSZ8081_ERR_ID or ::KSZ8081_ERR_PARAM.
 */
ksz8081_status_t ksz8081_init(const ksz8081_t *phy);

/**
 * @brief  Read the link state, speed and duplex mode.
 * @param  phy   Driver instance.
 * @param  link  Receives the link state. Reports "link down" on a bus error.
 * @return ::KSZ8081_OK, ::KSZ8081_ERR_BUS or ::KSZ8081_ERR_PARAM.
 */
ksz8081_status_t ksz8081_get_link(const ksz8081_t *phy, ksz8081_link_t *link);

/**
 * @brief  Put the PHY into or take it out of power-down mode.
 * @param  phy        Driver instance.
 * @param  power_down true = power down, false = normal operation.
 * @return ::KSZ8081_OK, ::KSZ8081_ERR_BUS or ::KSZ8081_ERR_PARAM.
 */
ksz8081_status_t ksz8081_set_power_down(const ksz8081_t *phy, bool power_down);

/**
 * @brief  Read a PHY register (diagnostics).
 * @param  phy    Driver instance.
 * @param  reg    Register address 0..31.
 * @param  value  Receives the register content.
 * @return ::KSZ8081_OK, ::KSZ8081_ERR_BUS or ::KSZ8081_ERR_PARAM.
 */
ksz8081_status_t ksz8081_read_reg(const ksz8081_t *phy, uint8_t reg, uint16_t *value);

#ifdef __cplusplus
}
#endif

#endif /* KSZ8081_H */
