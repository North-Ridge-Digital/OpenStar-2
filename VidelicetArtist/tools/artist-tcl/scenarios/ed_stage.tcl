# A5: the Stage editor and the timeline in the real UI (stage_editor.itk, timeline_editor.itk, the animation area widget of tix4180.dll replaced by togl_anim.tcl).
# Scene: domestic/Enhanced/LOT8/Main/LOT8Intro of the i2xD unit (3 containers; the container `Rectangle` has a position channel of 4 locked keys that moves it up through the
# camera's view, the director `Default` has one PAUSE event key). Expectation: `artist_scene_dump` (the A1 parser) prints the stage, the directors, the event keys and every animation
# channel of the file; what the widgets show is compared with that. The viewport is compared with the offline renderer (`videlicet.exe render` of the scene file at the same time,
# same size and aspect): the position of the bright pixels of the moving rectangle. Every input is a Tk event inside the host process (no operating system input).
#
# Procedures: scenario_stage_widgets, scenario_stage_scrub, scenario_stage_playback, scenario_stage_edits. Environment as editors_lib.tcl.

proc st_stage {} {return [drv_obj STAGE_EDITOR]}
proc st_tl {} {return [drv_obj TIMELINE_EDITOR]}
proc st_ae {} {return [drv_var [st_stage] STAGE_EDITOR animation_editor]}
proc st_state {} {regexp {::togl_anim::w\d+} [info body [st_ae]] w; return $w}
proc st_fps {} {return $::objects(TIME_FORMAT_FACTOR)}
proc st_scene {} {return $::objects(CURRENT_SCENE)}
proc st_frame {seconds} {return [expr {int(double($seconds) * [st_fps])}]}
proc st_descendants {root} {
    set out {}
    foreach c [winfo children $root] {lappend out $c; lappend out {*}[st_descendants $c]}
    return $out
}

# ---- what the file says (the dump, independent of the engine's command handlers) ----------------------------------------------------------------------------------
# {name offset scale open auto_start} of every director, in file order
proc st_file_directors {{exp ""}} {
    if {$exp eq ""} {set exp $::exp}
    set out {}
    for {set i 1} {[dict exists $exp "-|stage.director$i"]} {incr i} {
        set line [dict get $exp "-|stage.director$i"]
        regexp {^(.*) offset (\S+) scale (\S+) open (\d) auto_start (\d)$} $line -> name offset scale open auto
        lappend out [list $name $offset $scale $open $auto]
    }
    return $out
}
# the event keys of director i (1 based): {time name value-number direction pause} in key order
proc st_file_events {i {exp ""}} {
    if {$exp eq ""} {set exp $::exp}
    set out {}
    array set number {STOP 0 TAG 1 NONE 2 PAUSE 3 NEXT 4}
    for {set k 1} {[dict exists $exp "-|stage.director$i.events.key$k"]} {incr k} {
        set line [dict get $exp "-|stage.director$i.events.key$k"]
        regexp {^(\S+) \{(.*)\} (\S+) dir (\d+) pause (\S+)$} $line -> time name word dir pause
        lappend out [list $time $name $number($word) $dir $pause]
    }
    return $out
}
# every animation channel of the file with two or more keys: {path group-channel {time ...}} (the engine lists only those in the stage editor)
proc st_file_channels {{exp ""}} {
    if {$exp eq ""} {set exp $::exp}
    set out {}
    foreach k [lsort -dictionary [dict keys $exp]] {
        if {![regexp {^(.*)\|(anim\.[a-z_0-9]+\.channel[0-9]+)$} $k -> path base]} continue
        if {![regexp { keys ([0-9]+) } [dict get $exp $k] -> count] || $count < 2} continue
        set times {}
        for {set j 1} {$j <= $count} {incr j} {
            set line [dict get $exp "$path|$base.key$j"]
            lappend times [lindex [split $line " "] 0]
        }
        lappend out [list $path $base $times]
    }
    return $out
}

