/**
 * @file    hostmem.h
 * @brief   Redirection of memcpy() for the PC-side firmware update test.
 *
 * run_tests.py passes this header with the compiler option -include to every
 * source file of the "fw" test. The firmware update code reads the running
 * firmware through addresses of the MCU flash, which do not exist on the PC.
 * With this header every memcpy() call goes to host_memcpy(), which test_fw.c
 * implements and which maps these addresses to the simulated MCU flash.
 */

#ifndef HOSTMEM_H
#define HOSTMEM_H

#include <string.h>
#include <stddef.h>

/**
 * @brief  Copy memory; a source address inside the MCU flash address range is
 *         read from the simulated MCU flash of the test.
 * @param  d  Destination.
 * @param  s  Source, a PC address or an MCU flash address.
 * @param  n  Number of bytes.
 * @return The destination pointer.
 */
void *host_memcpy(void *d, const void *s, size_t n);

/** Replaces memcpy() in every source file compiled after this header. */
#define memcpy(d, s, n) host_memcpy((d), (s), (n))

#endif /* HOSTMEM_H */
