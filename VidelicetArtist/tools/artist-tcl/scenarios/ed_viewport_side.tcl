# (f) the side views in the real UI: the Views mode of the scene editor (MODELLING) shows the extra render windows EDITOR*2..4 (SIDE: FRONT, TOP, LEFT, scene_edit.itk
# 601-604, 1156). With REAL mouse and keyboard events on the native child window of EDITOR*2 (FRONT): pick, move, pan, zoom rectangle, Z key, the grid and the selection overlay.
# Sourced by ed_viewport.tcl. Expectations come from the scene's numbers and the orthographic camera (half height 500, so h / 1000 pixels per unit, the origin in the middle).
proc side_px {x y} {
    set w [winfo width $::vp_frame]; set h [winfo height $::vp_frame]
    set s [expr {$h / 1000.0}]
    return [list [expr {$w / 2.0 + $x * $s}] [expr {$h / 2.0 - $y * $s}] $s]
}
proc is_colour {rgb r g b tol} {
    lassign $rgb red green blue
    return [expr {abs($red - $r) <= $tol && abs($green - $g) <= $tol && abs($blue - $b) <= $tol}]
}
# a pixel of the colour within the columns x-1 .. x+1 of row y
proc colour_near_column {name x y r g b {tol 8}} {
    for {set dx -1} {$dx <= 1} {incr dx} {
        if {[catch {artist_frame pixel $name [expr {int($x) + $dx}] [expr {int($y)}]} rgb]} continue
        if {[is_colour $rgb $r $g $b $tol]} {return 1}
    }
    return 0
}
proc colour_near_row {name x y r g b {tol 8}} {
    for {set dy -1} {$dy <= 1} {incr dy} {
        if {[catch {artist_frame pixel $name [expr {int($x)}] [expr {int($y) + $dy}]} rgb]} continue
        if {[is_colour $rgb $r $g $b $tol]} {return 1}
    }
    return 0
}
proc white_at {name x y} {set rgb [artist_frame pixel $name [expr {int($x)}] [expr {int($y)}]]; return [expr {[lindex $rgb 0] > 200 && [lindex $rgb 1] > 200 && [lindex $rgb 2] > 200}]}
# zoom_to_rectangle (0067CEB0, case 1) for the window rectangle in pixels (x1 y1 x2 y2, from the top): the new half height
proc zoom_top {w h top x1 y1 x2 y2} {
    set a [expr {int(abs((($x2 * 2.0 - $w) * $top / $h) - (($x1 * 2.0 - $w) * $top / $h)))}]
    set gy1 [expr {$h - $y1}]; set gy2 [expr {$h - $y2}]
    set b [expr {int(abs((($gy2 * 2.0 / $h - 1.0) * $top) - (($gy1 * 2.0 / $h - 1.0) * $top)))}]
    set aspect [expr {double($w) / $h}]
    if {$a < 10 || $b < 10} {set a 6; set b 5}
    if {$aspect <= double($a / $b)} {return [expr {$a * 0.5 / $aspect}]}
    return [expr {$b * 0.5}]
}
# the mode button of the scene editor with that label (a radiobutton of scene_edit.itk 307): the way a user changes the layout
proc find_mode_button {label} {
    set stack [list .]
    while {[llength $stack]} {
        set w [lindex $stack 0]; set stack [lrange $stack 1 end]
        if {[winfo class $w] eq "Radiobutton" && ![catch {$w cget -text} t] && $t eq $label && [winfo ismapped $w]} {return $w}
        foreach c [winfo children $w] {lappend stack $c}
    }
    return ""
}
proc scenario_viewport_side {} {
    set main_frame $::vp_frame
    set views [find_mode_button Views]
    drv_check "the Views mode button of the scene editor exists" [expr {$views ne ""}] $views
    click_widget $views
    drv_wait 4000
    foreach n {2 3 4} {set sf($n) [render_frame $n]}
    drv_check "the Views mode maps the three side render areas" [expr {$sf(2) ne "" && $sf(3) ne "" && $sf(4) ne ""}] "frames $sf(2) $sf(3) $sf(4)"
    foreach n {2 3 4} {drv_log "side frame $n: [winfo width $sf($n)]x[winfo height $sf($n)] at [winfo rootx $sf($n)],[winfo rooty $sf($n)] mapped [winfo ismapped $sf($n)]"}
    set ::vp_frame $sf(2)
    set w [winfo width $::vp_frame]; set h [winfo height $::vp_frame]
    lassign [artist_input screen] sw sh
    set visible_w [expr {$sw - [winfo rootx $::vp_frame]}]; set visible_h [expr {$sh - [winfo rooty $::vp_frame]}]
    drv_log "FRONT frame ${w}x$h, visible on screen ${visible_w}x$visible_h"
    drv_wait 1500
    # ---- the frame: the boxes where the orthographic camera puts them, the grid ----
    # start from a known state: nothing selected
    vp_click [expr {$w - 25}] [expr {$h - 25}]
    drv_wait 800
    frame_snapshot sd0
    lassign [side_px -250 120] ax ay s
    lassign [side_px -120 120] bx by _
    lassign [side_px -250 0] cx cy _
    drv_check "FRONT: boxes A, B and C are drawn at the computed pixels (100 units = [expr {int(100 * $s)}] pixels)" \
        [expr {[white_at sd0 [expr {$ax + 7}] [expr {$ay + 7}]] && [white_at sd0 [expr {$bx + 7}] [expr {$by + 7}]] && [white_at sd0 [expr {$cx + 7}] [expr {$cy + 7}]]}] "A $ax,$ay B $bx,$by C $cx,$cy scale $s (a pixel 7 off each centre: a selected box has its axes through the centre)"
    set mx [expr {$w / 2.0}]; set my [expr {$h / 2.0}]
    set row [expr {$h - 12}]
    drv_check "the grid's vertical axis (GRID_MIDDLE_COLOR 0.6 1 0.6) runs through the middle of the view" [colour_near_column sd0 $mx $row 153 255 153 12] ""
    drv_check "the lines every 100 units in GRID_COLOR (0.2) and GRID_LIGHT_COLOR (0.5) on both sides" \
        [expr {[colour_near_column sd0 [expr {$mx + 100 * $s}] $row 51 51 51 10] && [colour_near_column sd0 [expr {$mx + 200 * $s}] $row 128 128 128 10] && [colour_near_column sd0 [expr {$mx - 100 * $s}] $row 51 51 51 10]}] ""
    set col [expr {$w - 12}]
    drv_check "the horizontal axis runs through the middle of the view" [colour_near_row sd0 $col $my 153 255 153 12] ""
    drv_shot viewport_side_0_front
    # TOP and LEFT: the same grid in their own planes (the boxes are flat in the xy plane: edge on)
    foreach n {3 4} {
        set ::vp_frame $sf($n)
        frame_snapshot sdn$n
        set fw [winfo width $::vp_frame]; set fh [winfo height $::vp_frame]
        drv_check "side window $n: the vertical axis in the middle and the horizontal axis (grid)" \
            [expr {[colour_near_column sdn$n [expr {$fw / 2.0}] [expr {$fh - 10}] 153 255 153 12] && [colour_near_row sdn$n [expr {$fw - 10}] [expr {$fh / 2.0}] 153 255 153 12]}] "${fw}x$fh"
    }
    set ::vp_frame $sf(2)
    # ---- a click on A selects it, the Scene Tree follows; the selection's axes and box are drawn in the side view ----
    vp_click $ax $ay
    drv_check "FRONT: a click on box A selects container 1/1 (engine edited object)" [expr {[edited_path] eq "1/1"}] "edited <[edited_path]>"
    drv_check "FRONT: the Scene Tree selection follows" [expr {[tree_selection] eq "1/1"}] "tree <[tree_selection]>"
    frame_snapshot sd1
    set red [near_pixel sd1 [expr {$ax + 60 * $s * 0.9}] $ay 3 {$red > 200 && $green < 60 && $blue < 60}]
    drv_check "the selection's red x axis is drawn in the side view (BB switch)" [expr {$red ne ""}] "<$red>"
    drv_shot viewport_side_1_selected
    # ---- a left drag moves the container in the view plane ----
    lassign [cpos "1/1"] x0 y0 z0
    lassign [undo_state] u0 r0
    set px [expr {int($ax + 40) - int($ax)}]; set py [expr {int($ay + 25) - int($ay)}]
    vp_drag $ax $ay [expr {$ax + 40}] [expr {$ay + 25}] left 350 8
    lassign [cpos "1/1"] x1 y1 z1
    set ex [expr {$x0 + $px / $s}]; set ey [expr {$y0 - $py / $s}]
    drv_check "a left drag of $px,$py pixels moves box A by the same distance in the scene (expected $ex $ey)" [expr {abs($x1 - $ex) < 1.0 / $s && abs($y1 - $ey) < 1.0 / $s && abs($z1 - $z0) < 0.01}] "position $x0 $y0 $z0 -> $x1 $y1 $z1"
    lassign [undo_state] u1 r1
    drv_check "the drag made one undo step" [expr {$u1 == $u0 + 1}] "undo $u0 -> $u1"
    frame_snapshot sd2
    lassign [side_px $x1 $y1] nx ny _
    drv_check "the side view shows A at its new place" [expr {[white_at sd2 [expr {$nx + 10}] [expr {$ny + 10}]]}] "new centre $nx,$ny"
    ui_undo
    lassign [cpos "1/1"] x2 y2 z2
    drv_check "UI Undo puts the container back" [expr {abs($x2 - $x0) < 0.0001 && abs($y2 - $y0) < 0.0001}] "position $x2 $y2 $z2"
    # ---- a left drag on the background pans the view; the document does not change ----
    lassign [undo_state] u2 r2
    frame_snapshot sd3
    set sx0 [expr {$w - 60}]; set sy0 [expr {$h - 60}]
    vp_drag $sx0 $sy0 [expr {$sx0 - 50}] [expr {$sy0 - 30}] left 350 8
    drv_check "panning made no undo step and changed no container" [expr {[lindex [undo_state] 0] == [lindex $u2 0]}] "undo [undo_state]"
    frame_snapshot sd4
    # (a pixel 8 off the centre: the selected box has its axes through the centre)
    set shifted [expr {[white_at sd4 [expr {$ax - 50 + 8}] [expr {$ay - 30 + 8}]] && [white_at sd4 [expr {$cx - 50}] [expr {$cy - 30}]] && ![white_at sd4 [expr {$ax + 8}] [expr {$ay + 8}]]}]
    drv_check "box A and box C are 50 pixels left and 30 up of their old places" $shifted "A [expr {$ax - 50}],[expr {$ay - 30}] C [expr {$cx - 50}],[expr {$cy - 30}]"
    drv_shot viewport_side_2_panned
    # C + drag over a box pans too (OnXButtonDown: key C = pan) and nothing is moved
    lassign [cpos "1/1"] x3 y3 z3
    vp_drag [expr {$ax - 50}] [expr {$ay - 30}] [expr {$ax - 20}] [expr {$ay - 30}] left 350 6 [list 67]
    lassign [cpos "1/1"] x4 y4 z4
    drv_check "C + drag over box A pans and does not move it" [expr {abs($x4 - $x3) < 0.0001 && abs($y4 - $y3) < 0.0001}] "position $x3 $y3 -> $x4 $y4"
    # GRID HOME (Viewingcamera::reset) puts the view back
    engine "EDITOR*2*GRID HOME"
    drv_wait 1500
    frame_snapshot sd5
    drv_check "GRID HOME puts the view back" [expr {[white_at sd5 [expr {$ax + 8}] [expr {$ay + 8}]] && [white_at sd5 $cx $cy]}] ""
    # ---- the zoom rectangle: Z + left drag ----
    set rx1 [expr {$ax - 45}]; set ry1 [expr {$ay - 35}]; set rx2 [expr {$ax + 45}]; set ry2 [expr {$ay + 35}]
    vp_move $rx1 $ry1
    vp_key 90 down
    vp_button left down
    drv_wait 300
    foreach i {1 2 3 4 5 6} {vp_move [expr {$rx1 + ($rx2 - $rx1) * $i / 6.0}] [expr {$ry1 + ($ry2 - $ry1) * $i / 6.0}]; drv_wait 120}
    drv_wait 600
    frame_snapshot sz0
    set frame_red [near_pixel sz0 [expr {($rx1 + $rx2) / 2}] [expr {int($ry2)}] 3 {$red > 200 && abs($green - 51) < 25 && abs($blue - 51) < 25}]
    drv_check "the zoom rectangle is drawn in red (1 0.2 0.2) while the mouse is down" [expr {$frame_red ne ""}] "bottom edge <$frame_red>"
    drv_shot viewport_side_3_zoom_rectangle
    vp_button left up
    vp_key 90 up
    drv_wait 1500
    frame_snapshot sz1
    set top_new [zoom_top $w $h 500.0 $rx1 $ry1 $rx2 $ry2]
    set s_new [expr {$h / (2.0 * $top_new)}]
    drv_log "zoom rectangle ($rx1,$ry1)-($rx2,$ry2): new half height $top_new, scale $s_new (was $s)"
    # the rectangle's centre is the middle of the window now; box A (100 units) is 100 * s_new wide
    set half [expr {50 * $s_new}]
    drv_check "zoomed in: the rectangle's centre is the middle of the view and box A is [expr {int(100 * $s_new)}] pixels wide" \
        [expr {[white_at sz1 [expr {$w / 2.0 + $half - 6}] [expr {$h / 2.0 + 6}]] && ![white_at sz1 [expr {$w / 2.0 + $half + 10}] [expr {$h / 2.0}]]}] "scale $s_new"
    # the release of the Z key after the rectangle was swallowed, the second Z press zooms by the fixed step
    frame_snapshot sz2
    lassign [artist_frame diff sz1 sz2] same_count
    drv_check "the Z key release that follows the rectangle changed nothing" [expr {$same_count == 0}] "$same_count pixels differ"
    vp_key 90 down
    vp_key 90 up
    drv_wait 1500
    frame_snapshot sz3
    lassign [artist_frame diff sz2 sz3] zoom_count
    drv_check "a plain Z key press zooms in by the fixed step (Viewingcamera::zoom_to_value)" [expr {$zoom_count > 1000}] "$zoom_count pixels differ"
    vp_key 88 down
    vp_key 88 up
    drv_wait 1500
    frame_snapshot sz4
    lassign [artist_frame diff sz3 sz4] out_count
    drv_check "X zooms out" [expr {$out_count > 1000}] "$out_count pixels differ"
    drv_shot viewport_side_4_zoomed
    engine "EDITOR*2*GRID HOME"
    drv_wait 1200
    # ---- the grid switch ----
    engine "EDITOR*2*GRID*SHOW SET 0"
    drv_wait 1200
    frame_snapshot sg0
    drv_check "GRID SHOW 0: no grid in the side view" [expr {![colour_near_column sg0 $mx $row 153 255 153 12]}] ""
    engine "EDITOR*2*GRID*SHOW SET 1"
    drv_wait 1200
    frame_snapshot sg1
    drv_check "GRID SHOW 1: the grid is back" [colour_near_column sg1 $mx $row 153 255 153 12] ""
    # the main window is not changed by what happened in the side view (A was moved and moved back)
    set ::vp_frame $main_frame
    click_widget [find_mode_button Tree]
    drv_wait 1500
}
