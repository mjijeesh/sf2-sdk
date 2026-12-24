# Exporting Component Description of m3_sys to TCL
# Family: SmartFusion2
# Part Number: M2S025-VF256

set sysbld_name {m3_sys}

# Creating the System Builder component
create_and_configure_core -core_vlnv {Actel:SystemBuilder:SystemBuilder:1.0} -component_name ${sysbld_name} -params {}

# Opening the System Builder component to configure
open_sb_component -component_name ${sysbld_name}

# Configuring the Device Features page of System Builder component
sb_configure_page -component_name ${sysbld_name} -page_name {DEVICEFEATURES} \
-params {USE_ENVM:0} \
-params {USE_FABRIC_DDR:0} \
-params {USE_MSS_DDR_SDR:1} \
-params {USE_MSS_EXTMEM:0} \
-params {USE_PDMA:0} \
-params {USE_RTC:0} \
-params {USE_SERDESIF0:0} \
-params {USE_SERDESIF0_PCIE:0} \
-params {USE_SERDESIF1:0} \
-params {USE_SERDESIF1_PCIE:0} \
-params {USE_SERDESIF2:0} \
-params {USE_SERDESIF2_PCIE:0} \
-params {USE_SERDESIF3:0} \
-params {USE_SERDESIF3_PCIE:0} \
-params {USE_WATCHDOG:0} 

# Configuring the Direct Connection Mode in the System Builder component
sb_set_fic_direct_mode -component_name ${sysbld_name} -mode {false}

# Configuring MSS Peripherals in the Peripherals page of System Builder component
sb_enable_peripheral -component_name ${sysbld_name} -peripheral_name {MM_UART_0}
sb_configure_peripheral -component_name ${sysbld_name} -peripheral_name {MM_UART_0} \
-params {MODE:MODE_ASYNC} \
-params {MODE_DUPLEX:MODE_FULL} \
-params {MODEM_MUX:MUX_IO} \
-params {TX_RX_MUX:MUX_FABRIC} \
-params {USE_MODEM:false} 

sb_disable_peripheral -component_name ${sysbld_name} -peripheral_name {MM_UART_1}

sb_disable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_CAN}

