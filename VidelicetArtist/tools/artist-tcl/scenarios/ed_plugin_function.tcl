# Generated function editors (main/container_editor.itk -> main/generate_edit.itk GENERATE_EDIT) of a function plugin on a container, through the real UI.
#
# The container editor asks `FUNCTION GET_BUILT_IN PLUGINTYPE_CONTAINER`, makes one GENERATE_EDIT per plugin (`BUILT_IN*FUNCTION*<plugin>*PARAMETER GET` from the plugin
# catalog) and, for the one on the container, `<container>*FUNCTION*<plugin>*DATA GET` (Plugin::command 00607C60: the value, enabled and shown flag of every visible
# parameter; the flags come from the plugin's PLUGIN_GUI_STATUS rules in the catalog). An edit sends `<container>*FUNCTION*<plugin>*<param> SET <value>`.
# The expectation of the values is `artist_scene_dump` (the A1 reader, `function.<plugin>.<param>` fields), independent of the engine's command handlers.
# Needs the plugin catalog (ARTIST_PLUGIN_CATALOG) generated with the GUI rules (docs/ARTIST_PLUGIN_EDITORS.md).

# the GENERATE_EDIT of `plugin` that edits the function on container `loc`
proc fn_editor {loc plugin} {
    foreach g [itcl::find objects -class GENERATE_EDIT] {
        if {![catch {set o [$g info variable ::GENERATE_EDIT::object -value]}] && $o eq "$loc*FUNCTION*$plugin"} {return $g}
    }
    return ""
}

# {name label type} of the visible parameters, from PARAMETER GET (the list the generated editor was built from)
proc fn_params {plugin} {
    set out {}
    foreach item [engine "BUILT_IN*FUNCTION*$plugin*PARAMETER GET"] {
        lassign $item name label type
        lappend out [list $name $label $type]
    }
    return $out
}

# the label widget of a parameter inside the editor: the `nth` (from 0) label with this text, in the order the widgets were created
proc fn_label {root label {nth 0}} {
    set seen 0
    foreach w [all_descendants $root] {
        if {[winfo class $w] eq "Label" && ![catch {$w cget -text} t] && [string trim $t] eq [string trim $label]} {
            if {$seen == $nth} {return $w}
            incr seen
        }
    }
    return ""
}
# {name label type nth} of the visible parameters: nth = how many earlier parameters have the same label
proc fn_params_nth {plugin} {
    set out {}
    set count [dict create]
    foreach p [fn_params $plugin] {
        lassign $p name label type
        set key [string trim $label]
        set n [expr {[dict exists $count $key] ? [dict get $count $key] : 0}]
        dict set count $key [expr {$n + 1}]
        lappend out [list $name $label $type $n]
    }
    return $out
}
# {control frame} of the parameter `name`
proc fn_find {main plugin name} {
    foreach p [fn_params_nth $plugin] {
        lassign $p n label type nth
        if {$n eq $name} {return [fn_widget $main $n $label $type $nth]}
    }
    return {}
}

# {widget frame} of a parameter: the control that holds its value and the line frame GENERATE_EDIT packs / unpacks for the shown flag
proc fn_widget {root name label type {nth 0}} {
    switch $type {
        INT - FLOAT {
            set seen 0
            foreach w [all_descendants $root] {
                if {[winfo class $w] eq "Label" && ![catch {$w cget -text} t] && $t eq $label && [winfo class [winfo parent $w]] eq "TixExControl"} {
                    if {$seen == $nth} {set c [winfo parent $w]; return [list $c [winfo parent $c]]}
                    incr seen
                }
            }
            return {}
        }
        BOOL {set l [fn_label $root $label $nth]; if {$l eq ""} {return {}}; return [list [winfo parent $l].bool [winfo parent $l]]}
        STRING {set l [fn_label $root $label $nth]; if {$l eq ""} {return {}}; return [list [winfo parent $l].entry [winfo parent $l]]}
    }
    return {}
}

