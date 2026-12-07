/**
  ******************************************************************************
  * @file           : eth_interface_no_os.c
  * @brief          : LwIP STM32 No_OS ethernet interface.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "eth_interface_no_os.h"

#include "stm32_hal.h"
#include "mx_lwip.h"

#include "lwip/pbuf.h"
#include "lwip/prot/ethernet.h"
#include "lwip/timeouts.h"
#include "lwip/mem.h"

#include <string.h>
/* Private defines -----------------------------------------------------------*/
/**
  * @brief  Get Rx channel index (starting from 0) from HAL ETH Rx channel ID
  */
#define GET_RX_CHANNEL_INDEX_FROM_HAL_ETH_RX_CHANNEL_ID(channel_rx) ((channel_rx / HAL_ETH_RX_CHANNEL_0) - 1)

/**
  * @brief  Get Tx channel index (starting from 0) from HAL ETH Tx channel ID
  */
#define GET_TX_CHANNEL_INDEX_FROM_HAL_ETH_TX_CHANNEL_ID(channel_tx) ((channel_tx / HAL_ETH_TX_CHANNEL_0) - 1)

/**
  * @brief  IEEE 802.1Q VLAN Identifier mask.
  */
#define ETH_INTERFACE_VLAN_ID_MASK 0x0FFFU

/**
  * @brief Align allocated descriptor memory according to alignment constraint
  */
#define ALIGN_DESC_MEM(p_mem_start, align) ((void *)((uintptr_t)(p_mem_start)\
                                                     + (align) - ((uintptr_t)(p_mem_start) % (align))))

/* Private typedef -----------------------------------------------------------*/
/**
 * @brief State structure for PHY (physical layer) management.
 * Maintains the current PHY mode and a list of associated network interfaces.
 */
typedef struct
{
  lwip_eth_interface_hardware_t *p_hardware;      /**< Pointer to the associated hardware abstraction. */
  mx_phy_link_mode_t phy_mode_current;            /**< Current PHY link mode (speed, duplex, status). */
  struct netif *netifs[MX_LWIP_MAX_INTERFACE_NB]; /**< Array of pointers to associated LwIP network interfaces. */
} phy_state_t;

/* Private variables ---------------------------------------------------------*/

/**
 * @brief Table of pointers to registered network interface contexts.
 * Each entry corresponds to a registered LwIP network interface.
 */
static lwip_eth_interface_netif_context_t *netif_context_table[MX_LWIP_MAX_INTERFACE_NB];
/**
 * @brief Table of PHY state structures.
 * Each entry manages the PHY state and associated netifs for a hardware instance.
 */
static phy_state_t phy_state_table[MX_LWIP_MAX_INTERFACE_NB];
/**
 * @brief Table of pointers to the first pbuf for each RX channel.
 * Used to track the start of a received frame for each hardware RX channel.
 */
static struct pbuf *first_pbuf_table[MX_LWIP_MAX_INTERFACE_NB];
/**
 * @brief Table of pending hardware channel events recorded from ISR context.
 * Events are processed by lwip_eth_interface_service() in main-loop context.
 */
static volatile uint32_t pending_event_table[MX_LWIP_MAX_INTERFACE_NB];
/**
 * @brief Timestamp of the last PHY link-state poll.
 */
static uint32_t last_link_poll_ms;

/**
 * @brief Table of pointers to allocated RX descriptor memory.
 */
static void *rx_desc_pointer_table[MX_LWIP_MAX_INTERFACE_NB] = {0};
/**
 * @brief Table of pointers to allocated TX descriptor memory.
 */
static void *tx_desc_pointer_table[MX_LWIP_MAX_INTERFACE_NB] = {0};
/**
 * @brief Pointer to the array of Ethernet TX buffers.
 * Used for transmitting frames via the hardware.
 */
static hal_eth_buffer_t eth_tx_buffers[MX_LWIP_MAX_INTERFACE_NB][MX_LWIP_MAX_ETH_TX_BUFFERS];

/**
 * @brief Invalidate D-Cache for a memory range when cache support is enabled.
 * @param[in] addr Start address of the memory region to invalidate.
 * @param[in] size Size in bytes of the memory region to invalidate.
 */
static void cache_invalidate_by_addr(void *addr, uint32_t size)
{
#if defined(MX_LWIP_USE_CACHE) && (MX_LWIP_USE_CACHE == 1)
  const uintptr_t mask = (uintptr_t)__SCB_DCACHE_LINE_SIZE - 1U;
  void *aligned_addr;
  int32_t aligned_size;

  if ((addr == NULL) || (size == 0U))
  {
    return;
  }

  aligned_addr = (void *)((uintptr_t)addr & ~mask);
  aligned_size = (int32_t)(size + ((uintptr_t)addr & mask));
  SCB_InvalidateDCache_by_Addr(aligned_addr, aligned_size);
#else
  LWIP_UNUSED_ARG(addr);
  LWIP_UNUSED_ARG(size);
#endif /* MX_LWIP_USE_CACHE */
}

