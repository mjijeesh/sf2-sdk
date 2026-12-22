cmake_minimum_required(VERSION 3.21)
project(smartfusion2_sdk C CXX ASM)

#include(cmake/sf2_helpers.cmake)

# Cortex-M3 architecture & Newlib-nano flags
add_library(sf2_cpu_flags INTERFACE)

target_compile_definitions(sf2_cpu_flags INTERFACE
    MSCC_NO_RELATIVE_PATHS
)

target_compile_options(sf2_cpu_flags INTERFACE
    -mcpu=cortex-m3
    -mthumb
    -mfloat-abi=soft
    -g3                     # <-- Debug info level (-g, -g1, -g2, -g3)
    -O0                     # <-- Optimization level (-O0, -O1, -O2, -O3, -Os, -Og)
    -ffunction-sections
    -fdata-sections
    -Wall
    $<$<COMPILE_LANGUAGE:ASM>:-x assembler-with-cpp>
)

target_link_options(sf2_cpu_flags INTERFACE
    -mcpu=cortex-m3
    -mthumb
    -mfloat-abi=soft
    --specs=nano.specs
    --specs=nosys.specs
    -Wl,--gc-sections
)

add_subdirectory(drivers)
add_subdirectory(bsp)

include(cmake/microchip_tools.cmake)   # <-- Must run BEFORE sf2_helpers.cmake
# Include helpers AFTER bsp so BOARD_OPENOCD_DEVICE is already set by the active board
include(cmake/sf2_helpers.cmake)

add_subdirectory(middleware)

add_subdirectory(examples)
