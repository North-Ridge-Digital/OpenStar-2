# Unit test of the animation area widget (tools/artist-tcl/togl_anim.tcl) without any operating system input: Tk `event generate` inside this process only.
#
#   wish86.exe tools\artist-tcl\scenarios\togl_anim_test.tcl            (a Tk shell)
#   videlicet-artist.exe ... --eval-file tools\artist-tcl\scenarios\togl_anim_test.tcl     (the host, from a scratch copy of a unit)
#
# Every expectation is derived by hand from the Hex-Rays decompile of tix4180.dll (addresses in docs/ARTIST_ANIMATION.md, "The animation area widget (togl)"), not
# from the replica's own output; the arithmetic is written next to each check. Window of the tests: 600 x 160 pixels, LineHeight 16, FramesPerSecond 25, start 0, scale 1.
#
# Geometry used throughout (GL origin bottom left, rows from the top, ViewArea start 0 so the first row's lower edge is height - LineHeight):
#   row k (1 based) spans GL y [160 - 16 k, 160 - 16 k + 16]; the Tk y of its middle is 16 (k - 1) + 8, GL y = 160 - Tk y.
set fails 0
set checks 0
# wish has no console on Windows: TOGL_TEST_LOG=<file> sends the report to a file
proc out {text} {
    if {[info exists ::env(TOGL_TEST_LOG)]} {set f [open $::env(TOGL_TEST_LOG) a]; puts $f $text; close $f} else {puts $text}
}
proc check {name got want} {
    global fails checks
    incr checks
    if {$got eq $want} {return}
    incr fails
    out "FAIL $name\n   got:  $got\n   want: $want"
}
proc checknum {name got want} {
    global fails checks
    incr checks
    set got [concat {*}$got]
    set want [concat {*}$want]
    if {[llength $got] == [llength $want]} {
        set ok 1
        foreach g $got w $want {if {abs($g - $w) > 1e-6} {set ok 0}}
        if {$ok} {return}
    }
    incr fails
    out "FAIL $name\n   got:  $got\n   want: $want"
}

if {[info commands togl] eq ""} {source [file join [file dirname [info script]] .. togl_anim.tcl]}
# Tk delivers `event generate` only to mapped windows: the test window is mapped, but fully transparent, off the screen and out of the task bar (no input of the
# operating system is involved, the events are queued inside this process)
catch {wm attributes . -alpha 0.0}
catch {wm attributes . -toolwindow 1}
# (in the host, stubs.tcl clamps every `wm geometry` into the monitor's work area: the test window is placed far off screen with the unclamped command)
if {[llength [info commands ::artist_wm]]} {::artist_wm geometry . 600x160+6000+6000} else {wm geometry . 600x160+6000+6000}
set cblog {}
proc cb {text} {lappend ::cblog $text; return}