/**
 * @brief Clean and invalidate D-Cache for a memory range when cache support is enabled.
 * @param[in] addr Start address of the memory region to process.
 * @param[in] size Size in bytes of the memory region to process.
 */
static void cache_clean_invalidate_by_addr(void *addr, uint32_t size)
{
#if defined(MX_LWIP_USE_CACHE) && (MX_LWIP_USE_CACHE == 1)
  const uintptr_t mask = (uintptr_t)__SCB_DCACHE_LINE_SIZE - 1U;
  void *aligned_addr;
  int32_t aligned_size;

  if ((addr == NULL) || (size == 0U))
  {
    return;
  }

  aligned_addr = (void *)((uintptr_t)addr & ~mask);
  aligned_size = (int32_t)(size + ((uintptr_t)addr & mask));
  SCB_CleanInvalidateDCache_by_Addr(aligned_addr, aligned_size);
#else
  LWIP_UNUSED_ARG(addr);
  LWIP_UNUSED_ARG(size);
#endif /* MX_LWIP_USE_CACHE */
}

/**
 * @brief Callback to invalidate D-Cache for an RX buffer region.
 * Called by HAL before CPU accesses data written by DMA.
 * @param[in] p_eth Pointer to the ETH handle.
 * @param[in] channel ETH channel ID associated with the buffer.
 * @param[in] addr Start address of the memory region to invalidate.
 * @param[in] size Size in bytes of the memory region to invalidate.
 */
static void cache_invalidate_cb(hal_eth_handle_t *p_eth, uint32_t channel, void *addr, uint32_t size)
{
  LWIP_UNUSED_ARG(p_eth);
  LWIP_UNUSED_ARG(channel);
  cache_invalidate_by_addr(addr, size);
}

/**
 * @brief Callback to clean and invalidate D-Cache for a TX buffer region.
 * Called by HAL before DMA reads data prepared by CPU.
 * @param[in] p_eth Pointer to the ETH handle.
 * @param[in] channel ETH channel ID associated with the buffer.
 * @param[in] addr Start address of the memory region to flush.
 * @param[in] size Size in bytes of the memory region to flush.
 */
static void cache_flush_cb(hal_eth_handle_t *p_eth, uint32_t channel, void *addr, uint32_t size)
{
  LWIP_UNUSED_ARG(p_eth);
  LWIP_UNUSED_ARG(channel);
  cache_clean_invalidate_by_addr(addr, size);
}

/**
 * @brief Get the netif pointer from the table based on ETH instance, RX channel, and RX VLAN tag.
 * @param[in] p_eth Pointer to the ETH handle.
 * @param[in] rx_channel RX channel ID.
 * @param[in] rx_vlan_tag Outer VLAN tag (TCI) of the received frame, 0 when untagged.
 * @return Pointer to the LwIP network interface, or NULL if not found.
 */
static struct netif *get_netif_from_table(hal_eth_handle_t *p_eth, uint32_t rx_channel,
                                          uint16_t rx_vlan_tag)
{
  struct netif *p_netif = NULL;
  uint16_t rx_vlan_id = (uint16_t)(rx_vlan_tag & ETH_INTERFACE_VLAN_ID_MASK);

  for (uint32_t index = 0U; index < MX_LWIP_MAX_INTERFACE_NB; index++)
  {
    lwip_eth_interface_netif_context_t *p_netif_context = netif_context_table[index];
    if ((p_netif_context != NULL) && (p_netif_context->p_hardware->p_eth == p_eth)
        && (p_netif_context->rx_channel_id == rx_channel)
        && ((p_netif_context->vlan_tag & ETH_INTERFACE_VLAN_ID_MASK) == rx_vlan_id))
    {
      p_netif = p_netif_context->p_netif;
      break;
    }
  }
  return p_netif;
}

/**
 * @brief Callback to allocate a buffer for Ethernet reception.
 * @param[in] p_eth Pointer to the ETH handle.
 * @param[in] channel Channel ID.
 * @param[in] rx_buf_size Size of the RX buffer.
 * @param[out] p_rx_buffer Pointer to the allocated buffer.
 * @param[out] p_app_context Pointer to the application context (pbuf).
 */
