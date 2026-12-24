# Window mask editor (main/window_mask_editor.itk, class WINDOW_MASK_EDIT): WINDOW_MASK*POSITION / SIZE / TRACK*OBJECT / TRACK*ACTIVE GET|SET (WindowMask::command 00695300).
# TRACK*OBJECT GET answers "<global location of the tracked container> <its name>" or nothing: the editor shows the name on the "Tracking Object" button and disables the four
# position / size fields while the tracking is active. Edits: position x and width (undo / redo / save), and when the mask tracks a container: the Reset button (TRACK*OBJECT SET NONE)
# and the active toggle.
proc window_mask_rows {ed path} {
    return [list \
        [list "Position X" [[drv_var $ed WINDOW_MASK_EDIT pos_x] get] $path window_mask.x] \
        [list "Position Y" [[drv_var $ed WINDOW_MASK_EDIT pos_y] get] $path window_mask.y] \
        [list "Width" [[drv_var $ed WINDOW_MASK_EDIT width] get] $path window_mask.width] \
        [list "Height" [[drv_var $ed WINDOW_MASK_EDIT height] get] $path window_mask.height]]
}
proc window_mask_track_widgets {ed} {
    set m [drv_var $ed WINDOW_MASK_EDIT main]
    return [list $m.track.container $m.track.frame.toggle $m.track.frame.reset]
}

proc scenario_window_mask {path} {
    lassign [open_editor $path WINDOW_MASK WINDOW_MASK_EDIT "Window mask"] loc ed
    set wm "$loc*WINDOW_MASK"
    check_fields "Window mask editor" [window_mask_rows $ed $path]
    lassign [window_mask_track_widgets $ed] track_button track_toggle track_reset
    set track [want $path window_mask.track_object]
    set tracked [expr {$track ne "" && $track ne "<none>"}]
    if {$tracked} {
        # the button shows the tracked container's name; the fields are disabled while TRACK*ACTIVE is 1
        set tracked_name [want $track container.name]
        drv_check "tracking button shows the tracked container's name" [expr {[$track_button cget -text] eq $tracked_name}] "<[$track_button cget -text]> / <$tracked_name>"
        set active [want $path window_mask.track_active]
        drv_check "tracking toggle shows the file's state" [expr {[$track_toggle cget -text] eq ($active ? "active" : "inactive")}] [$track_toggle cget -text]
        set state [[[drv_var $ed WINDOW_MASK_EDIT pos_x] subwidget entry] cget -state]
        drv_check "position / size fields are disabled while tracking is active" [expr {$state eq ($active ? "disabled" : "normal")}] $state
        drv_check "TRACK*OBJECT GET answers <global location> <name>" [expr {[engine "$wm*TRACK*OBJECT GET"] eq "[container_location $::scene_name $track] $tracked_name"}] [engine "$wm*TRACK*OBJECT GET"]
    } else {
        drv_check "without tracking the button reads None and is disabled" [expr {[$track_button cget -text] eq "None" && [$track_button cget -state] eq "disabled"}] "<[$track_button cget -text]> [$track_button cget -state]"
        drv_check "TRACK*OBJECT GET answers nothing" [expr {[engine "$wm*TRACK*OBJECT GET"] eq ""}] [engine "$wm*TRACK*OBJECT GET"]
    }

    # edits: position x and width, when the fields are enabled
    if {!$tracked || [want $path window_mask.track_active] == 0} {
        type_value [drv_var $ed WINDOW_MASK_EDIT pos_x] 12.5
        settle
        drv_check "position x reached the document" [expr {abs([lindex [engine "$wm*POSITION GET"] 0] - 12.5) < 0.001}] [engine "$wm*POSITION GET"]
        type_value [drv_var $ed WINDOW_MASK_EDIT width] 60
        settle
        drv_check "width reached the document" [expr {abs([lindex [engine "$wm*SIZE GET"] 0] - 60.0) < 0.001}] [engine "$wm*SIZE GET"]
        drv_shot window_mask_edited
        check_saved "Window mask editor" [list "$path|window_mask.x" "$path|window_mask.width"]
        ui_undo; ui_undo
        drv_check "UI Undo restored the position" [expr {abs([lindex [engine "$wm*POSITION GET"] 0] - [want $path window_mask.x]) < 0.001}] [engine "$wm*POSITION GET"]
        drv_check "UI Undo restored the size" [expr {abs([lindex [engine "$wm*SIZE GET"] 0] - [want $path window_mask.width]) < 0.001}] [engine "$wm*SIZE GET"]
        ui_redo; ui_redo
        drv_check "UI Redo brought the width back" [expr {abs([lindex [engine "$wm*SIZE GET"] 0] - 60.0) < 0.001}] [engine "$wm*SIZE GET"]
        ui_undo; ui_undo
    }
    if {$tracked} {
        # the active toggle (TRACK*ACTIVE SET) and the Reset button (TRACK*OBJECT SET NONE: container, id and flag cleared)
        set active [want $path window_mask.track_active]
        press $track_toggle; settle
        drv_check "tracking toggle reached the document" [expr {[engine "$wm*TRACK*ACTIVE GET"] == 1 - $active}] [engine "$wm*TRACK*ACTIVE GET"]
        press $track_reset; settle
        drv_check "Reset cleared the tracked container (TRACK*OBJECT SET NONE)" [expr {[engine "$wm*TRACK*OBJECT GET"] eq "" && [engine "$wm*TRACK*ACTIVE GET"] == 0}] "<[engine "$wm*TRACK*OBJECT GET"]> [engine "$wm*TRACK*ACTIVE GET"]"
        drv_check "the editor shows None after Reset" [expr {[$track_button cget -text] eq "None"}] [$track_button cget -text]
        check_saved "Window mask tracking" [list "$path|window_mask.track_object"] [list "$path|window_mask.track_active"]
        ui_undo; ui_undo
        drv_check "UI Undo (twice) restored the tracked container" [expr {[engine "$wm*TRACK*OBJECT GET"] eq "[container_location $::scene_name $track] $tracked_name"}] [engine "$wm*TRACK*OBJECT GET"]
        drv_check "UI Undo restored the tracking flag" [expr {[engine "$wm*TRACK*ACTIVE GET"] == $active}] [engine "$wm*TRACK*ACTIVE GET"]
    }
}
