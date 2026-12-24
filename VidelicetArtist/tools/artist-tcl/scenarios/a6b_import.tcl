# A6b scenario 3: the Import view (import.itk) with files the scenario writes itself into <save root>\import (hand built per the file format: nothing is downloaded, no Vizrt file):
#  a TGA with a varying alpha channel, a TGA with a constant alpha, a damaged TGA, an OBJ, a 3DS, two VRML files (2.0 and 1.0), a text file.
#  1. the list names the files the engine calls importable (MAIN IS_IMPORTABLE) with the right pool, in the order import.itk sorts them;
#  2. the pool toggles (Scenes, Geometries, Images) hide and show their rows;
#  3. the TGA files are imported into an Image folder: Peak_Image (type 5) and .icon below the save root, the picture types RGBA / RGB (the alpha rule of PICTURE::import), the size;
#     the damaged one is an error in the Log;
#  4. Preview shows the thumbnail (IMAGE PREVIEW writes the icon below the save root and the editor loads it);
#  5. what stops: the OBJ / 3DS / VRML importers answer the explicit "not reconstructed" error, nothing is written; the FTP mode is an explicit stop.
# Needs a6_lib.tcl, a6_helpers.tcl and a6b_lib.tcl.

proc write_binary {file data} {
    file mkdir [file dirname $file]
    set f [open $file wb]
    puts -nonewline $f $data
    close $f
}
# a 4 x 2 TGA, type 2, origin bottom left; bits 32 (alpha varies with x unless flat_alpha >= 0) or 24; pixel (x, row from the bottom) = (5 + 17 * top_row + 7 * x + 3 * c)
proc make_tga {bits {flat_alpha -1}} {
    set data [binary format c3 [list 0 0 2]]
    append data [binary format c5 [list 0 0 0 0 0]]       ;# colormap spec
    append data [binary format s4 [list 0 0 4 2]]         ;# x origin, y origin, width, height
    append data [binary format c2 [list $bits [expr {$bits == 32 ? 8 : 0}]]]
    for {set y 0} {$y < 2} {incr y} {
        for {set x 0} {$x < 4} {incr x} {
            set top_row [expr {1 - $y}]
            foreach c {2 1 0} {append data [binary format c [expr {5 + 17 * $top_row + 7 * $x + 3 * $c}]]}
            if {$bits == 32} {append data [binary format c [expr {$flat_alpha >= 0 ? $flat_alpha : 64 + 48 * $x}]]}
        }
    }
    return $data
}

section "import: the files" {
    set ::imp_dir [file join $::env(ARTIST_SAVE_ROOT) import]
    file mkdir $::imp_dir
    write_binary [file join $::imp_dir uitga.tga] [make_tga 32]
    write_binary [file join $::imp_dir uitga_flat.tga] [make_tga 32 200]
    write_binary [file join $::imp_dir uitga_bad.tga] "not a targa file"
    write_binary [file join $::imp_dir ui_cube.obj] "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n"
    write_binary [file join $::imp_dir ui_thing.3ds] [binary format sI 19789 6]
    write_binary [file join $::imp_dir ui_world.wrl] "#VRML V2.0 utf8\nGroup { }\n"
    write_binary [file join $::imp_dir ui_old.wrl] "#VRML V1.0 ascii\n"
    write_binary [file join $::imp_dir notes.txt] "not importable"
    drv_check "the scratch import directory holds 8 files" [expr {[llength [glob -directory $::imp_dir *]] == 8}] [glob -tails -directory $::imp_dir *]
}

section "import: an Image folder to import into" {
    set pool IMAGE
    set m [show_database $pool]
    set dl [mgr_dirlist $m]
    goto_folder $m $pool ""
    answer_dialog 1500 Ok A6bImages
    click_widget [$dl get_add]
    drv_wait 2500
    goto_folder $m $pool A6bImages
    drv_check "IMAGE: the folder A6bImages is selected" [expr {[$dl get_current] eq "IMAGE*A6bImages"}] [$dl get_current]
}

