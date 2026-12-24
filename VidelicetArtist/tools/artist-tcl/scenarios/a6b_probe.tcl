# A6b bring-up probe: opens the Config view of the main window, selects each section of its list with a click and prints the widgets the section's editor shows.
# Tk events only. The traffic log (.err of the run, -VerboseTraffic) shows the MAIN*CONFIGURATION commands each editor sends.
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/a6_lib.tcl
source $d/a6_helpers.tcl

proc widget_values {root} {
    set out {}
    foreach w [all_descendants $root] {
        if {![winfo ismapped $w]} continue
        set class [winfo class $w]
        switch -- $class {
            Entry {lappend out [list entry $w [$w get] [$w cget -state]]}
            Radiobutton {
                if {[catch {set var [$w cget -variable]; set val [$w cget -value]; set cur [uplevel #0 [list set $var]]}] == 0 && $cur eq $val} {lappend out [list radio-on $w [$w cget -text] $val]}
            }
            Checkbutton {
                if {[catch {set var [$w cget -variable]; set cur [uplevel #0 [list set $var]]}] == 0} {lappend out [list check $w [$w cget -text] $cur]}
            }
            Label {if {![catch {$w cget -text} t] && $t ne ""} {lappend out [list label $w $t]}}
            Listbox {lappend out [list listbox $w [$w get 0 end]]}
            default {}
        }
    }
    return $out
}

section "config probe" {
    set b [app_button CONFIG]
    drv_log "Config button: $b"
    click_widget $b
    drv_wait 2500
    set c [drv_obj CONFIG]
    drv_log "CONFIG object: $c"
    set main [drv_var $c CONFIG main]
    drv_log "main window $main mapped [winfo ismapped $main]"
    set hl ""
    foreach w [all_descendants $main] {if {[winfo class $w] eq "TixHList" || [winfo class $w] eq "HList"} {set hl $w; break}}
    drv_log "section list $hl: [$hl info children]"
    foreach s [$hl info children] {
        lassign [tree_row_point $hl $s] rx ry
        drv_click $hl $rx $ry
        drv_wait 1200
        drv_log "SECTION $s [$hl entrycget $s -text]"
        foreach v [widget_values "$main.frame.edit"] {drv_log "   $v"}
    }
    drv_shot a6b_config
}
drv_finish
