# ==============================================================================
# PDNode-Mini - application firmware integration into the STM32CubeMX2 export
# ==============================================================================
#
# The STM32CubeMX2 project (PDnode-Mini.ioc2 -> PDnode-Mini_cmake/) stays the
# owner of clock, pin, peripheral and middleware configuration. Everything the
# application adds lives in firmware/ and is attached to the generated target
# from here. The only line needed in PDnode-Mini_cmake/CMakeLists.txt is:
#
#   include(${CMAKE_CURRENT_LIST_DIR}/../firmware/cmake/firmware.cmake)
#
# placed directly after "enable_language(C CXX ASM)", i.e. before
# cmake/components.cmake is included, because the export fixes below must run
# before the middleware packs are parsed.
# ==============================================================================

get_filename_component(PDNM_FW_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

include(${CMAKE_CURRENT_LIST_DIR}/mx2_export_fixes.cmake)

# USBX records the smallest free size of its memory pool (usb.pool_min_free).
# STM32CubeMX2 has no parameter for this option.
add_compile_definitions(UX_ENABLE_MEMORY_STATISTICS)

# ------------------------------------------------------------------------------
# Source files, grouped by layer (lowest layer last)
# ------------------------------------------------------------------------------
set(PDNM_FW_SOURCES
  # Application: start-up sequence and RTOS tasks
  ${PDNM_FW_DIR}/app/app_main.c

  # Interfaces: every one of them talks to the device through services/param
  ${PDNM_FW_DIR}/interfaces/cli/cli.c
  ${PDNM_FW_DIR}/interfaces/http/http_server.c
  ${PDNM_FW_DIR}/interfaces/http/web_assets.c
  ${PDNM_FW_DIR}/interfaces/snmp/snmp_agent.c
  ${PDNM_FW_DIR}/interfaces/can/can_proto.c

  # Services: device functions, independent of the interface that uses them
  ${PDNM_FW_DIR}/services/param/param.c
  ${PDNM_FW_DIR}/services/param/param_table.c
  ${PDNM_FW_DIR}/services/settings/settings.c
  ${PDNM_FW_DIR}/services/settings/nvm_store.c
  ${PDNM_FW_DIR}/services/identity/identity.c
  ${PDNM_FW_DIR}/services/calibration/calibration.c
  ${PDNM_FW_DIR}/services/auth/auth.c
  ${PDNM_FW_DIR}/services/auth/sha256.c
  ${PDNM_FW_DIR}/services/syslog/syslog.c
  ${PDNM_FW_DIR}/services/health/health.c
  ${PDNM_FW_DIR}/services/diag/diag.c
  ${PDNM_FW_DIR}/services/fault_recovery/fault_recovery.c
  ${PDNM_FW_DIR}/services/pd_ports/pd_ports.c
  ${PDNM_FW_DIR}/services/usba_ports/usba_ports.c
  ${PDNM_FW_DIR}/services/power_mon/power_mon.c
  ${PDNM_FW_DIR}/services/measurement_log/measurement_log.c
  ${PDNM_FW_DIR}/services/measurement_log/measurement_store.c
  ${PDNM_FW_DIR}/services/can_bus/can_bus.c
  ${PDNM_FW_DIR}/services/net/net.c
  ${PDNM_FW_DIR}/services/usb/usb_role.c
  ${PDNM_FW_DIR}/services/usb/usb_cdc.c
  ${PDNM_FW_DIR}/services/usb/usb_msc.c
  ${PDNM_FW_DIR}/services/fw_update/fw_store.c
  ${PDNM_FW_DIR}/services/fw_update/fw_update.c
  ${PDNM_FW_DIR}/services/fw_update/fw_install.c
  ${PDNM_FW_DIR}/services/fw_update/fw_boot.c

  # Drivers: one external component each, bus access through the BSP
  ${PDNM_FW_DIR}/drivers/ksz8081/ksz8081.c
  ${PDNM_FW_DIR}/drivers/w25q128jv/w25q128jv.c
  ${PDNM_FW_DIR}/drivers/mcp23017/mcp23017.c
  ${PDNM_FW_DIR}/drivers/tca9548a/tca9548a.c
  ${PDNM_FW_DIR}/drivers/mpq4242/mpq4242.c
  ${PDNM_FW_DIR}/drivers/mpq4242/mpq4242_pdo.c
  ${PDNM_FW_DIR}/drivers/pac1720/pac1720.c
  ${PDNM_FW_DIR}/drivers/pac1720/pac1720_conv.c
  ${PDNM_FW_DIR}/drivers/at24c256/at24c256.c

  # BSP: board signals and MCU peripherals on top of the generated HAL2 init
  ${PDNM_FW_DIR}/bsp/bsp_system.c
  ${PDNM_FW_DIR}/bsp/bsp_gpio.c
  ${PDNM_FW_DIR}/bsp/bsp_i2c.c
  ${PDNM_FW_DIR}/bsp/bsp_smbus.c
  ${PDNM_FW_DIR}/bsp/bsp_adc.c
  ${PDNM_FW_DIR}/bsp/bsp_can.c
  ${PDNM_FW_DIR}/bsp/bsp_can_timing.c
  ${PDNM_FW_DIR}/bsp/bsp_xspi.c
  ${PDNM_FW_DIR}/bsp/bsp_eth.c
  ${PDNM_FW_DIR}/bsp/bsp_flash.c
  ${PDNM_FW_DIR}/bsp/bsp_heartbeat.c

  # Port: glue demanded by the generated middleware code
  ${PDNM_FW_DIR}/port/mx_phy1.c
)

# Only files that exist are added, so the tree can be built while it grows.
set(_pdnm_present "")
foreach(_pdnm_src IN LISTS PDNM_FW_SOURCES)
  if(EXISTS "${_pdnm_src}")
    list(APPEND _pdnm_present "${_pdnm_src}")
  else()
    message(STATUS "PDNode-Mini: not built (missing): ${_pdnm_src}")
  endif()
endforeach()

target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${_pdnm_present})

