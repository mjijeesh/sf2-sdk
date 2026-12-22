# Creating SmartDesign "m3_sys_soc"
set sd_name {m3_sys_soc}
create_smartdesign -sd_name ${sd_name}

# Disable auto promotion of pins of type 'pad'
auto_promote_pad_pins -promote_all 0

# Create top level Scalar Ports
sd_create_scalar_port -sd_name ${sd_name} -port_name {CLK0_PAD} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {DEVRST_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_7_F2M} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_8_F2M} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_9_F2M} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MMUART_0_RXD_F2M} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_0_DI} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_1_DI_F2M} -port_direction {IN}

sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_0_M2F} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_1_M2F} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_2_M2F} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_3_M2F} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_4_M2F} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_5_M2F} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {GPIO_6_M2F} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {MMUART_0_TXD_M2F} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_0_DO} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_1_CLK_M2F} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_1_DO_M2F} -port_direction {OUT}

sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_0_CLK} -port_direction {INOUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SPI_0_SS0} -port_direction {INOUT} -port_is_pad {1}


# Add m2s_creative_demo_sb_0 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {m2s_creative_demo_sb} -instance_name {m2s_creative_demo_sb_0}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m2s_creative_demo_sb_0:POWER_ON_RESET_N}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {m2s_creative_demo_sb_0:FAB_RESET_N} -value {VCC}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m2s_creative_demo_sb_0:INIT_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m2s_creative_demo_sb_0:FAB_CCC_GL0}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m2s_creative_demo_sb_0:FAB_CCC_LOCK}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m2s_creative_demo_sb_0:MSS_READY}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {m2s_creative_demo_sb_0:SPI_1_CLK_F2M} -value {GND}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {m2s_creative_demo_sb_0:SPI_1_SS0_F2M} -value {VCC}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m2s_creative_demo_sb_0:SPI_1_SS0_M2F}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {m2s_creative_demo_sb_0:SPI_1_SS0_M2F_OE}



# Add scalar net connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"CLK0_PAD" "m2s_creative_demo_sb_0:CLK0_PAD" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"DEVRST_N" "m2s_creative_demo_sb_0:DEVRST_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_0_M2F" "m2s_creative_demo_sb_0:GPIO_0_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_1_M2F" "m2s_creative_demo_sb_0:GPIO_1_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_2_M2F" "m2s_creative_demo_sb_0:GPIO_2_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_3_M2F" "m2s_creative_demo_sb_0:GPIO_3_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_4_M2F" "m2s_creative_demo_sb_0:GPIO_4_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_5_M2F" "m2s_creative_demo_sb_0:GPIO_5_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_6_M2F" "m2s_creative_demo_sb_0:GPIO_6_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_7_F2M" "m2s_creative_demo_sb_0:GPIO_7_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_8_F2M" "m2s_creative_demo_sb_0:GPIO_8_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"GPIO_9_F2M" "m2s_creative_demo_sb_0:GPIO_9_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MMUART_0_RXD_F2M" "m2s_creative_demo_sb_0:MMUART_0_RXD_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"MMUART_0_TXD_M2F" "m2s_creative_demo_sb_0:MMUART_0_TXD_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_0_CLK" "m2s_creative_demo_sb_0:SPI_0_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_0_DI" "m2s_creative_demo_sb_0:SPI_0_DI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_0_DO" "m2s_creative_demo_sb_0:SPI_0_DO" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_0_SS0" "m2s_creative_demo_sb_0:SPI_0_SS0" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_1_CLK_M2F" "m2s_creative_demo_sb_0:SPI_1_CLK_M2F" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_1_DI_F2M" "m2s_creative_demo_sb_0:SPI_1_DI_F2M" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"SPI_1_DO_M2F" "m2s_creative_demo_sb_0:SPI_1_DO_M2F" }



# Re-enable auto promotion of pins of type 'pad'
auto_promote_pad_pins -promote_all 1
# Save the SmartDesign 
save_smartdesign -sd_name ${sd_name}
# Generate SmartDesign "m3_sys_soc"
generate_component -component_name ${sd_name}