static void rx_allocate_cb(hal_eth_handle_t *p_eth, uint32_t channel, uint32_t rx_buf_size, void **p_rx_buffer,
                           void **p_app_context)
{
  struct pbuf *pbuf;

  LWIP_UNUSED_ARG(p_eth);
  LWIP_UNUSED_ARG(channel);
  pbuf = pbuf_alloc(PBUF_RAW, rx_buf_size, PBUF_POOL);
  if (pbuf)
  {
    /* Get a pointer to payload. */
    *p_rx_buffer = pbuf->payload;
    *p_app_context = pbuf;

    cache_invalidate_by_addr(pbuf->payload, rx_buf_size);
  }
  else
  {
    *p_rx_buffer = NULL;
    *p_app_context = NULL;
  }
}

/**
 * @brief Callback for completed Ethernet TX transfer.
 * @param[in] p_eth Pointer to the ETH handle.
 * @param[in] channel Channel ID.
 * @param[in] tx_pkt_addr Address of the transmitted packet.
 * @param[in] tx_pkt_data TX packet data structure.
 * @return HAL_OK on success.
 */
static hal_status_t tx_complete_cb(hal_eth_handle_t *p_eth, uint32_t channel, void *tx_pkt_addr,
                                   hal_eth_tx_cb_pkt_data_t tx_pkt_data)
{
  LWIP_UNUSED_ARG(p_eth);
  LWIP_UNUSED_ARG(channel);
  LWIP_UNUSED_ARG(tx_pkt_addr);

  if ((tx_pkt_data.status & HAL_ETH_TX_STATUS_LD) != 0U)
  {
    LWIP_ASSERT("TX LD requires p_data", tx_pkt_data.p_data != NULL);
    if (tx_pkt_data.p_data != NULL)
    {
      pbuf_free((struct pbuf *)tx_pkt_data.p_data);
    }
  }
  return HAL_OK;
}

/**
 * @brief Callback for completed Ethernet RX transfer.
 * @param[in] p_eth Pointer to the ETH handle.
 * @param[in] channel Channel ID.
 * @param[in] rx_pkt_address Address of the received packet.
 * @param[in] rx_pkt_size Size of the received packet.
 * @param[in] rx_pkt_data RX packet data structure.
 * @return HAL_OK on success, HAL_BUSY if input failed.
 */
static hal_status_t rx_complete_cb(hal_eth_handle_t *p_eth, uint32_t channel, void *rx_pkt_address,
                                   uint32_t rx_pkt_size, hal_eth_rx_cb_pkt_data_t rx_pkt_data)
{
  const uint32_t channel_index = GET_RX_CHANNEL_INDEX_FROM_HAL_ETH_RX_CHANNEL_ID(channel);
  struct pbuf *pbuf = (struct pbuf *)rx_pkt_data.p_data;
  struct pbuf *first_pbuf;
  struct netif *p_netif;
  err_t lwip_err;

  LWIP_UNUSED_ARG(rx_pkt_address);
  if (channel_index >= MX_LWIP_MAX_INTERFACE_NB)
  {
    LWIP_ASSERT("rx_complete_cb channel_index < MX_LWIP_MAX_INTERFACE_NB", channel_index < MX_LWIP_MAX_INTERFACE_NB);
    return HAL_ERROR;
  }
  if (pbuf == NULL)
  {
    return HAL_ERROR;
  }
  if (rx_pkt_data.errors != 0U)
  {
    pbuf_free(pbuf);
    return HAL_OK;
  }

  cache_invalidate_by_addr(pbuf->payload, rx_pkt_size);
  pbuf->len = (u16_t)rx_pkt_size;
  pbuf->tot_len = (u16_t)rx_pkt_size;
  first_pbuf = first_pbuf_table[channel_index];

  if ((rx_pkt_data.status & HAL_ETH_RX_STATUS_FD) != 0U)
  {
    if (first_pbuf != NULL)
    {
      pbuf_free(first_pbuf);
    }
    first_pbuf_table[channel_index] = pbuf;
    first_pbuf = pbuf;
  }
  else if (first_pbuf != NULL)
  {
    pbuf_cat(first_pbuf, pbuf);
  }
  else
  {
    pbuf_free(pbuf);
    return HAL_ERROR;
  }

  if ((rx_pkt_data.status & HAL_ETH_RX_STATUS_LD) == 0U)
  {
    return HAL_OK;
  }

  p_netif = get_netif_from_table(p_eth, channel, rx_pkt_data.vlan_tag);
  if (p_netif == NULL)
  {
    pbuf_free(first_pbuf);
    first_pbuf_table[channel_index] = NULL;
    return HAL_OK;
  }

  lwip_err = p_netif->input(first_pbuf, p_netif);
  first_pbuf_table[channel_index] = NULL;
  if (lwip_err != ERR_OK)
  {
    LWIP_ASSERT("rx_complete_cb input == ERR_OK", lwip_err == ERR_OK);
    pbuf_free(first_pbuf);
    return HAL_BUSY;
  }
  return HAL_OK;
}

