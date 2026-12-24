# (c)/(e) the container under the mouse: pick, move (left button), axis lock (Shift), move in depth (left + middle), the 0.2 s drag delay, locked containers, undo; and
# DROP / UNPROJECT / a real drag and drop of a pool icon onto the viewport. Sourced by ed_viewport.tcl.
proc pos_values {path} {return [string trim [cpos $path]]}
proc scenario_viewport_drag {} {
    lassign $::vp_geo ax ay bx by cx cy dx dy scale w h
    set loc [container_location $::scene_name "1/1"]
    vp_click $ax $ay
    set hlist [select_container "1/1"]
    open_property $hlist "1/1" $loc TRANSFORMATION
    set ed [drv_obj TRANSFORMATION_EDITOR]
    set pos_x [drv_var $ed TRANSFORMATION_EDITOR pos_x]; set pos_y [drv_var $ed TRANSFORMATION_EDITOR pos_y]; set pos_z [drv_var $ed TRANSFORMATION_EDITOR pos_z]
    vp_click $ax $ay
    drv_check "the click on box A selects it again (the tree shows it)" [expr {[edited_path] eq "1/1"}] [edited_path]
    frame_snapshot d0
    lassign [pos_values "1/1"] x0 y0 z0
    # ---- left button drag: the container stays under the cursor ----
    lassign [undo_state] u0 r0
    set mx [expr {int($ax + 60) - int($ax)}]; set my [expr {int($ay + 40) - int($ay)}]
    vp_drag $ax $ay [expr {$ax + 60}] [expr {$ay + 40}] left 350 8
    lassign [pos_values "1/1"] x1 y1 z1
    set ex [expr {$x0 + $mx / $scale}]; set ey [expr {$y0 - $my / $scale}]
    drv_check "a left drag of $mx,$my pixels moves box A by the same distance in the scene (expected $ex $ey)" [expr {abs($x1 - $ex) < 0.3 && abs($y1 - $ey) < 0.3 && abs($z1 - $z0) < 0.01}] "position $x0 $y0 $z0 -> $x1 $y1 $z1"
    drv_check "the Transformation editor shows the dragged position (TRANSFORMATION message)" [expr {abs([$pos_x get] - $x1) < 0.01 && abs([$pos_y get] - $y1) < 0.01}] "widget [$pos_x get] [$pos_y get]"
    lassign [undo_state] u1 r1
    drv_check "the drag made one undo step" [expr {$u1 == $u0 + 1}] "undo $u0 -> $u1"
    frame_snapshot d1
    lassign [artist_frame diff d0 d1] count
    drv_check "the render window shows box A moved" [expr {$count > 5000}] "$count pixels differ"
    ui_undo
    lassign [pos_values "1/1"] x2 y2 z2
    drv_check "UI Undo puts the container back" [expr {abs($x2 - $x0) < 0.0001 && abs($y2 - $y0) < 0.0001 && abs($z2 - $z0) < 0.0001}] "position $x2 $y2 $z2"
    drv_check "the Transformation editor shows the restored position" [expr {abs([$pos_x get] - $x0) < 0.01 && abs([$pos_y get] - $y0) < 0.01}] "widget [$pos_x get] [$pos_y get]"
    frame_snapshot d2
    lassign [artist_frame diff d0 d2] count
    drv_check "the render window is back to the first frame after the undo" [expr {$count == 0}] "$count pixels differ"
    # ---- a quick drag (everything within 0.2 s of the press) does not move anything ----
    vp_move $ax $ay
    artist_input button left down
    artist_input move [expr {[winfo rootx $::vp_frame] + int($ax) + 50}] [expr {[winfo rooty $::vp_frame] + int($ay)}]
    artist_input button left up
    drv_wait 900
    lassign [pos_values "1/1"] x3 y3 z3
    drv_check "a drag within 0.2 s moves nothing (editor_action_timer)" [expr {abs($x3 - $x0) < 0.0001 && abs($y3 - $y0) < 0.0001}] "position $x3 $y3 $z3"
    # ---- Shift locks the axis that moved less ----
    set mx [expr {int($ax + 60) - int($ax)}]
    vp_drag $ax $ay [expr {$ax + 60}] [expr {$ay + 10}] left 350 6 [list 16]
    lassign [pos_values "1/1"] x4 y4 z4
    drv_check "Shift + left drag keeps y and moves x by [expr {$mx / $scale}]" [expr {abs($x4 - ($x0 + $mx / $scale)) < 0.3 && abs($y4 - $y0) < 0.0001}] "position $x4 $y4 $z4"
    ui_undo
    # ---- left + middle: move in depth along the viewing ray of the picked point ----
    vp_move $ax $ay
    vp_button left down
    drv_wait 400
    vp_button middle down
    drv_wait 400
    for {set i 1} {$i <= 6} {incr i} {vp_move [expr {$ax + 4 * $i}] $ay; drv_wait 120}
    vp_button middle up
    vp_button left up
    drv_wait 900
    lassign [pos_values "1/1"] x5 y5 z5
    # the picked point on the box plane and the camera define the ray the box slides along
    lassign [px_to_world [expr {int($ax)}] [expr {int($ay)}]] wx wy
    set rx $wx; set ry $wy; set rz -500
    set vx [expr {$x5 - $x0}]; set vy [expr {$y5 - $y0}]; set vz [expr {$z5 - $z0}]
    set cross [expr {sqrt(pow($vy * $rz - $vz * $ry, 2) + pow($vz * $rx - $vx * $rz, 2) + pow($vx * $ry - $vy * $rx, 2))}]
    set norm [expr {sqrt($vx * $vx + $vy * $vy + $vz * $vz) * sqrt($rx * $rx + $ry * $ry + $rz * $rz)}]
    drv_check "left + middle drag to the right moves box A toward the camera along the ray through the picked point" [expr {$vz > 5 && $norm > 0 && $cross / $norm < 0.01}] "position $x0 $y0 $z0 -> $x5 $y5 $z5 (sine of the angle to the ray [expr {$cross / $norm}])"
    ui_undo
    lassign [pos_values "1/1"] x6 y6 z6
    drv_check "UI Undo puts box A back after the depth move" [expr {abs($x6 - $x0) < 0.0001 && abs($y6 - $y0) < 0.0001 && abs($z6 - $z0) < 0.0001}] "position $x6 $y6 $z6"
    # ---- middle button: the trackball turns the container; a horizontal drag of 40 pixels turns it about the screen's vertical axis by about 2 * asin(dp / 1.6) = 5 degrees
    # (dp = 40 * 2 / 1150 in normalised window coordinates), right: positive rotation about y ----
    set rot0 [string trim [engine "$loc*TRANSFORMATION*ROTATION GET"]]
    lassign [undo_state] u2 r2
    vp_drag $ax $ay [expr {$ax + 40}] $ay middle 0 6
    set rot1 [string trim [engine "$loc*TRANSFORMATION*ROTATION GET"]]
    lassign $rot1 rx ry rz
    drv_check "a horizontal middle drag of 40 pixels to the right turns box A about y by about 5 degrees (x and z small: the box is seen from the side, not along its axis)" [expr {$ry > 3.5 && $ry < 6.5 && abs($rx) < 2 && abs($rz) < 2}] "rotation $rot0 -> $rot1"
    lassign [undo_state] u3 r3
    drv_check "the rotation made one undo step" [expr {$u3 == $u2 + 1}] "undo $u2 -> $u3"
    open_property $hlist "1/1" $loc TRANSFORMATION
    frame_snapshot t1
    lassign [artist_frame diff d0 t1] count
    drv_check "the render window shows the turned box" [expr {$count > 1000}] "$count pixels differ"
    ui_undo
    drv_check "UI Undo takes the rotation back" [expr {[string trim [engine "$loc*TRANSFORMATION*ROTATION GET"]] eq $rot0}] [engine "$loc*TRANSFORMATION*ROTATION GET"]
    # ---- a locked container is selected but not moved ----
    engine "$loc*LOCK SET 1"
    drv_wait 300
    vp_drag $ax $ay [expr {$ax + 60}] [expr {$ay + 40}] left 350 6
    lassign [pos_values "1/1"] x7 y7 z7
    drv_check "a locked container (the lock icon) is not moved by the mouse" [expr {abs($x7 - $x0) < 0.0001 && abs($y7 - $y0) < 0.0001 && [edited_path] eq "1/1"}] "position $x7 $y7 $z7 edited [edited_path]"
    engine "$loc*LOCK SET 0"
    drv_wait 300
}
