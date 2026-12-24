# (b) camera navigation with the original's mode keys: I (direction), P (position), U (zoom), O (orbit) + mouse buttons. It edits camera 1 of the SCENE (Rendercamera::set_em_*
# change the camera object, remember_start "Direction" / "Position" / "Zoom" make the undo step), not a camera of the editor. Sourced by ed_viewport.tcl.
proc nav_drag {key button dx dy} {
    lassign $::vp_geo ax ay bx by cx cy dx0 dy0 scale w h
    # an empty part of the frame inside the visible screen area (right of the boxes)
    set x0 520; set y0 200
    # a click on the empty background gives the render window the keyboard focus (OCS::SetInputFocus on a button press): otherwise the key would be typed into an entry
    vp_click $x0 $y0
    set before [undo_state]
    # the key goes down first, the button next; the key goes up while the button is still down (that closes the undo step: SCENE_EDITOR::OnKeyUp 0064BF30), then the button
    vp_drag $x0 $y0 [expr {$x0 + $dx}] [expr {$y0 + $dy}] $button 150 6 [list $key] 1
    return [list $before [undo_state]]
}
proc saved_camera {} {
    # the scene as the UI's Save writes it, read with the independent A1 parser: camera 1 position and direction
    drv_check "the UI's Save wrote the scene" [ui_save] $::save_file
    set d [dump_load $::save_file]
    return [list [dict get $d "-|camera1.position"] [dict get $d "-|camera1.direction"] [dict get $d "-|camera1.pan"] [dict get $d "-|camera1.tilt"] [dict get $d "-|camera1.fovy"]]
}
proc scenario_viewport_navigation {} {
    set key_I 73; set key_O 79; set key_P 80; set key_U 85
    drv_log "camera 1 before: position [cam_pos] pan [cam PAN] tilt [cam TILT] fovy [cam ZOOM]"
    frame_snapshot n0
    # I + left button: pan = remember_pan - (start_x - x) * 0.1
    lassign [nav_drag $key_I left 40 0] u0 u1
    drv_check "I + left drag of 40 pixels pans camera 1 of the scene by 4.0 degrees" [expr {abs([cam PAN] - 4.0) < 0.001}] "pan [cam PAN]"
    drv_check "the drag made one undo step (closed by the key release)" [expr {[lindex $u1 0] == [lindex $u0 0] + 1}] "undo state $u0 -> $u1"
    frame_snapshot n1
    lassign [artist_frame diff n0 n1] count
    drv_check "the render window shows the panned camera" [expr {$count > 5000}] "$count pixels differ"
    lassign [saved_camera] pos dir pan tilt fovy
    # Update_Direction: the direction vector keeps its length 600 and is turned by the pan
    drv_check "the saved file carries the new pan and the direction turned with it" [expr {abs($pan - 4.0) < 0.001 && abs([lindex $dir 0] - (-600 * sin(4.0 * 3.14159265358979 / 180))) < 0.01 && abs([lindex $dir 2] - (-600 * cos(4.0 * 3.14159265358979 / 180))) < 0.01}] "pan $pan direction $dir"
    ui_undo
    drv_check "UI Undo takes the pan back" [expr {abs([cam PAN]) < 0.001}] "pan [cam PAN]"
    # I + middle button: tilt = (start_y - y) * 0.1 with y up; the mouse moves 30 pixels down: tilt +3
    nav_drag $key_I middle 0 30
    drv_check "I + middle drag of 30 pixels down tilts camera 1 by 3.0 degrees" [expr {abs([cam TILT] - 3.0) < 0.001}] "tilt [cam TILT]"
    ui_undo
    # P + left: moves the camera by the mouse offset since the last event: x moves by old_x - x = -20
    nav_drag $key_P left 20 0
    lassign [cam_pos] px py pz
    drv_check "P + left drag of 20 pixels moves camera 1 by -20 in x" [expr {abs($px + 20) < 0.001 && abs($py) < 0.001 && abs($pz - 500) < 0.001}] "position [cam_pos]"
    ui_undo
    drv_check "UI Undo takes the move back" [expr {abs([lindex [cam_pos] 0]) < 0.001}] "position [cam_pos]"
    # U + left: fovy = remember_fovy - (start_x - x) * 0.1 = 45 + 3
    nav_drag $key_U left 30 0
    drv_check "U + left drag of 30 pixels widens fovy to 48" [expr {abs([cam ZOOM] - 48.0) < 0.001}] "fovy [cam ZOOM]"
    ui_undo
    # O + left: orbit around the point of interest (position + direction = 0 0 -100): the point stays, the distance to it stays 600, the camera moved and looks at it
    nav_drag $key_O left 30 0
    lassign [saved_camera] pos dir pan tilt fovy
    set poi [list [expr {[lindex $pos 0] + [lindex $dir 0]}] [expr {[lindex $pos 1] + [lindex $dir 1]}] [expr {[lindex $pos 2] + [lindex $dir 2]}]]
    set dist [expr {sqrt([lindex $pos 0] * [lindex $pos 0] + [lindex $pos 1] * [lindex $pos 1] + ([lindex $pos 2] + 100) * ([lindex $pos 2] + 100))}]
    # the camera looks along (0 0 -1) turned by pan and tilt: that direction must point from the position at the point of interest
    set look [list [expr {-sin($pan * 3.14159265358979 / 180) * cos($tilt * 3.14159265358979 / 180)}] [expr {sin($tilt * 3.14159265358979 / 180)}] [expr {-cos($pan * 3.14159265358979 / 180) * cos($tilt * 3.14159265358979 / 180)}]]
    drv_log "after O + left: position $pos direction $dir pan $pan tilt $tilt point of interest $poi look $look"
    drv_check "O + left drag orbits camera 1 around the point of interest (the camera moved, the point and the distance 600 stay)" \
        [expr {abs([lindex $pos 0]) > 1 && abs([lindex $poi 0]) < 0.05 && abs([lindex $poi 1]) < 0.05 && abs([lindex $poi 2] + 100) < 0.05 && abs($dist - 600) < 0.05}] "position $pos point $poi distance $dist"
    drv_check "after the orbit the camera's rotation looks at the point of interest" \
        [expr {abs([lindex $look 0] * 600 - [lindex $dir 0]) < 0.1 && abs([lindex $look 2] * 600 - [lindex $dir 2]) < 0.1}] "look*600 [expr {[lindex $look 0] * 600}] [expr {[lindex $look 2] * 600}] direction $dir"
    ui_undo
    drv_check "UI Undo takes the orbit back" [expr {abs([cam PAN]) < 0.001 && abs([lindex [cam_pos] 0]) < 0.001}] "pan [cam PAN] position [cam_pos]"
}
