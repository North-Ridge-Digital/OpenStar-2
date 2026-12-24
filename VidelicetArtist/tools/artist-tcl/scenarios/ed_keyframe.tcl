# A5b: the keyframe editor (an_keyframe.itk, with its handle editor part) of the Stage editor in the real UI, on the fixture scene vptest/AnimKeys
# (tests/scene_edit/anim_keys.edit, made by build\viewport_fixture.exe: one container with Pos, Float (alpha), Rotation, Scaling, Color, Flag keys, a director event and an action key).
# Every input is a Tk event inside the host process. The expectation is the independent A1 reader's dump of the fixture file (ARTIST_DUMP_POSE adds the objects' pose members).
#   1. the widgets against the file, for every key kind
#   2. edits through the widgets: engine answer, undo step text
#   3. Undo / Redo from the UI, Save, and the A1 parser: the saved file differs in exactly the edited fields
set ::env(ARTIST_DUMP_POSE) 1

# ---- helpers ---------------------------------------------------------------------------------------------------------------------------------------------
proc kf_init {} {
    set ::kf_oe [drv_var [st_stage] STAGE_EDITOR object_editor]
    set ::kf_ed [drv_var $::kf_oe ANIMATION_OBJECT_EDITOR keyframe_editor]
}
proc kf_main {} {return [drv_var $::kf_ed AN_KEYFRAME main]}
proc kf_w {name} {return [drv_var $::kf_ed AN_KEYFRAME $name]}
# the value of a `common` array of the editor (one editor object: one element)
proc kf_c {name} {set l [array get ::AN_KEYFRAME::$name]; return [lindex $l 1]}
proc kf_obj {} {return [drv_var $::kf_oe ANIMATION_OBJECT_EDITOR object]}
proc kf_type {} {return [drv_var $::kf_ed AN_KEYFRAME keyframe_type]}
# the key of animation area row type `type`, index `idx`: press and release on it; the keyframe editor shows it
proc kf_select {type idx} {
    update idletasks
    lassign [st_key_xy $type $idx] x y id frame
    drv_click [st_ae] $x $y
    set ::kf_want "#$id"
    drv_until {[drv_var $::kf_oe ANIMATION_OBJECT_EDITOR current_object_type] eq "KEYFRAME" && [kf_obj] eq $::kf_want} 8000
    drv_wait 700
    return $id
}
proc kf_find {class text {var ""}} {
    foreach w [all_descendants [kf_main]] {
        if {[winfo class $w] ne $class || ![winfo viewable $w]} continue
        if {[catch {$w cget -text} t] || $t ne $text} continue
        if {$var ne "" && [string first $var [$w cget -variable]] < 0} continue
        return $w
    }
    return ""
}
proc kf_press {class text {var ""}} {
    set w [kf_find $class $text $var]
    if {$w eq ""} {drv_log "kf_press: no viewable $class '$text' $var"; return 0}
    click_widget $w
    kf_flush
    return 1
}
# the UI makes one undo step of the edits of an object that are less than a second apart (undo_functions.itk), so every edit waits for the step to end
proc kf_flush {} {drv_wait 1250}
# second_to_frame (time_convert.itk): round(time * frame rate)
proc kf_frame {seconds} {return [expr {int(round(double($seconds) * [st_fps]))}]}
proc kf_set {name value} {type_value [kf_w $name] $value; kf_flush}
proc kf_num {s} {return [lindex $s 0]}
proc kf_near {a b {tol 0.002}} {return [expr {abs(double($a) - double($b)) <= $tol}]}
proc kf_nears {got want {tol 0.002}} {
    if {[llength $got] != [llength $want]} {return 0}
    foreach a $got b $want {if {![kf_near $a $b $tol]} {return 0}}
    return 1
}
proc kf_state {} {return [engine "MAIN*UNDOREDO*STATE GET"]}
proc kf_step_text {} {return [lindex [kf_state] 2]}
# the file's key line: {time name values-text handle-texts}
proc kf_file {path field {dict ""}} {
    if {$dict eq ""} {set line [want $path $field]} else {set line [dict get $dict "$path|$field"]}
    regexp {^(\S+) \{(.*?)\} (.*)$} $line -> time name rest
    set parts [split $rest "|"]
    return [list $time $name [string trim [lindex $parts 0]] [string trim [lindex $parts 1]] [string trim [lindex $parts 2]]]
}
proc kf_mode_word {n} {return [lindex {SMOOTH LINEAR JUMP} $n]}
proc kf_lock_word {n} {return [lindex {LOCKED SINGLE MIRROR} $n]}

# the handle editor against a file handle text "lm la lw rm ra rw lock" (angles in degrees, weights in percent)
proc kf_check_handle {title text} {
    lassign $text lm la lw rm ra rw lock
    set ok [expr {[kf_c handle_left_mode] eq [kf_mode_word $lm] && [kf_c handle_right_mode] eq [kf_mode_word $rm] && [kf_c handle_lock_style] eq [kf_lock_word $lock]}]
    if {[kf_mode_word $lm] eq "SMOOTH"} {
        set ok [expr {$ok && [kf_near [[kf_w handle_left_angle] get] $la 0.01] && [kf_near [[kf_w handle_left_weight] get] $lw 0.01]}]
    }
    if {[kf_mode_word $rm] eq "SMOOTH"} {
        set ok [expr {$ok && [kf_near [[kf_w handle_right_angle] get] $ra 0.01] && [kf_near [[kf_w handle_right_weight] get] $rw 0.01]}]
    }
    drv_check "$title: the handle editor shows the file's handle" $ok "file <$text> widgets [kf_c handle_left_mode] [[kf_w handle_left_angle] get] [[kf_w handle_left_weight] get] / [kf_c handle_right_mode] [[kf_w handle_right_angle] get] [[kf_w handle_right_weight] get] / [kf_c handle_lock_style]"
}
proc kf_check_common {title path field id} {
    lassign [kf_file $path $field] time name values
    drv_check "$title: the editor's key is #$id, type [kf_type]" [expr {[kf_obj] eq "#$id"}] [kf_obj]
    drv_check "$title: name and time (frame) of the file" [expr {[[kf_w keyframe_name] get] eq $name && [[kf_w keyframe_time] get] == [kf_frame $time]}] "name <[[kf_w keyframe_name] get]> file <$name>; frame [[kf_w keyframe_time] get] file [kf_frame $time] ($time s)"
    return $values
}