target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC
  ${PDNM_FW_DIR}
  ${PDNM_FW_DIR}/app
  ${PDNM_FW_DIR}/interfaces/cli
  ${PDNM_FW_DIR}/interfaces/http
  ${PDNM_FW_DIR}/interfaces/snmp
  ${PDNM_FW_DIR}/interfaces/can
  ${PDNM_FW_DIR}/services/param
  ${PDNM_FW_DIR}/services/settings
  ${PDNM_FW_DIR}/services/identity
  ${PDNM_FW_DIR}/services/calibration
  ${PDNM_FW_DIR}/services/auth
  ${PDNM_FW_DIR}/services/syslog
  ${PDNM_FW_DIR}/services/health
  ${PDNM_FW_DIR}/services/diag
  ${PDNM_FW_DIR}/services/fault_recovery
  ${PDNM_FW_DIR}/services/pd_ports
  ${PDNM_FW_DIR}/services/usba_ports
  ${PDNM_FW_DIR}/services/power_mon
  ${PDNM_FW_DIR}/services/measurement_log
  ${PDNM_FW_DIR}/services/can_bus
  ${PDNM_FW_DIR}/services/net
  ${PDNM_FW_DIR}/services/usb
  ${PDNM_FW_DIR}/services/fw_update
  ${PDNM_FW_DIR}/drivers/ksz8081
  ${PDNM_FW_DIR}/drivers/w25q128jv
  ${PDNM_FW_DIR}/drivers/mcp23017
  ${PDNM_FW_DIR}/drivers/tca9548a
  ${PDNM_FW_DIR}/drivers/mpq4242
  ${PDNM_FW_DIR}/drivers/pac1720
  ${PDNM_FW_DIR}/drivers/at24c256
  ${PDNM_FW_DIR}/bsp
  ${PDNM_FW_DIR}/port
  ${CMAKE_BINARY_DIR}/pdnm_generated
)

# ------------------------------------------------------------------------------
# Web interface: embed the files of firmware/web/
#
# Every file is compressed (gzip) and converted into a list of byte values,
# which interfaces/http/web_assets.c includes as the initialiser of an array.
# The web server delivers the bytes with "Content-Encoding: gzip". The text
# @WEB_TAG@ in a file is replaced by a tag calculated from the content of all
# files: the page addresses its style sheet and scripts with the tag, so a
# browser keeps them until they change. Done with CMake commands only, so the
# build needs no further tool.
# ------------------------------------------------------------------------------
set(_pdnm_web_files index.html app.css app.js dashboard.js ports.js system.js maintenance.js diagnostics.js
    advanced.js)
