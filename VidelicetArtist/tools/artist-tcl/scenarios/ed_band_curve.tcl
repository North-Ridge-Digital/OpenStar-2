# The two drawing editors the hand-written plugin editors embed (Vizrt Viz Artist 2.8 scripts): COLOR_BAND_EDIT (color_band_editor.itk) and INTERPOLATION_EDIT
# (interpolation_editor.itk), worked on the Color and Alpha pages of the TFXPlusPlus editor (TFXPLUSPLUS_editor.itk 838, 954). Clicks on their canvases add a marker
# (click_canvas), the Delete key removes the selected one (delete_marker); each change calls the host's callback, which sends `color SET` / `alpha_curve SET` (+ alpha_spline
# INVOKE, return_value GET for the drawn curve). TFXPLUSPLUS_EDIT::recompute reads the band by name (`color GET`) and leaves the curve at its default; RFXSMOKE_EDIT reads
# both by DATA GET position, which this RFxSmoke registers differently (the band gets alpha_curve, the curve a later field: ed_plugin_custom.tcl), so it is not the host
# here. The click points come from the editors' own geometry variables. Sourced after ed_plugin_custom.tcl, with the host editor open.

proc same_nums {a b} {
    if {[llength $a] != [llength $b]} {return 0}
    foreach x $a y $b {
        if {![string is double -strict $x] || ![string is double -strict $y] || abs($x - $y) > 1e-4} {return 0}
    }
    return 1
}
proc page_button {main value} {
    foreach w [custom_mode_buttons $main] {if {[$w cget -value] eq $value} {return $w}}
    return ""
}
proc canvas_markers {c} {return [llength [$c find withtag MARKER]]}