# ---- the Stage mode --------------------------------------------------------------------------------------------------------------------------------------------
proc stage_open {} {
    set frame [drv_var $::objects(SCENE_EDIT) SCENE_EDIT scene_app_frame]
    click_widget $frame.xSTAGE
    drv_check "the Stage editor is on screen after the Stage button" [drv_until {[drv_obj STAGE_EDITOR] ne "" && [winfo ismapped [drv_var [drv_obj STAGE_EDITOR] STAGE_EDITOR main]]} 15000] ""
    drv_check "the animation area has rows" [drv_until {![catch {llength [st_rows]} n] && $n > 0} 15000] ""
    drv_wait 1000
}
# the rows of the animation area as {key type segments {{id frame value ...} ...}} (the widget's own parsed state)
proc st_rows {} {
    upvar #0 [st_state] s
    set out {}
    foreach r $s(rows) {lappend out [list $s(row,$r,key) $s(row,$r,type) $s(row,$r,segs) $s(row,$r,kfs)]}
    return $out
}
proc st_row_frames {row} {return [lmap k [lindex $row 3] {lindex $k 1}]}

# ---- 1. the widgets against the file ------------------------------------------------------------------------------------------------------------------------
proc scenario_stage_widgets {} {
    set stage [st_stage]
    set hl [drv_var $stage STAGE_EDITOR tree_hlist]
    set directors [st_file_directors]
    # the director rows of the tree and of the animation area
    set shown {}
    foreach e [$hl info children {}] {lappend shown [$hl entrycget $e -text]}
    set want {}
    foreach d $directors {lappend want [lindex $d 0]}
    drv_check "the tree lists the file's directors in order" [expr {$shown eq $want}] "tree <$shown> file <$want>"
    set rows [st_rows]
    set director_rows [lmap r $rows {if {[lindex $r 1] == 1} {set r} else continue}]
    drv_check "the animation area has one DIRECTOR row per director" [expr {[llength $director_rows] == [llength $directors]}] "[llength $director_rows] rows, [llength $directors] directors"
    # event keys: frame = int(time * frames per second) (the widget's Add parser), value 3 = PAUSE
    set bad {}
    for {set i 1} {$i <= [llength $directors]} {incr i} {
        set events [st_file_events $i]
        set row [lindex $director_rows [expr {$i - 1}]]
        set frames [st_row_frames $row]
        set values [lmap k [lindex $row 3] {lindex $k 2}]
        if {[llength $frames] != [llength $events]} {lappend bad "director $i: [llength $frames] keys in the widget, [llength $events] in the file"; continue}
        for {set j 0} {$j < [llength $events]} {incr j} {
            set e [lindex $events $j]
            set f [st_frame [lindex $e 0]]
            if {abs([lindex $frames $j] - $f) > 1 || [lindex $values $j] != [lindex $e 2]} {lappend bad "director $i key $j: frame [lindex $frames $j] value [lindex $values $j], file frame $f value [lindex $e 2]"}
        }
    }
    drv_check "the event keys of every director (frame and value) equal the file's" [expr {[llength $bad] == 0}] [join $bad "; "]
    # the channels: the rows of type FLOAT .. COLOR (4 .. 11) carry the key frames of the channels with two or more keys, in the order of the data string
    set file_channels [st_file_channels]
    set channel_rows [lmap r $rows {if {[lindex $r 1] in {4 5 6 7 8 9 11}} {set r} else continue}]
    set want_frames {}
    foreach c $file_channels {lappend want_frames [lmap t [lindex $c 2] {st_frame $t}]}
    set got_frames [lmap r $channel_rows {st_row_frames $r}]
    set ok [expr {[llength $want_frames] == [llength $got_frames]}]
    if {$ok} {
        foreach w [lsort $want_frames] g [lsort $got_frames] {
            if {[llength $w] != [llength $g]} {set ok 0; break}
            foreach a $w b $g {if {abs($a - $b) > 1} {set ok 0}}
        }
    }
    drv_check "the key frames of every animated channel equal the file's (two or more keys: [llength $file_channels] channels)" $ok "widget <$got_frames> file <$want_frames>"
    # segments: the position channel is cut into movement runs at repeated positions (two keys of the file hold the same position)
    foreach r $channel_rows {
        if {[lindex $r 1] != 7} continue
        set segs [lindex $r 2]
        set first [lindex $segs 0]
        set last [lindex $segs end]
        set frames [st_row_frames $r]
        drv_check "the position row's segments start at its first key and end at its last" [expr {[lindex $first 0] == [lindex $frames 0] && [lindex $last 1] == [lindex $frames end]}] "segments <$segs> key frames <$frames>"
    }
    # the container rows: names of the animated containers under their director
    set want_names {}
    foreach c $file_channels {
        lassign $c path base times
        set n [want $path container.name]
        if {[lsearch -exact $want_names $n] < 0} {lappend want_names $n}
    }
    set shown_names {}
    foreach e [all_entries $hl] {
        if {[lindex [$hl entrycget $e -data] 0] eq "CONTAINER"} {lappend shown_names [$hl entrycget $e -text]}
    }
    drv_check "the tree lists the animated containers of the file" [expr {[lsort $shown_names] eq [lsort $want_names]}] "tree <$shown_names> file <$want_names>"
    # duration
    set sc [st_scene]
    set active [expr {int([want - stage.duration_active])}]
    set d [drv_var $stage STAGE_EDITOR duration]
    drv_check "Stage Duration: the Active button and the field's state follow the file's flag ($active)" \
        [expr {[engine "$sc*STAGE*DURATION_ACTIVE GET"] == $active && [$d cget -state] eq ($active ? "normal" : "disabled")}] "state [$d cget -state] engine [engine "$sc*STAGE*DURATION_ACTIVE GET"]"
    if {$active} {drv_check "the duration field shows the file's duration" [expr {abs([$d get] - [want - stage.duration]) < 0.01}] "[$d get]"}
}

