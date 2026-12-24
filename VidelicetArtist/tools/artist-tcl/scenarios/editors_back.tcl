# A4a editor session 1: scene domestic/Nemo/LDL/Back/Back (i2xD unit). Container editor + Scene Tree commands, Key editor, Texture editor, mask source / target editors, run
# through the real UI (see editors_lib.tcl). Select with ARTIST_STEPS=editors_back.tcl:
#   run_proof.ps1 -UnitViz <unit> -TclPrefix <prefix> -Scenario open_edit -SceneName domestic/Nemo/LDL/Back/Back -Name a4a_back   (with ARTIST_STEPS set)
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
foreach f {ed_container ed_key ed_texture ed_mask} {source $d/$f.tcl}
scenario_container "1/3" KEY "1/1"
scenario_key "1/3"
scenario_texture "1/2"
scenario_mask "1/3/4" MASK_SOURCE CACHE_SOURCE_EDITOR mask_source.layer
scenario_mask "1/3/2/1" MASK_TARGET CACHE_TARGET_EDITOR mask_target.layer
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