/**
 * @brief Callback for hardware data events (from ISR).
 * @param[in] p_eth Pointer to the ETH handle.
 * @param[in] channel Channel mask (bitfield of channels with pending events).
 */
static void data_event_cb(hal_eth_handle_t *p_eth, uint32_t channel)
{
  for (uint32_t index = 0U; index < MX_LWIP_MAX_INTERFACE_NB; index++)
  {
    lwip_eth_interface_netif_context_t *p_netif_context = netif_context_table[index];
    if ((p_netif_context != NULL) && (p_netif_context->p_hardware->p_eth == p_eth))
    {
      pending_event_table[index] |= channel;
    }
  }
}

/**
 * @brief Notify the HAL ETH of a link update (speed/duplex).
 * @param[in] p_eth Pointer to the ETH handle.
 * @param[in] p_phy_link_mode Pointer to the PHY link mode.
 */
static void link_update_notify_hal_eth(hal_eth_handle_t *p_eth, const mx_phy_link_mode_t *p_phy_link_mode)
{
  hal_eth_link_config_t eth_link_config;

  if (p_phy_link_mode->speed == MX_PHY_LINK_SPEED_10)
  {
    eth_link_config.speed = HAL_ETH_MAC_SPEED_10M;
  }
  else if (p_phy_link_mode->speed == MX_PHY_LINK_SPEED_100)
  {
    eth_link_config.speed = HAL_ETH_MAC_SPEED_100M;
  }
#if defined(MX_LWIP_ETH_GIGABIT_SUPPORT) && (MX_LWIP_ETH_GIGABIT_SUPPORT == 1)
  else if (p_phy_link_mode->speed == MX_PHY_LINK_SPEED_1000)
  {
    eth_link_config.speed = HAL_ETH_MAC_SPEED_1000M;
  }
#endif /* MX_LWIP_ETH_GIGABIT_SUPPORT */

  if (p_phy_link_mode->duplex == MX_PHY_LINK_HALF_DUPLEX)
  {
    eth_link_config.duplex_mode = HAL_ETH_MAC_HALF_DUPLEX_MODE;
  }
  else if (p_phy_link_mode->duplex == MX_PHY_LINK_FULL_DUPLEX)
  {
    eth_link_config.duplex_mode = HAL_ETH_MAC_FULL_DUPLEX_MODE;
  }
  (void)HAL_ETH_UpdateConfigLink(p_eth, &eth_link_config);
}

/**
  * @brief  Return the LwIP time base in milliseconds.
  * @retval Current STM32 HAL tick value.
  */
u32_t sys_now(void)
{
  return (u32_t)HAL_GetTick();
}

static void phy_link_monitor_service(void)
{
  uint32_t now = sys_now();

  if ((uint32_t)(now - last_link_poll_ms) < MX_LWIP_LINK_MONITOR_PERIOD_MS)
  {
    return;
  }
  last_link_poll_ms = now;

  for (uint32_t index = 0U; index < MX_LWIP_MAX_INTERFACE_NB; index++)
  {
    phy_state_t *state = &phy_state_table[index];
    mx_phy_link_mode_t new_mode;
    if (state->p_hardware == NULL)
    {
      continue;
    }
    state->p_hardware->p_phy->get_link_mode(&new_mode);
    if ((new_mode.status == state->phy_mode_current.status)
        && (new_mode.speed == state->phy_mode_current.speed)
        && (new_mode.duplex == state->phy_mode_current.duplex))
    {
      continue;
    }
    if (new_mode.status == MX_PHY_LINK_UP)
    {
      link_update_notify_hal_eth(state->p_hardware->p_eth, &new_mode);
    }
    for (uint32_t netif_index = 0U; netif_index < MX_LWIP_MAX_INTERFACE_NB; netif_index++)
    {
      if (state->netifs[netif_index] != NULL)
      {
        if (new_mode.status == MX_PHY_LINK_UP)
        {
          netif_set_link_up(state->netifs[netif_index]);
        }
        else
        {
          netif_set_link_down(state->netifs[netif_index]);
        }
      }
    }
    state->phy_mode_current = new_mode;
  }
}

/* Public Functions Definitions ----------------------------------------------*/

