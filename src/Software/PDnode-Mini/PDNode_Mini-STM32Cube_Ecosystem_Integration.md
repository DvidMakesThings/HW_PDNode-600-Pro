# **PDNode-Mini - STM32Cube Ecosystem Integration**

## **1. Overview**

PDNode-Mini was developed as part of the STM32Cube Innovation Challenge, utilizing the STM32C5 microcontroller family and the STM32Cube software ecosystem as the foundation of its embedded firmware.

The initial firmware development was performed using STM32CubeMX2, covering MCU resource allocation, clock configuration, peripheral initialization, middleware integration and generation of the CMake-based firmware project.

The generated software foundation is extended by a custom application architecture implementing the device-specific functionality of PDNode-Mini.

## **2. STM32CubeMX2 project configuration**

The STM32CubeMX2 project file, `PDnode-Mini.ioc2`, contains the MCU configuration, peripheral resource allocation and software component definitions.

| Configuration        | Description                |
| -------------------- | -------------------------- |
| Microcontroller      | STM32C5A3VGT6              |
| Hardware revision    | 1.0.0                      |
| Configuration tool   | STM32CubeMX2               |
| Hardware abstraction | STM32C5 HAL2               |
| Operating system     | FreeRTOS                   |
| Build system         | CMake                      |
| Compiler             | GNU Arm Embedded Toolchain |
| Debug interface      | Serial Wire Debug (SWD)    |
| System clock         | 144MHz                     |
| HAL timebase         | TIM1                       |
| RTOS timebase        | SysTick                    |

The STM32CubeMX2 configuration establishes the initial hardware and software resource definitions required by the application.

## **3. Peripheral configuration**

The following MCU peripherals were configured and integrated into the initial firmware project using STM32CubeMX2.

| Peripheral   | Application                                               |
| ------------ | --------------------------------------------------------- |
| RCC          | System and peripheral clock configuration                 |
| GPIO         | Board-level digital signals                               |
| NVIC         | Interrupt configuration and priority management           |
| ADC1         | Internal measurement resources                            |
| ADC3         | Board-level analog measurements                           |
| I2C1         | PD controllers, GPIO expander, I2C multiplexer and EEPROM |
| I2C2         | SMBus communication with PAC1720                          |
| ETH1         | Ethernet MAC and RMII communication                       |
| FDCAN1       | Classic CAN and CAN FD communication                      |
| XSPI1        | External firmware storage                                 |
| USB DRD FS   | USB Device and Host communication                         |
| TIM1         | HAL timebase                                              |
| TIM2         | Heartbeat PWM output                                      |
| CRS          | USB clock synchronization and automatic trimming          |
| CRC          | Data integrity verification                               |
| IWDG         | Independent watchdog                                      |
| RNG          | Hardware random number generation                         |
| FLASH        | Internal flash memory operations                          |
| ICACHE       | Instruction cache                                         |
| Cortex MPU   | Memory protection configuration                           |
| Cortex Debug | Debug interface configuration                             |

The generated peripheral initialization functions provide the basis for the custom board support package and hardware drivers.

Application-specific GPIO handling, peripheral operating parameters and runtime configuration are implemented in the application firmware where appropriate.

## **4. STM32Cube software components**

The firmware integrates software components distributed through the STM32Cube ecosystem.

The following package versions are recorded in the STM32CubeMX2 project configuration.

| Software package               | Version | Application                                   |
| ------------------------------ | ------- | --------------------------------------------- |
| STM32C5 Device Family Pack     | 2.1.0   | MCU definitions, startup and system resources |
| STM32C5 HAL Drivers            | 2.1.0   | MCU peripheral abstraction                    |
| CMSIS                          | 6.3.0   | Cortex processor and system interfaces        |
| FreeRTOS                       | 2.2.0   | Real-time operating system integration        |
| LwIP                           | 2.5.1   | Ethernet TCP/IP networking                    |
| USBX                           | 2.3.0   | USB Device and Host communication             |
| FileX                          | 2.3.0   | USB mass-storage filesystem access            |
| Thread-safe libc               | 2.1.2   | Thread-safe standard library integration      |
| Syscalls                       | 2.0.0   | Standard library system call integration      |
| STM32CubeMX2 STM32C5 templates | 2.1.0   | Project and initialization code generation    |