# ---- 2. scrub: the timeline's current time moves the stage and the viewport -------------------------------------------------------------------------------
proc st_render_frame {n} {
    set hex [drv_ask "EDITOR*$n WINDOW_GET_ID"]
    set stack [list .]
    while {[llength $stack]} {
        set w [lindex $stack 0]; set stack [lrange $stack 1 end]
        if {[format 0x%x [winfo id $w]] eq [string trim $hex]} {return $w}
        foreach c [winfo children $w] {lappend stack $c}
    }
    return ""
}
proc st_snap {name} {
    set vp [st_render_frame 1]
    set end [expr {[clock milliseconds] + 20000}]
    while {[catch {artist_frame snapshot $name [winfo id $vp]} err]} {
        if {[clock milliseconds] > $end} {error $err}
        drv_wait 250
    }
}
# number, mean x and mean y of the bright pixels (r+g+b > 300) of a snapshot, sampled every second pixel; "none" when there are none
proc st_centroid {name w h} {
    set sx 0; set sy 0; set n 0
    for {set y 0} {$y < $h} {incr y 2} {for {set x 0} {$x < $w} {incr x 2} {
        lassign [artist_frame pixel $name $x $y] r g b
        if {$r + $g + $b > 300} {incr n; incr sx $x; incr sy $y}
    }}
    if {$n == 0} {return none}
    return [list $n [expr {double($sx) / $n}] [expr {double($sy) / $n}]]
}
# the same for a PNG of the offline renderer
proc st_centroid_png {file} {
    set img [image create photo -file $file]
    set w [image width $img]; set h [image height $img]
    set sx 0; set sy 0; set n 0
    for {set y 0} {$y < $h} {incr y 2} {for {set x 0} {$x < $w} {incr x 2} {
        lassign [$img get $x $y] r g b
        if {$r + $g + $b > 300} {incr n; incr sx $x; incr sy $y}
    }}
    image delete $img
    if {$n == 0} {return none}
    return [list $n [expr {double($sx) / $n}] [expr {double($sy) / $n}]]
}
# the offline renderer on the scene file at `seconds`, at the size of the viewport
proc st_reference {seconds w h tag} {
    # after the split the engine's CLI is built in the `videlicet` subdirectory of this repository's build (add_subdirectory of Videlicet)
    set exe [file join [file dirname $::dump_exe] videlicet videlicet.exe]
    if {![file exists $exe]} {set exe [file join [file dirname $::dump_exe] videlicet.exe]}
    set parts [file split [file normalize $::scene_file]]
    set at [lsearch -exact $parts scene]
    set pool [file join {*}[lrange $parts 0 [expr {$at - 1}]]]
    set png [file join $::env(ARTIST_SAVE_ROOT) ref_$tag.png]
    file delete -force $png
    set aspect [format %.6f [expr {double($w) / $h}]]
    exec $exe render $::scene_file $pool $png [format %.6f $seconds] --video $w $h $aspect 0 2> NUL
    return [st_centroid_png $png]
}
proc st_close {a b tol} {
    if {$a eq "none" || $b eq "none"} {return [expr {$a eq $b}]}
    return [expr {abs([lindex $a 1] - [lindex $b 1]) <= $tol && abs([lindex $a 2] - [lindex $b 2]) <= $tol}]
}
proc st_set_time {frames} {
    set ct [drv_var [st_tl] TIMELINE_EDITOR current_time]
    type_value $ct $frames
    drv_wait 1400
}
proc st_timeline {} {return [expr {double([engine "[st_scene]*STAGE*DIRECTOR*Default GET_TIMELINE"])}]}