set(_pdnm_web_out ${CMAKE_BINARY_DIR}/pdnm_generated)
set(_pdnm_web_all "")
foreach(_file IN LISTS _pdnm_web_files)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PDNM_FW_DIR}/web/${_file})
  file(READ ${PDNM_FW_DIR}/web/${_file} _text)
  string(APPEND _pdnm_web_all "${_file}\n${_text}")
endforeach()
string(MD5 _pdnm_web_tag "${_pdnm_web_all}")
string(SUBSTRING ${_pdnm_web_tag} 0 12 _pdnm_web_tag)
set(WEB_TAG ${_pdnm_web_tag})
file(WRITE ${_pdnm_web_out}/web_tag.inc "\"${_pdnm_web_tag}\"\n")
foreach(_file IN LISTS _pdnm_web_files)
  file(READ ${PDNM_FW_DIR}/web/${_file} _text)
  file(CONFIGURE OUTPUT ${_pdnm_web_out}/web/${_file} CONTENT "${_text}" @ONLY NEWLINE_STYLE LF)
  file(ARCHIVE_CREATE OUTPUT ${_pdnm_web_out}/web/${_file}.gz PATHS ${_pdnm_web_out}/web/${_file}
       FORMAT raw COMPRESSION GZip COMPRESSION_LEVEL 9)
  file(READ ${_pdnm_web_out}/web/${_file}.gz _hex HEX)
  string(REGEX REPLACE "(................................)" "\\1\n" _hex "${_hex}")
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _hex "${_hex}")
  string(REPLACE "." "_" _name ${_file})
  file(WRITE ${_pdnm_web_out}/web_${_name}.inc "${_hex}\n")
endforeach()
unset(_hex)
unset(_text)
unset(_pdnm_web_all)
unset(WEB_TAG)

# ------------------------------------------------------------------------------
# Link order of the C library (needed for the thread-safe libc pack)
# ------------------------------------------------------------------------------
# cmake/flags.cmake passes "-Wl,--start-group -lc -lm -Wl,--end-group" as link
# OPTIONS. CMake places link options in front of the object files, so newlib is
# searched right after crt0.o, before any project object is seen. crt0.o pulls
# exit()/atexit(), these pull libc_nano.a(libc_a-lock.o) with the dummy
# __retarget_lock_* functions, and the real implementation in
# utilities/thread_safe_libc/GCC/newlib_lock_glue.c then fails to link with
# "multiple definition of `__retarget_lock_...'".
# The four options are taken out of the link options again once the generated
# files have been processed; the GCC driver adds the C library itself (after
# the objects) and libm is requested as an ordinary library below.
function(pdnm_fix_libc_link_order)
  foreach(_prop LINK_OPTIONS INTERFACE_LINK_OPTIONS)
    get_target_property(_opts ${CMAKE_PROJECT_NAME} ${_prop})
    if(_opts)
      list(REMOVE_ITEM _opts "-Wl,--start-group" "-lc" "-lm" "-Wl,--end-group")
      set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES ${_prop} "${_opts}")
    endif()
  endforeach()
endfunction()
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL pdnm_fix_libc_link_order)
target_link_libraries(${CMAKE_PROJECT_NAME} m)

# ------------------------------------------------------------------------------
# Flash partitions: bootloader, application, test firmware
# ------------------------------------------------------------------------------
# Addresses and sizes are taken from firmware/CONFIG.h (CFG_PART_*), so the
# images are linked for the partitions the firmware works with.
file(STRINGS ${PDNM_FW_DIR}/CONFIG.h _pdnm_cfg
     REGEX "^#define[ \t]+CFG_(PART_[A-Z]+_(OFFSET|SIZE)|BOOT_INFO_OFFSET|MCU_FLASH_BASE|MCU_RAM_SIZE|BOOT_REQUEST_BYTES)[ \t]")
foreach(_pdnm_name PART_BOOT_OFFSET PART_BOOT_SIZE PART_APP_OFFSET PART_APP_SIZE PART_TEST_OFFSET PART_TEST_SIZE
                   BOOT_INFO_OFFSET MCU_FLASH_BASE MCU_RAM_SIZE BOOT_REQUEST_BYTES)
  if(NOT "${_pdnm_cfg}" MATCHES "CFG_${_pdnm_name}[ \t]+(0x[0-9A-Fa-f]+|[0-9]+)")
    message(FATAL_ERROR "PDNode-Mini: CFG_${_pdnm_name} not found in firmware/CONFIG.h")
  endif()
  set(PDNM_${_pdnm_name} ${CMAKE_MATCH_1})