# ---- 1. the widgets against the file ---------------------------------------------------------------------------------------------------------------------
proc scenario_kf_widgets {} {
    # Pos key 1: x y z, lock ("Manual Speed"), the path handle and, after the Speed Control button, the speed handle
    set id [kf_select 7 0]
    set v [kf_check_common "Pos key" 1 anim.position.channel1.key1 $id]
    lassign [kf_file 1 anim.position.channel1.key1] t n vals h1 h2
    drv_check "Pos key: type POSITION, x y z of the file" [expr {[kf_type] eq "POSITION" && [kf_nears [list [[kf_w keyframe_pos_value_x] get] [[kf_w keyframe_pos_value_y] get] [[kf_w keyframe_pos_value_z] get]] [lrange $vals 0 2]]}] "widgets [[kf_w keyframe_pos_value_x] get] [[kf_w keyframe_pos_value_y] get] [[kf_w keyframe_pos_value_z] get] file $vals"
    drv_check "Pos key: Manual Speed (lock) is the file's [lindex $vals 4]" [expr {[kf_c keyframe_pos_lock_in_time_var] == [lindex $vals 4]}] [kf_c keyframe_pos_lock_in_time_var]
    kf_check_handle "Pos key path handle" $h1
    kf_press Radiobutton "Speed Control"
    kf_check_handle "Pos key speed handle" $h2
    kf_press Radiobutton "Path Control"
    # Float key 2 (alpha, value in percent)
    set id [kf_select 4 1]
    set v [kf_check_common "Float key" 1 anim.alpha.channel1.key2 $id]
    lassign [kf_file 1 anim.alpha.channel1.key2] t n vals h1
    drv_check "Float key: type FLOAT, value of the file" [expr {[kf_type] eq "FLOAT" && [kf_near [[kf_w keyframe_float_value] get] [lindex $vals 0]]}] "[[kf_w keyframe_float_value] get] file [lindex $vals 0]"
    kf_check_handle "Float key" $h1
    # Rotation key 2 (degrees)
    set id [kf_select 9 1]
    kf_check_common "Rotation key" 1 anim.rotation.channel1.key2 $id
    lassign [kf_file 1 anim.rotation.channel1.key2] t n vals h1
    drv_check "Rotation key: type ROTATION, x y z of the file, interpolation AXIS" [expr {[kf_type] eq "ROTATION" && [kf_nears [list [[kf_w keyframe_rot_value_x] get] [[kf_w keyframe_rot_value_y] get] [[kf_w keyframe_rot_value_z] get]] [lrange $vals 0 2]] && [kf_c keyframe_rot_interpolation] eq "AXIS"}] "widgets [[kf_w keyframe_rot_value_x] get] [[kf_w keyframe_rot_value_y] get] [[kf_w keyframe_rot_value_z] get] file $vals [kf_c keyframe_rot_interpolation]"
    kf_check_handle "Rotation key" $h1
    # Scaling key 2
    set id [kf_select 8 1]
    kf_check_common "Scaling key" 1 anim.scaling.channel1.key2 $id
    lassign [kf_file 1 anim.scaling.channel1.key2] t n vals h1
    drv_check "Scaling key: type SCALING, x y z of the file, style LOCKED (lock 0)" [expr {[kf_type] eq "SCALING" && [kf_nears [list [[kf_w keyframe_scale_value_x] get] [[kf_w keyframe_scale_value_y] get] [[kf_w keyframe_scale_value_z] get]] [lrange $vals 0 2]] && [kf_c keyframe_scale_style] eq "LOCKED"}] "widgets [[kf_w keyframe_scale_value_x] get] [[kf_w keyframe_scale_value_y] get] [[kf_w keyframe_scale_value_z] get] file $vals [kf_c keyframe_scale_style]"
    kf_check_handle "Scaling key" $h1
    # Color key 1: the GUI shows the colour with the engine's mixed up order when the channel has an alpha (an_keyframe.itk 1719): r = v3, g = v2, b = v1 (x 255), a = v0 (x 100)
    # recompute (an_keyframe.itk 1013-1022) sets `color_editor_with_alpha` AFTER it has put the values into the widgets: the first colour key shown uses the previous state (no alpha: plain order),
    # the next one the alpha order. Select the key twice to see the editor's settled display.
    set id [kf_select 11 0]
    set first [list [[kf_w keyframe_color_r] get] [[kf_w keyframe_color_g] get] [[kf_w keyframe_color_b] get] [[kf_w keyframe_color_a] get]]
    drv_log "Color key shown first (before the alpha flag is known): $first"
    kf_select 6 0
    set id [kf_select 11 0]
    kf_check_common "Color key" 1 anim.material.channel2.key1 $id
    lassign [kf_file 1 anim.material.channel2.key1] t n vals
    lassign $vals c0 c1 c2 c3
    set shown [list [[kf_w keyframe_color_r] get] [[kf_w keyframe_color_g] get] [[kf_w keyframe_color_b] get] [[kf_w keyframe_color_a] get]]
    drv_check "Color key: type COLOR, R G B A as the editor computes them from the file's [lrange $vals 0 3]" [expr {[kf_type] eq "COLOR" && [kf_nears $shown [list [expr {$c3 * 255.0}] [expr {$c2 * 255.0}] [expr {$c1 * 255.0}] [expr {$c0 * 100.0}]] 0.05]}] "widgets $shown"
    # Flag key 2 (the container's visibility), off
    set id [kf_select 6 1]
    kf_check_common "Flag key" 1 anim.active.key2 $id
    lassign [kf_file 1 anim.active.key2] t n vals
    drv_check "Flag key: type FLAG, off as the file says ($vals)" [expr {[kf_type] eq "FLAG" && [kf_c keyframe_flag_var] == $vals && [[kf_w keyframe_flag_value] cget -text] eq [expr {$vals ? "On" : "Off"}]}] "[kf_c keyframe_flag_var] [[kf_w keyframe_flag_value] cget -text]"
    # director event key 1 (TAG, direction NORMAL = 0 in the file)
    set id [kf_select 1 0]
    lassign [kf_file - stage.director1.events.key1] t n vals
    drv_check "Event key: type EVENT, TAG at frame [kf_frame $t]" [expr {[kf_type] eq "EVENT" && [kf_c keyframe_event_type_var] eq "TAG" && [[kf_w keyframe_time] get] == [kf_frame $t]}] "[kf_type] [kf_c keyframe_event_type_var] frame [[kf_w keyframe_time] get] file <$vals>"
    # action key 1: the command text, mode, direction, countdown
    set id [kf_select 12 0]
    lassign [kf_file - stage.director1.action1.act1.key1] t n vals
    drv_check "Action key: type ACTION, the text of the file" [expr {[kf_type] eq "ACTION" && [string trim [[kf_w keyframe_action_text] get 1.0 end]] eq "go;stop"}] "<[string trim [[kf_w keyframe_action_text] get 1.0 end]]> file <$vals>"
}

