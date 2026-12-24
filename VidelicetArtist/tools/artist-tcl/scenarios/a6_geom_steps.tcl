# A6a scenario 4 (steps file of open_edit.tcl, select with ARTIST_STEPS=a6_geom_steps.tcl): the Object database's save of a container's geometry. The scene editor of
# domestic/Enhanced/LDLLive/Main/SpecialMessage (i2xD unit) is opened by double click; its own pool panel (POOL_EDITOR, the GEOM mode button) shows the Object database; the GEOM icon of
# the container editor of the text container `1/1/1/2` is dragged onto the pool panel's list: `GEOM*<n>*TYPE GET` (hlist_drag_drop), the name dialog, `GEOM*<n> EXIST`,
# `GEOM*<n> COPY GEOM*<folder>/<name>`. Tk events only; the file is written below the save root and read back after the session by tools/artist-tcl/a6_check.ps1.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/a6_lib.tcl
source $d/a6_helpers.tcl

section "container geometry into the Object database" {
    # the pool manager's drop test (hlist_drag_drop) takes only a geometry of type IMPORT, DEFAULT or REFERENCE: the text container of the scene (TYPE TEXT) is refused by the original too
    set path ""
    foreach item [drv_ask "SCENE*$::scene_name*TREE GET"] {
        set candidate "SCENE*$::scene_name*TREE*#[lindex $item 1]"
        set g [engine "$candidate*GEOM GET"]
        if {![string match "GEOM*" $g]} continue
        set t [engine "$g*TYPE GET"]
        drv_log "OBSERVED container [lindex $item 0] ([lindex $item 2]): geometry type $t"
        if {$path eq "" && [lsearch -exact {DEFAULT IMPORT REFERENCE} $t] >= 0} {set path [lindex $item 0]; set chosen_geom $g; set chosen_type $t}
    }
    drv_check "the scene has a container with a droppable geometry (DEFAULT, IMPORT or REFERENCE)" [expr {$path ne ""}] $path
    if {$path eq ""} {error "no container with a droppable geometry in this scene"}
    set loc [container_location $::scene_name $path]
    drv_check "the text container is in the scene" [expr {$loc ne ""}] $loc
    set hlist [select_container $path]
    drv_wait 1500
    set geom_location [engine "$loc*GEOM GET"]
    drv_check "the container's geometry answers GEOM*<n>" [string match "GEOM*" $geom_location] $geom_location
    drv_check "its type is DEFAULT or IMPORT (what the pool manager's drop test accepts)" [expr {[lsearch -exact {DEFAULT IMPORT REFERENCE} [engine "$geom_location*TYPE GET"]] >= 0}] [engine "$geom_location*TYPE GET"]
    # the pool panel shows the Object database
    set button [find_radio . mode_var GEOM]
    drv_check "the scene editor has the Object pool button" [expr {$button ne ""}] $button
    press $button
    drv_wait 2500
    set m [pool_manager_of GEOM]
    set dl [mgr_dirlist $m]
    drv_check "the Object database of the pool panel is on screen" [expr {[winfo viewable [drv_var $m POOL_MANAGER main]]}] $m
    set sdir [save_dir GEOM]
    answer_dialog 1500 Ok A6Objects
    click_widget [$dl get_add]
    drv_wait 2500
    drv_check "the folder A6Objects was made" [file isdirectory [file join $sdir A6Objects]]
    goto_folder $m GEOM A6Objects
    # the drag source is the GEOM icon of the container editor (the toggle of the property list)
    set toggle ""
    foreach w [all_descendants .] {
        if {[string match "*.fGEOM.toggle" $w] && [winfo ismapped $w]} {set toggle $w}
    }
    drv_check "the container editor shows the GEOM icon" [expr {$toggle ne ""}] $toggle
    if {$toggle ne ""} {
        press_toggle $m symbol
        set tl [mgr_tlist $m]
        answer_dialog 2500 Ok TextGeometry
        drv_drag $toggle 8 8 $tl 60 60
        drv_wait 4000
        drv_check "the name dialog opened" [expr {[llength $::dialog_seen] > 0}] $::dialog_seen
        set saved [file join $sdir A6Objects TextGeometry.peak]
        drv_check "the geometry was saved below the save root" [file exists $saved] $saved
        drv_check "it is a Peak_Geom (type 4)" [expr {[file exists $saved] && [peak_kind $saved] eq {4 Peak_Geom}}] [expr {[file exists $saved] ? [peak_kind $saved] : ""}]
        if {$chosen_type eq "REFERENCE"} {
            # the container references a geometry of the Object database: the drop copies that pool object (Pool::Copy): the file is the unit's, byte for byte
            # GEOM GET answers the container's copy (`GEOM*#<n>`); the pool object it references is POOL_LOCATION GET (geom_reference_editor.itk 275)
            # (geom_reference_editor.itk 273-280: "<1 if referenced> <pool location>")
            set pool_answer [engine "$chosen_geom*POOL_LOCATION GET"]
            drv_log "OBSERVED $chosen_geom*POOL_LOCATION GET: $pool_answer"
            set pl [lindex $pool_answer 1]
            if {[string match "GEOM\\**" $pl]} {set pl [string range $pl 5 end]}
            set prel [expr {[file dirname $pl] eq "." ? "" : [file dirname $pl]}]
            drv_check "the saved file is the referenced pool geometry $pl byte for byte" [same_file [ref_file GEOM $prel [file tail $pl] .peak] $saved] $pl
        }
        drv_check "GEOM*A6Objects/TextGeometry EXIST answers 1" [expr {[engine "GEOM*A6Objects/TextGeometry EXIST"] eq "1"}]
        drv_check "the Object database lists it" [expr {[engine "GEOM*A6Objects GET"] eq "GEOM*A6Objects/TextGeometry"}] [engine "GEOM*A6Objects GET"]
        press_toggle $m detail
        drv_check "its Detail view shows the name" [expr {[names_in $m] eq {TextGeometry}}] [names_in $m]
        if {$chosen_type eq "REFERENCE"} {
            drv_check "the pool object's .icon came along (Pool::Copy copies the icon)" [same_file [ref_file GEOM $prel [file tail $pl] .icon] [file join $sdir A6Objects TextGeometry.icon]]
        } else {
            drv_check "no .icon was written (Geompool::create_icon renders with OpenGL: not reconstructed)" [expr {![file exists [file join $sdir A6Objects TextGeometry.icon]]}]
        }
        # the geometry editor of the pool object: a double click opens it: LOAD works, the editor window is an explicit stop
        press_toggle $m symbol
        set cell [tlist_cell $tl 0]
        drv_click $tl [lindex $cell 0] [lindex $cell 1] 1 1
        drv_wait 3000
        drv_check "GEOM LOAD of the saved object answers 1 (the pool object loads)" [expr {[engine "GEOM*A6Objects/TextGeometry LOAD"] eq "1"}] [engine "GEOM*A6Objects/TextGeometry LOAD"]
        # the pool geometry editor is reconstructed (artist-gl session): EDITOR CREATE answers the new editor, as EDITOR::command does
        set created [drv_ask "EDITOR CREATE GEOM*A6Objects/TextGeometry"]
        drv_check "EDITOR CREATE of the pool geometry answers its editor (EDITOR*<n>)" [regexp {^EDITOR\*[0-9]+$} [string trim $created]] $created
    }
    drv_shot a6_geom
}
drv_finish
