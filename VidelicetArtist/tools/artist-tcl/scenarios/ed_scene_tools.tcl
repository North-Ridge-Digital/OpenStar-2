# The scene editor's side tools on a loaded scene: the Search editor (search_editor.itk SEARCH_EDITOR), the Grid editor and the Camera selector of the
# render window's toolbar (grid_editor.itk GRID_EDITOR, camera_selector.itk CAMERA_SELECTOR) and the Control Channels view of the Control editor
# (control_editor.itk CONTROL_CHANNEL_EDITOR). Needs editors_common.tcl, editors_lib.tcl and a6_lib.tcl (dialog helpers).

proc tools_scene {} {return [$::objects(SCENE_EDIT) get_object]}

# {path id name} of every container (TREE GET: "{path id name ...}" per container, pre order)
proc tools_containers {} {
    set out {}
    foreach e [engine "[tools_scene]*TREE GET"] {lappend out [lrange $e 0 2]}
    return $out
}

# a widget of class `class` below `root` whose -text matches `pattern`
proc tools_find {root class pattern} {
    foreach w [all_descendants $root] {
        if {[winfo class $w] eq $class && ![catch {$w cget -text} t] && [string match $pattern $t]} {return $w}
    }
    return ""
}
proc tools_search_button {} {
    foreach w [all_descendants .] {
        if {[winfo class $w] eq "Checkbutton" && [winfo viewable $w] && [$w cget -text] eq "Search" && [string match "*SCENE_EDIT*search*" [$w cget -command]]} {return $w}
    }
    return ""
}
# ---- Search --------------------------------------------------------------------------------------------------------------------------------------------------
proc scenario_search {} {
    set se $::objects(SCENE_EDIT)
    set S [tools_scene]
    set rows [tools_containers]
    # a name that two containers share when there is one (NEXT then moves), else the second container's name
    set counts [dict create]
    foreach r $rows {dict incr counts [lindex $r 2]}
    set name [lindex [lindex $rows 1] 2]
    dict for {n c} $counts {if {$c > 1 && $n ne ""} {set name $n; break}}
    set want {}
    foreach r $rows {if {[lindex $r 2] eq $name} {lappend want "#[lindex $r 1]"}}
    drv_log "OBSERVED search name `$name`: containers $want"
    set sb [tools_search_button]
    drv_check "the scene editor has a Search toggle" [expr {$sb ne ""}] ""
    if {$sb eq ""} return
    click_widget $sb
    drv_wait 600
    set sobj [drv_var $se SCENE_EDIT search_editor]
    drv_check "the Search button shows the SEARCH_EDITOR" [winfo ismapped [drv_var $sobj SEARCH_EDITOR main]] ""
    set e [drv_var $sobj SEARCH_EDITOR name_entry]
    $e delete 0 end
    $e insert 0 $name
    set smain [drv_var $sobj SEARCH_EDITOR main]
    click_widget [tools_find $smain Button First]
    drv_wait 1200
    set found [lindex [[tools_find $smain Label "Found:*"] cget -text] end]
    drv_check "First: the found count is the number of containers named `$name`" [expr {$found == [llength $want]}] "label $found, tree [llength $want]"
    set edited [engine "$S*EDITED_OBJECT GET"]
    drv_check "First: the edited object is the first match in tree order ([lindex $want 0])" [string match "*TREE*[lindex $want 0]" $edited] $edited
    if {[llength $want] > 1} {
        click_widget [tools_find $smain Button Next]
        drv_wait 1200
        set edited [engine "$S*EDITED_OBJECT GET"]
        drv_check "Next: the second match ([lindex $want 1])" [string match "*TREE*[lindex $want 1]" $edited] $edited
        click_widget [tools_find $smain Button Last]
        drv_wait 1200
        set edited [engine "$S*EDITED_OBJECT GET"]
        drv_check "Last: the last match ([lindex $want end])" [string match "*TREE*[lindex $want end]" $edited] $edited
    }
    drv_shot tools_search
    click_widget $sb
    drv_wait 600
    drv_check "the Search button again hides the editor" [expr {![winfo ismapped [drv_var $sobj SEARCH_EDITOR main]]}] ""
}