proc scenario_band_curve {class object} {
    lassign [custom_instance $class] ed edited
    drv_check "$class is open for the band and curve editors" [expr {$ed ne ""}] ""
    if {$ed eq ""} return
    set object $edited
    set main [$ed info variable ::${class}::main -value]
    set old_color [engine "$object*color GET"]
    set old_alpha [engine "$object*alpha_curve GET"]
    drv_log "OBSERVED $object color <$old_color> alpha_curve <$old_alpha>"

    # ---- COLOR_BAND_EDIT on the Color page
    set cb [drv_var $ed $class color_band]
    set band [lsearch -inline -glob [itcl::find objects -class COLOR_BAND_EDIT] *[namespace tail $cb]]
    drv_check "$class holds a COLOR_BAND_EDIT" [expr {$band ne ""}] "$cb / [itcl::find objects -class COLOR_BAND_EDIT]"
    set page [page_button $main MODE_COLOR]
    drv_check "$class has a Color page" [expr {$page ne ""}] [lmap w [custom_mode_buttons $main] {$w cget -value}]
    if {$band ne "" && $page ne ""} {
        press $page; settle
        set c [$band info variable ::COLOR_BAND_EDIT::canvas -value]
        drv_check "the colour band canvas is on screen" [winfo ismapped $c] $c
        set before [$band get_value]
        set n0 [canvas_markers $c]
        drv_log "OBSERVED colour band <$before>, $n0 marker items"
        # a click between the markers adds one at 0.5 in the colour editor's colour
        set bb [$band info variable ::COLOR_BAND_EDIT::band_border -value]
        set bw [$band info variable ::COLOR_BAND_EDIT::band_width -value]
        drv_click $c [expr {$bb + $bw / 2}] 20; settle
        set after [$band get_value]
        drv_check "a click on the band adds a marker at 0.5 (four more numbers)" [expr {[llength $after] == [llength $before] + 4 && [lsearch -real $after 0.5] >= 0}] $after
        drv_check "each marker draws its line and two squares" [expr {[canvas_markers $c] == $n0 + 3}] "[canvas_markers $c] / $n0"
        drv_check "the new band reached the plugin (color SET)" [same_nums [engine "$object*color GET"] $after] "[engine "$object*color GET"] / $after"
        # the new marker is the selected one: the Delete key removes it and the band is sent again
        focus -force $c
        event generate $c <Delete>; settle
        drv_check "Delete removes the selected marker" [same_nums [$band get_value] $before] [$band get_value]
        drv_check "the band without it reached the plugin" [same_nums [engine "$object*color GET"] $before] [engine "$object*color GET"]
        # an end marker is FIXED: selected by a click, Delete keeps it
        drv_click $c $bb 20; settle
        focus -force $c
        event generate $c <Delete>; settle
        drv_check "the marker at 0.0 cannot be deleted" [same_nums [$band get_value] $before] [$band get_value]
    }

    # ---- INTERPOLATION_EDIT on the Alpha page
    set ai [drv_var $ed $class alpha_interpolation]
    set curve [lsearch -inline -glob [itcl::find objects -class INTERPOLATION_EDIT] *[namespace tail $ai]]
    drv_check "$class holds an INTERPOLATION_EDIT" [expr {$curve ne ""}] "$ai / [itcl::find objects -class INTERPOLATION_EDIT]"
    set page [page_button $main MODE_ALPHA]
    drv_check "$class has an Alpha page" [expr {$page ne ""}] ""
    if {$curve ne "" && $page ne ""} {
        press $page; settle
        set c [$curve info variable ::INTERPOLATION_EDIT::canvas -value]
        drv_check "the alpha curve canvas is on screen" [winfo ismapped $c] $c
        drv_check "the curve is named by the host (Alpha)" [expr {[$c itemcget LABEL-VALUE-NAME -text] eq "Alpha"}] [$c itemcget LABEL-VALUE-NAME -text]
        set before [$curve get_value]
        set n0 [canvas_markers $c]
        drv_log "OBSERVED alpha curve <$before>, $n0 markers"
        # the edit area starts at (edit_border_x1, edit_border_y2); a click at half its width, three quarters down
        set ew [$curve info variable ::INTERPOLATION_EDIT::edit_width -value]
        set eh [$curve info variable ::INTERPOLATION_EDIT::edit_height -value]
        set ex [$curve info variable ::INTERPOLATION_EDIT::edit_border_x1 -value]
        set ey [$curve info variable ::INTERPOLATION_EDIT::edit_border_y2 -value]
        set px [expr {$ew / 2}]; set py [expr {$eh * 3 / 4}]
        drv_click $c [expr {$ex + $px}] [expr {$ey + $py}]; settle
        set after [$curve get_value]
        set wx [expr {double($px) / $ew}]; set wy [expr {1.0 - double($py) / $eh}]
        drv_check "a click in the curve adds the point (x [format %.4f $wx], y [format %.4f $wy])" [expr {[llength $after] == [llength $before] + 2 && [same_nums $after [lsort -real -stride 2 -index 0 [list {*}$before $wx $wy]]]}] $after
        drv_check "the curve has one marker more" [expr {[canvas_markers $c] == $n0 + 1}] "[canvas_markers $c] / $n0"
        drv_check "the points reached the plugin (alpha_curve SET)" [same_nums [engine "$object*alpha_curve GET"] $after] "[engine "$object*alpha_curve GET"] / $after"
        drv_log "OBSERVED return_value after the host's INVOKE: <[string range [engine "$object*return_value GET"] 0 200]>, curve line items [llength [$c find withtag GRAPH_LINE]]"
        focus -force $c
        event generate $c <Delete>; settle
        drv_check "Delete removes the new point" [same_nums [$curve get_value] $before] [$curve get_value]
        drv_check "the curve without it reached the plugin" [same_nums [engine "$object*alpha_curve GET"] $before] [engine "$object*alpha_curve GET"]
    }
    # the plugin's values as they were before the session (the editor's own read of them may differ: its DATA GET positions, ed_plugin_custom.tcl)
    if {![same_nums [engine "$object*color GET"] $old_color]} {engine "$object*color SET $old_color"}
    if {![same_nums [engine "$object*alpha_curve GET"] $old_alpha]} {engine "$object*alpha_curve SET $old_alpha"}
    drv_check "the plugin's colour and alpha curve are as before" [expr {[same_nums [engine "$object*color GET"] $old_color] && [same_nums [engine "$object*alpha_curve GET"] $old_alpha]}] ""
}
