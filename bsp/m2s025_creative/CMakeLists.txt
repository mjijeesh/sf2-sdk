# ==============================================================================
# SmartFusion2 SDK - M2S025 Creative Board BSP (bsp/m2s025_creative/CMakeLists.txt)
# ==============================================================================
# Configures board initialization (`bsp_m2s025_creative.c`), Libero MSS clock/DDR
# configuration (`sys_config.c`), OpenOCD M2S025 device parameters, Libero FPGA
# TCL entry point, and memory-profile linker scripts (`envm` vs. `esram`).
# ==============================================================================

# ------------------------------------------------------------------------------
# 1. Board Implementation & Libero System Configuration Sources
# ------------------------------------------------------------------------------
target_sources(bsp PRIVATE
    bsp_m2s025_creative.c
    drivers_config/sys_config/sys_config.c
)

# Expose `board_config.h` and Libero-generated `sys_config_mss_clocks.h`
target_include_directories(bsp_config INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers_config
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers_config/sys_config
)

# ------------------------------------------------------------------------------
# 2. OpenOCD & Libero FPGA Metadata for `cmake/sf2_helpers.cmake`
# ------------------------------------------------------------------------------
set(BOARD_OPENOCD_CFG    "board/microsemi-cortex-m3.cfg"
    CACHE STRING   "OpenOCD board config for Future Electronics M2S025 Creative Board" FORCE)

set(BOARD_OPENOCD_DEVICE "M2S025"
    CACHE STRING   "SmartFusion2 die variant (256 KB eNVM / 64 KB eSRAM)" FORCE)

set(BOARD_FPGA_TCL       "${CMAKE_CURRENT_SOURCE_DIR}/fpga/create_design.tcl"
    CACHE FILEPATH "Top-level Libero SoC TCL script for m2s025_creative" FORCE)

# ------------------------------------------------------------------------------
# 3. Memory Profile Linker Script Selection
# ------------------------------------------------------------------------------
# - `envm`  : Code/rodata execute from non-volatile eNVM (256 KB); data/bss in eSRAM (64 KB).
# - `esram` : Fast RAM-only debug build where both code and data reside in 64 KB eSRAM.
if(LINKER_TARGET STREQUAL "envm")
    set(LD_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/debug-in-microsemi-smartfusion2-envm.ld")
else()
    set(LD_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/debug-in-microsemi-smartfusion2-esram.ld")
endif()

if(NOT EXISTS "${LD_SCRIPT}")
    message(FATAL_ERROR "Linker script not found for m2s025_creative: ${LD_SCRIPT}")
endif()

# Propagate linker script and per-executable `.map` generation to all example targets
target_link_options(bsp_config INTERFACE
    -T${LD_SCRIPT}
    -Wl,-Map=$<TARGET_PROPERTY:NAME>.map
)