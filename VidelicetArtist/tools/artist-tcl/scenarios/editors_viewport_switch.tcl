# Viewport regression session: click-pick and move-drag in the real UI's scene editor render window, then a scene switch and a click in the new
# scene's preview (user report: selecting inside the preview window crashed Artist; SCENE_EDIT::set_object closes the old scene and its document while
# the viewport interactor still named it). The editor render window gets the events through `artist_editor_event`, the host test aid that forwards them
# to the engine's editor input exactly as the window procedure does (no desktop input, so the session runs on the hidden desktop too).
# Scene: the fixture vptest/Boxes (tests/scene_edit/viewport_boxes.edit; seed viewport_boxes), then domestic/Nemo/LDL/Back/Back from the unit.
drv_check "scene editor opened" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 30000] "[$::objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl

proc vp_frame {n} {
    set hex [drv_ask "EDITOR*$n WINDOW_GET_ID"]
    set stack [list .]
    while {[llength $stack]} {
        set w [lindex $stack 0]; set stack [lrange $stack 1 end]
        if {[format 0x%x [winfo id $w]] eq $hex} {return $w}
        foreach c [winfo children $w] {lappend stack $c}
    }
    return ""
}
set ::vp_frame [vp_frame 1]
drv_check "the render area frame of editor 1 exists" [expr {$::vp_frame ne ""}] $::vp_frame
set ::hwnd [lindex $::objects(OPEN_GL_WIN_ID) 0]
drv_check "the editor render window handle" [expr {$::hwnd ne ""}] $::hwnd
set w [winfo width $::vp_frame]; set h [winfo height $::vp_frame]
set ::scale [expr {($h / 2.0) / (500.0 * tan(22.5 * 3.14159265358979 / 180.0))}]
proc vp_ev {kind x y {b left}} {artist_editor_event $::hwnd $kind [expr {int($x)}] [expr {int($y)}] $b}
set ::cur_loc $::location
proc edited {} {return [string trim [drv_ask "$::cur_loc*EDITED_OBJECT GET"]]}
proc pos_of {loc} {return [string trim [drv_ask "$loc*TRANSFORMATION*POSITION GET"]]}

# A is the 100 x 100 box at (-250 120 0) in camera 1 at (0 0 500) fovy 45
set ax [expr {$w / 2.0 + -250.0 * $::scale}]
set ay [expr {$h / 2.0 - 120.0 * $::scale}]
set loc_a [container_location $::name "1/1"]
drv_log "viewport frame ${w}x$h scale $::scale; A at $ax,$ay location <$loc_a>"
vp_ev move $ax $ay
drv_wait 120
vp_ev down $ax $ay left
drv_wait 120
vp_ev up $ax $ay left
drv_wait 500
drv_check "a click on box A in the preview selects A" [expr {[edited] eq $loc_a}] "edited <[edited]> expected <$loc_a>"
if {[edited] ne $loc_a} {drv_finish}
# drag A by 60, 40 pixels: the box moves by (60, -40) / scale in the z = 0 plane, and no crash
lassign [pos_of $loc_a] x0 y0 z0
vp_ev move $ax $ay
vp_ev down $ax $ay left
drv_wait 350
foreach i {1 2 3 4 5 6} {
    vp_ev move [expr {$ax + $i * 10}] [expr {$ay + ($i * 40 / 6)}]
    drv_wait 60
}
vp_ev up [expr {$ax + 60}] [expr {$ay + 40}] left
drv_wait 700
lassign [pos_of $loc_a] x1 y1 z1
set ex [expr {$x0 + 60.0 / $::scale}]
set ey [expr {$y0 - 40.0 / $::scale}]
drv_check "a 60 x 40 pixel drag moves box A by the same distance in the scene" [expr {abs($x1 - $ex) < 0.5 && abs($y1 - $ey) < 0.5 && abs($z1 - $z0) < 0.01}] "position $x0 $y0 $z0 -> $x1 $y1 $z1 expected $ex $ey $z0"

# switch the scene editor to Back through the UI's own SCENE_EDIT::set_object (the path of opening another scene: clears the editors' objects, closes the old
# scene and its document, loads Back and sets the editors to it), then click and drag in the new preview
$::objects(SCENE_EDIT) set_object "SCENE*domestic/Nemo/LDL/Back/Back"
drv_wait 1800
drv_check "the scene editor switched to Back" [expr {[$::objects(SCENE_EDIT) get_object] eq "SCENE*domestic/Nemo/LDL/Back/Back"}] [$::objects(SCENE_EDIT) get_object]
set ::cur_loc "SCENE*domestic/Nemo/LDL/Back/Back"
drv_log "old scene still known: <[string trim [drv_ask {SCENE*vptest/Boxes*EDITED_OBJECT GET}]]>"
# find a pickable point of Back with DROP, then click it through the render window: the interactor must follow the editor to Back's document
set hit ""
foreach y {30 50 70 90 110 140 170 200 240 280} {
    foreach x {30 60 90 120 160 200 250 300 360 420} {
        set a [string trim [drv_ask "EDITOR*1 DROP $x $y"]]
        if {$a ne "" && [string match "SCENE*domestic/Nemo/LDL/Back/Back*" $a]} {set hit [list $x $y $a]; break}
    }
    if {$hit ne ""} {break}
}
drv_check "found a pickable point of Back" [expr {$hit ne ""}] $hit
if {$hit ne ""} {
    lassign $hit hx hy hloc
    vp_ev move $hx $hy
    drv_wait 100
    vp_ev down $hx $hy left
    drv_wait 300
    vp_ev up $hx $hy left
    drv_wait 700
    drv_check "a click in the preview selects the right Back container after the scene switch" [expr {[edited] eq $hloc}] "edited <[edited]> expected <$hloc>"
    # move-drag the picked Back container too: the object stays selectable and moves without a crash
    set lbefore [edited]
    vp_ev move $hx $hy
    vp_ev down $hx $hy left
    drv_wait 350
    for {set i 1} {$i <= 6} {incr i} {
        vp_ev move [expr {$hx + $i * 5}] [expr {$hy + $i * 3}]
        drv_wait 60
    }
    vp_ev up [expr {$hx + 30}] [expr {$hy + 18}] left
    drv_wait 700
    drv_check "a drag in Back's preview stays on the picked container" [expr {[edited] eq $lbefore}] "edited <[edited]> expected <$lbefore>"
}
drv_finish
