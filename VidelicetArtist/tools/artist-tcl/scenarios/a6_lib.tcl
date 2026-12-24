# A6a helpers: the database views (pool managers) of the main window driven with Tk events, and an independent reader of the pools' file systems.
# Needs editors_common.tcl and editors_lib.tcl (sourced first). The pool is read only (ARTIST_UNIT_CFG names the unit's VIZ.cfg: <unit>\data is the pool),
# everything the UI writes goes below the scratch save root (ARTIST_SAVE_ROOT).

set ::pool_dir_of(SCENE) scene
set ::pool_dir_of(GEOM) geom
set ::pool_dir_of(MATERIAL) material
set ::pool_dir_of(FONT) font
set ::pool_dir_of(IMAGE) image

proc unit_data {} {return [file join [file dirname $::env(ARTIST_UNIT_CFG)] data]}
proc save_dir {pool} {return [file join $::env(ARTIST_SAVE_ROOT) $::pool_dir_of($pool)]}
proc pool_data_dir {pool} {return [file join [unit_data] $::pool_dir_of($pool)]}

# ---- the independent reader: the file system, not the engine --------------------------------------------------------------------------------------------
# the folder name rules of Pool::is_valid_directory_name 0060C230 and select_dir_0 0060B790 (written here again from the decompile)
proc valid_folder_name {name} {
    if {[regexp {[*()!#$%^"'?/\\]} $name]} {return 0}
    if {$name eq ".svn"} {return 0}
    return 1
}
proc skipped_name {name} {
    return [expr {[string first .peak $name] >= 0 || [string first .icon $name] >= 0 || [string first .asset $name] >= 0}]
}
# sub folders of a folder (relative path, "" = root) in the pool and the save root
proc ref_folders {pool rel} {
    set out {}
    foreach root [list [pool_data_dir $pool] [save_dir $pool]] {
        set dir [expr {$rel eq "" ? $root : [file join $root $rel]}]
        if {![file isdirectory $dir]} continue
        foreach d [glob -nocomplain -directory $dir -types d -tails *] {
            if {[skipped_name $d] || ![valid_folder_name $d]} continue
            if {[lsearch -exact $out $d] < 0} {lappend out $d}
        }
    }
    return [lsort -ascii $out]
}
proc ref_tree {pool {rel ""}} {
    set out {}
    foreach f [ref_folders $pool $rel] {
        set p [expr {$rel eq "" ? $f : "$rel/$f"}]
        lappend out $p
        lappend out {*}[ref_tree $pool $p]
    }
    return $out
}
# object names (<name>.peak) of a folder: the union of the pool and the save root, byte order
proc ref_objects {pool rel} {
    set out {}
    foreach root [list [pool_data_dir $pool] [save_dir $pool]] {
        set dir [expr {$rel eq "" ? $root : [file join $root $rel]}]
        if {![file isdirectory $dir]} continue
        foreach f [glob -nocomplain -directory $dir -types f -tails *.peak] {
            set n [string range $f 0 end-5]
            if {[lsearch -exact $out $n] < 0} {lappend out $n}
        }
    }
    return [lsort -ascii $out]
}
# the file of an object (save root first)
proc ref_file {pool rel name ext} {
    foreach root [list [save_dir $pool] [pool_data_dir $pool]] {
        set f [expr {$rel eq "" ? [file join $root $name$ext] : [file join $root $rel $name$ext]}]
        if {[file isfile $f]} {return $f}
    }
    return ""
}
proc read_binary {file} {set f [open $file rb]; set d [read $f]; close $f; return $d}
# a P6 .icon file: {width height rgb-bytes} or {}
proc read_icon_file {file} {
    if {$file eq ""} {return {}}
    set d [read_binary $file]
    if {![regexp -indices {^P6[ \n]+([0-9]+)[ \n]+([0-9]+)[ \n]+255[ \n]} $d all w h]} {return {}}
    set width [string range $d {*}$w]
    set height [string range $d {*}$h]
    return [list $width $height [string range $d [expr {[lindex $all 1] + 1}] end]]
}

# ---- the UI side -----------------------------------------------------------------------------------------------------------------------------------------
proc app_button {value} {
    foreach w [all_descendants .] {
        if {[winfo class $w] eq "Radiobutton" && [catch {$w cget -value} v] == 0 && $v eq $value && [string match "*app$value" $w]} {return $w}
    }
    return ""
}
# the pool manager of an application that is on screen (the main window's database); other managers of the same application exist (the Post production window's scene pool)
proc pool_manager_of {app} {
    set fallback ""
    foreach m [itcl::find objects -class POOL_MANAGER] {
        if {[drv_var $m POOL_MANAGER application] ne $app} continue
        if {[winfo exists [drv_var $m POOL_MANAGER main]] && [winfo viewable [drv_var $m POOL_MANAGER main]]} {return $m}
        set fallback $m
    }
    return $fallback
}
proc show_database {app} {
    set b [app_button $app]
    if {$b eq ""} {return ""}
    click_widget $b
    drv_wait 1500
    return [pool_manager_of $app]
}
proc mgr_dirlist {m} {return [drv_var $m POOL_MANAGER dir_list]}
proc mgr_dirhlist {m} {return [[mgr_dirlist $m] get_hlist]}
proc mgr_tlist {m} {return [[drv_var $m POOL_MANAGER scrolled_tlist] subwidget tlist]}
proc mgr_hlist {m} {return [[drv_var $m POOL_MANAGER scrolled_h2list] subwidget hlist]}
proc mgr_toggle {m name} {return "[drv_var $m POOL_MANAGER toggles_right].$name"}

proc all_entries {hlist {parent ""}} {
    set out {}
    foreach e [$hlist info children $parent] {
        lappend out $e
        lappend out {*}[all_entries $hlist $e]
    }
    return $out
}
# the display mode buttons of the pool manager: detail / symbol, name / date
proc press_toggle {m name} {click_widget [mgr_toggle $m $name]; drv_wait 1800}

# click the '+' / the row of a folder in the folder tree the way the original is clicked (the tree has a header row)
proc tree_click_row {hlist path dx} {
    set header_height [lindex [$hlist header size 0] 1]
    set bbox [$hlist info bbox $path]
    drv_click $hlist $dx [expr {$header_height + ([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
}
proc tree_select {m path} {
    # path "GEOM/domestic/icons": open the ancestors with their '+' indicators, then click the row
    set hl [mgr_dirhlist $m]
    set parts [split $path /]
    set walk [lindex $parts 0]
    for {set i 1} {$i < [llength $parts]} {incr i} {
        set child "$walk/[lindex $parts $i]"
        if {![$hl info exists $child]} {
            $hl see $walk
            drv_idle
            tree_click_row $hl $walk [expr {10 + 12 * ($i - 1)}]
            drv_wait 600
        }
        set walk $child
    }
    if {![$hl info exists $path]} {return 0}
    $hl see $path
    drv_idle
    set bbox [$hl info bbox $path]
    tree_click_row $hl $path [expr {[lindex $bbox 0] + 30}]
    drv_wait 1800
    return 1
}
# the names the Detail view shows (column 1), in list order, and the key columns
proc detail_rows {m} {
    set hl [mgr_hlist $m]
    set rows {}
    foreach i [$hl info children] {
        lappend rows [list [$hl item cget $i 1 -text] [$hl item cget $i 2 -text] [$hl item cget $i 3 -text] [$hl item cget $i 4 -text] [$hl item cget $i 0 -image]]
    }
    return $rows
}
proc current_folder_rel {m pool} {
    set cur [[mgr_dirlist $m] get_current]
    if {$cur eq $pool} {return ""}
    return [string range $cur [expr {[string length $pool] + 1}] end]
}

# ---- modal dialogs (ENTRY_DIALOG / DIALOG): a timer fills and presses them -----------------------------------------------------------------------------
proc dialog_buttons {} {
    set out {}
    foreach w [all_descendants .] {
        if {[winfo class $w] eq "Button" && [winfo ismapped $w] && ([string match "*.dialog_*.dummy.button_frame.*" $w] || [string match "*.entry_*.dummy.button_frame.*" $w] || [string match "*.save_as_*.dummy.button_frame.*" $w])} {lappend out $w}
    }
    return $out
}
proc dialog_press {text} {
    foreach w [dialog_buttons] {
        if {[$w cget -text] eq $text} {click_widget $w; return 1}
    }
    return 0
}
proc dialog_entry {} {
    foreach w [all_descendants .] {
        if {[string match "*.entry_*.dummy.dummy1.entry" $w] && [winfo ismapped $w]} {return $w}
    }
    return ""
}
proc dialog_texts {} {
    set out {}
    foreach w [all_descendants .] {
        if {[winfo class $w] eq "Label" && [winfo ismapped $w] && ([string match "*.dialog_*" $w] || [string match "*.entry_*" $w])} {lappend out [$w cget -text]}
    }
    return $out
}
# answer the next modal dialog after `ms`: with `entry_text` typed in when it has an entry, then the button `button`
proc answer_dialog {ms button {entry_text ""}} {
    set ::answer_args [list $button $entry_text]
    set ::dialog_seen {}
    after $ms {
        lassign $::answer_args b t
        set ::dialog_seen [dialog_texts]
        set e [dialog_entry]
        if {$e ne "" && $t ne ""} {$e delete 0 end; $e insert 0 $t}
        dialog_press $b
    }
}

# the LOG object's events (errors the UI logged): the log text is kept in the host's traffic file; the engine answers are read back through drv_ask

# answer every modal dialog that opens during the next `ms`: an entry dialog gets `entry_text` and Ok, a question gets Yes (else Ok). The dialogs seen are kept in ::dialog_seen.
proc answer_dialogs {ms entry_text} {
    set ::dlg_deadline [expr {[clock milliseconds] + $ms}]
    set ::dlg_entry_text $entry_text
    set ::dialog_seen {}
    after 400 dlg_poll
}
proc dlg_poll {} {
    if {[clock milliseconds] > $::dlg_deadline} return
    if {[llength [dialog_buttons]] > 0} {
        lappend ::dialog_seen {*}[dialog_texts]
        set e [dialog_entry]
        if {$e ne "" && $::dlg_entry_text ne ""} {$e delete 0 end; $e insert 0 $::dlg_entry_text}
        foreach want {Yes OK Ok} {if {[dialog_press $want]} break}
    }
    after 400 dlg_poll
}

# open every folder of the tree with the tree's own Open button: one press opens one level (pool_dirlist.itk `open` walks the entries that exist when it starts), so press until
# the tree stops growing; returns the number of entries
proc open_tree {dl hl} {
    set count -1
    for {set press 0} {$press < 14} {incr press} {
        click_widget "[$dl get_main].frame.open"
        drv_wait 2500
        set now [llength [all_entries $hl]]
        if {$now == $count} break
        set count $now
    }
    return $count
}

# the identity of a PEAK file: the type id and the name after the magic (WriteHeader 006BB580)
proc peak_kind {file} {
    set d [read_binary $file]
    binary scan $d su1 id
    set name [lindex [split [string range $d 4 40] \x00] 0]
    return [list $id $name]
}

# the button with the text `text` below `root`
proc find_button {root text} {
    foreach w [all_descendants $root] {
        if {[winfo class $w] eq "Button" && ![catch {$w cget -text} t] && $t eq $text} {return $w}
    }
    return ""
}
