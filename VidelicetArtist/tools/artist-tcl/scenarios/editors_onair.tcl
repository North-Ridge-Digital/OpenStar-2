# Session onair: the On Air application and the Post application, entered and left with their buttons (ed_onair.tcl). Select with ARTIST_STEPS=editors_onair.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2000
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_onair.tcl
foreach s {scenario_onair scenario_post} {
    if {[catch {$s} err]} {drv_check "$s ran to its end" 0 $err}
}
drv_finish