# the value a widget shows, as the file's text
proc fn_shown_value {type w} {
    switch $type {
        INT - FLOAT {return [$w get]}
        BOOL {return [expr {[$w cget -text] eq "on" ? 1 : 0}]}
        STRING {return [$w get]}
    }
    return ""
}

# whether the line of a parameter is on screen
proc fn_mapped {frame} {return [expr {[winfo exists $frame] && [winfo ismapped $frame]}]}

# DATA GET as {name -> {enabled shown}} for the visible parameters in order
proc fn_flags {loc plugin} {
    set names {}
    foreach p [fn_params $plugin] {lappend names [lindex $p 0]}
    set data [engine "$loc*FUNCTION*$plugin*DATA GET"]
    set out {}
    set i 0
    foreach el $data {
        set name [lindex $names $i]
        if {[llength $el] == 2} {dict set out $name [list 1 [lindex $el 1]]} else {dict set out $name [list [lindex $el end-1] [lindex $el end]]}
        incr i
    }
    return $out
}

# the plugin's editor is on screen: press the function's toggle in the container editor, find the generated editor of this container
proc fn_open {path plugin} {
    set loc [container_location $::scene_name $path]
    drv_check "container $path is in the scene" [expr {$loc ne ""}] $loc
    set hlist [select_container $path]
    set ok [open_property $hlist $path $loc "FUNCTION*$plugin"]
    drv_check "container $path has the function $plugin" $ok [engine "$loc*PROPERTIES GET"]
    set ge [fn_editor $loc $plugin]
    drv_check "a generated editor edits $loc*FUNCTION*$plugin" [expr {$ge ne ""}] $ge
    if {$ge eq ""} {return {}}
    set main [$ge info variable ::GENERATE_EDIT::main -value]
    drv_check "the generated editor of $plugin is on screen" [winfo ismapped $main] $main
    set labels {}
    foreach w [all_descendants $main] {
        if {[winfo class $w] in {Label TixExControl Checkbutton Entry}} {
            set t ""; catch {set t [$w cget -text]}
            lappend labels "[winfo class $w]:$t:[winfo ismapped $w]"
        }
    }
    drv_log "$plugin editor widgets: [llength [all_descendants $main]] descendants; [join [lrange $labels 0 40] { | }]"
    return [list $loc $ge $main]
}

# every widget value equals the file's value, and the parameter lines on screen are exactly the ones DATA GET says are shown; `want_shown` (optional dict name -> 0/1) is an
# expectation worked out by hand from the plugin's decompile
proc fn_check_values {title path plugin loc main {want_shown {}} {source file}} {
    set rows {}
    set bad_shown {}
    set bad_engine {}
    set flags [fn_flags $loc $plugin]
    foreach p [fn_params_nth $plugin] {
        lassign $p name label type nth
        set w [fn_widget $main $name $label $type $nth]
        if {$w eq {}} continue
        lassign $w control frame
        if {![winfo exists $control]} {lappend rows [list $label "<no control>" $path function.$plugin.$name]; continue}
        if {$source eq "engine"} {
            set got [fn_shown_value $type $control]
            set eng [engine "$loc*FUNCTION*$plugin*$name GET"]
            if {![same $got $eng]} {lappend bad_engine "$label widget <$got> engine <$eng>"}
        } else {
            lappend rows [list $label [fn_shown_value $type $control] $path function.$plugin.$name]
        }
        set shown [lindex [dict get $flags $name] 1]
        if {[fn_mapped $frame] != $shown} {lappend bad_shown "$name engine shown=$shown on screen=[fn_mapped $frame]"}
        if {[dict exists $want_shown $name] && [dict get $want_shown $name] != $shown} {lappend bad_shown "$name engine shown=$shown, decompile says [dict get $want_shown $name]"}
    }
    if {$source eq "engine"} {
        drv_check "$title ($plugin): the widgets show the engine's values" [expr {[llength $bad_engine] == 0}] [join $bad_engine {; }]
    } else {
        check_fields "$title ($plugin)" $rows
    }
    drv_check "$title: the parameter lines on screen are the ones the engine's DATA GET (the GUI status rules) shows" [expr {[llength $bad_shown] == 0}] [join $bad_shown {; }]
}

