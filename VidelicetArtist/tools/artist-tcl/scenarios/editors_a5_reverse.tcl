# REVERSE playback from the Stage editor (2026-12-18): scene domesticSD/Enhanced/LOT8/Main/LOT8Intro (SD unit; domestic/... on the i2xD unit): the timeline editor's
# R toggle with Start / Cont / Stop and the director editor's Reverse toggle against the engine's reverse playback and the offline renderer (ed_stage.tcl section 5).
# Select with ARTIST_STEPS=editors_a5_reverse.tcl (run_editors.ps1 -Sessions a5_reverse).
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_stage.tcl
source $d/ed_keyframe.tcl
stage_open
scenario_stage_reverse
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
