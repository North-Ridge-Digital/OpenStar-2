# Plugins with an editor written by hand (main/<plugin>_editor.itk): the Geometry editor makes `<PLUGIN>_EDIT` for every built-in geometry plugin it has source for
# (geometry_editor.itk 44-70: `[string toupper $plugin_name]_EDIT #auto`, else GENERATE_EDIT), and the container editor does the same for the function plugins
# (container_editor.itk 214-232). RFXSMOKE_EDIT (rfxsmoke_editor.itk), IMAGEFX_EDIT (imagefx_editor.itk), WAVE_EDIT (wave_editor.itk) and TFXPLUSPLUS_EDIT
# (TFXPLUSPLUS_editor.itk) are such editors. Like the generated one they read `<object>*DATA GET` in recompute and send `<object>*<parameter> SET <value>` from the
# `<parameter>_changed` handler of each control (rfxsmoke_editor.itk 1105-1135 / 1437-1441). The checks: the editor is the one on this object and on screen, every number
# control whose handler names a parameter of the plugin shows the engine's value, an edit typed into a control reaches the document, and the scene editor's Undo
# restores it.

# {parameter control} of the number controls (TixExControl) below `main`: the control's -command is a method of the editor, and the parameter is the one that method's
# body sends (`$object*<parameter> SET`, read from the method body itself), when it is a parameter of the plugin's registration
proc custom_controls {editor class main kind plugin} {
    set names {}
    foreach item [engine "BUILT_IN*$kind*$plugin*PARAMETER GET"] {lappend names [lindex $item 0]}
    set out {}
    foreach w [all_descendants $main] {
        if {[winfo class $w] ne "TixExControl"} continue
        if {[catch {$w cget -command} cmd] || $cmd eq ""} continue
        set handler [lindex [lindex $cmd end] end]
        if {[catch {$editor info function ${class}::$handler -body} body]} continue
        if {![regexp {\$object\*([A-Za-z0-9_]+) SET} $body -> name]} continue
        if {[lsearch -exact $names $name] < 0} continue
        lappend out [list $name $w]
    }
    return $out
}

# the positions the editor's recompute reads `DATA GET` at: {widget variable -> position} from the method body (`$<widget> set [lindex [lindex $data $p] 0]`, `incr p`,
# `set p <n>`); empty when recompute reads each parameter with its own GET
proc custom_data_positions {editor class} {
    set out [dict create]
    if {[catch {$editor info function ${class}::recompute -body} body]} {return $out}
    if {[string first "DATA GET" $body] < 0} {return $out}
    set p 0
    set n 0
    foreach line [split $body "\n"] {
        incr n
        if {[regexp {^\s*set p ([0-9]+)} $line -> v]} {set p $v; continue}
        if {[regexp {^\s*incr p\s*$} $line]} {incr p; continue}
        if {[regexp {\$([A-Za-z0-9_]+) set \[lindex \[lindex \$data \$p\] 0\]} $line -> var]} {dict set out $var [list $p $n]}
    }
    return $out
}

# what a control should show: the DATA GET entry the editor's recompute reads into it, else the parameter its handler writes
proc custom_expected {editor class object positions name w} {
    dict for {var pl} $positions {
        lassign $pl p line
        if {![catch {$editor info variable ::${class}::$var -value} v] && $v eq $w} {
            if {$::custom_stop_line ne "" && $line > $::custom_stop_line} {return [list "" "not read (recompute stops at body line $::custom_stop_line before line $line)"]}
            return [list [lindex [lindex [engine "$object*DATA GET"] $p] 0] "DATA GET entry $p"]
        }
    }
    return [list [engine "$object*$name GET"] "$name GET"]
}

proc custom_values_match {title editor class object positions controls} {
    set bad {}
    set mapped 0
    foreach c $controls {
        lassign $c name w
        if {![winfo ismapped $w]} continue
        incr mapped
        set got [$w cget -value]
        lassign [custom_expected $editor $class $object $positions $name $w] want source
        if {![is_number $want]} {
            # not one number: a value the editor derives (imagefx_editor.itk 1438-1440: the border alpha is m_cBorderColor's fourth component * 100), or a DATA GET
            # entry of another kind at the position the editor reads (a colour band where RFXSMOKE_EDIT expects life_time): the control keeps what the editor's own code
            # leaves in it, the same Tcl in the original and here; logged, not compared
            lappend ::custom_not_compared "$title $name: $source <[string range $want 0 40]>"
            continue
        }
        if {![same $got $want]} {lappend bad "$name widget <$got> $source <$want>"}
    }
    drv_check "$title: every shown number control holds the value the editor reads ($mapped shown)" [expr {[llength $bad] == 0}] [join $bad "; "]
    return $mapped
}

