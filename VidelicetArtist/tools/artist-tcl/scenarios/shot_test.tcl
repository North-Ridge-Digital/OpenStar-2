# diagnostic: do screenshots work and does the event loop keep running afterwards, with an open scene?
if {[info exists env(ARTIST_OPEN_SCENE)] && [info exists env(ARTIST_SHOT_OPEN)]} {
    set stack [$objects(app_control) get_editor_stack SCENE]
    drv_log "open: [$stack open SCENE_EDIT $env(ARTIST_OPEN_SCENE)]"
    drv_wait 2500
}
drv_log "t0"
drv_shot shot_test_a
drv_log "shot a done"
drv_wait 6000
drv_log "after 6s"
drv_shot shot_test_b
drv_log "shot b done"
drv_wait 6000
drv_log "after 6s again"
drv_finish