# the bindings of STAGE_EDITOR (stage_editor.itk 349-356) forwarded to the widget
proc ty {row} {expr {16 * ($row - 1) + 8}}
proc make {} {
    catch {destroy .t}
    togl .t -rgba true -double true -depth false -ident animation -width 600 -height 160
    pack .t
    update
    bind .t <ButtonPress>   {.t set ButtonPress %b %x %y}
    bind .t <ButtonRelease> {.t set ButtonRelease %b %x %y}
    bind .t <Motion>        {.t set Motion %x %y}
    set ::W ::togl_anim::w$::togl_anim::counter
    set ::C ::.t__togl_canvas
    .t set CallBack cb
    .t set LineHeight 16
    .t set FramesPerSecond 25
    .t set StartTime 0
    .t set ScaleTime 1
    .t set GridSize 5
    .t set GridSnap 1
    .t set GridShow 0
}
proc flush {} {update idletasks}
proc S {name} {upvar #0 $::W s; return $s($name)}
proc Sset {name value} {upvar #0 $::W s; set s($name) $value}
proc mouse {what x y {b 1}} {
    switch $what {
        press {event generate .t <ButtonPress> -button $b -x $x -y $y}
        release {event generate .t <ButtonRelease> -button $b -x $x -y $y}
        move {event generate .t <Motion> -x $x -y $y}
    }
}
proc rows {} {
    .t set Clear
    # key type segments keyframes optional
    .t set Add #1 DIRECTOR {0 4 } {10 0.0 0 20 1.0 3 } {0 1 }
    .t set Add #2 CONTAINER {0 4 } {} {0 0 }
    .t set Add #3 FLOAT {} {} {0 0 0 }
    .t set Add #4 FLOAT {} {40 0.4 41 2.0 } {0 0 0 }
    .t set AddDone
    flush
}
proc rows3 {} {
    # a second set whose third row has segment (1 s .. 3 s) and keys at 1, 2 and 3 s
    .t set Clear
    .t set Add #1 DIRECTOR {0 4 } {10 0.0 0 20 1.0 3 } {0 1 }
    .t set Add #2 CONTAINER {0 4 } {} {0 0 }
    .t set Add #3 FLOAT {1 3 } {30 1.0 31 2.0 32 3.0 } {0 0 0 }
    .t set Add #4 FLOAT {} {40 0.4 41 2.0 } {0 0 0 }
    .t set AddDone
    flush
}
proc items {type {opt -fill} {color ""}} {
    set out {}
    foreach i [$::C find all] {
        if {[$::C type $i] ne $type} continue
        if {$color ne "" && [$::C itemcget $i $opt] ne $color} continue
        lappend out $i
    }
    return $out
}
proc hasc {lists want} {
    foreach l $lists {
        if {[llength $l] != [llength $want]} continue
        set ok 1
        foreach a $l b $want {if {abs($a - $b) > 1e-6} {set ok 0}}
        if {$ok} {return 1}
    }
    return 0
}
proc coordsof {ids} {set out {}; foreach i $ids {lappend out [$::C coords $i]}; return $out}

# ======================================================================= 1. set / get (sub_10023040, sub_10023B20)
make
check get-defaults-after-make "[.t get GridSize] [.t get GridShow] [.t get GridSnap]" "5 0 1"
togl .u -ident animation -width 100 -height 50
check default-GridSize/Show/Snap "[.u get GridSize] [.u get GridShow] [.u get GridSnap]" "10 1 1"
check default-StartTime/Scale "[.u get StartTime] [.u get ScaleTime]" "-10.000000 1.000000"
check default-ValueMin/Max "[.u get ValueMin] [.u get ValueMax]" "-10000000000.000000 10000000000.000000"
check default-ViewArea/LineHeight "[.u get ViewArea] [.u get LineHeight]" "0 0 15"
.u set StartTime -50
check StartTime-clamped "[.u get StartTime]" "-10.000000"
.u set StartTime 7
check StartTime-7 "[.u get StartTime]" "7.000000"
.u set ScaleTime 2.9
check ScaleTime-atoi "[.u get ScaleTime]" "2.000000"
.u set GridSize 7.9
check GridSize-truncated "[.u get GridSize]" "7"
.u set ViewArea 5 9
check ViewArea "[.u get ViewArea]" "5 9"
.u set CallBack {foo bar}
check CallBack "[.u get CallBack]" "foo bar"
.u set ValueMin 12
check ValueMin "[.u get ValueMin]" "12.000000"
check wrong-args "[catch {.u set GridSize} msg] [string match {wrong # args*} $msg]" "1 1"
check wrong-args-text "[catch {.u set GridSize} msg] $msg" {1 wrong # args: should be "pathName set GridSize ?size?"}
check wrong-args-TimeLine "[catch {.u set TimeLine #1} msg] $msg" {1 wrong # args: should be "pathName set TimeLine ?DirectorId? ?value?"}
check wrong-args-get-TimeLine "[catch {.u get TimeLine} msg] $msg" {1 wrong # args: should be "pathName Timeline ?DirectorId?"}
check get-TimeLine-is-an-error [catch {.u get TimeLine}] 1
check get-wrong-args "[catch {.u get} msg]" "1"
check set-too-short "[catch {.u set} msg]" "1"
check unknown-set-verb-is-remembered "[.u set Whatever 1 2] [.u get Whatever]" " 1 2"
check EditorMode-bad "[catch {.u set EditorMode FOO}]" "1"
destroy .u
check destroyed-command-gone [info commands .u] ""

# ======================================================================= 2. Add parsing (sub_10024CC0)
make
rows
# fps 25: the segment 0..4 s becomes the frames 0 .. 100, key 20 of the director (1.0 s) frame 25
check director-segment-frames "[lrange [lindex [S row,1,segs] 0] 0 1]" "0 100"
check director-key-frames "[lindex [S row,1,kfs] 0 1] [lindex [S row,1,kfs] 1 1]" "0 25"
check director-key-values "[lindex [S row,1,kfs] 0 2] [lindex [S row,1,kfs] 1 2]" "0.0 3.0"
check director-timeline "[S row,1,timeline]" "25"
check row-types "[S row,1,type] [S row,2,type] [S row,3,type]" "1 2 4"
check keys-of-row-4 "[lindex [S row,4,kfs] 0 0] [lindex [S row,4,kfs] 0 1] [lindex [S row,4,kfs] 1 0] [lindex [S row,4,kfs] 1 1]" "40 10 41 50"
# AddDone: rows below the director know it, rows below a container-like row know that row (sub_100258D0)
check dirrow "[S row,1,dirrow]|[S row,2,dirrow]|[S row,3,dirrow]|[S row,4,dirrow]" "|1|1|1"
check parentrow "[S row,2,parent]|[S row,3,parent]|[S row,4,parent]" "|2|2"
# a name in braces loses its last character in the dll ((position of } - 1) - (position of { + 1) characters)
.t set Clear
.t set Add #5 DEVICE_CHANNEL {} {50 1.0 0.0 2.0 {clipA} } {}
check clipname-quirk "[lindex [S row,1,kfs] 0 4]" "clip"
.t set Clear
.t set Add #5 DEVICE_CHANNEL {} {50 1.0 0.0 2.0 {clipA } } {}
check clipname "[lindex [S row,1,kfs] 0 4] [lindex [S row,1,kfs] 0 2] [lindex [S row,1,kfs] 0 3]" "clipA 0 50"
.t set Clear
check clear "[llength [S rows]]" "0"

# ======================================================================= 3. drawing (sub_10022EF0 .. sub_10023DD0)
make
rows3
# 3.1 the segment of row 3: FLOAT colour 0.3 0.6 0.3 -> #4d994d, GL quad x 25..75 (+1), y 117..123 (+1): canvas y = 160 - 124 .. 160 - 117
checknum seg-rect [coordsof [items rectangle -fill #4d994d]] {{25 36 76 43}}
# 3.2 the keys of row 3 at 25 / 50 / 75: black quads x-3 .. x+3 (+1), y 114 .. 126 (+1) -> canvas y 33 .. 46 (rows 3 and 4 and the director draw black quads too)
set black {}
foreach c [coordsof [items rectangle -fill #000000]] {if {[lindex $c 1] == 33} {lappend black $c}}
checknum key-quads $black {{22 33 29 46} {47 33 54 46} {72 33 79 46}}
# 3.3 the time line of the director (25): red lines through rows 1-4, in the empty rows below the last one and in the ruler; 0.8 -> #cc0000, x 25.5
set red [coordsof [items line -fill #cc0000]]
check timeline-in-row-3 [hasc $red {25.5 48.0 25.5 32.0}] 1
check timeline-in-ruler [hasc $red {25.5 160.0 25.5 142.0}] 1
# rows 1..4 plus the ruler plus the empty rows 5..11 (window height / LineHeight + 1 = 11 rows): 4 + 7 + 1 = 12 lines
check timeline-count [llength $red] 12
# 3.4 ruler: the grey quad (0.69 -> #b0b0b0) over the lowest 18 pixels. The step is Heckbert's loose-label rule, step = nice(nice(range, 0) / (labels - 1), 1)
# (sub_10023DD0 at 100240AC .. 100240CE; nice(x, 0) rounds up to 1 / 2 / 5 / 10 times a power of ten, nice(x, 1) rounds to the nearest of 1 / 2 / 5 / 10 with the limits 1.5 / 3 / 7).
# SECOND: width 600 / 25 = 24 labels, range 24 s: nice(24, 0) = 50 (r 2.4 is above 2 and not above 5), 50 / 23 = 2.17, nice(2.17, 1) = 2 (r between 1.5 and 3) -> labels 0, 2 .. 24
checknum ruler-quad [coordsof [items rectangle -fill #b0b0b0]] {{0 142 600 160}}
set labels {}
foreach i [lsort -integer [items text]] {lappend labels [$::C itemcget $i -text]}
check ruler-labels-seconds $labels {0 2 4 6 8 10 12 14 16 18 20 22 24}
set x2 {}
foreach i [items text] {if {[$::C itemcget $i -text] eq "2"} {set x2 [$::C coords $i]}}
checknum ruler-label-2-position $x2 {50.5 152}
# 3.5 TimeScaleFormat FRAME (value 1 of the dll): the ruler counts in half frames, 0 .. 300, ticks at 2 t + 0.5. Range 300: nice(300, 0) = 500 (r = 3 is above 2, not above 5),
# 500 / 23 = 21.7, nice(21.7, 1) = 20 -> labels 0, 20 .. 300
.t set TimeScaleFormat FRAME
flush
set labels {}
foreach i [lsort -integer [items text]] {lappend labels [$::C itemcget $i -text]}
check ruler-labels-frame-mode $labels {0 20 40 60 80 100 120 140 160 180 200 220 240 260 280 300}
set x20 {}
foreach i [items text] {if {[$::C itemcget $i -text] eq "20"} {set x20 [$::C coords $i]}}
checknum ruler-label-20-position-frame-mode $x20 {40.5 152}
# FIELD (any other text, value 2): the plain frame counts 0 .. 600. Range 600: nice(600, 0) = 1000 (r = 6 is above 5), 1000 / 23 = 43.5, nice(43.5, 1) = 50 (r = 4.35 is between 3 and 7)
.t set TimeScaleFormat FIELD
flush
set labels {}
foreach i [lsort -integer [items text]] {lappend labels [$::C itemcget $i -text]}
check ruler-labels-field-mode $labels {0 50 100 150 200 250 300 350 400 450 500 550 600}
.t set TimeScaleFormat SECOND
# 3.6 the grid: every GridSize frames while a cell is at least 3 pixels wide, 0.5 grey (#808080), lines x = f + 0.5, full height
.t set GridShow 1
.t set GridSize 10
flush
set g [items line -fill #808080]
check grid-count [llength $g] 61
checknum grid-first-line [lindex [coordsof $g] 0] {0.5 160 0.5 0}
.t set GridSize 2
flush
check grid-too-small [llength [items line -fill #808080]] 0
.t set GridSize 10
.t set GridShow 0
flush
check grid-hidden [llength [items line -fill #808080]] 0
# 3.7 TimeLine / TimeLineAll / CurrentDirector
.t set TimeLine #1 40
flush
set red [coordsof [items line -fill #cc0000]]
check TimeLine-ruler [hasc $red {40.5 160.0 40.5 142.0}] 1
.t set TimeLineAll 10
flush
set red [coordsof [items line -fill #cc0000]]
check TimeLineAll-ruler [hasc $red {10.5 160.0 10.5 142.0}] 1
.t set CurrentDirector #1
.t set TimeLine #1 60
flush
set red [coordsof [items line -fill #cc0000]]
check CurrentDirector-ruler [hasc $red {60.5 160.0 60.5 142.0}] 1
.t set CurrentDirector
check CurrentDirector-none [S cur] -1
# 3.8 Select draws the outline of the key in red (0.8 0 0): two nested outlines
.t set Select 31
flush
check Select-outline [llength [items rectangle -outline #cc0000]] 2
.t set Select 0
flush
check Select-none [llength [items rectangle -outline #cc0000]] 0

# 3.9 the start offset of a director (the optional text "2 0": 2 s = 50 frames) is drawn as a dark blue bar (0.25 0.25 0.4 -> #404066) from the frame 0 to the offset,
# GL x 0 .. 49 (+1), y 149 .. 155 (+1) in the first row -> canvas y 4 .. 11; the director's keys move by the offset
make
.t set Clear
.t set Add #1 DIRECTOR {0 4 } {10 0.0 0 } {2 0 }
.t set AddDone
flush
checknum director-offset-bar [coordsof [items rectangle -fill #404066]] {{0 4 50 11}}
check director-offset "[S row,1,a20]" 50

# ======================================================================= 4. mouse (sub_10025980, sub_100269E0, sub_100262C0)
# 4.1 a key: row 3, key 30 at frame 25 (hit rectangle x 22..28, y 114..126): press at (25, 40), move to 40, 42, 2, release
make
rows3
set cblog {}
mouse press 25 [ty 3]
check press-on-key-callback $cblog {{ EDIT #3 #30 }}
check press-on-key-mode+selection "[S mode] [S selection]" "4 {30 3}"
checknum press-on-key-origin+grab "[S origin] [S grab]" {0 25}
set cblog {}
mouse move 40 [ty 3]
# frame 40, snapped to the grid of 5 -> 40, delta 40 - 25 = 15
check key-move $cblog {{ MOVE_KEYFRAME #3 #30 15.000000 { { #30 #3 }  } }}
set cblog {}
mouse move 42 [ty 3]
check key-move-same-snap-no-callback $cblog {}
set cblog {}
mouse move 2 [ty 3]
# frame 2 -> 0 (grid); delta 0 - 40 = -40; the smallest key is at 25, 25 - 40 < 0 -> delta -25
check key-move-limited $cblog {{ MOVE_KEYFRAME #3 #30 -25.000000 { { #30 #3 }  } }}
mouse release 2 [ty 3]
check release-clears-mode "[S mode] [S selection]" "0 {30 3}"
# 4.2 the middle of the segment of row 3 (x 35: between the key rectangles): the keys of the segment are selected (the one at the end too), DELETE_KEYFRAME
set cblog {}
mouse press 35 [ty 3]
mouse release 35 [ty 3]
check segment-click-callback $cblog {{ EDIT #3 }}
check segment-click-selection [S selection] {{30 3} {31 3} {32 3}}
set cblog {}
.t set KeyPress Delete 10 10
check delete-keyframe $cblog {{ DELETE_KEYFRAME { { #30 #3 } { #31 #3 } { #32 #3 }  } }}
.t set SelectionClear
check selection-clear [S selection] {}
# 4.3 Alt on a key selects every later key and inverts the grid snap (GridSnap 1 + Alt = no snap)
set cblog {}
.t set KeyPress Alt_L 0 0
mouse press 25 [ty 3]
check alt-press $cblog {{ EDIT #3 #30 }}
check alt-selection [S selection] {{30 3} {31 3} {32 3}}
set cblog {}
mouse move 42 [ty 3]
check alt-no-snap $cblog {{ MOVE_KEYFRAME #3 #30 17.000000 { { #30 #3 } { #31 #3 } { #32 #3 }  } }}
mouse release 42 [ty 3]
.t set KeyRelease Alt_L 0 0
check alt-flag-cleared [S flags] 0
.t set SelectionClear
# 4.4 shift on a selected key removes it; a plain click on a selected key keeps the selection until the release (clickflag)
mouse press 50 [ty 3]
mouse release 50 [ty 3]
check select-one [S selection] {{31 3}}
.t set KeyPress Shift_L 0 0
mouse press 50 [ty 3]
mouse release 50 [ty 3]
check shift-removes [S selection] {}
.t set KeyRelease Shift_L 0 0
mouse press 50 [ty 3]
mouse release 50 [ty 3]
set cblog {}
mouse press 50 [ty 3]
check click-on-selected-keeps "[S selection] [S clickflag]" "{31 3} 1"
mouse release 50 [ty 3]
check click-on-selected-release-clears "[S selection]" ""
# 4.5 an empty spot of row 4 drags the time line of the director (hit 0: SELECT_DIRECTOR, then Motion -> DRAG_TIMELINE)
set cblog {}
mouse press 300 [ty 4]
check timeline-press $cblog {{ SELECT_DIRECTOR #1 } { DRAG_TIMELINE #1 300 }}
set cblog {}
mouse move -20 [ty 4]
check timeline-drag-clamped $cblog {{ DRAG_TIMELINE #1 0 }}
mouse release -20 [ty 4]
# 4.6 a click in the director's segment is not a hit either (directors have no segment hits): same
set cblog {}
mouse press 60 [ty 1]
mouse release 60 [ty 1]
check director-click $cblog {{ SELECT_DIRECTOR #1 } { DRAG_TIMELINE #1 60 }}
# 4.7 the middle button drags the canvas: DRAG_CANVAS dx dy/3 and the start time follows
set cblog {}
mouse press 100 100 2
mouse move 90 109
check drag-canvas $cblog {{ DRAG_CANVAS 10 -3 }}
check drag-canvas-start [.t get StartTime] "10.000000"
mouse release 90 109 2
check middle-release-buttons [S buttons] 0
.t set StartTime 0
# 4.8 z / x: zoom around the time line of the row under the pointer (sub_10026580)
.t set TimeLine #1 25
Sset flags 0
.t set KeyPress z 100 10
check z-flag [S flags] 1
.t set KeyRelease z 100 10
# before = 25; scale 1.5; frame = int(25 / 1.5 + 0) = 16; start = 0 - (16 - 25) = 9
check z-zoom-in "[.t get ScaleTime] [.t get StartTime] [S flags]" "1.500000 9.000000 0"
.t set KeyPress x 100 10
.t set KeyRelease x 100 10
# before = int(int(25 - 9) * 1.5) = 24; scale 1.5 * 0.6666666666666666 -> 1.0 (float); frame = int(24 / 1 + 9) = 33; start = 9 - (33 - 25) = 1
check x-zoom-out "[.t get ScaleTime] [.t get StartTime]" "1.000000 1.000000"
.t set StartTime 0
# 4.9 z held + button 1: dragging right zooms about the press point (mode 2)
.t set KeyPress z 100 10
mouse press 100 20
check zoom-mode "[S mode] [S flags]" "2 1"
mouse move 150 20
# scale (50 * 0.01 + 1) * 1 = 1.5; frame under the press point 100 -> int(100 / 1.5) = 66; start = 0 - (66 - 100) = 34; the key flags are cleared
check zoom-drag "[.t get ScaleTime] [.t get StartTime] [S flags]" "1.500000 34.000000 0"
mouse release 150 20
.t set ScaleTime 1
.t set StartTime 0

# ======================================================================= 5. segments, edges and the time marks
# 5.1 a container segment (row 2, type 2): move with the middle, scale with the left edge
make
rows3
set cblog {}
mouse press 50 [ty 2]
check container-press "$cblog [S mode]" "{ EDIT #2 } 3"
set cblog {}
mouse move 70 [ty 2]
# acc = 0 + (70 - 50) = 20, snapped 20, from = segment start 0 -> delta 20
check container-move $cblog {{ MOVE_SEGMENT #2 0.000000 9999999999.990000 20.000000 }}
# literal: the first time mark moves by the delta whether it is set or not (-1 + 20)
checknum mark-a-quirk $::togl_anim::mark_a 19.0
mouse release 70 [ty 2]
set ::togl_anim::mark_a -1.0
set cblog {}
mouse press 1 [ty 2]
check container-edge-press "$cblog [S mode]" "{ EDIT #2 } 5"
set cblog {}
mouse move 21 [ty 2]
# left edge: v = 0 + 20 = 20 (grid 5), limit origin - 2 = 98, factor (100 - 20) / (100 - 0) = 0.8
check container-scale $cblog {{ SCALE_SEGMENT #2 0.000000 100.000000 100.000000 0.800000 }}
mouse release 21 [ty 2]
# 5.2 the time marks of a director (key t): two clicks set the marks, a mark is grabbed by its rectangle (mode 7) and scales the director
make
rows3
set ::togl_anim::mark_a -1.0
set ::togl_anim::mark_b -1.0
set cblog {}
.t set KeyPress t 0 0
mouse press 60 [ty 1]
mouse release 60 [ty 1]
check mark-a "$::togl_anim::mark_a $::togl_anim::mark_b $cblog" "60.0 -1.0 "
flush
mouse press 80 [ty 1]
mouse release 80 [ty 1]
.t set KeyRelease t 0 0
flush
check marks "$::togl_anim::mark_a $::togl_anim::mark_b" "60.0 80.0"
# rectangles: GL y [144 + 2, 144 + 16 - 2], x [mark - 3, mark + 3]
check mark-rects "$::togl_anim::rect_a|$::togl_anim::rect_b" "146 158 57 63|146 158 77 83"
set cblog {}
mouse press 60 [ty 1]
check mark-press "$cblog [S mode]" "{ EDIT #1 } 7"
set cblog {}
mouse move 50 [ty 1]
# v = 60 - 10 = 50 (grid 5), limit origin - 2 = 78, factor (80 - 50) / (80 - 60) = 1.5; on success mark a follows
check mark-scale $cblog {{ SCALE_DIRECTOR #1 60.000000 80.000000 80.000000 1.500000 }}
checknum mark-a-after $::togl_anim::mark_a 50.0
mouse release 50 [ty 1]
.t set KeyPress Escape 0 0
check escape-clears-marks "$::togl_anim::mark_a $::togl_anim::mark_b $::togl_anim::mark_dir" "-1.0 -1.0 -1"
# a single mark: the whole director moves with it (mode 9): press the mark, MOVE_DIRECTOR with from = the mark
.t set KeyPress t 0 0
mouse press 40 [ty 1]
mouse release 40 [ty 1]
.t set KeyRelease t 0 0
flush
set cblog {}
mouse press 40 [ty 1]
check single-mark-press "$cblog [S mode]" "{ EDIT #1 } 9"
set cblog {}
mouse move 60 [ty 1]
check single-mark-move $cblog {{ MOVE_DIRECTOR #1 40.000000 9999999999.990000 20.000000 }}
checknum single-mark-follows $::togl_anim::mark_a 60.0
mouse release 60 [ty 1]
.t set KeyPress Escape 0 0

# 5.3 a device channel clip (type 13): the edges scale the clip (modes 10 / 11)
make
.t set Clear
.t set Add #5 DEVICE_CHANNEL {} {50 1.0 0.0 2.0 {clipA } } {}
.t set AddDone
flush
# the director row is missing here, so the channel is row 1: lower edge 144, hit rectangle y [146, 158], clip x 25 .. 75
# drawing: green (0.25 0.4 0.25) clip box x 25 .. 75 (+1), y 146 .. 158 (+1) -> canvas y 1 .. 14, yellow end bars of 3 pixels (the box is wider than 8)
checknum clip-box [coordsof [items rectangle -fill #406640]] {{25 1 76 14}}
checknum clip-bars [coordsof [items rectangle -fill #e6e600]] {{25 1 29 14} {72 1 76 14}}
check clip-row-extent "[S row,1,xmin] [S row,1,xmax]" "25 75"
set cblog {}
mouse press 27 [ty 1]
check clip-left-press "$cblog [S mode] [S edge_start] [S edge_end]" "{ EDIT #5 #50 } 10 25.0 75.0"
set cblog {}
mouse move 37 [ty 1]
# v = 37 + 25 - 27 = 35 -> grid 35, delta 10
check clip-left-scale $cblog {{ SCALE_DEVICE_KEYFRAME_LEFT #50 10.000000 }}
set cblog {}
mouse move 36 [ty 1]
# the reference pixel moved to int((35 - 0) * 1) = 35: v = 36 + 35 - 35 = 36 -> grid 35, delta 0
check clip-left-no-change $cblog {}
mouse release 36 [ty 1]
set cblog {}
mouse press 74 [ty 1]
check clip-right-press "$cblog [S mode]" "{ EDIT #5 #50 } 11"
set cblog {}
mouse move 84 [ty 1]
check clip-right-scale $cblog {{ SCALE_DEVICE_KEYFRAME_RIGHT #50 10.000000 }}
mouse release 84 [ty 1]

# 5.4 the callback decides: the widget changes the time marks / edges only when the script returns normally; the Stage editor answers `return -code break` when the engine refused a
# director move or scale. The callback is a multi-word prefix as itcl's `code` makes it (`namespace inscope <ns> <proc>`), the text is appended as one word.
namespace eval fake {
    variable refuse 0
    proc handler {text} {
        variable refuse
        lappend ::cblog $text
        if {$refuse == 1} {return -code break}
        if {$refuse == 2} {error "boom"}
        return
    }
}
make
rows3
.t set CallBack "namespace inscope ::fake handler"
set ::togl_anim::mark_a -1.0
set ::togl_anim::mark_b -1.0
set ::togl_anim::mark_dir -1
# a single mark at 40 and the director moves with it (mode 9); refused (break): the mark stays, the accumulated pointer position does not
set ::fake::refuse 0
.t set KeyPress t 0 0
mouse press 40 [ty 1]
mouse release 40 [ty 1]
.t set KeyRelease t 0 0
flush
set ::fake::refuse 1
set cblog {}
mouse press 40 [ty 1]
mouse move 60 [ty 1]
check refused-move-callback $cblog {{ EDIT #1 } { MOVE_DIRECTOR #1 40.000000 9999999999.990000 20.000000 }}
checknum refused-move-mark $::togl_anim::mark_a 40.0
# a further step: the accumulated delta is 30 against the unchanged mark
set cblog {}
mouse move 70 [ty 1]
check refused-move-again $cblog {{ MOVE_DIRECTOR #1 40.000000 9999999999.990000 30.000000 }}
checknum refused-move-mark-again $::togl_anim::mark_a 40.0
# an error of the script (not a break) is a refusal as well
set ::fake::refuse 2
set cblog {}
mouse move 75 [ty 1]
checknum error-is-refusal $::togl_anim::mark_a 40.0
# accepted: delta 80 - 40 = 40 moves the mark
set ::fake::refuse 0
set cblog {}
mouse move 80 [ty 1]
check accepted-move $cblog {{ MOVE_DIRECTOR #1 40.000000 9999999999.990000 40.000000 }}
checknum accepted-move-mark $::togl_anim::mark_a 80.0
mouse release 80 [ty 1]
# two marks 60 / 80, the left one dragged to 50 and refused: neither the mark nor the edge changes; accepted at 45 (the pointer accumulates 60 -> 50 -> 45): factor (80 - 45) / (80 - 60) = 1.75
.t set KeyPress Escape 0 0
.t set KeyPress t 0 0
mouse press 60 [ty 1]
mouse release 60 [ty 1]
mouse press 80 [ty 1]
mouse release 80 [ty 1]
.t set KeyRelease t 0 0
flush
set ::fake::refuse 1
set cblog {}
mouse press 60 [ty 1]
mouse move 50 [ty 1]
check refused-scale-callback $cblog {{ EDIT #1 } { SCALE_DIRECTOR #1 60.000000 80.000000 80.000000 1.500000 }}
checknum refused-scale-state "$::togl_anim::mark_a $::togl_anim::mark_b [S edge_start] [S edge_end]" {60 80 60 80}
set ::fake::refuse 0
set cblog {}
mouse move 45 [ty 1]
check accepted-scale $cblog {{ SCALE_DIRECTOR #1 60.000000 80.000000 80.000000 1.750000 }}
checknum accepted-scale-state "$::togl_anim::mark_a $::togl_anim::mark_b [S edge_start]" {45 80 45}
mouse release 45 [ty 1]
.t set KeyPress Escape 0 0
.t set CallBack cb

# ======================================================================= 6. rows scrolled by ViewArea
make
rows3
.t set ViewArea 20 100
flush
# the first row is scrolled out by 20 / 16 = 1 row; the offset of the rows is 16 - 20 % 16 = 12 : row 2 is now at GL y 160 - 12 = 148 .. 164
check scrolled-row-visible "[S row,1,visible] [S row,2,visible]" "0 1"
check scrolled-row-ymin [S row,2,ymin] 148

out "togl_anim_test: $checks checks, $fails failures"
exit [expr {$fails ? 1 : 0}]
