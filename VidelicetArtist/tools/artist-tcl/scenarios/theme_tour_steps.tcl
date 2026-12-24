# UI themes (docs/ARTIST_THEMES.md): a tour of the views for screenshots, after open_edit.tcl opened the scene (ARTIST_STEPS=theme_tour_steps.tcl).
# Run with tools/artist-tcl/theme_tour.ps1 -Theme <classic|lab-dark|lab-white|...>. Every view gets a screenshot `theme_<theme>_<view>`; nothing is edited or saved.
# With ARTIST_THEME_CENSUS set, the colour census is written at the end (themes.tcl census_dump).
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/a6_lib.tcl
source $d/a6_helpers.tcl
source $d/a6b_lib.tcl
set ::scene_name $name
set ::tour [expr {[info exists ::env(ARTIST_THEME)] && $::env(ARTIST_THEME) ne "" ? $::env(ARTIST_THEME) : "classic"}]

# The screenshot is a screen copy (tools/artist-tcl/screenshot.ps1 -ScreenOnly): the window must be in front for that instant. It is raised (topmost) for the shot and
# put back afterwards, so the desktop is covered only while the picture is taken.
proc shot {view} {
    set tops {}
    if {[catch {wm stackorder .} all]} {set all [list .]}
    foreach w $all {
        if {[catch {winfo ismapped $w} mapped] || !$mapped} continue
        if {![catch {wm attributes $w -topmost 1}]} {lappend tops $w}
    }
    raise .
    update idletasks
    drv_idle
    drv_wait 250
    drv_shot theme_${::tour}_$view
    foreach w $tops {catch {wm attributes $w -topmost 0}}
}
# a mapped radio / check / plain button with this text
proc ui_button {text} {
    foreach w [all_descendants .] {
        if {[winfo class $w] ni {Radiobutton Checkbutton Button}} continue
        if {![winfo viewable $w]} continue
        if {![catch {$w cget -text} t] && $t eq $text} {return $w}
    }
    return ""
}
proc tour_press {text {wait 1500}} {
    set w [ui_button $text]
    drv_check "button '$text' found" [expr {$w ne ""}]
    if {$w ne ""} {click_widget $w; drv_wait $wait}
    return $w
}

drv_check "theme menu is bound to the version label (right click)" [expr {[llength [bind .toplevel.bottom.information <Button-3>]] > 0}]
drv_check "theme menu is bound to Ctrl+Shift+T" [expr {[llength [bind . <Control-Shift-Key-T>]] > 0}]
drv_check "scene editor opened" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000]
drv_wait 2500
shot scene

# the tree open, a container selected; its editors through the property icons of its row
tree_open_all
set rows [drv_ask "SCENE*$name*TREE GET"]
set opened {}
foreach prop {TRANSFORMATION MATERIAL TEXTURE TEXT} {
    foreach item $rows {
        set path [lindex $item 0]
        set loc "SCENE*$name*TREE*#[lindex $item 1]"
        if {[lsearch [drv_ask "$loc*PROPERTIES GET"] $prop] < 0} continue
        set hl [select_container $path]
        if {[open_property $hl $path $loc $prop]} {
            drv_wait 1500
            shot editor_[string tolower $prop]
            lappend opened $prop
        }
        break
    }
}
drv_log "OBSERVED editors opened: $opened"

foreach {text view} {Camera camera Light light Setup setup} {
    if {[tour_press $text 2000] ne ""} {shot $view}
}
# Setup opens a dialog window: close it with its own Close / Cancel / Ok if one is mapped
foreach t {Close Cancel Ok OK} {set w [ui_button $t]; if {$w ne "" && [winfo toplevel $w] ne "."} {click_widget $w; drv_wait 800; break}}
tour_press Container 1200
tour_press Stage 2500
shot stage
tour_press Tree 1200

# the databases
foreach {pool view} {SCENE pool_scene GEOM pool_object MATERIAL pool_material FONT pool_font IMAGE pool_image} {
    if {[show_database $pool] ne ""} {drv_wait 1500; shot $view}
}
if {[tour_press Function 2000] ne ""} {shot pool_function}
show_database SCENE

# Config, Import, Archive (in the Import view), Log
if {[set c [config_view]] ne ""} {
    shot config
    set hl [config_list $c]
    if {$hl ne ""} {
        set first [lindex [$hl info children ""] 2]
        if {$first ne ""} {config_select $c $first; drv_wait 800; shot config_section}
    }
}
if {[tour_press Import 2500] ne ""} {shot import}
# the Archive button is placed only while a pool is the active database and its editor stack holds exactly one editor
# (app_control.itk check_archive): the FONT pool opens one pool manager
show_database FONT
drv_wait 1500
if {[tour_press Archive 2500] ne ""} {shot archive; tour_press Archive 1200}
show_database SCENE
if {[tour_press Log 1500] ne ""} {shot log; tour_press Log 800}

# back to the scene editor (its Save As button is only mapped there) for a dialog: Save As (the entry dialog), answered with Cancel
show_database SCENE
drv_wait 1500
set w [ui_button "Save As"]
if {$w ne ""} {
    after 2500 {shot dialog_save_as; foreach b {Cancel Close} {if {[dialog_press $b]} break}}
    click_widget $w
    drv_wait 4000
}
if {[info exists ::env(ARTIST_THEME_CENSUS)]} {::artist_theme::census_dump}
drv_finish
