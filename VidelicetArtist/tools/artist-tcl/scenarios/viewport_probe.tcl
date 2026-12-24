# Bring-up probe of the render window input (A4c): opens nothing itself (open_edit.tcl did), looks at the render area and sends one real click.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 3000
proc render_frame {n} {
    set hex [drv_ask "EDITOR*$n WINDOW_GET_ID"]
    foreach w [lsort [winfo children .]] {}
    set stack [list .]
    while {[llength $stack]} {
        set w [lindex $stack 0]; set stack [lrange $stack 1 end]
        if {[format 0x%x [winfo id $w]] eq $hex} {return $w}
        foreach c [winfo children $w] {lappend stack $c}
    }
    return ""
}
set f [render_frame 1]
drv_log "render frame 1: $f hex [drv_ask {EDITOR*1 WINDOW_GET_ID}] at [winfo rootx $f],[winfo rooty $f] size [winfo width $f]x[winfo height $f]; screen [artist_input screen]"
drv_log "engine camera [drv_ask {EDITOR*1 DEFAULT_CAMERA_GET}]"
set sx [expr {[winfo rootx $f] + 150}]; set sy [expr {[winfo rooty $f] + 100}]
drv_shot viewport_probe_0
artist_input move $sx $sy
drv_wait 300
artist_input button left down
drv_wait 100
artist_input button left up
drv_wait 1500
drv_shot viewport_probe_1
drv_log "edited object: [drv_ask "SCENE*[string range $::location 6 end] EDITED_OBJECT GET"]"
drv_finish
