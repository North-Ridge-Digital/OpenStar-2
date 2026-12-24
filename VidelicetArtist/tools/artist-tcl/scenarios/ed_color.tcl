# The colour editor (main/color_editor.itk, class COLOR_EDIT) inside the Material editor, with the reconstructed `update_color_selector` (src/artist/color_selector.cpp, tix4180.dll
# sub_1002B720, docs/ARTIST_TCL_HOST.md section 4) drawing its photos. Checks the pixels the command put into the script's photos against the values the dll's rules give for the
# colour on screen (colorbar: left + x * step with the black marker at int(current * width); hsvbar: hue x * 360 / width at saturation 1 and the colour's value; colorcircle: grey of
# the value in the centre, the background outside the radius), then edits through the bars, the HSV bars, the circle and the screen picker (Tk events) and reads the engine back.
# Needs ed_material.tcl's helpers (sourced by editors_color.tcl).

# the pixel of a photo as three integers
proc photo_px {img x y} {return [$img get $x $y]}
proc px_text {p} {return [join $p " "]}
proc near_px {got want tol} {
    foreach a $got b $want {if {abs($a - $b) > $tol} {return 0}}
    return 1
}
# every row of the photo equals row 0 (the dll puts one row into every photo row)
proc rows_equal {img} {
    set w [image width $img]
    set h [image height $img]
    for {set x 0} {$x < $w} {incr x 7} {
        set p [photo_px $img $x 0]
        for {set y 1} {$y < $h} {incr y} {if {[photo_px $img $x $y] ne $p} {return "x $x row $y: [photo_px $img $x $y] != $p"}}
    }
    return ""
}
# the colorbar row the dll draws: per channel left + x * float((right - left) / width) truncated, black at int(current * width)
proc expected_bar {img left right current} {
    set w [image width $img]
    set marker [expr {int($current * $w)}]
    set bad {}
    for {set x 0} {$x < $w} {incr x} {
        if {$x == $marker} {set want {0 0 0}} else {
            set want {}
            foreach l $left r $right {
                set step [binary scan [binary format f [expr {double($r - $l) / $w}]] f s; set s]
                lappend want [expr {int($l + $x * $s)}]
            }
        }
        if {![near_px [photo_px $img $x 0] $want 0]} {lappend bad "x $x: [px_text [photo_px $img $x 0]] want [px_text $want]"}
    }
    return $bad
}
proc engine_diffuse {mat} {return [engine "$mat*DIFFUSE GET"]}