sb_enable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_GPIO}
sb_configure_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_GPIO} \
-params {ADVANCED_OPTION:true} \
-params {GPIO0_FAB_CAPT:false} \
-params {GPIO0_TYPE:CONNECTION_FABRICA} \
-params {GPIO0_USAGE:USAGE_OUTPUT} \
-params {GPIO1_FAB_CAPT:false} \
-params {GPIO1_TYPE:CONNECTION_FABRICA} \
-params {GPIO1_USAGE:USAGE_OUTPUT} \
-params {GPIO2_FAB_CAPT:false} \
-params {GPIO2_TYPE:CONNECTION_FABRICA} \
-params {GPIO2_USAGE:USAGE_OUTPUT} \
-params {GPIO3_FAB_CAPT:false} \
-params {GPIO3_TYPE:CONNECTION_FABRICA} \
-params {GPIO3_USAGE:USAGE_OUTPUT} \
-params {GPIO4_FAB_CAPT:false} \
-params {GPIO4_TYPE:CONNECTION_FABRICA} \
-params {GPIO4_USAGE:USAGE_OUTPUT} \
-params {GPIO5_FAB_CAPT:false} \
-params {GPIO5_TYPE:CONNECTION_FABRICA} \
-params {GPIO5_USAGE:USAGE_OUTPUT} \
-params {GPIO6_FAB_CAPT:false} \
-params {GPIO6_TYPE:CONNECTION_FABRICA} \
-params {GPIO6_USAGE:USAGE_OUTPUT} \
-params {GPIO7_FAB_CAPT:false} \
-params {GPIO7_TYPE:CONNECTION_FABRICA} \
-params {GPIO7_USAGE:USAGE_INPUT} \
-params {GPIO8_FAB_CAPT:false} \
-params {GPIO8_TYPE:CONNECTION_FABRICA} \
-params {GPIO8_USAGE:USAGE_INPUT} \
-params {GPIO9_FAB_CAPT:false} \
-params {GPIO9_TYPE:CONNECTION_FABRICA} \
-params {GPIO9_USAGE:USAGE_INPUT} \
-params {GPIO10_FAB_CAPT:false} \
-params {GPIO10_TYPE:CONNECTION_IOA} \
-params {GPIO10_USAGE:NOT_USED} \
-params {GPIO11_FAB_CAPT:false} \
-params {GPIO11_TYPE:CONNECTION_IOA} \
-params {GPIO11_USAGE:NOT_USED} \
-params {GPIO12_FAB_CAPT:false} \
-params {GPIO12_TYPE:CONNECTION_IOA} \
-params {GPIO12_USAGE:NOT_USED} \
-params {GPIO13_FAB_CAPT:false} \
-params {GPIO13_TYPE:CONNECTION_IOA} \
-params {GPIO13_USAGE:NOT_USED} \
-params {GPIO14_FAB_CAPT:false} \
-params {GPIO14_TYPE:CONNECTION_IOA} \
-params {GPIO14_USAGE:NOT_USED} \
-params {GPIO15_FAB_CAPT:false} \
-params {GPIO15_TYPE:CONNECTION_IOA} \
-params {GPIO15_USAGE:NOT_USED} \
-params {GPIO16_FAB_CAPT:false} \
-params {GPIO16_TYPE:CONNECTION_IOA} \
-params {GPIO16_USAGE:NOT_USED} \
-params {GPIO17_FAB_CAPT:false} \
-params {GPIO17_TYPE:CONNECTION_IOA} \
-params {GPIO17_USAGE:NOT_USED} \
-params {GPIO18_FAB_CAPT:false} \
-params {GPIO18_TYPE:CONNECTION_IOA} \
-params {GPIO18_USAGE:NOT_USED} \
-params {GPIO19_FAB_CAPT:false} \
-params {GPIO19_TYPE:CONNECTION_IOA} \
-params {GPIO19_USAGE:NOT_USED} \
-params {GPIO20_FAB_CAPT:false} \
-params {GPIO20_TYPE:CONNECTION_IOA} \
-params {GPIO20_USAGE:NOT_USED} \
-params {GPIO21_FAB_CAPT:false} \
-params {GPIO21_TYPE:CONNECTION_IOA} \
-params {GPIO21_USAGE:NOT_USED} \
-params {GPIO22_FAB_CAPT:false} \
-params {GPIO22_TYPE:CONNECTION_IOA} \
-params {GPIO22_USAGE:NOT_USED} \
-params {GPIO23_FAB_CAPT:false} \
-params {GPIO23_TYPE:CONNECTION_IOA} \
-params {GPIO23_USAGE:NOT_USED} \
-params {GPIO24_FAB_CAPT:false} \
-params {GPIO24_TYPE:CONNECTION_IOA} \
-params {GPIO24_USAGE:NOT_USED} \
-params {GPIO25_FAB_CAPT:false} \
-params {GPIO25_TYPE:CONNECTION_IOA} \
-params {GPIO25_USAGE:NOT_USED} \
-params {GPIO26_FAB_CAPT:false} \
-params {GPIO26_TYPE:CONNECTION_IOA} \
-params {GPIO26_USAGE:NOT_USED} \
-params {GPIO27_FAB_CAPT:false} \
-params {GPIO27_TYPE:CONNECTION_IOA} \
-params {GPIO27_USAGE:NOT_USED} \
-params {GPIO28_FAB_CAPT:false} \
-params {GPIO28_TYPE:CONNECTION_IOA} \
-params {GPIO28_USAGE:NOT_USED} \
-params {GPIO29_FAB_CAPT:false} \
-params {GPIO29_TYPE:CONNECTION_IOA} \
-params {GPIO29_USAGE:NOT_USED} \
-params {GPIO30_FAB_CAPT:false} \
-params {GPIO30_TYPE:CONNECTION_IOA} \
-params {GPIO30_USAGE:NOT_USED} \
-params {GPIO31_FAB_CAPT:false} \
-params {GPIO31_TYPE:CONNECTION_IOA} \
-params {GPIO31_USAGE:NOT_USED} \
-params {GPIO_7_0_SET_RESET_SRC:GPIO_SYSREG} \
-params {GPIO_7_0_SET_RESET_VAL:RESET_STATE_1} \
-params {GPIO_15_8_SET_RESET_SRC:GPIO_SYSREG} \
-params {GPIO_15_8_SET_RESET_VAL:RESET_STATE_1} \
-params {GPIO_23_16_SET_RESET_SRC:GPIO_SYSREG} \
-params {GPIO_23_16_SET_RESET_VAL:RESET_STATE_1} \
-params {GPIO_31_24_SET_RESET_SRC:GPIO_SYSREG} \
-params {GPIO_31_24_SET_RESET_VAL:RESET_STATE_1} \
-params {USE_RESET_FABRIC:false} 

