# Session polygon: POLYGON_EDIT on an authored polygon and on a built-in one (ed_polygon.tcl). Select with ARTIST_STEPS=editors_polygon.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2000
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_polygon.tcl
foreach s {scenario_polygon_scene scenario_polygon_builtin} {
    if {[catch {$s} err]} {drv_check "$s ran to its end" 0 $err}
}
drv_finish
