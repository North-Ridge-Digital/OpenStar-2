# Bring-up probe (A5): after the scene opened, switch the scene editor to the Stage mode and log what the Stage editor shows: tree rows and the animation area widget's
# rows. Not a test. Sourced by open_edit.tcl through ARTIST_STEPS.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
source [file join [file dirname [info script]] editors_common.tcl]
set se $::objects(SCENE_EDIT)
set frame [drv_var $se SCENE_EDIT scene_app_frame]
drv_log "probe: scene app frame $frame; children [winfo children $frame]"
set stage_button $frame.xSTAGE
drv_check "the Stage mode button exists" [winfo exists $stage_button] $stage_button
click_widget $stage_button
drv_wait 4000
set stage [drv_obj STAGE_EDITOR]
drv_log "probe: stage editor object $stage"
set hlist [drv_var $stage STAGE_EDITOR tree_hlist]
drv_log "probe: tree rows: [$hlist info children {}]"
foreach e [all_entries $hlist] {drv_log "probe: row $e text [$hlist entrycget $e -text] data [$hlist entrycget $e -data]"}
set ae [drv_var $stage STAGE_EDITOR animation_editor]
drv_log "probe: animation editor $ae class [winfo class $ae] size [winfo width $ae]x[winfo height $ae] mapped [winfo ismapped $ae]"
drv_log "probe: answer [drv_ask "[$se get_object]*STAGE*ANIMATION GET_DIRECTOR_DATA"]"
drv_shot probe_stage
drv_finish
