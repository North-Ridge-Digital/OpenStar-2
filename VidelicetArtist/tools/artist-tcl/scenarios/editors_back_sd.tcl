# A4a editor session 1, i2 SD unit equivalent of editors_back.tcl: scene domesticSD/Nemo/LDL/Back/Back. The SD scene has no KEY anywhere (no scene of the SD pool has one,
# artist_scene_find 2026-12-18), so the container scenario switches TEXTURE instead of KEY and the Key editor is not exercised; the mask editors use the SD scene's pair on
# layer 8 (source 1/5 TimeTempMask, target 1/3/2/1 Time_Temp). Select with ARTIST_STEPS=editors_back_sd.tcl (run_editors.ps1 session back_sd).
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
foreach f {ed_container ed_texture ed_mask} {source $d/$f.tcl}
scenario_container "1/2" TEXTURE "1/1"
scenario_texture "1/2"
scenario_mask "1/5" MASK_SOURCE CACHE_SOURCE_EDITOR mask_source.layer
scenario_mask "1/3/2/1" MASK_TARGET CACHE_TARGET_EDITOR mask_target.layer
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
