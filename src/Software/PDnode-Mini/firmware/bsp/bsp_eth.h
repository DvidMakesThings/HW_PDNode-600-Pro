/**
 * @file    bsp_eth.h
 * @brief   Board support: MAC address of the Ethernet controller ETH1.
 */

#ifndef BSP_ETH_H
#define BSP_ETH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Program the MAC address of ETH1. Called after the generated
 *         initialisation of ETH1 and before the network interface is added,
 *         which takes its address from the controller.
 * @param  mac  Six bytes, first byte of the address first.
 * @return None
 */
void bsp_eth_set_mac(const uint8_t mac[6]);

#ifdef __cplusplus
}
#endif

#endif /* BSP_ETH_H */