The listed versions identify the STM32Cube software packages rather than necessarily the upstream middleware release versions.

## **5. Middleware integration**

### **5.1. FreeRTOS**

FreeRTOS provides the execution environment for concurrent hardware monitoring, communication services, configuration management and system supervision.

The initial operating system configuration was established through STM32CubeMX2.

| Parameter                          | Configuration |
| ---------------------------------- | ------------- |
| Heap implementation                | Heap_4        |
| Heap allocation                    | 96KiB         |
| Static allocation                  | Enabled       |
| Dynamic allocation                 | Enabled       |
| FPU support                        | Enabled       |
| Stack overflow detection           | Level 2       |
| Malloc failed hook                 | Enabled       |
| Stream buffers                     | Enabled       |
| Maximum syscall interrupt priority | 5             |
| Timebase                           | SysTick       |

The application-specific tasks, synchronization mechanisms and hardware monitoring services extend the generated FreeRTOS configuration.

### **5.2. LwIP**

The Ethernet networking subsystem is based on the STM32Cube LwIP software package.

STM32CubeMX2 provides the initial network stack configuration, Ethernet interface integration and FreeRTOS operating environment.

The configured networking capabilities include:

- IPv4 networking.
- TCP and UDP communication.
- Socket API.
- Netconn API.
- DHCP.
- DNS.
- ICMP.
- mDNS integration.

The embedded web server, management API, SNMP agent and Prometheus metrics service are application-specific extensions of the networking foundation.

### **5.3. USBX**

USB communication is based on the STM32Cube USBX middleware package.

| USB configuration    | Application                       |
| -------------------- | --------------------------------- |
| USB Device           | Management USB-C interface        |
| CDC ACM              | Serial management and automation  |
| USB Host             | Management USB-A interface        |
| MSC                  | USB mass-storage communication    |
| FreeRTOS integration | Concurrent USB operation          |
| Device descriptors   | PDNode-Mini device identification |

The generated USBX configuration is extended by application-specific USB role management, communication handling and firmware update functionality.

### **5.4. FileX**

FileX provides filesystem access for USB mass-storage devices connected to the management USB-A interface.

The middleware is integrated through STM32CubeMX2 and extended by the application-specific storage interface and firmware update services.

### **5.5. Thread-safe standard library**

The STM32Cube thread-safe libc and syscall components provide standard library integration within the FreeRTOS execution environment.

## **6. Generated firmware foundation**

The STM32CubeMX2 CMake export provides the initial firmware project structure, MCU startup resources, peripheral initialization, middleware configuration and build integration.

Representative generated files include:

| Generated file             | Purpose                          |
| -------------------------- | -------------------------------- |
| `mx_system.c`              | System initialization            |
| `mx_rcc.c`                 | Clock initialization             |
| `mx_cortex_nvic.c`         | Interrupt configuration          |
| `mx_gpio_default.c`        | Initial GPIO configuration       |
| `mx_adc1.c`                | ADC1 initialization              |
| `mx_adc3.c`                | ADC3 initialization              |
| `mx_i2c1.c`                | I2C1 initialization              |
| `mx_i2c2.c`                | I2C2 initialization              |
| `mx_eth1.c`                | Ethernet MAC initialization      |
| `mx_fdcan1.c`              | FDCAN initialization             |
| `mx_xspi1.c`               | XSPI initialization              |
| `mx_usb_drd_fs.c`          | USB peripheral initialization    |
| `mx_tim1.c`                | HAL timebase initialization      |
| `mx_tim2.c`                | PWM timer initialization         |
| `mx_crs.c`                 | Clock recovery configuration     |
| `mx_crc.c`                 | CRC initialization               |
| `mx_iwdg.c`                | Watchdog initialization          |
| `mx_rng.c`                 | RNG initialization               |
| `mx_flash.c`               | Internal flash configuration     |
| `FreeRTOSConfig.h`         | RTOS configuration               |
| `lwipopts.h`               | LwIP configuration               |
| `ux_user.h`                | USBX configuration               |
| `fx_user.h`                | FileX configuration              |
| `mx_freertos_app.c`        | FreeRTOS application integration |
| `mx_lwip.c`                | LwIP initialization              |
| `mx_usbx_device.c`         | USB Device integration           |
| `mx_usbx_host.c`           | USB Host integration             |
| `mx_usbx_device_cdc_acm.c` | CDC ACM integration              |
| `mx_usbx_host_msc.c`       | MSC integration                  |
| `mx_filex_app.c`           | FileX application integration    |

