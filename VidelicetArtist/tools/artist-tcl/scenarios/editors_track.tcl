# A4a editor session 4: scene domestic/Enhanced/LDLLOT8/Main/1DayForecast (i2xD unit): a window mask that tracks another container (control channel target 1/2/2/1/1): the Window
# mask editor shows the tracked container's name, disables its fields while the tracking is active, and its Reset button clears the tracking. Select with ARTIST_STEPS=editors_track.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_window_mask.tcl
scenario_window_mask "1/2/2/2"
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
