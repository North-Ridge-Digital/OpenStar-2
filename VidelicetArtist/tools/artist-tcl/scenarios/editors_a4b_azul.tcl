# A4b editor session 1: scene domestic/Azul/Main/7DayForecastHigh (i2xD unit): the Light and Camera editors, the Setup menus (Background / Video / Rendering / Plugin / Clipper /
# Virtual Set / Camera tabs) and the container editors of the A4b objects, through the real UI. Select with ARTIST_STEPS=editors_a4b_azul.tcl; ARTIST_A4B_ONLY (a list of scenario
# names) restricts the run while a scenario is being brought up. Needs the plugin catalog (ARTIST_PLUGIN_CATALOG).
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 30000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 3000
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
foreach f {ed_light ed_camera ed_setup ed_objects} {source $d/$f.tcl}
set only {}
if {[info exists ::env(ARTIST_A4B_ONLY)]} {set only $::env(ARTIST_A4B_ONLY)}
proc selected {name} {global only; return [expr {[llength $only] == 0 || [lsearch -exact $only $name] >= 0}]}
if {[selected light]} {scenario_light}
if {[selected camera]} {scenario_camera}
if {[selected objects]} {scenario_objects}
if {[selected setup] || [llength [lsearch -all -glob $only setup_*]] > 0} {scenario_setup}
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
