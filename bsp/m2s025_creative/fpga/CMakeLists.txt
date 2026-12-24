cmake_minimum_required(VERSION 3.20)
project(m2s025_creative_fpga NONE)

set(FPGA_DESIGN "waveshare_lcd" CACHE STRING "FPGA design manifest name")
set(FPGA_BUILD_DIR "${CMAKE_BINARY_DIR}/fpga_build" CACHE STRING "Libero output directory")
set(FPGA_LOG_DIR "${CMAKE_BINARY_DIR}/fpga_logs" CACHE STRING "Libero log directory")

find_program(LIBERO_EXE NAMES libero.exe libero
    HINTS
        "C:/Microchip/Libero_SoC_2025.2/Designer/bin"
        "C:/Microchip/Libero_SoC_v2025.2/Designer/bin64"
)

if(NOT LIBERO_EXE)
    message(FATAL_ERROR "libero.exe / libero not found. Set -DLIBERO_EXE=... or add to PATH.")
endif()

file(MAKE_DIRECTORY "${FPGA_LOG_DIR}")
set(CREATE_TCL "${CMAKE_CURRENT_SOURCE_DIR}/scripts/create_design.tcl")

function(add_fpga_target TARGET_NAME MODE_NAME)
    add_custom_target(${TARGET_NAME}
        COMMAND "${LIBERO_EXE}"
                "SCRIPT:${CREATE_TCL}"
                "SCRIPT_ARGS:${FPGA_DESIGN} ${MODE_NAME} ${FPGA_BUILD_DIR}"
                "LOGFILE:${FPGA_LOG_DIR}/${FPGA_DESIGN}_${MODE_NAME}.log"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
        VERBATIM
    )
endfunction()

add_fpga_target(fpga_create    CREATE)
add_fpga_target(fpga_synthesis SYNTHESIZE)
add_fpga_target(fpga_pnr       PLACE_AND_ROUTE)
add_fpga_target(fpga_timing    VERIFY_TIMING)
add_fpga_target(fpga_bitfile   BITFILE)
add_fpga_target(fpga_program   PROGRAM)
add_fpga_target(fpga_all       ALL)