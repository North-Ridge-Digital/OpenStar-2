# Session hidden_tools: DEBUG_CONTROL and MAGIC_TOOLS from the Exit button's mouse chords (ed_hidden_tools.tcl). Select with ARTIST_STEPS=editors_hidden_tools.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2000
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_hidden_tools.tcl
foreach s {scenario_debug_control scenario_magic_tools} {
    if {[catch {$s} err]} {drv_check "$s ran to its end" 0 $err}
}
drv_finish