These generated resources form a substantial part of the low-level firmware infrastructure.

## **7. Firmware architecture and project organization**

The firmware separates the STM32Cube-generated software foundation from the custom PDNode-Mini application implementation.

```
PDnode-Mini/
|
|-- PDnode-Mini.ioc2
|
|-- PDnode-Mini_cmake/
|   |-- arch/
|   |-- cmake/
|   |-- generated/
|   |   |-- hal/
|   |   |-- middleware/
|   |   `-- utilities/
|   |-- middleware/
|   |-- stm32c5xx_dfp/
|   |-- stm32c5xx_drivers/
|   |-- user_modifiable/
|   |-- utilities/
|   |-- CMakeLists.txt
|   |-- CMakePresets.json
|   |-- main.c
|   `-- main.h
|
`-- firmware/
    |-- app/                  start-up sequence and RTOS tasks
    |-- interfaces/
    |   |-- can/              CAN protocol
    |   |-- cli/              USB CDC command line
    |   |-- http/             web server, JSON API, Prometheus endpoint, embedded page
    |   `-- snmp/             SNMP agent
    |-- services/
    |   |-- auth/             password protection, sessions, SHA-256
    |   |-- calibration/
    |   |-- can_bus/          CAN supply, termination, bit rates, bus supervision
    |   |-- diag/             register read-out for diagnostics
    |   |-- fault_recovery/   fault recovery policy of the output ports
    |   |-- fw_update/        reception, image store, installation request, image
    |   |                     validation and installation used by the bootloader
    |   |-- health/           health flags, fault history, task supervision
    |   |-- identity/         factory information
    |   |-- net/              LwIP and Ethernet bring-up, mDNS
    |   |-- param/            parameter registry shared by all interfaces
    |   |-- pd_ports/         USB-C PD ports and power profiles
    |   |-- power_mon/        supply measurements, analog multiplexer
    |   |-- settings/         configuration and EEPROM record storage
    |   |-- syslog/           event log
    |   |-- usb/              role switching, CDC ACM, memory stick
    |   `-- usba_ports/       USB-A ports and PAC1720 monitoring
    |-- drivers/
    |   |-- at24c256/
    |   |-- ksz8081/
    |   |-- mcp23017/
    |   |-- mpq4242/          mpq4242.c, mpq4242_pdo.c
    |   |-- pac1720/          pac1720.c, pac1720_conv.c
    |   |-- tca9548a/
    |   `-- w25q128jv/
    |-- bsp/                  bsp_adc, bsp_can, bsp_can_timing, bsp_flash, bsp_gpio,
    |                         bsp_heartbeat, bsp_i2c, bsp_smbus, bsp_system, bsp_xspi
    |-- port/                 PHY binding required by the generated LwIP code
    |-- boot/                 bootloader: start-up code, linker script
    |-- test/                 hardware test firmware
    |-- cmake/                firmware.cmake, mx2_export_fixes.cmake
    |-- web/                  files of the embedded web interface: frame, style sheet,
    |                         core script and one script per page
    |-- tools/                build.py, mkimage.py, mergehex.py, gen_param_reference.py,
    |                         check_style.py
    |-- tests/
    |   `-- host/             PC-side tests
    |-- docs/                 technical documentation
    `-- CONFIG.h
```

The STM32CubeMX2 project remains the source of the generated MCU resource configuration.

The custom firmware is integrated into the generated CMake target through the dedicated application build configuration.

This separation allows application development to continue independently of the generated initialization code and supports subsequent STM32CubeMX2 configuration changes.

## **8. Custom application development**

While the STM32Cube ecosystem provides the MCU-level software infrastructure, the functional behavior of PDNode-Mini is implemented through dedicated application software.

