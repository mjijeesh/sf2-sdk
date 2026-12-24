# ==============================================================================
# Design Manifest: waveshare_lcd
# Target: SmartFusion2 M2S025 (VF256, STD, COM) - Waveshare LCD Shield
# ==============================================================================

set prj_name           "m2s_waveshare_lcd"
set top_module         "waveshare_lcd_soc"
set top_root           "waveshare_lcd_soc::work"

# Integrated sources (replaces fpga/waveshare_lcd_recursive.tcl)
set include_hdl_source 1
set design_sources {
    "components/waveshare_lcd/m3_sys.tcl"
    "components/waveshare_lcd/waveshare_lcd_soc.tcl"
}

# Peripheral I/O PDC constraints (relative to fpga/constraints/common/io)
set io_pdc_dir    [file join $repo_root "constraints" "common" "io"]
set io_pdc_files {
    "clk.pdc"
    "leds.pdc"
    "buttons.pdc"
    "uart.pdc"
    "flash.pdc"
    "arduino-lcd-shield.pdc"
}

# Optional extra SDC timing file (leave "" to rely on derived + board_timing.sdc)
set extra_sdc     [file join $repo_root "constraints" "common" "board_timing.sdc"]
set overwrite_prj 0