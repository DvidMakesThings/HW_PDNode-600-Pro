/*
 * Copyright (c) 2001-2003 Swedish Institute of Computer Science.
 * All rights reserved.
 * Portions Copyright (c) 2026 STMicroelectronics, all rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT
 * OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 *
 * This file is part of the lwIP TCP/IP stack.
 *
 * Author: Adam Dunkels <adam@sics.se>
 *
 */

/* lwIP includes. */
#include "lwip/debug.h"
#include "lwip/def.h"
#include "lwip/sys.h"
#include "lwip/mem.h"
#include "lwip/tcpip.h"


/* Initialize this module (see description in sys.h) */
void sys_init(void)
{
  /* initialize sys_arch_protect global mutex */
}

u32_t sys_now(void)
{
  return ...; /* replace with appropriate function (see sys.h) */
}

u32_t sys_jiffies(void)
{
  return ...; /* replace with appropriate function */
}

/* used in cc.h for #define LWIP_RAND() lwip_port_rand() */
u32_t lwip_port_rand(void)
{
  return (u32_t)rand(); /* replace with appropriate function */
}

sys_prot_t sys_arch_protect(void)
{
  /* acquire the global mutex */
  return ...;
}

void sys_arch_unprotect(sys_prot_t pval)
{
  /* release the global mutex */
  LWIP_UNUSED_ARG(pval);
}

void sys_arch_msleep(u32_t delay_ms)
{
  /* sleep milliseconds */
}

#if !LWIP_COMPAT_MUTEX

/* Create a new mutex*/
err_t sys_mutex_new(sys_mutex_t *mutex)
{
  /* ... */

  return ERR_OK;
}

void sys_mutex_lock(sys_mutex_t *mutex)
{
  /* ... */
}

void sys_mutex_unlock(sys_mutex_t *mutex)
{
  /* ... */
}

void sys_mutex_free(sys_mutex_t *mutex)
{
  /* ... */
}

#endif /* !LWIP_COMPAT_MUTEX */

err_t sys_sem_new(sys_sem_t *sem, u8_t initial_count)
{
  /* return ERR_MEM; */ /* if not enough memory */

  return ERR_OK;
}

void sys_sem_signal(sys_sem_t *sem)
{
  /* ... */
}

u32_t sys_arch_sem_wait(sys_sem_t *sem, u32_t timeout_ms)
{
  /* wait on semaphore */

  /* return SYS_ARCH_TIMEOUT; */ /* in case of timeout */

  /* Old versions of lwIP required us to return the time waited.
     This is not the case any more. Just returning != SYS_ARCH_TIMEOUT
     here is enough. */
  return 1;
}

void sys_sem_free(sys_sem_t *sem)
{
  /* ... */
}

err_t sys_mbox_new(sys_mbox_t *mbox, int size)
{
  /* allocate a mailbox */

  /* return ERR_MEM; */ /* if not enough memory */

  return ERR_OK;
}

void sys_mbox_post(sys_mbox_t *mbox, void *msg)
{
  /* ... */
}

err_t sys_mbox_trypost(sys_mbox_t *mbox, void *msg)
{
  /* ... */

  return ERR_OK;
}

err_t sys_mbox_trypost_fromisr(sys_mbox_t *mbox, void *msg)
{
  /* ... */
}

u32_t sys_arch_mbox_fetch(sys_mbox_t *mbox, void **msg, u32_t timeout_ms)
{
  /* ... */

  /* return SYS_ARCH_TIMEOUT; */ /* in case of timeout */
    
  /* Old versions of lwIP required us to return the time waited.
     This is not the case any more. Just returning != SYS_ARCH_TIMEOUT
     here is enough. */
  return 1;
}

u32_t sys_arch_mbox_tryfetch(sys_mbox_t *mbox, void **msg)
{
  /* ... */
  /*  return SYS_MBOX_EMPTY; */ /* in case mailbox empty */
  
  return 0; /* in case there is a message */*/
}

void sys_mbox_free(sys_mbox_t *mbox)
{
  /* ... */
}

sys_thread_t sys_thread_new(const char *name, lwip_thread_fn thread, void *arg, int stacksize, int prio)
{
  /* ... */
  return lwip_thread;
}

#if LWIP_NETCONN_SEM_PER_THREAD
sys_sem_t *sys_arch_netconn_sem_get(void)
{
  /* ... */
}

void sys_arch_netconn_sem_alloc(void)
{
  /* ... */
}

void sys_arch_netconn_sem_free(void)
{
  /* ... */
}
#endif /* LWIP_NETCONN_SEM_PER_THREAD */

#if LWIP_TCPIP_CORE_LOCKING
void sys_lock_tcpip_core(void)
{
  /* example locking the tcpip thread mutex */
  sys_mutex_lock(&lock_tcpip_core);
}

void sys_unlock_tcpip_core(void)
{
  /* example unlocking the tcpip thread mutex */
  sys_mutex_unlock(&lock_tcpip_core);
}
#endif /* LWIP_TCPIP_CORE_LOCKING */


void sys_mark_tcpip_thread(void)
{
  /* take a note of current thread ID (tcpip thread) */
  /* it is called only by tcpip thread to remember its ID */
}

void sys_check_core_locking(void)
{
#if !NO_SYS
  /* Check that the current thread ID corresponds to tcpip thread ID. */
  /* if it does not correspond then do a LWIP_ASSERT() */

  /* This function must be called only from a thread context. */
  /* Embedded systems should check we are NOT in an interrupt context here */
#endif /* !NO_SYS */
}

