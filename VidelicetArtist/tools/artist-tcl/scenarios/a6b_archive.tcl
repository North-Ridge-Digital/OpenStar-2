# A6b scenario 2: the Archive view (archive_editor.itk, ARCHIVE commands) and the archive part of the Import view (import.itk), Tk events only.
#  A. a scene of the unit (domestic/Azul/Main/BeachForecast) is dragged from the Scene database onto the Archive editor: the lists are the scene and what it refers to
#     (counts from the C++ walker tests/recon/archive_corpus.cpp, which builds the reference lists with peak::parse_tags: 1 scene, 1 geometry, 5 fonts, 14 images, 3 files);
#     every listed object exists in the unit's pool;
#  B. the editor's Save button stores <data root>/archive/UiArc: the file is below <save root>\archive (never in the unit), starts with the Peak_Archive header, has the size
#     archive_corpus reports (8,356,446 bytes); a second Save asks whether to replace (No keeps the file, Yes replaces it with the same bytes);
#  C. Remove All empties the lists;
#  D. the Import editor is pointed at <save root>\archive: the archive row lists its 24 entries, selecting the row selects them, Import sends ARCHIVE IMPORT, the replace questions are
#     answered with Always, and every imported .peak / .icon / .asset below the save root is the unit's file byte for byte (a round trip into the scratch pool);
#  E. the editor's trash (a dragged entry) and its Remove button.
# Needs a6_lib.tcl, a6_helpers.tcl and a6b_lib.tcl.

# the scene of the i2xD unit; on an i2 SD unit (no BeachForecast) domesticSD/Azul/Main/AirQualityForecast, whose lists and archive size archive_corpus reported
# 2026-12-18 with the HD configuration copy the sessions run on (17 entries: 0 geom, 6 font, 7 image, 3 files; 6,253,768 bytes)
set ::arch_scene domestic/Azul/Main/BeachForecast
set ::arch_expected {SCENE 1 GEOM 1 FONT 5 IMAGE 14 MATERIAL 0 RESOURCES 3}
set ::arch_size 8356446
set ::arch_files_written 3
# the IntelliStar 2 HD unit copy (G:\i2cards\intellistar2hd, its own VIZ.cfg / *.dp copy): the same BeachForecast lists, but archive_corpus 2026-12-18
# (pool data, cfg-i2hd) reports 24 entries, 7,472,682 bytes and resources_not_found=3 (its configuration does not find the three files)
if {[info exists ::env(ARTIST_UNIT_CFG)] && [string match -nocase "*intellistar2hd*" $::env(ARTIST_UNIT_CFG)]} {
    set ::arch_size 7472682
    set ::arch_files_written 0
}
if {![file exists [file join [pool_data_dir SCENE] {*}[split $::arch_scene /]].peak]} {
    set ::arch_scene domesticSD/Azul/Main/AirQualityForecast
    set ::arch_expected {SCENE 1 GEOM 0 FONT 6 IMAGE 7 MATERIAL 0 RESOURCES 3}
    set ::arch_size 6253768
    set ::arch_files_written 0   ;# archive_corpus: resources_not_found=3, the three files the scene names are not on the unit
    # on the SD unit's own VIZ.cfg (no ARTIST_CONFIG_DIR) the three resource files are found: archive_corpus 2026-12-18 with the unit's configuration directory
    # reports the same 17 entries, 6,591,001 bytes, resources_not_found=0
    if {![info exists ::env(ARTIST_CONFIG_DIR)] || $::env(ARTIST_CONFIG_DIR) eq ""} {
        set ::arch_size 6591001
        set ::arch_files_written 3
    }
}
# the archive's entries: the sum of the lists
set ::arch_entries 0
foreach {kind n} $::arch_expected {incr ::arch_entries $n}

# answer every modal dialog during the next `ms` with the first of the buttons in `prefs` that the dialog has
proc answer_dialogs_pref {ms prefs} {
    set ::dlg_deadline [expr {[clock milliseconds] + $ms}]
    set ::dlg_prefs $prefs
    set ::dialog_seen {}
    after 300 dlg_poll_pref
}
proc dlg_poll_pref {} {
    if {[clock milliseconds] > $::dlg_deadline} return
    if {[llength [dialog_buttons]] > 0} {
        lappend ::dialog_seen {*}[dialog_texts]
        foreach want $::dlg_prefs {if {[dialog_press $want]} break}
    }
    after 300 dlg_poll_pref
}

