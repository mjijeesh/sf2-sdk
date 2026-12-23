# ==============================================================================
# Example 10: Touch-Free LVGL v9 Hardware Button UI (SW2 / SW3 Short & Long Press)
# ==============================================================================
# Demonstrates operating an LVGL v9 multi-page interface strictly via the
# Creative Board's on-board pushbuttons (SW2 = MSS_GPIO_8, SW3 = MSS_GPIO_9)
# using LVGL focus groups (`lv_group_t`) and a 1 ms SysTick debounce/long-press
# filter, with XPT2046 touch and unused widgets compiled out to save eNVM.
# ==============================================================================

# Register firmware executable, map/lst outputs, and binary/hex post-build rules
add_sf2_example(10_lvgl_keypad_demo
    main.c
)

# Expose local application headers if added in this directory
target_include_directories(10_lvgl_keypad_demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Build a dedicated `10_lvgl_keypad_demo_lvgl` instance and bind `lvgl_port`
# using this application's lean touch-free configuration in `./config/`.
sf2_target_use_lvgl(10_lvgl_keypad_demo
    CONFIG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/config
)