section "import: the list" {
    click_widget [app_button IMPORT]
    drv_wait 2500
    set ::imp [drv_obj IMPORT]
    $::imp recompute $::imp_dir
    drv_wait 4000
    set ::fl [drv_var $::imp IMPORT file_list]
    proc imp_rows {} {
        set rows {}
        foreach i [$::fl info children] {lappend rows [list $i [$::fl item cget $i 0 -text] [$::fl item cget $i 1 -text] [$::fl item cget $i 2 -text]]}
        return $rows
    }
    set rows [imp_rows]
    drv_log "import list: $rows"
    # import.itk sorts by `<POOL>:<name>` (the pool code, not the label), the labels are the pool names of the UI
    set files [lmap r $rows {lindex $r 3}]
    drv_check "the list holds the importable files in import.itk's order" [expr {$files eq {ui_cube.obj ui_thing.3ds uitga.tga uitga_bad.tga uitga_flat.tga ui_world.wrl}}] $files
    set types [lmap r $rows {lindex $r 1}]
    drv_check "types: two objects, three images, one scene" [expr {[lsort $types] eq [lsort {Object Object Image Image Image Scene}]}] $types
    foreach r $rows {
        set f [lindex $r 3]
        set name [lindex $r 2]
        set want [switch -glob -- $f {*.obj - *.3ds {file rootname $f} *.tga {set f} *.wrl {file rootname $f}}]
        drv_check "the object name of $f" [expr {$name eq $want}] "<$name> wanted <$want>"
    }
    drv_check "the text file and the VRML 1.0 file are not listed" [expr {[lsearch $files notes.txt] < 0 && [lsearch $files ui_old.wrl] < 0}] $files
    # toggles: the Scenes button hides the scene row, the Geometries button the object rows
    set tb "[drv_var $::imp IMPORT main].frame.top.toggle_box"
    click_widget "$tb.scene"
    drv_wait 2500
    drv_check "Scenes off hides the scene row" [expr {[llength [imp_rows]] == 5 && [lsearch [lmap r [imp_rows] {lindex $r 1}] Scene] < 0}] [llength [imp_rows]]
    click_widget "$tb.geom"
    drv_wait 2500
    drv_check "Geometries off hides the object rows" [expr {[llength [imp_rows]] == 3}] [llength [imp_rows]]
    click_widget "$tb.scene"
    click_widget "$tb.geom"
    drv_wait 2500
    drv_check "both on again: 6 rows" [expr {[llength [imp_rows]] == 6}] [llength [imp_rows]]
    drv_shot a6b_import_list
}

proc imp_row_of {file} {
    foreach r [imp_rows] {if {[lindex $r 3] eq $file} {return [lindex $r 0]}}
    return ""
}
proc imp_select_and_press {file} {
    set row [imp_row_of $file]
    if {$row eq ""} {return 0}
    lassign [tree_row_point $::fl $row] rx ry
    drv_click $::fl $rx $ry
    drv_wait 800
    set ib [find_button [drv_var $::imp IMPORT main] Import]
    click_widget $ib
    return 1
}

section "import: TGA files into the Image database" {
    set sdir [save_dir IMAGE]
    drv_check "uitga.tga: selected and Import pressed" [imp_select_and_press uitga.tga] ""
    drv_wait 6000
    set peak [file join $sdir A6bImages uitga.peak]
    drv_check "the Peak_Image is below the save root" [file exists $peak] $peak
    if {[file exists $peak]} {drv_check "it is a Peak_Image (type 5)" [expr {[peak_kind $peak] eq {5 Peak_Image}}] [peak_kind $peak]}
    set icon [read_icon_file [file join $sdir A6bImages uitga.icon]]
    drv_check "its icon is a 64 x 64 P6 file" [expr {[llength $icon] == 3 && [lindex $icon 0] == 64 && [lindex $icon 1] == 64 && [string length [lindex $icon 2]] == 64 * 64 * 3}] [lrange $icon 0 1]
    drv_check "the engine lists it" [expr {[engine "IMAGE*A6bImages GET"] eq "IMAGE*A6bImages/uitga"}] [engine "IMAGE*A6bImages GET"]
    drv_check "LOAD answers 1" [expr {[engine "IMAGE*A6bImages/uitga LOAD"] eq "1"}]
    drv_check "its size is 4 2" [expr {[engine "IMAGE*A6bImages/uitga*SIZE GET"] eq "4 2"}] [engine "IMAGE*A6bImages/uitga*SIZE GET"]
    drv_check "its type is RGBA (the alpha varies)" [expr {[engine "IMAGE*A6bImages/uitga*TYPE GET"] eq "RGBA"}] [engine "IMAGE*A6bImages/uitga*TYPE GET"]
    drv_check "uitga_flat.tga: selected and Import pressed" [imp_select_and_press uitga_flat.tga] ""
    drv_wait 6000
    drv_check "the constant alpha is not kept: the picture is RGB" [expr {[engine "IMAGE*A6bImages/uitga_flat LOAD"] eq "1" && [engine "IMAGE*A6bImages/uitga_flat*TYPE GET"] eq "RGB"}] [engine "IMAGE*A6bImages/uitga_flat*TYPE GET"]
    set before [files_under $sdir]
    drv_check "uitga_bad.tga: selected and Import pressed" [imp_select_and_press uitga_bad.tga] ""
    drv_wait 5000
    drv_check "the damaged TGA wrote nothing" [expr {[files_under $sdir] eq $before}] [files_under $sdir]
    drv_check "the engine answered the damaged TGA with an error" [string match "ERROR*" [drv_ask "IMAGE*A6bImages IMPORT \"[file join $::imp_dir uitga_bad.tga]\""]]
}

