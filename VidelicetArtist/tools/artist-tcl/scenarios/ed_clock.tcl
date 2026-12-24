# The two clock editors of the original UI (Vizrt Viz Artist 2.8 scripts): CLOCK_SETUP (clock_setup.itk), which the Text editor's Clock page builds on the pool clock
# CLOCK<n> (text_editor.itk 764-769, 1913), and CLOCK_EDIT (clock_editor.itk), the Geometry editor's editor for a built-in CLOCK geometry ([string toupper TYPE]_EDIT).
# Needs editors_common.tcl and editors_lib.tcl. The engine side: CLOCKPOOL::command 005435C0 / CLOCK::command 00542D00 and GEOM_CLOCK::_command 0049AE10.

# the tree path of the first container whose geometry answers TYPE GET = `type` ("" when none); `skip` is a path not to take
proc ck_find {type {skip ""}} {
    foreach item [drv_ask "SCENE*$::scene_name*TREE GET"] {
        set path [lindex $item 0]
        if {$path eq $skip} continue
        set t [engine "SCENE*$::scene_name*TREE*#[lindex $item 1]*GEOM*TYPE GET"]
        if {$t eq $type} {return $path}
    }
    return ""
}
proc ck_num {a b} {return [expr {[string is double -strict $a] && [string is double -strict $b] && abs($a - $b) < 0.0001}]}