proc scenario_stage_scrub {frames} {
    set vp [st_render_frame 1]
    set w [winfo width $vp]; set h [winfo height $vp]
    drv_check "the render window of the scene editor is on screen" [expr {$vp ne "" && $w > 100 && $h > 60}] "$vp ${w}x${h}"
    set period [expr {1001.0 / 60000.0}]
    set first ""
    foreach n $frames {
        st_set_time $n
        set want_seconds [expr {double($n) / [st_fps]}]
        set got [st_timeline]
        drv_check "frame $n: the director's timeline is the time of the timeline field (+- one field)" [expr {abs($got - $want_seconds) <= $period}] "timeline $got wanted $want_seconds"
        st_snap f$n
        set ui [st_centroid f$n $w $h]
        set ref [st_reference $got $w $h $n]
        drv_check "frame $n: the viewport shows the pose the offline renderer draws at $got s (bright pixels: UI <[string range $ui 0 30]> reference <[string range $ref 0 30]>)" [st_close $ui $ref 3.5] "ui $ui reference $ref"
        if {$first eq ""} {set first f$n}
    }
    set changed 0
    foreach n [lrange $frames 1 end] {
        lassign [artist_frame diff $first f$n] count
        incr changed [expr {$count > 500}]
    }
    drv_check "scrubbing changes the pixels of the viewport" [expr {$changed >= 1}] "$changed of [expr {[llength $frames] - 1}] later frames differ from the first"
}

# ---- 3. playback: Start / Stop of the timeline editor ------------------------------------------------------------------------------------------------------
proc scenario_stage_playback {} {
    set vp [st_render_frame 1]
    set w [winfo width $vp]; set h [winfo height $vp]
    set tl [st_tl]
    st_set_time 0
    set ct [drv_var $tl TIMELINE_EDITOR current_time]
    click_widget [drv_var $tl TIMELINE_EDITOR anim_start]
    set t0 [clock milliseconds]
    set seen {}
    set times {}
    foreach ms {250 500 750 1000 1250} {
        drv_wait [expr {max(1, $ms - ([clock milliseconds] - $t0))}]
        st_snap p$ms
        lappend times [st_timeline]
        lappend seen [st_centroid p$ms $w $h]
    }
    click_widget [drv_var $tl TIMELINE_EDITOR anim_stop]
    drv_wait 1500
    set increasing 1
    for {set i 1} {$i < [llength $times]} {incr i} {if {[lindex $times $i] <= [lindex $times [expr {$i - 1}]]} {set increasing 0}}
    drv_check "Start: the director's timeline runs while the stage plays ($times)" $increasing ""
    set distinct 0
    for {set i 1} {$i < [llength $seen]} {incr i} {if {![st_close [lindex $seen $i] [lindex $seen [expr {$i - 1}]] 0.5]} {incr distinct}}
    drv_check "the viewport follows the playing stage (the pose differs in $distinct of [expr {[llength $seen] - 1}] sample steps)" [expr {$distinct >= 1}] "$seen"
    set stopped [st_timeline]
    drv_check "Stop: the timeline field shows the frame the stage stopped at" [expr {abs([$ct get] - $stopped * [st_fps]) <= 1.5}] "field [$ct get], timeline $stopped s"
    st_snap pstop
    set ui [st_centroid pstop $w $h]
    set ref [st_reference $stopped $w $h stop]
    drv_check "after Stop the viewport is at the offline renderer's pose of the stop time $stopped s" [st_close $ui $ref 3.5] "ui $ui reference $ref"
    # the stage no longer runs: two snapshots a while apart are identical
    st_snap q1
    drv_wait 700
    st_snap q2
    lassign [artist_frame diff q1 q2] count
    drv_check "a stopped stage does not move" [expr {$count == 0}] "$count pixels differ"
}