# ---- 2. edits through the widgets ------------------------------------------------------------------------------------------------------------------------
proc scenario_kf_edits {} {
    set steps0 [lindex [kf_state] 0]
    # Pos key 1: y, then the time (the key is locked in time, so the field is enabled)
    set id [kf_select 7 0]
    kf_set keyframe_pos_value_y 33
    drv_check "Pos y typed: the engine's key value" [kf_nears [engine "#$id*VALUE GET"] {-200 33 0}] [engine "#$id*VALUE GET"]
    drv_check "Pos y typed: one undo step 'Keyframe Value'" [expr {[lindex [kf_state] 0] == $steps0 + 1 && [kf_step_text] eq "Keyframe Value"}] [kf_state]
    kf_set keyframe_time 40
    set t [engine "#$id*TIME GET"]
    drv_check "Pos time typed (frame 40): the engine's key time" [kf_near $t [expr {40 / double([st_fps])}] 0.002] $t
    drv_check "Pos time: undo step 'Keyframe Time'" [expr {[kf_step_text] eq "Keyframe Time"}] [kf_state]
    # the speed handle: Speed Control, then "active" and a weight
    kf_press Radiobutton "Speed Control"
    kf_press Checkbutton "active"
    drv_check "Pos: the speed handle is active in the engine" [expr {[engine "#$id*USE_SPEED_HANDLE GET"] == 1}] [engine "#$id*USE_SPEED_HANDLE GET"]
    kf_set handle_left_weight 55
    set d [engine "#$id*SPEED_HANDLE*DATA GET"]
    drv_check "Pos speed handle: left weight typed 55 (percent)" [kf_near [lindex $d 2] 55 0.01] $d
    kf_press Radiobutton "Path Control"
    kf_set handle_right_angle 20
    set d [engine "#$id*HANDLE*DATA GET"]
    drv_check "Pos path handle: right bias typed 20 degrees" [kf_near [lindex $d 4] 20 0.01] $d

    # Float key (alpha) 2: value, the handle's left mode, weight, lock style
    set id [kf_select 4 1]
    kf_set keyframe_float_value 55
    drv_check "Float value typed: the engine's key value" [kf_near [engine "#$id*VALUE GET"] 55] [engine "#$id*VALUE GET"]
    kf_set handle_left_weight 60
    kf_set handle_left_angle 30
    set d [engine "#$id*HANDLE*DATA GET"]
    drv_check "Float handle: left weight 60, left bias 30 (lock style LOCKED mirrors the right side)" [expr {[kf_near [lindex $d 2] 60 0.01] && [kf_near [lindex $d 1] 30 0.01] && [kf_near [lindex $d 5] 60 0.01] && [kf_near [lindex $d 4] -30 0.01]}] $d
    kf_press Radiobutton "Single" handle_lock_style
    set d [engine "#$id*HANDLE*DATA GET"]
    drv_check "Float handle: lock style SINGLE" [expr {[lindex $d 6] eq "SINGLE"}] $d
    kf_press Radiobutton "Linear" handle_left_mode
    set d [engine "#$id*HANDLE*DATA GET"]
    drv_check "Float handle: left mode LINEAR" [expr {[lindex $d 0] eq "LINEAR" && [lindex $d 3] eq "SMOOTH"}] $d

    # Rotation key 2: z, Quaternion, spin
    set id [kf_select 9 1]
    kf_set keyframe_rot_value_z 45
    drv_check "Rotation z typed: the engine's key value" [kf_nears [engine "#$id*VALUE GET"] {0 0 45}] [engine "#$id*VALUE GET"]
    kf_press Radiobutton "Quaternion"
    drv_check "Rotation: interpolation QUATERNION in the engine, the spin control is shown" [expr {[engine "#$id*INTERPOLATION GET"] eq "QUATERNION" && [winfo viewable [kf_w keyframe_rot_spin]]}] "[engine "#$id*INTERPOLATION GET"]"
    kf_set keyframe_rot_spin 1
    drv_check "Rotation: spin typed" [expr {[engine "#$id*SPIN GET"] == 1}] [engine "#$id*SPIN GET"]
    kf_press Radiobutton "Axis"

    # Scaling key 2: style Single, then x
    set id [kf_select 8 1]
    kf_press Radiobutton "Single" keyframe_scale_style
    drv_check "Scaling: style SINGLE = lock 1 in the engine" [expr {[engine "#$id*LOCK GET"] == 1}] [engine "#$id*LOCK GET"]
    kf_set keyframe_scale_value_x 4
    drv_check "Scaling x typed (Single): the engine's key value" [kf_nears [engine "#$id*VALUE GET"] {4 3 1}] [engine "#$id*VALUE GET"]

    # Color key 1: the red field (the editor sends the mixed order when there is an alpha)
    set id [kf_select 11 0]
    kf_select 6 0
    set id [kf_select 11 0]
    kf_set keyframe_color_r 51
    set got [engine "#$id*VALUE GET"]
    drv_check "Color red typed 51 (= 0.2): the engine's stored colour (alpha, blue, green, red order)" [kf_nears $got {0.2 0.4 0.6 0.2} 0.01] $got

    # Flag key 2: the button
    set id [kf_select 6 1]
    kf_press Checkbutton "Off"
    drv_check "Flag pressed: on in the engine and on the button" [expr {[engine "#$id*VALUE GET"] == 1 && [[kf_w keyframe_flag_value] cget -text] eq "On"}] "[engine "#$id*VALUE GET"] [[kf_w keyframe_flag_value] cget -text]"

    # event key 1: Pause with a length of 15 frames
    set id [kf_select 1 0]
    kf_press Radiobutton "Pause"
    drv_check "Event: type PAUSE in the engine" [expr {[engine "#$id*VALUE GET"] eq "PAUSE"}] [engine "#$id*VALUE GET"]
    kf_set keyframe_event_pause_length 15
    drv_check "Event: pause length typed (15 frames)" [kf_near [engine "#$id*PAUSE_LENGTH GET"] [expr {15 / double([st_fps])}] 0.002] [engine "#$id*PAUSE_LENGTH GET"]
    kf_press Radiobutton "Reverse"
    drv_check "Event: direction REVERSE" [expr {[engine "#$id*DIRECTION GET"] eq "REVERSE"}] [engine "#$id*DIRECTION GET"]

    # action key 1: the text, Task, Reverse, countdown 3
    set id [kf_select 12 0]
    set txt [kf_w keyframe_action_text]
    $txt delete 1.0 end
    $txt insert 1.0 "go;play"
    focus -force $txt
    event generate $txt <KeyRelease> -keysym x
    drv_wait 700
    drv_check "Action: the text typed reaches the engine" [expr {[engine "#$id*VALUE GET"] eq "go;play"}] [engine "#$id*VALUE GET"]
    kf_press Radiobutton "Task"
    drv_check "Action: mode TASK" [expr {[engine "#$id*MODE GET"] eq "TASK"}] [engine "#$id*MODE GET"]
    kf_press Radiobutton "Reverse"
    drv_check "Action: direction REVERSE" [expr {[engine "#$id*DIRECTION GET"] eq "REVERSE"}] [engine "#$id*DIRECTION GET"]
    kf_press Checkbutton "Countdown"
    kf_set countdown_number 3
    drv_check "Action: countdown on, 3" [expr {[engine "#$id*USE_COUNTDOWN GET"] == 1 && [engine "#$id*COUNTDOWN GET"] == 3}] "[engine "#$id*USE_COUNTDOWN GET"] [engine "#$id*COUNTDOWN GET"]"
}

