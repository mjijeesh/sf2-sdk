# ==============================================================================
# Example 09: LVGL v9 3-Tab Widgets Showcase (Touch + SW2/SW3 Navigation)
# ==============================================================================
# Demonstrates Tabview, Arc, Bar, LED, Slider, Switch, Checkbox, Button, and
# dual-series Chart widgets on the 240x320 HX8347D SPI TFT display using both
# calibration-free XPT2046 resistive touch and debounced SW2/SW3 keypad input.
# ==============================================================================

# Register firmware executable, map/lst outputs, and binary/hex post-build rules
add_sf2_example(09_lvgl_widgets_demo
    main.c
    lvgl_workbench.c
)

# Expose local application headers (e.g., lvgl_workbench.h)
target_include_directories(09_lvgl_widgets_demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Build a dedicated `09_lvgl_widgets_demo_lvgl` instance and bind `lvgl_port`
# using this application's private headers in `./config/lv_conf.h` and
# `./config/lvgl_port_config.h`.
sf2_target_use_lvgl(09_lvgl_widgets_demo
    CONFIG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/config
)