section "import: Preview" {
    set row [imp_row_of uitga.tga]
    lassign [tree_row_point $::fl $row] rx ry
    drv_click $::fl $rx $ry
    drv_wait 1000
    set frame [drv_var $::imp IMPORT image_import_frame]
    drv_check "selecting an image shows the preview frame" [expr {[winfo exists $frame] && [winfo ismapped $frame]}] $frame
    set pb [find_button $frame Preview]
    click_widget $pb
    drv_wait 4000
    set prev [file join $::env(ARTIST_SAVE_ROOT) tmp preview.icon]
    drv_check "IMAGE PREVIEW wrote the thumbnail below the save root" [file exists $prev] $prev
    set icon [read_icon_file $prev]
    drv_check "it is a 64 x 64 P6 file" [expr {[llength $icon] == 3 && [lindex $icon 0] == 64 && [lindex $icon 1] == 64}] [lrange $icon 0 1]
    drv_check "the editor loaded it into PREVIEW_IMAGE" [expr {[image width PREVIEW_IMAGE] == 64 && [image height PREVIEW_IMAGE] == 64}] "[image width PREVIEW_IMAGE] x [image height PREVIEW_IMAGE]"
    # the thumbnail equals the icon the import wrote (the same picture)
    drv_check "and it is the icon the import wrote" [same_file $prev [file join [save_dir IMAGE] A6bImages uitga.icon]]
    # a file that does not exist: stock answers "preview failed" (integ/runs/cfgimp2-viz)
    set a [drv_ask "IMAGE PREVIEW \"[file join [unit_data] image nothing.tif]\""]
    drv_check "a missing file: preview failed" [string match "ERROR*preview failed*" $a] [string range $a 0 160]
    drv_shot a6b_import_preview
}

section "import: what stops" {
    foreach {file pool importer} {ui_cube.obj GEOM import_geometry ui_thing.3ds GEOM import_geometry ui_world.wrl SCENE vrml_load} {
        set before [list [files_under [save_dir GEOM]] [files_under [save_dir SCENE]]]
        imp_select_and_press $file
        drv_wait 3000
        # the Import editor sends the file name unquoted for every pool but IMAGE (import.itk `import`)
        set a [drv_ask "$pool IMPORT [file join $::imp_dir $file]"]
        drv_check "$file: the importer is an explicit stop naming $importer" [expr {[string match "ERROR*not reconstructed*" $a] && [string match "*$importer*" $a]}] [string range $a 0 200]
        drv_check "$file: nothing was written" [expr {[list [files_under [save_dir GEOM]] [files_under [save_dir SCENE]]] eq $before}]
    }
    set a [drv_ask "SCENE IMPORT [file join $::imp_dir ui_old.wrl]"]
    drv_check "a VRML 1.0 file is not importable" [string match "ERROR*file is not importable*" $a] [string range $a 0 160]
    set a [drv_ask "MAIN IS_IMPORTABLE [file join [unit_data] image]"]
    # stock answers a directory of the pool with nothing (integ/runs/cfgimp2-viz): not importable, no error
    drv_check "a directory of the unit's pool is not importable (empty answer)" [expr {[string trim $a] eq ""}] [string range $a 0 160]
    # the FTP mode: the Disk / FTP buttons; the FTP listing needs a network (MAIN FTP is not reconstructed)
    set ftp "[drv_var $::imp IMPORT main].frame.top.ftp"
    click_widget $ftp
    drv_wait 1500
    set a [drv_ask "MAIN FTP \"ftp://localhost/\""]
    drv_check "MAIN FTP is an explicit stop" [string match "ERROR*not reconstructed*" $a] [string range $a 0 160]
    click_widget "[drv_var $::imp IMPORT main].frame.top.date"
    drv_wait 1500
}