endforeach()
math(EXPR PDNM_BOOT_ORG "${PDNM_MCU_FLASH_BASE} + ${PDNM_PART_BOOT_OFFSET}" OUTPUT_FORMAT HEXADECIMAL)
math(EXPR PDNM_BOOT_INFO_ORG "${PDNM_BOOT_ORG} + ${PDNM_BOOT_INFO_OFFSET}" OUTPUT_FORMAT HEXADECIMAL)
math(EXPR PDNM_APP_ORG "${PDNM_MCU_FLASH_BASE} + ${PDNM_PART_APP_OFFSET}" OUTPUT_FORMAT HEXADECIMAL)
math(EXPR PDNM_TEST_ORG "${PDNM_MCU_FLASH_BASE} + ${PDNM_PART_TEST_OFFSET}" OUTPUT_FORMAT HEXADECIMAL)
math(EXPR PDNM_RAM_LEN "${PDNM_MCU_RAM_SIZE} - ${PDNM_BOOT_REQUEST_BYTES}" OUTPUT_FORMAT HEXADECIMAL)
set(PDNM_BOOT_TARGET ${CMAKE_PROJECT_NAME}-boot)
set(PDNM_TEST_TARGET ${CMAKE_PROJECT_NAME}-test)
find_package(Python3 COMPONENTS Interpreter QUIET)

# Steps after linking the application or the test firmware:
#   raw binary without the image header section,
#   image header and update image from the binary (tools/mkimage.py),
#   image header into the section .pdnm_descriptor of the ELF file, which the
#   linker script places at the end of the partition,
#   Intel HEX file of the complete ELF file.
# The bootloader starts an image only when this header matches the image.
function(pdnm_finish_image target partition raw image hex)
  set(_out ${CMAKE_BINARY_DIR})
  get_filename_component(_base "${hex}" NAME_WLE)
  set_target_properties(${target} PROPERTIES OUTPUT_NAME "${_base}")
  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary -R .pdnm_descriptor $<TARGET_FILE:${target}> ${_out}/${raw}
    COMMAND ${Python3_EXECUTABLE} ${PDNM_FW_DIR}/tools/mkimage.py ${_out}/${raw} -o ${_out}/${image}
            --partition ${partition} --descriptor ${_out}/${_base}.descriptor --quiet
    COMMAND ${CMAKE_OBJCOPY} --update-section .pdnm_descriptor=${_out}/${_base}.descriptor
            $<TARGET_FILE:${target}>
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${target}> ${_out}/${hex}
    COMMENT "PDNode-Mini: image header, ${image} and ${hex}"
    VERBATIM)
endfunction()

