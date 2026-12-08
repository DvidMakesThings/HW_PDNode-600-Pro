# PDNode-Mini - RAM budget

## Measurement logging update, 2026-12-08

The current release ELF has `.data` 520 bytes, `.bss` 259592 bytes, `.heap` 512 bytes and `.stack` 1024 bytes: **261648 bytes reserved**, ending at `0x2003FE10`. There are **480 unassigned bytes** before the boot request reservation at `0x2003FFF0`. The figures in the older sections below are historical and are not the current link budget.

The measurement service adds approximately 92 static bytes. Its worker, 64-sample queue and mutex are allocated from the existing 98304-byte FreeRTOS heap: approximately 10.1 KiB including control structures and allocation overhead. One HTTP history page temporarily consumes 1576 bytes plus allocation overhead. Graph arrays and complete CSV downloads live in the browser. Allocation failure is reported and does not block acquisition or output control. No existing heap, pool or stack was reduced.

The logger is registered as `measure-log` in the existing stack diagnostics. A combined-load board run must check its stack high-water mark and `sys.heap_min_free` with USB, networking, CAN, firmware uploads and history export. Link success does not establish runtime headroom. See [Measurement logging](19-measurement-logging.md) for the allocation breakdown and required hardware validation.

## Historical budget, 2026-12-07

State: 2026-12-07, release build of the application of firmware 1.0.0 (`release_GCC_STM32C5A3VGT6`), figures from the section table of the ELF file. Only the release configuration is built.

All figures are what the linker reserved. **None of them is a measurement of what is used at run time.** How much of the FreeRTOS heap, the pools and the stacks is used is only known after a run on the hardware; the parameters for that are listed in section 4.

## 1. Overview

SRAM: 262144 bytes at 0x20000000 (linker script of the device pack).

| Area | Address range | Bytes | Share |
|---|---|---:|---:|
| Initialised and zero-initialised data (`.data`, `.bss`) | 0x20000000 - 0x2003EFAF | 257968 | 98.4 % |
| C library heap (`.heap`, linker script `HEAP_SIZE`) | 0x2003EFB0 - 0x2003F1AF | 512 | 0.2 % |
| Main stack (`.stack`, linker script `STACK_SIZE`): start-up code and all interrupt handlers | 0x2003F1B0 - 0x2003F5AF | 1024 | 0.4 % |
| Not assigned | 0x2003F5B0 - 0x2003FFEF | 2624 | 1.0 % |
| Boot request word (not used by any image, Internal flash layout section 5) | 0x2003FFF0 - 0x2003FFFF | 16 | 0.0 % |

The size printed at the end of a build (`arm-none-eabi-size`: data 520, bss 258984) counts the C library heap and the main stack as part of `bss`; it is the first three rows together, 259504 bytes. The detailed tables of section 2 were made on 2026-12-06; since then the static data grew (task list for 24 tasks, fault recovery and protection settings; then the profile library, which makes a copy of the configuration 912 bytes (944 with the PD voltage calibration) and the record buffer 1024 bytes, and the causes of the health flags, 960 bytes; then four more TCP connections, `MEMP_NUM_TCP_PCB` 8 instead of 4).

The static data is almost completely made of memory blocks that are handed out at run time: the FreeRTOS heap, the USBX pool, the LwIP pools and heap and the task stacks are 223092 bytes, 87 percent of the static data. That the linker reports the RAM as nearly full therefore says how much was reserved for these blocks, not how much the firmware uses.


## 2. Static allocations

