# A6b: the Config, Archive and Import views in one host session (run_proof.ps1 -Scenario a6b_all). ARTIST_A6B_PARTS (a space separated list of config archive import) selects parts.
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/a6_lib.tcl
source $d/a6_helpers.tcl
source $d/a6b_lib.tcl
# the unit's files are only read: their modification times are checked again at the end
set ::unit_cfg_mtime [file mtime $::env(ARTIST_UNIT_CFG)]
set parts {config archive import}
if {[info exists ::env(ARTIST_A6B_PARTS)] && $::env(ARTIST_A6B_PARTS) ne ""} {set parts $::env(ARTIST_A6B_PARTS)}
foreach p $parts {source $d/a6b_$p.tcl}
drv_finish
