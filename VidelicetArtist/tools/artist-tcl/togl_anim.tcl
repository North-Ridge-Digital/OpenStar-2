# The animation area of the Stage editor: a replica of the Togl widget with the animation editor of tix4180.dll (anim_editor.c).
# Everything here is derived from the Hex-Rays decompile of a copy of tix4180.dll (addresses in docs/ARTIST_ANIMATION.md, section "The animation area widget (togl)");
# the comments name the function of the dll that each procedure follows (sub_XXXXXXXX = 0x1000XXXX). The widget is a Tk canvas that is drawn the way the OpenGL
# display function (sub_10022EF0) draws it; GL's y axis points up, so every drawing procedure works in GL coordinates and `gy` flips them for the canvas.
#
# Loaded by stubs.tcl. Interface (the scripts of main\stage_editor.itk): togl <path> -rgba true -double true -depth false -ident animation, then
#   <path> set Add|AddDone|Clear|GridSize|GridShow|GridSnap|TimeLine|TimeLineAll|TimeScaleFormat|CurrentDirector|ValueMin|ValueMax|StartTime|ScaleTime|EditorMode|ViewArea|
#          LineHeight|ButtonPress|ButtonRelease|KeyPress|KeyRelease|Motion|Enter|Leave|CallBack|Select|SelectionClear|FramesPerSecond ...
#   <path> get GridSize|GridShow|GridSnap|ValueMin|ValueMax|StartTime|ScaleTime|ViewArea|LineHeight|CallBack
# The widget reports to the CallBack script: `<CallBack> { COMMAND args }` (the script is evaluated with the command as one braced word, like the dll's sprintf + Tcl_Eval).
namespace eval ::togl_anim {
    # statics of anim_editor.c shared by every widget: the two time marks of a director (dword_10045874, flt_1004589C), the director they belong to (dword_10041F50)
    variable mark_a -1.0
    variable mark_b -1.0
    variable mark_dir -1
    # hit rectangles of the two marks (dword_10045888.. / dword_100458B0..): y0 y1 x0 x1
    variable rect_a {0 0 0 0}
    variable rect_b {0 0 0 0}
    variable counter 0
    variable log_seen
}

proc ::togl_anim::log {text} {
    variable log_seen
    if {![info exists log_seen($text)]} {
        set log_seen($text) 1
        catch {puts stderr "\[togl_anim\] $text"}
    }
}

