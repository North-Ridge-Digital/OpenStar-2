# Container editor (main/container_editor.itk, CONTAINER_EDITOR) and the Scene Tree's container commands, on the container at tree path `path` (which holds `prop`, a property
# with an active switch, e.g. KEY): rename in the tree (double click on the name, typed name, Return: NAME SET with an undo step), the editor's `visible` and `locked` toggles
# (ACTIVE SET, LOCK SET), the property's switch (<PROP>*ACTIVE SET), and the Transformation editor's Size / Stat labels of a leaf container without geometry (BOUNDING_BOX GET and
# STATISTICS GET, CONTAINER::command 0057B9D0: "0 0 0 0 0 0 0 0 0" and "<containers> 0 0" when nothing in the subtree has an active geometry).
proc container_count_below {path} {
    set n 0
    foreach k [dict keys $::exp] {
        lassign [split $k |] p f
        if {$f eq "container.name" && ($p eq $path || [string first "$path/" $p] == 0)} {incr n}
    }
    return $n
}
proc container_has_active_geometry {path} {
    foreach k [dict keys $::exp] {
        lassign [split $k |] p f
        if {$f eq "geometry.active" && ($p eq $path || [string first "$path/" $p] == 0) && [dict get $::exp $k] == 1} {return 1}
    }
    return 0
}

proc scenario_container {path prop leaf} {
    set loc [container_location $::scene_name $path]
    set hlist [select_container $path]
    set tree [drv_obj TREE_EDITOR]
    set ce [drv_obj CONTAINER_EDITOR]
    set cm [drv_var $ce CONTAINER_EDITOR main]
    drv_check "Scene Tree shows the container's name" [expr {[$hlist item cget $path 0 -text] eq [want $path container.name]}] [$hlist item cget $path 0 -text]
    drv_check "container editor shows visible / locked of the file" [expr {$::CONTAINER_EDITOR::switch_var($ce:CONTAINER) eq [want $path container.active] && $::CONTAINER_EDITOR::switch_var($ce:LOCK) eq [want $path container.locked]}] "[array get ::CONTAINER_EDITOR::switch_var]"

    # rename in the tree: double click on the name, type, Return (TREE_EDITOR::edit_container_name / store_name: NAME SET after undo_remember)
    set bbox [$hlist info bbox $path]
    drv_click $hlist [expr {[lindex $bbox 2] - 6}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}] 1 1
    drv_wait 500
    set ne [drv_var $tree TREE_EDITOR name_entry]
    drv_check "double click on the name opens the name entry" [winfo ismapped $ne] "text <[$ne get]>"
    $ne delete 0 end
    $ne insert 0 "Renamed_Container"
    focus -force $ne
    event generate $ne <Return>
    settle
    drv_check "rename reached the document (NAME GET)" [expr {[engine "$loc*NAME GET"] eq "Renamed_Container"}] [engine "$loc*NAME GET"]
    drv_check "Scene Tree shows the new name" [expr {[$hlist item cget $path 0 -text] eq "Renamed_Container"}] [$hlist item cget $path 0 -text]
    drv_shot container_renamed

    # visible / locked toggles of the container editor, and the switch of its property
    set before_active [want $path container.active]
    press $cm.visible
    drv_check "visible toggle reached the document" [expr {[engine "$loc*ACTIVE GET"] eq (1 - $before_active)}] [engine "$loc*ACTIVE GET"]
    press $cm.lock
    drv_check "locked toggle reached the document" [expr {[engine "$loc*LOCK GET"] eq (1 - [want $path container.locked])}] [engine "$loc*LOCK GET"]
    set before_prop [want $path [string tolower $prop].active]
    press $cm.prop.f$prop.switch
    drv_check "$prop switch reached the document" [expr {[engine "$loc*$prop*ACTIVE GET"] eq (1 - $before_prop)}] [engine "$loc*$prop*ACTIVE GET"]
    settle
    check_saved "Container editor" [list "$path|container.name" "$path|container.active" "$path|container.locked" "$path|[string tolower $prop].active"]
    # the toggles have no undo step in the original UI (CONTAINER_EDITOR::switch_changed writes without undo_remember); put them back by hand, then undo the rename
    press $cm.visible; press $cm.lock; press $cm.prop.f$prop.switch
    drv_check "toggles put back (active)" [expr {[engine "$loc*ACTIVE GET"] eq $before_active}] [engine "$loc*ACTIVE GET"]
    ui_undo
    drv_check "UI Undo restored the name" [expr {[engine "$loc*NAME GET"] eq [want $path container.name]}] [engine "$loc*NAME GET"]
    drv_check "Scene Tree shows the restored name" [expr {[$hlist item cget $path 0 -text] eq [want $path container.name]}] [$hlist item cget $path 0 -text]
    ui_redo
    drv_check "UI Redo brought the name back" [expr {[engine "$loc*NAME GET"] eq "Renamed_Container"}] [engine "$loc*NAME GET"]
    ui_undo

    # Size / Stat labels of the Transformation editor
    set leaf_loc [container_location $::scene_name $leaf]
    set hl [select_container $leaf]
    open_property $hl $leaf $leaf_loc TRANSFORMATION
    set te [drv_obj TRANSFORMATION_EDITOR]
    drv_wait 800
    set stat [[drv_var $te TRANSFORMATION_EDITOR object_stat] cget -text]
    set sx [string trim [[drv_var $te TRANSFORMATION_EDITOR object_size_x] cget -text]]
    if {[container_has_active_geometry $leaf]} {
        drv_log "OBSERVED leaf $leaf has an active geometry: Stat label <$stat> Size X <$sx>; BOUNDING_BOX answers [engine "$leaf_loc*BOUNDING_BOX GET"]"
    } else {
        drv_check "Transformation editor Stat label counts the subtree's containers, no vertices" [expr {$stat eq "C [container_count_below $leaf] V 0"}] "<$stat> expected C [container_count_below $leaf] V 0"
        drv_check "Transformation editor Size X label is 0.00 for a subtree without geometry" [expr {$sx eq "0.00"}] "<$sx>"
    }
}
