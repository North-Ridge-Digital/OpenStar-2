# A6a scenario 1: every database of the main window (Scene, Object, Material, Font, Image) shows what the file system holds. The pool is the unit's (read only), the reader
# is the Tcl file system (glob / file mtime / the .icon files), not the engine. Tk events only. Run with run_proof.ps1 -Scenario a6_browse.
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/a6_lib.tcl

proc check_icon_rows {pool rel names rows count} {
    # the Detail view's icon column: the photo image the icon channel filled is the .icon file of the object (the stored thumbnail, sent as is: Pool::get_icon_for_location 006123D0)
    set checked 0
    set bad {}
    for {set i 0} {$i < [llength $names] && $checked < $count} {incr i} {
        set name [lindex $names $i]
        set want [read_icon_file [ref_file $pool $rel $name .icon]]
        if {$want eq ""} continue
        set img [lindex [lindex $rows $i] 4]
        if {[catch {image width $img}]} {lappend bad "$name: no image $img"; continue}
        lassign $want w h rgb
        if {[image width $img] != $w || [image height $img] != $h} {lappend bad "$name: size [image width $img]x[image height $img] want ${w}x$h"; continue}
        set ok 1
        set pos 0
        for {set y 0} {$y < $h && $ok} {incr y} {
            for {set x 0} {$x < $w} {incr x} {
                binary scan [string range $rgb $pos [expr {$pos + 2}]] cucucu r g b
                incr pos 3
                if {[$img get $x $y] ne [list $r $g $b]} {set ok 0; lappend bad "$name: pixel $x,$y [$img get $x $y] want $r $g $b"; break}
            }
        }
        incr checked
    }
    return [list $checked $bad]
}

foreach pool {SCENE GEOM MATERIAL FONT IMAGE} {
    set m [show_database $pool]
    drv_check "$pool: the database is shown" [expr {$m ne ""}] $m
    if {$m eq ""} continue
    set dl [mgr_dirlist $m]
    set hl [mgr_dirhlist $m]
    # --- the folder tree: open every folder with the tree's own Open button, compare with the directories of the pool and the save root
    # one press opens one level (open walks the entries that exist when it starts): press until the tree stops growing
    set count [open_tree $dl $hl]
    drv_log "OBSERVED $pool: the tree shows $count entries after the Open button"
    set shown [lsort -ascii [lrange [all_entries $hl] 1 end]]
    set want {}
    foreach f [ref_tree $pool] {lappend want $pool/$f}
    set want [lsort -ascii $want]
    drv_check "$pool: the folder tree lists exactly the [llength $want] folders of the file system" [expr {$shown eq $want}] "shown [llength $shown], file system [llength $want]; first difference: [lindex [lsort -unique [concat [lmap x $shown {if {[lsearch -exact $want $x] < 0} {set x} else continue}] [lmap x $want {if {[lsearch -exact $shown $x] < 0} {set x} else continue}]]] 0]"
    # --- sample folders: the root, the folder with the most objects, the deepest folder, and the first folder that has objects
    set samples [list ""]
    set best ""; set best_n 0; set deep ""; set deep_n 0; set first ""
    foreach f [ref_tree $pool] {
        set n [llength [ref_objects $pool $f]]
        if {$n > $best_n} {set best $f; set best_n $n}
        if {$n > 0 && $first eq ""} {set first $f}
        set depth [llength [split $f /]]
        if {$n > 0 && $depth > $deep_n} {set deep $f; set deep_n $depth}
    }
    foreach f [list $first $best $deep] {if {$f ne "" && [lsearch -exact $samples $f] < 0} {lappend samples $f}}
    drv_log "$pool sample folders: $samples"
    set first_sample 1
    foreach rel $samples {
        set path [expr {$rel eq "" ? $pool : "$pool/$rel"}]
        if {$first_sample && $rel ne ""} {
            # the first non root folder is chosen with real clicks on the tree
            drv_check "$pool: the folder $rel is selected by clicking its row" [tree_select $m $path] $path
            set first_sample 0
        } else {
            $dl browse_command $path
            drv_wait 1800
        }
        drv_check "$pool/$rel: the tree selection is the folder" [expr {[$hl info selection] eq $path}] [$hl info selection]
        # Symbol view: one icon per object; Detail view: the names, keys and icons
        press_toggle $m symbol
        set want_names [ref_objects $pool $rel]
        set sym [mgr_tlist $m]
        drv_check "$pool/$rel: Symbol view lists [llength $want_names] objects" [expr {[$sym info size] == [llength $want_names]}] "[$sym info size] listed"
        press_toggle $m detail
        set rows [detail_rows $m]
        set names [lmap r $rows {lindex $r 0}]
        drv_check "$pool/$rel: Detail view names equal the file system's, in byte order" [expr {$names eq $want_names}] "[llength $names] shown, [llength $want_names] on disk; [lrange $names 0 2] / [lrange $want_names 0 2]"
        set keys_ok 1
        foreach r $rows {if {[lindex $r 1] ne "-" || [lindex $r 2] ne "-" || [lindex $r 3] ne "-"} {set keys_ok 0}}
        drv_check "$pool/$rel: the key columns show the default '-' (GET_DETAIL answers {} {} {})" $keys_ok
        if {[llength $names] > 0} {
            drv_wait 2500
            set rows [detail_rows $m]
            lassign [check_icon_rows $pool $rel $names $rows 3] checked bad
            drv_check "$pool/$rel: the icons of the first objects are the .icon files ($checked compared)" [expr {[llength $bad] == 0}] [lrange $bad 0 1]
        }
        # --- sorted by date: decreasing modification time
        if {[llength $names] > 1} {
            press_toggle $m date
            set by_date [lmap r [detail_rows $m] {lindex $r 0}]
            set keyed {}
            set idx 0
            foreach n $want_names {
                set f [ref_file $pool $rel $n .peak]
                lappend keyed [list [format %010ld,%d [file mtime $f] $idx] $n]
                incr idx
            }
            set want_date [lmap k [lsort -decreasing -index 0 $keyed] {lindex $k 1}]
            drv_check "$pool/$rel: sorted by Date the objects are in decreasing modification time" [expr {$by_date eq $want_date}] "[lrange $by_date 0 2] / [lrange $want_date 0 2]"
            press_toggle $m name
        }
        press_toggle $m symbol
    }
    drv_shot a6_browse_$pool
}
drv_finish