err_t lwip_eth_interface_low_level_output(struct netif *netif, struct pbuf *p)
{
  lwip_eth_interface_netif_context_t *p_netif_context;
  hal_eth_tx_pkt_config_t tx_config = {0};
  struct pbuf *q;
  uint32_t buffer_count = 0U;
  uint32_t tx_index;
  uint32_t output_channel_mask = 0U;
  hal_status_t status;
  uint32_t start_tick = 0U;

  if ((netif == NULL) || (p == NULL) || (netif->state == NULL))
  {
    return ERR_VAL;
  }
  p_netif_context = (lwip_eth_interface_netif_context_t *)netif->state;
  tx_index = GET_TX_CHANNEL_INDEX_FROM_HAL_ETH_TX_CHANNEL_ID(p_netif_context->tx_channel_id);
  LWIP_ASSERT("pbuf_clen <= MX_LWIP_MAX_ETH_TX_BUFFERS", pbuf_clen(p) <= MX_LWIP_MAX_ETH_TX_BUFFERS);
  if ((tx_index >= MX_LWIP_MAX_INTERFACE_NB) || (pbuf_clen(p) > MX_LWIP_MAX_ETH_TX_BUFFERS))
  {
    return ERR_BUF;
  }

  pbuf_ref(p);
  for (q = p; q != NULL; q = q->next)
  {
    cache_clean_invalidate_by_addr(q->payload, q->len);
    eth_tx_buffers[tx_index][buffer_count].p_buffer = q->payload;
    eth_tx_buffers[tx_index][buffer_count].len_byte = q->len;
    buffer_count++;
  }

  tx_config.attributes = HAL_ETH_TX_PKT_CTRL_CSUM | HAL_ETH_TX_PKT_CTRL_CRCPAD;
  tx_config.crc_pad_ctrl = HAL_ETH_TX_PKT_CRC_PAD_INSERT;
  tx_config.csum_ctrl = HAL_ETH_TX_PKT_CSUM_PAYLOAD_HEADER_INSERT;
  tx_config.p_data = p;
  if (p_netif_context->vlan_enable)
  {
    tx_config.attributes |= HAL_ETH_TX_PKT_CTRL_VLANTAG;
    tx_config.vlan_ctrl = HAL_ETH_TX_PKT_VLAN_INSERT;
    tx_config.vlan_tag = p_netif_context->vlan_tag;
  }

  status = HAL_ETH_RequestTx(p_netif_context->p_hardware->p_eth, p_netif_context->tx_channel_id,
                             eth_tx_buffers[tx_index], buffer_count, &tx_config);

  if (status == HAL_BUSY)
  {
    start_tick = HAL_GetTick();
    while ((status == HAL_BUSY) && ((uint32_t)(HAL_GetTick() - start_tick) < MX_LWIP_ETH_TX_RETRY_TIMEOUT_MS))
    {
      output_channel_mask = 0U;
      (void)HAL_ETH_ExecDataHandler(p_netif_context->p_hardware->p_eth, p_netif_context->tx_channel_id, &output_channel_mask);

      status = HAL_ETH_RequestTx(p_netif_context->p_hardware->p_eth, p_netif_context->tx_channel_id,
                                 eth_tx_buffers[tx_index], buffer_count, &tx_config);
    }
  }

  if (status != HAL_OK)
  {
    pbuf_free(p);
    return ERR_MEM;
  }

  return ERR_OK;
}

