# bsp/CMakeLists.txt
set(BOARD "m2s010_maker" CACHE STRING "Target SmartFusion2 board")
set(LINKER_TARGET "esram" CACHE STRING "Memory target: esram or envm")

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${BOARD}/CMakeLists.txt")
    message(FATAL_ERROR "Unknown SmartFusion2 board: ${BOARD}")
endif()

# 1. Header/linker-flag interface
add_library(bsp_config INTERFACE)
target_include_directories(bsp_config INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

# 2. Compiled board objects (shared startup + board init + sys_config.c)
set(SF2_STARTUP_FILE "${CMAKE_SOURCE_DIR}/drivers/CMSIS/startup_gcc/startup_m2sxxx.S")
set_source_files_properties("${SF2_STARTUP_FILE}" PROPERTIES LANGUAGE ASM)

add_library(bsp OBJECT
    "${SF2_STARTUP_FILE}"
)
target_link_libraries(bsp PUBLIC bsp_config sf2_drivers)

add_subdirectory(${BOARD})
