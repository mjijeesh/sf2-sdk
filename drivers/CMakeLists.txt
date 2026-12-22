add_library(sf2_drivers STATIC
    # CMSIS
    CMSIS/system_m2sxxx.c

    # HAL
    hal/CortexM3/cortex_nvic.c
    hal/CortexM3/GNU/hw_reg_access.S

    # MSS Drivers
    mss/mss_gpio/mss_gpio.c
    mss/mss_uart/mss_uart.c
    mss/mss_spi/mss_spi.c
    mss/mss_sys_services/mss_sys_services.c
)

# Ensure uppercase .S files run through the C preprocessor on Windows
set_source_files_properties(
    hal/GNU/hw_reg_access.S
    PROPERTIES LANGUAGE ASM
)

target_include_directories(sf2_drivers PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/CMSIS
    ${CMAKE_CURRENT_SOURCE_DIR}/hal
    ${CMAKE_CURRENT_SOURCE_DIR}/hal/CortexM3
    ${CMAKE_CURRENT_SOURCE_DIR}/hal/GNU
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_gpio
     ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_timer
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_uart
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_spi
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_i2c
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_rtc
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_sys_services
)

# Gives CMSIS and MSS drivers access to the active board's drivers_config/
target_link_libraries(sf2_drivers PUBLIC sf2_cpu_flags bsp_config)