proc archive_editor {} {return [drv_obj ARCHIVE_EDITOR]}
proc archive_main {} {return [drv_var [archive_editor] ARCHIVE_EDITOR main]}
proc archive_list {} {return [drv_var [archive_editor] ARCHIVE_EDITOR entry_list]}
# the number in the text of a pool button of the editor ("Scenes 1")
proc archive_count {pool} {
    set w "[archive_main].top.x$pool"
    if {![winfo exists $w]} {return -1}
    if {[regexp {([0-9]+)$} [$w cget -text] -> n]} {return $n}
    return -1
}
proc archive_counts {} {
    set out {}
    foreach pool {SCENE GEOM FONT IMAGE MATERIAL RESOURCES} {lappend out $pool [archive_count $pool]}
    return $out
}
proc engine_archive {pool} {return [engine "ARCHIVE*$pool GET"]}

section "archive: add a scene by drag and drop" {
    set pool SCENE
    set m [show_database $pool]
    drv_check "the Scene database is on screen" [expr {$m ne ""}] $m
    set rel [file dirname $::arch_scene]
    set name [file tail $::arch_scene]
    goto_folder $m $pool $rel
    press_toggle $m detail
    set names [names_in $m]
    set idx [lsearch -exact $names $name]
    drv_check "the scene is listed in its folder" [expr {$idx >= 0}] "$name of [llength $names]"
    set ::unit_scene [file join [pool_data_dir SCENE] {*}[split $::arch_scene /]].peak
    drv_check "the unit has the scene file" [file exists $::unit_scene] $::unit_scene
    press_toggle $m symbol
    # the Archive button appears at the bottom right of the application window while a database is shown
    set ab [find_check . Archive]
    drv_check "the Archive check button exists" [expr {$ab ne ""}] $ab
    if {$ab ne "" && [button_var $ab] == 0} {click_widget $ab; drv_wait 1500}
    drv_check "the Archive editor is on screen" [expr {[archive_editor] ne "" && [winfo ismapped [archive_main]]}] [archive_editor]
    drv_check "nothing is in the archive lists yet" [expr {[archive_counts] eq {SCENE 0 GEOM 0 FONT 0 IMAGE 0 MATERIAL 0 RESOURCES 0}}] [archive_counts]
    set tl [mgr_tlist $m]
    set cell [tlist_cell $tl $idx]
    drv_drag $tl [lindex $cell 0] [lindex $cell 1] [archive_list] 60 40
    drv_wait 6000
    drv_check "the scene and its references are in the lists" [expr {[archive_counts] eq $::arch_expected}] "[archive_counts] wanted $::arch_expected"
    drv_check "the engine's ARCHIVE*SCENE GET names the scene" [expr {[engine_archive SCENE] eq "SCENE*$::arch_scene"}] [engine_archive SCENE]
    # every listed object exists in the unit's pool (independent reader: the file system)
    foreach {kind dir} {GEOM geom FONT font IMAGE image} {
        foreach loc [engine_archive $kind] {
            set rel [string range $loc [expr {[string first * $loc] + 1}] end]
            drv_check "listed [string tolower $kind] $rel exists in the unit's pool" [file exists [file join [pool_data_dir $kind] {*}[split $rel /]].peak] $loc
        }
    }
    # the editor shows the scene: the group and the name in the text of the list entry
    drv_check "the list entry shows Group and Name" [expr {[llength [[archive_list] info children]] == 1 && [string match "*Name: $name*" [[archive_list] entrycget [lindex [[archive_list] info children] 0] -text]]}] [[archive_list] info children]
    foreach kind {GEOM FONT IMAGE RESOURCES} {
        click_widget "[archive_main].top.x$kind"
        drv_wait 800
        set shown [llength [[archive_list] info children]]
        drv_check "the $kind button shows its [dict get $::arch_expected $kind] entries" [expr {$shown == [dict get $::arch_expected $kind]}] $shown
    }
    click_widget "[archive_main].top.xSCENE"
    drv_wait 500
    drv_shot a6b_archive_lists
}

