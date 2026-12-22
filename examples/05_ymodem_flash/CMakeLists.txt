add_sf2_example(05_ymodem_flash
    main.c
    cli.c
)

target_link_libraries(05_ymodem_flash PRIVATE
    spi_flash
    ymodem
)
