# Session scene_tools: the scene editor's side tools (ed_scene_tools.tcl) on domestic/Azul/Back/Back (I: unit, read only). Select with ARTIST_STEPS=editors_scene_tools.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/a6_lib.tcl
source $d/ed_scene_tools.tcl
foreach s {scenario_search scenario_grid scenario_camera_selector scenario_control_channels} {
    if {[catch {$s} err]} {drv_check "$s ran to its end" 0 $err}
}
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
