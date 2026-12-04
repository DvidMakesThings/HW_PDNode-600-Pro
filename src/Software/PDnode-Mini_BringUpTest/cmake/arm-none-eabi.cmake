# GNU Arm Embedded: PATH, -DARM_TOOLCHAIN_DIR, or ARM_TOOLCHAIN_DIR environment.
# The override accepts either an installation root or its bin directory.
set(CMAKE_SYSTEM_NAME      Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(ARM_TOOLCHAIN_DIR "$ENV{ARM_TOOLCHAIN_DIR}" CACHE PATH "GNU Arm installation root or bin directory")
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES ARM_TOOLCHAIN_DIR)
if(ARM_TOOLCHAIN_DIR)
  find_program(CMAKE_C_COMPILER NAMES arm-none-eabi-gcc
    PATHS "${ARM_TOOLCHAIN_DIR}/bin" "${ARM_TOOLCHAIN_DIR}" NO_DEFAULT_PATH REQUIRED)
else()
  find_program(CMAKE_C_COMPILER NAMES arm-none-eabi-gcc REQUIRED)
endif()
# Keep binary utilities from the same installation as the compiler.
get_filename_component(_arm_bin "${CMAKE_C_COMPILER}" DIRECTORY)
set(CMAKE_ASM_COMPILER "${CMAKE_C_COMPILER}")
find_program(CMAKE_OBJCOPY NAMES arm-none-eabi-objcopy PATHS "${_arm_bin}" NO_DEFAULT_PATH REQUIRED)
find_program(CMAKE_SIZE NAMES arm-none-eabi-size PATHS "${_arm_bin}" NO_DEFAULT_PATH REQUIRED)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_EXECUTABLE_SUFFIX_C   ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_ASM ".elf")