proc scenario_color {path} {
    lassign [open_editor $path MATERIAL MATERIAL_EDIT "Material"] loc ed
    set mat "$loc*MATERIAL"
    set cm [drv_var $ed MATERIAL_EDIT main]
    if {[drv_var $ed MATERIAL_EDIT current_mode] ne "MATERIAL"} {drv_log "OBSERVED the material is not enlighted"}
    set diffuse_toggle [find_radio $cm toggles DIFFUSE]
    if {$diffuse_toggle ne ""} {press $diffuse_toggle}
    set ce [drv_var $ed MATERIAL_EDIT color]
    drv_check "the Material editor has its COLOR_EDIT" [expr {$ce ne ""}] $ce
    set color [$ce get_color]
    set r255 [expr {round([lindex $color 0] * 255.0)}]
    set g255 [expr {round([lindex $color 1] * 255.0)}]
    set b255 [expr {round([lindex $color 2] * 255.0)}]
    drv_log "OBSERVED diffuse colour on screen: $color ($r255 $g255 $b255), engine [engine_diffuse $mat]"

    # ---- the RGB bars (recompute: colorbar left 0 g b, right 255 g b, current r ...) ----
    set rimg [drv_var $ce COLOR_EDIT rgb_r_image]
    set gimg [drv_var $ce COLOR_EDIT rgb_g_image]
    set bimg [drv_var $ce COLOR_EDIT rgb_b_image]
    drv_check "the R bar photo is 255 x 20" [expr {[image width $rimg] == 255 && [image height $rimg] == 20}] "[image width $rimg] x [image height $rimg]"
    foreach {name img left right cur} [list R $rimg [list 0 $g255 $b255] [list 255 $g255 $b255] [lindex $color 0] \
                                           G $gimg [list $r255 0 $b255] [list $r255 255 $b255] [lindex $color 1] \
                                           B $bimg [list $r255 $g255 0] [list $r255 $g255 255] [lindex $color 2]] {
        set bad [expected_bar $img $left $right $cur]
        drv_check "$name bar: every pixel of the row as the dll's colorbar rule gives it" [expr {[llength $bad] == 0}] "[llength $bad] differ [lrange $bad 0 2]"
        set re [rows_equal $img]
        drv_check "$name bar: all 20 rows equal" [expr {$re eq ""}] $re
    }
    # the colour circle: centre = the grey of the value (saturation 0), a corner = the background colour the script passed
    set cimg [drv_var $ce COLOR_EDIT colorcircle_image]
    set v255 [expr {max($r255, $g255, $b255)}]
    drv_check "circle centre (40 40) is the grey of the value $v255" [near_px [photo_px $cimg 40 40] [list $v255 $v255 $v255] 1] [px_text [photo_px $cimg 40 40]]
    set bg [list [drv_var $ce COLOR_EDIT bg_color_r] [drv_var $ce COLOR_EDIT bg_color_g] [drv_var $ce COLOR_EDIT bg_color_b]]
    drv_check "circle corner (0 0) is the background colour (truncated to a byte)" [near_px [photo_px $cimg 0 0] [lmap c $bg {expr {$c & 255}}] 0] "[px_text [photo_px $cimg 0 0]] bg $bg"
    drv_shot color_rgb

    # ---- a click on the R bar: colorbar_binding sets R = x * 255 / width, rgb_changed -> the callback sends the diffuse colour ----
    set rbar [drv_var $ce COLOR_EDIT rgb_r]
    set x 200
    drv_click $rbar $x 10
    settle
    set want_r [expr {round($x * 255.0 / [winfo width $rbar])}]
    set got [engine_diffuse $mat]
    drv_check "a click on the R bar at x $x set red $want_r in the engine" [expr {abs([lindex $got 0] - $want_r / 255.0) < 0.002}] "engine <$got> widget width [winfo width $rbar]"
    set color [$ce get_color]
    set bad [expected_bar $rimg [list 0 $g255 $b255] [list 255 $g255 $b255] [lindex $color 0]]
    drv_check "the R bar was redrawn with the marker at the new red" [expr {[llength $bad] == 0}] "[llength $bad] differ [lrange $bad 0 2]"
    drv_check "the marker pixel is black at int(red * 255)" [near_px [photo_px $rimg [expr {int([lindex $color 0] * 255)}] 5] {0 0 0} 0] [px_text [photo_px $rimg [expr {int([lindex $color 0] * 255)}] 5]]

    # ---- HSV: the hue bar at saturation 1 and the colour's value ----
    set hsv_button [find_radio [drv_var $ce COLOR_EDIT main] color_model HSV]
    drv_check "the HSV model button exists" [expr {$hsv_button ne ""}] $hsv_button
    press $hsv_button
    settle
    set color [$ce get_color]
    set v255 [expr {max(round([lindex $color 0] * 255.0), round([lindex $color 1] * 255.0), round([lindex $color 2] * 255.0))}]
    set himg [drv_var $ce COLOR_EDIT hsv_h_image]
    # the marker is at int(hue / 360 * width): x 0 for the pure red on screen, so red is read one pixel right of it
    drv_check "hue bar x 0 is the black marker of hue 0" [near_px [photo_px $himg 0 3] {0 0 0} 0] [px_text [photo_px $himg 0 3]]
    drv_check "hue bar x 1 is red at the value ($v255 0 0)" [near_px [photo_px $himg 1 3] [list $v255 0 0] 6] [px_text [photo_px $himg 1 3]]
    drv_check "hue bar x 85 (120 degrees) is green at the value" [near_px [photo_px $himg 85 3] [list 0 $v255 0] 1] [px_text [photo_px $himg 85 3]]
    drv_check "hue bar x 170 (240 degrees) is blue at the value" [near_px [photo_px $himg 170 3] [list 0 0 $v255] 1] [px_text [photo_px $himg 170 3]]
    set re [rows_equal $himg]
    drv_check "hue bar: all rows equal" [expr {$re eq ""}] $re
    # a click on the hue bar at 85 -> hue 120: the diffuse colour becomes green-dominant
    set hbar [drv_var $ce COLOR_EDIT hsv_h]
    drv_click $hbar 85 10
    settle
    set got [engine_diffuse $mat]
    drv_check "a click on the hue bar at 120 degrees made green the largest component in the engine" [expr {[lindex $got 1] >= [lindex $got 0] && [lindex $got 1] >= [lindex $got 2]}] $got
    drv_shot color_hsv

    # ---- the colour circle: a click takes the pixel under the mouse as the colour ----
    set circle [drv_var $ce COLOR_EDIT colorcircle]
    set bd [expr {[$circle cget -borderwidth] + [$circle cget -highlightthickness]}]
    set ix 60
    set iy 40
    set p [photo_px $cimg $ix $iy]
    drv_click $circle [expr {$ix + $bd + ([winfo width $circle] - 2 * $bd - [image width $cimg]) / 2}] [expr {$iy + $bd + ([winfo height $circle] - 2 * $bd - [image height $cimg]) / 2}]
    settle
    set got [engine_diffuse $mat]
    set want [lmap c $p {expr {$c / 255.0}}]
    drv_check "a click on the circle at ($ix $iy) set the pixel's colour [px_text $p]" [same_color $got $want] "engine <$got> want <$want>"

    # ---- the screen picker: Pick, a motion over the R bar, a click: the colour is the desktop pixel there (BitBlt of the screen) ----
    set rgb_button [find_radio [drv_var $ce COLOR_EDIT main] color_model RGB]
    press $rgb_button
    settle
    set pick [drv_var $ce COLOR_EDIT pick_bitmap]
    set pick_button ""
    foreach w [all_descendants [drv_var $ce COLOR_EDIT main]] {if {[winfo class $w] eq "Button" && [$w cget -text] eq "Pick"} {set pick_button $w}}
    drv_check "the Pick button exists (Windows only)" [expr {$pick_button ne ""}] $pick_button
    if {$pick_button ne ""} {
        click_widget $pick_button
        drv_wait 300
        raise [winfo toplevel $rbar]
        update
        drv_wait 300
        # a point on the R bar (left of the editor: the picker's own label is placed over the right side, the colour circle): the bar's photo gives the pixel there,
        # one step of red per pixel, so the neighbours bound it
        set bx 30
        set by 10
        set lx [expr {$bx - ([winfo width $rbar] - [image width $rimg]) / 2}]
        set rx [expr {[winfo rootx $rbar] + $bx}]
        set ry [expr {[winfo rooty $rbar] + $by}]
        set bar_px [photo_px $rimg $lx 5]
        set bar_lo [photo_px $rimg [expr {$lx - 1}] 5]
        set bar_hi [photo_px $rimg [expr {$lx + 1}] 5]
        event generate $pick <Motion> -x 1 -y 1 -rootx $rx -rooty $ry
        drv_idle
        drv_wait 200
        set picked [drv_var $ce COLOR_EDIT picked_color]
        event generate $pick <ButtonPress-1> -x 1 -y 1 -rootx $rx -rooty $ry
        drv_idle
        settle
        drv_log "OBSERVED picker at root ($rx $ry): answered <$picked>, the R bar photo pixel there [px_text $bar_px]"
        drv_check "the picker answered three numbers in 0..1 (\"%f %f %f\")" [expr {[llength $picked] == 3 && [string is double -strict [lindex $picked 0]]}] $picked
        set within 1
        foreach c $picked lo $bar_lo hi $bar_hi {
            set v [expr {round($c * 255)}]
            if {$v < min($lo, $hi) || $v > max($lo, $hi)} {set within 0}
        }
        drv_check "the picked colour is the R bar's pixel under the point (the desktop copy, within the neighbouring pixels)" $within "picked <$picked> bar <[px_text $bar_lo] | [px_text $bar_px] | [px_text $bar_hi]>"
        drv_check "the picked colour reached the engine" [same_color [engine_diffuse $mat] $picked] [engine_diffuse $mat]
        set pimg PICK_BITMAP_IMAGE
        drv_check "the picker photo shows the magnified desktop (80 x 80, centre = the picked colour)" [near_px [photo_px $pimg 40 40] [lmap c $picked {expr {round($c * 255)}}] 1] [px_text [photo_px $pimg 40 40]]
        drv_shot color_picked
    }
}
