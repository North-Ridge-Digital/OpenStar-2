# Window placement probe: after the scene opened, read the real window rectangles (GetWindowRect through the host's artist_window_rect) of the main window, of every toplevel
# and of the render window, against the work area of the monitor each lies on; checks that none runs off its monitor. A readout, nothing is clicked. Not part of a test run.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
proc inside {rect} {
    lassign $rect x y w h wx wy ww wh
    return [expr {$x >= $wx && $y >= $wy && $x + $w <= $wx + $ww && $y + $h <= $wy + $wh}]
}
set main [artist_window_rect [wm frame .]]
drv_log "probe: main window (left top width height | work area) $main; screen as the scripts see it [winfo screenwidth .]x[winfo screenheight .]; virtual screen env: [expr {[info exists ::env(ARTIST_VIRTUAL_SCREEN)] ? $::env(ARTIST_VIRTUAL_SCREEN) : {none}}]"
drv_check "the main window lies inside the work area of one monitor" [inside $main] $main
foreach t [winfo children .] {
    if {[winfo toplevel $t] ne $t || ![winfo ismapped $t]} continue
    set r [artist_window_rect [wm frame $t]]
    drv_log "probe: toplevel $t $r"
    drv_check "toplevel $t lies inside the work area" [inside $r] $r
}
set vp ""
foreach n {1 2 3 4} {
    set hex [drv_ask "EDITOR*$n WINDOW_GET_ID"]
    drv_log "probe: EDITOR*$n window id $hex"
}
set size [drv_ask "MAIN*SYSTEM_GLOBALS*EDITOR_SIZE GET"]
drv_log "probe: EDITOR_SIZE $size (the render area of the scene editor)"
set stack [list .]
while {[llength $stack]} {
    set w [lindex $stack 0]; set stack [lrange $stack 1 end]
    if {[format 0x%x [winfo id $w]] eq [string trim [drv_ask "EDITOR*1 WINDOW_GET_ID"]]} {
        drv_log "probe: render frame $w [winfo width $w]x[winfo height $w] at [winfo rootx $w],[winfo rooty $w]"
        set r [artist_window_rect [format 0x%x [winfo id $w]]]
        drv_log "probe: render window rect $r"
        break
    }
    foreach c [winfo children $w] {lappend stack $c}
}
drv_shot window_probe
drv_finish
