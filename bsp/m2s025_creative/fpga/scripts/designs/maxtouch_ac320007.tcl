# ==============================================================================
# Design Manifest: maxtouch_ac320007 (MikroBUS LCD + maXTouch Controller)
# Target : SmartFusion2 M2S025 (m2s025_creative)
# ==============================================================================
set prj_name           "m2s_maxtouch_ac320007"
set top_module         "maxtouch_ac320007_soc"
set top_root           "maxtouch_ac320007_soc::work"
set include_hdl_source 1
set overwrite_prj      0

set design_sources {
    "components/maxtouch_ac320007/m3_sys.tcl"
    "components/maxtouch_ac320007/maxtouch_ac320007_soc.tcl"
}

set io_pdc_dir    [file join $repo_root "constraints" "common" "io"]

set io_pdc_files {
    "clk.pdc"
    "leds.pdc"
    "buttons.pdc"
    "uart.pdc"
    "flash.pdc"
    "maxtouch_mikrobus.pdc"
}
# Optional extra SDC timing file (leave "" to rely on derived + board_timing.sdc)
set extra_sdc     [file join $repo_root "constraints" "common" "board_timing.sdc"]


