# Second half of open_edit.tcl (sourced by it, same variables): the scene was double clicked in the Scene database.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
drv_shot open_edit_2_opened

# ---- step 2: the Scene Tree against the scene file ------------------------------------------------------------------------------------------------------
set tree_cmd [drv_ask "SCENE*$name*TREE GET"]
set engine_rows {}
foreach item $tree_cmd {lappend engine_rows [list [lindex $item 0] [lindex $item 1] [lindex $item 2]]}
set mismatch 0
if {[llength $engine_rows] != [llength $expect]} {set mismatch 1}
foreach row $engine_rows exp $expect {
    if {[lindex $row 0] ne [dict get $exp path] || [lindex $row 2] ne [dict get $exp name]} {set mismatch 1; drv_log "tree row differs: <$row> <$exp>"}
}
drv_check "TREE GET lists the scene file's containers in order" [expr {!$mismatch}] "[llength $engine_rows] rows against [llength $expect]"
set numbers {}
foreach row $engine_rows {dict set numbers [lindex $row 0] [lindex $row 1]}

set tree [drv_obj TREE_EDITOR]
set hlist [drv_var $tree TREE_EDITOR tree_hlist]
set bad 0
foreach e [all_entries $hlist] {
    set want ""
    foreach exp $expect {if {[dict get $exp path] eq $e} {set want [dict get $exp name]}}
    if {[$hlist item cget $e 0 -text] ne $want} {incr bad; drv_log "tree entry $e shows <[$hlist item cget $e 0 -text]> but the file says <$want>"}
}
drv_check "Scene Tree widget shows the file's names" [expr {$bad == 0 && [llength [all_entries $hlist]] > 0}] "[llength [all_entries $hlist]] visible entries"

