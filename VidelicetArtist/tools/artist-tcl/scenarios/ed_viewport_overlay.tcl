# (d) what the editor draws over the scene: the selected container's axes and bounding box (BB switch, flag 4, on in a new editor: SCENE_EDITOR::SCENE_EDITOR sets editor_state
# 36), the safe and title area frames (SET_SAFE_AREA / SET_TITLE_AREA). Sourced by ed_viewport.tcl; positions and colours from the decompile (Editing_Tools::draw_axis
# 00597BC0 / set_parameter 005972B0 / draw_bounding_box 0059FAA0 / draw_areas 005A1BD0), computed here from the scene's numbers.
# is there a pixel within `r` pixels of (x, y) in snapshot `name` for which the predicate on {r g b} holds
proc near_pixel {name x y r pred} {
    for {set dy -$r} {$dy <= $r} {incr dy} {
        for {set dx -$r} {$dx <= $r} {incr dx} {
            set px [expr {int($x) + $dx}]; set py [expr {int($y) + $dy}]
            if {$px < 0 || $py < 0} continue
            if {[catch {artist_frame pixel $name $px $py} rgb]} continue
            lassign $rgb red green blue
            if {[expr $pred]} {return [list $px $py $rgb]}
        }
    }
    return ""
}
proc f32 {x} {binary scan [binary format f $x] f y; return $y}
# the area rectangle's vertex coordinates as Editing_Tools::draw_areas computes them (a float margin): left, right, bottom, top in GL pixels
proc area_vertices {size w h} {
    set margin [f32 [expr {(100.0 - $size) * 0.5 * 0.01}]]
    return [list [expr {int($margin * $w)}] [expr {int($w - $margin * $w)}] [expr {int($margin * $h)}] [expr {int($h - $margin * $h)}]]
}
proc scenario_viewport_overlay {} {
    lassign $::vp_geo ax ay bx by cx cy dx dy scale w h
    # deselect first (the background), then the frame without a selection
    vp_click 520 200
    drv_wait 1200
    frame_snapshot o0
    vp_click [expr {$bx + 60}] [expr {$by + 55}]
    drv_wait 1500
    drv_check "box B is selected" [expr {[edited_path] eq "1/2"}] [edited_path]
    frame_snapshot o1
    set half [expr {50 * $scale}]
    # x axis (red) ends at 60 units: beyond the box edge (50 units); the box edge is a green line loop (BB_COLOR_OBJECT 0 1 0, B has no children)
    set red [near_pixel o1 [expr {$bx + 86}] $by 2 {$red > 200 && $green < 60 && $blue < 60}]
    set green_edge [near_pixel o1 [expr {$bx + $half}] [expr {$by + 20}] 2 {$green > 200 && $red < 60 && $blue < 60}]
    set green_axis [near_pixel o1 $bx [expr {$by - 86}] 2 {$green > 200 && $red < 60 && $blue < 60}]
    drv_check "the selected box B has its x axis (red, 60 units long), its y axis (green) and its bounding box edge (green) drawn at the computed pixels" \
        [expr {$red ne "" && $green_edge ne "" && $green_axis ne ""}] "red <$red> edge <$green_edge> axis <$green_axis>"
    set none [near_pixel o0 [expr {$bx + 86}] $by 2 {$red > 200 && $green < 60 && $blue < 60}]
    drv_check "without a selection nothing of that is drawn" [expr {$none eq ""}] "<$none>"
    # the BB switch (flag 4) off: the selection overlay disappears
    engine "EDITOR*1 SET_BB 0"
    drv_wait 1500
    frame_snapshot o2
    drv_check "BB switch off: the axes and the box are gone" [expr {[near_pixel o2 [expr {$bx + 86}] $by 2 {$red > 200 && $green < 60 && $blue < 60}] eq ""}] ""
    engine "EDITOR*1 SET_BB 1"
    drv_wait 800
    # the safe area frame: margin (100 - 90) * 0.5 * 0.01 of the width and of the height; EV_SAFE_AREA_COLOR 0.5 1 0.5
    engine "EDITOR*1 SET_SAFE_AREA 1"
    drv_wait 1500
    frame_snapshot o3
    lassign [area_vertices 90 $w $h] left right bottom top
    set top_row [expr {$h - $top}]
    set vline [near_pixel o3 $left 200 1 {abs($red - 128) < 4 && $green > 250 && abs($blue - 128) < 4}]
    set hline [near_pixel o3 300 $top_row 1 {abs($red - 128) < 4 && $green > 250 && abs($blue - 128) < 4}]
    drv_check "SET_SAFE_AREA 1 draws the safe area frame (90 percent: left edge at x $left, top edge at row $top_row)" [expr {$vline ne "" && $hline ne ""}] "left <$vline> top <$hline>"
    engine "EDITOR*1 SET_TITLE_AREA 1"
    drv_wait 1500
    frame_snapshot o4
    lassign [area_vertices 80 $w $h] tleft tright tbottom ttop_vertex
    set ttop [expr {$h - $ttop_vertex}]
    set tv [near_pixel o4 $tleft 200 1 {abs($red - 128) < 4 && abs($green - 128) < 4 && abs($blue - 178) < 4}]
    set th [near_pixel o4 300 $ttop 1 {abs($red - 128) < 4 && abs($green - 128) < 4 && abs($blue - 178) < 4}]
    drv_check "SET_TITLE_AREA 1 draws the title area frame (80 percent: left edge at x $tleft, top edge at row $ttop)" [expr {$tv ne "" && $th ne ""}] "left <$tv> top <$th>"
    engine "EDITOR*1 SET_SAFE_AREA 0"
    engine "EDITOR*1 SET_TITLE_AREA 0"
    drv_wait 1500
    frame_snapshot o5
    drv_check "both frames off again: the window is back to the frame with the selection" [expr {[lindex [artist_frame diff o1 o5] 0] == 0}] [artist_frame diff o1 o5]
    drv_shot viewport_5_overlay
}
