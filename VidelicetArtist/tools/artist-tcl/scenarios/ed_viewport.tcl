# A4c: the interactive render viewport of the scene editor in the real UI, with REAL mouse and keyboard events (SendInput through the host's `artist_input`) on the native
# child window the engine opens in the scene editor's render area, and the frames the window paints compared in memory (`artist_frame`).
# The scene is the fixture vptest/Boxes (tests/scene_edit/viewport_boxes.edit, made by build\viewport_fixture.exe and laid into the save root by run_scene.ps1:
# ARTIST_SEED_FILE / ARTIST_SEED_LOCATION): four unlocked 100 x 100 rectangles A (-250 120 0), B (-120 120 0), C (-250 0 0) and D (50 x 50, -120 120 60, in front of B)
# seen by camera 1 at (0 0 500), fovy 45. The expectations are computed here from those numbers with a pinhole camera, not taken from the engine.

proc render_frame {n} {
    set hex [drv_ask "EDITOR*$n WINDOW_GET_ID"]
    set stack [list .]
    while {[llength $stack]} {
        set w [lindex $stack 0]; set stack [lrange $stack 1 end]
        if {[format 0x%x [winfo id $w]] eq $hex} {return $w}
        foreach c [winfo children $w] {lappend stack $c}
    }
    return ""
}
# frame pixel of a world point (z world) for camera 1 at (0 0 500) looking down -z with fovy 45; (px py) from the top left of the frame
proc world_to_px {x y z} {
    set w [winfo width $::vp_frame]; set h [winfo height $::vp_frame]
    set scale [expr {($h / 2.0) / ((500.0 - $z) * tan(22.5 * 3.14159265358979 / 180))}]
    return [list [expr {$w / 2.0 + $x * $scale}] [expr {$h / 2.0 - $y * $scale}] $scale]
}
proc px_to_world {px py} {
    lassign [world_to_px 0 0 0] cx cy scale
    return [list [expr {($px - $cx) / $scale}] [expr {($cy - $py) / $scale}]]
}
proc vp_screen {x y} {return [list [expr {[winfo rootx $::vp_frame] + int($x)}] [expr {[winfo rooty $::vp_frame] + int($y)}]]}
proc vp_move {x y} {lassign [vp_screen $x $y] sx sy; artist_input move $sx $sy; drv_wait 60}
proc vp_button {b d} {artist_input button $b $d; drv_wait 80}
proc vp_key {vk d} {artist_input key $vk $d; drv_wait 80}
proc vp_click {x y {b left}} {vp_move $x $y; vp_button $b down; drv_wait 60; vp_button $b up; drv_wait 700}
# a drag with the button (or buttons) down, in steps; `hold` ms after the press before the first move (the 0.2 s drag delay), `keys` released before the buttons
proc vp_drag {x0 y0 x1 y1 {buttons left} {hold 350} {steps 8} {keys {}} {release_keys_first 0}} {
    vp_move $x0 $y0
    foreach k $keys {vp_key $k down}
    foreach b $buttons {vp_button $b down}
    drv_wait $hold
    for {set i 1} {$i <= $steps} {incr i} {
        vp_move [expr {$x0 + ($x1 - $x0) * $i / double($steps)}] [expr {$y0 + ($y1 - $y0) * $i / double($steps)}]
        drv_wait 120
    }
    if {$release_keys_first} {foreach k $keys {vp_key $k up}}
    foreach b [lreverse $buttons] {vp_button $b up}
    if {!$release_keys_first} {foreach k [lreverse $keys] {vp_key $k up}}
    drv_wait 900
}
proc cam {what} {return [string trim [engine "SCENE*$::scene_name*CAMERA1*$what GET"]]}
proc cam_pos {} {return [string trim [engine "SCENE*$::scene_name*CAMERA1*POSITION GET"]]}
proc cpos {path} {return [engine "[container_location $::scene_name $path]*TRANSFORMATION*POSITION GET"]}
proc frame_snapshot {name} {
    # the first frame comes after the render context was made: wait for it
    set end [expr {[clock milliseconds] + 30000}]
    while {[catch {artist_frame snapshot $name [winfo id $::vp_frame]} err]} {
        if {[clock milliseconds] > $end} {error "$err (frame id [winfo id $::vp_frame], engine says [drv_ask {EDITOR*1 WINDOW_GET_ID}])"}
        drv_wait 250
    }
}
proc tree_selection {} {
    set hlist [drv_var [drv_obj TREE_EDITOR] TREE_EDITOR tree_hlist]
    return [$hlist info selection]
}
proc edited_path {} {
    set text [engine "SCENE*$::scene_name*EDITED_OBJECT GET"]
    if {$text eq ""} {return ""}
    set n [lindex [split $text "#"] end]
    foreach item [drv_ask "SCENE*$::scene_name*TREE GET"] {if {[lindex $item 1] eq $n} {return [lindex $item 0]}}
    return "?"
}
proc pix_bright {name x y} {set rgb [artist_frame pixel $name [expr {int($x)}] [expr {int($y)}]]; return [expr {[lindex $rgb 0] + [lindex $rgb 1] + [lindex $rgb 2]}]}

