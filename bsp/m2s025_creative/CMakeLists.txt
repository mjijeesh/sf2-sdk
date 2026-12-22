target_sources(bsp PRIVATE
    bsp_m2s025_creative.c
    drivers_config/sys_config/sys_config.c
)

target_include_directories(bsp_config INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers_config
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers_config/sys_config
)

set(BOARD_OPENOCD_CFG "board/microsemi-cortex-m3.cfg" CACHE STRING "OpenOCD config for m2s025_creative" FORCE)
set(BOARD_OPENOCD_DEVICE "M2S025" CACHE STRING "SmartFusion2 device name for OpenOCD" FORCE)
set(BOARD_FPGA_TCL "${CMAKE_CURRENT_SOURCE_DIR}/fpga/create_design.tcl"
    CACHE FILEPATH "Libero TCL script for ${BOARD}" FORCE)


if(LINKER_TARGET STREQUAL "envm")
    set(LD_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/debug-in-microsemi-smartfusion2-envm.ld")
else()
    set(LD_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/debug-in-microsemi-smartfusion2-esram.ld")
endif()

if(NOT EXISTS "${LD_SCRIPT}")
    message(FATAL_ERROR "Linker script not found: ${LD_SCRIPT}")
endif()

# Attach the linker script to bsp_config (INTERFACE) so executables inherit -T${LD_SCRIPT}
target_link_options(bsp_config INTERFACE
    -T${LD_SCRIPT}
    -Wl,-Map=$<TARGET_PROPERTY:NAME>.map
)
