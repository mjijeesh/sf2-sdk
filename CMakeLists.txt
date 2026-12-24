# ==============================================================================
# SmartFusion2 SDK - Top-Level CMakeLists.txt
# ==============================================================================
# Root build script for the Microchip SmartFusion2 (M2Sxxx) Cortex-M3 SDK.
# Defines the shared CPU architecture/linker flags (`sf2_cpu_flags`), loads
# board support packages (BSP), drivers, middleware (SPI flash, YMODEM, LCD,
# LVGL v9), and reference examples, and wires up OpenOCD/GDB/Libero workflows.
# ==============================================================================

cmake_minimum_required(VERSION 3.21)

# Enable C, C++, and preprocessed GNU Assembly (.S) languages
project(smartfusion2_sdk C CXX ASM)



# Optional FPGA / Libero flow controls (OFF by default so C/C++ builds never require Libero)
option(SF2_ENABLE_FPGA "Enable Libero FPGA project creation and programming targets" OFF)
set(SF2_FPGA_BOARD "m2s025_creative" CACHE STRING "Board BSP containing fpga/CMakeLists.txt")
set(FPGA_DESIGN "basic" CACHE STRING "FPGA design manifest name (e.g. basic, waveshare_lcd)")
set(FPGA_BUILD_DIR "${CMAKE_BINARY_DIR}/fpga_build" CACHE STRING "Libero project build directory")
set(FPGA_CLEAN OFF CACHE BOOL "Pass CLEAN to create_design.tcl when recreating an existing project")



# ------------------------------------------------------------------------------
# 1. Shared Cortex-M3 Architecture & Newlib-Nano Flag Interface
# ------------------------------------------------------------------------------
# All firmware libraries (drivers, bsp, middleware, per-app LVGL archives, and
# application executables) link against `sf2_cpu_flags` so the entire image is
# compiled strictly for ARMv7-M Thumb-2 with garbage-collectable sections.
add_library(sf2_cpu_flags INTERFACE)

target_compile_definitions(sf2_cpu_flags INTERFACE
    # Prevents Microchip MSS headers from using fragile `../../` relative includes
    MSCC_NO_RELATIVE_PATHS
)

target_compile_options(sf2_cpu_flags INTERFACE
    -mcpu=cortex-m3         # SmartFusion2 MSS hard processor core
    -mthumb                 # Cortex-M3 executes Thumb-2 instructions exclusively
    -mfloat-abi=soft        # Software floating-point ABI (no hardware FPU on M3)
    -g3                     # Full DWARF debug symbols (stripped from .bin/.hex)
    -Os                     # Optimize for small code size to fit eSRAM / 256 KB eNVM
    -ffunction-sections     # Place every function in its own `.text.<fn>` section
    -fdata-sections         # Place every variable in its own `.data/.bss.<var>` section
    -Wall                   # Enable standard compiler warnings
    # Ensure `.S` startup and HAL files pass through the C preprocessor
    $<$<COMPILE_LANGUAGE:ASM>:-x assembler-with-cpp>
)

target_link_options(sf2_cpu_flags INTERFACE
    -mcpu=cortex-m3
    -mthumb
    -mfloat-abi=soft
    --specs=nano.specs      # Link lightweight newlib-nano C runtime
    --specs=nosys.specs     # Provide bare-metal syscall stubs (_sbrk, _write, etc.)
    -Wl,--gc-sections       # Strip all unreferenced function and data sections
)

# ------------------------------------------------------------------------------
# 2. Drivers & Board Support Package (BSP)
# ------------------------------------------------------------------------------
# `bsp` must be added BEFORE `cmake/sf2_helpers.cmake` so board-specific variables
# (`BOARD_OPENOCD_DEVICE`, `BOARD_OPENOCD_CFG`, `BOARD_FPGA_TCL`) are populated.
add_subdirectory(drivers)
add_subdirectory(bsp)


if(SF2_ENABLE_FPGA)
    set(_fpga_cmake "${CMAKE_CURRENT_SOURCE_DIR}/bsp/${SF2_FPGA_BOARD}/fpga/CMakeLists.txt")
    if(EXISTS "${_fpga_cmake}")
        add_subdirectory("bsp/${SF2_FPGA_BOARD}/fpga" sf2_fpga_${SF2_FPGA_BOARD})
    else()
        message(WARNING "SF2_ENABLE_FPGA is ON, but ${_fpga_cmake} was not found.")
    endif()
endif()


# ------------------------------------------------------------------------------
# 3. Host Tool Discovery & Build/Debug Helper Targets
# ------------------------------------------------------------------------------
# `microchip_tools.cmake` locates OpenOCD, GDB, objdump, and Libero SoC paths,
# and MUST execute before `sf2_helpers.cmake` registers custom targets.
include(cmake/microchip_tools.cmake)
include(cmake/sf2_helpers.cmake)

# ------------------------------------------------------------------------------
# 4. Middleware & Reference Examples
# ------------------------------------------------------------------------------
add_subdirectory(middleware)
add_subdirectory(examples)