# ==============================================================================
# SmartFusion2 SDK - Board Support Package Selector (bsp/CMakeLists.txt)
# ==============================================================================
# Selects the active hardware board (`BOARD`) and memory execution profile
# (`LINKER_TARGET`: `esram` or `envm`), compiles the shared CMSIS vector table
# (`startup_m2sxxx.S`) as an OBJECT library so weak ISR symbols resolve cleanly,
# and delegates board-specific pins, clocks, and linker scripts to `${BOARD}/`.
# ==============================================================================

set(BOARD         "m2s010_maker" CACHE STRING "Target SmartFusion2 board directory name")
set(LINKER_TARGET "esram"        CACHE STRING "Execution memory target: 'esram' or 'envm'")

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${BOARD}/CMakeLists.txt")
    message(FATAL_ERROR
        "Unknown SmartFusion2 BOARD='${BOARD}'. Expected '${CMAKE_CURRENT_SOURCE_DIR}/${BOARD}/CMakeLists.txt'.")
endif()

# ------------------------------------------------------------------------------
# 1. Board Header & Linker-Script Interface (`bsp_config`)
# ------------------------------------------------------------------------------
# Exposes `bsp.h`, `board_config.h`, Libero `sys_config/` headers, and `-T<ld>`
# linker options to both `sf2_drivers` and final executables without circular
# static archive dependencies.
add_library(bsp_config INTERFACE)

target_include_directories(bsp_config INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# ------------------------------------------------------------------------------
# 2. Compiled Board Object Library (`bsp`)
# ------------------------------------------------------------------------------
# Built as an `OBJECT` library (rather than `STATIC`) so `startup_m2sxxx.S` and
# its vector table (`g_pfnVectors`) are linked directly into every executable
# and never discarded by `--gc-sections`.
set(SF2_STARTUP_FILE "${CMAKE_SOURCE_DIR}/drivers/CMSIS/startup_gcc/startup_m2sxxx.S")
set_source_files_properties("${SF2_STARTUP_FILE}" PROPERTIES LANGUAGE ASM)

add_library(bsp OBJECT
    "${SF2_STARTUP_FILE}"
)

target_link_libraries(bsp PUBLIC
    bsp_config
    sf2_drivers
)

# Load active board implementation (adds board `.c` sources, `sys_config.c`, and `.ld`)
add_subdirectory(${BOARD})