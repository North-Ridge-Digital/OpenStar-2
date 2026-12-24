# The Geometry editor's editor for a referenced pool geometry (Vizrt Viz Artist 2.8 scripts): GEOM_REFERENCE_EDIT (geom_reference_editor.itk), element_editors(REFERENCE) of
# geometry_editor.itk 73, shown for a geometry whose TYPE GET answers REFERENCE (GEOMETRY::get_type_name 004B0B10). Needs editors_common.tcl and editors_lib.tcl.
# The engine side: GEOMETRY::command 004B1810 (POOL_LOCATION GET / DEACTIVATE / ACTIVATE, SHADING) on the container's copy of the pool geometry (CONTAINER::Load 578FF0 0x309:
# Pool::Create). The Update button (`SAVE_TO_DATABASE`: it writes the pool) is never pressed.

proc gr_find {} {
    foreach item [drv_ask "SCENE*$::scene_name*TREE GET"] {
        set path [lindex $item 0]
        if {[engine "SCENE*$::scene_name*TREE*#[lindex $item 1]*GEOM*TYPE GET"] eq "REFERENCE"} {return $path}
    }
    return ""
}
# press `text` in the modal DIALOG that opens within `ms` (DIALOG::display waits in its own event loop)
proc gr_answer_dialog {ms text} {
    set ::gr_dialog_text $text
    set ::gr_dialog_seen ""
    after $ms {
        foreach w [all_descendants .] {
            if {[winfo class $w] eq "Label" && [winfo ismapped $w] && [string match "*.dialog_*" $w]} {append ::gr_dialog_seen "[$w cget -text] "}
        }
        foreach w [all_descendants .] {
            if {[winfo class $w] eq "Button" && [winfo ismapped $w] && [string match "*.dialog_*.dummy.button_frame.*" $w] && [$w cget -text] eq $::gr_dialog_text} {click_widget $w; break}
        }
    }
}

proc scenario_geom_reference {} {
    set pool "GEOM*domestic/icons/common/Moon"
    set path [gr_find]
    if {$path eq ""} {
        # no container of the scene references a pool geometry: container 1/1 gets one, as a drop of a pool geometry does (`GEOM SET GEOM*<location>`)
        set path 1/1
        set loc [container_location $::scene_name $path]
        drv_ask "$loc*GEOM SET $pool"
        settle
    }
    drv_log "OBSERVED the referencing container: $path"
    lassign [open_editor $path GEOM GEOMETRY_EDIT "Geometry"] loc ge
    set gr [drv_obj GEOM_REFERENCE_EDIT]
    drv_check "the Geometry editor shows GEOM_REFERENCE_EDIT (TYPE GET = REFERENCE)" [expr {$gr ne "" && [winfo ismapped [drv_var $gr GEOM_REFERENCE_EDIT main]]}] $gr
    if {$gr eq ""} return
    set object [drv_var $gr GEOM_REFERENCE_EDIT object]
    set where [engine "$object*POOL_LOCATION GET"]
    drv_check "POOL_LOCATION GET of an active reference is `1 <location>`" [expr {[lindex $where 0] eq "1" && [string match GEOM* [lindex $where 1]]}] $where
    set location [lindex $where 1]
    drv_check "the Reference row is shown" [winfo ismapped [drv_var $gr GEOM_REFERENCE_EDIT ref_frame]] ""
    set state [drv_var $gr GEOM_REFERENCE_EDIT ref_state]
    drv_check "the state reads Active" [expr {[$state cget -text] eq "Active"}] [$state cget -text]
    drv_check "the name is the pool object's ([file tail $location])" [expr {[[drv_var $gr GEOM_REFERENCE_EDIT ref_name] cget -text] eq [file tail $location]}] [[drv_var $gr GEOM_REFERENCE_EDIT ref_name] cget -text]
    set deactivate [drv_var $gr GEOM_REFERENCE_EDIT deactivate]
    set activate [drv_var $gr GEOM_REFERENCE_EDIT activate]
    drv_check "Deactivate is offered, Re-establish is not" [expr {[winfo ismapped $deactivate] && ![winfo ismapped $activate]}] ""
    set main [drv_var $gr GEOM_REFERENCE_EDIT main]
    set smooth [find_radio $main shading_var SMOOTH]
    set flat [find_radio $main shading_var FLAT]
    drv_check "the Shading buttons show SHADING GET" [expr {[button_var $smooth] eq [engine "$object*SHADING GET"]}] "[button_var $smooth] / [engine "$object*SHADING GET"]"
    drv_check "no editing with an active reference (Shading disabled)" [expr {[$smooth cget -state] eq "disabled"}] [$smooth cget -state]
    # Deactivate: the geometry becomes the container's own, the container keeps the location
    press $deactivate; settle
    drv_check "Deactivate: POOL_LOCATION GET is `0 <location>`" [expr {[engine "$object*POOL_LOCATION GET"] eq "0 $location"}] [engine "$object*POOL_LOCATION GET"]
    drv_check "the state reads Inactive" [expr {[$state cget -text] eq "Inactive"}] [$state cget -text]
    drv_check "Re-establish and Update are offered" [expr {[winfo ismapped $activate] && [winfo ismapped [drv_var $gr GEOM_REFERENCE_EDIT store]] && ![winfo ismapped $deactivate]}] ""
    drv_check "TYPE GET still answers REFERENCE" [expr {[engine "$object*TYPE GET"] eq "REFERENCE"}] [engine "$object*TYPE GET"]
    drv_check "Shading is enabled now" [expr {[$smooth cget -state] eq "normal"}] [$smooth cget -state]
    set before [engine "$object*SHADING GET"]
    set other [expr {$before eq "SMOOTH" ? $flat : $smooth}]
    set want [expr {$before eq "SMOOTH" ? "FLAT" : "SMOOTH"}]
    press $other; settle
    drv_check "the Shading button reached the geometry ($before -> $want)" [expr {[engine "$object*SHADING GET"] eq $want}] [engine "$object*SHADING GET"]
    if {$want eq "FLAT"} {press $smooth; settle}
    set angle [drv_var $gr GEOM_REFERENCE_EDIT shading_angle]
    type_value $angle 45; settle
    drv_check "the Edge Angle reached SHADING*ANGLE" [expr {abs([engine "$object*SHADING*ANGLE GET"] - 45.0) < 0.01}] [engine "$object*SHADING*ANGLE GET"]
    # Re-establish (a question dialog: Yes): the pool geometry is loaded again
    gr_answer_dialog 600 Yes
    press $activate; settle
    drv_log "OBSERVED the Re-establish dialog: $::gr_dialog_seen"
    drv_check "Re-establish: POOL_LOCATION GET is `1 <location>` again" [expr {[engine "$object*POOL_LOCATION GET"] eq "1 $location"}] [engine "$object*POOL_LOCATION GET"]
    drv_check "the state reads Active again" [expr {[$state cget -text] eq "Active"}] [$state cget -text]
    drv_check "the reloaded geometry has the pool's shading ($before)" [expr {[engine "$object*SHADING GET"] eq $before}] [engine "$object*SHADING GET"]
}
