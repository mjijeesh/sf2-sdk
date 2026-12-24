# ==============================================================================
# Libero SoC 2025.2 Modular Project Creation & Flow Script
# Target : SmartFusion2 PA4M2500_N (M2S025) - vf256 - STD - COM
#
# Argument Contract (CLI SCRIPT_ARGS or GUI Execute Script Arguments):
#   Optional modifier anywhere in args: CLEAN | RECREATE | FORCE
#   0 args : design=basic,          mode=CREATE,          build_dir=<repo>/build
#   1 arg  : <design|mode>        (defaults: mode=CREATE, build_dir=<repo>/build)
#   2 args : <design> <mode>      (default: build_dir=<repo>/build)
#   3 args : <design> <mode> <build_dir>
#
# Supported Modes:
#   CREATE          - Create project (or open existing with warning), wire sources & constraints
#   SYNTHESIZE      - Create if missing (else open) + SYNTHESIZE
#   PLACE_AND_ROUTE - Create if missing (else open) + SYNTHESIZE + PLACEROUTE
#   VERIFY_TIMING   - Create if missing (else open) + SYNTHESIZE + PLACEROUTE + VERIFYTIMING
#   BITFILE         - Create if missing (else open) + SYNTHESIZE + PLACEROUTE + VERIFYTIMING + bitfile
#   PROGRAM         - Create if missing (else open) + SYNTHESIZE + PLACEROUTE + PROGRAMDEVICE
#   ALL             - Create if missing (else open) + full flow through PROGRAMDEVICE
# ==============================================================================

# ------------------------------------------------------------------------------
# Section 0: Path Discovery & Explicit Argument Validation
# ------------------------------------------------------------------------------
set script_dir  [file normalize [file dirname [info script]]]
set repo_root   [file normalize [file join $script_dir ".."]]
set designs_dir [file join $script_dir "designs"]

set build_dir  [file join $repo_root "build"]
set design_arg "basic"
set run_mode   "CREATE"

set valid_modes {
    CREATE
    SYNTHESIZE
    PLACE_AND_ROUTE
    PNR
    VERIFY_TIMING
    TIMING
    BITFILE
    PROGRAM
    ALL
}

# Collect non-empty argv tokens safely
set raw_tokens {}
if {[info exists argv] && [llength $argv] > 0} {
    foreach tok $argv {
        set trimmed [string trim $tok]
        if {$trimmed ne ""} {
            lappend raw_tokens $trimmed
        }
    }
}

# Extract CLEAN / RECREATE / FORCE modifier before positional parsing
set force_clean 0
set arg_tokens {}
foreach tok $raw_tokens {
    set up [string toupper $tok]
    if {$up in {CLEAN RECREATE FORCE}} {
        set force_clean 1
    } else {
        lappend arg_tokens $tok
    }
}

set argc_norm [llength $arg_tokens]

if {$argc_norm == 1} {
    set a0_upper [string toupper [lindex $arg_tokens 0]]
    if {$a0_upper in $valid_modes} {
        set run_mode $a0_upper
    } else {
        set design_arg [lindex $arg_tokens 0]
    }
} elseif {$argc_norm == 2} {
    set design_arg [lindex $arg_tokens 0]
    set run_mode   [string toupper [lindex $arg_tokens 1]]
} elseif {$argc_norm >= 3} {
    set design_arg [lindex $arg_tokens 0]
    set run_mode   [string toupper [lindex $arg_tokens 1]]
    set build_dir  [file normalize [lindex $arg_tokens 2]]
}

if {$run_mode eq "PNR"}    { set run_mode "PLACE_AND_ROUTE" }
if {$run_mode eq "TIMING"} { set run_mode "VERIFY_TIMING" }

if {$run_mode ni $valid_modes} {
    puts "ERROR: Invalid mode '$run_mode'. Valid modes: $valid_modes"
    return -code error
}

if {[file exists $design_arg]} {
    set manifest [file normalize $design_arg]
} elseif {[file exists [file join $designs_dir $design_arg]]} {
    set manifest [file normalize [file join $designs_dir $design_arg]]
} else {
    set manifest [file normalize [file join $designs_dir "${design_arg}.tcl"]]
}

if {![file exists $manifest]} {
    set avail [lsort [glob -nocomplain -directory $designs_dir -tails *.tcl]]
    puts "ERROR: Design manifest not found: $manifest"
    puts "Available manifests in $designs_dir: $avail"
    return -code error
}

puts "INFO: Loading manifest '$manifest' | design='$design_arg' | mode='$run_mode' | clean=$force_clean | build_dir='$build_dir'"