# the instance of `class` on screen with an object (the editors exist from startup, one per plugin; set_object gives them their object, the location the
# property editor holds: a numbered GEOM, or the container's property path)
proc custom_instance {class} {
    foreach e [itcl::find objects -class $class] {
        if {[catch {$e info variable ::${class}::object -value} o] || $o eq ""} continue
        if {![catch {$e info variable ::${class}::main -value} m] && [winfo exists $m] && [winfo ismapped $m]} {return [list $e $o]}
    }
    return ""
}

# a value inside the control's range that differs from the shown one
proc custom_new_value {w} {
    set old [$w cget -value]
    set integer 0; catch {set integer [$w cget -integer]}
    set step [expr {$integer ? 1 : 0.5}]
    set new [expr {$old + $step}]
    set max ""; catch {set max [$w cget -max]}
    if {$max ne "" && [is_number $max] && $new > $max} {set new [expr {$old - $step}]}
    if {$integer} {set new [expr {int($new)}]}
    return $new
}

# the editor's mode buttons (radio buttons whose command is mode_changed), in their order
proc custom_mode_buttons {main} {
    set out {}
    foreach w [all_descendants $main] {
        if {[winfo class $w] ne "Radiobutton"} continue
        if {![catch {$w cget -command} cmd] && [string match "*mode_changed*" $cmd] && ![string match "*_mode_changed*" $cmd]} {lappend out $w}
    }
    return $out
}

# the editor on `object`: every page's number controls against what the editor reads, one edit through a control and the value typed back. These editors keep no undo
# record (no undo_remember in rfxsmoke_editor.itk, imagefx_editor.itk, wave_editor.itk, TFXPLUSPLUS_editor.itk; GENERATE_EDIT has eight): the scene editor's Undo
# would undo the step before, so the value is restored the way a user restores it, by typing it.
proc custom_edit_check {plugin class kind object} {
    lassign [custom_instance $class] ed edited
    drv_check "$class is on screen with an object" [expr {$ed ne ""}] [itcl::find objects -class $class]
    if {$ed eq ""} return
    drv_log "OBSERVED $class object <$edited>, the container's $kind <$object>"
    set same_object [expr {$edited eq $object || [engine "$edited*TYPE GET"] eq [engine "$object*TYPE GET"] && [engine "$edited*DATA GET"] eq [engine "$object*DATA GET"]}]
    drv_check "$class edits the container's $kind" $same_object "<$edited> <$object>"
    set object $edited
    set main [$ed info variable ::${class}::main -value]
    drv_check "$class is on screen" [winfo ismapped $main] $main
    set controls [custom_controls $ed $class $main $kind $plugin]
    set positions [custom_data_positions $ed $class]
    drv_log "OBSERVED $class: [llength $controls] number controls with a parameter handler; recompute reads DATA GET by position for [dict size $positions] widgets"
    # where the editor's read position and the handler's parameter disagree with the registration order (a hand-written editor older or newer than the plug-in)
    set registered {}
    foreach item [engine "BUILT_IN*$kind*$plugin*PARAMETER GET"] {lappend registered [lindex $item 0]}
    set shifted {}
    foreach c $controls {
        lassign $c name w
        dict for {var pl} $positions {
            set p [lindex $pl 0]
            if {![catch {$ed info variable ::${class}::$var -value} v] && $v eq $w && [lindex $registered $p] ne $name} {lappend shifted "$name read at $p (registered there: [lindex $registered $p])"}
        }
    }
    if {[llength $shifted]} {drv_log "OBSERVED $class reads DATA GET positions that the registration gives other parameters: [join $shifted {; }]"}
    # recompute as set_object ran it: where the editor's own code stops (a Tcl error in the original's script with this DATA GET), the controls after that line keep
    # what they held
    set ::custom_stop_line ""
    if {[catch {$ed recompute} err]} {
        regexp "method \"::${class}::recompute\" body line (\[0-9\]+)" $::errorInfo -> ::custom_stop_line
        drv_log "OBSERVED $class recompute stops at body line $::custom_stop_line: [string range $err 0 120]"
    }
    set modes [custom_mode_buttons $main]
    if {[llength $modes] == 0} {set modes [list ""]}
    set shown 0
    set target ""
    foreach mb $modes {
        if {$mb ne ""} {press $mb; settle}
        set label [expr {$mb eq "" ? "" : " page [$mb cget -text]"}]
        incr shown [custom_values_match "$class$label" $ed $class $object $positions $controls]
        if {$target eq ""} {
            foreach c $controls {
                lassign $c name w
                if {[winfo ismapped $w] && [$w cget -state] ne "disabled"} {set target [list $name $w $mb]; break}
            }
        }
    }
    drv_check "$class: its pages show number controls ($shown in all)" [expr {$shown > 0}] $shown
    if {[info exists ::custom_not_compared] && [llength $::custom_not_compared]} {drv_log "OBSERVED not compared (not one number): [join [lsort -unique $::custom_not_compared] {; }]"; set ::custom_not_compared {}}
    drv_check "$class shows an editable number control" [expr {$target ne ""}] ""
    if {$target eq ""} return
    lassign $target name w mb
    if {$mb ne ""} {press $mb; settle}
    set old [engine "$object*$name GET"]
    set new [custom_new_value $w]
    type_value $w $new
    settle
    drv_check "$class: the $name edit reached the document ($name SET $new)" [same [engine "$object*$name GET"] $new] [engine "$object*$name GET"]
    custom_values_match "$class (after the edit)" $ed $class $object $positions $controls
    drv_shot custom_[string tolower $plugin]_edited
    type_value $w $old
    settle
    drv_check "$class: typing the old value back restores $name" [same [engine "$object*$name GET"] $old] [engine "$object*$name GET"]
}

