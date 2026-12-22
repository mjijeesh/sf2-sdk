add_library(lcd_touch STATIC
    src/delay.c
    src/SPI.c
    src/Fonts.c
    src/HX8347D.c
    src/XPT2046.c
    src/Touch.c
)
target_include_directories(lcd_touch PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(lcd_touch PUBLIC
    sf2_cpu_flags
    bsp_config
    sf2_drivers
    m
)