# DataText (DataText.evp PLUGIN_GUI_STATUS 10002840 + DataText::OnUpdateUI 100012D0): the parameter lines shown by the values, worked out from the decompile
proc fn_expect_DataText {path loc} {
    set v [dict create]
    foreach n {IsOther WhichOther UseConvTable TrimOptions RemoveUntil RemoveFrom ChooseEntry ChooseBytes} {
        dict set v $n [engine "$loc*FUNCTION*DataText*$n GET"]
    }
    set trim [dict get $v TrimOptions]
    set out [dict create]
    dict set out RemoteContainer [expr {[dict get $v IsOther] != 0 && [dict get $v WhichOther] == 3}]
    dict set out WhichOther [expr {[dict get $v IsOther] != 0}]
    dict set out ConvTableName [expr {[dict get $v UseConvTable] != 0}]
    dict set out Empty [expr {$trim && ([dict get $v RemoveUntil] || [dict get $v RemoveFrom] || [dict get $v ChooseEntry])}]
    dict set out RemoveUntil $trim
    dict set out Until [expr {$trim && [dict get $v RemoveUntil]}]
    dict set out RemoveFrom $trim
    dict set out From [expr {$trim && [dict get $v RemoveFrom]}]
    dict set out ChooseEntry $trim
    dict set out Delimiter [expr {$trim && [dict get $v ChooseEntry]}]
    dict set out Number [expr {$trim && [dict get $v ChooseEntry]}]
    dict set out ChooseBytes $trim
    dict set out Range [expr {$trim && [dict get $v ChooseBytes]}]
    return $out
}

# press a BOOL parameter's toggle
proc fn_press_bool {main plugin name label} {
    lassign [fn_find $main $plugin $name] control frame
    drv_check "the $label toggle is on screen" [fn_mapped $control] $control
    if {![fn_mapped $control]} {return 0}
    press $control
    settle
    return 1
}

