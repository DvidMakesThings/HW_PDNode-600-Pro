# origin-pack: generated_STMicroelectronics::thread_safe_libc@2.0.0
# file-format: 1.0.0
project(generated_STMicroelectronics_thread_safe_libc_2_0_0)
cmake_minimum_required(VERSION 3.30)
add_library(generated_STMicroelectronics_thread_safe_libc_2_0_0 INTERFACE)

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




# Include Pre_Include_Global.h globally if needed
if(CMSIS_Tcompiler STREQUAL "IAR")
    target_compile_options(generated_STMicroelectronics_thread_safe_libc_2_0_0 INTERFACE "SHELL:--preinclude $<QUOTE>${CMAKE_CURRENT_LIST_DIR}/Pre_Include_Global.h$<QUOTE>")
else()
    target_compile_options(generated_STMicroelectronics_thread_safe_libc_2_0_0 INTERFACE "SHELL:-include $<QUOTE>${CMAKE_CURRENT_LIST_DIR}/Pre_Include_Global.h$<QUOTE>")
endif()



# Enable all components in this package
if(CMSIS_ENTIRE_generated_STMicroelectronics_thread_safe_libc_2_0_0)
  list(APPEND CMSIS_COMPONENTS_LIST "Cvendor:STMicroelectronics#Cclass:Utility#Cgroup:STM32CubeMX2 Config#Csub:thread_safe_libc#Cversion:1.1.0#generated:true")
endif()

# All conditions used by this package

# condition: generated_STMicroelectronics.thread_safe_libc.2.0.0
# description: 
if((CMSIS_Dname MATCHES "STM32.*" AND CMSIS_Dvendor STREQUAL "STMicroelectronics:13"))
  set(generated_STMicroelectronics.thread_safe_libc.2.0.0 "1")
  message(DEBUG "CMSIS condition generated_STMicroelectronics.thread_safe_libc.2.0.0 enabled")
else()
  set(generated_STMicroelectronics.thread_safe_libc.2.0.0 0)
endif()


# condition: generated_STMicroelectronics.thread_safe_libc.2.0.0:ARMCC
# description: ARMlibc, usually linked by armclang compilers
if(CMSIS_Tcompiler STREQUAL "ARMCC")
  set(generated_STMicroelectronics.thread_safe_libc.2.0.0_ARMCC "1")
  message(DEBUG "CMSIS condition generated_STMicroelectronics.thread_safe_libc.2.0.0_ARMCC enabled")
else()
  set(generated_STMicroelectronics.thread_safe_libc.2.0.0_ARMCC 0)
endif()


# condition: generated_STMicroelectronics.thread_safe_libc.2.0.0:GCC
# description: nanolibc, usually linked by GCC compilers
if(CMSIS_Tcompiler STREQUAL "GCC")
  set(generated_STMicroelectronics.thread_safe_libc.2.0.0_GCC "1")
  message(DEBUG "CMSIS condition generated_STMicroelectronics.thread_safe_libc.2.0.0_GCC enabled")
else()
  set(generated_STMicroelectronics.thread_safe_libc.2.0.0_GCC 0)
endif()


# condition: generated_STMicroelectronics.thread_safe_libc.2.0.0:IAR
# description: Dlib, usually linked by IAR compilers
if(CMSIS_Tcompiler STREQUAL "IAR")
  set(generated_STMicroelectronics.thread_safe_libc.2.0.0_IAR "1")
  message(DEBUG "CMSIS condition generated_STMicroelectronics.thread_safe_libc.2.0.0_IAR enabled")
else()
  set(generated_STMicroelectronics.thread_safe_libc.2.0.0_IAR 0)
endif()


# condition: generated_STMicroelectronics.thread_safe_libc.2.0.0:ThreadSafeLibc Config
# description: selection of thread-safe locking strategy is required to use the component
set(generated_STMicroelectronics.thread_safe_libc.2.0.0_ThreadSafeLibc_Config "$<NOT:$<STREQUAL:$<FILTER:${CMSIS_COMPONENTS_LIST},INCLUDE,.*Cclass:Utility#.*Cgroup:Thread-safe libc#.*Csub:libc(#.*|$)>,>>")
message(DEBUG "CMSIS condition generated_STMicroelectronics.thread_safe_libc.2.0.0_ThreadSafeLibc_Config enabled")

# Files and components in this package
if("Cvendor:STMicroelectronics#Cclass:Utility#Cgroup:STM32CubeMX2 Config#Csub:thread_safe_libc#Cversion:1.1.0#generated:true" IN_LIST CMSIS_COMPONENTS_LIST)  # TO BE DEFINED
  message(DEBUG "Using component generated_Utility_STM32CubeMX2_Config_thread_safe_libc_1_1_0")
  target_compile_definitions(generated_STMicroelectronics_thread_safe_libc_2_0_0 INTERFACE "$<${generated_STMicroelectronics.thread_safe_libc.2.0.0_ThreadSafeLibc_Config}:-DCMSIS_USE_generated_Utility_STM32CubeMX2_Config_thread_safe_libc_1_1_0=1>")
endif()

