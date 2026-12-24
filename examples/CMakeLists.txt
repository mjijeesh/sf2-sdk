# ==============================================================================
# SmartFusion2 SDK - Examples CMakeLists.txt
# ==============================================================================
# Registers all standalone reference applications included in the SDK.
# Select which target `flash-envm` programs via `-DDEBUG_APP=<target_name>`.
# ==============================================================================

# Basic Peripheral & Driver Examples
add_subdirectory(01_blinky)
add_subdirectory(02_uart_hello)
add_subdirectory(03_spi_loopback)
add_subdirectory(04_spi_flash_cli)
add_subdirectory(05_ymodem_flash)
add_subdirectory(06_systick_timer)
add_subdirectory(07_gpio_irq)

# Display & LVGL v9 Graphical User Interface Examples
add_subdirectory(08_lcd_touch_demo)       # Bare-metal HX8347D + XPT2046 test suite
add_subdirectory(09_lvgl_widgets_demo)    # 3-tab LVGL v9 showcase (Touch + SW2/SW3 navigation)
add_subdirectory(10_lvgl_keypad_demo)     # Touch-free LVGL v9 instrument UI (SW2/SW3 short & long press)
add_subdirectory(11_lvgl_touch_demo)      # Touch-centric LVGL v9 UI + Portrait Orientation Aligner
