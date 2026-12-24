# A5 session: scene domestic/Enhanced/LOT8/Main/LOT8Intro (i2xD unit): the Stage editor's object editor on a director, a container and a channel row
# (ed_stage_objects.tcl). Select with ARTIST_STEPS=editors_a5_objects.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_stage.tcl
source $d/ed_stage_objects.tcl
stage_open
scenario_stage_objects
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
