set prj_name      "m2s_ddr"
set top_module    "ddr_soc"
set top_root      "ddr_soc::work"
set design_script [file join $repo_root "ddr_recursive.tcl"]
set extra_sdc     [file join $repo_root "constraints" "common" "board_timing.sdc"]

set io_pdc_files {
    clk.pdc
    leds.pdc
    buttons.pdc
    uart.pdc
    flash.pdc
}
