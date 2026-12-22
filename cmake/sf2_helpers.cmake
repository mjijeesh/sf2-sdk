# Default OpenOCD / GDB settings
set(SF2_GDB_PORT "3333" CACHE STRING "OpenOCD GDB server port")
set(DEBUG_APP "01_blinky" CACHE STRING "Example target name for debug / flash-envm")

if(NOT BOARD_OPENOCD_CFG)
    set(BOARD_OPENOCD_CFG "board/microsemi-cortex-m3.cfg" CACHE STRING "OpenOCD config file" FORCE)
endif()

if(NOT BOARD_OPENOCD_DEVICE)
    set(BOARD_OPENOCD_DEVICE "M2S010" CACHE STRING "SmartFusion2 device name for OpenOCD" FORCE)
endif()

# 1. Select matching GDB startup script for eSRAM vs. eNVM
if(LINKER_TARGET STREQUAL "envm")
    set(_GDB_TEMPLATE "${CMAKE_SOURCE_DIR}/cmake/sf2_envm.gdb.in")
    set(_GDB_SCRIPT   "${CMAKE_BINARY_DIR}/sf2_envm.gdb")
else()
    set(_GDB_TEMPLATE "${CMAKE_SOURCE_DIR}/cmake/sf2_esram.gdb.in")
    set(_GDB_SCRIPT   "${CMAKE_BINARY_DIR}/sf2_esram.gdb")
endif()
configure_file("${_GDB_TEMPLATE}" "${_GDB_SCRIPT}" @ONLY)

# 2. Generic OpenOCD GDB server target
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

    # 3. Standalone eNVM programming target (writes .bin to 0x60000000, verifies, and resets)
    if(LINKER_TARGET STREQUAL "envm")
        set(_TARGET_BIN "$<TARGET_FILE_DIR:${DEBUG_APP}>/${DEBUG_APP}.bin")
        add_custom_target(flash-envm
            DEPENDS ${DEBUG_APP}
            COMMAND ${OPENOCD_EXE}
                    -c "set DEVICE ${BOARD_OPENOCD_DEVICE}"
                    -f "${BOARD_OPENOCD_CFG}"
                    -c "init"
                    -c "reset halt"
                    -c "flash write_image erase ${_TARGET_BIN} 0x60000000 bin"
                    -c "verify_image ${_TARGET_BIN} 0x60000000 bin"
                    -c "reset run"
                    -c "shutdown"
            COMMENT "Programming ${DEBUG_APP}.bin into ${BOARD_OPENOCD_DEVICE} eNVM (0x60000000)"
            USES_TERMINAL
            VERBATIM
        )
    else()
        add_custom_target(flash-envm
            COMMAND ${CMAKE_COMMAND} -E echo
                "ERROR: flash-envm requires LINKER_TARGET=envm (current: ${LINKER_TARGET}). Use an '-envm' preset."
            COMMAND ${CMAKE_COMMAND} -E false
            VERBATIM
        )
    endif()
endif()

# 4. Cross-platform interactive GDB target (no WIN32/Linux branching)
if(GDB_EXE)
    add_custom_target(debug
        DEPENDS ${DEBUG_APP} "${_GDB_SCRIPT}"
        COMMAND ${GDB_EXE} -q $<TARGET_FILE:${DEBUG_APP}> -x "${_GDB_SCRIPT}"
        COMMENT "Launching GDB session for ${DEBUG_APP}.elf (${LINKER_TARGET})"
        USES_TERMINAL
        VERBATIM
    )
endif()

# 5. Per-example builder (.elf, .hex, .bin, .lst, and size)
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
endfunction()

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