# ---- 4. edits through the widgets: keyframe drag in the animation area, Add Director, Stage Duration; the UI's Undo / Redo / Save ----------------------------------------
# the centre of key `idx` (0 based) of the first row of `type`, in widget coordinates: {x y id frame}
proc st_key_xy {type idx} {
    upvar #0 [st_state] s
    foreach r $s(rows) {
        if {$s(row,$r,type) != $type} continue
        set k [lindex $s(row,$r,kfs) $idx]
        if {$k eq ""} continue
        lassign [lrange $k 6 9] y0 y1 x0 x1
        return [list [expr {int(($x0 + $x1) / 2)}] [expr {$s(height) - int(($y0 + $y1) / 2)}] [lindex $k 0] [lindex $k 1]]
    }
    return {}
}
# press on a key, drag it `dx` pixels to the right in steps (the widget turns every step into a MOVE_KEYFRAME callback), release
proc st_drag_key {type idx dx} {
    set ae [st_ae]
    update idletasks
    lassign [st_key_xy $type $idx] x y id frame
    event generate $ae <Enter> -x $x -y $y
    event generate $ae <Motion> -x $x -y $y
    update
    event generate $ae <ButtonPress-1> -x $x -y $y
    update
    set steps 4
    for {set i 1} {$i <= $steps} {incr i} {
        event generate $ae <Motion> -x [expr {$x + $dx * $i / $steps}] -y $y -state 256
        update
    }
    event generate $ae <ButtonRelease-1> -x [expr {$x + $dx}] -y $y
    update
    drv_wait 1800
}
proc st_fill_entry_dialog {text} {
    # ENTRY_DIALOG (library/everest/entry_dialog.itk) places a frame `entry_<n>` into the application's main window and takes the grab
    set parent [$::objects(app_control) get_main_window]
    foreach w [winfo children $parent] {
        if {![regexp {\.entry_[0-9]+$} $w]} continue
        foreach c [st_descendants $w] {
            if {[winfo class $c] eq "Entry"} {
                focus -force $c
                $c delete 0 end
                $c insert 0 $text
                event generate $c <Return>
                return
            }
        }
    }
    drv_log "no entry dialog found"
}
proc st_key_time {id} {return [expr {double([engine "#$id*TIME GET"])}]}

