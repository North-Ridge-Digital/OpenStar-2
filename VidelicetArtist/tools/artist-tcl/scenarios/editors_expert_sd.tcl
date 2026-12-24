# A4a editor session 3, i2 SD unit equivalent of editors_expert.tcl (the SD unit has no AzulLDL/Main/TextForecast): scene domesticSD/AzulLDL/Back/Back, expert container
# 1/1/2 (flare_corner) and the text with properties 1/2/1/1 (hour). Select with ARTIST_STEPS=editors_expert_sd.tcl (run_editors.ps1 session expert_sd).
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
foreach f {ed_expert ed_text} {source $d/$f.tcl}
scenario_expert "1/1/2"
scenario_text_with_properties "1/2/1/1"
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