# ---- 3. Undo / Redo from the UI, Save, reload ------------------------------------------------------------------------------------------------------------
proc scenario_kf_save {} {
    # Undo of the last step (the countdown number) and Redo, seen in the engine and in the editor
    set id [kf_select 12 0]
    drv_check "Before Undo: countdown 3" [expr {[engine "#$id*COUNTDOWN GET"] == 3}] ""
    ui_undo
    drv_check "UI Undo: the countdown is back at its old value" [expr {[engine "#$id*COUNTDOWN GET"] != 3}] [engine "#$id*COUNTDOWN GET"]
    ui_redo
    drv_check "UI Redo: the countdown is 3 again" [expr {[engine "#$id*COUNTDOWN GET"] == 3}] [engine "#$id*COUNTDOWN GET"]
    # Save, and exactly the edited fields differ in the A1 parser's dump
    set saved [check_saved "Keyframe edits" {"1|anim.position.channel1.key1" "1|anim.alpha.channel1.key2" "1|anim.rotation.channel1.key2" "1|anim.scaling.channel1.key2" "1|anim.material.channel2.key1" "1|anim.active.key2" "-|stage.director1.events.key1" "-|stage.director1.action1.act1.key1"} {"1|xform.position" "1|xform.rotation" "1|xform.scaling" "1|alpha.alpha" "1/1|alpha.alpha" "2/1|alpha.alpha"}]
    if {$saved eq ""} {return}
    lassign [kf_file 1 anim.position.channel1.key1 $saved] t n vals h1 h2
    drv_check "Saved Pos key 1: y 33, time frame 40, speed handle left weight 55, path handle right bias 20" [expr {[kf_near [lindex $vals 1] 33 0.001] && [kf_frame $t] == 40 && [kf_near [lindex $h2 2] 55 0.01] && [kf_near [lindex $h1 4] 20 0.01]}] "$t $vals | $h1 | $h2"
    lassign [kf_file 1 anim.alpha.channel1.key2 $saved] t n vals h1
    drv_check "Saved Float key 2: 55, left weight 60, left bias 30, left mode LINEAR, SINGLE" [expr {[kf_near [lindex $vals 0] 55 0.001] && [lindex $h1 0] == 1 && [lindex $h1 6] == 1 && [kf_near [lindex $h1 2] 60 0.01] && [kf_near [lindex $h1 1] 30 0.01]}] "$vals | $h1"
    lassign [kf_file 1 anim.rotation.channel1.key2 $saved] t n vals h1
    drv_check "Saved Rotation key 2: z 45" [kf_near [lindex $vals 2] 45 0.001] $vals
    lassign [kf_file 1 anim.scaling.channel1.key2 $saved] t n vals h1
    drv_check "Saved Scaling key 2: 4 3 1, lock 1" [expr {[kf_nears [lrange $vals 0 2] {4 3 1}] && [lindex $vals 4] == 1}] $vals
    lassign [kf_file - stage.director1.events.key1 $saved] t n vals
    drv_check "Saved event key: PAUSE, dir, pause 0.5005" [expr {[string match "PAUSE dir 2 pause 0.50*" $vals]}] $vals
    lassign [kf_file - stage.director1.action1.act1.key1 $saved] t n vals
    drv_check "Saved action key: mode, dir, countdown 3, text go;play" [expr {[string match "mode 1 dir 2 countdown 1 3 text {go;play}" $vals]}] $vals
}

