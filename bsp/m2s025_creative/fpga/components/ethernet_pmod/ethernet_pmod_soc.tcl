# Creating SmartDesign "ethernet_pmod_soc" (single level above m3_sys)
set sd_name {ethernet_pmod_soc}
create_smartdesign -sd_name ${sd_name}

auto_promote_pad_pins -promote_all 0

# Top-level scalar ports
sd_create_scalar_port -sd_name ${sd_name} -port_name {CLK0_PAD} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {DEVRST_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_7_TP_IRQ} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_8_SW2} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_9_SW3} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MMUART_0_RXD} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_0_DI} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_1_MISO} -port_direction {IN}

sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_0_LED0} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_1_LED1} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_2_SD_CS} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_3_TP_CS} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_4_LCD_CS} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_5_LCD_BL} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_6_LCD_DC} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MMUART_0_TXD} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_0_DO} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_1_CLK} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_1_MOSI} -port_direction {OUT}

sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_0_CLK} -port_direction {INOUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_0_SS0} -port_direction {INOUT} -port_is_pad {1}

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

# Pin groups
sd_create_pin_group -sd_name ${sd_name} -group_name {GPIO_FABRIC} -instance_name {m3_sys_0} -pin_names {"GPIO_0_M2F" "GPIO_1_M2F" "GPIO_2_M2F" "GPIO_3_M2F" "GPIO_4_M2F" "GPIO_5_M2F" "GPIO_6_M2F" "GPIO_7_F2M" "GPIO_8_F2M" "GPIO_9_F2M" }
sd_create_pin_group -sd_name ${sd_name} -group_name {MMUART_0_FABRIC} -instance_name {m3_sys_0} -pin_names {"MMUART_0_TXD_M2F" "MMUART_0_RXD_F2M" }

# Connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"CLK0_PAD" "m3_sys_0:CLK0_PAD" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"DEVRST_N" "m3_sys_0:DEVRST_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_0_LED0" "m3_sys_0:GPIO_0_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_1_LED1" "m3_sys_0:GPIO_1_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_2_SD_CS" "m3_sys_0:GPIO_2_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_3_TP_CS" "m3_sys_0:GPIO_3_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_4_LCD_CS" "m3_sys_0:GPIO_4_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_5_LCD_BL" "m3_sys_0:GPIO_5_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_6_LCD_DC" "m3_sys_0:GPIO_6_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_7_TP_IRQ" "m3_sys_0:GPIO_7_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_8_SW2" "m3_sys_0:GPIO_8_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_9_SW3" "m3_sys_0:GPIO_9_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MMUART_0_RXD" "m3_sys_0:MMUART_0_RXD_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MMUART_0_TXD" "m3_sys_0:MMUART_0_TXD_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_0_CLK" "m3_sys_0:SPI_0_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_0_DI" "m3_sys_0:SPI_0_DI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_0_DO" "m3_sys_0:SPI_0_DO" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_0_SS0" "m3_sys_0:SPI_0_SS0" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_1_CLK" "m3_sys_0:SPI_1_CLK_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_1_MISO" "m3_sys_0:SPI_1_DI_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_1_MOSI" "m3_sys_0:SPI_1_DO_M2F" }

auto_promote_pad_pins -promote_all 1
save_smartdesign -sd_name ${sd_name}
generate_component -component_name ${sd_name}