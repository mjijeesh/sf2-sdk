# ==============================================================================
# SmartFusion2 SDK - Build, Flash, Debug & FPGA Helpers (sf2_helpers.cmake)
# ==============================================================================

set(SF2_GDB_PORT "3333"      CACHE STRING "TCP port for OpenOCD GDB server")
set(DEBUG_APP    "01_blinky" CACHE STRING "Active example target for debug")

if(NOT BOARD_OPENOCD_CFG)
    set(BOARD_OPENOCD_CFG "board/microsemi-cortex-m3.cfg"
        CACHE STRING "OpenOCD board configuration script" FORCE)
endif()

if(NOT BOARD_OPENOCD_DEVICE)
    set(BOARD_OPENOCD_DEVICE "M2S010"
        CACHE STRING "SmartFusion2 silicon die code for OpenOCD" FORCE)
endif()

# Generate Memory-Target-Specific GDB Initialization Script
if(LINKER_TARGET STREQUAL "envm")
    set(_GDB_TEMPLATE "${CMAKE_SOURCE_DIR}/cmake/sf2_envm.gdb.in")
    set(_GDB_SCRIPT   "${CMAKE_BINARY_DIR}/sf2_envm.gdb")
else()
    set(_GDB_TEMPLATE "${CMAKE_SOURCE_DIR}/cmake/sf2_esram.gdb.in")
    set(_GDB_SCRIPT   "${CMAKE_BINARY_DIR}/sf2_esram.gdb")
endif()

configure_file("${_GDB_TEMPLATE}" "${_GDB_SCRIPT}" @ONLY)

# OpenOCD JTAG Server Target (available on both esram and envm profiles)
if(OPENOCD_EXE)
    add_custom_target(openocd
        COMMAND ${OPENOCD_EXE}
                -c "set DEVICE ${BOARD_OPENOCD_DEVICE}"
                -f "${BOARD_OPENOCD_CFG}"
                -c "gdb_port ${SF2_GDB_PORT}"
        COMMENT "Starting OpenOCD for ${BOARD_OPENOCD_DEVICE} (${BOARD}) on port ${SF2_GDB_PORT}"
        USES_TERMINAL
        VERBATIM
    )
endif()

# Standardized Example Firmware Builder + Per-App flash-<APP_NAME> Target
function(add_sf2_example APP_NAME)
    add_executable(${APP_NAME} ${ARGN})
    set_target_properties(${APP_NAME} PROPERTIES SUFFIX ".elf")

    target_link_libraries(${APP_NAME} PRIVATE
        sf2_cpu_flags
        bsp
        sf2_drivers
    )

    set(_BIN_FILE "$<TARGET_FILE_DIR:${APP_NAME}>/${APP_NAME}.bin")
    set(_HEX_FILE "$<TARGET_FILE_DIR:${APP_NAME}>/${APP_NAME}.hex")
    set(_LST_FILE "$<TARGET_FILE_DIR:${APP_NAME}>/${APP_NAME}.lst")

    add_custom_command(TARGET ${APP_NAME} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:${APP_NAME}> "${_HEX_FILE}"
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${APP_NAME}> "${_BIN_FILE}"
        COMMAND ${CMAKE_OBJDUMP} --source --all-headers --demangle --line-numbers --wide
                $<TARGET_FILE:${APP_NAME}> > "${_LST_FILE}"
        COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${APP_NAME}>
        COMMENT "Generating ${APP_NAME}.hex, ${APP_NAME}.bin, ${APP_NAME}.lst and printing size"
        VERBATIM
    )

    if(OPENOCD_EXE AND LINKER_TARGET STREQUAL "envm")
        add_custom_target(flash-${APP_NAME}
            DEPENDS ${APP_NAME}
            COMMAND ${OPENOCD_EXE}
                    -c "set DEVICE ${BOARD_OPENOCD_DEVICE}"
                    -f "${BOARD_OPENOCD_CFG}"
                    -c "init"
                    -c "reset halt"
                    -c "flash write_image erase ${_BIN_FILE} 0x60000000 bin"
                    -c "verify_image ${_BIN_FILE} 0x60000000 bin"
                    -c "reset run"
                    -c "shutdown"
            COMMENT "Flashing ${APP_NAME}.bin into ${BOARD_OPENOCD_DEVICE} eNVM (0x60000000)"
            USES_TERMINAL
            VERBATIM
        )
    endif()
endfunction()

# Optional Libero SoC FPGA Project Generation Target
if(LIBERO_EXE AND EXISTS "${BOARD_FPGA_TCL}")
    set(_FPGA_WORK_DIR "${CMAKE_BINARY_DIR}/fpga_project")
    file(MAKE_DIRECTORY "${_FPGA_WORK_DIR}")

    add_custom_target(fpga-gen
        COMMAND ${LIBERO_EXE}
                "SCRIPT:${BOARD_FPGA_TCL}"
                "SCRIPT_ARGS:${_FPGA_WORK_DIR}"
        WORKING_DIRECTORY "${_FPGA_WORK_DIR}"
        COMMENT "Generating Libero FPGA design for ${BOARD} from ${BOARD_FPGA_TCL}..."
        USES_TERMINAL
        VERBATIM
    )
endif()