# ---- 4. the timeline's Update button (KEY UPDATE) after a playback pose --------------------------------------------------------------------------------------
proc an_tree_click {text} {
    set hl [drv_var [st_stage] STAGE_EDITOR tree_hlist]
    foreach e [all_entries $hl] {
        if {[$hl entrycget $e -text] ne $text} continue
        lassign [$hl info bbox $e] x1 y1 x2 y2
        drv_click $hl [expr {$x1 + 8}] [expr {($y1 + $y2) / 2}]
        drv_wait 1500
        return $e
    }
    return ""
}
proc kf_count {saved path field} {
    if {![dict exists $saved "$path|$field"]} {return -1}
    regexp {keys (\d+)} [dict get $saved "$path|$field"] -> n
    return $n
}
proc scenario_kf_update {} {
    set sc [st_scene]
    set loc "$sc*TREE*1"
    set tl [drv_obj TIMELINE_EDITOR]
    drv_check "the Box row of the Stage tree is selected" [expr {[an_tree_click Box] ne ""}] ""
    drv_check "the timeline editor edits the container" [expr {[drv_var $tl TIMELINE_EDITOR object] ne ""}] "[drv_var $tl TIMELINE_EDITOR object]"
    # the playback pose: the timeline field at frame 60 (2.002 s) is a SHOW; the container's position / rotation / scaling / alpha members are the pose of their channels at that time
    st_set_time 60
    drv_wait 1500
    set pos [engine "$loc*TRANSFORMATION*POSITION GET"]
    drv_check "after the SHOW to frame 60 the position member lies on the path between key 2 and key 3 (x between 0 and 200)" [expr {[lindex $pos 0] > 0 && [lindex $pos 0] < 200}] $pos
    set rot [engine "$loc*TRANSFORMATION*ROTATION GET"]
    drv_check "the rotation member follows the rotation keys (0 0 0 at 0.5 s, 0 0 90 at 2.5 s): z between 0 and 90" [expr {[lindex $rot 2] > 0 && [lindex $rot 2] < 90}] $rot
    # the viewport's drag would set the member: here the same command
    engine "$loc*TRANSFORMATION*POSITION SET 77 88 0"
    set before [engine "MAIN*UNDOREDO*STATE GET"]
    click_widget [drv_var $tl TIMELINE_EDITOR key_update]
    drv_wait 2500
    set state [engine "MAIN*UNDOREDO*STATE GET"]
    drv_check "the Update button made an undo step 'Update'" [expr {[lindex $state 0] == [lindex $before 0] + 1 && [lindex $state 2] eq "Update"}] "$before -> $state"
    set ok [ui_save]
    drv_check "Update button: the UI's Save wrote the scene" $ok $::save_file
    if {!$ok} return
    set saved [dump_load $::save_file]
    set diff [dump_diff $::exp $saved]
    drv_log "Update button: differences against the fixture: [dump_diff_text $::exp $saved]"
    set stray {}
    foreach k $diff {if {![regexp {^[0-9/]+\|(anim\.(position|material)\.|xform\.|alpha\.alpha$)} $k]} {lappend stray $k}}
    drv_check "Update button: only the animation of the position / material groups and the pose members differ from the fixture" [expr {[llength $stray] == 0}] "stray <$stray>"
    drv_check "Update: the position channel got a fourth key (the live position was off the path)" [expr {[kf_count $saved 1 anim.position.channel1] == 4}] [kf_count $saved 1 anim.position.channel1]
    lassign [kf_file 1 anim.position.channel1.key3 $saved] t n vals
    # the key is unlocked and interior: rebuild_frame_values 00426C10 retimes it by the path length (it was put at frame 60 = 2.002 s)
    drv_check "Update: the new key holds the member 77 88 0 and lies between its neighbours (1.5 s .. 2.5 s) after the retiming" [expr {$t > 1.5 && $t < 2.5 && [kf_nears [lrange $vals 0 2] {77 88 0}]}] "$t $vals"
    foreach {what path field want} {alpha 1 anim.alpha.channel1 3 rotation 1 anim.rotation.channel1 2 scaling 1 anim.scaling.channel1 2 visible 1 anim.active 2} {
        drv_check "Update: the $what channel already gave the live value at that time: no key added" [expr {[kf_count $saved $path $field] == $want}] [kf_count $saved $path $field]
    }
    drv_check "Update: the diffuse colour channel got a key (its member has alpha 0, the keys do not: tmp_color.alpha = 0 in AN_MATERIAL::Update_keyframe)" [expr {[kf_count $saved 1 anim.material.channel2] == 3}] [kf_count $saved 1 anim.material.channel2]
    lassign [kf_file 1 anim.position.channel1.key3 $saved] t n vals
    # the Update button moves the timeline on (move_timeline_after_update): the SHOW of that time rewrites the pose, and Save writes it
    set after_time [engine "$sc*STAGE*DIRECTOR*Default GET_TIMELINE"]
    drv_log "Update: the timeline is at $after_time s after the update"
    if {$after_time >= 2.5} {
        drv_check "the saved pose members are the poses at the timeline's $after_time s (past the last key): the last keys' values" [expr {[kf_nears [want_saved $saved 1 xform.position] {200 -50 0}] && [kf_nears [want_saved $saved 1 xform.rotation] {0 0 90}] && [kf_nears [want_saved $saved 1 xform.scaling] {2 3 1}]}] "[want_saved $saved 1 xform.position] / [want_saved $saved 1 xform.rotation] / [want_saved $saved 1 xform.scaling]"
    } else {
        drv_log "Update: saved pose members [want_saved $saved 1 xform.position] / [want_saved $saved 1 xform.rotation] / [want_saved $saved 1 xform.scaling]"
    }
    # UI Undo takes the keys back, Redo returns them
    ui_undo
    set after_undo [engine "$loc*ANIMATION*TRANSFORMATION*POSITION*POSITION*KEY*4*TIME GET"]
    drv_check "UI Undo of 'Update': the fourth position key is gone" [expr {[string match "*invalid*" $after_undo] || [string match "ERROR*" $after_undo] || $after_undo eq ""}] "<$after_undo>"
    ui_redo
    drv_check "UI Redo: the fourth position key is back" [kf_near [engine "$loc*ANIMATION*TRANSFORMATION*POSITION*POSITION*KEY*4*TIME GET"] 2.5 0.001] [engine "$loc*ANIMATION*TRANSFORMATION*POSITION*POSITION*KEY*4*TIME GET"]
}
proc want_saved {saved path field} {return [dict get $saved "$path|$field"]}
# ---- 5. segments of the animation area: container group move / scale, channel segment, director marks ----------------------------------------------------------
proc an_row_of_type {type} {
    upvar #0 [st_state] s
    foreach r $s(rows) {if {$s(row,$r,type) == $type} {return $r }}
    return ""
}
# Tk y of the middle of a row: the key rectangles of any row with keys give the GL y of that row, rows are 16 pixels apart
proc an_row_y {rowkey} {
    upvar #0 [st_state] s
    set i [lsearch -exact $s(rows) $rowkey]
    foreach r $s(rows) {
        set k [lindex $s(row,$r,kfs) 0]
        if {$k eq ""} continue
        set j [lsearch -exact $s(rows) $r]
        lassign [lrange $k 6 7] y0 y1
        return [expr {int($s(height) - (($y0 + $y1) / 2.0 + 16 * ($j - $i)))}]
    }
    return -1
}
proc an_x {frame} {return [::togl_anim::px [st_state] $frame]}
# press at (x, y), drag by dx pixels in steps with the left button down, release
proc an_drag {x y dx {steps 4}} {
    set ae [st_ae]
    update idletasks
    event generate $ae <Enter> -x $x -y $y
    event generate $ae <Motion> -x $x -y $y
    update
    event generate $ae <ButtonPress-1> -x $x -y $y
    update
    for {set i 1} {$i <= $steps} {incr i} {
        event generate $ae <Motion> -x [expr {$x + $dx * $i / $steps}] -y $y -state 256
        update
    }
    event generate $ae <ButtonRelease-1> -x [expr {$x + $dx}] -y $y
    update
    drv_wait 1800
}
proc kf_times {chan_loc n} {
    set out {}
    for {set i 1} {$i <= $n} {incr i} {lappend out [engine "$chan_loc*KEY*$i*TIME GET"]}
    return $out
}
proc an_click {x y} {
    set ae [st_ae]
    set tm [expr {[clock milliseconds] & 0x7FFFFFFF}]
    event generate $ae <Enter> -x $x -y $y -time $tm
    event generate $ae <Motion> -x $x -y $y -time [incr tm 2]
    event generate $ae <ButtonPress-1> -x $x -y $y -time [incr tm 10]
    event generate $ae <ButtonRelease-1> -x $x -y $y -time [incr tm 40]
    update
}
proc an_cmds {log pattern} {
    set out {}
    if {[catch {set f [open $log r]} err]} {return "(log unreadable: $err)"}
    foreach line [split [read $f] "\n"] {if {[regexp $pattern $line]} {lappend out [string trim $line]}}
    close $f
    return $out
}
proc scenario_kf_segments {} {
    set sc [st_scene]
    set loc "$sc*TREE*1"
    set pos "$loc*ANIMATION*TRANSFORMATION*POSITION*POSITION"
    set alpha "$loc*ANIMATION*ALPHA*ALPHA"
    set kid "$sc*TREE*2/1*ANIMATION*ALPHA*ALPHA"
    set before_pos [kf_times $pos 3]
    set before_alpha [kf_times $alpha 3]
    drv_log "segments: rows [lmap r [st_rows] {lrange $r 0 2}]"
    # 1. a container row's segment: the widget calls MOVE_SEGMENT, the Stage editor sends <row>*KEY MOVE <start> <end> <delta> (AN_BASE::_command on the AN_CONTAINER 0042FA30)
    upvar #0 [st_state] s
    set crow ""
    foreach r $s(rows) {if {$s(row,$r,type) == 2} {set crow $r; break}}
    set seg [lindex $s(row,$crow,segs) 0]
    drv_check "the container row has a segment" [expr {$seg ne ""}] "$seg"
    set mid [expr {int(([lindex $seg 0] + [lindex $seg 1]) / 2)}]
    set y [an_row_y $crow]
    set steps0 [lindex [engine "MAIN*UNDOREDO*STATE GET"] 0]
    an_drag [an_x $mid] $y 24
    set after_pos [kf_times $pos 3]
    set after_alpha [kf_times $alpha 3]
    set d [expr {([lindex $after_pos 0] - [lindex $before_pos 0]) * [st_fps]}]
    drv_check "dragging the container segment 24 pixels moved the position keys right by $d frames" [expr {$d > 3 && $d < 26}] "$before_pos -> $after_pos"
    set d2 [expr {([lindex $after_alpha 0] - [lindex $before_alpha 0]) * [st_fps]}]
    drv_check "the alpha channel of the same container moved by the same amount" [expr {abs($d2 - $d) < 0.05}] "$before_alpha -> $after_alpha"
    drv_check "all keys moved alike (the spacing of the position keys is unchanged)" [expr {abs(([lindex $after_pos 2] - [lindex $after_pos 0]) - ([lindex $before_pos 2] - [lindex $before_pos 0])) < 0.002}] ""
    set state [engine "MAIN*UNDOREDO*STATE GET"]
    drv_check "the move is one undo step 'Keyframe Move'" [expr {[lindex $state 0] == $steps0 + 1 && [lindex $state 2] eq "Keyframe Move"}] "$steps0 -> $state"
    drv_log "segments: commands [an_cmds $::env(ARTIST_RUN_DIR)/a4_a5b_segments.err {KEY MOVE}]"
    ui_undo
    drv_check "UI Undo: the position keys are back" [kf_nears [kf_times $pos 3] $before_pos 0.0006] [kf_times $pos 3]
    ui_redo
    drv_check "UI Redo: moved again" [kf_nears [kf_times $pos 3] $after_pos 0.0006] [kf_times $pos 3]
    # 2. the right edge of the segment: SCALE_SEGMENT -> <row>*KEY SCALE <start> <end> <origin> <factor> (Scale_keyframe 0042FD80)
    set seg [lindex $s(row,$crow,segs) 0]
    set before_pos [kf_times $pos 3]
    set before_alpha [kf_times $alpha 3]
    set edge [an_x [lindex $seg 1]]
    an_drag [expr {$edge - 1}] $y 40
    set after_pos [kf_times $pos 3]
    set after_alpha [kf_times $alpha 3]
    set span_b [expr {[lindex $before_pos 2] - [lindex $before_pos 0]}]
    set span_a [expr {[lindex $after_pos 2] - [lindex $after_pos 0]}]
    set span_ab [expr {[lindex $before_alpha 2] - [lindex $before_alpha 0]}]
    set span_aa [expr {[lindex $after_alpha 2] - [lindex $after_alpha 0]}]
    drv_check "dragging the right edge scaled the position keys' span (factor [expr {$span_a / $span_b}])" [expr {$span_a > $span_b * 1.05}] "$before_pos -> $after_pos"
    drv_check "the alpha channel scaled by the same factor" [expr {abs($span_aa / $span_ab - $span_a / $span_b) < 0.01}] "$before_alpha -> $after_alpha"
    drv_check "the fixed edge stayed within a frame of the widget's rounding" [expr {abs([lindex $after_pos 0] - [lindex $before_pos 0]) < 0.07}] "[lindex $before_pos 0] -> [lindex $after_pos 0]"
    set state [engine "MAIN*UNDOREDO*STATE GET"]
    drv_check "the scaling is an undo step 'Keyframe Scale'" [expr {[lindex $state 2] eq "Keyframe Scale"}] $state
    drv_log "segments: commands [an_cmds $::env(ARTIST_RUN_DIR)/a4_a5b_segments.err {KEY SCALE}]"
    # 3. MOVE_CONTAINER_GROUP / SCALE_CONTAINER_GROUP: the callback the widget makes for a group row (the stage draws CONTAINER_GROUP rows for the container selected in the scene tree, a state the
    # fixture does not reach; the callback string is the widget's own, evaluated by its callback proc): <row>*ANIMATION_KEYFRAME MOVE | SCALE (SCENETREE::Move_keyframe 00659830: the container and everything below)
    # the group row's object is the container itself (`#<container number>`, TREE GET's second column), not the AN_CONTAINER the container row names
    set ckey ""
    foreach item [drv_ask "$sc*TREE GET"] {if {[lindex $item 0] eq "1"} {set ckey [lindex $item 1]}}
    drv_log "segments: Box is container #$ckey"
    set before_pos [kf_times $pos 3]
    set before_kid [kf_times "$sc*TREE*1/1*ANIMATION*ALPHA*ALPHA" 2]
    set steps0 [lindex [engine "MAIN*UNDOREDO*STATE GET"] 0]
    ::togl_anim::callback [st_state] "MOVE_CONTAINER_GROUP #$ckey 0 9999 10"
    drv_wait 1800
    set after_pos [kf_times $pos 3]
    set after_kid [kf_times "$sc*TREE*1/1*ANIMATION*ALPHA*ALPHA" 2]
    set d [expr {([lindex $after_pos 0] - [lindex $before_pos 0]) * [st_fps]}]
    set dk [expr {([lindex $after_kid 0] - [lindex $before_kid 0]) * [st_fps]}]
    drv_check "MOVE_CONTAINER_GROUP #row 0 9999 10 moved the container's keys by 10 frames ($d) and its child's keys alike ($dk)" [expr {abs($d - 10) < 0.05 && abs($dk - 10) < 0.05}] "$before_pos -> $after_pos; kid $before_kid -> $after_kid"
    set state [engine "MAIN*UNDOREDO*STATE GET"]
    drv_check "the group move is one undo step 'Channel Move'" [expr {[lindex $state 0] == $steps0 + 1 && [lindex $state 2] eq "Channel Move"}] "$steps0 -> $state"
    drv_log "segments: commands [an_cmds $::env(ARTIST_RUN_DIR)/a4_a5b_segments.err {ANIMATION_KEYFRAME}]"
    set before_pos $after_pos
    set before_kid $after_kid
    ::togl_anim::callback [st_state] "SCALE_CONTAINER_GROUP #$ckey 0 9999 0 2"
    drv_wait 1800
    set after_pos [kf_times $pos 3]
    set after_kid [kf_times "$sc*TREE*1/1*ANIMATION*ALPHA*ALPHA" 2]
    drv_check "SCALE_CONTAINER_GROUP #row 0 9999 0 2 doubled the times of the container's keys and of its child's keys" [expr {abs([lindex $after_pos 2] - 2 * [lindex $before_pos 2]) < 0.01 && abs([lindex $after_kid 1] - 2 * [lindex $before_kid 1]) < 0.01}] "$before_pos -> $after_pos; kid $before_kid -> $after_kid"
    # 4. director marks: `t` held while clicking a director row sets a time mark; a single mark dragged moves the whole director (MOVE_DIRECTOR), two marks scale it (SCALE_DIRECTOR)
    set drow ""
    foreach r $s(rows) {if {$s(row,$r,type) == 1} {set drow $r; break}}
    set ae [st_ae]
    set dy [an_row_y $drow]
    focus -force $ae
    event generate $ae <KeyPress> -keysym t
    update
    an_click [an_x 50] $dy
    event generate $ae <KeyRelease> -keysym t
    update
    drv_log "segments: marks a=$::togl_anim::mark_a b=$::togl_anim::mark_b dir=$::togl_anim::mark_dir rect_a=$::togl_anim::rect_a"
    if {$::togl_anim::mark_a == -1.0} {
        drv_log "segments: the time mark was not set"
        return
    }
    lassign $::togl_anim::rect_a ry0 ry1 rx0 rx1
    set mx [expr {int(($rx0 + $rx1) / 2)}]
    set my [expr {int($s(height) - ($ry0 + $ry1) / 2)}]
    drv_log "segments: hit code at the mark ($mx,$my): [::togl_anim::hit [st_state] $mx $my]"
    an_drag $mx $my 20
    set saved1 [dump_after_save]
    regexp {offset (\S+) scale (\S+)} [dict get $saved1 {-|stage.director1}] -> off sc1
    set pat {< -1 #[0-9]+ (MOVE|SCALE) [0-9]}
    drv_log "segments: director after the single mark drag: offset $off scale $sc1; commands [an_cmds $::env(ARTIST_RUN_DIR)/a4_a5b_segments.err $pat]"
    # MOVE_DIRECTOR #row <from> 9999999999.99 <delta>: `<row> MOVE` moves the director's keys from the mark on (AN_DIRECTOR::command MOVE 0043BEA0), here the action key at 2 s; the event key at 1 s is before the mark
    lassign [kf_file - stage.director1.events.key1 $saved1] et en evals
    lassign [kf_file - stage.director1.action1.act1.key1 $saved1] at an avals
    drv_check "a single mark dragged right moved the director's keys behind the mark: the action key is at $at s (was 2), the event key stayed at $et s" [expr {$at > 2.3 && $at < 3.0 && abs($et - 1.0) < 0.001}] "$at $et"
    # two marks: the second click with `t` sets mark b, the dragged mark scales the director about the other one
    focus -force $ae
    event generate $ae <KeyPress> -keysym t
    update
    an_click [an_x 90] $dy
    event generate $ae <KeyRelease> -keysym t
    update
    drv_log "segments: marks a=$::togl_anim::mark_a b=$::togl_anim::mark_b rect_b=$::togl_anim::rect_b"
    if {$::togl_anim::mark_b != -1.0} {
        lassign $::togl_anim::rect_b by0 by1 bx0 bx1
        an_drag [expr {int(($bx0 + $bx1) / 2)}] [expr {int($s(height) - ($by0 + $by1) / 2)}] 20
        set saved2 [dump_after_save]
        lassign [kf_file - stage.director1.action1.act1.key1 $saved2] at2 an2 avals2
        drv_log "segments: action key after the two mark drag: $at2 s (before $at s); commands [an_cmds $::env(ARTIST_RUN_DIR)/a4_a5b_segments.err { (MOVE|SCALE) [0-9.]+ [0-9.]+ [0-9.]+ [0-9.]+$}]"
        drv_check "dragging one of two marks scaled the director's keys about the other mark (the action key moved from $at to $at2)" [expr {abs($at2 - $at) > 0.01}] "$at -> $at2"
    } else {
        drv_check "the second time mark was set" 0 "marks a=$::togl_anim::mark_a b=$::togl_anim::mark_b"
    }
}
proc dump_after_save {} {
    set ok [ui_save]
    drv_check "the UI's Save wrote the scene" $ok $::save_file
    return [dump_load $::save_file]
}
# ---- 6. the keyframe editor's Prev / Next / Add / Delete buttons ----------------------------------------------------------------------------------------------
proc kf_nkeys {channel} {
    set n 0
    while {1} {
        set r [engine "$channel*KEY*[expr {$n + 1}]*TIME GET"]
        if {$r eq "" || [string match "ERROR*" $r] || [string match "*nvalid*" $r]} break
        incr n
    }
    return $n
}
proc scenario_kf_buttons {} {
    set sc [st_scene]
    set ch "$sc*TREE*1*ANIMATION*ALPHA*ALPHA"
    set id [kf_select 4 1]
    kf_press Button "Prev"
    drv_check "Prev: the editor shows the first alpha key" [expr {[kf_obj] ne "#$id" && [kf_near [engine "[kf_obj]*TIME GET"] 0.5 0.001]}] "[kf_obj]"
    kf_press Button "Next"
    kf_press Button "Next"
    drv_check "Next twice: the third alpha key" [kf_near [engine "[kf_obj]*TIME GET"] 2.5 0.001] "[kf_obj]"
    set last [kf_obj]
    kf_press Button "Next"
    drv_check "Next at the last key changes nothing" [expr {[kf_obj] eq $last}] "[kf_obj]"
    # Add: a key at the timeline (frame 60 = 2.002 s, AN_CHANNEL_BASE::Add_key; the engine answers the key)
    st_set_time 60
    drv_wait 1500
    set n0 [kf_nkeys $ch]
    kf_press Button "Add"
    set n1 [kf_nkeys $ch]
    drv_check "Add: the channel has one key more ($n0 -> $n1) and the editor shows the new key at the timeline's time" [expr {$n1 == $n0 + 1 && [kf_near [engine "[kf_obj]*TIME GET"] [expr {60 / double([st_fps])}] 0.002]}] "[kf_obj] [engine "[kf_obj]*TIME GET"]"
    set added [kf_obj]
    kf_press Button "Delete"
    drv_check "Delete: the new key is gone again ([kf_nkeys $ch] keys) and the editor moved to a neighbour" [expr {[kf_nkeys $ch] == $n0 && [kf_obj] ne $added}] "[kf_obj]"
}