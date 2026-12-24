# A4a editor session 4, i2 SD unit equivalent of editors_track.tcl: scene domesticSD/Enhanced/LDLLOT8/Main/1DayForecast, whose tracked window mask is container 1/1/1/1
# (TimeOfDay, tracking 1/1/2/1/1; the i2xD scene's 1/2/2/2 is not in the SD scene). Select with ARTIST_STEPS=editors_track_sd.tcl (run_editors.ps1 session track_sd).
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_window_mask.tcl
scenario_window_mask "1/1/1/1"
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
