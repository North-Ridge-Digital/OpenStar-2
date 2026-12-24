# A6a scenario 5: an image import through the original Import editor into the Image database. The unit's pool holds the pair Weekend_Proj_Fcast_HD_1.tif -> .peak / .icon (the TIFF was
# imported by the original engine): the TIFF is COPIED into <save root>\import (a scratch folder; the unit is only read), the Import editor is pointed at that folder (the directory
# widget's own `recompute <dir>`; no drive is browsed), the TIFF row is selected and the Import button pressed: `IMAGE*<folder> IMPORT "<file>"`. The saved Peak_Image and its icon are compared
# with the original engine's files. Tk events only. Needs a6_lib.tcl and a6_helpers.tcl.

section "image import" {
    set pool IMAGE
    set unit_image [file join [unit_data] image domesticAds EnhancedTags BACKGROUNDS]
    set tif [file join $unit_image Weekend_Proj_Fcast_HD_1.tif]
    set original [file join $unit_image Weekend_Proj_Fcast_HD_1.peak]
    set original_icon [file join $unit_image Weekend_Proj_Fcast_HD_1.icon]
    drv_check "the unit has the TIFF and the original engine's import of it" [expr {[file exists $tif] && [file exists $original] && [file exists $original_icon]}] $tif
    set import_dir [file join $::env(ARTIST_SAVE_ROOT) import]
    file mkdir $import_dir
    file copy -force $tif [file join $import_dir [file tail $tif]]
    drv_check "the TIFF was copied into the scratch import folder" [file exists [file join $import_dir Weekend_Proj_Fcast_HD_1.tif]]
    # the Image database: a folder to import into (the folder the manager shows is the import target: current_import_path(IMAGE))
    set m [show_database $pool]
    set dl [mgr_dirlist $m]
    goto_folder $m $pool ""
    answer_dialog 1500 Ok A6Images
    click_widget [$dl get_add]
    drv_wait 2500
    goto_folder $m $pool A6Images
    drv_check "IMAGE: the folder A6Images is selected" [expr {[$dl get_current] eq "IMAGE*A6Images"}] [$dl get_current]
    # the Import editor
    set b [app_button IMPORT]
    drv_check "the Import application button exists" [expr {$b ne ""}] $b
    click_widget $b
    drv_wait 2500
    set imp [drv_obj IMPORT]
    drv_check "the Import editor exists" [expr {$imp ne ""}] $imp
    $imp recompute $import_dir
    drv_wait 4000
    set fl [drv_var $imp IMPORT file_list]
    set rows {}
    foreach i [$fl info children] {lappend rows [list $i [$fl item cget $i 0 -text] [$fl item cget $i 1 -text] [$fl item cget $i 2 -text]]}
    drv_log "import list: $rows"
    set row ""
    foreach r $rows {if {[string match "*Weekend_Proj_Fcast_HD_1.tif" [lindex $r 3]]} {set row [lindex $r 0]}}
    drv_check "the Import editor lists the TIFF as an IMAGE" [expr {$row ne "" && [string toupper [lindex [lsearch -inline -index 0 $rows $row] 1]] eq "IMAGE"}] $rows
    if {$row ne ""} {
        # a click on the row (the Import button is enabled by the list's browse command, not by a selection made in code)
        lassign [tree_row_point $fl $row] rx ry
        drv_click $fl $rx $ry
        drv_wait 800
        answer_dialogs 15000 ""
        set ib [find_button [drv_var $imp IMPORT main] Import]
        drv_log "OBSERVED import: selection <[$fl info selection]>, Import button <$ib> state <[expr {$ib ne "" ? [$ib cget -state] : "-"}]> mapped <[expr {$ib ne "" ? [winfo ismapped $ib] : "-"}]>"
        click_widget $ib
        drv_wait 9000
        set made [file join [save_dir $pool] A6Images Weekend_Proj_Fcast_HD_1.peak]
        drv_check "the import wrote the Peak_Image below the save root" [file exists $made] $made
        if {[file exists $made]} {
            drv_check "it is a Peak_Image (type 5)" [expr {[peak_kind $made] eq {5 Peak_Image}}] [peak_kind $made]
            set a [read_binary $made]
            set o [read_binary $original]
            set header_different 0
            for {set i 0} {$i < 36} {incr i} {if {[string index $a $i] ne [string index $o $i]} {incr header_different}}
            drv_check "its bytes after the 36 byte header are the original engine's (a 6 MB file)" [expr {[string length $a] == [string length $o] && [string range $a 36 end] eq [string range $o 36 end]}] "ours [string length $a] original [string length $o]"
            drv_check "only the stack residue byte of the header differs ($header_different of 36)" [expr {$header_different <= 1}] $header_different
            drv_check "the icon is the original engine's (12,301 bytes)" [same_file [file join [save_dir $pool] A6Images Weekend_Proj_Fcast_HD_1.icon] $original_icon]
        }
        drv_check "the engine lists the new image" [expr {[engine "IMAGE*A6Images GET"] eq "IMAGE*A6Images/Weekend_Proj_Fcast_HD_1"}] [engine "IMAGE*A6Images GET"]
        # back to the database: the list shows it
        click_widget [app_button IMAGE]
        drv_wait 2500
        goto_folder $m $pool A6Images
        press_toggle $m detail
        drv_check "the Image database's Detail view lists the imported image" [expr {[names_in $m] eq {Weekend_Proj_Fcast_HD_1}}] [names_in $m]
        # the image reads of the loaded object: LOAD, SIZE GET, TYPE GET (the unit's original is 1920 x 1080)
        drv_check "IMAGE LOAD answers 1" [expr {[engine "IMAGE*A6Images/Weekend_Proj_Fcast_HD_1 LOAD"] eq "1"}]
        drv_check "its size is 1920 1080" [expr {[engine "IMAGE*A6Images/Weekend_Proj_Fcast_HD_1*SIZE GET"] eq "1920 1080"}] [engine "IMAGE*A6Images/Weekend_Proj_Fcast_HD_1*SIZE GET"]
        drv_check "its type" [expr {[engine "IMAGE*A6Images/Weekend_Proj_Fcast_HD_1*TYPE GET"] in {RGB RGBA}}] [engine "IMAGE*A6Images/Weekend_Proj_Fcast_HD_1*TYPE GET"]
        engine "IMAGE*A6Images/Weekend_Proj_Fcast_HD_1 CLOSE"
    }
    drv_shot a6_import
}
