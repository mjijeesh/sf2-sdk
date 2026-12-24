# Creating SmartDesign "waveshare_lcd_soc" (single level above m3_sys)
set sd_name {waveshare_lcd_soc}
create_smartdesign -sd_name ${sd_name}

auto_promote_pad_pins -promote_all 0

# Base board ports (clk, buttons, uart, flash.pdc)
sd_create_scalar_port -sd_name ${sd_name} -port_name {CLK_50M} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {DEVRST_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {USER_BUTTON1} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {USER_BUTTON2} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FTDI_UART0_TXD} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FLASH_SPI_SDI} -port_direction {IN} -port_is_pad {1}

sd_create_scalar_port -sd_name ${sd_name} -port_name {LED1_GREEN} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LED1_RED} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LED2_GREEN} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LED2_RED} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FTDI_UART0_RXD} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FLASH_SPI_SDO} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FLASH_SPI_HOLDn} -port_direction {OUT}

sd_create_scalar_port -sd_name ${sd_name} -port_name {FLASH_SPI_CLK} -port_direction {INOUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FLASH_SPI_SS} -port_direction {INOUT} -port_is_pad {1}

# Waveshare LCD shield ports (arduino-lcd-shield.pdc)
sd_create_scalar_port -sd_name ${sd_name} -port_name {ARD_SPI_MISO} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {ARD_IO_TP_IRQ} -port_direction {IN}

sd_create_scalar_port -sd_name ${sd_name} -port_name {ARD_SPI_CLK} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {ARD_SPI_MOSI} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {ARD_IO_SD_CS} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {ARD_IO_TP_CS} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {ARD_IO_LCD_CS} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {ARD_IO_LCD_BL} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {ARD_IO_LCD_DC} -port_direction {OUT}

# Instantiate m3_sys directly
sd_instantiate_component -sd_name ${sd_name} -component_name {m3_sys} -instance_name {m3_sys_0}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:POWER_ON_RESET_N}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {m3_sys_0:FAB_RESET_N} -value {VCC}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:INIT_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:FAB_CCC_GL0}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:FAB_CCC_LOCK}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:MSS_READY}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {m3_sys_0:SPI_1_CLK_F2M} -value {GND}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {m3_sys_0:SPI_1_SS0_F2M} -value {VCC}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:SPI_1_SS0_M2F}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:SPI_1_SS0_M2F_OE}

# Constant tie-offs
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {LED2_GREEN} -value {GND}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {LED1_GREEN} -value {GND}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {FLASH_SPI_HOLDn} -value {VCC}

# Connections (FLASH_SPI_* -> onboard SPI Flash pins from flash.pdc)
sd_connect_pins -sd_name ${sd_name} -pin_names {"CLK_50M" "m3_sys_0:CLK0_PAD" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"DEVRST_N" "m3_sys_0:DEVRST_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LED1_RED" "m3_sys_0:GPIO_0_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LED2_RED" "m3_sys_0:GPIO_1_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"ARD_IO_SD_CS" "m3_sys_0:GPIO_2_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"ARD_IO_TP_CS" "m3_sys_0:GPIO_3_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"ARD_IO_LCD_CS" "m3_sys_0:GPIO_4_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"ARD_IO_LCD_BL" "m3_sys_0:GPIO_5_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"ARD_IO_LCD_DC" "m3_sys_0:GPIO_6_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"ARD_IO_TP_IRQ" "m3_sys_0:GPIO_7_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"USER_BUTTON1" "m3_sys_0:GPIO_8_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"USER_BUTTON2" "m3_sys_0:GPIO_9_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FTDI_UART0_TXD" "m3_sys_0:MMUART_0_RXD_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FTDI_UART0_RXD" "m3_sys_0:MMUART_0_TXD_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FLASH_SPI_CLK" "m3_sys_0:SPI_0_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FLASH_SPI_SDI" "m3_sys_0:SPI_0_DI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FLASH_SPI_SDO" "m3_sys_0:SPI_0_DO" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FLASH_SPI_SS" "m3_sys_0:SPI_0_SS0" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"ARD_SPI_CLK" "m3_sys_0:SPI_1_CLK_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"ARD_SPI_MISO" "m3_sys_0:SPI_1_DI_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"ARD_SPI_MOSI" "m3_sys_0:SPI_1_DO_M2F" }

auto_promote_pad_pins -promote_all 1
save_smartdesign -sd_name ${sd_name}
generate_component -component_name ${sd_name}
