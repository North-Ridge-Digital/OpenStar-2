# A4a editor session 2, IntelliStar 2 HD unit equivalent of editors_special.tcl: the HD unit (G:\i2cards\intellistar2hd) has no SpecialMessage scene; its
# domestic/Enhanced/LDLLive/Main/1DayForecast carries the same editors (artist_scene_find / artist_scene_dump 2026-12-18): text with alpha and window mask on 1/2/1/1
# (TimeOfDay), inline material on 1/2/1 (TimeOfDay_Control), Noggi on 1/2/2/1/1. Select with ARTIST_STEPS=editors_special_hd.tcl (run_editors.ps1 session special_hd).
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
foreach f {ed_text ed_material ed_alpha ed_window_mask ed_plugin_geom} {source $d/$f.tcl}
scenario_text "1/2/1/1"
scenario_material "1/2/1"
scenario_alpha "1/2/1/1"
scenario_window_mask "1/2/1/1"
scenario_plugin_geom "1/2/2/1/1" Noggi
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