# ---- small helpers ---------------------------------------------------------------------------------------------------------------------------------------------
proc ::togl_anim::f32 {x} {binary scan [binary format f $x] f y; return $y}
proc ::togl_anim::atof {s} {
    if {[regexp {^\s*([-+]?(?:[0-9]+\.?[0-9]*|\.[0-9]+)(?:[eE][-+]?[0-9]+)?)} $s -> n]} {return [expr {double($n)}]}
    return 0.0
}
proc ::togl_anim::atoi {s} {
    if {[regexp {^\s*([-+]?[0-9]+)} $s -> n]} {scan $n %d v; return $v}
    return 0
}
# seconds to frames the way the Add parser does it: the text is atof'ed into a float, multiplied by the double FramesPerSecond, stored as a float and truncated
proc ::togl_anim::tofr {seconds fps} {return [trunc [f32 [expr {[f32 $seconds] * $fps}]]]}
proc ::togl_anim::trunc {x} {return [expr {int($x)}]}   ;# the floor / ceil pair of the dll (round toward zero)
proc ::togl_anim::rgb {r g b} {
    if {[llength [info commands ::artist_theme::map_canvas]]} {return [::artist_theme::map_canvas $r $g $b]}
    return [format #%02x%02x%02x [expr {int($r * 255 + 0.5)}] [expr {int($g * 255 + 0.5)}] [expr {int($b * 255 + 0.5)}]]
}

# pixel of a frame: (int)((int)(frame - start) * scale)  -- the expression that fills the dll's drawing code
proc ::togl_anim::px {w frame} {
    upvar #0 $w s
    return [expr {int(int($frame - $s(start)) * $s(scale))}]
}
# frame of a pixel: (int)(x / scale + start)
proc ::togl_anim::frame_at {w x} {
    upvar #0 $w s
    return [expr {int(double($x) / $s(scale) + $s(start))}]
}
proc ::togl_anim::gy {w y} {upvar #0 $w s; return [expr {$s(height) - $y}]}

# ---- creation (sub_10021F80, defaults of the client data; sub_10022020 reshape) -------------------------------------------------------------------------------
proc togl {path args} {
    set width 400
    set height 400
    set ident ""
    foreach {opt val} $args {
        switch -- $opt {
            -width {set width $val}
            -height {set height $val}
            -ident {set ident $val}
            -rgba - -double - -depth - -accum - -alpha - -stencil - -privatecmap - -overlay - -stereo - -time - -sharelist - -sharecontext - -indirect - -redbits - -greenbits - -bluebits -
            -alphabits - -depthsize - -accumsize - -stencilsize - -auxbuffers - -pixelformat {}
        }
    }
    canvas $path -width $width -height $height -background [::togl_anim::rgb 0.69 0.69 0.69] -highlightthickness 0 -borderwidth 0 -takefocus 1
    # any other ident: sub_10022EF0 only clears the window black
    if {$ident ne "animation"} {
        # a UI theme's viewport behind the widget (docs/ARTIST_THEMES.md); Classic keeps black
        if {[llength [info commands ::artist_theme::role]]} {$path configure -background [::artist_theme::role viewport black]} else {$path configure -background black}
    }
    rename $path ::${path}__togl_canvas
    set w ::togl_anim::w[incr ::togl_anim::counter]
    upvar #0 $w s
    array set s [list path $path ident $ident gridsize 10 gridshow 1 gridsnap 1 start -10.0 scale 1.0 vscale 1.0 fps 60.0 width $width height $height viewa 0 viewb 0 \
        tsf 0 lh 15 emode 1 cur -1 sel -2 callback "" rows {} nrows 0 selection {} \
        mode 0 flags 0 buttons 0 px 0 py 0 zx 0 pdx 0 pdy 0 lastx 0 \
        hitrow -1 hitkey -1 hitseg -1 hover "" press_row -1 press_key -1 move_row -1 move_seg -1 \
        origin 0.0 grab 0.0 acc 0.0 clickflag 0 scale_row -1 edge_start 0.0 edge_end 0.0 edge_origin 0.0 edge_move 0.0 mvstart 0.0 mvend 0.0 mvacc 0.0 \
        vmin -1.0e10 vmax 1.0e10 zy 0]
    proc $path {args} [string map [list @W $w @P $path] {
        return [::togl_anim::command @W @P $args]
    }]
    bind $path <Configure> [list ::togl_anim::reshape $w %w %h]
    bind $path <Destroy> [list ::togl_anim::destroy $w $path]
    return $path
}

proc ::togl_anim::destroy {w path} {
    upvar #0 $w s
    if {[info exists s(redraw_id)]} {catch {after cancel $s(redraw_id)}}
    catch {rename ::${path}__togl_canvas {}}
    catch {rename $path {}}
    unset -nocomplain s
}

# sub_10022DE0 (reshape): the viewport takes the widget size
proc ::togl_anim::reshape {w width height} {
    upvar #0 $w s
    set s(width) $width
    set s(height) $height
    redisplay $w
}

# Togl_PostRedisplay: the display function runs when the Tk loop is idle
proc ::togl_anim::redisplay {w} {
    upvar #0 $w s
    if {$s(ident) ne "animation"} {return}
    if {![info exists s(redraw_id)]} {set s(redraw_id) [after idle [list ::togl_anim::display $w]]}
}

# ---- the widget command (sub_10023040 `set`, sub_10023B20 `get`) -------------------------------------------------------------------------------------------------
# the "wrong # args" texts of the dll (the strings aWrongArgsShoul_* at 10041134 .. 100419F0), by verb
array set ::togl_anim::usage_text {
    Add {pathName set Add ?key type segments keyframes optional?}
    AddDone {pathName set AddDone}
    Clear {pathName set Clear}
    GridSize {pathName set GridSize ?size?}
    GridShow {pathName set GridShow ?size?}
    GridSnap {pathName set GridSnap ?value?}
    TimeLine {pathName set TimeLine ?DirectorId? ?value?}
    TimeScaleFormat {pathName set TimeScaleFormat [SECOND|FRAME|FIELD]}
    TimeLineAll {pathName set TimeLine ?value?}
    ValueMin {pathName set ValueMin ?value?}
    ValueMax {pathName set ValueMax ?value?}
    StartTime {pathName set StartTime ?value?}
    ScaleTime {pathName set ScaleTime ?value?}
    EditorMode {pathName set EditorMode ?mode?}
    ViewArea {pathName set ViewArea ?start end?}
    LineHeight {pathName set LineHeight ?value?}
    ButtonPress {pathName set ButtonPress ?button x y?}
    ButtonRelease {pathName set ButtonRelease ?button x y?}
    KeyPress {pathName set KeyPress ?key x y?}
    KeyRelease {pathName set KeyRelease ?key x y?}
    Motion {pathName set Motion ?x y?}
    Enter {pathName set Enter}
    Leave {pathName set Leave}
    CallBack {pathName set CallBack ?command?}
    Select {pathName set Select ?object number?}
    SelectionClear {pathName set SelectionClear}
    FramesPerSecond {pathName set FramesPerSecond ?number?}
}
proc ::togl_anim::usage {sub args} {
    variable usage_text
    return -code error "wrong # args: should be \"$usage_text([lindex $args 0])\""
}

proc ::togl_anim::command {w path argv} {
    upvar #0 $w s
    set sub [lindex $argv 0]
    switch -- $sub {
        set - get {}
        render - swapbuffers - makecurrent - postredisplay - reshape {
            if {$sub eq "postredisplay"} {redisplay $w}
            return ""
        }
        width {return $s(width)}
        height {return $s(height)}
        ident {return $s(ident)}
        default {return [uplevel 1 [linsert $argv 0 ::${path}__togl_canvas]]}
    }
    if {$s(ident) ne "animation"} {return ""}
    set n [llength $argv]
    if {$sub eq "get"} {return [get $w $argv]}
    # `pathName set <Name> ...`: argc counts the path, so a command with k words after `set` has argc k + 2
    if {$n < 2} {return -code error "wrong # args: should be \"pathName set ?command?\""}
    set name [lindex $argv 1]
    set a [lrange $argv 2 end]
    set na [llength $a]
    switch -- $name {
        Add {
            if {$na != 5} {usage set Add ?key type segments keyframes optional?}
            add_row $w {*}$a
            return ""
        }
        AddDone {
            if {$na != 0} {usage set AddDone}
            add_done $w
            redisplay $w
            return ""
        }
        Clear {
            if {$na != 0} {usage set Clear}
            clear $w
            redisplay $w
            return ""
        }
        GridSize {
            if {$na != 1} {usage set GridSize ?value?}
            set s(gridsize) [trunc [atof [lindex $a 0]]]
            redisplay $w
        }
        GridShow {
            if {$na != 1} {usage set GridShow ?value?}
            set s(gridshow) [atoi [lindex $a 0]]
            redisplay $w
        }
        GridSnap {
            if {$na != 1} {usage set GridSnap ?value?}
            set s(gridsnap) [atoi [lindex $a 0]]
        }
        TimeLine {
            if {$na != 2} {usage set TimeLine ?DirectorId? ?value?}
            # sub_10027E50: the director with that key gets the time line (the key is written `#n`)
            set key [atoi [string range [lindex $a 0] 1 end]]
            set frames [atoi [lindex $a 1]]
            foreach r $s(rows) {if {$s(row,$r,key) == $key} {set s(row,$r,timeline) $frames; break}}
            redisplay $w
        }
        TimeLineAll {
            if {$na != 1} {usage set TimeLineAll ?value?}
            set frames [atoi [lindex $a 0]]
            foreach r $s(rows) {set s(row,$r,timeline) $frames}
            redisplay $w
        }
        TimeScaleFormat {
            if {$na != 1} {usage set TimeScaleFormat ?value?}
            switch -- [lindex $a 0] {SECOND {set s(tsf) 0} FRAME {set s(tsf) 1} default {set s(tsf) 2}}
            redisplay $w
        }
        CurrentDirector {
            if {$na == 0} {set s(cur) -1} else {set s(cur) [atoi [string range [lindex $a 0] 1 end]]}
            redisplay $w
        }
        ValueMin {
            if {$na != 1} {usage set ValueMin ?value?}
            set s(vmin) [f32 [expr {double([atoi [lindex $a 0]])}]]
        }
        ValueMax {
            if {$na != 1} {usage set ValueMax ?value?}
            set s(vmax) [f32 [expr {double([atoi [lindex $a 0]])}]]
        }
        StartTime {
            if {$na != 1} {usage set StartTime ?value?}
            set v [f32 [expr {double([atoi [lindex $a 0]])}]]
            if {$v < -10.0} {set v -10.0}
            set s(start) $v
            redisplay $w
        }
        ScaleTime {
            if {$na != 1} {usage set ScaleTime ?value?}
            set s(scale) [f32 [expr {double([atoi [lindex $a 0]])}]]
            redisplay $w
        }
        EditorMode {
            if {$na != 1} {usage set EditorMode ?value?}
            switch -- [lindex $a 0] {
                CHANNEL {set s(emode) 1}
                SPLINE {set s(emode) 2; log "EditorMode SPLINE: the spline editor mode (nullsub_6 in the dll: the display draws nothing in it)"}
                default {return -code error "wrong # args: should be \"pathName set EditorMode ?CHANNEL or SPLINE?\""}
            }
        }
        ViewArea {
            if {$na != 2} {usage set ViewArea ?start? ?end?}
            set s(viewa) [atoi [lindex $a 0]]
            set s(viewb) [atoi [lindex $a 1]]
            redisplay $w
        }
        LineHeight {
            if {$na != 1} {usage set LineHeight ?value?}
            set s(lh) [atoi [lindex $a 0]]
        }
        ButtonPress {
            if {$na != 3} {usage set ButtonPress ?button? ?x? ?y?}
            button_press $w [atoi [lindex $a 0]] [atoi [lindex $a 1]] [atoi [lindex $a 2]]
        }
        ButtonRelease {
            if {$na != 3} {usage set ButtonRelease ?button? ?x? ?y?}
            button_release $w [atoi [lindex $a 0]]
        }
        KeyPress {
            if {$na != 3} {usage set KeyPress ?key? ?x? ?y?}
            key_press $w [lindex $a 0] [atoi [lindex $a 1]] [atoi [lindex $a 2]]
        }
        KeyRelease {
            if {$na != 3} {usage set KeyRelease ?key? ?x? ?y?}
            key_release $w [lindex $a 0] [atoi [lindex $a 1]] [atoi [lindex $a 2]]
        }
        Motion {
            if {$na != 2} {usage set Motion ?x? ?y?}
            motion $w [atoi [lindex $a 0]] [atoi [lindex $a 1]]
        }
        Enter - Leave {
            if {$na != 0} {usage set $name}
        }
        CallBack {
            if {$na != 1} {usage set CallBack ?script?}
            set s(callback) [lindex $a 0]
        }
        Select {
            if {$na != 1} {usage set Select ?keyframe?}
            # sub_10027980: the selected keyframe id; 0 (an empty text) means none (-2)
            set s(sel) [atoi [lindex $a 0]]
            if {$s(sel) == 0} {set s(sel) -2}
            redisplay $w
        }
        SelectionClear {
            if {$na != 0} {usage set SelectionClear}
            set s(selection) {}
            redisplay $w
        }
        FramesPerSecond {
            if {$na != 1} {usage set FramesPerSecond ?value?}
            set s(fps) [atof [lindex $a 0]]
            redisplay $w
        }
        default {
            # not a verb of the dll (its set dispatcher answers "unknow command <name>"): keep the earlier stub's behaviour, remember the value, but say so
            log "set $name $a: not a verb of the animation widget (tix4180.dll sub_10023040 would fail with 'unknow command'); remembered and ignored"
            set s(unknown,$name) $a
        }
    }
    return ""
}

# sub_10023B20
proc ::togl_anim::get {w argv} {
    upvar #0 $w s
    if {[llength $argv] != 2} {return -code error "wrong # args: should be \"pathName get ?value?\""}
    switch -- [lindex $argv 1] {
        GridSize {return $s(gridsize)}
        GridShow {return $s(gridshow)}
        GridSnap {return $s(gridsnap)}
        TimeLine {return -code error "wrong # args: should be \"pathName Timeline ?DirectorId?\""}
        ValueMin {return [format %f $s(vmin)]}
        ValueMax {return [format %f $s(vmax)]}
        StartTime {return [format %f $s(start)]}
        ScaleTime {return [format %f $s(scale)]}
        ViewArea {return "$s(viewa) $s(viewb)"}
        LineHeight {return $s(lh)}
        CallBack {return $s(callback)}
    }
    set name [lindex $argv 1]
    log "get $name: not a verb of the animation widget; answering what an earlier set remembered"
    if {[info exists s(unknown,$name)]} {return $s(unknown,$name)}
    return ""
}

# ---- data model: rows (sub_10024CC0 Add, sub_100258D0 AddDone, sub_10024C00 Clear) ---------------------------------------------------------------------------------
# row types (the integer behind the type names of sub_10024CC0)
array set ::togl_anim::type_of {
    DIRECTOR 1 CONTAINER 2 GROUP 3 FLOAT 4 INT 5 FLAG 6 POSITION 7 SCALING 8 ROTATION 9 CONTAINER_GROUP 10 COLOR 11 ACTION 12 DEVICE_CHANNEL 13 DEVICE 14
    CAMERA 15 LIGHT 16 TARGA3200 17 SOUND 18 TARGA3200_CHANNEL 19 SOUND_CHANNEL 20 PUSH_BUTTON 21 CGP_CLIP 22 CGP_CLIP_CHANNEL 23
}

proc ::togl_anim::clear {w} {
    upvar #0 $w s
    foreach name [array names s row,*] {unset s($name)}
    set s(rows) {}
    set s(nrows) 0
}

# returns the text after the first blank at/after `from`, or "" and sets ok 0
proc ::togl_anim::after_blank {str} {
    set i [string first " " $str]
    if {$i < 0} {return [list 0 ""]}
    return [list 1 [string range $str [expr {$i + 1}] end]]
}

proc ::togl_anim::add_row {w key type segments keyframes optional} {
    upvar #0 $w s
    variable type_of
    set r [incr s(nrows)]
    lappend s(rows) $r
    set s(row,$r,key) [atoi [string range $key 1 end]]
    if {[info exists type_of($type)]} {set t $type_of($type)} else {puts "TCL_anim_editor: invalid channel_type <$type>"; set t 0}
    set s(row,$r,type) $t
    # defaults of sub_10028080
    array set d {a16 0.0 a20 0.0 swing 0 loop 0 count 0 solid 1 timeline -1 a40 0.0 ymin 0 ymax 0 xmin 0 xmax 0 visible 0 dirrow "" parent ""}
    foreach {k v} [array get d] {set s(row,$r,$k) $v}
    set s(row,$r,segs) {}
    set s(row,$r,kfs) {}
    set fps $s(fps)
    # segments: "start end start end ..." in seconds, stored as frames (int(time * fps)); a pair needs the blank after both numbers
    set str $segments
    while 1 {
        set c [atof $str]
        lassign [after_blank $str] ok rest
        if {!$ok} break
        set v [atof $rest]
        lassign [after_blank $rest] ok rest2
        if {!$ok} break
        set str $rest2
        lappend s(row,$r,segs) [list [tofr $c $fps] [tofr $v $fps] 0 0 0 0]
    }
    # keyframes: "id time [per type values]" repeated
    set str $keyframes
    set kfs {}
    while 1 {
        set id [atoi $str]
        lassign [after_blank $str] ok rest
        if {!$ok} break
        set tm [atof $rest]
        lassign [after_blank $rest] ok rest2
        if {!$ok} break
        set str $rest2
        set frame [tofr $tm $fps]
        set f16 0.0; set f20 0.0; set n1 ""; set n2 ""
        set done 0
        # the values are stored only once the blanks the dll looks for (strchr) are there; a key whose text breaks off stays at zero
        switch -- $t {
            1 {
                set v1 [atof $str]
                lassign [after_blank $str] ok str2
                if {!$ok} {set done 1} else {set f16 $v1; set f20 0.0; set str $str2}
            }
            12 - 21 {
                set v1 [atof $str]
                lassign [after_blank $str] ok s2
                if {!$ok} {set done 1} else {
                    set v2 [atof $s2]
                    lassign [after_blank $s2] ok s3
                    if {!$ok} {set done 1} else {set f16 $v1; set f20 $v2; set str $s3}
                }
            }
            13 - 19 - 20 - 23 {
                # start end {clipname} [{second text} for the sound channel]; start and end are scaled to frames
                set v1 [atof $str]
                lassign [after_blank $str] ok s2
                if {!$ok} {set done 1} else {
                    set v2 [atof $s2]
                    lassign [after_blank $s2] ok s3
                    if {!$ok} {set done 1} else {
                        set o [string first "\{" $s3]
                        set cl [string first "\}" $s3]
                        if {$o < 0 || $cl < 0} {set done 1} else {
                            lassign [after_blank [string range $s3 $cl end]] ok str3
                            if {!$ok} {set done 1} else {
                                set f16 [tofr $v1 $fps]
                                set f20 [tofr $v2 $fps]
                                # literal: the dll copies (position of the closing brace - 1) - (position of the opening brace + 1) characters, i.e. one less than the text between the braces
                                if {$cl - $o - 2 > 0} {set n1 [string range $s3 [expr {$o + 1}] [expr {$cl - 2}]]}
                                set str $str3
                                if {$t == 20} {
                                    set i [string first " " $str]
                                    if {$i < 0} {set done 1} else {
                                        set len [expr {$i - 2}]
                                        if {$len > 1} {set n2 [string range $str 1 $len]}
                                        set str [string range $str [expr {$i + 1}] end]
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        lappend kfs [list $id $frame $f16 $f20 $n1 $n2 0 0 0 0]
        if {$done || $str eq ""} break
    }
    set s(row,$r,kfs) $kfs
    # the optional string by type (the tail of sub_10024CC0)
    switch -- $t {
        1 {
            set s(row,$r,a20) [tofr [atof $optional] $fps]
            lassign [after_blank $optional] ok rest
            if {$ok} {set s(row,$r,timeline) [tofr [atof $rest] $fps]}
        }
        2 {
            set s(row,$r,a20) [tofr [atof $optional] $fps]
            lassign [after_blank $optional] ok rest
            if {$ok} {set s(row,$r,a16) [tofr [atof $rest] $fps]}
        }
        3 {set s(row,$r,solid) [atoi $optional]}
        4 - 5 - 6 - 7 - 8 - 9 - 11 {
            set s(row,$r,swing) [atoi $optional]
            lassign [after_blank $optional] ok rest
            if {$ok} {
                set s(row,$r,loop) [atoi $rest]
                lassign [after_blank $rest] ok rest2
                if {$ok} {set s(row,$r,count) [atoi $rest2]}
            }
        }
        14 - 22 {set s(row,$r,a40) [tofr [atof $optional] $fps]}
    }
    return $r
}

# sub_100258D0: every row below a director knows it, every row below a container-like row knows that
proc ::togl_anim::add_done {w} {
    upvar #0 $w s
    set dir ""
    set cont ""
    foreach r $s(rows) {
        if {$s(row,$r,type) == 1} {
            set dir $r
        } else {
            set s(row,$r,dirrow) $dir
            if {$s(row,$r,type) in {2 14 15 17 22 18 12 16}} {set cont $r} else {set s(row,$r,parent) $cont}
        }
    }
}

proc ::togl_anim::find_row {w key} {
    upvar #0 $w s
    foreach r $s(rows) {if {$s(row,$r,key) == $key} {return $r}}
    return ""
}

# ---- selection of keyframes (sub_10027A40 clear, 10027A90 add, 10027B80 remove, 10027C10 test), pairs {keyframe-id row-key} -----------------------------------------------
proc ::togl_anim::sel_has {w kf row} {upvar #0 $w s; return [expr {[lsearch -exact $s(selection) [list $kf $row]] >= 0}]}
proc ::togl_anim::sel_add {w kf row} {upvar #0 $w s; lappend s(selection) [list $kf $row]}
proc ::togl_anim::sel_remove {w kf row} {
    upvar #0 $w s
    set i [lsearch -exact $s(selection) [list $kf $row]]
    if {$i >= 0} {set s(selection) [lreplace $s(selection) $i $i]}
}
# sub_10027C90: the frame of a keyframe of a row, -1 when it does not exist
proc ::togl_anim::kf_frame {w rowkey kf} {
    upvar #0 $w s
    set r [find_row $w $rowkey]
    if {$r eq ""} {return -1.0}
    foreach k $s(row,$r,kfs) {if {[lindex $k 0] == $kf} {return [expr {double([lindex $k 1])}]}}
    return -1.0
}
# sub_10027D10: the smallest frame of the selected keyframes
proc ::togl_anim::sel_min_frame {w} {
    upvar #0 $w s
    set m 1.0e10
    foreach p $s(selection) {
        set f [kf_frame $w [lindex $p 1] [lindex $p 0]]
        if {$f != -1.0 && $f < $m} {set m $f}
    }
    return $m
}
# sub_10027DA0: the selection as `{ #kf #row } ` words
proc ::togl_anim::sel_text {w} {
    upvar #0 $w s
    set out ""
    foreach p $s(selection) {append out [format "\{ #%d #%d \} " [lindex $p 0] [lindex $p 1]]}
    return $out
}

# ---- callbacks --------------------------------------------------------------------------------------------------------------------------------------------------
# Tcl_Eval(interp, "<CallBack> { <text> }"): returns the Tcl result code (0 = ok); the dll continues its state change only when the script returned 0
proc ::togl_anim::callback {w text} {
    upvar #0 $w s
    if {$s(callback) eq ""} {return 0}
    set code [catch {uplevel #0 "$s(callback) \{ $text \}"} result]
    if {$code != 0 && $code != 3 && $code != 2} {catch {puts stderr "\[togl_anim\] callback error: $result"}}
    return $code
}

# ---- display (sub_10022EF0) -------------------------------------------------------------------------------------------------------------------------------------
proc ::togl_anim::display {w} {
    upvar #0 $w s
    unset -nocomplain s(redraw_id)
    if {![info exists s(path)] || ![winfo exists $s(path)]} {return}
    set c ::$s(path)__togl_canvas
    $c delete all
    $c configure -background [rgb 0.69 0.69 0.69]
    draw_grid $w $c                       ;# sub_10024820
    if {$s(emode) != 2} {draw_rows $w $c} ;# sub_10024AA0 (the spline mode draws nothing: nullsub_6)
    draw_ruler $w $c                      ;# sub_10023DD0
}

proc ::togl_anim::fillrect {w c x0 y0 x1 y1 color {stipple ""}} {
    # sub_10029760: a GL quad (x0,y0)-(x1+1,y1+1)
    upvar #0 $w s
    set H $s(height)
    set opts [list -fill $color -outline ""]
    if {$stipple ne ""} {lappend opts -stipple $stipple}
    $c create rectangle $x0 [expr {$H - ($y1 + 1)}] [expr {$x1 + 1}] [expr {$H - $y0}] {*}$opts
}
proc ::togl_anim::linerect {w c x0 y0 x1 y1 color} {
    # sub_100298B0: a GL line loop
    upvar #0 $w s
    set H $s(height)
    $c create rectangle $x0 [expr {$H - $y1}] $x1 [expr {$H - $y0}] -outline $color -fill ""
}
proc ::togl_anim::vline {w c x y0 y1 color {dash ""}} {
    upvar #0 $w s
    set H $s(height)
    set opts [list -fill $color]
    if {$dash ne ""} {lappend opts -dash $dash}
    $c create line $x [expr {$H - $y0}] $x [expr {$H - $y1}] {*}$opts
}

# sub_10024820: vertical grid lines every GridSize frames (only while a grid cell is at least 3 pixels wide)
proc ::togl_anim::draw_grid {w c} {
    upvar #0 $w s
    if {!$s(gridshow)} return
    set g $s(gridsize)
    if {$g * $s(scale) < 3.0 || $g <= 0} return
    set f0 [expr {$g * int(double(int(0.0 / $s(scale) + $s(start))) / $g)}]
    if {$f0 < 0} {set f0 0}
    set f1 [expr {$g + $g * int(double(int(double($s(width)) / $s(scale) + $s(start))) / $g)}]
    for {set f $f0} {$f < $f1} {incr f $g} {
        set x [expr {int(int($f - $s(start)) * $s(scale)) + 0.5}]
        # from y 0 to the height of the window (this[15] of sub_10024820)
        vline $w $c $x 0 $s(height) [rgb 0.5 0.5 0.5]
    }
}

# the row colours of sub_10028580 by type
proc ::togl_anim::seg_color {t} {
    switch -- $t {
        2 - 10 {return [rgb 0.504 0.504 0.504]}
        3 {return [rgb 0.6 0.4 0.4]}
        14 {return [rgb 0.5 0.625 0.625]}
        15 {return [rgb 0.625 0.5 0.625]}
        16 {return [rgb 0.5 0.5 0.625]}
        17 {return [rgb 0.625 0.5 0.5]}
        18 {return [rgb 0.425 0.425 0.425]}
        22 {return [rgb 0.6 0.6 0.3]}
        default {return [rgb 0.3 0.6 0.3]}
    }
}

# sub_10024AA0: the visible rows from the top of the window downwards
proc ::togl_anim::draw_rows {w c} {
    upvar #0 $w s
    set lh $s(lh)
    if {$lh <= 0} return
    set skip [expr {$s(viewa) / $lh}]
    set rows $s(rows)
    set i 0
    # rows scrolled out above the window
    while {$i < [llength $rows] && $skip > 0} {
        set s(row,[lindex $rows $i],visible) 0
        incr i
        incr skip -1
    }
    set off [expr {$lh - ($s(viewa) % $lh)}]
    set count [expr {$s(height) / $lh + 1}]
    set last ""
    while {$i < [llength $rows] && $count >= 0} {
        set r [lindex $rows $i]
        set s(row,$r,visible) 1
        set last $r
        draw_row $w $c $r [expr {$s(height) - $off}]
        incr off $lh
        incr count -1
        incr i
    }
    for {} {$i < [llength $rows]} {incr i} {set s(row,[lindex $rows $i],visible) 0}
    # the rest of the window: the time line of the last drawn row continues through the empty rows (sub_1002A360, only when a row was drawn)
    while {$last ne "" && $count > 0} {
        draw_timeline $w $c $last [expr {$s(height) - $off}]
        incr off $lh
        incr count -1
    }
}

# sub_1002A360: the red line of the current time line in a row; the director of the row decides the frame (a row without a director uses its own)
proc ::togl_anim::draw_timeline {w c r y} {
    upvar #0 $w s
    set dir $s(row,$r,dirrow)
    if {$dir ne ""} {set tl $s(row,$dir,timeline)} else {set tl $s(row,$r,timeline)}
    set x [px $w $tl]
    if {$x >= 0 && $s(width) >= $x} {vline $w $c [expr {$x + 0.5}] $y [expr {$y + $s(lh)}] [rgb 0.8 0 0]}
}

# sub_10028580: one row at GL y `y` (its lower edge)
proc ::togl_anim::draw_row {w c r y} {
    upvar #0 $w s
    set t $s(row,$r,type)
    set lh $s(lh)
    set top [expr {$lh + $y}]
    set base 0.0
    set dir $s(row,$r,dirrow)
    set parent $s(row,$r,parent)
    # the offset of the director and of the container above (the two bars at the start of the row; a director row has its own start offset in the first one)
    if {($dir ne "" && $s(row,$dir,a20) != 0) || $s(row,$r,a20) != 0} {
        if {$dir ne ""} {set s(row,$r,a20) $s(row,$dir,a20)}
        set x0 [expr {int(int(-$s(start)) * $s(scale))}]
        set xo [px $w $s(row,$r,a20)]
        if {$xo >= 0} {fillrect $w $c $x0 [expr {$y + 5}] [expr {$xo - 1}] [expr {$top - 5}] [rgb 0.25 0.25 0.4]}
        set base $s(row,$r,a20)
    }
    if {$t == 1} {return [draw_director $w $c $r $y]}
    if {($parent ne "" && $s(row,$parent,a16) != 0) || ($t == 2 && $s(row,$r,a16) != 0)} {
        if {$parent ne "" && $s(row,$parent,a16) != 0} {set off $s(row,$parent,a16)} else {set off $s(row,$r,a16)}
        set xs [px $w $base]
        set xe [px $w [expr {$base + $off}]]
        if {$xe >= 0} {fillrect $w $c $xs [expr {$y + 5}] [expr {$xe - 1}] [expr {$top - 5}] [rgb 0.4 0.2 0.2]}
        set base [expr {$base + $off}]
    }
    set sbase $base
    if {$t in {2 14 15 16 17 18 22}} {set sbase 0.0}
    if {$t in {13 19 20 23}} {return [draw_device_row $w $c $r $y $base]}
    set segs $s(row,$r,segs)
    if {$t != 12 && $t != 21} {
        set stipple ""
        if {!$s(row,$r,solid)} {set stipple gray50}
        set n 0
        set newsegs {}
        foreach sg $segs {
            lassign $sg a b
            set xa [px $w [expr {$sbase + $a}]]
            set xb [px $w [expr {$sbase + $b}]]
            fillrect $w $c $xa [expr {$y + 5}] $xb [expr {$top - 5}] [seg_color $t] $stipple
            if {$xb - $xa > 8 && $s(row,$r,solid) && $t ni {14 17 18 22}} {
                fillrect $w $c $xa [expr {$y + 5}] [expr {$xa + 3}] [expr {$top - 5}] [rgb 0.9 0.9 0]
                fillrect $w $c [expr {$xb - 3}] [expr {$y + 5}] $xb [expr {$top - 5}] [rgb 0.9 0.9 0]
            }
            # hit rectangle of the segment: y [y + 5, top - 5], x [xa, xb]
            lappend newsegs [list $a $b [expr {$y + 5}] [expr {$top - 5}] $xa $xb]
            incr n
        }
        set s(row,$r,segs) $newsegs
    }
    # extents of the row for the hit test (before the keyframes overwrite them)
    set s(row,$r,xmin) 0
    set s(row,$r,xmax) 0
    if {[llength $s(row,$r,segs)] > 0} {
        set s(row,$r,xmin) [expr {[px $w [expr {$sbase + [lindex $s(row,$r,segs) 0 0]}]] - 3}]
        set s(row,$r,xmax) [expr {[px $w [expr {$sbase + [lindex $s(row,$r,segs) end 1]}]] + 3}]
    }
    # swing and loop of a channel: the mirrored copy and the repeats after the last key
    set kfs $s(row,$r,kfs)
    if {($s(row,$r,swing) != 0 || $s(row,$r,loop) != 0) && [llength $kfs] > 0} {
        set last [lindex $kfs end 1]
        if {$s(row,$r,swing) != 0} {
            set xa [px $w [expr {$last + $sbase}]]
            set xb [px $w [expr {$sbase + 2.0 * $last}]]
            fillrect $w $c $xa [expr {$y + 5}] $xb [expr {$top - 5}] [rgb 0.3 0.3 0.6]
            set last [expr {2.0 * $last}]
        }
        if {$s(row,$r,loop) != 0} {
            for {set i 1} {$i < $s(row,$r,count)} {incr i} {
                set xr [px $w [expr {($i + 1) * $last + $sbase}]]
                if {$xr >= 0} {
                    set xl [px $w [expr {$i * $last + $sbase}]]
                    if {$xl > $s(width)} break
                    linerect $w $c $xl [expr {$y + 5}] $xr [expr {$top - 5}] [rgb 0.3 0.3 0.6]
                }
            }
        }
    }
    # the event lines of the director (sub_1002A110)
    if {$dir ne ""} {draw_director_lines $w $c $dir $y}
    # the keyframes (black quads, a teal line, the selection outline)
    set newkfs {}
    set sel_x -1000.0
    foreach k $kfs {
        lassign $k id frame f16 f20 n1 n2
        set xe [px $w [expr {$base + $frame}]]
        if {$s(sel) == $id} {set sel_x $xe}
        if {$t == 12 || $t == 21} {
            if {$f16 == 0.0} {fillrect $w $c [expr {$xe - 3}] [expr {$y + 2}] [expr {$xe + 3}] [expr {$top - 2}] [rgb 0 0 0]} else {draw_triangle $w $c [expr {$xe - 3}] [expr {$y + 2}] [expr {$xe + 3}] [expr {$top - 2}] [rgb 0 0 0]}
            if {$f20 == 1.0} {for {set i 0} {$i < 6} {incr i} {hline $w $c [expr {$xe - 3}] $xe [expr {$top - 2 - $i}] [rgb 0.9 0.9 0]}}
            if {$f20 == 2.0} {for {set i 0} {$i < 6} {incr i} {hline $w $c [expr {$xe + 1}] [expr {$xe + 4}] [expr {$top - 2 - $i}] [rgb 0.9 0.9 0]}}
        } else {
            fillrect $w $c [expr {$xe - 3}] [expr {$y + 2}] [expr {$xe + 3}] [expr {$top - 2}] [rgb 0 0 0]
        }
        vline $w $c [expr {$xe + 0.5}] [expr {$y + 3}] [expr {$top - 2}] [rgb 0 0.7 0.7]
        if {[sel_has $w $id $s(row,$r,key)]} {outline $w $c [expr {$xe - 3}] [expr {$y + 2}] [expr {$xe + 3}] [expr {$top - 2}] [rgb 0.25 0.25 0.7]}
        # hit rectangle of the keyframe: y [y + 2, top - 2], x [xe - 3, xe + 3]
        lappend newkfs [list $id $frame $f16 $f20 $n1 $n2 [expr {$y + 2}] [expr {$top - 2}] [expr {$xe - 3}] [expr {$xe + 3}]]
    }
    set s(row,$r,kfs) $newkfs
    if {$sel_x != -1000.0} {outline $w $c [expr {$sel_x - 3}] [expr {$y + 2}] [expr {$sel_x + 3}] [expr {$top - 2}] [rgb 0.8 0 0]}
    set s(row,$r,ymin) $y
    set s(row,$r,ymax) $top
    if {[llength $newkfs] > 0} {
        set s(row,$r,xmin) [expr {[px $w [expr {$base + [lindex $newkfs 0 1]}]] - 3}]
        set s(row,$r,xmax) [expr {[px $w [expr {$base + [lindex $newkfs end 1]}]] + 3}]
    }
    draw_timeline $w $c $r $y
}

proc ::togl_anim::hline {w c x0 x1 y color} {
    upvar #0 $w s
    set H $s(height)
    $c create line $x0 [expr {$H - $y}] $x1 [expr {$H - $y}] -fill $color
}
# sub_100297C0: two nested outlines, one pixel apart
proc ::togl_anim::outline {w c x0 y0 x1 y1 color} {
    upvar #0 $w s
    set H $s(height)
    $c create rectangle [expr {$x0 - 0.5}] [expr {$H - ($y1 + 1.5)}] [expr {$x1 + 1.5}] [expr {$H - ($y0 - 0.5)}] -outline $color -fill ""
    $c create rectangle [expr {$x0 - 1.5}] [expr {$H - ($y1 + 2.5)}] [expr {$x1 + 2.5}] [expr {$H - ($y0 - 1.5)}] -outline $color -fill ""
}
# sub_10029900: a triangle with its apex at the bottom
proc ::togl_anim::draw_triangle {w c x0 y0 x1 y1 color} {
    upvar #0 $w s
    set H $s(height)
    set xm [expr {($x0 + $x1 + 1.0) * 0.5}]
    $c create polygon $xm [expr {$H - $y0}] [expr {$x1 + 1}] [expr {$H - ($y1 + 1)}] $x0 [expr {$H - ($y1 + 1)}] -fill $color -outline ""
}

# sub_1002A110: the lines of a director's event keys through the rows below it (STOP black, PAUSE dotted)
proc ::togl_anim::draw_director_lines {w c dir y} {
    upvar #0 $w s
    set top [expr {$y + $s(lh)}]
    foreach k $s(row,$dir,kfs) {
        lassign $k id frame f16
        set v [expr {int($f16)}]
        set x [expr {[px $w [expr {$frame + $s(row,$dir,a20)}]] + 0.5}]
        if {$v == 0} {
            vline $w $c $x $y $top [rgb 0 0 0]
        } elseif {$v == 3} {
            vline $w $c $x $y $top [rgb 0 0 0] {2 2}
        }
    }
}

# sub_10029970: a director row, its segments dark grey, its event keys
proc ::togl_anim::draw_director {w c r y} {
    upvar #0 $w s
    set lh $s(lh)
    set top [expr {$lh + $y}]
    set newsegs {}
    foreach sg $s(row,$r,segs) {
        lassign $sg a b
        set xa [px $w $a]
        set xb [px $w $b]
        fillrect $w $c $xa [expr {$y + 4}] $xb [expr {$top - 4}] [rgb 0.313 0.313 0.313]
        lappend newsegs [list $a $b [expr {$y + 4}] [expr {$top - 4}] $xa $xb]
    }
    set s(row,$r,segs) $newsegs
    set xmin 99999999
    set xmax -1
    if {[llength $newsegs] > 0} {
        set xmin [px $w [lindex $newsegs 0 0]]
        set xmax [px $w [lindex $newsegs end 1]]
    }
    set newkfs {}
    foreach k $s(row,$r,kfs) {
        lassign $k id frame f16 f20 n1 n2
        set xe [px $w [expr {$frame + $s(row,$r,a20)}]]
        if {int($f16) == 0} {
            draw_triangle $w $c [expr {$xe - 3}] [expr {$y + 2}] [expr {$xe + 3}] [expr {$top - 2}] [rgb 0 0 0]
            vline $w $c [expr {$xe + 0.5}] $y [expr {$y + 2}] [rgb 0 0 0]
        } else {
            fillrect $w $c [expr {$xe - 3}] [expr {$y + 2}] [expr {$xe + 3}] [expr {$top - 2}] [rgb 0 0 0]
        }
        if {$f20 == 1.0} {for {set i 0} {$i < 6} {incr i} {hline $w $c [expr {$xe - 3}] $xe [expr {$top - 2 - $i}] [rgb 0.9 0.9 0]}}
        if {$f20 == 2.0} {for {set i 0} {$i < 6} {incr i} {hline $w $c [expr {$xe + 1}] [expr {$xe + 4}] [expr {$top - 2 - $i}] [rgb 0.9 0.9 0]}}
        if {$s(sel) == $id} {
            if {int($f16) != 0} {outline $w $c [expr {$xe - 3}] [expr {$y + 2}] [expr {$xe + 3}] [expr {$top - 2}] [rgb 0.8 0 0]} else {outline $w $c [expr {$xe - 3}] [expr {$y + 2}] [expr {$xe + 3}] [expr {$top - 2}] [rgb 0.8 0 0]}
        }
        lappend newkfs [list $id $frame $f16 $f20 $n1 $n2 [expr {$y + 2}] [expr {$top - 2}] [expr {$xe - 3}] [expr {$xe + 3}]]
    }
    set s(row,$r,kfs) $newkfs
    if {[llength $newkfs] > 0} {
        set kmin [lindex $newkfs 0 8]
        set kmax [lindex $newkfs end 9]
        if {$kmin < $xmin} {set xmin $kmin}
        if {$kmax > $xmax} {set xmax $kmax}
    }
    set s(row,$r,xmin) $xmin
    set s(row,$r,xmax) $xmax
    set s(row,$r,ymin) $y
    set s(row,$r,ymax) $top
    draw_marks $w $c $s(row,$r,key) $y $s(row,$r,a20)
    draw_timeline $w $c $r $y
}

# sub_1002A800: the two time marks of the director picked with the `t` key
proc ::togl_anim::draw_marks {w c key y offset} {
    upvar #0 $w s
    variable mark_a
    variable mark_b
    variable mark_dir
    variable rect_a
    variable rect_b
    if {$key != $mark_dir} return
    set lo [expr {$y + 2}]
    set hi [expr {$s(lh) + $y - 2}]
    if {$mark_a != -1.0} {
        set x [px $w [expr {$mark_a + $offset}]]
        fillrect $w $c [expr {$x - 3}] $lo [expr {$x + 3}] $hi [rgb 0.7 0.5 0.1]
        set rect_a [list [expr {$y + 2}] $hi [expr {$x - 3}] [expr {$x + 3}]]
        vline $w $c [expr {$x + 0.5}] [expr {$y + 3}] $hi [rgb 0 0 0]
    }
    if {$mark_b != -1.0} {
        set xa [px $w [expr {$mark_a + $offset}]]
        set x [px $w [expr {$mark_b + $offset}]]
        fillrect $w $c [expr {$x - 3}] $lo [expr {$x + 3}] $hi [rgb 0.7 0.5 0.1]
        set rect_b [list [expr {$y + 2}] $hi [expr {$x - 3}] [expr {$x + 3}]]
        vline $w $c [expr {$x + 0.5}] [expr {$y + 3}] $hi [rgb 0 0 0]
        fillrect $w $c [expr {$xa + 3}] [expr {$y + 5}] [expr {$x - 3}] [expr {$hi - 3}] [rgb 0.7 0.5 0.1]
    }
}

# time code of the clip labels: "%02d:%02d:%02d:%02d" of a frame count with the integer frame rate n (hours, minutes, seconds, (frame / 2) % (n / 2)) -- as the sprintf of sub_1002AB70
proc ::togl_anim::timecode {frames fps} {
    set n [expr {int(floor($fps))}]
    if {$n < 1} {return "--:--:--:--"}
    return [format "%02d:%02d:%02d:%02d" [expr {$frames / (3600 * $n)}] [expr {$frames / (60 * $n) % 60}] [expr {$frames / $n % 60}] [expr {$frames / 2 % ($n / 2 > 0 ? $n / 2 : 1)}]]
}

# sub_1002AB70 (device, sound, Targa and CGP channel rows): the clips as boxes with name and time codes; `base` is the offset of the row (a3)
proc ::togl_anim::draw_device_row {w c r y base} {
    upvar #0 $w s
    set t $s(row,$r,type)
    set lh $s(lh)
    if {$t == 20} {set lo $y; set hi [expr {$y + $lh}]} else {set lo [expr {$y + 2}]; set hi [expr {$lh + $y - 2}]}
    set right -9999999
    set newkfs {}
    set a40 $s(row,$r,a40)
    foreach k $s(row,$r,kfs) {
        lassign $k id frame start end name n2
        set len [expr {$end - $start}]
        set f [expr {int($base + $frame)}]
        set x0 [px $w [expr {$f - $a40}]]
        set xa [px $w $f]
        set x1 [px $w [expr {$f + $len}]]
        # the earlier clip ends left of this one's start and the start is not before the frame 0: green, else orange
        if {$right <= $x0 && ($f - $a40) >= 0} {set col [rgb 0.25 0.4 0.25]} else {set col [rgb 0.6 0.4 0.25]}
        if {$x0 != $xa} {fillrect $w $c $x0 $lo $xa [expr {$lo + 2}] $col}
        fillrect $w $c $xa $lo $x1 $hi $col
        set width [expr {$x1 - $xa}]
        if {$width > 8} {
            fillrect $w $c $xa $lo [expr {$xa + 3}] $hi [rgb 0.9 0.9 0]
            fillrect $w $c [expr {$x1 - 3}] $lo $x1 $hi [rgb 0.9 0.9 0]
        }
        if {$t in {13 19 23}} {
            set tw 0
            if {$name ne ""} {
                set tw [font measure {Helvetica 8} $name]
                if {$tw + 11 < $width} {
                    $c create text [expr {int($width * 0.5 + $xa)}] [expr {$s(height) - int($lo + 3.0)}] -text $name -anchor s -font {Helvetica 8} -fill [rgb 0 0 0]
                }
            }
            set t1 [timecode [expr {int($start)}] $s(fps)]
            if {$tw + 2 * [font measure {Helvetica 8} $t1] + 16 < $width} {
                $c create text [expr {$xa + 5}] [expr {$s(height) - int($lo + 3.0)}] -text $t1 -anchor sw -font {Helvetica 8} -fill [rgb 0 0 0]
                $c create text [expr {$x1 - 5}] [expr {$s(height) - int($lo + 3.0)}] -text [timecode [expr {int($end)}] $s(fps)] -anchor se -font {Helvetica 8} -fill [rgb 0 0 0]
            }
        }
        if {[sel_has $w $id $s(row,$r,key)]} {outline $w $c $xa $lo $x1 $hi [rgb 0.25 0.25 0.7]}
        if {$s(sel) == $id} {outline $w $c $xa $lo $x1 $hi [rgb 0.8 0 0]}
        set right $x1
        lappend newkfs [list $id $frame $start $end $name $n2 $lo $hi $xa $x1]
    }
    set s(row,$r,kfs) $newkfs
    if {$s(row,$r,dirrow) ne ""} {draw_director_lines $w $c $s(row,$r,dirrow) $y}
    set s(row,$r,ymin) $y
    set s(row,$r,ymax) [expr {$y + $lh}]
    if {[llength $newkfs] > 0} {
        set s(row,$r,xmin) [lindex $newkfs 0 8]
        set s(row,$r,xmax) [lindex $newkfs end 9]
    } else {
        set s(row,$r,xmin) -1
        set s(row,$r,xmax) -1
    }
    draw_timeline $w $c $r $y
}

# sub_10024510: the "nice" step of the ruler. mode 1 rounds 1 / 2 / 5 / 10 at 1.5 / 3 / 7, mode 0 at 1 / 2 / 5
proc ::togl_anim::nice {a mode} {
    set p [expr {pow(10.0, floor(log10($a)))}]
    set r [expr {$a / $p}]
    if {$mode} {
        if {$r < 1.5} {return [expr {$p * 1.0}]}
        if {$r < 3.0} {return [expr {$p * 2.0}]}
        if {$r >= 7.0} {return [expr {$p * 10.0}]}
        return [expr {$p * 5.0}]
    }
    if {$r <= 1.0} {return [expr {$p * 1.0}]}
    if {$r <= 2.0} {return [expr {$p * 2.0}]}
    if {$r > 5.0} {return [expr {$p * 10.0}]}
    return [expr {$p * 5.0}]
}

# sub_10023DD0: the ruler along the lower edge (18 pixels), tick marks and labels in seconds, frames or fields
proc ::togl_anim::draw_ruler {w c} {
    upvar #0 $w s
    set H $s(height)
    # the quad (0,0) (width,0) (width,18) (0,18)
    $c create rectangle 0 [expr {$H - 18}] $s(width) $H -fill [rgb 0.69 0.69 0.69] -outline ""
    set f0 [expr {int(0.0 / $s(scale) + $s(start))}]
    set f1 [expr {int(double($s(width)) / $s(scale) + $s(start))}]
    # this[18] 0 = SECOND, 1 = FRAME (half of the frame count, C integer division), 2 = anything else (FIELD): the plain frame count -- literal from sub_10023DD0
    switch -- $s(tsf) {
        0 {set t0 [expr {double($f0) / $s(fps)}]; set t1 [expr {double($f1) / $s(fps)}]}
        1 {set t0 [expr {double($f0 / 2)}]; set t1 [expr {double($f1 / 2)}]}
        default {set t0 [expr {double($f0)}]; set t1 [expr {double($f1)}]}
    }
    set labels [expr {$s(width) / 25}]
    if {$labels > 1 && $t1 > $t0} {
        set range [expr {$t1 - $t0}]
        # Hex-Rays loses the x87 results of the two calls; the assembly (100240AC .. 100240CE) divides the first result by the label count - 1 and passes that to the second call:
        # step = nice(nice(range, 0) / (labels - 1), 1)   (Heckbert's loose labels)
        set step [nice [expr {[nice $range 0] / ($labels - 1)}] 1]
        set first [expr {floor($t0 / $step) * $step}]
        set last [expr {ceil($t1 / $step) * $step + $step * 0.5}]
        set decimals [expr {int(-floor(log10($step)))}]
        if {$decimals < 0} {set decimals 0}
        set fmt "%.${decimals}f"
        for {set tv $first} {$tv < $last} {set tv [expr {$tv + $step}]} {
            if {$tv < 0.0} continue
            switch -- $s(tsf) {
                0 {set fr [expr {int($tv * $s(fps))}]; set x [expr {int(int($fr - $s(start)) * $s(scale)) + 0.5}]}
                1 {set x [expr {int(int(int($tv + $tv) - $s(start)) * $s(scale)) + 0.5}]}
                default {set x [expr {int(int(int($tv) - $s(start)) * $s(scale)) + 0.5}]}
            }
            vline $w $c $x 0 6 [rgb 0 0 0]
            $c create text $x [expr {$H - 8}] -text [format $fmt $tv] -anchor s -font {Helvetica 8} -fill [rgb 0 0 0]
        }
    }
    # the time line of the current director (or of the first one) in the ruler
    set tl -1
    if {$s(cur) == -1} {
        if {[llength $s(rows)] > 0} {set tl $s(row,[lindex $s(rows) 0],timeline)}
    } else {
        foreach r $s(rows) {if {$s(row,$r,type) == 1 && $s(row,$r,key) == $s(cur)} {set tl $s(row,$r,timeline); break}}
    }
    if {$tl >= 0} {
        set x [px $w $tl]
        if {$x >= 0 && $x <= $s(width)} {vline $w $c [expr {$x + 0.5}] 0 18 [rgb 0.8 0 0]}
    }
}

# ---- hit test (sub_10027890, sub_1002A4E0) ----------------------------------------------------------------------------------------------------------------------
# Returns the dll's code: 0 nothing, 1 a segment, 2 a keyframe, 3 / 4 the left / right edge of a segment or clip, 5 / 6 a time mark of a director.
# Side effects like the dll: hitrow (+92), hitkey (+96), hitseg (+100), hover (+66724).
proc ::togl_anim::hit {w x ypix} {
    upvar #0 $w s
    set s(hitrow) -1
    set s(hover) ""
    set y [expr {$s(height) - $ypix}]
    set found ""
    foreach r $s(rows) {
        if {$s(row,$r,visible) && $y >= $s(row,$r,ymin) && $y <= $s(row,$r,ymax)} {set found $r; break}
    }
    if {$found eq ""} {
        if {$s(hitrow) == -1 && [llength $s(rows)] > 0} {set s(hitrow) $s(row,[lindex $s(rows) end],key)}
        return 0
    }
    set s(hitrow) $s(row,$found,key)
    if {$y >= $s(row,$found,ymin) && $y <= $s(row,$found,ymax) && $x >= $s(row,$found,xmin) && $x <= $s(row,$found,xmax)} {
        set s(hover) $found
        return [hit_detail $w $found $x $y]
    }
    return 0
}

proc ::togl_anim::hit_detail {w r x y} {
    upvar #0 $w s
    variable rect_a
    variable rect_b
    variable mark_a
    variable mark_b
    set t $s(row,$r,type)
    # keyframes from the last to the first (the topmost drawn)
    set kfs $s(row,$r,kfs)
    for {set i [expr {[llength $kfs] - 1}]} {$i >= 0} {incr i -1} {
        lassign [lindex $kfs $i] id frame f16 f20 n1 n2 ymin ymax xmin xmax
        if {$y < $ymin || $y > $ymax || $x < $xmin || $x > $xmax} continue
        set res 2
        if {$t in {13 19 20 23}} {
            if {$xmax - $xmin > 8} {
                if {$x < $xmin + 3} {set res 3}
                if {$x > $xmax - 3} {set res 4}
            }
        }
        set s(hitkey) $id
        return $res
    }
    if {$t == 1} {
        if {$mark_a != -1.0 && $y >= [lindex $rect_a 0] && $y <= [lindex $rect_a 1] && $x >= [lindex $rect_a 2] && $x <= [lindex $rect_a 3]} {
            set s(hitkey) -1; set s(hitseg) -1
            return 5
        }
        if {$mark_b != -1.0 && $y >= [lindex $rect_b 0] && $y <= [lindex $rect_b 1] && $x >= [lindex $rect_b 2] && $x <= [lindex $rect_b 3]} {
            set s(hitkey) -1; set s(hitseg) -1
            return 6
        }
        return 0
    }
    set n 0
    foreach sg $s(row,$r,segs) {
        lassign $sg a b ymin ymax xmin xmax
        if {$y >= $ymin && $y <= $ymax && $x >= $xmin && $x <= $xmax} {
            set res 1
            if {$t ni {14 17 18 22} && $xmax - $xmin > 8} {
                if {$x < $xmin + 3} {set res 3}
                if {$x > $xmax - 3} {set res 4}
            }
            set s(hitseg) $n
            set s(hitkey) -1
            return $res
        }
        incr n
    }
    return 0
}

# ---- mouse (sub_10025980 press, sub_100262C0 release, sub_100269E0 motion) ---------------------------------------------------------------------------------------
proc ::togl_anim::mark_pick {key frame} {
    # sub_1002A700: the first click sets mark a, the second mark b; a third starts again; equal marks vanish; the marks are kept in ascending order
    variable mark_a
    variable mark_b
    variable mark_dir
    if {$mark_dir != $key} {set mark_a -1.0; set mark_b -1.0}
    set mark_dir $key
    if {$mark_a == -1.0} {
        set mark_a [expr {double($frame)}]
    } elseif {$mark_b == -1.0} {
        set mark_b [expr {double($frame)}]
    } else {
        set mark_b -1.0
        set mark_a [expr {double($frame)}]
    }
    if {$mark_a != -1.0 && $mark_b != -1.0} {
        if {$mark_a == $mark_b} {
            set mark_a -1.0; set mark_b -1.0
        } elseif {$mark_a >= $mark_b} {
            lassign [list $mark_b $mark_a] mark_a mark_b
        }
    }
}

proc ::togl_anim::button_press {w button x y} {
    upvar #0 $w s
    variable mark_a
    variable mark_b
    variable mark_dir
    switch -- $button {
        1 {
            set s(buttons) [expr {$s(buttons) | 1}]
            set s(px) $x
            set s(py) $y
            if {$s(flags) & 3} {
                set s(zx) $x
                set s(mode) 2
                return
            }
            set code [hit $w $x $y]
            switch -- $code {
                0 {
                    set s(mode) 1
                    set s(press_row) $s(hitrow)
                    set r [find_row $w $s(hitrow)]
                    if {$r eq ""} {motion $w $x $y; return}
                    if {$s(row,$r,type) == 1 && ($s(flags) & 0x20)} {
                        set f [frame_at $w $x]
                        mark_pick $s(row,$r,key) [expr {$f - $s(row,$r,a20)}]
                        redisplay $w
                    } else {
                        set d $r
                        if {$s(row,$r,dirrow) ne ""} {set d $s(row,$r,dirrow)}
                        callback $w "SELECT_DIRECTOR #$s(row,$d,key)"
                        motion $w $x $y
                    }
                }
                1 - 2 {press_object $w $code $x $y}
                3 - 4 - 5 - 6 {press_edge $w $code $x $y}
                default {set s(mode) 0}
            }
        }
        2 {
            set s(buttons) [expr {$s(buttons) | 2}]
            set s(pdx) $x
            set s(pdy) $y
        }
        3 {set s(buttons) [expr {$s(buttons) | 4}]}
    }
}

proc ::togl_anim::edit_callback {w} {
    upvar #0 $w s
    if {$s(hitkey) == -1} {callback $w "EDIT #$s(hitrow)"} else {callback $w "EDIT #$s(hitrow) #$s(hitkey)"}
}

# hit 1 (segment) or 2 (keyframe)
proc ::togl_anim::press_object {w code x y} {
    upvar #0 $w s
    set r [find_row $w $s(hitrow)]
    if {$r eq ""} return
    set t $s(row,$r,type)
    # the offset of the row (this+66784): row[+8] plus, below a container-like row, that container's [+8] and [+12]; without one the row's own [+12]
    set parent $s(row,$r,parent)
    if {$parent ne ""} {
        set origin [expr {$s(row,$r,a16) + $s(row,$parent,a16) + $s(row,$parent,a20)}]
    } else {
        set origin [expr {$s(row,$r,a16) + $s(row,$r,a20)}]
    }
    set s(origin) $origin
    if {$t in {13 19 20 23} || $code == 2} {
        set grab [kf_frame $w $s(hitrow) $s(hitkey)]
    } else {
        set grab [expr {double([frame_at $w $s(px)]) - $origin}]
    }
    set s(grab) $grab
    set s(clickflag) 0
    if {!($s(flags) & 0x10)} {
        if {[sel_has $w $s(hitkey) $s(hitrow)]} {set s(clickflag) 1} else {set s(selection) {}}
    }
    set s(move_row) $s(hitrow)
    if {$code == 2} {
        set s(press_key) $s(hitkey)
        set s(mode) 4
        set add 1
        if {[sel_has $w $s(hitkey) $s(hitrow)]} {
            if {$s(flags) & 0x10} {sel_remove $w $s(hitkey) $s(hitrow); set add 0}
        } else {
            sel_add $w $s(hitkey) $s(hitrow)
        }
        if {$s(flags) & 4} {
            # alt: every later keyframe of the row follows
            set from [kf_frame $w $s(hitrow) $s(hitkey)]
            foreach k $s(row,$r,kfs) {
                if {[lindex $k 1] > $from} {
                    set kid [lindex $k 0]
                    if {[sel_has $w $kid $s(hitrow)]} {
                        if {!$add} {sel_remove $w $kid $s(hitrow)}
                    } elseif {$add} {
                        sel_add $w $kid $s(hitrow)
                    }
                }
            }
        }
        edit_callback $w
        redisplay $w
        return
    }
    # a segment
    set s(press_key) -1
    if {$t == 1} {
        set s(mode) 0
        edit_callback $w
        return
    }
    set sg [lindex $s(row,$r,segs) $s(hitseg)]
    lassign $sg a b
    if {$t in {2 10 3 14 15 16 17 18 22}} {
        set s(mode) 3
        set s(move_seg) $s(hitseg)
        set s(mvstart) [expr {double($a)}]
        set s(mvend) [expr {double($b)}]
        set s(mvacc) [expr {double($a)}]
        edit_callback $w
        redisplay $w
        return
    }
    # a channel: the keyframes of the segment are selected and move together
    set s(mode) 4
    set lo $a
    set hi $b
    if {$s(flags) & 4} {set hi 1.0e10}
    set s(press_key) -1
    foreach k $s(row,$r,kfs) {
        lassign $k kid frame
        if {$frame >= $lo} {
            if {$frame > $hi} break    ;# the dll stops at a key after the end: the key at the end itself is still toggled
            if {[sel_has $w $kid $s(hitrow)]} {sel_remove $w $kid $s(hitrow)} else {sel_add $w $kid $s(hitrow)}
        }
    }
    edit_callback $w
    redisplay $w
}

# hit 3 / 4 (an edge of a segment or clip), 5 / 6 (a time mark of a director)
proc ::togl_anim::press_edge {w code x y} {
    upvar #0 $w s
    variable mark_a
    variable mark_b
    set r [find_row $w $s(hitrow)]
    if {$r eq ""} return
    set t $s(row,$r,type)
    set s(origin) 0.0
    set s(grab) 0.0
    set s(scale_row) $s(hitrow)
    set s(press_row) $s(hitrow)
    if {$code == 3 || $code == 4} {
        if {$t in {13 19 20 23}} {
            foreach k $s(row,$r,kfs) {
                if {[lindex $k 0] == $s(hitkey)} {
                    lassign $k kid frame start end
                    set s(edge_start) [expr {double($frame)}]
                    set s(edge_end) [expr {double($frame + $end - $start)}]
                    set s(press_key) $kid
                }
            }
        } else {
            lassign [lindex $s(row,$r,segs) $s(hitseg)] a b
            set s(edge_start) [expr {double($a)}]
            set s(edge_end) [expr {double($b)}]
        }
    } else {
        if {$mark_b == -1.0} {
            # only one mark: the whole director moves with it (mode 9)
            set s(mode) 9
            set s(move_row) $s(hitrow)
            set s(mvacc) $mark_a
            callback $w "EDIT #$s(hitrow)"
            return
        }
        set s(edge_start) $mark_a
        set s(edge_end) $mark_b
    }
    if {$code == 3} {
        set s(mode) 5
        set s(edge_origin) $s(edge_end)
        set s(edge_move) $s(edge_start)
    } elseif {$code == 5} {
        set s(mode) 7
        set s(edge_origin) $s(edge_end)
        set s(edge_move) $s(edge_start)
    } else {
        set s(edge_origin) $s(edge_start)
        set s(edge_move) $s(edge_end)
        set s(mode) [expr {$code == 4 ? 6 : 8}]
    }
    if {$t in {13 19 20 23}} {
        set s(mode) [expr {$code == 3 ? 10 : 11}]
        set s(edge_move) [expr {$code == 3 ? $s(edge_start) : $s(edge_end)}]
        callback $w "EDIT #$s(hitrow) #$s(hitkey)"
    } else {
        callback $w "EDIT #$s(hitrow)"
    }
    redisplay $w
}

proc ::togl_anim::button_release {w button} {
    upvar #0 $w s
    switch -- $button {
        1 {
            if {$s(clickflag)} {
                set s(selection) {}
                redisplay $w
            }
            set s(mode) 0
            set s(buttons) 0
        }
        2 - 3 {set s(buttons) 0}
    }
}

# snapping of a moved frame (the test in front of LABEL_71 of sub_100269E0): the grid applies when GridSnap is on and Alt is not held, or GridSnap is off and Alt is held
# (Alt inverts the GridSnap setting)
proc ::togl_anim::snap {w v} {
    upvar #0 $w s
    set alt [expr {($s(flags) & 4) != 0}]
    if {($s(gridsnap) != 0 && $alt) || ($s(gridsnap) == 0 && !$alt)} {return $v}
    set g $s(gridsize)
    if {$g == 0} {return $v}
    return [expr {double($g * int(double(int($v)) / $g))}]
}

proc ::togl_anim::motion {w x y} {
    upvar #0 $w s
    # the middle button drags the canvas
    if {$s(buttons) & 2} {
        set dx [expr {$s(pdx) - $x}]
        set dy [expr {$s(pdy) - $y}]
        set v [expr {double($dx) / $s(scale) + $s(start)}]
        set s(start) [f32 $v]
        if {$s(start) < -10.0} {set s(start) -10.0}
        set dy3 [expr {int($dy / 3.0)}]   ;# C integer division (toward zero)
        if {$dy3 != 0} {set s(pdy) $y}
        set s(pdx) $x
        if {$dx != 0 || $dy3 != 0} {
            callback $w "DRAG_CANVAS $dx $dy3"
            redisplay $w
        }
    }
    switch -- $s(mode) {
        1 {
            set r [find_row $w $s(hitrow)]    ;# this[23] (the row of the last hit test), as in the dll
            if {$r eq ""} return
            if {$s(row,$r,dirrow) ne ""} {set r $s(row,$r,dirrow)}
            set f [frame_at $w $x]
            if {$f < 0} {set f 0}
            set s(row,$r,timeline) $f
            callback $w [format "DRAG_TIMELINE #%d %d" $s(row,$r,key) $f]
            redisplay $w
        }
        2 {
            # zoom: dragging horizontally scales the time axis around the frame under the first press
            set f0 [expr {int(double($s(zx)) / $s(scale) + $s(start))}]
            set d [expr {$x - $s(px)}]
            if {$x != $s(px)} {
                if {$d <= 0} {
                    set sc [f32 [expr {$s(scale) / (1.0 - $d * 0.01)}]]
                    if {$sc < 0.02} {set sc [f32 0.02]}
                } else {
                    set sc [f32 [expr {($d * 0.01 + 1.0) * $s(scale)}]]
                    if {$sc > 5.0} {set sc 5.0}
                }
                set s(scale) $sc
                set f1 [expr {int(double($s(zx)) / $s(scale) + $s(start))}]
                set st [f32 [expr {$s(start) - ($f1 - $f0)}]]
                if {$st < -10.0} {set st -10.0}
                set s(start) $st
                set s(px) $x
                redisplay $w
                set s(flags) 0    ;# `this[21] = 0` of the dll: the key flags (z / x held for the zoom) are cleared
            }
        }
        3 - 9 {motion_move $w $x}
        4 {motion_keys $w $x}
        5 - 6 - 7 - 8 {motion_scale $w $x}
        10 - 11 {motion_clip $w $x}
    }
}

# modes 3 and 9: a segment, a container group or a whole director moves
proc ::togl_anim::motion_move {w x} {
    upvar #0 $w s
    variable mark_a
    if {$x == $s(px)} return
    set new [expr {int(double($x) / $s(scale) + $s(start))}]
    set old [expr {int(double($s(px)) / $s(scale) + $s(start))}]
    set s(px) $x
    set s(mvacc) [expr {double($new - $old) + $s(mvacc)}]
    set v [snap $w $s(mvacc)]
    if {$v < 0.0} {set v 0.0}
    set r [find_row $w $s(move_row)]
    if {$r eq ""} return
    if {$s(mode) != 3} {
        set from $mark_a
        set to 1.0e10
    } else {
        lassign [lindex $s(row,$r,segs) $s(move_seg)] from to
    }
    set delta [expr {$v - $from}]
    if {$delta == 0.0} return
    switch -- $s(row,$r,type) {
        1 {set cmd MOVE_DIRECTOR}
        2 - 3 - 14 - 15 - 16 - 17 - 18 - 22 {set cmd MOVE_SEGMENT}
        10 {set cmd MOVE_CONTAINER_GROUP}
        default {set cmd NONE}
    }
    if {[callback $w [format "%s #%d %f %f %f" $cmd $s(move_row) $from 9999999999.99 $delta]] == 0} {
        # literal: the first time mark moves by the delta of every segment / container-group / director move, set or not (dword_10045874 += v166)
        set mark_a [f32 [expr {$mark_a + $delta}]]
    }
}

# mode 4: the selected keyframes move
proc ::togl_anim::motion_keys {w x} {
    upvar #0 $w s
    if {[llength $s(selection)] == 0} return
    set f [expr {int(double($x) / $s(scale) + $s(start))}]
    set v [expr {double($f) - $s(origin)}]
    set v [snap $w $v]
    if {$v < 0.0} {set v 0.0}
    set d [expr {$v - $s(grab)}]
    if {$d < 0.0} {
        set m [sel_min_frame $w]
        if {$d + $m < 0.0} {set d [expr {-$m}]}
    }
    if {$d != 0.0} {
        set s(grab) [expr {$d + $s(grab)}]
        set s(clickflag) 0
        if {$s(press_key) == -1} {set kn NONE} else {set kn "#$s(press_key)"}
        callback $w [format "MOVE_KEYFRAME #%d %s %f \{ %s \}" $s(move_row) $kn $d [sel_text $w]]
    }
}

# modes 5 .. 8: an edge of a segment or a director mark is dragged, the contents are scaled
proc ::togl_anim::motion_scale {w x} {
    upvar #0 $w s
    variable mark_a
    variable mark_b
    if {$x == $s(px)} return
    set new [expr {int(double($x) / $s(scale) + $s(start))}]
    set old [expr {int(double($s(px)) / $s(scale) + $s(start))}]
    set s(px) $x
    set v [expr {double($new - $old) + $s(edge_move)}]
    set s(edge_move) $v
    set v [snap $w $v]
    set r [find_row $w $s(scale_row)]
    if {$r eq ""} return
    set left [expr {$s(mode) == 5 || $s(mode) == 7}]
    set range [expr {$s(edge_end) - $s(edge_start)}]
    if {$left} {
        if {$v < 0.0} {set v 0.0}
        set lim [expr {$s(edge_origin) - 2.0}]
        if {$v >= $lim} {set v $lim}
        if {$range == 0.0} {set factor 1.0} else {set factor [expr {($s(edge_end) - $v) / $range}]}
    } else {
        set lim [expr {$s(edge_origin) + 2.0}]
        if {$v < $lim} {set v $lim}
        if {$range == 0.0} {set factor 1.0} else {set factor [expr {($v - $s(edge_start)) / $range}]}
    }
    if {$factor == 0.0} return
    switch -- $s(row,$r,type) {
        1 {set cmd SCALE_DIRECTOR}
        2 - 3 - 14 - 15 - 16 {set cmd SCALE_SEGMENT}
        10 {set cmd SCALE_CONTAINER_GROUP}
        default {set cmd NONE}
    }
    set type $s(row,$r,type)
    if {[callback $w [format "%s #%d %f %f %f %f" $cmd $s(scale_row) $s(edge_start) $s(edge_end) $s(edge_origin) $factor]] == 0} {
        if {$type == 1} {
            if {$s(mode) == 7} {set mark_a [expr {$mark_a + $v - $s(edge_start)}]} else {set mark_b [expr {$mark_b + $v - $s(edge_end)}]}
        }
        if {$left} {set s(edge_start) $v} else {set s(edge_end) $v}
    }
}

# modes 10 / 11: the start or end of a clip
proc ::togl_anim::motion_clip {w x} {
    upvar #0 $w s
    if {$x == $s(px)} return
    set new [expr {int(double($x) / $s(scale) + $s(start))}]
    set old [expr {int(double($s(px)) / $s(scale) + $s(start))}]
    set v [expr {double($new) + $s(edge_move) - double($old)}]
    set v [snap $w $v]
    set d [expr {$v - $s(edge_move)}]
    if {$d == 0.0} return
    if {$s(mode) == 10} {set cmd SCALE_DEVICE_KEYFRAME_LEFT} else {set cmd SCALE_DEVICE_KEYFRAME_RIGHT}
    callback $w [format "%s #%d %f" $cmd $s(press_key) $d]
    set s(edge_move) $v
    set s(px) [expr {int(int($v - $s(start)) * $s(scale))}]
}

# ---- keyboard (sub_10026320 press, sub_10026580 release) ---------------------------------------------------------------------------------------------------------
# flag bits (this+84): 1 z, 2 x, 4 alt / meta, 8 control, 0x10 shift, 0x20 t
proc ::togl_anim::key_press {w key x y} {
    upvar #0 $w s
    variable mark_a
    variable mark_b
    variable mark_dir
    set s(zx) $x
    set s(zy) $y
    switch -- $key {
        z - Z {set s(flags) [expr {$s(flags) | 1}]}
        x - X {set s(flags) [expr {$s(flags) | 2}]}
        Escape {
            set mark_a -1.0; set mark_b -1.0; set mark_dir -1
            redisplay $w
        }
        Delete - BackSpace {
            callback $w "DELETE_KEYFRAME \{ [sel_text $w] \}"
        }
        t - T {set s(flags) [expr {$s(flags) | 0x20}]}
        Alt_L - Alt_R - Meta_L - Meta_R {set s(flags) [expr {$s(flags) | 4}]}
        Shift_L - Shift_R {set s(flags) [expr {$s(flags) | 0x10}]}
        Control_L - Control_R {set s(flags) [expr {$s(flags) | 8}]}
    }
}

proc ::togl_anim::key_release {w key x y} {
    upvar #0 $w s
    switch -- $key {
        z - Z - x - X {
            set bit [expr {$key in {z Z} ? 1 : 2}]
            if {$s(flags) == $bit} {
                hit $w $x $y
                set r [find_row $w $s(hitrow)]
                if {$r eq ""} {
                    puts "event_key_release: line is NULL"
                    return
                }
                set tl $s(row,$r,timeline)
                set before [expr {int(int($tl - $s(start)) * $s(scale))}]
                if {$bit == 1} {
                    set sc [f32 [expr {$s(scale) * 1.5}]]
                    if {$sc > 5.0} {set sc 5.0}
                } else {
                    set sc [f32 [expr {$s(scale) * 0.6666666666666666}]]
                    if {$sc < 0.02} {set sc [f32 0.02]}
                }
                set s(scale) $sc
                set f [expr {int(double($before) / $s(scale) + $s(start))}]
                set st [f32 [expr {$s(start) - ($f - $tl)}]]
                if {$st < -10.0} {set st -10.0}
                set s(start) $st
                redisplay $w
            }
            set s(flags) [expr {$s(flags) & ~$bit}]
        }
        t - T {set s(flags) [expr {$s(flags) & ~0x20}]}
        Alt_L - Alt_R - Meta_L - Meta_R {set s(flags) [expr {$s(flags) & ~4}]}
        Shift_L - Shift_R {set s(flags) [expr {$s(flags) & ~0x10}]}
        Control_L - Control_R {set s(flags) [expr {$s(flags) & ~8}]}
    }
}
