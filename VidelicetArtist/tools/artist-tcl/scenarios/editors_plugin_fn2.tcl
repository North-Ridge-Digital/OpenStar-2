# Function plugin editors, part 2 (ARTIST_PLUGIN_EDITORS.md): scene domestic/Azul/Main/36hrAnimatedForecast2 (i2xD unit, read only). ControlObject (root container) with its GUI rules,
# ControlDPObject, Maxsize with the saved values. Select with ARTIST_STEPS=editors_plugin_fn2.tcl; needs the plugin catalog with the GUI rules (ARTIST_PLUGIN_CATALOG).
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
foreach f {ed_light ed_plugin_geom ed_plugin_function ed_plugin_function2} {source $d/$f.tcl}
scenario_function_controlobject "1"
scenario_function_generic "1/1/1/2/1/1/1/2/2/3" Maxsize
scenario_function_stop "1/1/1/2/2/2/1/2/1" ControlDPObject
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