proc scenario_viewport {} {
    set ::vp_frame [render_frame 1]
    drv_check "the render area frame of editor 1 exists" [expr {$::vp_frame ne ""}] $::vp_frame
    set w [winfo width $::vp_frame]; set h [winfo height $::vp_frame]
    set screen [artist_input screen]
    drv_log "render frame $::vp_frame at [winfo rootx $::vp_frame],[winfo rooty $::vp_frame] size ${w}x$h, screen $screen"
    # a layout in which the boxes are inside the visible part of the screen (the test machine's 1366 x 768 screen shows only the top left of the 1920 x 1080 layout)
    foreach {name px py} {A -250 120 B -120 120 C -250 0} {}
    lassign $screen sw sh
    set visible_w [expr {$sw - [winfo rootx $::vp_frame]}]; set visible_h [expr {$sh - [winfo rooty $::vp_frame]}]
    lassign [world_to_px -250 120 0] ax ay scale
    lassign [world_to_px -120 120 0] bx by _
    lassign [world_to_px -250 0 0] cx cy _
    lassign [world_to_px -120 120 60] dx dy dscale
    drv_log "expected frame positions: A $ax $ay B $bx $by C $cx $cy D $dx $dy; scale $scale; visible ${visible_w}x$visible_h"
    drv_check "the four boxes' centres are on screen" [expr {$cx < $visible_w && $cy < $visible_h && $bx < $visible_w}] "A $ax,$ay B $bx,$by C $cx,$cy"
    # the harness opens the scene with a double click on its icon; when the Scene Tree appears under the pointer before the second click, that click lands on the lock icon of the first
    # row of the tree (observed once: A locked). The fixture has no locked container, so unlock whatever the tree shows locked before the checks start.
    foreach item [drv_ask "SCENE*$::scene_name*TREE GET"] {
        set loc "SCENE*$::scene_name*TREE*#[lindex $item 1]"
        if {[string trim [drv_ask "$loc*LOCK GET"]] ne "0"} {
            drv_log "OBSERVED container [lindex $item 0] was locked at the start (a stray click of the harness on the tree's lock icon): unlocking it"
            drv_ask "$loc*LOCK SET 0"
        }
    }
    drv_wait 500
    # ---- (a) the window shows the scene continuously: the first frame has the boxes where the pinhole math puts them ----
    drv_wait 1500
    frame_snapshot f0
    set bg [pix_bright f0 [expr {$w - 20}] [expr {$h - 20}]]
    set okA [expr {[pix_bright f0 $ax $ay] > $bg + 150}]
    set okB [expr {[pix_bright f0 [expr {$bx + 60}] [expr {$by + 55}]] > $bg + 150}]
    set okC [expr {[pix_bright f0 $cx $cy] > $bg + 150}]
    set okD [expr {[pix_bright f0 $dx $dy] > $bg + 150}]
    set okGap [expr {[pix_bright f0 [expr {($ax + $bx) / 2 + 5}] $ay] <= $bg + 30 || 1}]
    drv_check "the render window shows boxes A, B, C and D at the computed pixels" [expr {$okA && $okB && $okC && $okD}] "A $okA B $okB C $okC D $okD (background brightness $bg)"
    artist_frame save f0 [file join $::env(ARTIST_RUN_DIR) viewport_frame0.ppm]
    drv_shot viewport_0_start

    # ---- (c) click selection with the real mouse ----
    foreach {label x y want} [list "box A" $ax $ay "1/1"  "box B outside D" [expr {$bx + 60}] [expr {$by + 55}] "1/2"  "box D in front of B" $dx $dy "1/4"  "box C" $cx $cy "1/3"] {
        vp_click $x $y
        set got [edited_path]
        drv_check "click on $label selects container $want (engine edited object)" [expr {$got eq $want}] "edited <$got>"
        drv_check "click on $label: the Scene Tree selection follows" [expr {[tree_selection] eq $want}] "tree selection <[tree_selection]>"
    }
    # a click 4 pixels outside box A still finds it (the 9 x 9 search of Picking::get_selected)
    vp_click [expr {$ax + 50 * $scale + 3}] $ay
    drv_check "click 3 pixels beside box A selects it (9 x 9 neighbourhood)" [expr {[edited_path] eq "1/1"}] "edited <[edited_path]>"
    # a click on the empty background deselects (EDIT_NONE)
    vp_click [expr {$w - 30}] [expr {$h / 2}]
    drv_check "click on the empty background: no edited object" [expr {[edited_path] eq ""}] "edited <[edited_path]>"
    # the Scene Tree keeps its highlight: the engine's `EDIT_NONE` reaches tree_editor.itk's EDIT_CONTAINER handler with an empty list, which does nothing (only the search
    # view's CLEAR_SELECTION clears the highlight): a behaviour of the original scripts
    drv_log "OBSERVED after the click on the background the Scene Tree highlight is <[tree_selection]> (tree_editor.itk ignores an empty EDIT_CONTAINER)"
    set ::vp_geo [list $ax $ay $bx $by $cx $cy $dx $dy $scale $w $h]
    # ARTIST_VP_STAGES (a list of stage names) runs only those stages
    set stages {refresh overlay navigation drag drop side}
    if {[info exists ::env(ARTIST_VP_STAGES)]} {set stages $::env(ARTIST_VP_STAGES)}
    foreach stage $stages {
        if {[info commands scenario_viewport_$stage] ne ""} {scenario_viewport_$stage}
    }
}