| Software layer           | Responsibility                                     |
| ------------------------ | -------------------------------------------------- |
| Board support package    | Board-specific MCU peripheral access               |
| Hardware drivers         | External component communication and control       |
| Measurement services     | Continuous hardware telemetry acquisition          |
| Configuration services   | Persistent configuration and calibration           |
| Application API          | Centralized device control and shared system state |
| Communication interfaces | Web UI, CAN, USB CDC, SNMP and Prometheus          |
| Firmware update services | Firmware staging, validation and installation      |
| System supervision       | Hardware health, diagnostics and fault management  |

Custom external component drivers include:

- MPQ4242 USB-PD controller.
- TCA9548 I2C multiplexer.
- MCP23017 GPIO expander.
- PAC1720 voltage and current monitor.
- KSZ8081 Ethernet PHY.
- AT24C256 EEPROM.
- W25Q128JV external flash.

These drivers utilize the STM32C5 HAL2 peripheral interfaces and operate within the FreeRTOS application environment.

## **9. Development workflow**

The firmware development process combines graphical MCU configuration with conventional embedded software development.

1. Hardware resource allocation based on the released schematic.
2. MCU pin assignment and clock configuration in STM32CubeMX2.
3. Peripheral configuration and interrupt allocation.
4. Selection and integration of STM32Cube software packages.
5. Generation of the initial CMake firmware project.
6. Development of board-specific hardware interfaces.
7. Implementation of external component drivers.
8. Implementation of application services and centralized hardware control.
9. Integration of communication interfaces and management functionality.
10. Functional verification and hardware validation.

This workflow establishes the STM32Cube ecosystem as the foundation of the firmware while allowing direct control over application-specific implementation.

## **10. STM32CubeMX2 integration adjustments**

During development, several adjustments were required to accommodate the application architecture and resolve issues encountered in the generated project.

These adjustments include middleware configuration corrections, CMake integration changes and application-specific peripheral initialization.

The project maintains a dedicated CMake integration file:

`firmware/cmake/mx2_export_fixes.cmake`

This file documents and applies corrections to the generated project, including:

| Area                    | Adjustment                                                                           |
| ----------------------- | ------------------------------------------------------------------------------------ |
| FileX                   | Correction of the custom filesystem driver path in the generated CMake configuration |
| USBX                    | Correction of conflicting Host-only and Device-only configuration definitions        |
| Application integration | Integration of custom firmware sources into the generated build system               |

The corrections are maintained separately from the application functionality and are designed to be reapplied following code generation where necessary.

This approach retains the benefits of the STM32Cube-generated software infrastructure while accommodating the specific requirements of the hardware.

## **11. Supporting project artifacts**

The following artifacts document the practical utilization of the STM32Cube ecosystem.

| Artifact                                | Evidence                                           |
| --------------------------------------- | -------------------------------------------------- |
| `PDnode-Mini.ioc2`                      | MCU, peripheral and middleware configuration       |
| `PDnode-Mini_cmake/`                    | STM32CubeMX2-generated firmware project            |
| `generated/hal/`                        | Generated peripheral initialization                |
| `generated/middleware/`                 | Generated middleware integration                   |
| `stm32c5xx_drivers/`                    | STM32C5 HAL2 software foundation                   |
| `stm32c5xx_dfp/`                        | STM32C5 device support resources                   |
| `middleware/`                           | Integrated STM32Cube middleware                    |
| `firmware/cmake/firmware.cmake`         | Application integration into the generated project |
| `firmware/cmake/mx2_export_fixes.cmake` | Documented integration corrections                 |
| `firmware/`                             | Custom PDNode-Mini application implementation      |

## **12. Conclusion**

The STM32Cube ecosystem is an integral part of the PDNode-Mini firmware architecture rather than an isolated component of the development process.

STM32CubeMX2 was used to establish the initial MCU configuration, peripheral initialization, middleware integration and build infrastructure. STM32C5 HAL2, FreeRTOS, LwIP, USBX, FileX and supporting software components provide the underlying execution and communication environment.

The custom firmware extends this foundation to implement a complete intelligent USB-PD power distribution unit, demonstrating the practical integration of the STM32C5 microcontroller and STM32Cube ecosystem within a dedicated hardware design.