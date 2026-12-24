# Light editor (main/lightlist_editor.itk, class LIGHTLIST_EDITOR; LIGHT::command 005D97F0): the list of the eight lights with the State toggles, the type buttons, the position and
# direction controls, the spot attenuation (EXPONENT), the colour editor (COLOR SET r g b), the tracking of a container and the Vis buttons (the run time flag draw_handles).
# Every widget is compared with the file's value (artist_scene_dump, path "-", fields light<n>.*), edits go through the widgets with real events, the UI's Undo / Redo bring the
# values back, the saved file differs in exactly the edited fields.
#
# The tracking container is delivered the way the drag and drop layer delivers a dropped container: by the target's receiver method (`dd_receive_object_pos`, a private method
# the framework calls through `code`); a real drag from the Scene Tree is not simulated.
proc press_mode {text} {
    set se $::objects(SCENE_EDIT)
    set bar [drv_var $se SCENE_EDIT scene_app_frame]
    foreach w [all_descendants $bar] {
        if {[winfo class $w] eq "Radiobutton" && ![catch {$w cget -text} t] && $t eq $text} {press $w; drv_wait 1500; return $w}
    }
    return ""
}
# click the row of an HList entry (its first column) and give the browse command time
proc click_row {hlist entry} {
    $hlist see $entry
    drv_idle
    set bbox [$hlist info bbox $entry]
    # a list with a header row: the entries' coordinates start below it
    set header 0
    if {![catch {$hlist header size 0} hs]} {set header [lindex $hs 1]}
    drv_click $hlist [expr {[lindex $bbox 0] + 8}] [expr {$header + ([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
    drv_wait 900
}
# the point (x y inside the list widget) of the first column of a row of an HList, for a drag
proc row_point {hlist entry} {
    $hlist see $entry
    drv_idle
    set bbox [$hlist info bbox $entry]
    set header 0
    if {![catch {$hlist header size 0} hs]} {set header [lindex $hs 1]}
    return [list [expr {[lindex $bbox 0] + 8}] [expr {$header + ([lindex $bbox 1] + [lindex $bbox 3]) / 2}]]
}
# the private method of an editor the drag and drop layer would call
# CAMERALIST_EDITOR::update_lock (the last statement of edit_camera) reads $objects without `global objects`: the original script raises "can't read objects(communication)" there on
# every call that comes through `code`; the receivers have done their work by then. That one error is logged and tolerated, anything else is raised.
proc deliver_drop {obj class method args} {
    if {[catch {uplevel #0 [list namespace inscope ::$class [list $obj $method {*}$args]]} err opts]} {
        if {![string match {can't read "objects(communication)"*} $err]} {return -options $opts $err}
        drv_log "the receiver raised the original script's update_lock error (tolerated): $err"
    }
}
proc dump_num {path field} {return [string trim [want $path $field]]}
proc vec_equal {got want} {
    set g [lrange [string map {"," " "} $got] 0 [expr {[llength $want] - 1}]]
    if {[llength $g] != [llength $want]} {return 0}
    foreach a $g b $want {if {abs($a - $b) > 0.002} {return 0}}
    return 1
}

proc scenario_light {} {
    set mode [press_mode Light]
    drv_check "the Light mode button exists" [expr {$mode ne ""}] $mode
    set ed [drv_obj LIGHTLIST_EDITOR]
    set list [drv_var $ed LIGHTLIST_EDITOR light_list]
    drv_check "the Light editor is on screen" [winfo viewable [drv_var $ed LIGHTLIST_EDITOR main]] $ed
    # ---- the list: type and state of the eight lights against the file ----
    set rows {}
    for {set n 1} {$n <= 8} {incr n} {
        set type_text [$list item cget $n 1 -text]
        set toggle [$list item cget $n 2 -window]
        set state [$toggle cget -text]
        lappend rows [list "light$n type" [string toupper $type_text] "-" light$n.type]
        lappend rows [list "light$n state" [expr {$state eq "on" ? 1 : 0}] "-" light$n.active]
    }
    check_fields "Light list" $rows
    # ---- select the light with a local type: the editor fills ----
    set first 1
    click_row $list $first
    drv_check "clicking the row selects light 1" [expr {[$ed get_current_edited_light] == 1}] [$ed get_current_edited_light]
    set px [drv_var $ed LIGHTLIST_EDITOR pos_x]; set py [drv_var $ed LIGHTLIST_EDITOR pos_y]; set pz [drv_var $ed LIGHTLIST_EDITOR pos_z]
    set want [want - light1.position]
    drv_check "Light 1 position controls equal the file's" [vec_equal "[$px get] [$py get] [$pz get]" $want] "[$px get] [$py get] [$pz get] against $want"
    # ---- light 2 (infinite): direction controls, type buttons ----
    click_row $list 2
    set rx [drv_var $ed LIGHTLIST_EDITOR rot_x]; set ry [drv_var $ed LIGHTLIST_EDITOR rot_y]; set rz [drv_var $ed LIGHTLIST_EDITOR rot_z]
    set want [want - light2.rotation]
    drv_check "Light 2 direction controls equal the file's" [vec_equal "[$rx get] [$ry get] [$rz get]" $want] "[$rx get] [$ry get] [$rz get] against $want"
    set pos2 [want - light2.position]
    drv_check "Light 2 position controls equal the file's" [vec_equal "[$px get] [$py get] [$pz get]" $pos2] "[$px get] [$py get] [$pz get] against $pos2"
    set color [drv_var $ed LIGHTLIST_EDITOR color]
    set rgb [$color get_color]
    set want [want - light2.color.color]
    drv_check "Light 2 colour equals the file's" [vec_equal $rgb $want] "$rgb against $want"
    # ---- edits of light 2 ----
    set L "SCENE*$::scene_name*LIGHT2"
    set S_L4 "SCENE*$::scene_name*LIGHT4"
    set S_L5 "SCENE*$::scene_name*LIGHT5"
    # State toggle: off -> on (a real click on the checkbutton in the row)
    set toggle [$list item cget 2 2 -window]
    press $toggle
    settle
    drv_check "the State toggle of light 2 reached the document" [expr {[engine "$L*ACTIVE GET"] == 1}] [engine "$L*ACTIVE GET"]
    # Type: Spot (a radio button): the direction and attenuation frames follow
    set type_frame "[drv_var $ed LIGHTLIST_EDITOR right].type"
    press $type_frame.spot
    settle
    drv_check "the Spot button switched light 2 to SPOT" [expr {[engine "$L*TYPE GET"] eq "SPOT"}] [engine "$L*TYPE GET"]
    drv_check "the list row follows the type" [expr {[$list item cget 2 1 -text] eq "Spot"}] [$list item cget 2 1 -text]
    set exp [drv_var $ed LIGHTLIST_EDITOR exponent]
    drv_check "the attenuation control is on screen for a spot" [winfo viewable $exp] [winfo viewable $exp]
    # position / direction / attenuation typed into the controls
    type_value $px 111.25
    settle
    set p [engine "$L*POSITION GET"]
    drv_check "position X typed into the control reached the document" [vec_equal $p "111.25 [lindex $pos2 1] [lindex $pos2 2]"] $p
    type_value $ry -45.5
    settle
    drv_check "direction Y reached the document" [expr {abs([lindex [engine "$L*ROTATION GET"] 1] + 45.5) < 0.001}] [engine "$L*ROTATION GET"]
    type_value $exp 64
    settle
    drv_check "attenuation reached the document (EXPONENT)" [expr {abs([engine "$L*EXPONENT GET"] - 64) < 0.001}] [engine "$L*EXPONENT GET"]
    # colour: the red entry of the colour editor (0 .. 255)
    set red [drv_var $color COLOR_EDIT rgb_r_value]
    type_value $red 51
    settle
    drv_check "the colour editor's red reached the light (COLOR SET)" [expr {abs([lindex [engine "$L*COLOR GET"] 0] - 0.2) < 0.002}] [engine "$L*COLOR GET"]
    # Vis button: the run time flag, not saved
    press $list.visible2
    drv_check "the Vis button sets VISIBLE (run time)" [expr {[engine "$L*VISIBLE GET"] == 1}] [engine "$L*VISIBLE GET"]
    # tracking: a container is delivered like a drop
    set loc [container_location $::scene_name "1"]
    drag_container_to "1" [drv_var $ed LIGHTLIST_EDITOR pos_track]
    settle
    drv_check "the tracked container reached the document" [string match "*$loc*" [engine "$L*POSITION*TRACK*OBJECT GET"]] [engine "$L*POSITION*TRACK*OBJECT GET"]
    set tbtn "[drv_var $ed LIGHTLIST_EDITOR pos_track].container"
    drv_check "the tracking button shows the container's name" [expr {[$tbtn cget -text] eq [lindex [engine "$L*POSITION*TRACK*OBJECT GET"] 1]}] [$tbtn cget -text]
    set toggle_w "[drv_var $ed LIGHTLIST_EDITOR pos_track].frame.toggle"
    drv_check "assigning a container switches the tracking on" [expr {[engine "$L*POSITION*TRACK*ACTIVE GET"] == 1}] [engine "$L*POSITION*TRACK*ACTIVE GET"]
    press $toggle_w
    settle
    drv_check "the tracking toggle (off) reached the document" [expr {[engine "$L*POSITION*TRACK*ACTIVE GET"] == 0}] [engine "$L*POSITION*TRACK*ACTIVE GET"]
    press $toggle_w
    settle
    drv_check "the tracking toggle (on) reached the document" [expr {[engine "$L*POSITION*TRACK*ACTIVE GET"] == 1}] [engine "$L*POSITION*TRACK*ACTIVE GET"]
    # ---- copy a light with the mouse: the row of light 4 is dragged onto the row of light 5 (LIGHT5 SET SCENE*..*LIGHT4, LIGHTLIST_EDITOR::dd_receive_light) ----
    lassign [row_point $list 4] sx sy
    lassign [row_point $list 5] tx ty
    drv_drag $list $sx $sy $list $tx $ty
    settle
    set same_fields {}
    foreach f {active type position rotation exponent cutoff color.color color.ambient color.diffuse color.specular color.emission color.shininess color.alpha position_track.object position_track.active rotation_track.object rotation_track.active} {
        if {[want - light4.$f] ne [want - light5.$f]} {lappend same_fields "-|light5.$f"}
    }
    drv_check "the dragged light copy reached the document: light 5 has light 4's position, direction, type and exponent" [expr {[vec_equal [engine "$S_L5*POSITION GET"] [want - light4.position]] && [vec_equal [engine "$S_L5*ROTATION GET"] [want - light4.rotation]]         && [engine "$S_L5*TYPE GET"] eq [engine "$S_L4*TYPE GET"] && abs([engine "$S_L5*EXPONENT GET"] - [want - light4.exponent]) < 0.001}] "[engine "$S_L5*POSITION GET"] [engine "$S_L5*TYPE GET"]"
    drv_shot light_edited
    set saved_expect [list "-|light2.active" "-|light2.type" "-|light2.position" "-|light2.rotation" "-|light2.exponent" "-|light2.color.color" "-|light2.color.ambient" "-|light2.color.diffuse" \
        "-|light2.color.specular" "-|light2.color.emission" "-|light2.position_track.object" "-|light2.position_track.active"]
    set saved [check_saved "Light editor" [concat [list "-|light2.active" "-|light2.type" "-|light2.position" "-|light2.rotation" "-|light2.exponent" "-|light2.color.color" "-|light2.position_track.object" \
        "-|light2.position_track.active"] $same_fields] [list "-|light2.color.ambient" "-|light2.color.diffuse" "-|light2.color.specular" "-|light2.color.emission"]]
    # ---- undo / redo through the UI ----
    for {set i 0} {$i < 20} {incr i} {ui_undo}
    drv_check "UI Undo (all steps) restored light 2's state" [expr {[engine "$L*ACTIVE GET"] == [dump_num - light2.active] && [engine "$L*TYPE GET"] eq [dump_num - light2.type]}] "[engine "$L*ACTIVE GET"] [engine "$L*TYPE GET"]"
    drv_check "and the position" [vec_equal [engine "$L*POSITION GET"] [want - light2.position]] [engine "$L*POSITION GET"]
    drv_check "and the tracking" [expr {[engine "$L*POSITION*TRACK*OBJECT GET"] eq ""}] [engine "$L*POSITION*TRACK*OBJECT GET"]
    drv_check "and the copied light 5" [expr {[vec_equal [engine "$S_L5*POSITION GET"] [want - light5.position]] && [engine "$S_L5*TYPE GET"] eq [string toupper [want - light5.type]]}] "[engine "$S_L5*POSITION GET"] [engine "$S_L5*TYPE GET"]"
    click_row $list 2
    drv_check "the Light editor on screen shows light 2's file values again" [vec_equal "[$px get] [$py get] [$pz get]" [want - light2.position]] "[$px get] [$py get] [$pz get]"
}
