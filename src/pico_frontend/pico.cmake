# Included before project(): desktop and MCU compilers need separate build trees.
set(PICO_FRONTEND_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
if(WIN32)
    set(USERHOME "$ENV{USERPROFILE}")
else()
    set(USERHOME "$ENV{HOME}")
endif()
if(EXISTS "${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake")
    include("${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake")
endif()
set(PICO_BOARD custom_rp2350b CACHE STRING "Board type")
set(PICO_BOARD_HEADER_DIRS "${PICO_FRONTEND_DIR}/boards")
include("${PICO_FRONTEND_DIR}/pico_sdk_import.cmake")
project(space_invaders_pico LANGUAGES C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
pico_sdk_init()

set(rom_file "${PROJECT_SOURCE_DIR}/src/win_frontend/rom/invaders.rom")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${rom_file}")
file(SIZE "${rom_file}" rom_size)
if(NOT rom_size EQUAL 8192)
    message(FATAL_ERROR "Expected an 8192-byte Space Invaders ROM")
endif()
file(READ "${rom_file}" rom_hex HEX)
string(REGEX REPLACE "([0-9a-fA-F][0-9a-fA-F])" "0x\\1," rom_bytes "${rom_hex}")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/invaders_rom.h"
    "#pragma once\n#include <cstdint>\ninline constexpr uint8_t invaders_rom[] = {${rom_bytes}};\n")

add_executable(space_invaders_pico
    "${PICO_FRONTEND_DIR}/main.cpp"
    "${PICO_FRONTEND_DIR}/emulator.cpp"
    "${PICO_FRONTEND_DIR}/video.cpp"
    src/space_invaders/cpu8080.cpp
    src/space_invaders/io.cpp
    src/space_invaders/interrupt.cpp)
target_include_directories(space_invaders_pico PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_definitions(space_invaders_pico PRIVATE I8080_EMBEDDED=1)
target_link_libraries(space_invaders_pico PRIVATE pico_stdlib pico_multicore hardware_dma pico_sync)
pico_enable_stdio_usb(space_invaders_pico 1)
pico_enable_stdio_uart(space_invaders_pico 0)
pico_add_extra_outputs(space_invaders_pico)
