# bring-up scenario: open a scene, click the first container of the Scene Tree, log what the editors send. (Not a test: it only looks.)
set location $env(ARTIST_OPEN_SCENE)
set stack [$objects(app_control) get_editor_stack SCENE]
drv_log "open $location"
set result [$stack open SCENE_EDIT $location]
drv_log "open returned <$result>"
drv_wait 1500
set tree [drv_obj TREE_EDITOR]
drv_log "tree editor: $tree"
set hlist [drv_var $tree TREE_EDITOR tree_hlist]
drv_log "tree hlist: $hlist children: [$hlist info children]"
foreach entry [$hlist info children] {
    drv_log "entry $entry bbox [$hlist info bbox $entry] text [$hlist item cget $entry 0 -text]"
}
set entry [lindex [$hlist info children] 0]
set bbox [$hlist info bbox $entry]
drv_log "click on the name of $entry"
drv_click $hlist [expr {[lindex $bbox 2] - 4}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
drv_wait 1500
drv_log "selected: [$hlist info selection]"
drv_finish
