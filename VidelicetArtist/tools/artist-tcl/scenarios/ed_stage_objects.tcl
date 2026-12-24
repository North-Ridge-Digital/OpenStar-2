# The Stage editor's object editor (animation_object_editor.itk ANIMATION_OBJECT_EDITOR) on each kind of stage row: a click on a row of the stage tree
# (stage_editor.itk ~625-640: SET_CURRENT_CHANNEL, `$object_editor set_object [lindex $data 1]`) makes the editor ask `<object>*DATA GET` and map the sub-editor of the
# answer's first word (animation_object_editor.itk recompute 120-170: DIRECTOR -> AN_DIRECTOR, CONTAINER -> AN_OBJECT, CHANNEL -> AN_CHANNEL, KEYFRAME -> AN_KEYFRAME).
# Needs ed_stage.tcl (stage_open).

proc so_hlist {} {return [drv_var [st_stage] STAGE_EDITOR tree_hlist]}
proc so_oe {} {return [drv_var [st_stage] STAGE_EDITOR object_editor]}

# every entry of the stage tree, depth first
proc so_entries {hl {parent ""}} {
    set out {}
    foreach e [$hl info children $parent] {
        lappend out $e
        lappend out {*}[so_entries $hl $e]
    }
    return $out
}

proc so_click {hl e} {
    $hl see $e
    update idletasks
    set bbox [$hl info bbox $e]
    drv_click $hl [expr {[lindex $bbox 2] - 6}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
    drv_wait 900
}

# the first row of each kind: the object editor's sub-editor for it is on screen and edits the row's object
proc scenario_stage_objects {} {
    set hl [so_hlist]
    set oe [so_oe]
    set ::so_oe_obj $oe
    set sub [dict create DIRECTOR director_editor CONTAINER object_editor CHANNEL channel_editor]
    set cls [dict create DIRECTOR AN_DIRECTOR CONTAINER AN_OBJECT CHANNEL AN_CHANNEL]
    set seen {}
    set ::so_kinds {}
    foreach e [so_entries $hl] {
        set data [$hl info data $e]
        set obj [lindex $data 1]
        if {$obj eq ""} continue
        set kind [lindex [engine "$obj*DATA GET"] 0]
        lappend ::so_kinds "$e=$obj:[string range [engine "$obj*DATA GET"] 0 30]"
        if {![dict exists $sub $kind] || [lsearch -exact $seen $kind] >= 0} continue
        lappend seen $kind
        so_click $hl $e
        drv_check "a $kind row: the object editor asks DATA GET and takes the kind $kind" [drv_until "\[drv_var $::so_oe_obj ANIMATION_OBJECT_EDITOR current_object_type\] eq {$kind}" 6000] [drv_var $oe ANIMATION_OBJECT_EDITOR current_object_type]
        drv_check "a $kind row: the object editor's object is the row's $obj" [expr {[drv_var $oe ANIMATION_OBJECT_EDITOR object] eq $obj}] [drv_var $oe ANIMATION_OBJECT_EDITOR object]
        set ed [drv_var $oe ANIMATION_OBJECT_EDITOR [dict get $sub $kind]]
        set c [dict get $cls $kind]
        drv_check "a $kind row: the sub-editor is a $c" [expr {[$ed info class] eq "::$c"}] [$ed info class]
        set mapped {}
        foreach k [dict keys $sub] {
            set other [drv_var $oe ANIMATION_OBJECT_EDITOR [dict get $sub $k]]
            set m 0
            catch {set m [winfo ismapped [drv_var $other [dict get $cls $k] main]]}
            if {$m} {lappend mapped $k}
        }
        drv_check "a $kind row: only the $c is on screen" [expr {$mapped eq [list $kind]}] $mapped
        if {$kind eq "CONTAINER"} {
            # AN_OBJECT::recompute: the Offset control shows the DATA GET offset in frames (second_to_frame)
            set off [lindex [engine "$obj*DATA GET"] 1]
            set ctl [drv_var $ed AN_OBJECT object_offset]
            drv_check "a CONTAINER row: AN_OBJECT's Offset shows the animation offset ($off s)" [same [$ctl cget -value] [second_to_frame $off]] "[$ctl cget -value] [second_to_frame $off]"
        }
        drv_shot stage_object_[string tolower $kind]
    }
    drv_log "OBSERVED stage rows: [join [lrange $::so_kinds 0 30] { | }]"
    drv_check "the stage tree has a director, a container and a channel row" [expr {[llength $seen] == 3}] $seen
}
