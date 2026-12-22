add_sf2_example(08_lcd_touch_demo
    main.c
    lcd_test_suite.c
)

target_link_libraries(08_lcd_touch_demo PRIVATE
    lcd_touch
)
