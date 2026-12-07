# origin-pack: STMicroelectronics::stm32c5xx_dfp@2.2.0
# file-format: 1.0.0
project(STMicroelectronics_stm32c5xx_dfp_2_2_0)
cmake_minimum_required(VERSION 3.30)
add_library(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE)

# List of all CMSIS properties that influence conditions for this package
if(NOT DEFINED CMSIS_Dname)
  set(CMSIS_Dname "CMSIS_Dname not set")
  message(DEBUG "CMSIS_Dname is not set to any value")
endif()

if(NOT DEFINED CMSIS_Dvendor)
  set(CMSIS_Dvendor "CMSIS_Dvendor not set")
  message(DEBUG "CMSIS_Dvendor is not set to any value")
endif()

if(NOT DEFINED CMSIS_Tcompiler)
  set(CMSIS_Tcompiler "CMSIS_Tcompiler not set")
  message(DEBUG "CMSIS_Tcompiler is not set to any value")
endif()


# Device specific defined symbols
if(CMSIS_Dname STREQUAL "STM32C531CBT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CBT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CBT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CBT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CBU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CBU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CBU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CBU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531CCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531EBU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531EBU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531EBU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531EBU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531ECU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531ECU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531ECU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531ECU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FBP3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FBP6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FBU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FBU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FBU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FBU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FCP3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FCP6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531FCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KBT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KBT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KBT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KBT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KBU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KBU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KBU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KBU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531KCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531RBT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531RBT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531RBT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531RBT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531RCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531RCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531RCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C531RCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C531xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CBT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CBT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CBT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CBT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CBU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CBU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CBU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CBU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532CCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532EBU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532EBU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532EBU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532EBU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532ECU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532ECU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532ECU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532ECU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FBP3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FBP6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FBU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FBU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FBU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FBU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FCP3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FCP6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532FCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KBT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KBT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KBT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KBT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KBU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KBU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KBU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KBU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532KCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532RBT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532RBT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532RBT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532RBT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532RCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532RCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532RCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C532RCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C532xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542CCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542CCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542CCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542CCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542CCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542CCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542CCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542CCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542ECU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542ECU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542ECU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542ECU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542FCP3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542FCP6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542FCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542FCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542FCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542FCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542KCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542KCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542KCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542KCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542KCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542KCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542KCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542KCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542RCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542RCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542RCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C542RCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C542xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CEU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551CEU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KEU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551KEU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551MCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551MCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551MCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551MCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551MET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551MET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551MET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551MET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RCT3J")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RCT3JTR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RCT6J")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RCT6JTR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RET3J")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RET3JTR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RET6J")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RET6JTR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551RET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551VCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551VCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551VCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551VCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551VET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551VET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551VET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C551VET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C551xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CEU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552CEU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KCU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KCU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KEU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552KEU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552MCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552MCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552MCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552MCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552MET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552MET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552MET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552MET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RCT3J")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RCT3JTR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RCT6J")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RCT6JTR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RET3J")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RET3JTR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RET6J")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RET6JTR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552RET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552VCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552VCT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552VCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552VCT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552VET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552VET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552VET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C552VET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C552xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562CET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562CET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562CET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562CET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562CEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562CEU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562CEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562CEU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562KET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562KET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562KET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562KET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562KEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562KEU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562KEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562KEU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562MET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562MET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562MET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562MET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562RET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562RET3J")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562RET3JTR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562RET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562RET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562RET6J")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562RET6JTR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562RET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562VET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562VET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562VET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C562VET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C562xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CEU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CEU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CGU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CGU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CGU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591CGU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KEU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KEU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KGU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KGU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KGU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591KGU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591MET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591MET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591MET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591MET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591MGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591MGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591MGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591MGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591RET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591RET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591RET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591RET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591RGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591RGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591RGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591RGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591VET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591VET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591VET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591VET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591VGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591VGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591VGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591VGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591ZET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591ZET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591ZET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591ZET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591ZGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591ZGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591ZGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C591ZGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C591xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CEU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CEU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CGU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CGU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CGU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593CGU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KEU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KEU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KGU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KGU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KGU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593KGU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593MET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593MET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593MET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593MET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593MGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593MGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593MGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593MGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593RET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593RET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593RET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593RET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593RGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593RGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593RGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593RGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593VET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593VET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593VET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593VET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593VGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593VGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593VGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593VGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593ZET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593ZET3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593ZET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593ZET6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593ZGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593ZGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593ZGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C593ZGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C593xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3CGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3CGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3CGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3CGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3CGU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3CGU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3CGU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3CGU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3KGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3KGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3KGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3KGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3KGU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3KGU3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3KGU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3KGU6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3MGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3MGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3MGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3MGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3RGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3RGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3RGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3RGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3VGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3VGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3VGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3VGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3ZGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3ZGT3TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3ZGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5A3ZGT6TR")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5A3xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1C8T3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1C8T6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1C8U3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1C8U6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1C8X3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1C8X6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CBT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CBT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CBU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CBU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CBX3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CBX6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CCX3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1CCX6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1K8T3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1K8T6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1K8U3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1K8U6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1KBT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1KBT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1KBU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1KBU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1KCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1KCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1KCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1KCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1R8T3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1R8T6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1RBT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1RBT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1RCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5J1RCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5J1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1CCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1CCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1CCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1CCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1CCX3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1CCX6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1KCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1KCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1KCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1KCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1RCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1RCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5K1RCT6U")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5K1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CGU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1CGU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KCU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KCU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KEU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KEU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KGU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1KGU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1MCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1MCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1MET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1MET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1MGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1MGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1RCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1RCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1RET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1RET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1RGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1RGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1VCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1VCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1VET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1VET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1VGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1VGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1ZCT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1ZCT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1ZET3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1ZET6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1ZGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5P1ZGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5P1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1CGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1CGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1CGU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1CGU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1KGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1KGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1KGU3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1KGU6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1MGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1MGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1RGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1RGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1VGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1VGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1ZGT3")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1ZGT6")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()