# Vendor packs and STM32CubeMX2 code are compiled without diagnostics (-w):
# their warnings and deprecation notes do not concern this firmware and would
# hide the ones that do. The application keeps its stricter warning level (see
# the end of this file). GCC has no option against "#pragma message" notes, so
# a vendor file with such a note is compiled from a copy in the build folder in
# which the pragma is renamed into an unknown one; GCC ignores it (its warning
# is off with -w). Code and line numbers stay the same, so the output does not
# change. The copies follow edits of the originals at the next configuration.
function(pdnm_quiet_vendor_sources)
  # Whole-list operations only: a vendor library lists thousands of files, and
  # appending to a CMake list element by element takes quadratic time.
  string(REGEX REPLACE "([][+.*()^$?|\\])" "\\\\\\1" _fw_regex "${PDNM_FW_DIR}/")
  string(REGEX REPLACE "([][+.*()^$?|\\])" "\\\\\\1" _root_regex "${CMAKE_SOURCE_DIR}/")
  get_target_property(_pending ${CMAKE_PROJECT_NAME} LINK_LIBRARIES)
  get_target_property(_own_sources ${CMAKE_PROJECT_NAME} SOURCES)
  pdnm_quiet_sources("${_own_sources}" "${_fw_regex}")
  set(_visited)
  while(_pending)
    list(POP_FRONT _pending _lib)
    if(NOT TARGET ${_lib} OR _lib IN_LIST _visited)
      continue()
    endif()
    list(APPEND _visited ${_lib})
    get_target_property(_links ${_lib} INTERFACE_LINK_LIBRARIES)
    if(_links)
      list(APPEND _pending ${_links})
    endif()
    get_target_property(_entries ${_lib} INTERFACE_SOURCES)
    if(NOT _entries)
      continue()
    endif()
    # Entries are plain paths or "$<condition:path>". A condition can be a nested expression holding a ";"-list,
    # so the path is taken from the last fragment of such an entry; the other fragments are no source files.
    set(_paths ${_entries})
    list(TRANSFORM _paths REPLACE "^.*:(${_root_regex}[^>]*)>$" "\\1")
    list(FILTER _paths INCLUDE REGEX "\\.c$")
    set(_changed FALSE)
    foreach(_src IN LISTS _paths)
      if(NOT EXISTS "${_src}")
        continue()
      endif()
      file(READ "${_src}" _text)
      string(FIND "${_text}" "pragma message" _pragma)
      if(_pragma EQUAL -1)
        continue()
      endif()
      file(RELATIVE_PATH _rel "${CMAKE_SOURCE_DIR}" "${_src}")
      set(_copy "${CMAKE_BINARY_DIR}/pdnm_quiet/${_rel}")
      string(REGEX REPLACE "#([ \t]*)pragma([ \t]+)message" "#\\1pragma\\2pdnm_vendor_message" _text "${_text}")
      set(_old "")
      if(EXISTS "${_copy}")
        file(READ "${_copy}" _old)
      endif()
      if(NOT _old STREQUAL _text)
        file(WRITE "${_copy}" "${_text}")
      endif()
      get_filename_component(_dir "${_src}" DIRECTORY)
      set_property(SOURCE "${_copy}" PROPERTY INCLUDE_DIRECTORIES "${_dir}")
      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_src}")
      string(REPLACE "${_src}" "${_copy}" _entries "${_entries}")
      string(REPLACE "${_src}" "${_copy}" _paths "${_paths}")
      set(_changed TRUE)
    endforeach()
    if(_changed)
      set_property(TARGET ${_lib} PROPERTY INTERFACE_SOURCES "${_entries}")
    endif()
    pdnm_quiet_sources("${_paths}" "${_fw_regex}")
  endwhile()
endfunction()

# Add -w to the given source files that are not part of firmware/.
function(pdnm_quiet_sources sources fw_regex)
  set(_list ${sources})
  list(FILTER _list EXCLUDE REGEX "^\\$<")
  list(FILTER _list EXCLUDE REGEX "^${fw_regex}")
  if(_list)
    set_property(SOURCE ${_list} APPEND PROPERTY COMPILE_OPTIONS -w)
  endif()
endfunction()