proc scenario_clock_setup {} {
    set path [ck_find TEXT]
    drv_check "the scene has a text container" [expr {$path ne ""}] ""
    if {$path eq ""} return
    lassign [open_editor $path GEOM GEOMETRY_EDIT "Geometry"] loc ge
    set te [drv_obj TEXT_EDIT]
    set main [drv_var $te TEXT_EDIT main]
    press [find_radio $main data_var CLOCK]; drv_wait 800
    set cs [drv_obj CLOCK_SETUP]
    drv_check "the Text editor's Clock page holds a CLOCK_SETUP" [expr {$cs ne "" && [winfo ismapped [drv_var $cs CLOCK_SETUP main]]}] $cs
    if {$cs eq ""} return
    set clock [drv_var $cs CLOCK_SETUP object]
    drv_check "CLOCK_SETUP edits a pool clock ($clock)" [string match CLOCK? $clock] $clock
    set time [drv_var $cs CLOCK_SETUP time]
    drv_check "the Time field shows $clock*TIME GET" [ck_num [$time cget -value] [engine "$clock*TIME GET"]] "[$time cget -value] / [engine "$clock*TIME GET"]"
    # the controls are disabled while the text's clock is not active (TEXT_EDIT disable_all): switch it on with the Text editor's own button
    set start [drv_var $cs CLOCK_SETUP start]
    set activated 0
    if {[$start cget -state] eq "disabled"} {
        foreach w [all_descendants $main] {
            if {[winfo class $w] eq "Checkbutton" && [string match *clock_active_var* [$w cget -variable]]} {press $w; settle; set activated 1; break}
        }
    }
    drv_check "the clock controls are enabled" [expr {[$start cget -state] eq "normal"}] [$start cget -state]
    type_value $time 12.5; settle
    drv_check "Time reached the clock (TIME SET)" [ck_num [engine "$clock*TIME GET"] 12.5] [engine "$clock*TIME GET"]
    set down [drv_var $cs CLOCK_SETUP down]
    # the Up / Down row (packed -side bottom after the Start row, clock_setup.itk) gets no room in the Text editor's Clock page: the buttons are not mapped, so no
    # click reaches them; Tk's `invoke` runs the button's own command (clock_count_changed) as a click would
    drv_log "OBSERVED Up/Down row: Down mapped [winfo ismapped $down] viewable [winfo viewable $down] geometry [winfo geometry $down] (not clickable on screen)"
    $down invoke; settle
    drv_check "Down (invoked) reached the clock (DIRECTION SET DOWN)" [expr {[engine "$clock*DIRECTION GET"] eq "DOWN"}] [engine "$clock*DIRECTION GET"]
    [drv_var $cs CLOCK_SETUP up] invoke; settle
    drv_check "Up reached the clock" [expr {[engine "$clock*DIRECTION GET"] eq "UP"}] [engine "$clock*DIRECTION GET"]
    set toggle [drv_var $cs CLOCK_SETUP limit_toggle]
    set limit [drv_var $cs CLOCK_SETUP limit]
    set before [engine "$clock*LIMIT GET"]
    press $toggle; settle
    set after [engine "$clock*LIMIT GET"]
    drv_check "the Limit toggle switches LIMIT ($before -> $after)" [expr {($before eq "NONE") != ($after eq "NONE")}] ""
    if {$after ne "NONE"} {
        type_value $limit 30; settle
        drv_check "the limit value reached the clock" [ck_num [engine "$clock*LIMIT GET"] 30] [engine "$clock*LIMIT GET"]
        press $toggle; settle
        drv_check "and the toggle puts NONE back" [expr {[engine "$clock*LIMIT GET"] eq "NONE"}] [engine "$clock*LIMIT GET"]
    }
    # Start / Pause / Stop / Cont: CLOCK*DATA GET's last column is the running flag
    # one "{ direction time limit check running } " group per clock (CLOCK::get_data 00542C20)
    set running {apply {{clock} {set d [engine "CLOCK*DATA GET"]; set n [string range $clock 5 end]; return [lindex [string trim [lindex [regexp -all -inline {\{[^\}]*\}} $d] $n] "{} "] 4]}}}
    press $start; drv_wait 1200
    drv_check "Start runs the clock" [expr {[{*}$running $clock] == 1}] [engine "CLOCK*DATA GET"]
    set t1 [engine "$clock*TIME GET"]
    drv_check "a running clock counts on from 12.5 ($t1)" [expr {$t1 > 12.5}] $t1
    press [drv_var $cs CLOCK_SETUP pause]; drv_wait 300
    drv_check "Pause stops the running flag" [expr {[{*}$running $clock] == 0}] [engine "CLOCK*DATA GET"]
    press [drv_var $cs CLOCK_SETUP cont]; drv_wait 300
    drv_check "Cont runs it again" [expr {[{*}$running $clock] == 1}] [engine "CLOCK*DATA GET"]
    press [drv_var $cs CLOCK_SETUP stop]; drv_wait 300
    drv_check "Stop stops it" [expr {[{*}$running $clock] == 0}] [engine "CLOCK*DATA GET"]
    # recompute after a change from outside: the clock number control of the Text editor moves CLOCK_SETUP to another clock
    engine "CLOCK2*TIME SET 7"
    set number [drv_var $te TEXT_EDIT clock]
    type_value $number 2; settle
    drv_check "the clock number moves CLOCK_SETUP to CLOCK2" [expr {[drv_var $cs CLOCK_SETUP object] eq "CLOCK2"}] [drv_var $cs CLOCK_SETUP object]
    drv_check "and its Time field shows CLOCK2's time" [ck_num [$time cget -value] 7] [$time cget -value]
    drv_shot clock_setup
    # put the text back: the clock number and the active switch are undo steps of the text (undo_remember in text_editor.itk)
    type_value $number 0; settle
    if {$activated} {ui_undo}
}

