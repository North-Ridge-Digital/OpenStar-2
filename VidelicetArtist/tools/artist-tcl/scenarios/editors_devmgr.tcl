# Session devmgr: the Device Control window (DEVICE_MANAGER, device_manager.itk) and its TIMECODE control (timecode.itk), opened with the bottom bar's "Device Control"
# toggle (app_control.itk 190-200: packed when DEVICE GET_BUILT_IN lists device plugins). No device is played, cued, recorded or shuttled: only the list and the selection.
# Select with ARTIST_STEPS=editors_devmgr.tcl.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2000
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl

proc dm_main {} {
    foreach w [winfo children .toplevel] {if {[string match ".toplevel.device_manager*" $w]} {return $w}}
    return ""
}
proc scenario_device_manager {} {
    set toggle ""
    foreach w [all_descendants .] {
        if {[winfo class $w] eq "Checkbutton" && ![catch {$w cget -text} t] && $t eq "Device Control"} {set toggle $w}
    }
    set built [engine "DEVICE GET_BUILT_IN"]
    drv_check "the bottom bar shows Device Control (DEVICE GET_BUILT_IN lists device plugins)" [expr {$toggle ne "" && [winfo ismapped $toggle] && [llength $built] > 0}] "$toggle <$built>"
    if {$toggle eq ""} return
    press $toggle
    drv_wait 2000
    set m [dm_main]
    drv_check "the toggle places the Device Control window" [expr {$m ne "" && [winfo ismapped $m]}] $m
    if {$m eq "" || ![winfo ismapped $m]} return
    # the device list: entry n is DEVICE n, its text the name of DEVICE*DATA GET; an Inactive device or one whose second field is NO is hidden (device_manager.itk recompute)
    set data [engine "DEVICE*DATA GET"]
    set hl ""
    foreach w [all_descendants $m] {if {[winfo class $w] eq "TixHList" && [$w info exists 1]} {set hl $w; break}}
    drv_check "the device list has the 10 devices" [expr {$hl ne "" && [llength [$hl info children]] == 10}] $hl
    if {$hl eq ""} return
    # recompute's rule: hidden when Inactive, field 1 NO, field 3 NO in PLAY mode, or (Record mode) a device that can neither render frame by frame nor record in real time
    set dm [lindex [itcl::find objects -class DEVICE_MANAGER] 0]
    set status [drv_var $dm DEVICE_MANAGER editor_status]
    set texts {}; set shown {}; set want_shown {}
    for {set x 1} {$x <= 10} {incr x} {
        set e [lindex $data [expr {$x - 1}]]
        lappend texts [string trim [$hl item cget $x 0 -text]]
        if {![$hl info hidden $x]} {lappend shown $x}
        set record [expr {[lindex $e 4] eq "NO" && [lindex $e 8] eq "NO" && $status eq "RECORD"}]
        if {!([lindex $e 0] eq "Inactive" || [lindex $e 1] eq "NO" || ([lindex $e 3] eq "NO" && $status eq "PLAY") || $record)} {lappend want_shown $x}
    }
    drv_log "OBSERVED editor_status $status"
    set want_texts [lmap e $data {string trim [lindex $e 0]}]
    drv_log "OBSERVED device list <$texts> shown <$shown>"
    drv_check "each entry shows its device's name from DEVICE*DATA GET" [expr {$texts eq $want_texts}] "<$texts> <$want_texts>"
    # on this unit no device is shown in PLAY mode: I2 Audio Control (stock: "YES -1 NO NO ...") cannot play back, DataPool Device is not active
    drv_check "the shown devices follow recompute's rule (stock device data: none in PLAY mode)" [expr {$shown eq $want_shown}] "shown <$shown> want <$want_shown>"
    drv_check "with no device shown, nothing is selected" [expr {[llength $shown] > 0 || [$hl selection get] eq ""}] [$hl selection get]
    if {[llength $shown] == 0} {
        set tcs [lsearch -all -inline -glob [itcl::find objects -class TIMECODE] ::DEVICE_MANAGER::*]
        drv_check "the window holds its TIMECODE control" [expr {[llength $tcs] >= 1}] $tcs
        if {[llength $tcs]} {
            set tc [lindex $tcs 0]
            drv_check "TIMECODE shows field 0 as 00:00:00:00" [expr {[$tc get_value_in_fields] == 0 && [string match "00:00:00?00" [$tc get_value_in_timecode]]}] "[$tc get_value_in_fields] [$tc get_value_in_timecode]"
        }
        press [lindex [lmap w [all_descendants .] {expr {[winfo class $w] eq "Checkbutton" && ![catch {$w cget -text} t] && $t eq "Device Control" ? $w : [continue]}}] 0]
        drv_wait 1000
        drv_check "the toggle removes the window again" [expr {![winfo ismapped $m]}]
        return
    }
    # select the shown device: without clips (field 5 NO) the clip list stays empty
    set x [lindex $shown 0]
    set bb [$hl info bbox $x]
    drv_click $hl [expr {([lindex $bb 0] + [lindex $bb 2]) / 2}] [expr {([lindex $bb 1] + [lindex $bb 3]) / 2}]
    drv_wait 1500
    drv_check "a click selects the device" [expr {[$hl selection get] eq $x}] [$hl selection get]
    set clips ""
    foreach w [all_descendants $m] {if {[winfo class $w] eq "TixHList" && $w ne $hl} {set clips $w}}
    drv_check "a device without clip capability lists no clips" [expr {$clips ne "" && [llength [$clips info children]] == 0}] $clips
    # the TIMECODE control of the window (set to field 0 by the constructor)
    set tcs [lsearch -all -inline -glob [itcl::find objects -class TIMECODE] ::DEVICE_MANAGER::*]
    drv_check "the window holds its TIMECODE control" [expr {[llength $tcs] >= 1}] $tcs
    if {[llength $tcs]} {
        set tc [lindex $tcs 0]
        drv_check "TIMECODE shows field 0 as 00:00:00:00" [expr {[$tc get_value_in_fields] == 0 && [string match "00:00:00?00" [$tc get_value_in_timecode]]}] "[$tc get_value_in_fields] [$tc get_value_in_timecode]"
    }
    press $toggle
    drv_wait 1000
    drv_check "the toggle removes the window again" [expr {![winfo ismapped $m]}]
}
foreach s {scenario_device_manager} {
    if {[catch {$s} err]} {drv_check "$s ran to its end" 0 $err}
}
drv_finish
