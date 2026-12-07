/**
 * @file    mx_phy1.h
 * @brief   PHY 1 binding required by the STM32CubeMX2 LwIP Ethernet interface.
 *
 * The generated file mx_lwip_phy.h includes "mx_phy1.h" and mx_lwip.c calls
 * mx_phy1_init() and mx_phy1_get_interface(). STM32CubeMX2 produces this file
 * only for PHYs that have an ST part driver; there is none for the KSZ8081RNA
 * fitted on PDNode-Mini, so the binding is provided here on top of
 * drivers/ksz8081.
 *
 * The types below are the generic PHY interface contract, version 1, expected
 * by middleware/lwip/interfaces/ethernet/eth_interface_freertos.c. They are
 * guarded by MX_PHY_INTERFACE_VERSION exactly like in the ST PHY part drivers.
 */

#ifndef MX_PHY1_H
#define MX_PHY1_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MX_PHY_INTERFACE_VERSION
#define MX_PHY_INTERFACE_VERSION 1 /**< Version of the generic PHY interface contract. */

/** Result of a PHY binding call. */
typedef enum
{
  MX_PHY_STATUS_ERROR = -1, /**< The operation failed. */
  MX_PHY_STATUS_OK    = 0   /**< The operation succeeded. */
} mx_phy_status_t;

/** Link status. */
typedef enum
{
  MX_PHY_LINK_DOWN             = 0U, /**< No link. */
  MX_PHY_LINK_UP               = 1U, /**< Link established. */
  MX_PHY_LINK_AUTONEGO_NOTDONE = 2U  /**< Auto-negotiation still running. */
} mx_phy_link_status_t;

/** Link speed in Mbit/s. */
typedef enum
{
  MX_PHY_LINK_SPEED_NONE = 0U,
  MX_PHY_LINK_SPEED_10   = 10U,
  MX_PHY_LINK_SPEED_100  = 100U,
  MX_PHY_LINK_SPEED_1000 = 1000U
} mx_phy_link_speed_t;

/** Link duplex mode. */
typedef enum
{
  MX_PHY_LINK_DUPLEX_NONE = 0U,
  MX_PHY_LINK_HALF_DUPLEX = 1U,
  MX_PHY_LINK_FULL_DUPLEX = 2U
} mx_phy_link_duplex_t;

/** Link mode reported to the Ethernet interface. */
typedef struct
{
  mx_phy_link_status_t status; /**< Link status. */
  mx_phy_link_speed_t  speed;  /**< Link speed. */
  mx_phy_link_duplex_t duplex; /**< Duplex mode. */
} mx_phy_link_mode_t;

/** Function reporting the current link mode. */
typedef void (*mx_phy_get_link_mode_fn)(mx_phy_link_mode_t *p_link_mode);
/** PHY event callback. */
typedef void (*mx_phy_event_callback_fn)(void);

/** Operations offered by a PHY to the Ethernet interface. */
typedef struct
{
  mx_phy_get_link_mode_fn get_link_mode; /**< Report the current link mode. */
} mx_phy_interface_t;

/** Reset a link mode to "down, no speed, no duplex". */
#define MX_PHY_LINK_MODE_CLEAR(p_mode)              \
  do                                                \
  {                                                 \
    (p_mode)->status = MX_PHY_LINK_DOWN;            \
    (p_mode)->speed  = MX_PHY_LINK_SPEED_NONE;      \
    (p_mode)->duplex = MX_PHY_LINK_DUPLEX_NONE;     \
  } while (0)

#endif /* MX_PHY_INTERFACE_VERSION */

/**
 * @brief  Reset the KSZ8081RNA through ETH_nRST_MCU, verify its identity and
 *         start auto-negotiation.
 *
 * Called by the generated mx_lwip_init_interface_1(). The ETH1 peripheral must
 * be initialised (mx_eth1_init()), since MDIO runs through it.
 *
 * @param  None
 * @return ::MX_PHY_STATUS_OK or ::MX_PHY_STATUS_ERROR.
 */
mx_phy_status_t mx_phy1_init(void);

/**
 * @brief  Put the PHY into power-down mode.
 * @param  None
 * @return ::MX_PHY_STATUS_OK or ::MX_PHY_STATUS_ERROR.
 */
mx_phy_status_t mx_phy1_deinit(void);

/**
 * @brief  Access to the PHY operations used by the Ethernet interface.
 * @param  None
 * @return Pointer to the interface, never NULL.
 */
mx_phy_interface_t *mx_phy1_get_interface(void);

/**
 * @brief  Read a register of the PHY (diagnostics). May be called from any
 *         task after the network was started.
 * @param  reg    Register address 0..31.
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool mx_phy1_read_reg(uint8_t reg, uint16_t *value);

/**
 * @brief  Last link state read from the PHY, for status reporting.
 * @param  speed_mbps   Receives 0, 10 or 100. May be NULL.
 * @param  full_duplex  Receives the duplex mode. May be NULL.
 * @return true when the link is up.
 */
bool mx_phy1_link_state(uint32_t *speed_mbps, bool *full_duplex);

#ifdef __cplusplus
}
#endif

#endif /* MX_PHY1_H */