| Block | Bytes | Size set by | Owner |
|---|---:|---|---|
| FreeRTOS heap (`ucHeap`) | 98304 | `configTOTAL_HEAP_SIZE` in the generated `FreeRTOSConfig.h` | STM32CubeMX2 |
| USBX memory pool (`s_pool`) | 49152 | `CFG_USBX_POOL_BYTES` | `CONFIG.h` B3 |
| LwIP packet buffer pool | 31057 | `PBUF_POOL_SIZE` 20 x `PBUF_POOL_BUFSIZE` 1536 in the generated `lwipopts.h` | STM32CubeMX2 |
| Application task stacks | 28160 | `CFG_TASK_*_STACK` | `CONFIG.h` B1 |
| LwIP heap (`ram_heap`) | 16419 | `MEM_SIZE` 16384 | STM32CubeMX2 |
| Interface buffers (web server 3037, command line 1253, SNMP 972, CAN protocol 326) | 5588 | `CFG_HTTP_*`, `CFG_CLI_*`, `CFG_SNMP_PACKET_MAX` | `CONFIG.h` B3 |
| LwIP and Ethernet, other static data (DNS table 1164, mDNS 878, Ethernet interface 712, statistics 288, ...) | 4025 | LwIP options | STM32CubeMX2 |
| LwIP other pools (TCP, UDP, netconn, timers, ...) | 3594 | `MEMP_NUM_*` | STM32CubeMX2 |
| Other static data of services, drivers and C library (USB-PD ports 737, health flags and task list 376, C library 328, USB-A ports 174, SMBus 165, ...) | 3139 | - | Firmware |
| Firmware update and USB stick buffers | 3650 | `CFG_FWUP_BUFFER_BYTES`, `CFG_USB_FILE_BUFFER_BYTES`, `CFG_FWUP_USB_NAME_MAX`, `CFG_FWUP_USB_FILES_MAX` | `CONFIG.h` |
| Event log | 2780 | `CFG_SYSLOG_ENTRIES` x (`CFG_SYSLOG_TEXT_MAX` + 12) | `CONFIG.h` B3 |
| Configuration, calibration, authentication (two copies of the configuration 1200, record buffer 768, sessions, ...) | 2735 | Size of the records | Firmware |
| USB controller handles, descriptors, file system state | 2728 | Middleware | STM32CubeMX2 |
| FreeRTOS kernel data (idle and timer task stacks 1024, ready lists, ...) | 2429 | `configMINIMAL_STACK_SIZE`, `configTIMER_TASK_STACK_DEPTH` | STM32CubeMX2 |
| CAN receive queue and state | 1341 | `CFG_CAN_RX_QUEUE_LEN` | `CONFIG.h` B3 |
| Application task control blocks | 838 | 8 tasks | Firmware |
| Alignment gaps | 149 | - | Linker |
| **Sum** | **256088** | | |

### Application task stacks

All application tasks are created with static stacks, so their memory is part of the table above and not of the FreeRTOS heap.

| Task | Stack words | Bytes |
|---|---:|---:|
| Web server | 1536 | 6144 |
| USB | 1024 | 4096 |
| SNMP | 1024 | 4096 |
| Command line | 1024 | 4096 |
| Network | 768 | 3072 |
| Power | 640 | 2560 |
| CAN | 640 | 2560 |
| Supervisor | 384 | 1536 |
| **Sum** | | **28160** |

The stack sizes are estimates and have not been measured.

## 3. Memory taken from the FreeRTOS heap at run time

The following objects are created at run time by the middleware and take their memory from the 98304-byte FreeRTOS heap. The units were checked in the source of the packs.

| Consumer | Configured size | Bytes | Source |
|---|---|---:|---|
| LwIP TCP/IP thread | `TCPIP_THREAD_STACKSIZE` 2048, in words because `LWIP_FREERTOS_THREAD_STACKSIZE_IS_STACKWORDS` is 1 | 8192 | `lwipopts.h`, `sys_arch.c` of the LwIP pack |
| LwIP data worker thread | `MX_LWIP_DATA_WORKER_STACK_SIZE` 8192 bytes | 8192 | `mx_lwip.h`, `eth_interface_freertos.c` |
| LwIP link monitor thread | `MX_LWIP_LINK_MONITOR_STACK_SIZE` 1024 bytes | 1024 | `mx_lwip.h`, `eth_interface_freertos.c` |
| USBX application thread, device | `UX_DEVICE_APP_THREAD_STACK_SIZE` 1024, passed to `xTaskCreate()` unchanged, i.e. in words | 4096 | `mx_usbx_app.h`, `mx_usbx_device.c` |
| USBX application thread, host | `UX_HOST_APP_THREAD_STACK_SIZE` 1024, passed to `xTaskCreate()` unchanged, i.e. in words | 4096 | `mx_usbx_app.h`, `mx_usbx_host.c` |
| USBX host threads: enumeration, controller, storage class | 2048 bytes each (`UX_HOST_ENUM_THREAD_STACK_SIZE`, `UX_HOST_HCD_THREAD_STACK_SIZE`, `UX_HOST_CLASS_STORAGE_THREAD_STACK_SIZE`) | 6144 | `ux_user.h`; the FreeRTOS port of USBX creates threads with `xTaskCreate()` |
| USBX device class threads | `UX_THREAD_STACK_SIZE` 2048 bytes each; number not determined | - | `ux_user.h` |
| Task control blocks of these threads | not determined | - | - |
| LwIP mailboxes | TCP/IP 20, UDP receive 10, TCP receive 10, accept 10 entries each | - | `lwipopts.h` |
| Mutexes, semaphores and queues of LwIP, USBX and the thread-safe C library | not determined | - | - |
| **Sum of the stacks with a known size** | | **31744** | |