# The targets are completed once the generated files have added their sources
# and options to the application target.
function(pdnm_add_partition_images)
  if(NOT CMAKE_OBJCOPY OR NOT Python3_Interpreter_FOUND)
    message(FATAL_ERROR "PDNode-Mini: objcopy and Python 3 are needed to write the image header into the images")
  endif()
  pdnm_quiet_vendor_sources()

  # Replace the generated map filename after flags.cmake has supplied it.
  get_target_property(_options ${CMAKE_PROJECT_NAME} LINK_OPTIONS)
  string(REPLACE "${CMAKE_PROJECT_NAME}.map" "${PDNM_FW_FILE_BASE}.map" _options "${_options}")
  set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES LINK_OPTIONS "${_options}")

  # Test firmware: built from the sources of the application, so both use the
  # same drivers; firmware/test/test_main.c takes the place of the
  # application layer.
  get_target_property(_sources ${CMAKE_PROJECT_NAME} SOURCES)
  add_executable(${PDNM_TEST_TARGET} ${PDNM_FW_DIR}/test/test_main.c ${_sources})
  set_target_properties(${PDNM_TEST_TARGET} PROPERTIES SUFFIX ".elf")
  foreach(_prop COMPILE_OPTIONS INCLUDE_DIRECTORIES COMPILE_DEFINITIONS LINK_OPTIONS LINK_LIBRARIES)
    get_target_property(_value ${CMAKE_PROJECT_NAME} ${_prop})
    if(_value)
      string(REPLACE "${PDNM_FW_FILE_BASE}.map" "${PDNM_TEST_FILE_BASE}.map" _value "${_value}")
      set_target_properties(${PDNM_TEST_TARGET} PROPERTIES ${_prop} "${_value}")
    endif()
  endforeach()
  set_source_files_properties(${PDNM_FW_DIR}/test/test_main.c PROPERTIES
    COMPILE_OPTIONS "-Wall;-Wextra;-Wshadow;-Wno-unused-parameter")
  target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
    -Wl,--defsym=__pdnm_rom_org=${PDNM_APP_ORG} -Wl,--defsym=__pdnm_rom_len=${PDNM_PART_APP_SIZE}
    -Wl,--defsym=__pdnm_ram_len=${PDNM_RAM_LEN})
  target_link_options(${PDNM_TEST_TARGET} PRIVATE
    -Wl,--defsym=__pdnm_rom_org=${PDNM_TEST_ORG} -Wl,--defsym=__pdnm_rom_len=${PDNM_PART_TEST_SIZE}
    -Wl,--defsym=__pdnm_ram_len=${PDNM_RAM_LEN})
  pdnm_finish_image(${CMAKE_PROJECT_NAME} app ${PDNM_FW_FILE_BASE}_raw.bin ${PDNM_FW_IMAGE_NAME} ${PDNM_FW_FILE_BASE}.hex)
  pdnm_finish_image(${PDNM_TEST_TARGET} test ${PDNM_TEST_FILE_BASE}_raw.bin ${PDNM_TEST_FILE_BASE}.bin ${PDNM_TEST_FILE_BASE}.hex)

  # Bootloader: firmware/boot/boot.c, linked with the objects of the
  # application; the linker keeps what the bootloader uses. Start-up code and
  # HAL time base of the application are left out: the bootloader has its own
  # and uses no interrupt.
  add_executable(${PDNM_BOOT_TARGET} ${PDNM_FW_DIR}/boot/boot.c
                 $<FILTER:$<TARGET_OBJECTS:${CMAKE_PROJECT_NAME}>,EXCLUDE,stm32_hal_timebase|startup_stm32>)
  add_dependencies(${PDNM_BOOT_TARGET} ${CMAKE_PROJECT_NAME})
  set_target_properties(${PDNM_BOOT_TARGET} PROPERTIES SUFFIX ".elf" OUTPUT_NAME "${PDNM_BOOT_FILE_BASE}"
                        LINK_DEPENDS ${PDNM_FW_DIR}/boot/boot.ld)
  target_include_directories(${PDNM_BOOT_TARGET} PRIVATE
                             $<TARGET_PROPERTY:${CMAKE_PROJECT_NAME},INCLUDE_DIRECTORIES>)
  target_compile_definitions(${PDNM_BOOT_TARGET} PRIVATE
                             $<TARGET_PROPERTY:${CMAKE_PROJECT_NAME},COMPILE_DEFINITIONS>)
  target_compile_options(${PDNM_BOOT_TARGET} PRIVATE
                         $<TARGET_PROPERTY:${CMAKE_PROJECT_NAME},COMPILE_OPTIONS> -Wall -Wextra -Wshadow)
  target_link_options(${PDNM_BOOT_TARGET} PRIVATE ${CPU_FLAGS} -nostartfiles --specs=nano.specs
                      --specs=nosys.specs -T${PDNM_FW_DIR}/boot/boot.ld -Wl,--gc-sections
                      -Wl,--defsym=__boot_org=${PDNM_BOOT_ORG} -Wl,--defsym=__boot_len=${PDNM_PART_BOOT_SIZE}
                      -Wl,--defsym=__boot_info_org=${PDNM_BOOT_INFO_ORG} -Wl,--defsym=__ram_len=${PDNM_RAM_LEN}
                      -Wl,-Map=${CMAKE_BINARY_DIR}/${PDNM_BOOT_FILE_BASE}.map)
  add_custom_command(TARGET ${PDNM_BOOT_TARGET} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PDNM_BOOT_TARGET}> ${CMAKE_BINARY_DIR}/${PDNM_BOOT_FILE_BASE}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PDNM_BOOT_TARGET}> ${CMAKE_BINARY_DIR}/${PDNM_BOOT_FILE_BASE}.bin
    COMMENT "PDNode-Mini: creating ${PDNM_BOOT_FILE_BASE}.hex and .bin"
    VERBATIM)

  # One file with the three partitions for the first programming through SWD.
  add_custom_target(${CMAKE_PROJECT_NAME}-images ALL
    COMMAND ${Python3_EXECUTABLE} ${PDNM_FW_DIR}/tools/mergehex.py --quiet
            -o ${CMAKE_BINARY_DIR}/PDNMINI_Production_v${PDNM_FW_VERSION_DIGITS}.hex
            ${CMAKE_BINARY_DIR}/${PDNM_BOOT_FILE_BASE}.hex ${CMAKE_BINARY_DIR}/${PDNM_FW_FILE_BASE}.hex
            ${CMAKE_BINARY_DIR}/${PDNM_TEST_FILE_BASE}.hex
    DEPENDS ${CMAKE_PROJECT_NAME} ${PDNM_BOOT_TARGET} ${PDNM_TEST_TARGET}
    COMMENT "PDNode-Mini: creating PDNMINI_Production_v${PDNM_FW_VERSION_DIGITS}.hex"
    VERBATIM)
