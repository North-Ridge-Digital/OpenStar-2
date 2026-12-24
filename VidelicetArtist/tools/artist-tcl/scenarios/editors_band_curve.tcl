# Session bandcurve: COLOR_BAND_EDIT and INTERPOLATION_EDIT in the TFXPlusPlus editor (ed_band_curve.tcl), scene domestic/Azul/Back/Back (i2xD unit, read only, not
# saved): TFXPlusPlus added from the Function pool onto the clouds' container 1/1/2/1/1/1 as the plugin session does. Select with ARTIST_STEPS=editors_band_curve.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/a6_lib.tcl
foreach f {ed_light ed_plugin_geom ed_plugin_function ed_plugin_function2 ed_plugin_custom ed_band_curve} {source $d/$f.tcl}
set path "1/1/2/1/1/1"
set loc [scenario_function_add $path TFXPlusPlus]
if {$loc ne ""} {
    set hlist [select_container $path]
    drv_check "container $path has the function TFXPlusPlus" [open_property $hlist $path $loc "FUNCTION*TFXPlusPlus"] [engine "$loc*PROPERTIES GET"]
    settle
    if {[catch {scenario_band_curve TFXPLUSPLUS_EDIT "$loc*FUNCTION*TFXPlusPlus"} err]} {drv_check "scenario_band_curve ran to its end" 0 "$err [string range $::errorInfo 0 300]"}
}
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
