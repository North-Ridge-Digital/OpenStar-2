# A4a editor session 2: scene domestic/Enhanced/LDLLive/Main/SpecialMessage (i2xD unit). Text editor (with its Geometry editor), Material editor (inline material), Alpha editor,
# Window mask editor, plugin geometry editor (Noggi), through the real UI. Select with ARTIST_STEPS=editors_special.tcl; needs the plugin catalog (ARTIST_PLUGIN_CATALOG) for the
# plugin geometry editor.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
foreach f {ed_text ed_material ed_alpha ed_window_mask ed_plugin_geom} {source $d/$f.tcl}
scenario_text "1/1/1/2"
scenario_material "1/1"
scenario_alpha "1/1/1/2"
scenario_window_mask "1/1/1/2"
scenario_plugin_geom "1/1/1/1/1" Noggi
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