# Manifest defaults (overridden by sourcing $manifest)
set prj_name           "m2s_basic"
set top_module         "basic_soc"
set top_root           "basic_soc::work"
set include_hdl_source 0
set design_sources     {}
set design_script      ""
set io_pdc_dir         [file join $repo_root "constraints" "common" "io"]
set io_pdc_files       {}
set extra_sdc          ""
set overwrite_prj      0

source $manifest

# Backward-compatible fallback if a manifest still sets design_script
if {[llength $design_sources] == 0 && $design_script ne ""} {
    set design_sources [list $design_script]
}

set prj_dir   [file join $build_dir $prj_name]
set prjx_file [file join $prj_dir "${prj_name}.prjx"]

# ------------------------------------------------------------------------------
# Section 1: Helper Procedures
# ------------------------------------------------------------------------------
proc set_tool_constraints {tool module file_list} {
    if {[llength $file_list] == 0} {
        puts "WARNING: No constraint files to associate with $tool for $module"
        return
    }
    puts "INFO: Associating with $tool ($module): $file_list"
    set cmd [list organize_tool_files -tool $tool]
    foreach f $file_list {
        lappend cmd -file $f
    }
    lappend cmd -module $module -input_type {constraint}
    if {[catch { eval $cmd } err]} {
        puts "WARNING: $tool constraint association note: $err"
    }
}

proc run_stage {tool_name {params ""}} {
    puts "INFO: Running stage $tool_name"
    if {$params ne ""} {
        if {[catch { configure_tool -name $tool_name -params $params } cfg_err]} {
            puts "WARNING: configure_tool($tool_name) note: $cfg_err"
        }
    }
    run_tool -name $tool_name
}

proc create_and_wire_project {} {
    global prj_dir prj_name repo_root include_hdl_source design_sources
    global top_root top_module io_pdc_dir io_pdc_files extra_sdc

    # 1a. Create SmartFusion2 M2S025 project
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

    # 1b. Match HDL language standards
    project_settings \
        -verilog_mode {SYSTEM_VERILOG} \
        -vhdl_mode {VHDL_2008}

    # 1c. Source integrated HDL and SmartDesign component scripts (restore cwd)
    set orig_dir [pwd]
    cd $repo_root
    set src_rc [catch {
        if {$include_hdl_source} {
            set hdl_tcl [file join $repo_root "hdl_source.tcl"]
            if {[file exists $hdl_tcl]} {
                source $hdl_tcl
            }
        }
        foreach src $design_sources {
            if {[file pathtype $src] eq "relative"} {
                set src_path [file join $repo_root $src]
            } else {
                set src_path $src
            }
            if {![file exists $src_path]} {
                error "Design source script not found: $src_path"
            }
            source $src_path
        }
    } src_err]
    cd $orig_dir
    if {$src_rc != 0} {
        return -code $src_rc $src_err
    }

    # 1d. Assign top-level root and generate SmartDesign hierarchy
    set_root -module $top_root
    generate_component -component_name $top_module -recursive 1
    build_design_hierarchy

    # 1e. Import I/O PDC constraints and normalize imported paths
    set imported_pdcs {}
    foreach pdc_name $io_pdc_files {
        set pdc_src [file join $io_pdc_dir $pdc_name]
        if {![file exists $pdc_src]} {
            puts "ERROR: IO PDC file not found: $pdc_src"
            return -code error
        }
        if {[catch { import_files -io_pdc $pdc_src } pdc_err]} {
            puts "WARNING: import_files failed for $pdc_name: $pdc_err"
            continue
        }

        set imported_path [file join $prj_dir "constraint" "io" $pdc_name]
        if {[file exists $imported_path]} {
            set norm_path [file normalize $imported_path]
            if {$norm_path ni $imported_pdcs} { lappend imported_pdcs $norm_path }
        } else {
            set matches [glob -nocomplain [file join $prj_dir "constraint" "**" $pdc_name]]
            if {[llength $matches] > 0} {
                set norm_path [file normalize [lindex $matches 0]]
                if {$norm_path ni $imported_pdcs} { lappend imported_pdcs $norm_path }
            } else {
                puts "WARNING: Imported PDC not found under constraint tree: $pdc_name"
            }
        }
    }

    # 1f. Derive SDC timing constraints and associate tool files cumulatively
    derive_constraints_sdc

    set sdc_files {}
    foreach s [glob -nocomplain [file join $prj_dir "constraint" "*derived_constraints.sdc"]] {
        set norm_s [file normalize $s]
        if {$norm_s ni $sdc_files} { lappend sdc_files $norm_s }
    }

    if {$extra_sdc ne "" && [file exists $extra_sdc]} {
        if {[catch { import_files -sdc $extra_sdc } sdc_err]} {
            puts "WARNING: import_files failed for SDC $extra_sdc: $sdc_err"
        }
        set extra_tail [file tail $extra_sdc]
        set extra_imported [file join $prj_dir "constraint" $extra_tail]
        if {[file exists $extra_imported]} {
            set norm_e [file normalize $extra_imported]
            if {$norm_e ni $sdc_files} { lappend sdc_files $norm_e }
        }
    }

    if {[catch { run_tool -name {CONSTRAINT_MANAGEMENT} } cm_err]} {
        puts "WARNING: CONSTRAINT_MANAGEMENT note: $cm_err"
    }

    set_tool_constraints "SYNTHESIZE"   $top_module $sdc_files
    set_tool_constraints "VERIFYTIMING" $top_module $sdc_files
    set pr_files [concat $sdc_files $imported_pdcs]
    set_tool_constraints "PLACEROUTE"   $top_module $pr_files

    save_project
    puts "INFO: Project '$prj_name' created and constraints associated in $prj_dir"
}

