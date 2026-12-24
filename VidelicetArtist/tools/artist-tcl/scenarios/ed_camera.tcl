# Camera editor (main/cameralist_editor.itk, class CAMERALIST_EDITOR; Rendercamera::command 00624EB0): the list of cameras (lock, control, Vis), the view buttons, position, direction (pan /
# tilt / twist), lens (zoom, centre shift), the relative position, the focus controls (shown when the scene's depth of field is on), the position and rotation tracking and the
# Remote toggle. Every widget is compared with the file's value (artist_scene_dump, path "-", fields camera<n>.*), edits go through the widgets with real events, the UI's Undo /
# Redo bring the values back, the saved file differs in exactly the edited fields. The tracked container is delivered the way the drag and drop layer does (see ed_light.tcl).
#
# The depth of field (Setup > Rendering) is switched with the command the Setup dialog sends (`DEFOCUS_MODE SET`) because the focus controls are shown only when it is on; the Setup
# dialog's own scenario drives that radio button.

proc cam_cmp {bad_var label got want} {
    upvar $bad_var bad
    if {![same $got $want]} {lappend bad "$label widget <$got> file <$want>"}
}
proc cam_get {ed var} {return [[drv_var $ed CAMERALIST_EDITOR $var] get]}
# the widgets of camera `n` against the file: a list of "label widget file" mismatches
proc camera_widget_mismatches {ed n} {
    set b camera$n
    set bad {}
    set pos [want - $b.position]
    foreach {name idx} {pos_x 0 pos_y 1 pos_z 2} {cam_cmp bad "$b $name" [cam_get $ed $name] [lindex $pos $idx]}
    foreach {name field} {pan pan tilt tilt twist twist zoom fovy} {cam_cmp bad "$b $name" [cam_get $ed $name] [want - $b.$field]}
    set shift [want - $b.center_shift]
    cam_cmp bad "$b center_shift_x" [cam_get $ed center_shift_x] [lindex $shift 0]
    cam_cmp bad "$b center_shift_y" [cam_get $ed center_shift_y] [lindex $shift 1]
    set focal [want - $b.focal]
    foreach {name idx} {cgp_focus_plane_near 0 focus_range_near 1 cgp_focus_value_near 2 cgp_focus_plane_far 3 focus_range_far 4 cgp_focus_value_far 5} {
        cam_cmp bad "$b $name" [cam_get $ed $name] [lindex $focal $idx]
    }
    set focus [want - $b.focus]
    foreach {name idx} {focus_distance_offset 0 cgp_focus_distance 1 focus_fstop 2 focus_plane 3 focus_blank 4 focus_falloff_near 5 focus_falloff_far 6 focus_magnitude 7} {
        cam_cmp bad "$b $name" [cam_get $ed $name] [lindex $focus $idx]
    }
    return $bad
}