err_t lwip_eth_interface_low_level_init(struct netif *p_netif)
{
  err_t err = ERR_OK;
  lwip_eth_interface_netif_context_t *p_netif_context = NULL;
  hal_eth_channel_state_t channel_rx_state;
  hal_eth_channel_state_t channel_tx_state;
  uint32_t rx_channel_idx;
  uint32_t tx_channel_idx;
  void *rx_channel_desc_memory;
  void *tx_channel_desc_memory;
  uint32_t align;

  if ((p_netif == NULL) || (p_netif->state == NULL))
  {
    return ERR_VAL;
  }

  p_netif_context = (lwip_eth_interface_netif_context_t *)p_netif->state;

  if ((p_netif_context->p_hardware == NULL) || (p_netif_context->p_hardware->p_eth == NULL)
      || (p_netif_context->p_hardware->p_phy == NULL))
  {
    return ERR_VAL;
  }

  rx_channel_idx = GET_RX_CHANNEL_INDEX_FROM_HAL_ETH_RX_CHANNEL_ID(p_netif_context->rx_channel_id);
  if (rx_channel_idx >= MX_LWIP_MAX_INTERFACE_NB)
  {
    LWIP_ASSERT("lwip_eth_interface_low_level_init rx_channel_idx < MX_LWIP_MAX_INTERFACE_NB", 0);
    return ERR_VAL;
  }

  tx_channel_idx = GET_TX_CHANNEL_INDEX_FROM_HAL_ETH_TX_CHANNEL_ID(p_netif_context->tx_channel_id);
  if (tx_channel_idx >= MX_LWIP_MAX_INTERFACE_NB)
  {
    LWIP_ASSERT("lwip_eth_interface_low_level_init tx_channel_idx < MX_LWIP_MAX_INTERFACE_NB", 0);
    return ERR_VAL;
  }

  if (err == ERR_OK)
  {
    if ((HAL_ETH_RegisterCacheInvalidateCallback(p_netif_context->p_hardware->p_eth, cache_invalidate_cb)) != HAL_OK)
    {
      LWIP_ASSERT("HAL_ETH_RegisterCacheInvalidateCallback == HAL_OK", 0);
      err = ERR_IF;
    }
  }

  if (err == ERR_OK)
  {
    if ((HAL_ETH_RegisterCacheFlushCallback(p_netif_context->p_hardware->p_eth, cache_flush_cb)) != HAL_OK)
    {
      LWIP_ASSERT("HAL_ETH_RegisterCacheFlushCallback == HAL_OK", 0);
      err = ERR_IF;
    }
  }

  /* Start Rx Channel */
  channel_rx_state = HAL_ETH_GetChannelState(p_netif_context->p_hardware->p_eth, p_netif_context->rx_channel_id);
  if ((channel_rx_state != HAL_ETH_CHANNEL_STATE_ACTIVE) && (channel_rx_state != HAL_ETH_CHANNEL_STATE_SUSPENDED))
  {
    /* register allocate callback called by HAL_ETH_ExecDataHandler() */
    if ((HAL_ETH_RegisterChannelRxAllocateCallback(p_netif_context->p_hardware->p_eth,
                                                   p_netif_context->rx_channel_id, rx_allocate_cb)) != HAL_OK)
    {
      LWIP_ASSERT("HAL_ETH_RegisterChannelRxAllocateCallback == HAL_OK", 0);
      err = ERR_IF;
    }
    else if ((HAL_ETH_RegisterChannelRxCptCallback(p_netif_context->p_hardware->p_eth,
                                                   p_netif_context->rx_channel_id, rx_complete_cb)) != HAL_OK)
    {
      LWIP_ASSERT("HAL_ETH_RegisterChannelRxCptCallback == HAL_OK", 0);
      err = ERR_IF;
    }

#if defined(MX_LWIP_USE_CACHE) && (MX_LWIP_USE_CACHE == 1)
    /* When data cache is used, descriptors and buffers must be aligned on cache line size (32 bytes) */
    hal_eth_rx_channel_config_t rx_channel_config;
    HAL_ETH_GetConfigRxChannel(p_netif_context->p_hardware->p_eth, p_netif_context->rx_channel_id, &rx_channel_config);
    rx_channel_config.req_desc_size_align_byte = __SCB_DCACHE_LINE_SIZE;
    if ((HAL_ETH_SetConfigRxChannel(p_netif_context->p_hardware->p_eth, p_netif_context->rx_channel_id,
                                    &rx_channel_config)) != HAL_OK)
    {
      LWIP_ASSERT("HAL_ETH_SetConfigRxChannel() == HAL_OK", 0);
      err = ERR_IF;
    }
#endif /* if defined(MX_LWIP_USE_CACHE) */

    hal_eth_channel_alloc_needs_t rx_eth_alloc_req = {0};
    HAL_ETH_GetChannelAllocNeeds(p_netif_context->p_hardware->p_eth, p_netif_context->rx_channel_id, &rx_eth_alloc_req);
    align = rx_eth_alloc_req.mem_addr_align_byte;
    rx_desc_pointer_table[rx_channel_idx] = mem_malloc(rx_eth_alloc_req.mem_size_byte + align);
    if (rx_desc_pointer_table[rx_channel_idx] == NULL)
    {
      LWIP_ASSERT("alloc channel memory RX", 0);
      err = ERR_MEM;
    }
    else
    {
      rx_channel_desc_memory = ALIGN_DESC_MEM(rx_desc_pointer_table[rx_channel_idx], align);
      LWIP_ASSERT("Align desc Rx", ((uintptr_t)rx_channel_desc_memory % rx_eth_alloc_req.mem_addr_align_byte) == 0U);

      if ((HAL_ETH_StartChannel(p_netif_context->p_hardware->p_eth, p_netif_context->rx_channel_id,
                                rx_channel_desc_memory, rx_eth_alloc_req.mem_size_byte)) != HAL_OK)
      {
        mem_free(rx_desc_pointer_table[rx_channel_idx]);
        rx_desc_pointer_table[rx_channel_idx] = NULL;
        LWIP_ASSERT("HAL_ETH_StartChannel RX == HAL_OK", 0);
        err = ERR_IF;
      }
    }
  }

  /* Start Tx Channel */
  if (err == ERR_OK)
  {
    channel_tx_state = HAL_ETH_GetChannelState(p_netif_context->p_hardware->p_eth, p_netif_context->tx_channel_id);
    if ((channel_tx_state != HAL_ETH_CHANNEL_STATE_ACTIVE) && (channel_tx_state != HAL_ETH_CHANNEL_STATE_SUSPENDED))
    {
      if ((HAL_ETH_RegisterChannelTxCptCallback(p_netif_context->p_hardware->p_eth, p_netif_context->tx_channel_id,
                                               tx_complete_cb)) != HAL_OK)
      {
        LWIP_ASSERT("HAL_ETH_RegisterChannelTxCptCallback == HAL_OK", 0);
        err = ERR_IF;
      }

#if defined(MX_LWIP_USE_CACHE) && (MX_LWIP_USE_CACHE == 1)
      /* When data cache is used, descriptors and buffers must be aligned on cache line size (32 bytes) */
      hal_eth_tx_channel_config_t tx_channel_config;
      HAL_ETH_GetConfigTxChannel(p_netif_context->p_hardware->p_eth, p_netif_context->tx_channel_id, &tx_channel_config);
      tx_channel_config.req_desc_size_align_byte = __SCB_DCACHE_LINE_SIZE;
      if ((HAL_ETH_SetConfigTxChannel(p_netif_context->p_hardware->p_eth, p_netif_context->tx_channel_id,
                                      &tx_channel_config)) != HAL_OK)
      {
        LWIP_ASSERT("HAL_ETH_SetConfigTxChannel() == HAL_OK", 0);
        err = ERR_IF;
      }
#endif /* if defined(MX_LWIP_USE_CACHE) */

      if (err == ERR_OK)
      {
        hal_eth_channel_alloc_needs_t tx_eth_alloc_req = {0};
        HAL_ETH_GetChannelAllocNeeds(p_netif_context->p_hardware->p_eth,
                                     p_netif_context->tx_channel_id,
                                     &tx_eth_alloc_req);
        align = tx_eth_alloc_req.mem_addr_align_byte;
        tx_desc_pointer_table[tx_channel_idx] = mem_malloc(tx_eth_alloc_req.mem_size_byte + align);
        if (tx_desc_pointer_table[tx_channel_idx] == NULL)
        {
          LWIP_ASSERT("alloc channel memory TX", 0);
          err = ERR_MEM;
        }
        else
        {
          tx_channel_desc_memory = ALIGN_DESC_MEM(tx_desc_pointer_table[tx_channel_idx], align);
          LWIP_ASSERT("Align desc Tx", ((uintptr_t)tx_channel_desc_memory % align) == 0U);

          if (HAL_ETH_StartChannel(p_netif_context->p_hardware->p_eth, p_netif_context->tx_channel_id,
                                   tx_channel_desc_memory, tx_eth_alloc_req.mem_size_byte) != HAL_OK)
          {
            mem_free(tx_desc_pointer_table[tx_channel_idx]);
            tx_desc_pointer_table[tx_channel_idx] = NULL;
            LWIP_ASSERT("HAL_ETH_StartChannel TX hal_status == HAL_OK", 0);
            err = ERR_IF;
          }
        }
      }
    }
  }

  if (err == ERR_OK)
  {
    if ((HAL_ETH_RegisterDataCallback(p_netif_context->p_hardware->p_eth, data_event_cb)) != HAL_OK)
    {
      LWIP_ASSERT("HAL_ETH_RegisterDataCallback hal_status == HAL_OK", 0);
      err = ERR_IF;
    }
  }

  /* Fill netif context table */
  if (err == ERR_OK)
  {
    netif_context_table[rx_channel_idx] = p_netif_context;
  }

  /* Fill phy state table */
  if (err == ERR_OK)
  {
    for (uint8_t phy_index = 0U; phy_index < MX_LWIP_MAX_INTERFACE_NB; phy_index++)
    {
      if ((phy_state_table[phy_index].p_hardware == NULL)
          || (phy_state_table[phy_index].p_hardware->p_eth == p_netif_context->p_hardware->p_eth))
      {
        phy_state_table[phy_index].p_hardware = p_netif_context->p_hardware;
        phy_state_table[phy_index].netifs[0] = p_netif;
        MX_PHY_LINK_MODE_CLEAR(&phy_state_table[phy_index].phy_mode_current);
        break;
      }
    }
  }

  if (err == ERR_OK)
  {
    hal_eth_config_t eth_config;
    /* set MAC hardware address in LwIP netif */
    p_netif->hwaddr_len = ETH_HWADDR_LEN;
    HAL_ETH_GetConfig(p_netif_context->p_hardware->p_eth, &eth_config);
    memcpy(p_netif->hwaddr, &eth_config.mac_addr[0], sizeof(eth_config.mac_addr));
  }

  if (err != ERR_OK)
  {
    lwip_eth_interface_low_level_deinit(p_netif);
  }

  return err;
}

