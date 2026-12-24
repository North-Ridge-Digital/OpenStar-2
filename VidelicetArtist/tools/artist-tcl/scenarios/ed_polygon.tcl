# The polygon (spline) editor of the original UI (Vizrt Viz Artist 2.8 scripts): POLYGON_EDIT (polygon_editor.itk), the Geometry editor's editor for a POLYGON geometry.
# It makes a spline editor (EDITOR CREATE POLYGON, POLYGON_EDITOR 0060B1F0), opens its GL window in the draw area and gives it the geometry (SET_OBJECT); the engine
# answers with "POLYGON_EDIT RECOMPUTE" (CSplineEditorWnd::SetCurrentSpline 006D6B80). Needs editors_common.tcl and editors_lib.tcl. Engine side: Videlicet
# docs/SCENE_EDIT_EVIDENCE.md, finding 11.

# the tree path of the first container whose geometry answers TYPE GET = `type` ("" when none)
proc pg_find {type} {
    foreach item [drv_ask "SCENE*$::scene_name*TREE GET"] {
        if {[engine "SCENE*$::scene_name*TREE*#[lindex $item 1]*GEOM*TYPE GET"] eq $type} {return [lindex $item 0]}
    }
    return ""
}

# a polygon the scene carries (7DayForecastHigh holds authored polygons: style 0x483, closed and smooth)
proc scenario_polygon_scene {} {
    set path [pg_find POLYGON]
    drv_check "the scene has a polygon container" [expr {$path ne ""}] ""
    if {$path eq ""} return
    lassign [open_editor $path GEOM GEOMETRY_EDIT "Geometry"] loc ge
    set pe [drv_obj POLYGON_EDIT]
    drv_check "the Geometry editor shows the polygon editor (TYPE GET = POLYGON)" [expr {$pe ne "" && [winfo ismapped [drv_var $pe POLYGON_EDIT main]]}] $pe
    if {$pe eq ""} return
    set obj [drv_var $pe POLYGON_EDIT object]
    set ed [drv_var $pe POLYGON_EDIT editor_object]
    drv_log "OBSERVED polygon editor object `$obj`, spline editor `$ed`"
    drv_check "a spline editor was made (EDITOR CREATE POLYGON)" [string match EDITOR* $ed] $ed
    drv_check "the spline editor answers OBJECT_TYPE POLYGON_EDITOR" [expr {[engine "$ed*OBJECT_TYPE GET"] eq "POLYGON_EDITOR"}] [engine "$ed*OBJECT_TYPE GET"]
    set count [engine "$obj*SPLINE GET_SPLINE_COUNT"]
    drv_check "the polygon has splines ($count)" [expr {[string is integer -strict $count] && $count > 0}] $count
    set close [drv_var $pe POLYGON_EDIT close_spline]
    set smooth [drv_var $pe POLYGON_EDIT smooth_spline]
    drv_check "the controls are enabled for a polygon with splines" [expr {[$close cget -state] eq "normal" && [$smooth cget -state] eq "normal"}] "[$close cget -state] [$smooth cget -state]"
    # the editor's current spline (the first, made current by SET_OBJECT) answers CLOSED / SMOOTH
    set closed [engine "$obj*CLOSED GET"]
    set smoothed [engine "$obj*SMOOTH GET"]
    drv_check "Close Spline shows CLOSED GET ($closed)" [expr {[button_var $close] eq $closed}] [button_var $close]
    drv_check "Smooth Spline shows SMOOTH GET ($smoothed)" [expr {[button_var $smooth] eq $smoothed}] [button_var $smooth]
    if {$smoothed eq "1"} {
        # switching smoothness off: SMOOTH SET (the argument is not read; the current spline's bit is toggled), the points' handles are cleared
        press $smooth; settle
        drv_check "Smooth Spline off reached the current spline" [expr {[engine "$obj*SMOOTH GET"] eq "0"}] [engine "$obj*SMOOTH GET"]
        drv_check "and the button shows it" [expr {[button_var $smooth] eq "0"}] [button_var $smooth]
    }
    drv_shot polygon_scene
}

# a built-in polygon: no spline yet, so the editor's controls are disabled
proc scenario_polygon_builtin {} {
    set path ""
    foreach item [drv_ask "SCENE*$::scene_name*TREE GET"] {
        set p [lindex $item 0]
        set t [engine "SCENE*$::scene_name*TREE*#[lindex $item 1]*GEOM*TYPE GET"]
        if {$t ne "POLYGON" && $t ne "TEXT" && [llength [split $p /]] > 1} {set path $p; break}
    }
    drv_check "a container to hold a new polygon" [expr {$path ne ""}] ""
    if {$path eq ""} return
    set loc [container_location $::scene_name $path]
    drv_ask "$loc*GEOM SET BUILT_IN*GEOM*POLYGON"
    drv_check "GEOM SET BUILT_IN*GEOM*POLYGON made a polygon geometry" [expr {[engine "$loc*GEOM*TYPE GET"] eq "POLYGON"}] [engine "$loc*GEOM*TYPE GET"]
    lassign [open_editor $path GEOM GEOMETRY_EDIT "Geometry"] loc ge
    set pe [drv_obj POLYGON_EDIT]
    drv_check "the polygon editor is on screen" [expr {$pe ne "" && [winfo ismapped [drv_var $pe POLYGON_EDIT main]]}] $pe
    if {$pe eq ""} return
    set obj [drv_var $pe POLYGON_EDIT object]
    drv_check "the editor edits the new polygon (GEOM*<n>)" [string match GEOM* $obj] $obj
    drv_check "GET_SPLINE_COUNT of a new polygon is 0" [expr {[engine "$obj*SPLINE GET_SPLINE_COUNT"] eq "0"}] [engine "$obj*SPLINE GET_SPLINE_COUNT"]
    foreach w {close_spline smooth_spline clear_all} {
        set b [drv_var $pe POLYGON_EDIT $w]
        drv_check "$w is disabled (no spline)" [expr {[$b cget -state] eq "disabled"}] [$b cget -state]
    }
    drv_check "CLOSED GET without a spline is the original's error" [string match "*current spline for CLOSED is not available*" [drv_ask "$obj*CLOSED GET"]] [drv_ask "$obj*CLOSED GET"]
    drv_shot polygon_builtin
}
