# A6a: the database sessions in one host session (run_proof.ps1 -Scenario a6_all): the databases against the file system, what they write, the Material database, an image import.
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/a6_lib.tcl
source $d/a6_helpers.tcl
# the stage scenarios end with drv_finish: only the last one may
rename drv_finish drv_finish_real
proc drv_finish {} {}
source $d/a6_browse.tcl
source $d/a6_write.tcl
source $d/a6_material.tcl
source $d/a6_import.tcl
source $d/a6_editors.tcl
drv_finish_real