section "archive: Save stores the archive" {
    set main [archive_main]
    set entry "$main.store.entry"
    set save "$main.store.store"
    set eva [file join $::env(ARTIST_SAVE_ROOT) archive UiArc.eva]
    drv_check "no archive exists yet" [expr {![file exists $eva]}] $eva
    # Save without a name: the editor's own message
    answer_dialogs_pref 6000 {OK Ok}
    click_widget $save
    drv_wait 3000
    drv_check "Save without a name is answered by the editor" [expr {[lsearch -glob $::dialog_seen "*No Archive Name*"] >= 0}] $::dialog_seen
    $entry delete 0 end
    $entry insert 0 UiArc
    answer_dialogs_pref 20000 {OK Ok}
    click_widget $save
    drv_wait 12000
    drv_check "the Save dialog named the archive file" [expr {[lsearch -glob $::dialog_seen "*Archive file *UiArc.eva created*"] >= 0}] $::dialog_seen
    drv_check "UiArc.eva is below the save root's archive directory" [file exists $eva] $eva
    if {[file exists $eva]} {
        drv_check "the archive has the size archive_corpus reports" [expr {[file size $eva] == $::arch_size}] [file size $eva]
        set head [string range [read_binary $eva] 0 35]
        drv_check "its header names a Peak_Archive" [string match "*Peak_Archive*" $head] [string map {\x00 .} $head]
        drv_check "its header starts with the Peak magic 0x07CE0001 (little endian 01 00 ce 07)" [expr {[binary encode hex [string range $head 0 3]] eq "0100ce07"}] [binary encode hex [string range $head 0 3]]
    }
    drv_check "the editor cleared the name entry" [expr {[$entry get] eq ""}] [$entry get]
    # nothing was written into the unit
    drv_check "no .eva below the unit's data directory" [expr {[glob -nocomplain -directory [file join [unit_data] archive] *.eva] eq {}}]
    # a second Save under the same name: the question, No keeps the file
    set before [read_binary $eva]
    $entry insert 0 UiArc
    answer_dialogs_pref 20000 {No}
    click_widget $save
    drv_wait 8000
    drv_check "the second Save asks whether to replace" [expr {[lsearch -glob $::dialog_seen "*already exists*"] >= 0}] $::dialog_seen
    drv_check "No keeps the archive as it was" [expr {[read_binary $eva] eq $before}]
    $entry delete 0 end
    $entry insert 0 UiArc
    answer_dialogs_pref 30000 {Yes OK Ok}
    click_widget $save
    drv_wait 16000
    drv_check "Yes replaces it" [expr {[lsearch -glob $::dialog_seen "*already exists*"] >= 0 && [file exists $eva]}] $::dialog_seen
    drv_check "the replaced archive has the same bytes (nothing changed in between)" [expr {[read_binary $eva] eq $before}]
}

section "archive: Remove All" {
    set main [archive_main]
    answer_dialogs_pref 5000 {OK Ok}
    click_widget "$main.buttons.remove_all"
    drv_wait 1500
    drv_check "Remove All empties every list" [expr {[archive_counts] eq {SCENE 0 GEOM 0 FONT 0 IMAGE 0 MATERIAL 0 RESOURCES 0}}] [archive_counts]
    drv_check "the engine's lists are empty" [expr {[engine_archive SCENE] eq "" && [engine_archive IMAGE] eq ""}]
    set a [engine "ARCHIVE STORE \"./data/archive/Nothing\""]
    drv_check "STORE with empty lists is the engine's error" [string match "ERROR*no Object*" $a] [string range $a 0 120]
}

