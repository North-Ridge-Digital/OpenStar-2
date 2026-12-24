# Plugins with a hand-written editor (ed_plugin_custom.tcl): scene domestic/Azul/Back/Back (i2xD unit, read only). RFxSmoke (the clouds, container 1/1/2/1/1/1) in the
# Geometry editor, TFXPlusPlus added from the Function pool onto the same container, then ImageFx and Wave dropped from the Object pool's
# Built in view onto it (each replaces the container's geometry). Select with ARTIST_STEPS=editors_plugin_custom.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/a6_lib.tcl
foreach f {ed_light ed_plugin_geom ed_plugin_function ed_plugin_function2 ed_plugin_custom} {source $d/$f.tcl}
scenario_custom_geom "1/1/2/1/1/1" RFxSmoke RFXSMOKE_EDIT
scenario_custom_function "1/1/2/1/1/1" TFXPlusPlus TFXPLUSPLUS_EDIT
scenario_custom_geom_add "1/1/2/1/1/1" ImageFx IMAGEFX_EDIT
scenario_custom_geom_add "1/1/2/1/1/1" Wave WAVE_EDIT
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
