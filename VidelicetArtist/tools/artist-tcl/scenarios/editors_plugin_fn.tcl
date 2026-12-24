# Function plugin editors (ARTIST_PLUGIN_EDITORS.md): scene domestic/Azul/AdCrawl/AdCrawl (i2xD unit). The generated editor of the DataText function (container 1/1/1/1) with the saved
# values, the GUI status rules (lines shown by the values), edits, Undo / Redo, Save; then a function added from the UI's plugin list (FUNCTION SET) on another container and its editor.
# Select with ARTIST_STEPS=editors_plugin_fn.tcl; needs the plugin catalog with the GUI rules (ARTIST_PLUGIN_CATALOG).
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
foreach f {ed_light ed_plugin_geom ed_plugin_function} {source $d/$f.tcl}
scenario_function_datatext "1/1/1/1"
if {[scenario_function_add "1/1/1" Maxsize] ne ""} {
    scenario_function_added "1/1/1" Maxsize
    scenario_function_button "1/1/1" Maxsize
}
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