# ------------------------------------------------------------------------------
# Section 2: Ensure Project Exists (Clean Rebuild, Open With Warning, or Create)
# ------------------------------------------------------------------------------
set do_clean [expr {$overwrite_prj || $force_clean}]

if {[file exists $prjx_file]} {
    if {$do_clean} {
        puts "WARNING: Clean rebuild requested; deleting existing project directory: $prj_dir"
        if {[catch {
            open_project -file $prjx_file
            close_project -save 0
        } close_err]} {
            puts "WARNING: close_project note before delete: $close_err"
        }
        file delete -force $prj_dir
        create_and_wire_project
    } else {
        if {$run_mode eq "CREATE"} {
            puts "WARNING: Project already exists at $prjx_file (overwrite_prj=0, CLEAN=0). Opening existing project."
        } else {
            puts "WARNING: Opening existing project: $prjx_file"
        }
        open_project -file $prjx_file
    }
} else {
    if {[file exists $prj_dir]} {
        if {$do_clean} {
            puts "WARNING: Removing incomplete project directory: $prj_dir"
            file delete -force $prj_dir
        } else {
            puts "ERROR: Project folder exists without .prjx: $prj_dir"
            return -code error
        }
    }
    puts "INFO: Project not found; creating before running mode '$run_mode': $prjx_file"
    create_and_wire_project
}

# ------------------------------------------------------------------------------
# Section 3: Backend Flow Execution
# ------------------------------------------------------------------------------
switch -- $run_mode {
    "CREATE" {
        # Already created/opened and saved in Section 2
    }
    "SYNTHESIZE" {
        run_stage "SYNTHESIZE"
        save_project
    }
    "PLACE_AND_ROUTE" {
        run_stage "SYNTHESIZE"
        run_stage "PLACEROUTE"
        save_project
    }
    "VERIFY_TIMING" {
        run_stage "SYNTHESIZE"
        run_stage "PLACEROUTE"
        run_stage "VERIFYTIMING"
        save_project
    }
    "BITFILE" {
        run_stage "SYNTHESIZE"
        run_stage "PLACEROUTE"
        run_stage "VERIFYTIMING"
        if {[catch { run_stage "GENERATEPROGRAMMINGDATA" } pd_err]} {
            puts "WARNING: GENERATEPROGRAMMINGDATA note: $pd_err"
            run_stage "GENERATE_FPGA_ARRAY_DATA"
        }
        if {[catch { run_stage "GENERATEPROGRAMMINGFILE" } pf_err]} {
            puts "WARNING: GENERATEPROGRAMMINGFILE note: $pf_err"
        }
        save_project
    }
    "PROGRAM" {
        run_stage "SYNTHESIZE"
        run_stage "PLACEROUTE"
        run_stage "PROGRAMDEVICE" {prog_action:PROGRAM}
        save_project
    }
    "ALL" {
        run_stage "SYNTHESIZE"
        run_stage "PLACEROUTE"
        run_stage "VERIFYTIMING"
        if {[catch { run_stage "GENERATEPROGRAMMINGDATA" } pd_err]} {
            puts "WARNING: GENERATEPROGRAMMINGDATA note: $pd_err"
            run_stage "GENERATE_FPGA_ARRAY_DATA"
        }
        if {[catch { run_stage "GENERATEPROGRAMMINGFILE" } pf_err]} {
            puts "WARNING: GENERATEPROGRAMMINGFILE note: $pf_err"
        }
        run_stage "PROGRAMDEVICE" {prog_action:PROGRAM}
        save_project
    }
}

puts "INFO: Completed '$prj_name' in mode '$run_mode'"