add_sf2_example(04_spi_flash_cli
    main.c
    cli.c
)

target_link_libraries(04_spi_flash_cli PRIVATE
    spi_flash
)
