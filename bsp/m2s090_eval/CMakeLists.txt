target_sources(bsp PRIVATE
    startup_m2sxxx.S
    bsp_m2s090_eval.c
    drivers_config/sys_config/sys_config.c
)

target_include_directories(bsp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers_config
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers_config/sys_config
)

# Gives bsp_<board>.c and sys_config.c access to CMSIS, hal, and mss headers
target_link_libraries(bsp PUBLIC sf2_drivers)
