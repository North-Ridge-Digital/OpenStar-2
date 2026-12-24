# A6a scenario 6: the pool object editors of the Object, Font and Image databases (geom_edit.itk, font_edit.itk, image_edit.itk) opened by a double click on an object. They need the
# editor window (EDITOR CREATE <pool object>: OpenGL), the glyph bitmaps (GET_BITMAPS) and, for the image editor, the object loaded without LOAD (AutoLoadObjects is 0 on the unit): the
# scenario records what happens (OBSERVED lines, no pass or fail for the parts that are explicit stops) and checks what is reconstructed: the LOAD each editor starts with.
# Tk events only. Needs a6_lib.tcl and a6_helpers.tcl.

foreach {pool klass} {GEOM GEOM_EDIT FONT FONT_EDIT IMAGE IMAGE_EDIT} {
    section "$pool editor" {
        set m [show_database $pool]
        lassign [pick_object $pool] rel name
        goto_folder $m $pool $rel
        press_toggle $m detail
        set idx [lsearch -exact [names_in $m] $name]
        press_toggle $m symbol
        set tl [mgr_tlist $m]
        set cell [tlist_cell $tl $idx]
        set location [expr {$rel eq "" ? "$pool*$name" : "$pool*$rel/$name"}]
        drv_log "OBSERVED $pool: opening $location by a double click on its icon"
        if {[catch {drv_click $tl [lindex $cell 0] [lindex $cell 1] 1 1} err]} {drv_log "OBSERVED $pool: the double click ended with a Tcl error: $err"}
        drv_wait 5000
        set ed [drv_obj $klass]
        drv_log "OBSERVED $pool: the editor object $klass: <$ed>"
        if {$pool eq "IMAGE"} {
            # image_edit.itk starts with `<object>*VIDEO_SOURCE GET` and never sends LOAD: with AutoLoadObjects 0 (the unit's VIZ.cfg) the engine answers unknown Image and the constructor returns
            drv_log "OBSERVED IMAGE: IS_CHANGED after the double click answers <[drv_ask "$location IS_CHANGED"]> (the image editor sends no LOAD)"
        } else {
            drv_check "$pool: the editor sent LOAD and the object is loaded (IS_CHANGED answers 0)" [expr {[drv_ask "$location IS_CHANGED"] eq "0"}] [drv_ask "$location IS_CHANGED"]
        }
        if {$ed ne ""} {
            set mainw ""
            catch {set mainw [drv_var $ed $klass main]}
            drv_log "OBSERVED $pool: the editor's main frame <$mainw> mapped [expr {$mainw ne "" && [winfo exists $mainw] ? [winfo ismapped $mainw] : "-"}]"
        }
        drv_shot a6_editor_$pool
        # leave the editor: its Close button, else release the object
        if {$ed ne "" && [catch {find_button [drv_var $ed $klass main] Close} close] == 0 && $close ne ""} {
            click_widget $close
            drv_wait 2000
        }
        drv_ask "$location CLOSE"
    }
}
