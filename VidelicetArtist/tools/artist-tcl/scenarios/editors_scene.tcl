# A4a editor session 5: scene level commands on domestic/Nemo/LDL/Back/Back (i2xD unit): Save As, the database listing, Close with IS_CHANGED. Select with ARTIST_STEPS=editors_scene.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_scene_level.tcl
scenario_scene_level A4aCopy
scenario_new_scene A4aNew
drv_finish
