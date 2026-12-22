# ==============================================================================
# Libero SoC 2025.2 Project Creation Script
# Target : SmartFusion2 PA4M2500_N (M2S025) - vf256 - STD - COM
# Top    : m2s_creative_demo_top::work
# ==============================================================================




set script_dir [file normalize [file dirname [info script]]]

# Use the output directory passed by CMake (SCRIPT_ARGS), or default to ./build when run standalone
if { $argc >= 1 && [lindex $argv 0] ne "" } {
    set build_dir [file normalize [lindex $argv 0]]
} else {
    set build_dir [file join $script_dir "build"]
}

# Project name and output directory
set prj_name   "m2s_m2s025_basic"
set prj_dir    [file join $build_dir $prj_name]


# Path to your existing IO PDC constraint file (adjust if stored elsewhere)
set io_pdc     [file join $script_dir "constraint" "io" "m2s-creative-demo.pdc"]

# Optional: remove an existing project directory before recreating
if {[file exists $prj_dir]} {
    puts "ERROR: Project directory already exists: $prj_dir"
    puts "Delete/rename it or change 'prj_name' before running this script."
    return -code error
}

# 1. Create the Libero SoC project matching the .prjx device & flow settings
new_project \
    -location $prj_dir \
    -name $prj_name \
    -project_description {} \
    -block_mode 0 \
    -standalone_peripheral_initialization 0 \
    -instantiate_in_smartdesign 1 \
    -ondemand_build_dh 1 \
    -use_relative_path 0 \
    -linked_files_root_dir_env {} \
    -hdl {VERILOG} \
    -family {SmartFusion2} \
    -die {PA4M2500_N} \
    -package {vf256} \
    -speed {STD} \
    -die_voltage {1.2} \
    -part_range {COM} \
    -adv_options {DSW_VCCA_VOLTAGE_RAMP_RATE:100_MS} \
    -adv_options {IO_DEFT_STD:LVTTL} \
    -adv_options {PLL_SUPPLY:PLL_SUPPLY_33} \
    -adv_options {RESERVEMIGRATIONPINS:1} \
    -adv_options {RESTRICTPROBEPINS:0} \
    -adv_options {RESTRICTSPIPINS:0} \
    -adv_options {SYSTEM_CONTROLLER_SUSPEND_MODE:0} \
    -adv_options {TEMPR:COM} \
    -adv_options {VCCI_1.2_VOLTR:COM} \
    -adv_options {VCCI_1.5_VOLTR:COM} \
    -adv_options {VCCI_1.8_VOLTR:COM} \
    -adv_options {VCCI_2.5_VOLTR:COM} \
    -adv_options {VCCI_3.3_VOLTR:COM} \
    -adv_options {VOLTR:COM}

# 2. Match HDL language standards from the original project
project_settings \
    -verilog_mode {SYSTEM_VERILOG} \
    -vhdl_mode {VHDL_2008}

# 3. Source the recursive SmartDesign/HDL script from its own directory
set orig_dir [pwd]
cd $script_dir
source [file join $script_dir "m2s_creative_demo_top_recursive.tcl"]
cd $orig_dir

# 4. Set the top-level root module and generate the SmartDesign hierarchy
set_root -module {m2s_creative_demo_top::work}
generate_component -component_name {m2s_creative_demo_top} -recursive 1
build_design_hierarchy

# 5. Import IO PDC constraints (if present) and derive SDC timing constraints
if {[file exists $io_pdc]} {
    import_files -io_pdc $io_pdc
} else {
    puts "WARNING: IO PDC file not found at: $io_pdc"
}

derive_constraints_sdc

set derived_sdc [file join $prj_dir "constraint" "m2s_creative_demo_top_derived_constraints.sdc"]
set imported_pdc [file join $prj_dir "constraint" "io" "m2s-creative-demo.pdc"]

# Associate derived SDC with Synthesis and Verify Timing
if {[file exists $derived_sdc]} {
    organize_tool_files -tool {SYNTHESIZE} \
        -file $derived_sdc \
        -module {m2s_creative_demo_top::work} \
        -input_type {constraint}

    organize_tool_files -tool {VERIFYTIMING} \
        -file $derived_sdc \
        -module {m2s_creative_demo_top::work} \
        -input_type {constraint}
}

# Associate IO PDC + derived SDC with Place and Route
if {[file exists $imported_pdc] && [file exists $derived_sdc]} {
    organize_tool_files -tool {PLACEROUTE} \
        -file $imported_pdc \
        -file $derived_sdc \
        -module {m2s_creative_demo_top::work} \
        -input_type {constraint}
} elseif {[file exists $imported_pdc]} {
    organize_tool_files -tool {PLACEROUTE} \
        -file $imported_pdc \
        -module {m2s_creative_demo_top::work} \
        -input_type {constraint}
}

# 6. Save the project
save_project
puts "INFO: Libero project '$prj_name' created successfully in $prj_dir"