sb_enable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_I2C_0}
sb_configure_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_I2C_0} \
-params {TX_RX_MUX:MUX_FABRIC} \
-params {USE_FABRIC_BCLK:false} \
-params {USE_FABRIC_SMBUS:false} 

sb_disable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_I2C_1}

sb_disable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_MAC}

sb_enable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_SPI_0}
sb_configure_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_SPI_0} \
-params {NB_SLAVES:1} \
-params {SPI_MUX:MUX_IO} 

sb_enable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_SPI_1}
sb_configure_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_SPI_1} \
-params {NB_SLAVES:1} \
-params {SPI_MUX:MUX_FABRIC} 

sb_disable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_USB}

# Configuring different Subsystems in the Peripherals page of System Builder component
# Configuring the Clocks page of System Builder component
sb_configure_page -component_name ${sysbld_name} -page_name {CLOCK} \
-params {APB0CLK_RATIO:1} \
-params {APB1CLK_RATIO:1} \
-params {FDDR_CLK_DIVISOR:1} \
-params {FDDR_CLK_FREQUENCY:100} \
-params {FIC0CLK_RATIO:1} \
-params {FIC0_AHBL_BYPASS:0} \
-params {FIC1CLK_RATIO:1} \
-params {FIC1_AHBL_BYPASS:0} \
-params {FIC64CLK_RATIO:1} \
-params {GL0_IS_USED:1} \
-params {GL0_OUT_0_FREQ:100.00} \
-params {GL1_IS_USED:0} \
-params {GL1_OUT_0_FREQ:} \
-params {GL2_IS_USED:0} \
-params {GL2_OUT_0_FREQ:} \
-params {GL3_IS_USED:0} \
-params {GL3_OUT_0_FREQ:} \
-params {M3CLK_FREQUENCY:100} \
-params {MDDRCLK_RATIO:1} \
-params {PLL_LOCK_USED:1} \
-params {RCOSC_1MHZ_DRIVES_CCC:0} \
-params {RCOSC_1MHZ_DRIVES_FAB:0} \
-params {RCOSC_1MHZ_IS_USED:0} \
-params {RCOSC_25_50MHZ_DRIVES_CCC:0} \
-params {RCOSC_25_50MHZ_DRIVES_FAB:0} \
-params {RCOSC_25_50MHZ_IS_USED:0} \
-params {SYSCLK_FREQUENCY:50} \
-params {SYSCLK_SOURCE:IO_HARDWIRED} \
-params {XTLOSC_DRIVES_CCC:0} \
-params {XTLOSC_DRIVES_FAB:0} \
-params {XTLOSC_FREQ:0.0} \
-params {XTLOSC_IS_USED:0} \
-params {XTLOSC_SRC:CRYSTAL} 

