/**
 * @file    mx_phy1.c
 * @brief   PHY 1 binding (KSZ8081RNA) for the STM32CubeMX2 LwIP Ethernet
 *          interface.
 */

#include "mx_phy1.h"

#include "CONFIG.h"
#include "bsp_gpio.h"
#include "bsp_system.h"
#include "health.h"
#include "ksz8081.h"
#include "mx_hal_def.h"
#include "FreeRTOS.h"
#include "semphr.h"

/**
 * @brief  Report the current link mode to the Ethernet interface and mirror
 *         it on the link LED. Declared here because the interface table
 *         below refers to it.
 * @param  p_link_mode  Receives the link mode.
 * @return None
 */
static void phy1_get_link_mode(mx_phy_link_mode_t *p_link_mode);

/**
 * @brief  MDIO read through the ETH1 station management interface. Declared
 *         here because the driver instance below refers to it.
 * @param  context   Not used.
 * @param  phy_addr  PHY address.
 * @param  reg       Register address.
 * @param  value     Receives the register content.
 * @return true on success.
 */
static bool phy1_mdio_read(void *context, uint8_t phy_addr, uint8_t reg, uint16_t *value);

/**
 * @brief  MDIO write through the ETH1 station management interface. Declared
 *         here because the driver instance below refers to it.
 * @param  context   Not used.
 * @param  phy_addr  PHY address.
 * @param  reg       Register address.
 * @param  value     Value to write.
 * @return true on success.
 */
static bool phy1_mdio_write(void *context, uint8_t phy_addr, uint8_t reg, uint16_t value);

/** KSZ8081 driver instance on the ETH1 MDIO bus. */
static const ksz8081_t s_phy =
{
  .read     = phy1_mdio_read,
  .write    = phy1_mdio_write,
  .context  = NULL,
  .phy_addr = CFG_ETH_PHY_ADDR,
  .id1      = CFG_ETH_PHY_ID1,
  .id2      = CFG_ETH_PHY_ID2,
  .id2_mask = CFG_ETH_PHY_ID2_MASK,
};

/** Operations handed to the Ethernet interface. */
static mx_phy_interface_t s_interface =
{
  .get_link_mode = phy1_get_link_mode,
};

/** Mutex of the MDIO bus: the link monitor thread and the diagnostics of
 *  other tasks use it. Created by mx_phy1_init(). */
static StaticSemaphore_t s_mdio_mutex_storage;
static SemaphoreHandle_t s_mdio_mutex;

/** Last link state read from the PHY. Written by the link monitor thread,
 *  read by status reporting; single-word fields, no lock needed. */
static volatile bool     s_link_up;
static volatile bool     s_full_duplex;
static volatile uint32_t s_speed_mbps;

/**
 * @brief  MDIO read through the ETH1 station management interface.
 * @param  context   Not used.
 * @param  phy_addr  PHY address.
 * @param  reg       Register address.
 * @param  value     Receives the register content.
 * @return true on success.
 */
static bool phy1_mdio_read(void *context, uint8_t phy_addr, uint8_t reg, uint16_t *value)
{
  bool ok;

  (void)context;
  if (s_mdio_mutex == NULL)
  {
    return false;
  }
  (void)xSemaphoreTake(s_mdio_mutex, portMAX_DELAY);
  ok = (HAL_ETH_MDIO_C22ReadData(mx_eth1_gethandle(), phy_addr, reg, value) == HAL_OK);
  (void)xSemaphoreGive(s_mdio_mutex);
  return ok;
}

/**
 * @brief  MDIO write through the ETH1 station management interface.
 * @param  context   Not used.
 * @param  phy_addr  PHY address.
 * @param  reg       Register address.
 * @param  value     Value to write.
 * @return true on success.
 */
static bool phy1_mdio_write(void *context, uint8_t phy_addr, uint8_t reg, uint16_t value)
{
  bool ok;

  (void)context;
  if (s_mdio_mutex == NULL)
  {
    return false;
  }
  (void)xSemaphoreTake(s_mdio_mutex, portMAX_DELAY);
  ok = (HAL_ETH_MDIO_C22WriteData(mx_eth1_gethandle(), phy_addr, reg, value) == HAL_OK);
  (void)xSemaphoreGive(s_mdio_mutex);
  return ok;
}

