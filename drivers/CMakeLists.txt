# ==============================================================================
# SmartFusion2 SDK - CMSIS, HAL & MSS Peripheral Drivers (drivers/CMakeLists.txt)
# ==============================================================================
# Builds Microchip's SmartFusion2 CMSIS system startup, Cortex-M3 HAL register
# accessors, and Microcontroller Subsystem (MSS) peripheral drivers into the
# shared `sf2_drivers` static archive.
# ==============================================================================

add_library(sf2_drivers STATIC
    # CMSIS System Clock & MSS Pre-Main Initialization
    CMSIS/system_m2sxxx.c

    # Cortex-M3 Hardware Abstraction Layer (NVIC & Atomic Register I/O)
    hal/CortexM3/cortex_nvic.c
    hal/CortexM3/GNU/hw_reg_access.S

    # SmartFusion2 MSS Hard Peripheral Drivers
    # Note: `mss_timer` is header-inline (`mss_timer.h`) and needs no `.c` file.
    mss/mss_gpio/mss_gpio.c
    mss/mss_uart/mss_uart.c
    mss/mss_spi/mss_spi.c
    mss/mss_sys_services/mss_sys_services.c
)

# Ensure uppercase `.S` assembly source runs through the C preprocessor on Windows
set_source_files_properties(
    hal/CortexM3/GNU/hw_reg_access.S
    PROPERTIES LANGUAGE ASM
)

# Expose CMSIS, HAL, and all MSS peripheral headers to BSP, middleware, and apps
target_include_directories(sf2_drivers PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/CMSIS
    ${CMAKE_CURRENT_SOURCE_DIR}/hal
    ${CMAKE_CURRENT_SOURCE_DIR}/hal/CortexM3
    ${CMAKE_CURRENT_SOURCE_DIR}/hal/CortexM3/GNU
    ${CMAKE_CURRENT_SOURCE_DIR}/hal/GNU
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_gpio
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_timer
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_uart
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_spi
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_i2c
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_rtc
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_sys_services
)

# Link `sf2_cpu_flags` for Cortex-M3 Thumb-2 codegen and `bsp_config` so
# `system_m2sxxx.c` can include the active board's `sys_config_mss_clocks.h`.
target_link_libraries(sf2_drivers PUBLIC
    sf2_cpu_flags
    bsp_config
)