err_t lwip_eth_interface_low_level_deinit(struct netif *p_netif)
{
  lwip_eth_interface_netif_context_t *p_netif_context;
  uint32_t rx_index;
  uint32_t tx_index;
  uint32_t phy_index;

  if ((p_netif == NULL) || (p_netif->state == NULL))
  {
    return ERR_VAL;
  }
  p_netif_context = (lwip_eth_interface_netif_context_t *)p_netif->state;
  rx_index = GET_RX_CHANNEL_INDEX_FROM_HAL_ETH_RX_CHANNEL_ID(p_netif_context->rx_channel_id);
  tx_index = GET_TX_CHANNEL_INDEX_FROM_HAL_ETH_TX_CHANNEL_ID(p_netif_context->tx_channel_id);
  (void)HAL_ETH_StopChannel(p_netif_context->p_hardware->p_eth, p_netif_context->rx_channel_id);
  (void)HAL_ETH_StopChannel(p_netif_context->p_hardware->p_eth, p_netif_context->tx_channel_id);
  if (rx_index < MX_LWIP_MAX_INTERFACE_NB)
  {
    netif_context_table[rx_index] = NULL;
    pending_event_table[rx_index] = 0U;
    if (first_pbuf_table[rx_index] != NULL)
    {
      pbuf_free(first_pbuf_table[rx_index]);
      first_pbuf_table[rx_index] = NULL;
    }
    if (rx_desc_pointer_table[rx_index] != NULL)
    {
      mem_free(rx_desc_pointer_table[rx_index]);
      rx_desc_pointer_table[rx_index] = NULL;
    }
  }
  if (tx_index < MX_LWIP_MAX_INTERFACE_NB)
  {
    if (tx_desc_pointer_table[tx_index] != NULL)
    {
      mem_free(tx_desc_pointer_table[tx_index]);
      tx_desc_pointer_table[tx_index] = NULL;
    }
  }

  for (phy_index = 0U; phy_index < MX_LWIP_MAX_INTERFACE_NB; phy_index++)
  {
    if ((phy_state_table[phy_index].p_hardware == p_netif_context->p_hardware)
        && (phy_state_table[phy_index].netifs[0] == p_netif))
    {
      memset(&phy_state_table[phy_index], 0, sizeof(phy_state_table[phy_index]));
      break;
    }
  }
  return ERR_OK;
}