proc scenario_stage_edits {} {
    set sc [st_scene]
    set stage [st_stage]
    drv_check "no undo step before the edits" [expr {[lrange [engine "MAIN*UNDOREDO*STATE GET"] 0 1] eq "0 0"}] [engine "MAIN*UNDOREDO*STATE GET"]
    # 1. drag the last key of the position channel to the right
    lassign [st_key_xy 7 3] x y id frame
    set before [st_key_time $id]
    st_drag_key 7 3 14
    lassign [st_key_xy 7 3] x2 y2 id2 frame2
    set after [st_key_time $id2]
    drv_check "dragging the last position key to the right moved it (the key keeps its number $id: now #$id2): $before s -> $after s" [expr {$id2 == $id && $after > $before + 0.05 && $after < $before + 1.0}] "frame $frame -> $frame2"
    drv_check "the animation area shows the key at its new frame" [expr {abs($frame2 - [st_frame $after]) <= 1}] "widget frame $frame2, engine time $after"
    set state [engine "MAIN*UNDOREDO*STATE GET"]
    drv_check "the drag is one undo step 'Keyframe Time'" [expr {[lindex $state 0] == 1 && [lindex $state 2] eq "Keyframe Time"}] $state
    # 2. the UI's Undo and Redo bring the key back and forth, and the editor follows
    ui_undo
    lassign [st_key_xy 7 3] x3 y3 id3 frame3
    drv_check "Undo: the key is back at its time and frame" [expr {abs([st_key_time $id3] - $before) < 0.0005 && $frame3 == $frame}] "[st_key_time $id3] s frame $frame3"
    ui_redo
    lassign [st_key_xy 7 3] x4 y4 id4 frame4
    drv_check "Redo: the key is moved again" [expr {abs([st_key_time $id4] - $after) < 0.0005 && $frame4 == $frame2}] "[st_key_time $id4] s frame $frame4"
    # 3. Add Director: the dialog's entry and Return
    set add [drv_var $stage STAGE_EDITOR director_add]
    after 800 [list st_fill_entry_dialog a5dir]
    click_widget $add
    drv_wait 2500
    set hl [drv_var $stage STAGE_EDITOR tree_hlist]
    set names [lmap e [$hl info children {}] {$hl entrycget $e -text}]
    drv_check "Add Director: the new director is in the tree and in DIRECTOR_DATA" [expr {$names eq "Default a5dir" && [string match "*a5dir*" [engine "$sc*STAGE*DIRECTOR_DATA GET"]]}] "tree <$names>"
    # 4. Stage Duration: Active, then 12
    set main [drv_var $stage STAGE_EDITOR main]
    set active_button ""
    foreach c [st_descendants $main] {if {[winfo class $c] eq "Checkbutton" && ![catch {$c cget -text} t] && $t eq "Active"} {set active_button $c}}
    click_widget $active_button
    drv_wait 1200
    set d [drv_var $stage STAGE_EDITOR duration]
    drv_check "Stage Duration Active: the field is enabled and the engine's duration is the file's 10 s" [expr {[$d cget -state] eq "normal" && [engine "$sc*STAGE*DURATION GET"] == 10.0}] "[engine "$sc*STAGE*DURATION GET"]"
    type_value $d 12
    drv_wait 1200
    drv_check "typing 12 sets the duration" [expr {[engine "$sc*STAGE*DURATION GET"] == 12.0}] [engine "$sc*STAGE*DURATION GET"]
    # 5. save with the UI and read the file with the A1 parser: exactly the edited fields differ
    set saved [check_saved "Stage edits" {"1/1/1|anim.position.channel1.key4" "-|stage.director2" "-|stage.director2.events" "-|stage.duration_active" "-|stage.duration"}]
    if {$saved ne ""} {
        set d2 [st_file_directors $saved]
        drv_check "the saved file has the directors Default and a5dir" [expr {[lmap d $d2 {lindex $d 0}] eq "Default a5dir"}] [lmap d $d2 {lindex $d 0}]
        drv_check "the saved file's duration is 12 s and active" [expr {[dict get $saved "-|stage.duration"] == 12.0 && [dict get $saved "-|stage.duration_active"] == 1}] "[dict get $saved {-|stage.duration}]"
        set old [lindex [split [dict get $::exp "1/1/1|anim.position.channel1.key4"] " "] 0]
        set new [lindex [split [dict get $saved "1/1/1|anim.position.channel1.key4"] " "] 0]
        drv_check "the saved key time is the dragged one ($old -> $new, engine said $after)" [expr {abs($new - $after) < 0.001 && $new > $old}] ""
    }
}