# Configuring the Cortex-M3 page of System Builder component
sb_configure_page -component_name ${sysbld_name} -page_name {CM3} \
-params {MPU_USED:true} \
-params {RX_EV_USED:false} \
-params {SLEEPDEEP_USED:false} \
-params {SLEEPHOLD_USED:false} \
-params {SLEEPING_USED:false} \
-params {STCALIB:0x2000000} \
-params {STCLK_DIVISOR:STCLK_DIVISOR_32} \
-params {TRACECLK_DIV2_SEL:false} \
-params {TRACE_USED:false} \
-params {TX_EV_USED:false} 

# Configuring the Cache Controller page of System Builder component
sb_configure_page -component_name ${sysbld_name} -page_name {CACHECONTROLLER} \
-params {CACHE_ENABLED:false} \
-params {CC_CACHE_REGION:128MB_0001} 

# Configuring the AHB Bus Matrix page of System Builder component
sb_configure_page -component_name ${sysbld_name} -page_name {SWITCH} \
-params {CORTEXM3_REMAP:ENVM} \
-params {ENVM_REMAP_BASE_ADDRESS:0x00000000} \
-params {ENVM_REMAP_FABRIC_BASE_ADDRESS:0x00000000} \
-params {ENVM_REMAP_FABRIC_IS_USED:false} \
-params {ENVM_REMAP_REGION_SIZE:256} \
-params {ESRAM_MAX_LAT_SW_MAX_LATENCY_ESRAM0:8} \
-params {ESRAM_MAX_LAT_SW_MAX_LATENCY_ESRAM1:8} \
-params {SW_WEIGHT_FAB_0:1} \
-params {SW_WEIGHT_FAB_1:1} \
-params {SW_WEIGHT_G:1} \
-params {SW_WEIGHT_GIGE:1} \
-params {SW_WEIGHT_HPDMA:1} \
-params {SW_WEIGHT_IC:1} \
-params {SW_WEIGHT_PDMA:1} \
-params {SW_WEIGHT_S:1} \
-params {SW_WEIGHT_USB:1} 

# Configuring the SECDED page of System Builder component
sb_configure_page -component_name ${sysbld_name} -page_name {EDAC} \
-params {EDAC_ENABLE_CAN_EDAC_EN:false} \
-params {EDAC_ENABLE_CC_EDAC_EN:false} \
-params {EDAC_ENABLE_ESRAM0_EDAC_EN:false} \
-params {EDAC_ENABLE_ESRAM1_EDAC_EN:false} \
-params {EDAC_ENABLE_MAC_EDACRX_EN:false} \
-params {EDAC_ENABLE_MAC_EDACTX_EN:false} \
-params {EDAC_ENABLE_USB_EDAC_EN:false} \
-params {EDAC_INT_ENABLE_CAN:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_CC:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_ESRAM0:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_ESRAM1:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_MAC_EDACRX:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_MAC_EDACTX:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_MDDR_ECC_INT_EN:true} \
-params {EDAC_INT_ENABLE_USB:DISABLE_ALL} \
-params {EXPOSE_EDAC_ERROR:false} 

