# Colour editor session (2026-12-18, after update_color_selector was reconstructed): scene domestic/Enhanced/LDLLive/Main/SpecialMessage (i2xD unit), the Material editor of
# container 1/1 with its COLOR_EDIT, through the real UI (Tk events). Select with ARTIST_STEPS=editors_color.tcl (run_editors.ps1 -Sessions color).
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
foreach f {ed_material ed_color} {source $d/$f.tcl}
scenario_color [expr {[info exists ::env(ARTIST_COLOR_PATH)] ? $::env(ARTIST_COLOR_PATH) : "1/1"}]
drv_finish
