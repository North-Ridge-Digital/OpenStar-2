# A6a helpers of the write scenarios (drag and drop with the Control key, tlist / tree geometry, folder and object pickers). Used by a6_write.tcl, a6_material.tcl, a6_geom_steps.tcl.
# (originally the head of a6_write.tcl: A6a scenario 2, what the databases write. Folders (Add, copy by Ctrl drag, move by drag, rename, trash) and objects (Ctrl drag copy, rename in the Detail view, trash) of the
# Object, Font, Image and Scene databases, always into the scratch save root; the unit's pool files are refused with the explicit error and checked to be unchanged afterwards.
# Tk events only (drag and drop events with root coordinates, `event generate`); the dialogs are answered by timers. Needs a6_lib.tcl (sourced by a6_all.tcl).

# a drag with the Control key held (the drag and drop layer's COPY mode): the press carries the modifier
proc drv_drag_ctrl {src sx sy dst dx dy} {
    set srx [expr {[winfo rootx $src] + $sx}]
    set sry [expr {[winfo rooty $src] + $sy}]
    set erx [expr {[winfo rootx $dst] + $dx}]
    set ery [expr {[winfo rooty $dst] + $dy}]
    set t [expr {[clock milliseconds] & 0x7FFFFFFF}]
    event generate $src <Enter> -x $sx -y $sy -rootx $srx -rooty $sry -time $t
    event generate $src <Control-ButtonPress-1> -x $sx -y $sy -rootx $srx -rooty $sry -time [incr t 10]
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

proc section {name body} {
    drv_log "=== $name"
    if {[catch {uplevel #0 $body} err opts]} {
        drv_check "$name ran to its end" 0 $err
        drv_log "errorInfo: [dict get $opts -errorinfo]"
    }
}

# the centre of the cell of entry `index` of a tlist (the points whose nearest entry it is)
proc tlist_cell {tlist index} {
    $tlist see $index
    drv_idle
    set best ""; set bestd 1e12; set sx 0; set sy 0; set n 0; set points {}
    set w [winfo width $tlist]; set h [winfo height $tlist]
    for {set yy 4} {$yy < $h} {incr yy 6} {
        for {set xx 4} {$xx < $w} {incr xx 6} {
            if {[$tlist nearest $xx $yy] == $index} {incr sx $xx; incr sy $yy; incr n; lappend points [list $xx $yy]}
        }
    }
    if {$n == 0} {return {}}
    set cx [expr {$sx / $n}]; set cy [expr {$sy / $n}]
    foreach pt $points {
        lassign $pt px py
        set d [expr {($px - $cx) * ($px - $cx) + ($py - $cy) * ($py - $cy)}]
        if {$d < $bestd} {set bestd $d; set best $pt}
    }
    return $best
}
# the row of a folder in the folder tree in widget coordinates (the tree has a header row)
proc tree_row_point {hl path} {
    $hl see $path
    drv_idle
    set header_height [lindex [$hl header size 0] 1]
    set bbox [$hl info bbox $path]
    return [list [expr {[lindex $bbox 0] + 30}] [expr {$header_height + ([lindex $bbox 1] + [lindex $bbox 3]) / 2}]]
}
# the points of a drag between two rows of the folder tree: `see` scrolls the list, so the second row's `see` can move the first one: the source is looked up last and the target again,
# and the row under the source point must be the source (hlist nearest)
proc drag_points {hl src dst} {
    for {set i 0} {$i < 4} {incr i} {
        lassign [tree_row_point $hl $dst] tx ty
        lassign [tree_row_point $hl $src] sx sy
        lassign [tree_row_point $hl $dst] tx2 ty2
        if {$ty2 == $ty && [$hl nearest $sy] eq $src} break
    }
    if {[$hl nearest $sy] ne $src} {drv_log "OBSERVED drag: the row under the source point is [$hl nearest $sy], not $src"}
    return [list $sx $sy $tx $ty2]
}
proc same_file {a b} {return [expr {[file exists $a] && [file exists $b] && [read_binary $a] eq [read_binary $b]}]}
proc goto_folder {m pool rel} {
    set path [expr {$rel eq "" ? $pool : "$pool/$rel"}]
    [mgr_dirlist $m] browse_command $path
    drv_wait 1800
}
proc names_in {m} {return [lmap r [detail_rows $m] {lindex $r 0}]}
# the smallest object of a pool that has an .icon: {folder name}, "" when there is none
proc pick_object {pool} {
    set best {}; set best_size -1
    foreach f [concat {{}} [ref_tree $pool]] {
        foreach n [ref_objects $pool $f] {
            set peak [ref_file $pool $f $n .peak]
            if {[ref_file $pool $f $n .icon] eq "" || [string first [save_dir $pool] $peak] == 0} continue
            set size [file size $peak]
            if {$best_size < 0 || $size < $best_size} {set best [list $f $n]; set best_size $size}
        }
    }
    return $best
}
# the smallest folder (by the number of files) below a pool root that has objects and no sub folder
proc pick_folder {pool} {
    set best ""; set best_n -1
    foreach f [ref_tree $pool] {
        if {[llength [ref_folders $pool $f]] > 0} continue
        set n [llength [ref_objects $pool $f]]
        if {$n > 0 && ($best_n < 0 || $n < $best_n)} {set best $f; set best_n $n}
    }
    return $best
}
proc trash_of {m} {return [drv_var $m POOL_MANAGER delete]}
proc files_under {dir} {
    set out {}
    foreach f [glob -nocomplain -directory $dir -types f *] {lappend out [file tail $f]}
    foreach d [glob -nocomplain -directory $dir -types d *] {foreach f [files_under $d] {lappend out "[file tail $d]/$f"}}
    return [lsort $out]
}