The stacks with a known size take about 32 percent of the heap. The remaining consumers are small objects (queues, semaphores, task control blocks) whose number is not known from the build. How much of the heap is in use cannot be read from the build. The firmware reports it at run time (section 4).

## 4. Measuring the real use

No stack, heap or pool is reduced on an estimate. The firmware measures the use at run time and reports it on every interface; the Diagnostics page of the web interface shows all of it.

| Quantity | Parameter | Meaning |
|---|---|---|
| FreeRTOS heap | `sys.heap_size`, `sys.heap_free`, `sys.heap_min_free` | Size, free bytes now, smallest free value since the start |
| Task stacks | `sys.task_count`, `sys.task_name.<n>`, `sys.task_stack_free.<n>`, `sys.task_supervised.<n>` | Stack that was never used since the start (FreeRTOS high-water mark), in bytes, for every task of the scheduler: application tasks and the tasks the middleware creates (LwIP, USBX, timer, idle). Read every 5 s (`CFG_STACK_SCAN_PERIOD_MS`) by the supervisor task. Up to 24 tasks |
| USBX pool | `usb.pool_size`, `usb.pool_free`, `usb.pool_min_free` | Size, free bytes now, smallest free value since the start |
| LwIP heap | `net.heap_size`, `net.heap_used`, `net.heap_max_used`, `net.heap_errors` | Size, bytes in use, largest use and failed allocations since the start |
| LwIP receive buffers | `net.pbuf_count`, `net.pbuf_used`, `net.pbuf_max_used`, `net.pbuf_errors` | Number of buffers of the pool, in use, largest use and failed allocations since the start |

What the measurement depends on:

| Setting | Where | Without it |
|---|---|---|
| `configUSE_TRACE_FACILITY` = 1 | `PDnode-Mini.ioc2` (`use_trace_facility`), generated `FreeRTOSConfig.h` | The task list holds only the tasks of the application |
| `UX_ENABLE_MEMORY_STATISTICS` | Compile definition in `firmware/cmake/firmware.cmake`; the USBX configuration of STM32CubeMX2 has no parameter for it | `usb.pool_min_free` is reported as not available |
| `LWIP_STATS`, `MEM_STATS`, `MEMP_STATS` | Defaults of the generated LwIP configuration | The `net.heap_*` and `net.pbuf_*` parameters are reported as not available |

The main stack (start-up code and interrupt handlers) has no such parameter.

Procedure: run the device for 24 hours with all interfaces in use (web page open, SNMP polled, metrics scraped, CAN traffic, USB console, one firmware upload, one USB stick update), then read the groups. A budget is sound when its minimum stays above 25 percent of the block. Not yet done: nothing has been run on the hardware.

### USB host configuration

The front connector serves one memory stick. The USBX host stack is configured for that in `PDnode-Mini.ioc2`: `UX_MAX_DEVICES` 2 (the stick and the root hub entry), `UX_MAX_ED` 8, device-only and host-only switches both off. The other host settings are the generated ones (`UX_MAX_TD` 128, `UX_MAX_ISO_TD` 1, `UX_MAX_HCD` 2, `UX_MAX_CLASSES` 2, `UX_HOST_CLASS_STORAGE_MAX_MEDIA` 2, `UX_HOST_CLASS_STORAGE_MEMORY_BUFFER_SIZE` 8192).