# Configuring the Security page of System Builder component
sb_configure_page -component_name ${sysbld_name} -page_name {SECURITY} \
-params {CC_CACHEREGION_OVERRIDE:true} \
-params {CC_CONFIG_OVERRIDE:true} \
-params {CC_FLUSHINDX_OVERRIDE:true} \
-params {CC_LOCKBASEADDR_OVERRIDE:true} \
-params {DDRB_BUF_TIMER_OVERRIDE:true} \
-params {DDRB_CONFIG_OVERRIDE:true} \
-params {DDRB_NB_ADR_OVERRIDE:true} \
-params {DDRB_NB_SIZE_OVERRIDE:true} \
-params {DDR_CONFIG_OVERRIDE:true} \
-params {EDAC_ENABLE_OVERRIDE:true} \
-params {EDAC_INT_ENABLE_OVERRIDE:true} \
-params {ENVM_CONFIG_OVERRIDE:true} \
-params {ENVM_FAB_REMAP_OVERRIDE:true} \
-params {ENVM_REMAP_BASE_OVERRIDE:true} \
-params {ESRAM_CONFIG_OVERRIDE:true} \
-params {ESRAM_MAX_LAT_OVERRIDE:true} \
-params {ESRAM_PIPELINE_CONFIG_OVERRIDE:true} \
-params {FABRIC_MEMPROT_BASE_ADDRESS:0x00000000} \
-params {FABRIC_MEMPROT_IS_USED:false} \
-params {FABRIC_MEMPROT_REGION_SIZE:8MB} \
-params {FAB_IF_OVERRIDE:true} \
-params {GPIN_SRC_SEL_OVERRIDE:true} \
-params {GPIO_SYSRESET_SEL_OVERRIDE:true} \
-params {LOOPBACK_CTRL_OVERRIDE:true} \
-params {M3_CONFIG_OVERRIDE:true} \
-params {MAC_CONFIG_OVERRIDE:true} \
-params {MASTER_WEIGHT_CONFIG0_OVERRIDE:true} \
-params {MASTER_WEIGHT_CONFIG1_OVERRIDE:true} \
-params {MDDR_CONFIG_OVERRIDE:true} \
-params {MDDR_IO_CALIB_OVERRIDE:true} \
-params {MM0_1_2_MS0_ALLOWED_R:true} \
-params {MM0_1_2_MS0_ALLOWED_W:true} \
-params {MM0_1_2_MS1_ALLOWED_R:true} \
-params {MM0_1_2_MS1_ALLOWED_W:true} \
-params {MM0_1_2_MS2_ALLOWED_R:true} \
-params {MM0_1_2_MS2_ALLOWED_W:true} \
-params {MM0_1_2_MS3_ALLOWED_R:true} \
-params {MM0_1_2_MS3_ALLOWED_W:true} \
-params {MM0_1_2_MS6_ALLOWED_R:true} \
-params {MM0_1_2_MS6_ALLOWED_W:true} \
-params {MM3_6_7_8_MS0_ALLOWED_R:true} \
-params {MM3_6_7_8_MS0_ALLOWED_W:true} \
-params {MM3_6_7_8_MS1_ALLOWED_R:true} \
-params {MM3_6_7_8_MS1_ALLOWED_W:true} \
-params {MM3_6_7_8_MS2_ALLOWED_R:true} \
-params {MM3_6_7_8_MS2_ALLOWED_W:true} \
-params {MM3_6_7_8_MS3_ALLOWED_R:true} \
-params {MM3_6_7_8_MS3_ALLOWED_W:true} \
-params {MM3_6_7_8_MS6_ALLOWED_R:true} \
-params {MM3_6_7_8_MS6_ALLOWED_W:true} \
-params {MM4_5_FIC64_MS0_ALLOWED_R:true} \
-params {MM4_5_FIC64_MS0_ALLOWED_W:true} \
-params {MM4_5_FIC64_MS1_ALLOWED_R:true} \
-params {MM4_5_FIC64_MS1_ALLOWED_W:true} \
-params {MM4_5_FIC64_MS2_ALLOWED_R:true} \
-params {MM4_5_FIC64_MS2_ALLOWED_W:true} \
-params {MM4_5_FIC64_MS3_ALLOWED_R:true} \
-params {MM4_5_FIC64_MS3_ALLOWED_W:true} \
-params {MM4_5_FIC64_MS6_ALLOWED_R:true} \
-params {MM4_5_FIC64_MS6_ALLOWED_W:true} \
-params {MM9_MS0_ALLOWED_R:true} \
-params {MM9_MS0_ALLOWED_W:true} \
-params {MM9_MS1_ALLOWED_R:true} \
-params {MM9_MS1_ALLOWED_W:true} \
-params {MM9_MS2_ALLOWED_R:true} \
-params {MM9_MS2_ALLOWED_W:true} \
-params {MM9_MS3_ALLOWED_R:true} \
-params {MM9_MS3_ALLOWED_W:true} \
-params {MM9_MS6_ALLOWED_R:true} \
-params {MM9_MS6_ALLOWED_W:true} \
-params {MSSDDR_CLK_CALIB_CONFIG_OVERRIDE:true} \
-params {MSSDDR_FACC_CONFIG_1_OVERRIDE:true} \
-params {MSSDDR_FACC_CONFIG_2_OVERRIDE:true} \
-params {MSSDDR_PLL_STATUS_HIGH_OVERRIDE:true} \
-params {MSSDDR_PLL_STATUS_LOW_OVERRIDE:true} \
-params {MSS_INTERRUPT_ENABLE_OVERRIDE:true} \
-params {NVM0_LOWER_ALLOWED:true} \
-params {NVM0_LOWER_FABRIC_ACCESS:true} \
-params {NVM0_LOWER_M3ACCESS:true} \
-params {NVM0_LOWER_OTHERS_ACCESS:true} \
-params {NVM0_UPPER_ALLOWED:true} \
-params {NVM0_UPPER_FABRIC_ACCESS:true} \
-params {NVM0_UPPER_M3ACCESS:true} \
-params {NVM0_UPPER_OTHERS_ACCESS:true} \
-params {NVM1_LOWER_ALLOWED:true} \
-params {NVM1_LOWER_FABRIC_ACCESS:true} \
-params {NVM1_LOWER_M3ACCESS:true} \
-params {NVM1_LOWER_OTHERS_ACCESS:true} \
-params {NVM1_UPPER_ALLOWED:true} \
-params {NVM1_UPPER_FABRIC_ACCESS:true} \
-params {NVM1_UPPER_M3ACCESS:true} \
-params {NVM1_UPPER_OTHERS_ACCESS:true} \
-params {PERIPH_CLOCK_MUX_SEL_OVERRIDE:true} \
-params {PLL_LOCK_EN_OVERRIDE:true} \
-params {RTC_WAKEUP_CONFIG_OVERRIDE:true} \
-params {SOFTRESET_CAN_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_COMBLK_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_ENVM0_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_ENVM1_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_ESRAM0_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_ESRAM1_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_FIC32_0_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_FIC32_1_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_FPGA_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_G4SPI0_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_G4SPI1_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_HPDMA_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_I2C0_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_I2C1_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_MAC_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_MDDR_CTLR_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_MDDR_FIC64_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_MMUART0_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_MMUART1_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_MSS_GPIO_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_MSS_GPOUT_15_8_SOFT_RESET_OVERRIDE:true} \
-params {SOFTRESET_MSS_GPOUT_23_16_SOFT_RESET_OVERRIDE:true} \
-params {SOFTRESET_MSS_GPOUT_31_24_SOFT_RESET_OVERRIDE:true} \
-params {SOFTRESET_MSS_GPOUT_7_0_SOFT_RESET_OVERRIDE:true} \
-params {SOFTRESET_PDMA_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_TIMER_SOFTRESET_OVERRIDE:true} \
-params {SOFTRESET_USB_SOFTRESET_OVERRIDE:true} \
-params {SOFT_INTERRUPT_OVERRIDE:true} \
-params {SPARE_OUT_OVERRIDE:true} \
-params {USB_CONFIG_OVERRIDE:true} \
-params {USB_IO_INPUT_SEL_OVERRIDE:true} \
-params {WDOGCONFIG_OVERRIDE:true} 

#Generating the System Builder component
generate_sb_component -component_name ${sysbld_name}

#Close the System Builder component
close_sb_component -component_name ${sysbld_name}

# Exporting Component Description of m3_sys to TCL done
