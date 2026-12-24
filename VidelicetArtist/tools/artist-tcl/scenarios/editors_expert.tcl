# A4a editor session 3: scene domestic/AzulLDL/Main/TextForecast (i2xD unit): the Expert editor on a container that also holds a SHADER (the container editor needs
# CONTAINER*SHADER GET / NAME GET / ACTIVE GET to fill), and a text with per character properties. Select with ARTIST_STEPS=editors_expert.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
foreach f {ed_expert ed_text} {source $d/$f.tcl}
scenario_expert "1/1/3"
scenario_text_with_properties "1/1/1"
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