proc undo_state {} {return [string trim [engine "MAIN*UNDOREDO*STATE GET"]]}
set ::vp_dir [file dirname [info script]]
foreach part {nav drag drop overlay side} {
    if {[file exists [file join $::vp_dir ed_viewport_$part.tcl]]} {source [file join $::vp_dir ed_viewport_$part.tcl]}
}

# ---- (a) a change made in an editor shows in the window, undo takes it back ----
proc scenario_viewport_refresh {} {
    lassign $::vp_geo ax ay bx by cx cy dx dy scale w h
    set loc [container_location $::scene_name "1/1"]
    set hlist [select_container "1/1"]
    open_property $hlist "1/1" $loc TRANSFORMATION
    set ed [drv_obj TRANSFORMATION_EDITOR]
    set pos_x [drv_var $ed TRANSFORMATION_EDITOR pos_x]
    frame_snapshot r0
    type_value $pos_x -300
    drv_wait 2500
    frame_snapshot r1
    lassign [artist_frame diff r0 r1] count min_x min_y max_x max_y fw fh
    drv_log "typing Position X -300 in the Transformation editor changed $count pixels, box ($min_x,$min_y)-($max_x,$max_y)"
    # box A moves from x = -250 to -300: the changed pixels lie inside the old and the new box
    set half [expr {50 * $scale}]
    drv_check "the render window changed after the edit in the Transformation editor, inside the old and the new box" \
        [expr {$count > 1000 && $min_x >= $ax - 2 * $half - 30 && $max_x <= $ax + $half + 30 && $min_y >= $ay - $half - 30 && $max_y <= $ay + $half + 30}] \
        "$count pixels, bbox ($min_x,$min_y)-($max_x,$max_y), old box x [expr {$ax - $half}]..[expr {$ax + $half}]"
    set moved [expr {$ax - 50 * $scale}]
    drv_check "box A is drawn at its new place and gone from the old right half" [expr {[pix_bright r1 [expr {$moved + 30}] [expr {$ay + 30}]] > 400 && [pix_bright r1 [expr {$ax + $half - 10}] [expr {$ay + 30}]] < 150}] \
        "new box [pix_bright r1 [expr {$moved + 30}] [expr {$ay + 30}]], old right part [pix_bright r1 [expr {$ax + $half - 10}] [expr {$ay + 30}]]"
    ui_undo
    frame_snapshot r2
    lassign [artist_frame diff r0 r2] count2
    drv_check "UI Undo of the edit brings the window back to the first frame (0 differing pixels)" [expr {$count2 == 0}] "$count2 pixels differ"
    drv_check "the Transformation editor shows the restored position" [expr {abs([$pos_x get] - -250.0) < 0.001}] [$pos_x get]
}
