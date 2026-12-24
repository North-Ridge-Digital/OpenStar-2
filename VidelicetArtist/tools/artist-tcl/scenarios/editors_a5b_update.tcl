# A5b session: the timeline's Update button on vptest/AnimKeys. Select with ARTIST_STEPS=editors_a5b_update.tcl or run_editors.ps1 -Sessions a5b_update.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
set ::env(ARTIST_DUMP_POSE) 1
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_stage.tcl
source $d/ed_keyframe.tcl
stage_open
kf_init
scenario_kf_update
drv_finish