# ---- 5. REVERSE: the timeline editor's R toggle with Start / Cont / Stop, and the director editor's Reverse toggle -------------------------------------------
# What the UI sends (timeline_editor.itk anim_control, an_director.itk director_anim_control): `<scene>*STAGE START REVERSE`, `<scene>*STAGE CONTINUE REVERSE`,
# `#<director> START REVERSE`. The engine side: AN_STAGE::Start_animation 45D030 / Continue_animation 45D0C0 (the stage end is every director's master time),
# AN_DIRECTOR::Start_animation 43A490 (the director's own end), Update 439100 (pose = master - clock), Stop_animation 43B010 (the clock becomes the pose).
# the latest director end of STAGE*ANIMATION GET_DIRECTOR_DATA (` #<dir> {<start> <end> } ...`): AN_STAGE::get_animation_end 45CEB0
proc st_stage_end {} {
    set data [engine "[st_scene]*STAGE*ANIMATION GET_DIRECTOR_DATA"]
    set end 0.0
    foreach {all s e} [regexp -all -inline {#\d+ \{([-0-9.e]+) ([-0-9.e]+) \}} $data] {if {$e > $end} {set end $e}}
    return $end
}
# the start of the Default director (GET_DIRECTOR_DATA ` #<dir> {<start> <end> } ... Default`): a reverse play ends below it (END_REVERSE, AN_DIRECTOR::Update 439100)
proc st_default_start {} {
    set data [engine "[st_scene]*STAGE*ANIMATION GET_DIRECTOR_DATA"]
    set dobj [string trim [lindex [regexp -inline {\{ (#\d+) Default \}} [engine "[st_scene]*STAGE*DIRECTOR_DATA GET"]] 1]]
    if {[regexp "$dobj \\{(\[-0-9.e\]+) (\[-0-9.e\]+) \\}" $data -> s e]} {return $s}
    return 0.0
}
proc st_direction {} {return [engine "[st_scene]*STAGE*DIRECTOR*Default*DIRECTION GET"]}
proc st_toggle_value {w} {return [set [$w cget -variable]]}
# samples while the stage plays: {clock centroid} pairs every `step` ms (4 samples at least) for `ms`
proc st_samples {name ms w h} {
    set step [expr {max(50, min(250, $ms / 4))}]
    set t0 [clock milliseconds]
    set out {}
    for {set at $step} {$at <= $ms} {incr at $step} {
        drv_wait [expr {max(1, $at - ([clock milliseconds] - $t0))}]
        st_snap $name$at
        lappend out [list [st_timeline] [st_centroid $name$at $w $h]]
    }
    return $out
}
proc st_increasing {values} {
    for {set i 1} {$i < [llength $values]} {incr i} {if {[lindex $values $i] <= [lindex $values [expr {$i - 1}]]} {return 0}}
    return 1
}
proc scenario_stage_reverse {} {
    set vp [st_render_frame 1]
    set w [winfo width $vp]; set h [winfo height $vp]
    set tl [st_tl]
    set ct [drv_var $tl TIMELINE_EDITOR current_time]
    set r [drv_var $tl TIMELINE_EDITOR main].reverse
    set master [st_stage_end]
    drv_check "the stage's animation end (latest director end of GET_DIRECTOR_DATA) is known" [expr {$master > 0.5}] "$master s"
    # play back for a third of the span above the Default director's start, so that Cont REVERSE still has time to run backwards
    set dstart0 [st_default_start]
    set span_ms [expr {max(250, int(($master - $dstart0) * 1000 / 3 / 250) * 250)}]
    drv_log "OBSERVED Default starts at $dstart0 s; the reverse play is sampled for $span_ms ms"
    # 1. R on, Start: STAGE START REVERSE
    st_set_time 0
    drv_log "OBSERVED R toggle $r: mapped [winfo ismapped $r] [winfo width $r]x[winfo height $r] at [winfo rootx $r],[winfo rooty $r]; timeline frame [winfo width [winfo parent $r]] wide, toplevel [winfo width [winfo toplevel $r]]"
    click_widget $r
    drv_check "R: the timeline editor's reverse toggle is on" [expr {[st_toggle_value $r] eq "REVERSE"}] "<[st_toggle_value $r]>"
    click_widget [drv_var $tl TIMELINE_EDITOR anim_start]
    drv_check "Start with R: the director plays in reverse (DIRECTION GET)" [expr {[st_direction] eq "REVERSE"}] [st_direction]
    set samples [st_samples rv $span_ms $w $h]
    set clocks [lmap s $samples {lindex $s 0}]
    drv_check "Start with R: GET_TIMELINE answers the clock, which runs on ($clocks)" [expr {[llength $clocks] < 2 || [st_increasing $clocks]}] ""
    set distinct 0
    for {set i 1} {$i < [llength $samples]} {incr i} {if {![st_close [lindex $samples $i 1] [lindex $samples [expr {$i - 1}] 1] 0.5]} {incr distinct}}
    drv_check "the viewport follows the reverse play ($distinct of [expr {[llength $samples] - 1}] steps differ)" [expr {$distinct >= 1}] ""
    set last_clock [lindex $clocks end]
    # 2. Stop: AN_DIRECTOR::Stop_animation 43B010 turns the clock into the pose and answers it; the timeline field shows it
    click_widget [drv_var $tl TIMELINE_EDITOR anim_stop]
    drv_wait 1500
    set pose [st_timeline]
    drv_check "Stop: the pose is the stage end minus the clock ($master - >= $last_clock)" [expr {$pose <= $master - $last_clock + 0.02 && $pose >= $master - $last_clock - 1.0}] "pose $pose"
    drv_check "Stop: the timeline field shows the pose's frame" [expr {abs([$ct get] - $pose * [st_fps]) <= 1.5}] "field [$ct get], pose $pose s"
    drv_check "Stop: the director is no longer reversed" [expr {[st_direction] eq "NORMAL"}] [st_direction]
    st_snap rvstop
    set ui [st_centroid rvstop $w $h]
    set ref [st_reference $pose $w $h rvstop]
    drv_check "after the reverse Stop the viewport is at the offline renderer's pose of $pose s" [st_close $ui $ref 3.5] "ui $ui reference $ref"
    # 3. Cont with R: STAGE CONTINUE REVERSE from the stopped pose, then Stop again: further back
    click_widget [drv_var $tl TIMELINE_EDITOR anim_cont]
    drv_check "Cont with R: the director plays in reverse again" [expr {[st_direction] eq "REVERSE"}] [st_direction]
    drv_wait [expr {min(800, $span_ms)}]
    click_widget [drv_var $tl TIMELINE_EDITOR anim_stop]
    drv_wait 1500
    set pose2 [st_timeline]
    drv_check "Cont with R ran backwards from $pose s (not below the Default director's start $dstart0 s)" [expr {$pose2 < $pose - 0.05 && $pose2 >= $dstart0 - 0.02}] "now $pose2 s"
    st_snap rvcont
    set ui [st_centroid rvcont $w $h]
    set ref [st_reference $pose2 $w $h rvcont]
    drv_check "after Cont / Stop the viewport is at the offline renderer's pose of $pose2 s" [st_close $ui $ref 3.5] "ui $ui reference $ref"
    # 4. R off, Cont: forward again from there
    click_widget $r
    drv_check "R off: the toggle is empty" [expr {[st_toggle_value $r] eq ""}] "<[st_toggle_value $r]>"
    click_widget [drv_var $tl TIMELINE_EDITOR anim_cont]
    drv_check "Cont without R plays forward" [expr {[st_direction] eq "NORMAL"}] [st_direction]
    drv_wait 800
    click_widget [drv_var $tl TIMELINE_EDITOR anim_stop]
    drv_wait 1500
    set pose3 [st_timeline]
    drv_check "Cont without R ran forward from $pose2 s" [expr {$pose3 > $pose2 + 0.1}] "now $pose3 s"
    # 5. the director editor (an_director.itk, shown for a director row of the Stage tree): Reverse toggle and Start: `#<director> START REVERSE`
    drv_check "the Default director row of the Stage tree is selected" [expr {[an_tree_click Default] ne ""}] ""
    set de [drv_obj AN_DIRECTOR]
    set frame [drv_var $de AN_DIRECTOR director_editor]
    drv_check "the director editor is on screen" [expr {[winfo exists $frame.control.reverse] && [winfo ismapped $frame.control.reverse]}] "$frame"
    set dr $frame.control.reverse
    drv_check "the director editor's Reverse toggle shows NORMAL (DIRECTION GET) as off" [expr {[st_toggle_value $dr] eq ""}] "<[st_toggle_value $dr]>"
    set dend 0.0
    set dobj [drv_var $de AN_DIRECTOR object]
    regexp "$dobj \\\{(\[-0-9.e\]+) (\[-0-9.e\]+) \\\}" [engine "[st_scene]*STAGE*ANIMATION GET_DIRECTOR_DATA"] -> dstart dend
    click_widget $dr
    click_widget $frame.control.start
    drv_check "director Start with Reverse: DIRECTION GET of $dobj is REVERSE" [expr {[engine "[st_scene]*STAGE*DIRECTOR*$dobj*DIRECTION GET"] eq "REVERSE"}] ""
    drv_wait 700
    click_widget $frame.control.stop
    drv_wait 1500
    set pose4 [st_timeline]
    drv_check "director Start REVERSE played back from the director's own end $dend s" [expr {$pose4 < $dend - 0.1 && $pose4 > $dend - 3.0}] "pose $pose4 s"
    st_snap rvdir
    set ui [st_centroid rvdir $w $h]
    set ref [st_reference $pose4 $w $h rvdir]
    drv_check "after the director's reverse Stop the viewport is at the offline renderer's pose of $pose4 s" [st_close $ui $ref 3.5] "ui $ui reference $ref"
    click_widget $dr
    drv_check "no undo step from the playback" [expr {[lindex [engine "MAIN*UNDOREDO*STATE GET"] 0] == 0}] [engine "MAIN*UNDOREDO*STATE GET"]
}
