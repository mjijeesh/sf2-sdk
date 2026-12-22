#This Tcl file sources other Tcl files to build the design(on which recursive export is run) in a bottom-up fashion

#Sourcing the Tcl file in which all the HDL source files used in the design are imported or linked
source hdl_source.tcl
build_design_hierarchy

#Sourcing the Tcl files for creating individual components under the top level
source components/m2s_creative_demo_sb.tcl 
source components/m3_sys_soc.tcl 
source components/m2s_creative_demo_top.tcl 
build_design_hierarchy
