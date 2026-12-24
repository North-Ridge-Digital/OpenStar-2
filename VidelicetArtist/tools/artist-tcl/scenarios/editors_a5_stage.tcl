# A5 session: scene domestic/Enhanced/LOT8/Main/LOT8Intro (i2xD unit): the Stage editor and the timeline against the file, scrub and playback against the offline renderer,
# edits through the widgets with Undo / Redo / Save (ed_stage.tcl). Select with ARTIST_STEPS=editors_a5_stage.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_stage.tcl
stage_open
scenario_stage_widgets
scenario_stage_scrub {0 36 40 46 52 60}
scenario_stage_playback
scenario_stage_edits
drv_check "the scene editor still shows the scene" [expr {[$::objects(SCENE_EDIT) get_object] eq $::location}] [$::objects(SCENE_EDIT) get_object]
drv_finish
