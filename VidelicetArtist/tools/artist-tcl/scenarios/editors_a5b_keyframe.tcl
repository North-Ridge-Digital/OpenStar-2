# A5b session: scene vptest/AnimKeys (fixture made by build\viewport_fixture.exe from tests/scene_edit/anim_keys.edit, laid into the save root): the keyframe editor of the Stage editor.
# Select with ARTIST_STEPS=editors_a5b_keyframe.tcl or run_editors.ps1 -Sessions a5b_keyframe.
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
scenario_kf_widgets
scenario_kf_edits
scenario_kf_save
scenario_kf_buttons
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish