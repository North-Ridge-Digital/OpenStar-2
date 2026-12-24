# Helpers shared by the A4a editor scenarios (sourced after the scene editor opened; open_edit.tcl defines all_entries / read_binary / load_expect).
# They press the real widgets: the tree's "open tree" button, a container's name, a property icon of the tree row, an ExControl entry (typed value + Return), a
# button; and read the engine back through the UI's own communication object.

proc entry_point {hlist e slot} {
    set bbox [$hlist info bbox $e]
    return [list [expr {[lindex $bbox 0] + $slot * 34 + 17}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}]]
}
proc click_widget {w} {drv_click $w [expr {[winfo width $w] / 2}] [expr {[winfo height $w] / 2}]}
proc type_value {control value} {
    set entry [$control subwidget entry]
    focus -force $entry
    $entry delete 0 end
    $entry insert 0 $value
    event generate $entry <Return>
    drv_idle
}
# the numbered location of the container at a tree path ("1/1/1/2") of the open scene: TREE GET's second column
proc container_location {name path} {
    foreach item [drv_ask "SCENE*$name*TREE GET"] {
        if {[lindex $item 0] eq $path} {return "SCENE*$name*TREE*#[lindex $item 1]"}
    }
    return ""
}
# press the tree's "open tree" button (TREE OPEN: every container open), so that every entry has a row
proc tree_open_all {} {
    set tree [drv_obj TREE_EDITOR]
    set control [drv_var $tree TREE_EDITOR main].frame
    click_widget $control.open
    drv_wait 1200
}
# select the container at a tree path by clicking its name; returns the hlist
proc select_container {path} {
    set tree [drv_obj TREE_EDITOR]
    set hlist [drv_var $tree TREE_EDITOR tree_hlist]
    if {![$hlist info exists $path] || [$hlist info hidden $path]} {tree_open_all}
    $hlist see $path
    drv_idle
    set bbox [$hlist info bbox $path]
    drv_click $hlist [expr {[lindex $bbox 2] - 6}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
    drv_wait 900
    return $hlist
}
# click the icon of a property in the selected container's tree row (the row shows one icon per PROPERTIES word, after the name)
proc open_property {hlist path container_loc prop} {
    set properties [drv_ask "$container_loc*PROPERTIES GET"]
    set slot [lsearch $properties $prop]
    if {$slot < 0} {return 0}
    $hlist see $path
    lassign [entry_point $hlist $path [expr {2 + $slot}]] px py
    drv_click $hlist $px $py
    drv_wait 1200
    return 1
}

# A real drag and drop with the mouse events the Tk bindings of the drag and drop layer (library/everest/drag_drop.itk) listen to: ButtonPress-1 on the source widget at (sx sy),
# B1-Motion events with growing root coordinates (the first beyond the 5 pixel threshold starts the drag), ButtonRelease-1 at the target widget's point (dx dy). The events go to the
# source widget (it holds the implicit grab); the layer finds the target from the root coordinates (winfo containing) and calls the target's receive method itself.
proc drv_drag {src sx sy dst dx dy} {
    set srx [expr {[winfo rootx $src] + $sx}]
    set sry [expr {[winfo rooty $src] + $sy}]
    set erx [expr {[winfo rootx $dst] + $dx}]
    set ery [expr {[winfo rooty $dst] + $dy}]
    set t [expr {[clock milliseconds] & 0x7FFFFFFF}]
    event generate $src <Enter> -x $sx -y $sy -rootx $srx -rooty $sry -time $t
    event generate $src <ButtonPress-1> -x $sx -y $sy -rootx $srx -rooty $sry -time [incr t 10]
    set steps 12
    for {set i 1} {$i <= $steps} {incr i} {
        set rx [expr {$srx + ($erx - $srx) * $i / $steps}]
        set ry [expr {$sry + ($ery - $sry) * $i / $steps}]
        event generate $src <B1-Motion> -x [expr {$rx - [winfo rootx $src]}] -y [expr {$ry - [winfo rooty $src]}] -rootx $rx -rooty $ry -time [incr t 20]
        drv_idle
    }
    event generate $src <ButtonRelease-1> -x [expr {$erx - [winfo rootx $src]}] -y [expr {$ery - [winfo rooty $src]}] -rootx $erx -rooty $ery -time [incr t 20]
    drv_idle
}
# drag the container at a tree path (its name in the Scene Tree) onto a target widget
proc drag_container_to {path dst {dx 12} {dy 12}} {
    set tree [drv_obj TREE_EDITOR]
    set hlist [drv_var $tree TREE_EDITOR tree_hlist]
    if {![$hlist info exists $path] || [$hlist info hidden $path]} {tree_open_all}
    $hlist see $path
    drv_idle
    set bbox [$hlist info bbox $path]
    drv_drag $hlist [expr {[lindex $bbox 2] - 6}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}] $dst $dx $dy
    drv_wait 600
}
