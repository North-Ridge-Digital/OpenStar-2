# A4b bring-up probe (not a test): opens a scene, switches the scene editor's mode buttons (Container / Camera / Light / Setup) one after the other and lists what the
# editors read. Run with VIDELICET_GUI_STUB_PENDING=1 so that a command that is not reconstructed answers 0 and the whole traffic of each editor shows in the log
# (tools/artist-tcl/log_errors.py). Select with ARTIST_STEPS=editors_a4b_probe.tcl.
# the stub aid is switched on here, after startup (with it on from the process start the startup itself stops: a pool read answers 0)
set ::env(VIDELICET_GUI_STUB_PENDING) 1
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 30000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 3000
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
set se $::objects(SCENE_EDIT)
set bar [drv_var $se SCENE_EDIT scene_app_frame]
proc mode_button {text} {
    global bar
    foreach w [all_descendants $bar] {
        if {[winfo class $w] eq "Radiobutton" && ![catch {$w cget -text} t] && $t eq $text} {return $w}
    }
    return ""
}
foreach mode {Camera Light Setup Container} {
    set w [mode_button $mode]
    drv_check "mode button $mode exists" [expr {$w ne ""}] $w
    if {$w eq ""} continue
    drv_log "=== mode $mode"
    press $w
    drv_wait 2500
    drv_shot a4b_probe_[string tolower $mode]
    if {$mode eq "Setup"} {
        set setup [drv_obj SCENE_SETUP]
        set sroot [drv_var $setup SCENE_SETUP main]
        foreach sub {Background Video Audio Rendering Plugin Clipper RAMpler "Virtual Set" "Camera "} {
            set r ""
            foreach w [all_descendants $sroot] {
                if {[winfo class $w] eq "Radiobutton" && ![catch {$w cget -text} t] && $t eq $sub && [winfo ismapped $w]} {set r $w; break}
            }
            drv_log "=== setup tab <$sub> button <$r>"
            if {$r ne ""} {press $r; drv_wait 2000}
        }
    }
}
drv_finish
