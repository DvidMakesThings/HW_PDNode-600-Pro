/**
 * @file    bsp_eth.c
 * @brief   Board support: MAC address of the Ethernet controller ETH1.
 *
 * The HAL2 Ethernet driver programs the address only inside
 * HAL_ETH_SetConfig(), which resets the controller. The address registers
 * are therefore written here, in the way that function writes them.
 */

#include "bsp_eth.h"

#include "mx_hal_def.h"

/**
 * @brief  Program the MAC address of ETH1. Called after the generated
 *         initialisation of ETH1 and before the network interface is added,
 *         which takes its address from the controller.
 * @param  mac  Six bytes, first byte of the address first.
 * @return None
 */
void bsp_eth_set_mac(const uint8_t mac[6])
{
  ETH1->MACA0HR = ((uint32_t)mac[5] << 8) | (uint32_t)mac[4];
  ETH1->MACA0LR = ((uint32_t)mac[3] << 24) | ((uint32_t)mac[2] << 16) | ((uint32_t)mac[1] << 8) | (uint32_t)mac[0];
}