/**
 * @brief  Report the current link mode to the Ethernet interface and mirror
 *         it on the link LED.
 * @param  p_link_mode  Receives the link mode.
 * @return None
 */
static void phy1_get_link_mode(mx_phy_link_mode_t *p_link_mode)
{
  ksz8081_link_t link;
  bool answered;

  if (p_link_mode == NULL)
  {
    return;
  }
  MX_PHY_LINK_MODE_CLEAR(p_link_mode);

  answered = (ksz8081_get_link(&s_phy, &link) == KSZ8081_OK);
  health_set(HEALTH_PHY, !answered);
  if (answered && link.link_up)
  {
    p_link_mode->status = MX_PHY_LINK_UP;
    p_link_mode->speed  = (link.speed == KSZ8081_SPEED_100) ? MX_PHY_LINK_SPEED_100 : MX_PHY_LINK_SPEED_10;
    p_link_mode->duplex = link.full_duplex ? MX_PHY_LINK_FULL_DUPLEX : MX_PHY_LINK_HALF_DUPLEX;
  }

  s_link_up     = (p_link_mode->status == MX_PHY_LINK_UP);
  s_full_duplex = (p_link_mode->duplex == MX_PHY_LINK_FULL_DUPLEX);
  s_speed_mbps  = (uint32_t)p_link_mode->speed;
  bsp_gpio_set(BSP_SIG_PHY_LINK_LED, s_link_up);
}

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
mx_phy_status_t mx_phy1_init(void)
{
  bool found;

  /* Hardware reset: ETH_nRST_MCU drives a BSS138 that pulls the reset input of
     the STM6719 supervisor low; the supervisor releases the PHY after its own
     time-out. */
  bsp_gpio_set(BSP_SIG_ETH_RESET, true);
  bsp_delay_ms(CFG_ETH_RST_PULSE_MS);
  bsp_gpio_set(BSP_SIG_ETH_RESET, false);
  bsp_delay_ms(CFG_ETH_RST_RECOVERY_MS);

  s_link_up = false;
  s_full_duplex = false;
  s_speed_mbps = 0U;
  bsp_gpio_set(BSP_SIG_PHY_LINK_LED, false);

  if (s_mdio_mutex == NULL)
  {
    s_mdio_mutex = xSemaphoreCreateMutexStatic(&s_mdio_mutex_storage);
  }
  found = (ksz8081_init(&s_phy) == KSZ8081_OK);
  health_set(HEALTH_PHY, !found);
  return found ? MX_PHY_STATUS_OK : MX_PHY_STATUS_ERROR;
}

/**
 * @brief  Put the PHY into power-down mode.
 * @param  None
 * @return ::MX_PHY_STATUS_OK or ::MX_PHY_STATUS_ERROR.
 */
mx_phy_status_t mx_phy1_deinit(void)
{
  bsp_gpio_set(BSP_SIG_PHY_LINK_LED, false);
  s_link_up = false;
  return (ksz8081_set_power_down(&s_phy, true) == KSZ8081_OK) ? MX_PHY_STATUS_OK : MX_PHY_STATUS_ERROR;
}

/**
 * @brief  Access to the PHY operations used by the Ethernet interface.
 * @param  None
 * @return Pointer to the interface, never NULL.
 */
mx_phy_interface_t *mx_phy1_get_interface(void)
{
  return &s_interface;
}

/**
 * @brief  Read a register of the PHY (diagnostics). May be called from any
 *         task after the network was started.
 * @param  reg    Register address 0..31.
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool mx_phy1_read_reg(uint8_t reg, uint16_t *value)
{
  return (value != NULL) && (ksz8081_read_reg(&s_phy, reg, value) == KSZ8081_OK);
}

/**
 * @brief  Last link state read from the PHY, for status reporting.
 * @param  speed_mbps   Receives 0, 10 or 100. May be NULL.
 * @param  full_duplex  Receives the duplex mode. May be NULL.
 * @return true when the link is up.
 */
bool mx_phy1_link_state(uint32_t *speed_mbps, bool *full_duplex)
{
  if (speed_mbps != NULL)
  {
    *speed_mbps = s_speed_mbps;
  }
  if (full_duplex != NULL)
  {
    *full_duplex = s_full_duplex;
  }
  return s_link_up;
}
