# A5b bring-up probe 2 (not a test): the rows of the fixture scene vptest/AnimKeys and what the keyframe editor shows for the first key of each.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_stage.tcl
stage_open
set stage [st_stage]
set oe [drv_var $stage STAGE_EDITOR object_editor]
set ae [st_ae]
update idletasks
foreach row [st_rows] {drv_log "probe: row [lrange $row 0 1] keys [llength [lindex $row 3]] [lindex $row 3]"}
drv_shot a5b_probe2
drv_finish