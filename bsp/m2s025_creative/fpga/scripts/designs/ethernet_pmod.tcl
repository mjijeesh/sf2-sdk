set prj_name      "m2s_ethernet_pmod"
set top_module    "ethernet_pmod_soc"
set top_root      "ethernet_pmod_soc::work"
set design_script [file join $repo_root "ethernet_pmod_recursive.tcl"]
set extra_sdc     [file join $repo_root "constraints" "common" "board_timing.sdc"]

set io_pdc_files {
    clk.pdc
    leds.pdc
    buttons.pdc
    uart.pdc
    flash.pdc
    pmod.pdc
}
