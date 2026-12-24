# Session clip: the clip editor of the Post application without a device (ed_clip.tcl, via scenario_post of ed_onair.tcl). Select with ARTIST_STEPS=editors_clip.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2000
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_onair.tcl
source $d/ed_clip.tcl
foreach s {scenario_post} {
    if {[catch {$s} err]} {drv_check "$s ran to its end" 0 $err}
}
drv_finish
