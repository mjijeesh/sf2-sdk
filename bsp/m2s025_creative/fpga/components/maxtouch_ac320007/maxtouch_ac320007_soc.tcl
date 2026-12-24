# Creating SmartDesign "maxtouch_ac320007_soc"
set sd_name {maxtouch_ac320007_soc}
create_smartdesign -sd_name ${sd_name}

# Disable auto promotion of pins of type 'pad'
auto_promote_pad_pins -promote_all 0

# Create top level Scalar Ports
sd_create_scalar_port -sd_name ${sd_name} -port_name {CLK_50M} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {DEVRST_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FLASH_SPI_SDI} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FTDI_UART0_TXD} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MIKROBUS_SPI_MISO} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MIKROBUS_TOUCH_INT} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {USER_BUTTON1} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {USER_BUTTON2} -port_direction {IN}

sd_create_scalar_port -sd_name ${sd_name} -port_name {FLASH_SPI_HOLDn} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FLASH_SPI_SDO} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FTDI_UART0_RXD} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LED1_GREEN} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LED1_RED} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LED2_GREEN} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LED2_RED} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MIKROBUS_LCD_DC} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MIKROBUS_LCD_RSTn} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MIKROBUS_SPI_CLK} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MIKROBUS_SPI_MOSI} -port_direction {OUT}

sd_create_scalar_port -sd_name ${sd_name} -port_name {FLASH_SPI_CLK} -port_direction {INOUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {FLASH_SPI_SS} -port_direction {INOUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MIKROBUS_I2C_SCL} -port_direction {INOUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MIKROBUS_I2C_SDA} -port_direction {INOUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MIKROBUS_SPI_CS_N} -port_direction {INOUT}


sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {FLASH_SPI_HOLDn} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {LED1_GREEN} -value {GND}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {LED2_GREEN} -value {GND}
# Add BIBUF_0 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {BIBUF} -instance_name {BIBUF_0}



# Add BIBUF_1 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {BIBUF} -instance_name {BIBUF_1}



# Add m3_sys_0 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {m3_sys} -instance_name {m3_sys_0}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:POWER_ON_RESET_N}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {m3_sys_0:FAB_RESET_N} -value {VCC}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:INIT_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:FAB_CCC_GL0}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:FAB_CCC_LOCK}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:MSS_READY}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {m3_sys_0:SPI_1_CLK_F2M} -value {GND}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {m3_sys_0:SPI_1_SS0_F2M} -value {VCC}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m3_sys_0:SPI_1_SS0_M2F_OE}



# Add scalar net connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_0:D" "m3_sys_0:I2C_0_SDA_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_0:E" "m3_sys_0:I2C_0_SDA_M2F_OE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_0:PAD" "MIKROBUS_I2C_SDA" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_0:Y" "m3_sys_0:I2C_0_SDA_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_1:D" "m3_sys_0:I2C_0_SCL_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_1:E" "m3_sys_0:I2C_0_SCL_M2F_OE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_1:PAD" "MIKROBUS_I2C_SCL" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_1:Y" "m3_sys_0:I2C_0_SCL_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CLK_50M" "m3_sys_0:CLK0_PAD" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"DEVRST_N" "m3_sys_0:DEVRST_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FLASH_SPI_CLK" "m3_sys_0:SPI_0_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FLASH_SPI_SDI" "m3_sys_0:SPI_0_DI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FLASH_SPI_SDO" "m3_sys_0:SPI_0_DO" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FLASH_SPI_SS" "m3_sys_0:SPI_0_SS0" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FTDI_UART0_RXD" "m3_sys_0:MMUART_0_TXD_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"FTDI_UART0_TXD" "m3_sys_0:MMUART_0_RXD_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LED1_RED" "m3_sys_0:GPIO_0_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LED2_RED" "m3_sys_0:GPIO_1_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MIKROBUS_LCD_DC" "m3_sys_0:GPIO_6_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MIKROBUS_LCD_RSTn" "m3_sys_0:GPIO_5_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MIKROBUS_SPI_CLK" "m3_sys_0:SPI_1_CLK_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MIKROBUS_SPI_CS_N" "m3_sys_0:SPI_1_SS0_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MIKROBUS_SPI_MISO" "m3_sys_0:SPI_1_DI_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MIKROBUS_SPI_MOSI" "m3_sys_0:SPI_1_DO_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MIKROBUS_TOUCH_INT" "m3_sys_0:GPIO_7_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"USER_BUTTON1" "m3_sys_0:GPIO_8_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"USER_BUTTON2" "m3_sys_0:GPIO_9_F2M" }



# Re-enable auto promotion of pins of type 'pad'
auto_promote_pad_pins -promote_all 1
# Save the SmartDesign 
save_smartdesign -sd_name ${sd_name}
# Generate SmartDesign "maxtouch_ac320007_soc"
generate_component -component_name ${sd_name}
