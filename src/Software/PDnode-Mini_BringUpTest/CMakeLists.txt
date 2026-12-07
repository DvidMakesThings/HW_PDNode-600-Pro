cmake_minimum_required(VERSION 3.22)

if(NOT CMAKE_TOOLCHAIN_FILE AND NOT DEFINED ENV{CMAKE_TOOLCHAIN_FILE})
  set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/arm-none-eabi.cmake")
endif()

project(PDnode-Mini_BringUpTest C ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build configuration" FORCE)
endif()

# STM32C5 HAL2 drivers, DFP and CMSIS are used read-only from the main firmware project.
set(PDNM_DIR "${CMAKE_CURRENT_LIST_DIR}/../PDnode-Mini/PDnode-Mini_cmake" CACHE PATH
    "Path to the PDnode-Mini CubeMX2 project providing HAL/DFP/CMSIS sources")
get_filename_component(PDNM_DIR "${PDNM_DIR}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")
if(NOT EXISTS "${PDNM_DIR}/stm32c5xx_drivers/hal/stm32c5xx_hal.c")
  message(FATAL_ERROR "HAL sources not found under PDNM_DIR=${PDNM_DIR}")
endif()

set(HAL_DIR "${PDNM_DIR}/stm32c5xx_drivers")
set(DFP_DIR "${PDNM_DIR}/stm32c5xx_dfp")
set(CMSIS_DIR "${PDNM_DIR}/arch/cmsis/CMSIS/Core/Include")
foreach(_required IN ITEMS "${DFP_DIR}/Include/stm32c5a3xx.h" "${CMSIS_DIR}/core_cm33.h")
  if(NOT EXISTS "${_required}")
    message(FATAL_ERROR "Missing dependency: ${_required}. Set PDNM_DIR to the complete CubeMX2 project.")
  endif()
endforeach()

set(APP_SOURCES
  src/main.c
  src/board.c
  src/report.c
  src/syscalls.c
  src/usb_cdc.c
  src/i2c_bus.c
  src/tests/test_mcu.c
  src/tests/test_ext_flash.c
  src/tests/test_i2c_devices.c
  src/tests/test_eth_phy.c
  src/tests/test_signals.c
  src/tests/test_can.c
)

set(HAL_SOURCES
  ${HAL_DIR}/hal/stm32c5xx_hal.c
  ${HAL_DIR}/hal/stm32c5xx_hal_cortex.c
  ${HAL_DIR}/hal/stm32c5xx_hal_rcc.c
  ${HAL_DIR}/hal/stm32c5xx_hal_flash_itf.c
  ${HAL_DIR}/hal/stm32c5xx_hal_adc.c
  ${HAL_DIR}/hal/stm32c5xx_hal_gpio.c
  ${HAL_DIR}/hal/stm32c5xx_hal_i2c.c
  ${HAL_DIR}/hal/stm32c5xx_hal_xspi.c
  ${HAL_DIR}/hal/stm32c5xx_dlyb_core.c
  ${HAL_DIR}/hal/stm32c5xx_hal_eth.c
  ${HAL_DIR}/hal/stm32c5xx_hal_fdcan.c
  ${HAL_DIR}/hal/stm32c5xx_hal_pcd.c
  ${HAL_DIR}/hal/stm32c5xx_usb_drd_core.c
  ${HAL_DIR}/hal/stm32c5xx_hal_crs.c
  ${HAL_DIR}/utils/i2c_timing/stm32_utils_i2c.c
  ${DFP_DIR}/Source/startup_stm32c5a3xx.c
  ${DFP_DIR}/Source/Templates/system_stm32c5xx.c
)

add_executable(${PROJECT_NAME} ${APP_SOURCES} ${HAL_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
  inc
  src
  src/tests
  ${CMSIS_DIR}
  ${DFP_DIR}/Include
  ${HAL_DIR}/hal
  ${HAL_DIR}/ll
  ${HAL_DIR}/utils/i2c_timing
)

target_compile_definitions(${PROJECT_NAME} PRIVATE STM32C5A3xx)
set_target_properties(${PROJECT_NAME} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS YES SUFFIX ".elf")

set(CPU_FLAGS -mcpu=cortex-m33 -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb)

target_compile_options(${PROJECT_NAME} PRIVATE
  ${CPU_FLAGS}
  $<$<CONFIG:Debug>:-g3;-Og>
  -ffunction-sections -fdata-sections
  -Werror=implicit-function-declaration
)
set_source_files_properties(${APP_SOURCES} PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra")

target_link_options(${PROJECT_NAME} PRIVATE
  ${CPU_FLAGS}
  "-T${CMAKE_CURRENT_LIST_DIR}/linker/stm32c5a3xg_flash.ld"
  --specs=nano.specs --specs=nosys.specs
  -Wl,--gc-sections
  "-Wl,-Map=$<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.map"
  -Wl,--print-memory-usage
)
set_target_properties(${PROJECT_NAME} PROPERTIES LINK_DEPENDS
  "${CMAKE_CURRENT_LIST_DIR}/linker/stm32c5a3xg_flash.ld")

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND "${CMAKE_OBJCOPY}" -O ihex "$<TARGET_FILE:${PROJECT_NAME}>" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.hex"
  COMMAND "${CMAKE_OBJCOPY}" -O binary "$<TARGET_FILE:${PROJECT_NAME}>" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.bin"
  COMMAND "${CMAKE_SIZE}" "$<TARGET_FILE:${PROJECT_NAME}>"
  VERBATIM
)
