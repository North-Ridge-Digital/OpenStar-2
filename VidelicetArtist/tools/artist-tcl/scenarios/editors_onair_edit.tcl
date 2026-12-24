# Session onair_edit: the on-air proof's edit. Scene domestic/Nemo/LDL/Back/Back (the LDL the stack plays): the clock box (container 1/3/2/1/1/1 ClockBackground, an
# inline material, near white at 10 % alpha) is made a clearly visible red through the Material editor: alpha 90, and the green and blue of its ambient, diffuse and
# emission colours 0, typed into the editor's own controls. Then the scene editor's Save writes the scene below the save root; the round script copies it into the
# art stage's writable Back folder, which RenderController loads. Select with ARTIST_STEPS=editors_onair_edit.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/ed_material.tcl
set path "1/3/2/1/1/1"
lassign [open_editor $path MATERIAL MATERIAL_EDIT "Material"] loc ed
if {$loc ne "" && $ed ne ""} {
    set mat "$loc*MATERIAL"
    drv_log "OBSERVED before: [engine "$mat*DATA GET"]"
    set cm [drv_var $ed MATERIAL_EDIT main]
    type_value [drv_var $ed MATERIAL_EDIT alpha] 90
    settle
    drv_check "alpha 90 reached the document" [expr {abs([engine "$mat*ALPHA GET"] - 90.0) < 0.01}] [engine "$mat*ALPHA GET"]
    foreach comp {AMBIENT DIFFUSE EMISSION} {
        press [find_radio $cm toggles $comp]
        drv_wait 400
        set color [drv_var $ed MATERIAL_EDIT color]
        type_value [drv_var $color COLOR_EDIT rgb_g_value] 0
        settle
        type_value [drv_var $color COLOR_EDIT rgb_b_value] 0
        settle
        set got [engine "$mat*$comp GET"]
        drv_check "$comp is red (green and blue 0) in the document" [expr {[lindex $got 0] > 0.5 && abs([lindex $got 1]) < 0.002 && abs([lindex $got 2]) < 0.002}] $got
    }
    drv_log "OBSERVED after: [engine "$mat*DATA GET"]"
    drv_shot onair_edit_red
    drv_check "the scene editor's Save wrote the scene" [ui_save] $::save_file
    drv_check "the saved file is not empty" [expr {[file exists $::save_file] && [file size $::save_file] > 1000}] [expr {[file exists $::save_file] ? [file size $::save_file] : 0}]
}
drv_finish