err_t lwip_eth_interface_init(void)
{
  memset(netif_context_table, 0, sizeof(netif_context_table));
  memset(phy_state_table, 0, sizeof(phy_state_table));
  memset(first_pbuf_table, 0, sizeof(first_pbuf_table));
  memset((void *)pending_event_table, 0, sizeof(pending_event_table));
  memset(rx_desc_pointer_table, 0, sizeof(rx_desc_pointer_table));
  memset(tx_desc_pointer_table, 0, sizeof(tx_desc_pointer_table));
  last_link_poll_ms = sys_now();
  return ERR_OK;
}

err_t lwip_eth_interface_deinit(void)
{
  for (uint32_t index = 0U; index < MX_LWIP_MAX_INTERFACE_NB; index++)
  {
    if (netif_context_table[index] != NULL)
    {
      return ERR_MEM;
    }
  }
  return ERR_OK;
}

void lwip_eth_interface_service(void)
{
  for (uint32_t index = 0U; index < MX_LWIP_MAX_INTERFACE_NB; index++)
  {
    uint32_t channels_set;
    uint32_t output_channel_mask = 0U;
    lwip_eth_interface_netif_context_t *p_netif_context;

    channels_set = pending_event_table[index];
    pending_event_table[index] = 0U;

    if (channels_set == 0U)
    {
      continue;
    }

    p_netif_context = netif_context_table[index];
    if (p_netif_context != NULL)
    {
      HAL_ETH_ExecDataHandler(p_netif_context->p_hardware->p_eth, channels_set, &output_channel_mask);
    }
  }

  phy_link_monitor_service();
}