# The DataText session: the saved values, then edits through the widgets whose effect on the other lines is the plugin's GUI status code, Undo / Redo, Save.
proc scenario_function_datatext {path} {
    set plugin DataText
    lassign [fn_open $path $plugin] loc ge main
    if {$loc eq ""} return
    fn_check_values "Function editor (saved values)" $path $plugin $loc $main [fn_expect_DataText $path $loc]
    drv_shot fn_datatext_open
    # TrimOptions on: the lines the OnUpdateUI code shows for it appear
    set engine_before [engine "$loc*FUNCTION*DataText*TrimOptions GET"]
    drv_check "TrimOptions is off in the file and in the engine" [expr {$engine_before == 0 && [want $path function.DataText.TrimOptions] == 0}] $engine_before
    fn_press_bool $main $plugin TrimOptions "Trim Options"
    drv_check "TrimOptions reached the document (TrimOptions SET 1)" [expr {[engine "$loc*FUNCTION*DataText*TrimOptions GET"] == 1}] [engine "$loc*FUNCTION*DataText*TrimOptions GET"]
    fn_check_values "Function editor after TrimOptions" $path $plugin $loc $main [fn_expect_DataText $path $loc] engine
    # RemoveUntil on: Until and Empty appear
    fn_press_bool $main $plugin RemoveUntil "    Remove Prefix Until (including)"
    drv_check "RemoveUntil reached the document" [expr {[engine "$loc*FUNCTION*DataText*RemoveUntil GET"] == 1}] [engine "$loc*FUNCTION*DataText*RemoveUntil GET"]
    fn_check_values "Function editor after RemoveUntil" $path $plugin $loc $main [fn_expect_DataText $path $loc] engine
    # ChooseEntry on: Delimiter and Number appear; Number 3 typed into its control
    fn_press_bool $main $plugin ChooseEntry "    Choose an Entry"
    fn_check_values "Function editor after ChooseEntry" $path $plugin $loc $main [fn_expect_DataText $path $loc] engine
    lassign [fn_find $main DataText Number] number nframe
    drv_check "the Number control is on screen after ChooseEntry" [fn_mapped $number] $number
    if {[fn_mapped $number]} {
        type_value $number 3
        settle
        drv_check "Number reached the document (Number SET 3)" [expr {[engine "$loc*FUNCTION*DataText*Number GET"] == 3}] [engine "$loc*FUNCTION*DataText*Number GET"]
    }
    drv_shot fn_datatext_edited
    set edited [list "$path|function.DataText.TrimOptions" "$path|function.DataText.RemoveUntil" "$path|function.DataText.ChooseEntry" "$path|function.DataText.Number"]
    check_saved "Function editor (DataText)" $edited
    # Undo x4 restores the values and the lines; Redo x4 brings the edits back
    for {set i 0} {$i < 4} {incr i} {ui_undo}
    drv_check "UI Undo restored TrimOptions, RemoveUntil, ChooseEntry and Number" [expr {[engine "$loc*FUNCTION*DataText*TrimOptions GET"] == 0 && [engine "$loc*FUNCTION*DataText*RemoveUntil GET"] == 0 && [engine "$loc*FUNCTION*DataText*ChooseEntry GET"] == 0 && [engine "$loc*FUNCTION*DataText*Number GET"] == [want $path function.DataText.Number]}] "[engine "$loc*FUNCTION*DataText*TrimOptions GET"]"
    fn_check_values "Function editor after Undo" $path $plugin $loc $main [fn_expect_DataText $path $loc]
    for {set i 0} {$i < 4} {incr i} {ui_redo}
    drv_check "UI Redo brought the edits back" [expr {[engine "$loc*FUNCTION*DataText*TrimOptions GET"] == 1 && [engine "$loc*FUNCTION*DataText*Number GET"] == 3}] [engine "$loc*FUNCTION*DataText*Number GET"]
    fn_check_values "Function editor after Redo" $path $plugin $loc $main [fn_expect_DataText $path $loc] engine
    # leave the document as the file had it for the sessions that follow (four Undo steps)
    for {set i 0} {$i < 4} {incr i} {ui_undo}
    drv_check "the DataText edits are undone again" [expr {[engine "$loc*FUNCTION*DataText*TrimOptions GET"] == 0 && [engine "$loc*FUNCTION*DataText*Number GET"] == [want $path function.DataText.Number]}] [engine "$loc*FUNCTION*DataText*Number GET"]
}

# A plugin without GUI rules (Maxsize): the saved values, one numeric edit, Undo / Redo, Save; then its push button: the INVOKE goes to the engine, which runs the
# reconstructed handler or answers an explicit gap (engine_button_handlers), and the editor stays alive.
proc scenario_function_generic {path plugin {edit_count 1}} {
    lassign [fn_open $path $plugin] loc ge main
    if {$loc eq ""} return
    fn_check_values "Function editor (saved values)" $path $plugin $loc $main
    drv_shot fn_${plugin}_open
    set edits {}
    set done {}
    foreach p [fn_params_nth $plugin] {
        lassign $p name label type nth
        if {$type ne "INT" && $type ne "FLOAT"} continue
        lassign [fn_widget $main $name $label $type $nth] control frame
        if {$control eq "" || ![fn_mapped $control]} continue
        set old [want $path function.$plugin.$name]
        set new [expr {$type eq "INT" ? int($old) + 1 : $old + 10}]
        type_value $control $new
        settle
        drv_check "$label edit reached the document ($name SET)" [expr {abs([engine "$loc*FUNCTION*$plugin*$name GET"] - $new) < 0.001}] [engine "$loc*FUNCTION*$plugin*$name GET"]
        lappend edits "$path|function.$plugin.$name"
        lappend done [list $name $old $new]
        if {[llength $done] >= $edit_count} break
    }
    drv_drv_check_nonempty $done
    fn_check_values "Function editor after the edits" $path $plugin $loc $main {} engine
    check_saved "Function editor ($plugin)" $edits
    for {set i 0} {$i < [llength $done]} {incr i} {ui_undo}
    foreach d $done {
        lassign $d name old new
        drv_check "UI Undo restored $name" [expr {abs([engine "$loc*FUNCTION*$plugin*$name GET"] - $old) < 0.001}] [engine "$loc*FUNCTION*$plugin*$name GET"]
    }
    for {set i 0} {$i < [llength $done]} {incr i} {ui_redo}
    foreach d $done {
        lassign $d name old new
        drv_check "UI Redo brought $name back" [expr {abs([engine "$loc*FUNCTION*$plugin*$name GET"] - $new) < 0.001}] [engine "$loc*FUNCTION*$plugin*$name GET"]
    }
    for {set i 0} {$i < [llength $done]} {incr i} {ui_undo}  ;# the document as the file had it, for the scenarios that follow
}