# ---- step 3: select the container, the editors fill with the file's values -------------------------------------------------------------------------------
set target ""
foreach e [all_entries $hlist] {if {[$hlist item cget $e 0 -text] eq $edit_container} {set target $e}}
drv_check "container $edit_container is in the tree" [expr {$target ne ""}] $target
set target_exp ""
foreach exp $expect {if {[dict get $exp name] eq $edit_container} {set target_exp $exp}}
set tpath [dict get $target_exp path]
set container_loc "SCENE*$name*TREE*#[dict get $numbers $tpath]"
proc entry_point {hlist e slot} {
    set bbox [$hlist info bbox $e]
    return [list [expr {[lindex $bbox 0] + $slot * 34 + 17}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}]]
}
proc click_widget {w} {drv_click $w [expr {[winfo width $w] / 2}] [expr {[winfo height $w] / 2}]}
proc type_value {control value} {
    set entry [$control subwidget entry]
    focus -force $entry
    $entry delete 0 end
    $entry insert 0 $value
    event generate $entry <Return>
    drv_idle
}
set bbox [$hlist info bbox $target]
drv_click $hlist [expr {[lindex $bbox 2] - 6}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
drv_wait 800
drv_check "container selected" [expr {[$hlist info selection] eq $target}] [$hlist info selection]
set properties [drv_ask "$container_loc*PROPERTIES GET"]
drv_log "properties: $properties"
set alpha_slot [lsearch $properties ALPHA]
set trans_slot [lsearch $properties TRANSFORMATION]
drv_check "container has ALPHA and TRANSFORMATION" [expr {$alpha_slot >= 0 && $trans_slot >= 0}] $properties

# the alpha editor
lassign [entry_point $hlist $target [expr {2 + $alpha_slot}]] ax ay
drv_click $hlist $ax $ay
drv_wait 1200
set alpha_editor [drv_obj ALPHA_EDIT]
set alpha_widget [drv_var $alpha_editor ALPHA_EDIT alpha]
set alpha_entry [$alpha_widget subwidget entry]
set expect_alpha [expr {[dict get $target_exp alpha] * 100.0}]
set shown [string trim [$alpha_entry get] " %"]
drv_check "Alpha editor shows the file's alpha" [expr {abs($shown - $expect_alpha) < 0.001}] "widget <$shown> file [format %.3f $expect_alpha]"
drv_shot open_edit_3_alpha_editor

# the transformation editor
lassign [entry_point $hlist $target [expr {2 + $trans_slot}]] tx ty
drv_click $hlist $tx $ty
drv_wait 1200
set transformation_editor [drv_obj TRANSFORMATION_EDITOR]
set pos_x [drv_var $transformation_editor TRANSFORMATION_EDITOR pos_x]
set pos_y [drv_var $transformation_editor TRANSFORMATION_EDITOR pos_y]
set pos_z [drv_var $transformation_editor TRANSFORMATION_EDITOR pos_z]
lassign [dict get $target_exp pos] ex ey ez
set shown_pos [list [$pos_x get] [$pos_y get] [$pos_z get]]
set ok 1
foreach a $shown_pos b [list $ex $ey $ez] {if {abs($a - $b) > 0.001} {set ok 0}}
drv_check "Transformation editor shows the file's position" $ok "widget <$shown_pos> file <$ex $ey $ez>"
drv_shot open_edit_4_transformation_editor

# ---- step 4: save without edits and compare bytes with the pool file ----------------------------------------------------------------------------------
set save_button "[drv_var $objects(SCENE_EDIT) SCENE_EDIT buttons].save"
file delete -force $save_file
click_widget $save_button
drv_check "Save wrote the scene into the save root" [drv_until "\[file exists {$save_file}\]" 15000] $save_file
drv_wait 500
file copy -force $save_file [file rootname $save_file].unedited
set identical [expr {[read_binary $save_file] eq [read_binary $scene_file]}]
drv_check "unedited save is byte-identical to the pool file" $identical "[file size $save_file] bytes against [file size $scene_file]"

# ---- step 5: edit alpha and position in the editors, read the engine back ------------------------------------------------------------------------------
lassign [entry_point $hlist $target [expr {2 + $alpha_slot}]] ax ay
drv_click $hlist $ax $ay
drv_wait 800
type_value $alpha_widget 50
drv_wait 1600
set read [drv_ask "$container_loc*ALPHA*ALPHA GET"]
drv_check "alpha edit reached the document (engine readback)" [expr {abs($read - 50.0) < 0.0001}] $read
drv_shot open_edit_5_alpha_edited

lassign [entry_point $hlist $target [expr {2 + $trans_slot}]] tx ty
drv_click $hlist $tx $ty
drv_wait 800
type_value $pos_x 12.5
drv_wait 1600
set read [drv_ask "$container_loc*TRANSFORMATION*POSITION GET"]
drv_check "position edit reached the document (engine readback)" [expr {abs([lindex $read 0] - 12.5) < 0.0001 && abs([lindex $read 1] - $ey) < 0.0001}] $read

# ---- step 6: undo from the UI (button), redo ------------------------------------------------------------------------------------------------------------
set undo_button [drv_var $objects(SCENE_EDIT) SCENE_EDIT undo_button]
set redo_button [drv_var $objects(SCENE_EDIT) SCENE_EDIT redo_button]
drv_check "undo is enabled after two edits" [expr {[$undo_button cget -state] eq "normal"}] [$undo_button cget -state]
click_widget $undo_button
drv_wait 1500
set read [drv_ask "$container_loc*TRANSFORMATION*POSITION GET"]
drv_check "UI undo restored the position" [expr {abs([lindex $read 0] - $ex) < 0.0001}] $read
set widget_x [$pos_x get]
drv_check "Transformation editor widget shows the restored position after the UI undo" [expr {abs($widget_x - $ex) < 0.0001}] "widget <$widget_x> file <$ex>"
click_widget $undo_button
drv_wait 1500
set read [drv_ask "$container_loc*ALPHA*ALPHA GET"]
drv_check "second UI undo restored the alpha" [expr {abs($read - $expect_alpha) < 0.001}] $read
set widget_alpha [string trim [$alpha_entry get] " %"]
# observation, not a check: the Alpha editor is not the property on screen (the Transformation editor replaced it) and CONTAINER_EDITOR::commands ALPHA only recomputes
# the property that is shown (container_editor.itk, `if { $property_var($this) == $command }`)
drv_log "OBSERVED alpha editor widget right after the second UI undo: <$widget_alpha> (file alpha [format %.3f $expect_alpha]; stale = [expr {abs($widget_alpha - $expect_alpha) >= 0.001}])"
drv_shot open_edit_6_undone
# selecting the Alpha editor again refills it from the engine (set_object), which tells a stale hidden editor from wrong engine data
lassign [entry_point $hlist $target [expr {2 + $alpha_slot}]] ax ay
drv_click $hlist $ax $ay
drv_wait 1200
set widget_alpha [string trim [$alpha_entry get] " %"]
drv_check "Alpha editor shows the restored alpha once it is selected again" [expr {abs($widget_alpha - $expect_alpha) < 0.001}] "widget <$widget_alpha> file [format %.3f $expect_alpha]"
click_widget $redo_button
drv_wait 1500
click_widget $redo_button
drv_wait 1500
set read [drv_ask "$container_loc*ALPHA*ALPHA GET"]
drv_check "UI redo (twice) brought back both edits" [expr {abs($read - 50.0) < 0.0001 && abs([lindex [drv_ask "$container_loc*TRANSFORMATION*POSITION GET"] 0] - 12.5) < 0.0001}] $read

# ---- step 7: save the edited scene, reload it with the A1 parser ---------------------------------------------------------------------------------------
file delete -force $save_file
click_widget $save_button
drv_check "second Save wrote the file" [drv_until "\[file exists {$save_file}\]" 15000] $save_file
drv_wait 500
set saved_rows [load_expect $save_file]
set diffs {}
foreach row $saved_rows exp $expect {
    foreach key {path name active locked pos rot scale alpha} {
        if {[dict get $row $key] ne [dict get $exp $key]} {lappend diffs "[dict get $exp path] $key"}
    }
}
drv_log "fields that differ between the saved file and the pool file: $diffs"
drv_check "saved file reloads (A1 parser) and differs from the original exactly in alpha and position of the edited container" [expr {[lsort $diffs] eq [lsort [list "$tpath alpha" "$tpath pos"]]}] [join $diffs "; "]
set saved_target ""
foreach row $saved_rows {if {[dict get $row path] eq $tpath} {set saved_target $row}}
drv_check "saved values are the edited ones" [expr {abs([dict get $saved_target alpha] - 0.5) < 1e-6 && abs([lindex [dict get $saved_target pos] 0] - 12.5) < 1e-6}] "alpha [dict get $saved_target alpha] pos [dict get $saved_target pos]"
drv_shot open_edit_7_saved
drv_finish