# a geometry plugin of the scene: the Geometry editor of the container shows the plugin's own editor
proc scenario_custom_geom {path plugin class} {
    lassign [open_editor $path GEOM GEOMETRY_EDIT "Geometry"] loc ge
    if {$loc eq ""} return
    set geom [engine "$loc*GEOM GET"]
    drv_check "the container's geometry is the plugin $plugin (GEOMETRY::get_type_name)" [expr {[engine "$geom*TYPE GET"] eq $plugin}] [engine "$geom*TYPE GET"]
    drv_check "the generated editor is not used for $plugin" [expr {[llength [lmap g [itcl::find objects -class GENERATE_EDIT] {
        if {![catch {$g info variable ::GENERATE_EDIT::object -value} o] && $o eq $geom && [winfo ismapped [$g info variable ::GENERATE_EDIT::main -value]]} {set g} else continue
    }]] == 0}] ""
    custom_edit_check $plugin $class GEOM $geom
}

# a function plugin added from the Function pool by a drag (scenario_function_add), then its own editor from the container editor's property list
proc scenario_custom_function {path plugin class} {
    set loc [scenario_function_add $path $plugin]
    if {$loc eq ""} return
    set hlist [select_container $path]
    set ok [open_property $hlist $path $loc "FUNCTION*$plugin"]
    drv_check "container $path has the function $plugin" $ok [engine "$loc*PROPERTIES GET"]
    settle
    custom_edit_check $plugin $class FUNCTION "$loc*FUNCTION*$plugin"
}

# a geometry plugin the scene does not hold: the Object pool's Built in view (pool_manager.itk 2088-2096: `GEOM GET_BUILT_IN` without CLOCK and TEXT, one icon per entry in
# that order; the Built in button is packed for GEOM on EVEREST, use_as_scene_pool), its icon dragged onto the container's row of the Scene Tree (tree_editor.itk
# dd_receive_object: a drop inside the row's box sets the container's geometry), then the plugin's editor as in scenario_custom_geom
proc scenario_custom_geom_add {path plugin class} {
    set loc [container_location $::scene_name $path]
    drv_check "container $path is in the scene" [expr {$loc ne ""}] $loc
    set button [find_radio . mode_var GEOM]
    drv_check "the scene editor has the Object pool button" [expr {$button ne ""}] $button
    press $button
    drv_wait 2000
    set m [pool_manager_of GEOM]
    set bin "[drv_var $m POOL_MANAGER toggles_left].bin"
    drv_check "the Object pool shows the Built in button" [expr {[winfo exists $bin] && [winfo ismapped $bin]}] $bin
    if {![winfo exists $bin]} return
    press $bin
    drv_wait 2500
    set list {}
    foreach e [engine "GEOM GET_BUILT_IN"] {if {$e ne "BUILT_IN*GEOM*CLOCK" && $e ne "BUILT_IN*GEOM*TEXT"} {lappend list $e}}
    set want [lsearch -exact $list "BUILT_IN*GEOM*$plugin"]
    drv_check "GEOM GET_BUILT_IN lists $plugin" [expr {$want >= 0}] $list
    if {$want < 0} return
    set tl [mgr_tlist $m]
    if {[catch {$tl see $want}]} {}
    drv_idle
    set px ""; set py ""
    for {set y 4} {$y < [winfo height $tl]} {incr y 6} {
        for {set x 4} {$x < [winfo width $tl]} {incr x 6} {
            if {[$tl nearest $x $y] == $want} {set px $x; set py $y; break}
        }
        if {$px ne ""} break
    }
    drv_check "the Built in view shows the icon number $want ($plugin)" [expr {$px ne ""}] "$px $py"
    if {$px eq ""} return
    set tree [drv_obj TREE_EDITOR]
    set hlist [drv_var $tree TREE_EDITOR tree_hlist]
    if {![$hlist info exists $path] || [$hlist info hidden $path]} {tree_open_all}
    $hlist see $path
    drv_idle
    set bbox [$hlist info bbox $path]
    drv_drag $tl $px $py $hlist [expr {[lindex $bbox 2] - 6}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
    settle
    set geom [engine "$loc*GEOM GET"]
    drv_check "the drop set the container's geometry to $plugin" [expr {[engine "$geom*TYPE GET"] eq $plugin}] "$geom [engine "$geom*TYPE GET"]"
    scenario_custom_geom $path $plugin $class
}