# A plugin whose GUI status rules could not be extracted (the catalog's GUISTOP): DATA GET is an explicit error with the reason, the editor opens and stays alive.
proc scenario_function_stop {path plugin} {
    set loc [container_location $::scene_name $path]
    set hlist [select_container $path]
    set ok [open_property $hlist $path $loc "FUNCTION*$plugin"]
    drv_check "container $path has the function $plugin" $ok [engine "$loc*PROPERTIES GET"]
    set answer [drv_ask "$loc*FUNCTION*$plugin*DATA GET"]
    drv_check "$plugin DATA GET is an explicit error that names the reason" [expr {[string match "*ERROR*" $answer] && [string match "*could not be extracted*" $answer]}] $answer
    set ge [fn_editor $loc $plugin]
    drv_check "the generated editor of $plugin exists and the UI went on" [expr {$ge ne "" && [winfo ismapped [$ge info variable ::GENERATE_EDIT::main -value]]}] $ge
}
proc drv_drv_check_nonempty {done} {drv_check "at least one numeric parameter is on screen to edit" [expr {[llength $done] > 0}] [llength $done]}

# The push buttons whose PLUGIN_EXEC_ACTION handler the engine reconstructs, read from the engine's own source (VIDELICET_DIR\src\scene_edit\function_ops.cpp,
# the document layer's Plugin INVOKE): every `pr.name == "<plugin>"` test with the `param == "<button>"` names on the same line, plus TFXPlusPlus, whose spline and reset
# buttons are decided at run time (src/tfx_plusplus.cpp; "*"). Not a copy kept here, so a newly reconstructed button changes the expectation by itself.
proc engine_button_handlers {} {
    set file ""
    if {[info exists ::env(VIDELICET_DIR)]} {set file [file join $::env(VIDELICET_DIR) src scene_edit function_ops.cpp]}
    if {$file eq "" || ![file readable $file]} {return -code error "the engine's function_ops.cpp is not readable (VIDELICET_DIR: [expr {[info exists ::env(VIDELICET_DIR)] ? $::env(VIDELICET_DIR) : {unset}}])"}
    set f [open $file r]; set text [read $f]; close $f
    set handlers {}
    foreach line [split $text \n] {
        if {![regexp {if \(button && pr\.name == "([^"]+)"(.*)\)} $line -> plugin rest]} continue
        set names [regexp -all -inline {param == "([^"]+)"} $rest]
        if {[llength $names] == 0} {lappend handlers [list $plugin *]; continue}
        foreach {- name} $names {lappend handlers [list $plugin $name]}
    }
    return $handlers
}
# push buttons of the editor: pressing one sends `<param> INVOKE` (generate_edit.itk button_pressed); the engine answers per Plugin::command 00607C60
proc scenario_function_button {path plugin} {
    lassign [fn_open $path $plugin] loc ge main
    if {$loc eq ""} return
    set pressed 0
    foreach p [fn_params $plugin] {
        lassign $p name label type
        if {$type ne "PUSHBUTTON"} continue
        set b ""
        foreach w [all_descendants $main] {
            if {[winfo class $w] eq "Button" && ![catch {$w cget -text} t] && [string trim $t] eq [string trim $label]} {set b $w; break}
        }
        drv_check "the $label push button is on screen" [expr {$b ne "" && [winfo ismapped $b]}] $b
        if {$b eq "" || ![winfo ismapped $b]} continue
        if {[catch {engine_button_handlers} handlers]} {drv_check "the engine's reconstructed push buttons are known" 0 $handlers; break}
        set answer [drv_ask "$loc*FUNCTION*$plugin*$name INVOKE"]
        drv_log "$name INVOKE answers: [string trim $answer]"
        if {[lsearch -exact $handlers [list $plugin $name]] >= 0 || [lsearch -exact $handlers [list $plugin *]] >= 0} {
            drv_check "INVOKE of the push button $name runs the engine's reconstructed handler (an empty answer)" [expr {[string trim $answer] eq ""}] $answer
        } else {
            drv_check "INVOKE of the push button $name is an explicit gap (PLUGIN_EXEC_ACTION handler not reconstructed in the document layer)" [string match "*PLUGIN_EXEC_ACTION*" $answer] $answer
        }
        press $b
        settle
        drv_check "the editor is still on screen after pressing $label" [winfo ismapped $main] $main
        incr pressed
        break
    }
    drv_check "a push button of $plugin was pressed" [expr {$pressed > 0}] $pressed
}

# A function added from the UI's list (nothing in the file to compare with): the editor shows the registration's defaults (PARAMETER GET: Plugin::initialize 00603560), an edit
# reaches the document, and the saved file differs from the original exactly in the new function's fields.
proc scenario_function_added {path plugin} {
    lassign [fn_open $path $plugin] loc ge main
    if {$loc eq ""} return
    set rows {}
    set want_default {}
    foreach item [engine "BUILT_IN*FUNCTION*$plugin*PARAMETER GET"] {
        lassign $item name label type def
        if {$type ni {INT FLOAT BOOL}} continue
        set w [fn_find $main $plugin $name]
        if {$w eq {}} continue
        set control [lindex $w 0]
        if {![winfo exists $control]} continue
        lappend rows [list $label [fn_shown_value $type $control] $path-- default.$name]
        dict set want_default "$path--|default.$name" $def
        set got [engine "$loc*FUNCTION*$plugin*$name GET"]
        if {![same $got $def]} {lappend ::fn_bad "$name engine <$got> registration <$def>"}
    }
    set bad {}
    foreach r $rows {
        lassign $r label got p f
        set def [dict get $want_default "$p|$f"]
        if {![same $got $def]} {lappend bad "$label widget <$got> default <$def>"}
    }
    drv_check "the added $plugin editor shows the registration's defaults ([llength $rows] values)" [expr {[llength $bad] == 0 && [llength $rows] > 0}] [join $bad {; }]
    set edited {}
    foreach item [engine "BUILT_IN*FUNCTION*$plugin*PARAMETER GET"] {
        lassign $item name label type def
        if {$type ne "INT" && $type ne "FLOAT"} continue
        lassign [fn_find $main $plugin $name] control frame
        if {$control eq "" || ![fn_mapped $control]} continue
        set new [expr {$type eq "INT" ? int($def) + 2 : $def + 7}]
        type_value $control $new
        settle
        drv_check "$label edit reached the document ($name SET)" [expr {abs([engine "$loc*FUNCTION*$plugin*$name GET"] - $new) < 0.001}] [engine "$loc*FUNCTION*$plugin*$name GET"]
        set edited [list $name $new]
        break
    }
    drv_check "a numeric parameter of the added $plugin was edited" [expr {$edited ne ""}] ""
    set ok [ui_save]
    drv_check "the UI's Save wrote the scene" $ok $::save_file
    if {!$ok} return
    set saved [dump_load $::save_file]
    set diff [dump_diff $::exp $saved]
    set bad {}
    foreach k $diff {if {![string match "$path|function.$plugin*" $k]} {lappend bad $k}}
    drv_log "added function: differences against the pool file: [dump_diff_text $::exp $saved]"
    drv_check "the saved file differs from the original only in the new function's fields" [expr {[llength $bad] == 0 && [lsearch -exact $diff "$path|function.$plugin"] >= 0}] "unexpected <$bad>"
    if {$edited ne ""} {
        lassign $edited name new
        drv_check "the saved file holds the edited value of $name" [expr {[dict exists $saved "$path|function.$plugin.$name"] && abs([dict get $saved "$path|function.$plugin.$name"] - $new) < 0.001}] [expr {[dict exists $saved "$path|function.$plugin.$name"] ? [dict get $saved "$path|function.$plugin.$name"] : "<none>"}]
    }
}

# FUNCTION SET from the UI's plugin list: the Function pool (Container list), the plugin's folder, a real drag of its icon onto the container editor's property list.
proc scenario_function_add {path plugin} {
    set loc [container_location $::scene_name $path]
    drv_check "container $path is in the scene" [expr {$loc ne ""}] $loc
    set hlist [select_container $path]
    press_mode Function
    set pool [drv_obj POOL_EDITOR]
    set misc [drv_var $pool POOL_EDITOR misc_pool]
    set ce [drv_obj CONTAINER_EDITOR]
    set prop "[drv_var $ce CONTAINER_EDITOR main].prop"
    set before [engine "$loc*PROPERTIES GET"]
    drv_check "$plugin is not on the container yet" [expr {[lsearch -exact $before "FUNCTION*$plugin"] < 0}] $before
    press $misc.switch.container
    settle
    set groups [engine "FUNCTION GET_BUILT_IN_GROUPS PLUGINTYPE_CONTAINER"]
    set folder ""
    set siblings {}
    foreach g $groups {
        if {[lindex $g 0] eq "BUILT_IN*FUNCTION*$plugin"} {set folder [lindex $g 1]}
    }
    if {$folder eq ""} {set folder Default}
    foreach g $groups {
        set f [lindex $g 1]; if {$f eq ""} {set f Default}
        if {$f eq $folder} {lappend siblings [lindex $g 0]}
    }
    set siblings [lsort $siblings]
    set want_index [lsearch -exact $siblings "BUILT_IN*FUNCTION*$plugin"]
    drv_check "the plugin list has $plugin in the folder $folder" [expr {$want_index >= 0}] $siblings
    set fl [drv_var $pool POOL_EDITOR folder_list_widget]
    drv_check "the Container list has the registration's folder $folder" [expr {[lsearch -exact [$fl info children] $folder] >= 0}] [$fl info children]
    click_row $fl $folder
    set tl [drv_var $pool POOL_EDITOR entry_list]
    set px ""; set py ""
    for {set y 4} {$y < [winfo height $tl]} {incr y 8} {
        for {set x 4} {$x < [winfo width $tl]} {incr x 8} {
            if {[$tl nearest $x $y] == $want_index} {set px $x; set py $y; break}
        }
        if {$px ne ""} break
    }
    drv_check "the list shows the icon number $want_index of the folder" [expr {$px ne ""}] "$px $py"
    if {$px eq ""} return
    drv_drag $tl $px $py $prop 30 30
    settle
    set props [engine "$loc*PROPERTIES GET"]
    drv_check "the drop created the container's function (FUNCTION SET BUILT_IN*FUNCTION*$plugin)" [expr {[lsearch -exact $props "FUNCTION*$plugin"] >= 0}] $props
    drv_check "FUNCTION GET lists the plugin" [expr {[lsearch -exact [engine "$loc*FUNCTION GET"] "FUNCTION*$plugin"] >= 0}] [engine "$loc*FUNCTION GET"]
    return $loc
}