proc scenario_camera {} {
    set mode [press_mode Camera]
    drv_check "the Camera mode button exists" [expr {$mode ne ""}] $mode
    set ed [drv_obj CAMERALIST_EDITOR]
    set list [drv_var $ed CAMERALIST_EDITOR camera_list]
    set right [drv_var $ed CAMERALIST_EDITOR right]
    drv_check "the Camera editor is on screen" [winfo viewable [drv_var $ed CAMERALIST_EDITOR main]] $ed
    set S "SCENE*$::scene_name"
    # ---- the list against the file: control (Editor / Remote) and the lock image ----
    set rows {}
    set cameras 0
    while {[dict exists $::exp "-|camera[expr {$cameras + 1}].position"]} {incr cameras}
    drv_check "the scene file has 16 cameras" [expr {$cameras == 16}] $cameras
    for {set n 1} {$n <= $cameras} {incr n} {
        set toggle [$list item cget $n 3 -window]
        lappend rows [list "camera$n control" [expr {[$toggle cget -text] eq "Remote" ? 1 : 0}] "-" camera$n.external]
        set lock [$list item cget $n 0 -window]
        lappend rows [list "camera$n lock" [expr {[$lock cget -image] eq "IMG_LOCK_ACTIVE_TINY" ? 1 : 0}] "-" camera$n.locked]
    }
    check_fields "Camera list" $rows
    # ---- camera 3: every control against the file ----
    click_row $list 3
    drv_check "clicking the row selects camera 3" [expr {[$ed get_current_edited_camera] == 3}] [$ed get_current_edited_camera]
    set bad [camera_widget_mismatches $ed 3]
    drv_check "Camera 3: the position, direction, lens, centre shift and focus controls equal the file's" [expr {[llength $bad] == 0}] [join $bad "; "]
    # camera 2 (locked, tilted) and camera 4 (panned)
    click_row $list 2
    set bad [camera_widget_mismatches $ed 2]
    drv_check "Camera 2 (locked, tilt 16.3): the controls equal the file's" [expr {[llength $bad] == 0}] [join $bad "; "]
    click_row $list 4
    set bad [camera_widget_mismatches $ed 4]
    drv_check "Camera 4 (pan 20): the controls equal the file's" [expr {[llength $bad] == 0}] [join $bad "; "]
    set focus_viewable [winfo viewable [drv_var $ed CAMERALIST_EDITOR focus_frame]]
    drv_check "the focus controls are hidden while the depth of field is off" [expr {!$focus_viewable}] $focus_viewable
    # ---- Vis button of camera 3: off -> on -> inf -> off (run time flags VISIBLE / INFINITE_HANDLE) ----
    set C "$S*CAMERA3"
    set vis $list.visible3
    set seen {}
    for {set i 0} {$i < 3} {incr i} {
        press $vis
        lappend seen "[$vis cget -text]=[engine "$C*VISIBLE GET"]/[engine "$C*INFINITE_HANDLE GET"]"
    }
    drv_check "the Vis button cycles on / inf / off through VISIBLE and INFINITE_HANDLE" [expr {$seen eq {on=1/0 inf=1/1 off=0/0}}] $seen
    # ---- edits of camera 3 (position first: tracking disables the position controls) ----
    click_row $list 3
    set px [drv_var $ed CAMERALIST_EDITOR pos_x]; set py [drv_var $ed CAMERALIST_EDITOR pos_y]; set pz [drv_var $ed CAMERALIST_EDITOR pos_z]
    set pos0 [want - camera3.position]
    # relative position X (before the direction changes, so the offset is not turned): SET_RELATIVE adds 25 to X
    set rel [drv_var $ed CAMERALIST_EDITOR pos_relative_x]
    type_value $rel 25
    settle
    set p [engine "$C*POSITION GET"]
    drv_check "the relative X control moved the camera by 25 (POSITION*X SET_RELATIVE)" [vec_equal $p "[expr {[lindex $pos0 0] + 25}] [lindex $pos0 1] [lindex $pos0 2]"] "$p from $pos0"
    drv_check "the position controls follow the engine after the relative move" [expr {abs([$px get] - ([lindex $pos0 0] + 25)) < 0.01}] [$px get]
    type_value $px -250.5
    type_value $py 33
    type_value $pz 700
    settle
    set p [engine "$C*POSITION GET"]
    drv_check "position typed into the controls reached the document" [vec_equal $p "-250.5 33 700"] $p
    set pan [drv_var $ed CAMERALIST_EDITOR pan]; set tilt [drv_var $ed CAMERALIST_EDITOR tilt]; set twist [drv_var $ed CAMERALIST_EDITOR twist]
    type_value $pan 30
    settle
    type_value $tilt 10
    settle
    type_value $twist 5
    settle
    drv_check "pan / tilt / twist reached the document" [expr {[engine "$C*PAN GET"] == 30 && [engine "$C*TILT GET"] == 10 && [engine "$C*TWIST GET"] == 5}] "[engine "$C*PAN GET"] [engine "$C*TILT GET"] [engine "$C*TWIST GET"]"
    set zoom [drv_var $ed CAMERALIST_EDITOR zoom]
    type_value $zoom 30
    settle
    drv_check "zoom reached the document (ZOOM SET)" [expr {abs([engine "$C*ZOOM GET"] - 30) < 0.001}] [engine "$C*ZOOM GET"]
    set csx [drv_var $ed CAMERALIST_EDITOR center_shift_x]; set csy [drv_var $ed CAMERALIST_EDITOR center_shift_y]
    type_value $csx 10
    type_value $csy -5
    settle
    drv_check "the centre shift (percent) reached the document" [expr {abs([engine "$C*CENTER_SHIFT_X GET"] - 10) < 0.01 && abs([engine "$C*CENTER_SHIFT_Y GET"] + 5) < 0.01}] "[engine "$C*CENTER_SHIFT_X GET"] [engine "$C*CENTER_SHIFT_Y GET"]"
    # the orthogonal view is an explicit error: the document keeps the perspective view and the radio button goes back
    press $right.type.spot
    settle
    drv_check "View Orthogonal is refused (explicit Unreconstructed): the document stays PERSPECTIVE" [expr {[engine "$C*VIEW GET"] eq "PERSPECTIVE"}] [engine "$C*VIEW GET"]
    drv_check "and the Perspective radio button is selected again" [expr {[button_var $right.type.local] eq "PERSPECTIVE"}] [button_var $right.type.local]
    # ---- the focus controls: switch the depth of field on, re-open the camera ----
    engine "$S*DEFOCUS_MODE SET SAMPLE_1"
    click_row $list 3
    drv_check "the focus controls are shown once the depth of field is on" [winfo viewable [drv_var $ed CAMERALIST_EDITOR focus_frame]] ""
    set plane [drv_var $ed CAMERALIST_EDITOR focus_plane]; set blank [drv_var $ed CAMERALIST_EDITOR focus_blank]
    set fnear [drv_var $ed CAMERALIST_EDITOR focus_falloff_near]; set ffar [drv_var $ed CAMERALIST_EDITOR focus_falloff_far]
    set magn [drv_var $ed CAMERALIST_EDITOR focus_magnitude]
    type_value $plane 750
    settle
    type_value $blank 120
    settle
    type_value $fnear 80
    settle
    type_value $magn 60
    settle
    drv_check "focus plane / blank / magnitude reached the document" [expr {[engine "$C*FOCUS_PLANE GET"] == 750 && [engine "$C*FOCUS_BLANK GET"] == 120 && abs([engine "$C*FOCUS_MAGNITUDE GET"] - 60) < 0.001}] "[engine "$C*FOCUS_PLANE GET"] [engine "$C*FOCUS_BLANK GET"] [engine "$C*FOCUS_MAGNITUDE GET"]"
    drv_check "falloff near reached the document and the locked far control followed" [expr {[engine "$C*FOCUS_FALLOFF_NEAR GET"] == 80 && [engine "$C*FOCUS_FALLOFF_FAR GET"] == 80 && [$ffar get] == 80}] "[engine "$C*FOCUS_FALLOFF_NEAR GET"] [engine "$C*FOCUS_FALLOFF_FAR GET"] [$ffar get]"
    # Link Fov: the F Stop and Range controls take the place of Blank / Falloff
    set linkfov [drv_var $ed CAMERALIST_EDITOR link_fov_focus_blur]
    press $linkfov
    settle
    drv_check "Link Fov reached the document (LINK_FOV_BLUR)" [expr {[engine "$C*LINK_FOV_BLUR GET"] == 1}] [engine "$C*LINK_FOV_BLUR GET"]
    set fstop [drv_var $ed CAMERALIST_EDITOR focus_fstop]; set rnear [drv_var $ed CAMERALIST_EDITOR focus_range_near]; set rfar [drv_var $ed CAMERALIST_EDITOR focus_range_far]
    drv_check "F Stop and Range controls are shown, Blank is hidden" [expr {[winfo viewable $fstop] && [winfo viewable $rnear] && ![winfo viewable $blank]}] "[winfo viewable $fstop] [winfo viewable $rnear] [winfo viewable $blank]"
    type_value $fstop 8
    settle
    type_value $rnear 30
    settle
    drv_check "F Stop reached the document (FOCAL_F_STOP)" [expr {abs([engine "$C*FOCAL_F_STOP GET"] - 8) < 0.001}] [engine "$C*FOCAL_F_STOP GET"]
    drv_check "range near reached the document and the locked far followed" [expr {abs([engine "$C*FOCAL_RANGE_NEAR GET"] - 30) < 0.001 && abs([engine "$C*FOCAL_RANGE_FAR GET"] - 30) < 0.001}] "[engine "$C*FOCAL_RANGE_NEAR GET"] [engine "$C*FOCAL_RANGE_FAR GET"]"
    # ---- tracking: drop a container on the position and rotation targets, toggle, track the focus plane ----
    set loc [container_location $::scene_name "1"]
    set ptrack [drv_var $ed CAMERALIST_EDITOR pos_track]; set rtrack [drv_var $ed CAMERALIST_EDITOR rot_track]
    drag_container_to "1" $ptrack
    settle
    drv_check "the tracked position container reached the document" [string match "*$loc*" [engine "$C*POSITION*TRACK*OBJECT GET"]] [engine "$C*POSITION*TRACK*OBJECT GET"]
    drv_check "the position tracking button shows the container's name" [expr {[$ptrack.container cget -text] eq [lindex [engine "$C*POSITION*TRACK*OBJECT GET"] 1]}] [$ptrack.container cget -text]
    drv_check "assigning a container switches the position tracking on (ACTIVE)" [expr {[engine "$C*POSITION*TRACK*ACTIVE GET"] == 1}] [engine "$C*POSITION*TRACK*ACTIVE GET"]
    press $ptrack.frame.toggle
    settle
    drv_check "the position tracking toggle (off) reached the document" [expr {[engine "$C*POSITION*TRACK*ACTIVE GET"] == 0}] [engine "$C*POSITION*TRACK*ACTIVE GET"]
    press $ptrack.frame.toggle
    settle
    drv_check "the position tracking toggle (on) reached the document" [expr {[engine "$C*POSITION*TRACK*ACTIVE GET"] == 1}] [engine "$C*POSITION*TRACK*ACTIVE GET"]
    drag_container_to "1" $rtrack
    settle
    drv_check "the tracked direction container reached the document" [string match "*$loc*" [engine "$C*ROTATION*TRACK*OBJECT GET"]] [engine "$C*ROTATION*TRACK*OBJECT GET"]
    drv_check "assigning a container switches the direction tracking on (ACTIVE)" [expr {[engine "$C*ROTATION*TRACK*ACTIVE GET"] == 1}] [engine "$C*ROTATION*TRACK*ACTIVE GET"]
    press $rtrack.frame.toggle
    settle
    press $rtrack.frame.toggle
    settle
    drv_check "the direction tracking toggle (off, on) ends active" [expr {[engine "$C*ROTATION*TRACK*ACTIVE GET"] == 1}] [engine "$C*ROTATION*TRACK*ACTIVE GET"]
    set tplane [drv_var $ed CAMERALIST_EDITOR focus_track_plane]
    press $tplane
    settle
    drv_check "Track Plane reached the document (TRACK_FOCUS_ACTIVE)" [expr {[engine "$C*ROTATION*TRACK*TRACK_FOCUS_ACTIVE GET"] == 1}] [engine "$C*ROTATION*TRACK*TRACK_FOCUS_ACTIVE GET"]
    drv_shot camera_edited
    # ---- Remote toggle of camera 5 and the Verbose button (run time), then back ----
    click_row $list 5
    set C5 "$S*CAMERA5"
    set ctl $list.toggle5
    press $ctl
    settle
    drv_check "the Control toggle of camera 5 set EXTERNAL (Remote)" [expr {[engine "$C5*EXTERNAL GET"] == 1 && [$ctl cget -text] eq "Remote"}] "[engine "$C5*EXTERNAL GET"] [$ctl cget -text]"
    drv_check "a remote camera's position controls are disabled" [expr {[[$px subwidget entry] cget -state] eq "disabled"}] [[$px subwidget entry] cget -state]
    set verbose $right.verbose
    press $verbose
    drv_check "the Verbose button sets VERBOSE (run time)" [expr {[engine "$C5*VERBOSE GET"] == 1}] [engine "$C5*VERBOSE GET"]
    press $verbose
    drv_check "and clears it" [expr {[engine "$C5*VERBOSE GET"] == 0}] [engine "$C5*VERBOSE GET"]
    press $ctl
    settle
    drv_check "the Control toggle back to Editor" [expr {[engine "$C5*EXTERNAL GET"] == 0 && [$ctl cget -text] eq "Editor"}] "[engine "$C5*EXTERNAL GET"] [$ctl cget -text]"
    # ---- lock of camera 6 (the original sends no REMEMBER bracket of its own for LOCK) ----
    set lock6 $list.lock6
    press $lock6
    settle
    drv_check "the lock button of camera 6 reached the document (LOCK SET)" [expr {[engine "$S*CAMERA6*LOCK GET"] == 1 && [$lock6 cget -image] eq "IMG_LOCK_ACTIVE_TINY"}] "[engine "$S*CAMERA6*LOCK GET"] [$lock6 cget -image]"
    # ---- copy a camera with the mouse: the row of camera 2 is dragged onto the row of camera 8 (CAMERA8 SET SCENE*..*CAMERA2, CAMERALIST_EDITOR::dd_receive_camera) ----
    lassign [row_point $list 2] sx sy
    lassign [row_point $list 8] tx ty
    drv_drag $list $sx $sy $list $tx $ty
    settle
    set copied {}
    foreach f {position pan tilt twist fovy focal focus center_shift direction position_track.object position_track.active rotation_track.object rotation_track.active rotation_track.focus view ortho external locked remote_plane link_fov_blur link_front_lens} {
        if {[want - camera2.$f] ne [want - camera8.$f]} {lappend copied "-|camera8.$f"}
    }
    drv_log "camera copy: fields that differ between camera 2 and camera 8 in the file: $copied"
    drv_check "the dragged camera copy reached the document: camera 8 has camera 2's position, tilt and direction" [expr {[vec_equal [engine "$S*CAMERA8*POSITION GET"] [want - camera2.position]] && abs([engine "$S*CAMERA8*TILT GET"] - [want - camera2.tilt]) < 0.001 \
        && [engine "$S*CAMERA8*LOCK GET"] == [want - camera2.locked]}] "[engine "$S*CAMERA8*POSITION GET"] [engine "$S*CAMERA8*TILT GET"] lock [engine "$S*CAMERA8*LOCK GET"]"
    # ---- save: exactly the edited fields of camera 3, the lock of camera 6, the copied camera 8 and the depth of field differ ----
    set expected [list "-|camera3.position" "-|camera3.pan" "-|camera3.tilt" "-|camera3.twist" "-|camera3.fovy" "-|camera3.center_shift" "-|camera3.direction" "-|camera3.focus" "-|camera3.focal" \
        "-|camera3.position_track.object" "-|camera3.position_track.active" "-|camera3.rotation_track.object" "-|camera3.rotation_track.active" "-|camera3.rotation_track.focus" \
        "-|camera3.link_fov_blur" "-|camera6.locked" "-|scene.defocus"]
    check_saved "Camera editor" [concat $expected $copied] {}
    set saved [dump_load $::save_file]
    # the direction (D08) is rewritten from the pan and tilt: length 600, turned by the tilt about X and the pan about Y
    set pi 3.14159265358979
    set sp [expr {sin(30 * $pi / 180)}]; set cp [expr {cos(30 * $pi / 180)}]; set st [expr {sin(10 * $pi / 180)}]; set ct [expr {cos(10 * $pi / 180)}]
    set want_dir [list [expr {-600.0 * $ct * $sp}] [expr {600.0 * $st}] [expr {-600.0 * $ct * $cp}]]
    set got_dir [dict get $saved "-|camera3.direction"]
    drv_check "the saved direction is the old length turned by tilt 10 and pan 30" [vec_equal $got_dir $want_dir] "$got_dir against $want_dir"
    # ---- undo through the UI: every edit comes back ----
    for {set i 0} {$i < 45} {incr i} {ui_undo}
    set bad {}
    set pos [engine "$C*POSITION GET"]
    if {![vec_equal $pos [want - camera3.position]]} {lappend bad "position $pos"}
    foreach {c f} {PAN pan TILT tilt TWIST twist ZOOM fovy} {
        if {abs([engine "$C*$c GET"] - [want - camera3.$f]) > 0.001} {lappend bad "$c [engine "$C*$c GET"]"}
    }
    if {[engine "$C*POSITION*TRACK*OBJECT GET"] ne "" || [engine "$C*ROTATION*TRACK*OBJECT GET"] ne ""} {lappend bad "tracking"}
    if {[engine "$C*LINK_FOV_BLUR GET"] != 0} {lappend bad "link_fov_blur"}
    set focus [want - camera3.focus]
    if {[engine "$C*FOCUS_PLANE GET"] != [lindex $focus 3] || [engine "$C*FOCUS_FALLOFF_NEAR GET"] != [lindex $focus 5]} {lappend bad "focus"}
    drv_check "UI Undo (all steps) restored every edited field of camera 3" [expr {[llength $bad] == 0}] [join $bad "; "]
    drv_check "UI Undo also took back the lock of camera 6 (the document snapshot covers the whole scene)" [expr {[engine "$S*CAMERA6*LOCK GET"] == 0}] [engine "$S*CAMERA6*LOCK GET"]
    click_row $list 3
    drv_check "the Camera editor on screen shows camera 3's file values again" [expr {[llength [camera_widget_mismatches $ed 3]] == 0}] [join [camera_widget_mismatches $ed 3] "; "]
    # redo: the first undone step comes back
    ui_redo
    drv_check "UI Redo brought the oldest step (relative position X) back" [expr {abs([lindex [engine "$C*POSITION GET"] 0] - ([lindex $pos0 0] + 25)) < 0.01}] [engine "$C*POSITION GET"]
    ui_undo
    drv_check "and Undo takes it away again" [vec_equal [engine "$C*POSITION GET"] $pos0] [engine "$C*POSITION GET"]
    engine "$S*DEFOCUS_MODE SET NONE"
}
