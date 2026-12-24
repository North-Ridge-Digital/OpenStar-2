# A6a scenario 3: the Material database. The unit's material pool is empty (no corpus sample): the database is filled by the UI itself. Add... makes a material (MATERIAL NEW,
# SAVE_TO_DATABASE, CLOSE), a double click opens it in the material pool editor (LOAD, DATA GET, COLOR GET, the A4a material editor), the editor's Save, Save As and Close
# buttons (SAVE, IS_CHANGED, SAVE_AS, CLOSE) write Peak_Material files below the save root. Tk events only. Needs a6_lib.tcl, a6_write.tcl's helpers (sourced by a6_all.tcl).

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
proc peak_kind {file} {
    # the identity of a PEAK file: the type id and the name after the magic (WriteHeader 006BB580)
    set d [read_binary $file]
    binary scan $d su1 id
    set name [lindex [split [string range $d 4 40] \x00] 0]
    return [list $id $name]
}

section "MATERIAL database" {
    set pool MATERIAL
    set m [show_database $pool]
    set dl [mgr_dirlist $m]
    set hl [mgr_dirhlist $m]
    set sdir [save_dir $pool]
    drv_check "MATERIAL: the unit's material pool is empty and so is the list" [expr {[ref_objects $pool ""] eq {} && [ref_tree $pool] eq {} && [[mgr_tlist $m] info size] == 0}] "[ref_tree $pool]"
    # a folder, then a material in it
    answer_dialog 1500 Ok A6Mats
    click_widget [$dl get_add]
    drv_wait 2500
    drv_check "MATERIAL: the folder A6Mats was made" [file isdirectory [file join $sdir A6Mats]]
    goto_folder $m $pool A6Mats
    set add "[drv_var $m POOL_MANAGER toggles_top].add"
    answer_dialog 1500 Ok Red
    click_widget $add
    drv_wait 3500
    set red [file join $sdir A6Mats Red.peak]
    drv_check "MATERIAL: Add... saved the new material (MATERIAL NEW, SAVE_TO_DATABASE, CLOSE)" [file exists $red] $red
    drv_check "MATERIAL: it is a Peak_Material (type 6)" [expr {[file exists $red] && [peak_kind $red] eq {6 Peak_Material}}] [expr {[file exists $red] ? [peak_kind $red] : ""}]
    drv_check "MATERIAL: no #n object is left in the pool" [expr {![string match "*loc=<#*" [drv_ask "MATERIAL INFO"]]}] [drv_ask "MATERIAL INFO"]
    drv_check "MATERIAL: the database lists it" [expr {[engine "MATERIAL*A6Mats GET"] eq "MATERIAL*A6Mats/Red"}] [engine "MATERIAL*A6Mats GET"]
    press_toggle $m detail
    drv_check "MATERIAL: the Detail view shows its name" [expr {[names_in $m] eq {Red}}] [names_in $m]
    press_toggle $m symbol
    # --- open it with a double click on its icon: the material pool editor
    set tl [mgr_tlist $m]
    set cell [tlist_cell $tl 0]
    drv_click $tl [lindex $cell 0] [lindex $cell 1] 1 1
    drv_wait 3500
    set pe [drv_obj MATERIAL_POOL_EDIT]
    drv_check "MATERIAL: the double click opened the material pool editor (LOAD)" [expr {$pe ne ""}] $pe
    if {$pe ne ""} {
        set me [drv_var $pe MATERIAL_POOL_EDIT material_editor]
        set loc "MATERIAL*A6Mats/Red"
        drv_check "MATERIAL: the engine holds the loaded object (IS_CHANGED answers 0)" [expr {[engine "$loc IS_CHANGED"] eq "0"}] [engine "$loc IS_CHANGED"]
        set data [engine "$loc*DATA GET"]
        # Material::Material 005B1B00: ambient 0.2, diffuse 0.8, specular 0.2, shininess 25.6 (shown as 25.6 / 1.28), alpha 100 %, enlighted
        drv_check "MATERIAL: the editor shows the object's shininess" [expr {abs([[drv_var $me MATERIAL_EDIT shininess] get] - [lindex $data 12]) < 0.01}] "widget [[drv_var $me MATERIAL_EDIT shininess] get] object [lindex $data 12]"
        drv_check "MATERIAL: and its alpha" [expr {abs([[drv_var $me MATERIAL_EDIT alpha] get] - [lindex $data 13]) < 0.01}] "widget [[drv_var $me MATERIAL_EDIT alpha] get] object [lindex $data 13]"
        drv_check "MATERIAL: a new material is 20 shininess, 100 alpha, enlighted" [expr {abs([lindex $data 12] - 20.0) < 0.01 && abs([lindex $data 13] - 100.0) < 0.01 && [lindex $data 14] == 1}] $data
        # edit: shininess 50 and alpha 80 through the widgets
        set before [read_binary $red]
        type_value [drv_var $me MATERIAL_EDIT shininess] 50
        settle
        type_value [drv_var $me MATERIAL_EDIT alpha] 80
        settle
        drv_check "MATERIAL: the edit reached the object" [expr {abs([engine "$loc*SHININESS GET"] - 50.0) < 0.01 && abs([engine "$loc*ALPHA GET"] - 80.0) < 0.01}] "[engine "$loc*SHININESS GET"] [engine "$loc*ALPHA GET"]"
        drv_check "MATERIAL: IS_CHANGED answers 1 and the file is not written yet" [expr {[engine "$loc IS_CHANGED"] eq "1" && [read_binary $red] eq $before}]
        # Save: the editor's Save button writes the file
        click_widget [find_button [drv_var $pe MATERIAL_POOL_EDIT main] Save]
        drv_wait 2500
        drv_check "MATERIAL: Save wrote the file (it differs from the first one)" [expr {[read_binary $red] ne $before}]
        drv_check "MATERIAL: and the object is unchanged again" [expr {[engine "$loc IS_CHANGED"] eq "0"}] [engine "$loc IS_CHANGED"]
        set saved [read_binary $red]
        # Save As: the dialog asks for the new name
        set ::dialog_seen 0
        after 1500 {
            set ::dialog_seen [expr {[save_as_entry] ne ""}]
            type_save_as_name "Blue"
            dialog_press Ok
        }
        click_widget [find_button [drv_var $pe MATERIAL_POOL_EDIT main] "Save As"]
        drv_wait 3500
        set blue [file join $sdir A6Mats Blue.peak]
        drv_check "MATERIAL: Save As asked for a name" $::dialog_seen
        drv_check "MATERIAL: Save As wrote the copy (byte for byte the saved material)" [expr {[file exists $blue] && [read_binary $blue] eq $saved}] $blue
        drv_check "MATERIAL: the editor now edits the copy" [expr {[$me info variable object -value] eq "MATERIAL*A6Mats/Blue"}] [$me info variable object -value]
        # Close: the editor leaves
        click_widget [find_button [drv_var $pe MATERIAL_POOL_EDIT main] Close]
        drv_wait 2500
        drv_check "MATERIAL: Close released both objects (nothing loaded)" [expr {[drv_ask "MATERIAL*A6Mats/Red IS_CHANGED"] ne "0" && [string match "*Unknown MATERIAL*" [drv_ask "MATERIAL*A6Mats/Blue IS_CHANGED"]]}] "[drv_ask "MATERIAL*A6Mats/Red IS_CHANGED"] / [drv_ask "MATERIAL*A6Mats/Blue IS_CHANGED"]"
    }
    drv_shot a6_material
    # the files read back with the independent reader (the A1 codec through the corpus tool) are checked after the session by tools/artist-tcl/a6_check.ps1
}
