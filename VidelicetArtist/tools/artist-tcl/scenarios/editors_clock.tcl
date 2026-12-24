# Session clock: CLOCK_SETUP on the Text editor's Clock page and CLOCK_EDIT on a built-in clock geometry (ed_clock.tcl). Select with ARTIST_STEPS=editors_clock.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2000
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_clock.tcl
foreach s {scenario_clock_setup scenario_clock_edit} {
    if {[catch {$s} err]} {drv_check "$s ran to its end" 0 $err}
}
drv_finish