section "archive: import the archive back through the Import view" {
    set eva [file join $::env(ARTIST_SAVE_ROOT) archive UiArc.eva]
    set arch_dir [file dirname $eva]
    set b [app_button IMPORT]
    click_widget $b
    drv_wait 2500
    set imp [drv_obj IMPORT]
    drv_check "the Import editor exists" [expr {$imp ne ""}] $imp
    $imp recompute $arch_dir
    drv_wait 4000
    set fl [drv_var $imp IMPORT file_list]
    set rows {}
    foreach i [$fl info children] {lappend rows [list $i [$fl item cget $i 0 -text] [$fl item cget $i 2 -text]]}
    drv_check "the list holds the archive row" [expr {[llength $rows] == 1 && [lindex $rows 0 2] eq "UiArc.eva"}] $rows
    set arow [lindex [$fl info children] 0]
    set kids [$fl info children $arow]
    drv_check "the archive is expanded to its $::arch_entries entries ($::arch_expected)" [expr {[llength $kids] == $::arch_entries}] [llength $kids]
    set types {}
    foreach k $kids {lappend types [$fl item cget $k 0 -text]}
    drv_check "the entry types are the lists' types" [expr {[llength [lsearch -all $types Resource]] == [dict get $::arch_expected RESOURCES]}] [lsort -unique $types]
    # a click on the archive row selects all its entries (browse_tree)
    lassign [tree_row_point $fl $arow] rx ry
    drv_click $fl $rx $ry
    drv_wait 800
    drv_check "selecting the archive selects its $::arch_entries entries" [expr {[llength [$fl info selection]] == $::arch_entries + 1}] [llength [$fl info selection]]
    set ib [find_button [drv_var $imp IMPORT main] Import]
    answer_dialogs_pref 120000 {Always Yes OK Ok}
    click_widget $ib
    drv_wait 25000
    drv_log "dialogs seen: [lsort -unique $::dialog_seen]"
    drv_check "the replace question was asked (the pool has the objects)" [expr {[llength $::dialog_seen] > 0}] [lindex $::dialog_seen 0]
    # every file below the save root's object directories is the unit's file, byte for byte
    set total 0; set bad {}
    foreach {kind dir} {SCENE scene GEOM geom FONT font IMAGE image MATERIAL material} {
        set root [file join $::env(ARTIST_SAVE_ROOT) $dir]
        foreach f [files_under $root] {
            incr total
            if {![same_file [file join $root $f] [file join [pool_data_dir $kind] $f]]} {lappend bad "$dir/$f"}
        }
    }
    drv_check "objects were written below the save root (scene, geometry, fonts, images with their icons)" [expr {$total >= $::arch_entries - [dict get $::arch_expected RESOURCES]}] $total
    drv_check "all $total imported files equal the unit's files byte for byte" [expr {[llength $bad] == 0}] [lrange $bad 0 5]
    foreach {kind dir} {SCENE scene GEOM geom} {
        if {[dict get $::arch_expected $kind] == 0} continue
        drv_check "the scene's [string tolower $kind] .peak was imported" [expr {[llength [glob -nocomplain -directory [file join $::env(ARTIST_SAVE_ROOT) $dir] -types f *]] + [llength [files_under [file join $::env(ARTIST_SAVE_ROOT) $dir]]] > 0}]
    }
    drv_check "the unit's own scene is untouched" [file exists $::unit_scene]
    set resources [files_under [file join $::env(ARTIST_SAVE_ROOT) resources]]
    drv_check "the $::arch_files_written files of the archive were written below <save root>\\resources" [expr {[llength $resources] == $::arch_files_written}] $resources
    drv_shot a6b_archive_import
}

section "archive: the trash and the Remove button of the editor" {
    set pool SCENE
    click_widget [app_button $pool]
    drv_wait 1500
    set m [pool_manager_of $pool]
    set rel [file dirname $::arch_scene]
    set name [file tail $::arch_scene]
    goto_folder $m $pool $rel
    press_toggle $m detail
    set idx [lsearch -exact [names_in $m] $name]
    press_toggle $m symbol
    set ab [find_check . Archive]
    if {$ab ne "" && [button_var $ab] == 0} {click_widget $ab; drv_wait 1500}
    set tl [mgr_tlist $m]
    set cell [tlist_cell $tl $idx]
    drv_drag $tl [lindex $cell 0] [lindex $cell 1] [archive_list] 60 40
    drv_wait 6000
    drv_check "the scene was added again" [expr {[archive_counts] eq $::arch_expected}] [archive_counts]
    # drag the first image entry onto the editor's trash
    click_widget "[archive_main].top.xIMAGE"
    drv_wait 800
    set al [archive_list]
    set first [lindex [$al info children] 0]
    drv_check "the Images list has entries" [expr {$first ne ""}] [llength [$al info children]]
    set gone $first
    set bbox [$al info bbox $first]
    drv_drag $al 20 [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}] "[archive_main].buttons.delete" 6 6
    drv_wait 2000
    drv_check "the dragged image left the list" [expr {[archive_count IMAGE] == [dict get $::arch_expected IMAGE] - 1 && [lsearch -exact [engine_archive IMAGE] $gone] < 0}] "[archive_count IMAGE] [lsearch -exact [engine_archive IMAGE] $gone]"
    # the Remove button removes the whole list of the pool that is shown
    click_widget "[archive_main].buttons.remove"
    drv_wait 1500
    drv_check "the Remove button emptied the Images list" [expr {[archive_count IMAGE] == 0 && [archive_count SCENE] == 1}] [archive_counts]
    drv_shot a6b_archive_end
}
