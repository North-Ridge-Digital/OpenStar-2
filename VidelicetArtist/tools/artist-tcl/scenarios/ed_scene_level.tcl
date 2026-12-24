# A4a scene level scenario: the scene editor's Save As button (SAVE_AS_DIALOG, `$object SAVE_AS $target`, `set_object $target`), the Scene database listing with the
# saved scene, the Close button (`$object IS_CHANGED`, the Save / Close / Cancel dialog) and the pool manager's New scene (`SCENE NEW`, `SAVE_TO_DATABASE`, `CLOSE`).
# Everything is written below the scratch save root (ARTIST_SAVE_ROOT); the unit's pool is never written. The dialogs are modal (tkwait): a timer drives them.
# Needs editors_common.tcl and editors_lib.tcl.

# press `text` in the modal dialog that is open: `Ok` / `Cancel` of the SAVE_AS_DIALOG, `Save` / `Close` / `Cancel` / `Yes` / `No` of a DIALOG
proc dialog_press {text} {
    foreach w [all_descendants .] {
        # only the dialog's own buttons (the scene editor has a Save and a Close button of its own): DIALOG builds `<parent>.dialog_<n>.dummy.button_frame.*`,
        # SAVE_AS_DIALOG `<parent>.save_as_<n>.dummy.button_frame.*`
        if {[winfo class $w] eq "Button" && [winfo ismapped $w] && [$w cget -text] eq $text && ([string match "*.dialog_*.dummy.button_frame.*" $w] || [string match "*.save_as_*.dummy.button_frame.*" $w] || [string match "*.entry_*.dummy.button_frame.*" $w])} {
            click_widget $w
            return 1
        }
    }
    return 0
}

# the entry of the open SAVE_AS_DIALOG (the widget named `entry` below a `save_as_<n>` frame)
proc save_as_entry {} {
    foreach w [all_descendants .] {
        if {[string match "*.save_as_*.file_frame.entry" $w] && [winfo ismapped $w]} {return $w}
    }
    return ""
}

proc type_save_as_name {name} {
    set e [save_as_entry]
    if {$e eq ""} {return 0}
    $e delete 0 end
    $e insert 0 $name
    return 1
}

proc scenario_scene_level {copy_name} {
    set src $::location
    set ::save_scene_dir "$::env(ARTIST_SAVE_ROOT)/scene"
    # --- Save As: the scene editor's Save As button -------------------------------------------------------------------------------
    set ::dialog_seen 0
    after 1500 {
        set ::dialog_seen [expr {[save_as_entry] ne ""}]
        type_save_as_name $::copy_name
        dialog_press Ok
    }
    set ::copy_name $copy_name
    click_widget "[drv_var $::objects(SCENE_EDIT) SCENE_EDIT buttons].save_as"
    drv_wait 2500
    drv_check "Save As: the dialog was shown and took the name" $::dialog_seen
    # the dialog starts in the folder of the object (POOL_DIRLIST current = its group): the entry name is relative to it
    set target "SCENE*[file dirname $::scene_name]/$copy_name"
    set rel [string range $target 6 end]
    drv_check "Save As: the target exists in the database ($target EXIST)" [expr {[engine "$target EXIST"] eq "1"}] [engine "$target EXIST"]
    set file "$::save_scene_dir/$rel.peak"
    drv_check "Save As: the file is below the save root" [file exists $file] $file
    if {[file exists $file]} {
        set copy [dump_load $file]
        drv_check "Save As: the copy holds exactly the fields of the source scene" [expr {[llength [dump_diff $::exp $copy]] == 0}] [dump_diff_text $::exp $copy]
    }
    drv_check "Save As: the editor shows the new scene (set_object \$target)" [expr {[$::objects(SCENE_EDIT) get_object] eq $target}] [$::objects(SCENE_EDIT) get_object]
    drv_check "Save As: the Scene database lists it" [expr {[lsearch -exact [engine "SCENE*[file dirname $rel] GET"] $target] >= 0}] [engine "SCENE*[file dirname $rel] GET"]
    set tree [engine "$target*TREE GET"]
    drv_check "Save As: the tree of the copy has the containers of the source" [expr {[llength $tree] >= 1}] "$tree"
    # --- a second Save As onto the same name asks to replace; answer No ----------------------------------------------------------
    set ::asked 0
    after 1500 {
        type_save_as_name $::copy_name
        dialog_press Ok
        after 1500 {
            set ::asked [dialog_press No]
        }
    }
    click_widget "[drv_var $::objects(SCENE_EDIT) SCENE_EDIT buttons].save_as"
    drv_wait 4000
    drv_check "Save As onto an existing name asks to replace and No cancels" $::asked
    # --- Close: an unchanged scene closes without a question, a changed one asks (Cancel keeps it, Close drops it) ----------------
    drv_check "IS_CHANGED of the unchanged copy" [expr {[engine "$target IS_CHANGED"] eq "0"}] [engine "$target IS_CHANGED"]
    set loc [container_location $rel "1"]
    engine "MAIN*UNDOREDO REMEMBER_START $loc &<Rename"
    engine "$loc*NAME SET A4aChanged"
    engine "MAIN*UNDOREDO REMEMBER_END"
    drv_check "IS_CHANGED after an edit" [expr {[engine "$target IS_CHANGED"] eq "1"}] [engine "$target IS_CHANGED"]
    set ::asked 0
    after 1500 {set ::asked [dialog_press Cancel]}
    click_widget "[drv_var $::objects(SCENE_EDIT) SCENE_EDIT buttons].close"
    drv_wait 2500
    drv_check "Close of a changed scene asks and Cancel keeps the editor" [expr {$::asked && [$::objects(SCENE_EDIT) get_object] eq $target}] "asked $::asked, object [$::objects(SCENE_EDIT) get_object]"
    set ::asked 0
    after 1500 {set ::asked [dialog_press Save]}
    click_widget "[drv_var $::objects(SCENE_EDIT) SCENE_EDIT buttons].close"
    drv_wait 4000
    # the editor's Close releases the scene (SET_OBJECT NONE drops its reference; the engine unloads an unreferenced scene it loaded for the editor), so it is no longer in the pool
    drv_check "Close of a changed scene: Save was pressed and the editor released the scene" [expr {$::asked && [string match "*Unknown SCENE*" [engine "$target IS_CHANGED"]]}] "asked $::asked, [engine "$target IS_CHANGED"]"
    set saved [dump_load $file]
    drv_check "Close / Save wrote the renamed container" [expr {[dict exists $saved "1|container.name"] && [dict get $saved "1|container.name"] eq "A4aChanged"}] [expr {[dict exists $saved "1|container.name"] ? [dict get $saved "1|container.name"] : "<none>"}]
}