proc scenario_clock_edit {} {
    # a container that gets a built-in clock: the first one without TEXT (its geometry is replaced; the session works on a copy of the data folder and saves nothing)
    set path ""
    foreach item [drv_ask "SCENE*$::scene_name*TREE GET"] {
        set p [lindex $item 0]
        if {[engine "SCENE*$::scene_name*TREE*#[lindex $item 1]*GEOM*TYPE GET"] ne "TEXT" && [llength [split $p /]] > 1} {set path $p; break}
    }
    drv_check "a container to hold the clock" [expr {$path ne ""}] ""
    if {$path eq ""} return
    set loc [container_location $::scene_name $path]
    drv_ask "$loc*GEOM SET BUILT_IN*GEOM*CLOCK"
    drv_check "GEOM SET BUILT_IN*GEOM*CLOCK made a clock geometry" [expr {[engine "$loc*GEOM*TYPE GET"] eq "CLOCK"}] [engine "$loc*GEOM*TYPE GET"]
    drv_ask "$loc*CLOCK SET CLOCK4"
    lassign [open_editor $path GEOM GEOMETRY_EDIT "Geometry"] loc ge
    set ce [drv_obj CLOCK_EDIT]
    drv_check "the Geometry editor shows the Clock editor (TYPE GET = CLOCK)" [expr {$ce ne "" && [winfo ismapped [drv_var $ce CLOCK_EDIT main]]}] $ce
    if {$ce eq ""} return
    set obj [drv_var $ce CLOCK_EDIT object]
    set tf [drv_var $ce CLOCK_EDIT text_field]
    drv_check "Format field shows FORMAT GET (h:m:s:t)" [expr {[$tf get] eq [engine "$obj*FORMAT GET"] && [$tf get] eq "h:m:s:t"}] "<[$tf get]>"
    drv_check "the clock label names the clock (CLOCK GET = CLOCK4)" [expr {[engine "$obj*CLOCK GET"] eq "CLOCK4"}] "[engine "$obj*CLOCK GET"] / [[drv_var $ce CLOCK_EDIT clock_name] cget -text]"
    drv_log "OBSERVED clock label `[[drv_var $ce CLOCK_EDIT clock_name] cget -text]`"
    set main [drv_var $ce CLOCK_EDIT main]
    drv_check "Justification shows ORIENTATION GET (LEFT)" [expr {[button_var [find_radio $main orientation_var LEFT]] eq "LEFT"}] [button_var [find_radio $main orientation_var LEFT]]
    # typing in the format field: every key release sends FORMAT SET with the field's text
    focus -force $tf
    $tf icursor end
    $tf insert end x
    event generate $tf <KeyRelease> -keysym x
    drv_idle; settle
    drv_check "the typed format reached the geometry" [expr {[engine "$obj*FORMAT GET"] eq "h:m:s:tx"}] [engine "$obj*FORMAT GET"]
    press [find_radio $main orientation_var CENTER]; settle
    drv_check "Centre reached the geometry" [expr {[engine "$obj*ORIENTATION GET"] eq "CENTER"}] [engine "$obj*ORIENTATION GET"]
    type_value [drv_var $ce CLOCK_EDIT kerning] 0.25; settle
    drv_check "Kerning reached the geometry" [ck_num [engine "$obj*KERNING GET"] 0.25] [engine "$obj*KERNING GET"]
    # a font dropped on the editor: dd_receive_object sends `<object>*FONT SET <font>`
    drv_ask "$obj*FONT SET FONT*domestic/02200"
    $ce recompute
    drv_check "FONT GET after a font drop answers the font" [expr {[engine "$obj*FONT GET"] eq "FONT*domestic/02200"}] [engine "$obj*FONT GET"]
    drv_check "and the editor names it" [expr {[[drv_var $ce CLOCK_EDIT font_name] cget -text] ne ""}] "<[[drv_var $ce CLOCK_EDIT font_name] cget -text]>"
    drv_shot clock_edit
    # UI undo takes the edits back (undo_remember $object in each handler)
    ui_undo; ui_undo
    drv_check "UI Undo restores the kerning and the justification" [expr {[ck_num [engine "$obj*KERNING GET"] 0] && [engine "$obj*ORIENTATION GET"] eq "LEFT"}] \
        "[engine "$obj*KERNING GET"] [engine "$obj*ORIENTATION GET"]"
}
