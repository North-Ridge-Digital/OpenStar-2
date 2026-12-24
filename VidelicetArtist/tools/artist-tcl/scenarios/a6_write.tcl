# A6a scenario 2: what the databases write. Folders (Add, copy by Ctrl drag, move by drag, rename, trash) and objects (Ctrl drag copy, rename in the Detail view, trash) of the
# Object, Font, Image and Scene databases, always into the scratch save root; the unit's pool files are refused with the explicit error and checked to be unchanged afterwards.
# Tk events only. Needs a6_lib.tcl and a6_helpers.tcl (sourced by a6_all.tcl).
foreach pool {GEOM FONT IMAGE SCENE} {
    section "$pool folders and objects" {
        set m [show_database $pool]
        set dl [mgr_dirlist $m]
        set hl [mgr_dirhlist $m]
        set sdir [save_dir $pool]
        set newf A6Folder
        set second A6Second
        # --- Add...: the entry dialog names the folder; ADD_GROUP, FOLDER_EXIST
        foreach f [list $newf $second] {
            goto_folder $m $pool ""   ;# Add... makes the folder INSIDE the selected one
            answer_dialog 1500 Ok $f
            click_widget [$dl get_add]
            drv_wait 2500
            drv_check "$pool: Add... asked for a folder name ($f)" [expr {[llength $::dialog_seen] > 0}] $::dialog_seen
            drv_check "$pool: the folder $f is below the save root" [file isdirectory [file join $sdir $f]] [file join $sdir $f]
            drv_check "$pool: FOLDER_EXIST answers 1" [expr {[engine "$pool*$f FOLDER_EXIST"] eq "1"}]
            drv_check "$pool: the tree shows the folder $f" [$hl info exists $pool/$f] [lrange [all_entries $hl] 0 8]
        }
        # an existing name is answered with a message by the UI (FOLDER_EXIST), nothing is created
        goto_folder $m $pool ""
        answer_dialogs 7000 $newf
        click_widget [$dl get_add]
        drv_wait 5000
        drv_check "$pool: an existing folder name is answered by a message and nothing is created twice" [expr {[lsearch -glob $::dialog_seen "*already exists*"] >= 0}] $::dialog_seen
        drv_check "$pool: still one folder $newf" [expr {[llength [glob -nocomplain -directory $sdir -types d $newf*]] == 1}] [glob -nocomplain -tails -directory $sdir -types d *]
        # --- Ctrl drag of an object onto the folder: COPY
        lassign [pick_object $pool] src_rel src_name
        drv_check "$pool: an object with an icon was found" [expr {$src_name ne ""}] "$src_rel/$src_name"
        goto_folder $m $pool $src_rel
        press_toggle $m detail
        set names [names_in $m]
        set idx [lsearch -exact $names $src_name]
        drv_check "$pool: the object is listed in its folder" [expr {$idx >= 0}] "$src_rel/$src_name of [llength $names]"
        press_toggle $m symbol
        set tl [mgr_tlist $m]
        set cell [tlist_cell $tl $idx]
        lassign [tree_row_point $hl $pool/$newf] tx ty
        drv_drag_ctrl $tl [lindex $cell 0] [lindex $cell 1] $hl $tx $ty
        drv_wait 2500
        set dst [file join $sdir $newf $src_name]
        drv_check "$pool: the Ctrl drag copied the object (.peak byte for byte)" [same_file [ref_file $pool $src_rel $src_name .peak] $dst.peak] $dst.peak
        drv_check "$pool: and its .icon" [same_file [ref_file $pool $src_rel $src_name .icon] $dst.icon] $dst.icon
        drv_check "$pool: the source file is untouched" [file exists [file join [pool_data_dir $pool] $src_rel $src_name.peak]]
        goto_folder $m $pool $newf
        press_toggle $m detail
        drv_check "$pool: the folder lists the copy" [expr {[names_in $m] eq [list $src_name]}] [names_in $m]
        # --- rename in the Detail view: a double click on the name opens the entry; Return sends MOVE
        set mh [mgr_hlist $m]
        set first [lindex [$mh info children] 0]
        set bbox [$mh info bbox $first]
        # a double click left of default_icon_width opens the object's editor, right of it the name entry (POOL_MANAGER::edit_entry)
        drv_click $mh [expr {[drv_var $m POOL_MANAGER default_icon_width] + 40}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2 + [lindex [$mh header size 1] 1]}] 1 1
        drv_wait 600
        set entry [drv_var $m POOL_MANAGER key_entry]
        drv_check "$pool: the double click on the name opened the entry" [expr {[winfo exists $entry] && [winfo ismapped $entry]}] $entry
        if {[winfo exists $entry] && [winfo ismapped $entry]} {
            $entry delete 0 end
            $entry insert 0 Renamed
            event generate $entry <Return>
            drv_wait 2500
            drv_check "$pool: the object was renamed (MOVE): the files are renamed below the save root" [expr {[file exists [file join $sdir $newf Renamed.peak]] && ![file exists $dst.peak]}] [files_under [file join $sdir $newf]]
            drv_check "$pool: the icon went with it" [file exists [file join $sdir $newf Renamed.icon]]
            drv_check "$pool: the listing shows the new name" [expr {[engine "$pool*$newf GET"] eq "$pool*$newf/Renamed"}] [engine "$pool*$newf GET"]
        }
        # --- drag the object of the save root to the second folder (MOVE): the file moves
        goto_folder $m $pool $newf
        press_toggle $m symbol
        set cell [tlist_cell [mgr_tlist $m] 0]
        lassign [tree_row_point $hl $pool/$second] tx ty
        drv_drag [mgr_tlist $m] [lindex $cell 0] [lindex $cell 1] $hl $tx $ty
        drv_wait 2500
        drv_check "$pool: dragging the object onto the other folder moved it" [expr {[file exists [file join $sdir $second Renamed.peak]] && ![file exists [file join $sdir $newf Renamed.peak]]}] "second: [files_under [file join $sdir $second]] first: [files_under [file join $sdir $newf]]"
        # --- the trash: the copy goes (Yes), a pool object is refused (the error is the engine's, the file stays)
        goto_folder $m $pool $second
        press_toggle $m symbol
        set cell [tlist_cell [mgr_tlist $m] 0]
        answer_dialog 1500 Yes
        drv_drag [mgr_tlist $m] [lindex $cell 0] [lindex $cell 1] [trash_of $m] 6 6
        drv_wait 2500
        drv_check "$pool: the trash can deleted the object of the save root" [expr {![file exists [file join $sdir $second Renamed.peak]]}] [files_under [file join $sdir $second]]
        drv_check "$pool: and asked first" [expr {[llength $::dialog_seen] > 0}] $::dialog_seen
        goto_folder $m $pool $src_rel
        press_toggle $m detail
        set idx [lsearch -exact [names_in $m] $src_name]
        press_toggle $m symbol
        set cell [tlist_cell [mgr_tlist $m] $idx]
        set before [read_binary [ref_file $pool $src_rel $src_name .peak]]
        answer_dialog 1500 Yes
        drv_wait 100
        drv_drag [mgr_tlist $m] [lindex $cell 0] [lindex $cell 1] [trash_of $m] 6 6
        drv_wait 2500
        set loc [expr {$src_rel eq "" ? "$pool*$src_name" : "$pool*$src_rel/$src_name"}]
        drv_check "$pool: deleting a pool object leaves the file where it is" [expr {[file exists [file join [pool_data_dir $pool] $src_rel $src_name.peak]] && [read_binary [file join [pool_data_dir $pool] $src_rel $src_name.peak]] eq $before}]
        set refusal [drv_ask "$loc DELETE"]
        drv_check "$pool: the engine's answer is the explicit refusal" [expr {[string first "read only pool" $refusal] >= 0}] $refusal
        # --- folders: Ctrl drag of a pool folder onto the first folder (COPY_GROUP: the folder goes INTO the target), drag of the copy onto the second (MOVE_GROUP), the trash
        set pf [pick_folder $pool]
        if {$pf ne ""} {
            goto_folder $m $pool [file dirname $pf]
            lassign [drag_points $hl $pool/$pf $pool/$newf] sx0 sy0 tx ty
            set tl_row [list $sx0 $sy0]
            answer_dialog 1500 Yes
            drv_drag_ctrl $hl [lindex $tl_row 0] [lindex $tl_row 1] $hl $tx $ty
            drv_wait 3500
            set copied [file join $sdir $newf [file tail $pf]]
            drv_check "$pool: the Ctrl drag of the folder $pf copied it INTO $newf" [file isdirectory $copied] $copied
            drv_check "$pool: with the same files" [expr {[files_under $copied] eq [files_under [file join [pool_data_dir $pool] $pf]]}] "[llength [files_under $copied]] copied, [llength [files_under [file join [pool_data_dir $pool] $pf]]] in the pool"
            drv_check "$pool: the pool folder is untouched" [file isdirectory [file join [pool_data_dir $pool] $pf]]
            # the copy is a folder of the save root: it can be moved onto the second folder
            open_tree $dl $hl   ;# the copy sits inside $newf, a closed node of the tree
            lassign [drag_points $hl $pool/$newf/[file tail $pf] $pool/$second] sx sy tx ty
            answer_dialog 1500 Yes
            drv_drag $hl $sx $sy $hl $tx $ty
            drv_wait 3500
            set moved [file join $sdir $second [file tail $pf]]
            drv_check "$pool: the drag moved the copy onto $second" [expr {[file isdirectory $moved] && ![file isdirectory $copied]}] "[file isdirectory $moved] [file isdirectory $copied]"
            # moving a pool folder is refused
            lassign [drag_points $hl $pool/$pf $pool/$second] sx sy tx ty
            answer_dialog 1500 Yes
            drv_drag $hl $sx $sy $hl $tx $ty
            drv_wait 3500
            drv_check "$pool: dragging a pool folder (MOVE) leaves it where it is" [file isdirectory [file join [pool_data_dir $pool] $pf]]
            set refusal [drv_ask "$pool*$pf MOVE_GROUP $pool*$second"]
            drv_check "$pool: MOVE_GROUP of a pool folder answers the explicit refusal" [expr {[string first "read only pool" $refusal] >= 0}] $refusal
        }
        # --- folder rename (a double click on the row): the engine refuses a name that does not exist (MOVE_GROUP onto it would lose the folder)
        set row [tree_row_point $hl $pool/$newf]
        answer_dialogs 8000 NewName
        drv_click $hl [lindex $row 0] [lindex $row 1] 1 1
        drv_wait 2500
        drv_check "$pool: the folder still has its name after the rename request (explicit refusal)" [expr {[file isdirectory [file join $sdir $newf]] && ![file isdirectory [file join $sdir NewName]]}]
        # --- the trash for folders: A6Folder holds nothing now (empty -> removed), A6Second holds the copy (NOT_EMPTY -> Yes -> FORCE_DELETE)
        foreach f [list $newf $second] {
            goto_folder $m $pool ""
            set row [tree_row_point $hl $pool/$f]
            answer_dialogs 9000 ""
            drv_drag $hl [lindex $row 0] [lindex $row 1] [trash_of $m] 6 6
            drv_wait 3500
            drv_check "$pool: the trash can removed the folder $f" [expr {![file isdirectory [file join $sdir $f]]}] [glob -nocomplain -tails -directory $sdir *]
            drv_check "$pool: and the tree no longer shows it" [expr {![$hl info exists $pool/$f]}]
        }
        drv_shot a6_write_$pool
    }
}
drv_finish
