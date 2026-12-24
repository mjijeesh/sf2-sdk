set prj_name      "m2s_basic"
set top_module    "basic_soc"
set top_root      "basic_soc::work"
set design_script [file join $repo_root "basic_recursive.tcl"]
set extra_sdc     [file join $repo_root "constraints" "common" "board_timing.sdc"]

set io_pdc_files {
    clk.pdc
    leds.pdc
    buttons.pdc
    uart.pdc
    flash.pdc
}
