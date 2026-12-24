# bring-up scenario 3: open a scene, click the ALPHA icon of a container, look at the alpha editor. (Not a test: it only looks.)
proc all_entries {hlist {parent ""}} {
    set out {}
    foreach e [$hlist info children $parent] {
        lappend out $e
        lappend out {*}[all_entries $hlist $e]
    }
    return $out
}
set location $env(ARTIST_OPEN_SCENE)
set stack [$objects(app_control) get_editor_stack SCENE]
set result [$stack open SCENE_EDIT $location]
drv_log "open returned <$result>"
drv_wait 1000
set tree [drv_obj TREE_EDITOR]
set hlist [drv_var $tree TREE_EDITOR tree_hlist]
foreach e [all_entries $hlist] {
    drv_log "entry $e [$hlist item cget $e 0 -text] bbox [$hlist info bbox $e]"
}
set target ""
foreach e [all_entries $hlist] {
    if {[$hlist item cget $e 0 -text] eq $::env(ARTIST_CONTAINER)} {set target $e}
}
set bbox [$hlist info bbox $target]
set slot [expr {2 + $::env(ARTIST_SLOT)}]
set x [expr {[lindex $bbox 0] + $slot * 34 + 17}]
set y [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
drv_log "click $target slot $slot at $x $y"
drv_click $hlist $x $y
drv_wait 1500
drv_shot explore3_alpha
drv_finish