endfunction()
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL pdnm_add_partition_images)

# ------------------------------------------------------------------------------
# Output files
# ------------------------------------------------------------------------------
# After each build the firmware is written as
#   PDNMINI_Firmware_v<major><minor><patch>.hex    Intel HEX file of the
#                                                  application partition,
#   PDNMINI_Firmware_v<major><minor><patch>.bin    update image (64-byte header
#                                                  + binary) for USB stick, web
#                                                  upload and CAN,
#   PDNMINI_Production_v<major><minor><patch>.hex  bootloader, application and
#                                                  test firmware in one file,
#   ${PDNM_FW_FILE_BASE}_raw.bin                  raw binary, input of the image.
# Version and file name are taken from firmware/CONFIG.h
# (CFG_FW_VERSION_MAJOR/MINOR/PATCH, CFG_FWUP_USB_FILE_NAME), so the name the
# build produces is the name the firmware looks for on a USB stick.
file(STRINGS ${PDNM_FW_DIR}/CONFIG.h _pdnm_cfg
     REGEX "^#define[ \t]+CFG_(FW_VERSION_(MAJOR|MINOR|PATCH)|FWUP_USB_FILE_NAME)[ \t]")
set(PDNM_FW_VERSION_DIGITS "")
foreach(_pdnm_part MAJOR MINOR PATCH)
  if(NOT "${_pdnm_cfg}" MATCHES "CFG_FW_VERSION_${_pdnm_part}[ \t]+([0-9]+)")
    message(FATAL_ERROR "PDNode-Mini: CFG_FW_VERSION_${_pdnm_part} not found in firmware/CONFIG.h")
  endif()
  set(PDNM_FW_VERSION_${_pdnm_part} ${CMAKE_MATCH_1})
  string(APPEND PDNM_FW_VERSION_DIGITS ${CMAKE_MATCH_1})
endforeach()
if(NOT "${_pdnm_cfg}" MATCHES "CFG_FWUP_USB_FILE_NAME[ \t]+\"([^\"]+)\"")
  message(FATAL_ERROR "PDNode-Mini: CFG_FWUP_USB_FILE_NAME not found in firmware/CONFIG.h")
endif()
string(REPLACE "*" "${PDNM_FW_VERSION_DIGITS}" PDNM_FW_IMAGE_NAME "${CMAKE_MATCH_1}")
get_filename_component(PDNM_FW_FILE_BASE "${PDNM_FW_IMAGE_NAME}" NAME_WLE)
set(PDNM_BOOT_FILE_BASE "PDNMINI_Bootloader_v${PDNM_FW_VERSION_DIGITS}")
set(PDNM_TEST_FILE_BASE "PDNMINI_TestFirmware_v${PDNM_FW_VERSION_DIGITS}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PDNM_FW_DIR}/CONFIG.h)
message(STATUS "PDNode-Mini: firmware ${PDNM_FW_VERSION_MAJOR}.${PDNM_FW_VERSION_MINOR}.${PDNM_FW_VERSION_PATCH}, output files ${PDNM_FW_FILE_BASE}.hex and ${PDNM_FW_IMAGE_NAME}")
unset(_pdnm_cfg)
unset(_pdnm_part)

# Application code is held to a stricter warning level than the vendor packs.
set_source_files_properties(${_pdnm_present} PROPERTIES
  COMPILE_OPTIONS "-Wall;-Wextra;-Wshadow;-Wno-unused-parameter")

unset(_pdnm_present)
unset(_pdnm_src)