# ---- Grid and camera selector of render window 1 ---------------------------------------------------------------------------------------------------------------
# the toggle of render window 1's toolbar whose command calls `method` (the command is `namespace inscope ::SCENE_EDIT {<obj> <method> <widget> 1}`)
proc tools_toolbar_check {method} {
    set seen {}
    foreach w [all_descendants .] {
        if {[winfo class $w] ne "Checkbutton" || ![string match "*$method*" [$w cget -command]]} continue
        lappend seen "$w viewable=[winfo viewable $w]"
        if {[string match "* 1\}" [$w cget -command]] || [string match "* 1" [$w cget -command]]} {return $w}
    }
    drv_log "OBSERVED toggles calling $method: $seen"
    return ""
}
proc scenario_grid {} {
    set b [tools_toolbar_check grid_button_changed]
    drv_check "the render window has a Grid toggle" [expr {$b ne ""}] ""
    if {$b eq ""} return
    click_widget $b
    drv_wait 800
    set g ""
    foreach o [itcl::find objects -class GRID_EDITOR] {
        if {![catch {winfo ismapped [drv_var $o GRID_EDITOR main]} m] && $m} {set g $o}
    }
    drv_check "the Grid toggle shows a GRID_EDITOR" [expr {$g ne ""}] ""
    if {$g eq ""} return
    set obj [drv_var $g GRID_EDITOR object]
    set before [engine "$obj*GRID*SHOW GET"]
    # the Show toggle: GRID*SHOW SET of the editor's render editor
    foreach w [all_descendants [drv_var $g GRID_EDITOR main]] {
        if {[winfo class $w] eq "Checkbutton" && [string match "*show_button_changed*" [$w cget -command]]} {click_widget $w}
    }
    drv_wait 600
    set after [engine "$obj*GRID*SHOW GET"]
    drv_check "the Show toggle flips $obj GRID*SHOW" [expr {$after ne $before && ($after eq "0" || $after eq "1")}] "$before -> $after"
    set size [engine "$obj*GRID*SIZE GET"]
    drv_check "the Size control shows GRID*SIZE" [same [[drv_var $g GRID_EDITOR size] cget -value] $size] "[[drv_var $g GRID_EDITOR size] cget -value] / $size"
    foreach w [all_descendants [drv_var $g GRID_EDITOR main]] {
        if {[winfo class $w] eq "Checkbutton" && [string match "*show_button_changed*" [$w cget -command]]} {click_widget $w}
    }
    drv_wait 400
    drv_check "the Show toggle back" [expr {[engine "$obj*GRID*SHOW GET"] eq $before}] ""
    drv_shot tools_grid
    click_widget $b
    drv_wait 500
}
proc scenario_camera_selector {} {
    set b [tools_toolbar_check camera_button_changed]
    drv_check "the render window has a camera toggle" [expr {$b ne ""}] ""
    if {$b eq ""} return
    click_widget $b
    drv_wait 800
    set c ""
    foreach o [itcl::find objects -class CAMERA_SELECTOR] {
        if {![catch {winfo ismapped [drv_var $o CAMERA_SELECTOR main]} m] && $m} {set c $o}
    }
    drv_check "the camera toggle shows a CAMERA_SELECTOR" [expr {$c ne ""}] ""
    if {$c eq ""} return
    set radios {}
    foreach w [all_descendants [drv_var $c CAMERA_SELECTOR main]] {
        if {[winfo class $w] eq "Radiobutton"} {lappend radios [$w cget -value] $w}
    }
    drv_log "OBSERVED camera selector values: [dict keys $radios]"
    drv_check "the selector offers cameras 1 and 2" [expr {[dict exists $radios 1] && [dict exists $radios 2]}] [dict keys $radios]
    if {![dict exists $radios 2]} return
    # the radios share the selector's variable; the host traffic shows `EDITOR*1 SET_CAMERA 2 1` and its answer (checked in the run's .err)
    set var [[dict get $radios 2] cget -variable]
    click_widget [dict get $radios 2]
    drv_wait 800
    drv_check "camera 2 selected" [expr {[set $var] eq "2"}] [set $var]
    click_widget [dict get $radios 1]
    drv_wait 800
    drv_check "camera 1 selected again" [expr {[set $var] eq "1"}] [set $var]
    drv_shot tools_camera
    click_widget $b
    drv_wait 500
}
# ---- Control channels --------------------------------------------------------------------------------------------------------------------------------------------
proc scenario_control_channels {} {
    set se $::objects(SCENE_EDIT)
    set S [tools_scene]
    set frame [drv_var $se SCENE_EDIT scene_app_frame]
    click_widget $frame.xCONTROL
    drv_wait 1000
    set ce [drv_obj CONTROL_CHANNEL_EDITOR]
    drv_check "the Control button shows the CONTROL_CHANNEL_EDITOR" [expr {$ce ne "" && [winfo ismapped [drv_var $ce CONTROL_CHANNEL_EDITOR main]]}] ""
    set cc [drv_var $ce CONTROL_CHANNEL_EDITOR main].check.controlchannels
    click_widget $cc
    drv_wait 800
    set list [drv_var $ce CONTROL_CHANNEL_EDITOR channel_list]
    set before [engine "$S*TREE*CONTROL_CHANNEL GET"]
    drv_check "Control Channels: one list row per channel of CONTROL_CHANNEL GET" [expr {[llength [$list info children]] == [llength $before]}] "[llength [$list info children]] / [llength $before]"
    # drop a container on the list: add_channel asks for a name (ENTRY_DIALOG), then CONTROL_CHANNEL ADD, NAME SET, OBJECT SET
    set rows [tools_containers]
    set path [lindex [lindex $rows 0] 0]
    set id [lindex [lindex $rows 0] 1]
    answer_dialog 1500 Ok ctl_probe
    drag_container_to $path $list 40 30
    drv_wait 2500
    drv_log "OBSERVED dialogs: $::dialog_seen"
    set after [engine "$S*TREE*CONTROL_CHANNEL GET"]
    drv_log "OBSERVED CONTROL_CHANNEL GET: $after"
    set new ""
    foreach e $after {if {[lindex $e 1] eq "ctl_probe"} {set new $e}}
    drv_check "the drop added a channel named ctl_probe" [expr {$new ne ""}] $after
    if {$new eq ""} return
    drv_check "the channel names the dropped container (#$id)" [string match "*TREE*#$id" [lindex $new 2]] [lindex $new 2]
    drv_check "the list shows it" [$list info exists [lindex $new 0]] [$list info children]
    drv_check "the list's Object column is the location" [expr {[$list item cget [lindex $new 0] 2 -text] eq [lindex $new 2]}] ""
    drv_shot tools_control
    # Delete removes it
    # a click on the row selects it (the list's browse command enables Delete), then Delete
    $list see [lindex $new 0]
    update idletasks
    set bbox [$list info bbox [lindex $new 0]]
    drv_click $list [expr {[lindex $bbox 0] + 20}] [expr {([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
    drv_wait 500
    drv_log "OBSERVED selection [$list info selection], Delete [[drv_var $ce CONTROL_CHANNEL_EDITOR delete] cget -state]"
    click_widget [drv_var $ce CONTROL_CHANNEL_EDITOR delete]
    drv_wait 1000
    set last [engine "$S*TREE*CONTROL_CHANNEL GET"]
    drv_check "Delete removes the channel" [expr {[llength $last] == [llength $before]}] $last
    drv_check "and its row" [expr {![$list info exists [lindex $new 0]]}] [$list info children]
    click_widget $frame.xSCENE
    drv_wait 600
}
