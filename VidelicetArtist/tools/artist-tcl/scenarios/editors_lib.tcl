# Library of the A4a editor scenarios (sourced by the scenario files after the scene editor opened and editors_common.tcl was sourced).
#
# Expectation: `artist_scene_dump` (tests/recon/artist_scene_dump.cpp) reads the scene file with the A1 parser, independent of the engine's command handlers, and prints one value
# per editor field and container path. A scenario checks the values the widgets show against it, edits through the widgets (real `event generate` events), reads the document
# back through the UI's own command channel, uses the UI's Undo / Redo buttons, saves with the UI's Save button into the scratch save root and compares the saved file (dump)
# against the original: exactly the fields the scenario edited must differ.
#
# environment (set by run_proof.ps1): ARTIST_SCENE_NAME, ARTIST_SCENE_FILE, ARTIST_SAVE_ROOT, ARTIST_DUMP_EXE (artist_scene_dump.exe)

set ::scene_name $env(ARTIST_SCENE_NAME)
set ::scene_file $env(ARTIST_SCENE_FILE)
set ::save_file [file join $env(ARTIST_SAVE_ROOT) scene "$::scene_name.peak"]
set ::dump_exe $env(ARTIST_DUMP_EXE)

proc dump_load {file} {
    set d {}
    foreach line [split [string trim [exec $::dump_exe $file]] "\n"] {
        set f [split [string trimright $line "\r"] "\t"]
        dict set d "[lindex $f 0]|[lindex $f 1]" [lindex $f 2]
    }
    return $d
}
set ::exp [dump_load $::scene_file]
drv_log "expectation: [dict size $::exp] values from $::scene_file"

# the expected value of a field of a container (empty string when the file has none)
proc want {path field} {
    if {[dict exists $::exp "$path|$field"]} {return [dict get $::exp "$path|$field"]}
    return "<none>"
}

proc is_number {s} {return [string is double -strict [string trim $s]]}

# compare a widget value with a file value: numbers numerically (tolerance 0.001 of the displayed 4 decimals), words exactly
proc same {got want} {
    set got [string trim $got " %"]; set want [string trim $want " %"]
    if {[is_number $got] && [is_number $want]} {return [expr {abs($got - $want) < 0.0015}]}
    return [expr {$got eq $want}]
}

# check a list of {label widget_value path field} against the file
proc check_fields {title rows} {
    set bad {}
    foreach row $rows {
        lassign $row label got path field
        set w [want $path $field]
        if {![same $got $w]} {lappend bad "$label widget <$got> file <$w>"}
    }
    drv_check "$title: [llength $rows] widget values equal the file's" [expr {[llength $bad] == 0}] [join $bad "; "]
}

# the live editor object of a class (the first one) and a check that its main frame is mapped, i.e. that the property icon we pressed opened this editor
proc editor_shown {class title} {
    set obj [drv_obj $class]
    set mapped 0
    if {$obj ne ""} {set mapped [winfo ismapped [drv_var $obj $class main]]}
    drv_check "$title editor is on screen" $mapped "$obj"
    return $obj
}

# select a container by its tree path and open its property editor with the icon of the tree row
proc open_editor {path prop class title} {
    set loc [container_location $::scene_name $path]
    drv_check "container $path is in the scene" [expr {$loc ne ""}] $loc
    set hlist [select_container $path]
    set ok [open_property $hlist $path $loc $prop]
    drv_check "container $path has the property $prop" $ok [drv_ask "$loc*PROPERTIES GET"]
    return [list $loc [editor_shown $class $title]]
}

# every descendant widget of `root`
proc all_descendants {root} {
    set out {}
    foreach c [winfo children $root] {
        lappend out $c
        lappend out {*}[all_descendants $c]
    }
    return $out
}
# the radio button (or check button) below `root` whose variable name contains `var` and whose value is `value`
proc find_radio {root var value} {
    foreach w [all_descendants $root] {
        if {[winfo class $w] ne "Radiobutton"} continue
        if {[catch {set v [$w cget -variable]; set val [$w cget -value]}]} continue
        if {[string first $var $v] >= 0 && $val eq $value} {return $w}
    }
    return ""
}
# the check button below `root` with the text `text`, and the value of a check / radio button's variable
proc find_check {root text} {
    foreach w [all_descendants $root] {
        if {[winfo class $w] ne "Checkbutton"} continue
        if {![catch {$w cget -text} t] && $t eq $text} {return $w}
    }
    return ""
}
proc button_var {w} {return [uplevel #0 [list set [$w cget -variable]]]}
# press a button / toggle widget
proc press {w} {click_widget $w; drv_wait 250}

# wait for the undo bracket (REMEMBER_END comes one second after the last change) and the editors' refresh
proc settle {} {drv_wait 1700}

# the engine's answer to a command, through the UI's channel
proc engine {cmd} {return [string trim [drv_ask $cmd]]}

# the UI's Undo / Redo / Save buttons of the scene editor
proc scene_button {name} {
    return [drv_var $::objects(SCENE_EDIT) SCENE_EDIT $name]
}
proc ui_undo {} {click_widget [scene_button undo_button]; drv_wait 1500}
proc ui_redo {} {click_widget [scene_button redo_button]; drv_wait 1500}
proc ui_save {} {
    file delete -force $::save_file
    click_widget "[drv_var $::objects(SCENE_EDIT) SCENE_EDIT buttons].save"
    set ok [drv_until "\[file exists {$::save_file}\]" 15000]
    drv_wait 500
    return $ok
}

# the fields that differ between two dumps: a sorted list of "path|field"
proc dump_diff {a b} {
    set out {}
    foreach k [lsort -unique [concat [dict keys $a] [dict keys $b]]] {
        set va [expr {[dict exists $a $k] ? [dict get $a $k] : "<none>"}]
        set vb [expr {[dict exists $b $k] ? [dict get $b $k] : "<none>"}]
        if {$va ne $vb} {lappend out $k}
    }
    return $out
}
proc dump_diff_text {a b} {
    set out {}
    foreach k [dump_diff $a $b] {
        lappend out "$k: [expr {[dict exists $a $k] ? [dict get $a $k] : {<none>}}] -> [expr {[dict exists $b $k] ? [dict get $b $k] : {<none>}}]"
    }
    return $out
}

# Save with the UI, reload with the A1 parser, and require that exactly `expected` (list of "path|field") differs from the file the scene was opened from
proc check_saved {title expected {derived {}}} {
    set ok [ui_save]
    drv_check "$title: the UI's Save wrote the scene" $ok $::save_file
    if {!$ok} {return}
    set saved [dump_load $::save_file]
    set diff [dump_diff $::exp $saved]
    drv_log "$title: differences against the pool file: [dump_diff_text $::exp $saved]"
    # `derived` lists fields the engine recomputes from an edit (Material::update_color, ...): they may differ, but only the expected ones and those may
    set missing {}; set extra {}
    foreach k $expected {if {[lsearch -exact $diff $k] < 0} {lappend missing $k}}
    foreach k $diff {if {[lsearch -exact $expected $k] < 0 && [lsearch -exact $derived $k] < 0} {lappend extra $k}}
    drv_check "$title: the saved file differs from the original exactly in the edited fields" [expr {[llength $missing] == 0 && [llength $extra] == 0}] "missing <$missing> unexpected <$extra>; differing [lsort $diff]"
    return $saved
}
