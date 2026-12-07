/**
 * @file    net.h
 * @brief   Network service: brings up LwIP on the Ethernet interface generated
 *          by STM32CubeMX2, applies the address settings (DHCP or static) and
 *          announces the device by mDNS.
 *
 * Address settings are read once at start-up; a change of the stored network
 * settings takes effect after the next restart of the device.
 */

#ifndef NET_H
#define NET_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Network state for status reporting. */
typedef struct
{
  bool     started;        /**< LwIP and the interface were initialised. */
  bool     link_up;        /**< Ethernet link established. */
  uint32_t speed_mbps;     /**< Link speed: 0, 10 or 100. */
  bool     full_duplex;    /**< Link duplex mode. */
  bool     dhcp;           /**< Address is obtained by DHCP. */
  bool     has_address;    /**< An IPv4 address is assigned. */
  uint8_t  ip[4];          /**< Current IPv4 address. */
  uint8_t  mask[4];        /**< Current netmask. */
  uint8_t  gateway[4];     /**< Current gateway. */
  uint8_t  mac[6];         /**< MAC address. */
} net_status_t;

/**
 * @brief  Initialise LwIP, add the Ethernet interface and start DHCP or apply
 *         the static address. Called once from the network task; resets the
 *         PHY and therefore blocks for several hundred milliseconds.
 * @param  None
 * @return true when the interface is operational.
 */
bool net_start(void);

/**
 * @brief  Tell whether net_start() completed successfully.
 * @param  None
 * @return true when sockets can be used.
 */
bool net_is_started(void);

/**
 * @brief  Read the network state.
 * @param  out  Receives the state.
 * @return None
 */
void net_get_status(net_status_t *out);

/** Memory use of the network stack. */
typedef struct
{
  uint32_t heap_size;      /**< Size of the LwIP heap in bytes. */
  uint32_t heap_used;      /**< Bytes of the heap in use. */
  uint32_t heap_max_used;  /**< Largest number of bytes in use since start. */
  uint32_t heap_errors;    /**< Allocations from the heap that failed. */
  uint32_t pbuf_count;     /**< Number of buffers in the receive buffer pool. */
  uint32_t pbuf_used;      /**< Buffers of the pool in use. */
  uint32_t pbuf_max_used;  /**< Largest number of buffers in use since start. */
  uint32_t pbuf_errors;    /**< Allocations from the pool that failed. */
} net_memory_t;

/**
 * @brief  Read the memory use of the network stack.
 * @param  out  Receives the values.
 * @return true when the values are available: the stack was initialised and
 *         keeps memory statistics.
 */
bool net_get_memory(net_memory_t *out);

#ifdef __cplusplus
}
#endif

#endif /* NET_H */
