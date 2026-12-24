# A4c session: the render viewport on the fixture scene vptest/Boxes (see ed_viewport.tcl). Select with ARTIST_STEPS=editors_viewport.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 30000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 3000
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_light.tcl
source $d/ed_setup.tcl
source $d/ed_viewport.tcl
scenario_viewport
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
