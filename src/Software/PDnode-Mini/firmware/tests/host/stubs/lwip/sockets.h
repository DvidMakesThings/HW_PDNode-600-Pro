/**
 * @file    sockets.h
 * @brief   Stand-in for the LwIP socket header in the PC-side tests. Only the
 *          declarations used by the firmware sources under test are present;
 *          the test programs implement the functions.
 */

#ifndef LWIP_SOCKETS_H
#define LWIP_SOCKETS_H

#include <stddef.h>
#include <stdint.h>

/** Length of a socket address. */
typedef unsigned socklen_t;

/** IPv4 address. */
struct in_addr
{
  uint32_t s_addr; /**< Address in network byte order. */
};

/** Socket address of any family; the tests do not look at the content. */
struct sockaddr
{
  int x; /**< Placeholder member. */
};

/** IPv4 socket address. */
struct sockaddr_in
{
  int sin_family;          /**< Address family, AF_INET. */
  uint16_t sin_port;       /**< Port number. */
  struct in_addr sin_addr; /**< IPv4 address. */
};

/** Time interval of the socket timeout options. */
struct timeval
{
  long tv_sec;  /**< Seconds. */
  long tv_usec; /**< Microseconds. */
};

#define AF_INET      2  /**< Address family IPv4. */
#define SOCK_STREAM  1  /**< Socket type TCP. */
#define SOCK_DGRAM   2  /**< Socket type UDP. */
#define INADDR_ANY   0  /**< Bind address "every local address". */
#define SOL_SOCKET   1  /**< Option level of the socket options. */
#define SO_RCVTIMEO  1  /**< Socket option: receive timeout. */
#define SO_SNDTIMEO  2  /**< Socket option: send timeout. */
#define SHUT_WR      1  /**< Shutdown direction: sending. */

/**
 * @brief  Convert a 16-bit value from host to network byte order. The tests
 *         never put the value on a network, so it is returned unchanged.
 * @param  v  Value in host byte order.
 * @return The same value.
 */
static inline uint16_t lwip_htons(uint16_t v)
{
  return v;
}

/**
 * @brief  Create a socket.
 * @param  a  Address family.
 * @param  b  Socket type.
 * @param  c  Protocol.
 * @return Socket descriptor, -1 on failure.
 */
int lwip_socket(int a, int b, int c);

/**
 * @brief  Bind a socket to a local address.
 * @param  s  Socket descriptor.
 * @param  a  Local address.
 * @param  l  Size of the address in bytes.
 * @return 0 on success, -1 on failure.
 */
int lwip_bind(int s, struct sockaddr *a, unsigned l);

/**
 * @brief  Close a socket.
 * @param  s  Socket descriptor.
 * @return 0 on success, -1 on failure.
 */
int lwip_close(int s);

/**
 * @brief  Put a TCP socket into the listening state.
 * @param  s  Socket descriptor.
 * @param  n  Length of the queue of pending connections.
 * @return 0 on success, -1 on failure.
 */
int lwip_listen(int s, int n);

/**
 * @brief  Accept a connection on a listening socket.
 * @param  s  Socket descriptor of the listening socket.
 * @param  a  Receives the address of the peer; may be NULL.
 * @param  l  Size of the address buffer, receives the size of the address; may be NULL.
 * @return Socket descriptor of the connection, -1 when there is none.
 */
int lwip_accept(int s, void *a, void *l);

/**
 * @brief  Shut down one or both directions of a connection.
 * @param  s  Socket descriptor.
 * @param  h  Direction, for example SHUT_WR.
 * @return 0 on success, -1 on failure.
 */
int lwip_shutdown(int s, int h);

/**
 * @brief  Set a socket option.
 * @param  s  Socket descriptor.
 * @param  l  Option level, for example SOL_SOCKET.
 * @param  o  Option name, for example SO_RCVTIMEO.
 * @param  v  Option value.
 * @param  n  Size of the option value in bytes.
 * @return 0 on success, -1 on failure.
 */
int lwip_setsockopt(int s, int l, int o, const void *v, unsigned n);

/**
 * @brief  Receive data from a connected socket.
 * @param  s  Socket descriptor.
 * @param  b  Receives the data.
 * @param  l  Size of the buffer in bytes.
 * @param  f  Flags.
 * @return Number of bytes received, 0 when the peer closed the connection, -1 on failure.
 */
int lwip_recv(int s, void *b, size_t l, int f);

/**
 * @brief  Send data on a connected socket.
 * @param  s  Socket descriptor.
 * @param  b  Data to send.
 * @param  l  Number of bytes.
 * @param  f  Flags.
 * @return Number of bytes sent, -1 on failure.
 */
int lwip_send(int s, const void *b, size_t l, int f);

/**
 * @brief  Receive a datagram.
 * @param  s   Socket descriptor.
 * @param  b   Receives the datagram.
 * @param  l   Size of the buffer in bytes.
 * @param  f   Flags.
 * @param  a   Receives the address of the sender.
 * @param  al  Size of the address buffer, receives the size of the address.
 * @return Number of bytes received, -1 on failure.
 */
int lwip_recvfrom(int s, void *b, size_t l, int f, struct sockaddr *a, socklen_t *al);

/**
 * @brief  Send a datagram.
 * @param  s   Socket descriptor.
 * @param  b   Datagram to send.
 * @param  l   Number of bytes.
 * @param  f   Flags.
 * @param  a   Address of the receiver.
 * @param  al  Size of the address in bytes.
 * @return Number of bytes sent, -1 on failure.
 */
int lwip_sendto(int s, const void *b, size_t l, int f, struct sockaddr *a, socklen_t al);

#endif /* LWIP_SOCKETS_H */
