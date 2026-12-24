# Session dyna: DYNA_TEXTURE_EDITOR on a texture holding the pool subscene picture IMAGE*dynamic/layer1 (ed_dyna.tcl). Select with ARTIST_STEPS=editors_dyna.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2000
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_dyna.tcl
foreach s {scenario_dyna_texture} {
    if {[catch {$s} err]} {drv_check "$s ran to its end" 0 $err}
}
drv_finish