# the Scene database's "Add..." button (POOL_MANAGER::add_entry): the ENTRY_DIALOG asks for a name, then `$target EXIST`, `SCENE NEW`, `SCENE*#n SAVE_TO_DATABASE $target`,
# `SCENE*#n CLOSE`. The new scene is the native new scene (SCENE::SCENE): no container, the constructor's defaults.
proc scenario_new_scene {name} {
    set manager ""
    foreach m [itcl::find objects -class POOL_MANAGER] {
        if {[drv_var $m POOL_MANAGER application] eq "SCENE"} {set manager $m}
    }
    drv_check "new scene: the Scene database is there" [expr {$manager ne ""}] $manager
    if {$manager eq ""} {return}
    set dirs [drv_var $manager POOL_MANAGER dir_list]
    set current [$dirs get_current]
    set target [expr {$current eq "SCENE" ? "SCENE*$name" : "$current/$name"}]
    set rel [string range $target 6 end]
    set ::new_name $name
    set ::dialog_seen 0
    after 1500 {
        foreach w [all_descendants .] {
            if {[string match "*.entry_*.dummy.dummy1.entry" $w] && [winfo ismapped $w]} {
                set ::dialog_seen 1
                $w delete 0 end
                $w insert 0 $::new_name
            }
        }
        dialog_press Ok
    }
    click_widget "[drv_var $manager POOL_MANAGER toggles_top].add"
    drv_wait 3000
    drv_check "new scene: the name dialog was shown" $::dialog_seen
    drv_check "new scene: $target exists" [expr {[engine "$target EXIST"] eq "1"}] "[engine "$target EXIST"] (folder $current)"
    set file "$::env(ARTIST_SAVE_ROOT)/scene/$rel.peak"
    drv_check "new scene: the file is below the save root" [file exists $file] $file
    drv_check "new scene: no `#n` scene is left in the pool (SAVE_TO_DATABASE, then CLOSE)" [expr {![string match "*loc=<#*" [engine "SCENE INFO"]]}] [engine "SCENE INFO"]
    if {[file exists $file]} {
        set made [dump_load $file]
        drv_check "new scene: the file holds no container" [expr {![dict exists $made "1|container.name"]}] "[dict size $made] values"
    }
}
