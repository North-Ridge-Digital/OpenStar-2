# Mask source / mask target editors (main/cache_source_editor.itk, cache_target_editor.itk: CACHE_SOURCE_EDITOR, CACHE_TARGET_EDITOR): eight layer buttons, enabled up to
# `SCENE*NUMBER_OF_MASK_BITS GET` (SCENE::command 006411B0: 6 with shadows on, else 8), showing `<object>*LAYER GET` (CACHE_SOURCE::command 0053F340 / CACHE_TARGET 0053F960).
# Edits: one layer button on, one off; the document, undo / redo and the saved file follow.
proc mask_buttons {main} {
    set out {}
    foreach w [all_descendants $main] {
        if {[winfo class $w] eq "Checkbutton"} {lappend out [list [$w cget -text] $w]}
    }
    return [lsort -integer -index 0 $out]
}
proc mask_layer_value {main} {
    set v 0
    foreach b [mask_buttons $main] {
        lassign $b n w
        if {[uplevel #0 [list set [$w cget -variable]]] == 1} {set v [expr {$v | (1 << ($n - 1))}]}
    }
    return $v
}

proc scenario_mask {path prop class field} {
    lassign [open_editor $path $prop $class $prop] loc ed
    set main [drv_var $ed $class main]
    set bits [engine "SCENE*$::scene_name*NUMBER_OF_MASK_BITS GET"]
    drv_check "$prop: NUMBER_OF_MASK_BITS answers 6 or 8 (enable_shadows)" [expr {$bits == 6 || $bits == 8}] $bits
    set buttons [mask_buttons $main]
    drv_check "$prop: eight layer buttons" [expr {[llength $buttons] == 8}] [llength $buttons]
    set enabled {}
    foreach b $buttons {lassign $b n w; if {[$w cget -state] eq "normal"} {lappend enabled $n}}
    drv_check "$prop: the buttons 1..$bits are enabled, the others disabled" [expr {$enabled eq [lrange {1 2 3 4 5 6 7 8} 0 [expr {$bits - 1}]]}] $enabled
    check_fields "$prop editor" [list [list "layer mask" [mask_layer_value $main] $path $field]]
    set before [want $path $field]

    # toggle layer 1 (the file's value decides whether it turns on or off), then layer 2
    foreach n {1 2} {
        set w [lindex [lindex $buttons [expr {$n - 1}]] 1]
        press $w
        settle
    }
    set after [expr {$before ^ 3}]
    set answer [engine "$loc*$prop*LAYER GET"]
    set doc 0
    foreach n $answer {set doc [expr {$doc | (1 << ($n - 1))}]}
    drv_check "$prop: the layer buttons reached the document (LAYER GET)" [expr {$doc == $after}] "answer <$answer> -> $doc, expected $after"
    drv_shot ${prop}_edited
    check_saved "$prop editor" [list "$path|$field"]
    ui_undo; ui_undo
    set answer [engine "$loc*$prop*LAYER GET"]
    set doc 0
    foreach n $answer {set doc [expr {$doc | (1 << ($n - 1))}]}
    drv_check "$prop: UI Undo (twice) restored the layers" [expr {$doc == $before}] "$doc / $before"
    ui_redo; ui_redo
    set answer [engine "$loc*$prop*LAYER GET"]
    set doc 0
    foreach n $answer {set doc [expr {$doc | (1 << ($n - 1))}]}
    drv_check "$prop: UI Redo (twice) brought them back" [expr {$doc == $after}] "$doc / $after"
    ui_undo; ui_undo
}