Memory the host stack takes from the 49152-byte USBX pool with one memory stick, calculated from the structure sizes of this build:

| Object | Calculation | Bytes |
|---|---|---:|
| Host class table | 2 x 88 | 176 |
| Device table | `UX_MAX_DEVICES` 2 x 276 | 552 |
| Host controller table | `UX_MAX_HCD` 2 x 148 | 296 |
| STM32 host controller driver and its endpoint list | 36 + `UX_MAX_ED` 8 x 72 | 612 |
| Media table of the storage class | `UX_HOST_CLASS_STORAGE_MAX_MEDIA` 2 x 9376 | 18752 |
| Storage class instance and its media buffer | 196 + 8192 | 8388 |
| Configuration, interface, three endpoints and descriptor buffers of the stick | 48 + 56 + 3 x 116 + about 600 | about 1050 |
| **Sum** | | **about 29800** |

This is 61 percent of the pool, without the block headers of the pool. With the earlier values (`UX_MAX_DEVICES` 127, `UX_MAX_ED` 80) the device table and the endpoint list alone were 40812 bytes. The figure is a calculation; the real value is `usb.pool_min_free` after a USB stick was used, which has not been measured. The threads of the host stack take their stacks from the FreeRTOS heap (section 3).

## 5. Findings

| No. | Finding | Consequence | Where to change |
|---:|---|---|---|
| 1 | 3448 bytes are not assigned. Every budget in section 2 has its own unused part, which is not known yet | The device is not out of RAM, but nothing can be added without taking it from another block | - |
| 2 | The main stack is 1024 bytes and serves all interrupt handlers (Ethernet, USB, FDCAN, I2C, XSPI, timers). Its use has not been measured | An overflow would overwrite the C library heap area below it | `STACK_SIZE` of the linker script; the 3448 unassigned bytes can be given to it |
| 3 | Closed. `UX_MAX_DEVICES` and `UX_MAX_ED` are set for one memory stick in `PDnode-Mini.ioc2`; the host stack needs about 30 KB of the 48 KB pool (section 4) | - | - |
| 4 | USB device and USB host never run at the same time, and both take their memory from the same pool | The pool only has to cover the larger of the two | `CFG_USBX_POOL_BYTES` after the measurement |
| 5 | The LwIP packet buffer pool holds 20 buffers of 1536 bytes | 31 KB; the number of buffers follows from the TCP window (3 segments) and the number of connections | `PBUF_POOL_SIZE` in STM32CubeMX2 after the measurement (LwIP statistics are enabled in the build) |
| 6 | The FreeRTOS heap is the largest block. The stacks that are known to be created on it add up to 31744 bytes (section 3); the other consumers are small objects | The heap is expected to be used to less than half, which would make it the largest possible saving. This is an estimate, not a measurement | `configTOTAL_HEAP_SIZE` in STM32CubeMX2 after `sys.heap_min_free` has been read on the hardware |

No stack, heap or pool size has been changed on the basis of these findings: without a measurement on the hardware a reduction would be a guess.

## 6. Steps after the measurement

Steps 3 and 4 are a proposal; they need the measurement and a decision.

1. Done: USB host configuration for one memory stick, memory statistics of USBX, LwIP and FreeRTOS, stack measurement of all tasks.
2. Run the procedure of section 4 and read `sys.heap_min_free`, `sys.task_stack_free`, `usb.pool_min_free`, `net.heap_max_used` and `net.pbuf_max_used`.
3. Set `configTOTAL_HEAP_SIZE`, `CFG_USBX_POOL_BYTES` and the task stacks so that each measured minimum stays above 25 percent of its block. If the estimate of finding 6 holds, a FreeRTOS heap of 49152 bytes would release 48 KB.
4. Give part of the released memory to the main stack (finding 2) and keep the rest unassigned as reserve.
