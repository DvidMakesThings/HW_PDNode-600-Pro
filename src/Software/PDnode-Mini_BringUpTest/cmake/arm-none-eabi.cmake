# Minimal GNU Arm Embedded toolchain file. arm-none-eabi-* must be on PATH
# (or pass -DARM_TOOLCHAIN_DIR=<dir containing the binaries>).
set(CMAKE_SYSTEM_NAME      Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

if(DEFINED ARM_TOOLCHAIN_DIR)
  set(_tc_prefix "${ARM_TOOLCHAIN_DIR}/arm-none-eabi-")
else()
  set(_tc_prefix "arm-none-eabi-")
endif()

set(CMAKE_C_COMPILER   ${_tc_prefix}gcc)
set(CMAKE_ASM_COMPILER ${_tc_prefix}gcc)
set(CMAKE_OBJCOPY      ${_tc_prefix}objcopy)
set(CMAKE_SIZE         ${_tc_prefix}size)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_EXECUTABLE_SUFFIX_C   ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_ASM ".elf")