if(CMSIS_Dname STREQUAL "STM32C5Q1ZGT6U")
    target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE STM32C5Q1xx)

endif()



# Include RTE_Components.h globally if needed
if(CMSIS_Tcompiler STREQUAL "IAR")
    target_compile_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "SHELL:--preinclude $<QUOTE>${CMAKE_CURRENT_LIST_DIR}/RTE_Components.h$<QUOTE>")
else()
    target_compile_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "SHELL:-include $<QUOTE>${CMAKE_CURRENT_LIST_DIR}/RTE_Components.h$<QUOTE>")
endif()





# Enable all components in this package
if(CMSIS_ENTIRE_STMicroelectronics_stm32c5xx_dfp_2_2_0)
  list(APPEND CMSIS_COMPONENTS_LIST "Cvendor:STMicroelectronics#Cclass:Device#Cgroup:Startup#Cversion:2.2.0")
  list(APPEND CMSIS_COMPONENTS_LIST "Cvendor:STMicroelectronics#Cclass:Device#Cgroup:Startup#Cvariant:SRAM#Cversion:2.2.0")
endif()

# All conditions used by this package

# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5
# description: 
if((CMSIS_Dname MATCHES "STM32C5.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5 "$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:CMSIS#.*Cgroup:CORE(#.*|$)>,>>")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C531
# description: 
if((CMSIS_Dname MATCHES "STM32C531.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C531xB ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C531.B.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C531xB GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C531.B.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C531xB IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C531.B.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C531xC ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C531.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C531xC GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C531.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C531xC IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C531.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C531xx ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C531...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C531xx GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C531...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C531xx IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C531...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C532
# description: 
if((CMSIS_Dname MATCHES "STM32C532.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C532xB ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C532.B.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C532xB GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C532.B.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C532xB IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C532.B.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C532xC ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C532.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C532xC GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C532.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C532xC IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C532.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C532xx ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C532...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C532xx GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C532...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C532xx IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C532...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C542
# description: 
if((CMSIS_Dname MATCHES "STM32C542.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C542xC ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C542.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C542xC GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C542.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C542xC IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C542.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C551
# description: 
if((CMSIS_Dname MATCHES "STM32C551.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C551xC ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C551.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C551xC GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C551.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C551xC IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C551.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C551xE ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C551.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C551xE GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C551.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C551xE IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C551.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C551xx ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C551...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C551xx GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C551...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C551xx IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C551...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C552
# description: 
if((CMSIS_Dname MATCHES "STM32C552.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C552xC ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C552.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C552xC GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C552.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C552xC IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C552.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C552xE ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C552.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C552xE GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C552.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C552xE IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C552.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C552xx ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C552...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C552xx GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C552...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C552xx IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C552...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C562
# description: 
if((CMSIS_Dname MATCHES "STM32C562.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C562xE ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C562.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C562xE GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C562.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C562xE IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C562.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C591
# description: 
if((CMSIS_Dname MATCHES "STM32C591.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C591xE ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C591.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C591xE GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C591.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C591xE IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C591.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C591xG ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C591.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C591xG GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C591.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C591xG IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C591.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C591xx ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C591...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C591xx GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C591...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C591xx IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C591...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C593
# description: 
if((CMSIS_Dname MATCHES "STM32C593.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C593xE ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C593.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C593xE GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C593.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C593xE IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C593.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C593xG ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C593.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C593xG GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C593.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C593xG IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C593.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C593xx ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C593...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C593xx GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C593...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C593xx IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C593...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5A3
# description: 
if((CMSIS_Dname MATCHES "STM32C5A3.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5A3xG ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5A3.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5A3xG GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5A3.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5A3xG IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5A3.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1
# description: 
if((CMSIS_Dname MATCHES "STM32C5J1.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1x8 ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1.8.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1x8 GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1.8.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1x8 IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1.8.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1xB ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1.B.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1xB GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1.B.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1xB IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1.B.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1xC ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1xC GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1xC IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1xx ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1xx GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5J1xx IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5J1...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5K1
# description: 
if((CMSIS_Dname MATCHES "STM32C5K1.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5K1xC ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5K1.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5K1xC GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5K1.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5K1xC IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5K1.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1
# description: 
if((CMSIS_Dname MATCHES "STM32C5P1.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xC ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xC GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xC IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1.C.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xE ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xE GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xE IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1.E.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xG ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xG GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xG IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xx ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xx GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5P1xx IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5P1...*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_IAR 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5Q1
# description: 
if((CMSIS_Dname MATCHES "STM32C5Q1.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1 "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1 enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5Q1xG ARMCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5Q1.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "ARMCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_ARMCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_ARMCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_ARMCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5Q1xG GCC
# description: 
if(((CMSIS_Dname MATCHES "STM32C5Q1.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "GCC"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_GCC "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_GCC enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_GCC 0)
endif()


# condition: STMicroelectronics.stm32c5xx_dfp.2.2.0:STM32C5Q1xG IAR
# description: 
if(((CMSIS_Dname MATCHES "STM32C5Q1.G.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13") AND CMSIS_Tcompiler STREQUAL "IAR"))
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_IAR "1")
  message(DEBUG "CMSIS condition STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_IAR enabled")
else()
  set(STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_IAR 0)
endif()

# Files and components in this package
if("Cvendor:STMicroelectronics#Cclass:Device#Cgroup:Startup#Cversion:2.2.0" IN_LIST CMSIS_COMPONENTS_LIST)  # System Startup for STMicroelectronics STM32C5 Series
  message(DEBUG "Using component Device_Startup_2_2_0")
  target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5}:-DCMSIS_USE_Device_Startup_2_2_0=1>")
  target_include_directories(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5}:${CMAKE_CURRENT_LIST_DIR}/Include>")
  target_include_directories(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5}:${CMAKE_CURRENT_LIST_DIR}/Include/>")
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/system_stm32c5xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5}:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/system_stm32c5xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5}:${CMAKE_CURRENT_LIST_DIR}/Source/Templates/system_stm32c5xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c531xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c531xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c531xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c531xb_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c531xb_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xB_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c531xb_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c531xc_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c531xc_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xC_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c531xc_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c532xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c532xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c532xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c532xb_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c532xb_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xB_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c532xb_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c532xc_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c532xc_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xC_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c532xc_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c542xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c542xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c542xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c542xc_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c542xc_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c542xc_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c551xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c551xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c551xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c551xc_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c551xc_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xC_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c551xc_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c551xe_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c551xe_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xE_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c551xe_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c552xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c552xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c552xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c552xc_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c552xc_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xC_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c552xc_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c552xe_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c552xe_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xE_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c552xe_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c562xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c562xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c562xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c562xe_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c562xe_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c562xe_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c591xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c591xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c591xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c591xe_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c591xe_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xE_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c591xe_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c591xg_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c591xg_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xG_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c591xg_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c593xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c593xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c593xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c593xe_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c593xe_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xE_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c593xe_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c593xg_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c593xg_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xG_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c593xg_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5a3xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5a3xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c5a3xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5a3xg_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5a3xg_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5a3xg_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5j1xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5j1xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c5j1xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5j1x8_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5j1x8_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1x8_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5j1x8_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5j1xb_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5j1xb_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xB_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5j1xb_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5j1xc_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5j1xc_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xC_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5j1xc_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5k1xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5k1xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c5k1xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5k1xc_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5k1xc_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5k1xc_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5p1xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5p1xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c5p1xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5p1xc_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5p1xc_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xC_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5p1xc_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5p1xe_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5p1xe_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xE_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5p1xe_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5p1xg_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5p1xg_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xG_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5p1xg_flash.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5q1xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5q1xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c5q1xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5q1xg_flash.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5q1xg_flash.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5q1xg_flash.ld>")
  endif()
endif()

if("Cvendor:STMicroelectronics#Cclass:Device#Cgroup:Startup#Cvariant:SRAM#Cversion:2.2.0" IN_LIST CMSIS_COMPONENTS_LIST)  # System Startup for STMicroelectronics STM32C5 Series
  message(DEBUG "Using component Device_Startup_SRAM_2_2_0")
  target_compile_definitions(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5}:-DCMSIS_USE_Device_Startup_SRAM_2_2_0=1>")
  target_include_directories(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5}:${CMAKE_CURRENT_LIST_DIR}/Include>")
  target_include_directories(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5}:${CMAKE_CURRENT_LIST_DIR}/Include/>")
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/system_stm32c5xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5}:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/system_stm32c5xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5}:${CMAKE_CURRENT_LIST_DIR}/Source/Templates/system_stm32c5xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c531xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c531xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c531xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c531xx_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c531xx_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C531xx_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c531xx_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c532xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c532xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c532xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c532xx_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c532xx_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C532xx_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c532xx_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c542xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c542xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c542xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c542xc_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c542xc_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C542xC_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c542xc_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c551xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c551xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c551xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c551xx_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c551xx_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C551xx_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c551xx_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c552xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c552xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c552xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c552xx_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c552xx_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C552xx_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c552xx_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c562xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c562xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c562xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c562xe_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c562xe_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C562xE_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c562xe_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c591xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c591xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c591xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c591xx_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c591xx_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C591xx_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c591xx_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c593xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c593xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c593xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c593xx_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c593xx_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C593xx_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c593xx_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5a3xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5a3xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c5a3xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5a3xg_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5a3xg_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5A3xG_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5a3xg_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5j1xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5j1xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c5j1xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5j1xx_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5j1xx_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5J1xx_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5j1xx_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5k1xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5k1xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c5k1xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5k1xc_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5k1xc_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5K1xC_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5k1xc_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5p1xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5p1xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c5p1xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5p1xx_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5p1xx_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5P1xx_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5p1xx_sram.ld>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5q1xx.c)
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1}>:${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/startup_stm32c5q1xx.c>")
  else()
    target_sources(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1}>:${CMAKE_CURRENT_LIST_DIR}/Source/startup_stm32c5q1xx.c>")
  endif()
  if(EXISTS ${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5q1xg_sram.ld)
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_GCC}>:-T${CMSIS_RTE_FOLDER}/Device/${CMSIS_Dname}/stm32c5q1xg_sram.ld>")
  else()
    target_link_options(STMicroelectronics_stm32c5xx_dfp_2_2_0 INTERFACE "$<$<AND:${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5},${STMicroelectronics.stm32c5xx_dfp.2.2.0_STM32C5Q1xG_GCC}>:-T${CMAKE_CURRENT_LIST_DIR}/Source/Templates/gcc/linker/stm32c5q1xg_sram.ld>")
  endif()
endif()

