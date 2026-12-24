# The clip editor of the Post application (CLIP_EDIT, clip_edit.itk; Vizrt Viz Artist 2.8 scripts) on a unit without a recording device: the paths that answer without
# one. Never Record, never a device drop (the session's rule). The engine side is RENDERER_BASE::renderbase_command 006375E0 (POST*POST*<word>, SAA) as reconstructed.
# Called by scenario_post (ed_onair.tcl) while POST_PROD is open: `pp` is the POST_PROD object, `object` its renderer, `scene` the scene it was given.

proc clip_num {a b} {return [expr {[string is double -strict $a] && [string is double -strict $b] && abs($a - $b) < 1e-4}]}

proc scenario_clip_body {pp object scene} {
    set ce [drv_obj CLIP_EDIT]
    drv_log "OBSERVED POST_PROD clip_edit <[drv_var $pp POST_PROD clip_edit]>, CLIP_EDIT objects <[itcl::find objects -class CLIP_EDIT]>"
    drv_check "the Post application holds a CLIP_EDIT (post_production.itk 76)" [expr {$ce ne ""}] ""
    if {$ce eq ""} return
    # no device: the unit's device manager offers none that records (DEVICE*DATA: I2 Audio Control without play, DataPool Device inactive)
    drv_check "no device is set (clip editor and engine)" [expr {[drv_var $ce CLIP_EDIT current_device] eq "" && [engine "$object*POST*DEVICE GET"] eq "NONE"}] \
        "<[drv_var $ce CLIP_EDIT current_device]> [engine "$object*POST*DEVICE GET"]"
    # recompute: no device -> the record frame and the clip name are disabled, the clip name (not the timecode) is packed, "use Stops" is not packed
    set rec [drv_var $ce CLIP_EDIT record]
    drv_check "the Record button is disabled without a device" [expr {[$rec cget -state] eq "disabled"}] [$rec cget -state]
    set cn [drv_var $ce CLIP_EDIT clip_name]
    drv_check "the clip name is shown and disabled" [expr {[winfo manager $cn] eq "pack" && [$cn cget -state] eq "disabled"}] "[winfo manager $cn] [$cn cget -state]"
    set tf [drv_var $ce CLIP_EDIT timecode_frame]
    drv_check "the timecode entry is not packed (no device without clips)" [expr {[winfo manager $tf] eq ""}] [winfo manager $tf]
    set us [drv_var $ce CLIP_EDIT use_stops]
    drv_check "use Stops is not packed (no real time recording device)" [expr {[winfo manager $us] eq ""}] [winfo manager $us]
    # without a device, device_realtime_record is "" (not NO): antialiasing is switched off and disabled
    set aa [drv_var $ce CLIP_EDIT aa_frame].active
    drv_check "Antialiasing is disabled and off (engine SAA*ACTIVE 0)" [expr {[$aa cget -state] eq "disabled" && [engine "$object*SAA*ACTIVE GET"] eq "0"}] "[$aa cget -state] [engine "$object*SAA*ACTIVE GET"]"
    # the times: End, then Begin, typed into their controls (end_time_changed / start_time_changed send POST*END / POST*START SET in seconds)
    set et [drv_var $ce CLIP_EDIT end_time]
    set st [drv_var $ce CLIP_EDIT start_time]
    type_value $et 40; drv_wait 500
    set got [engine "$object*POST*END GET"]
    drv_check "a typed End reaches the engine (POST*END SET frame_to_second 40)" [clip_num $got [frame_to_second 40]] "$got / [frame_to_second 40]"
    type_value $st 5; drv_wait 500
    set got [engine "$object*POST*START GET"]
    drv_check "a typed Begin reaches the engine (POST*START SET frame_to_second 5)" [clip_num $got [frame_to_second 5]] "$got / [frame_to_second 5]"
    set dl [drv_var $ce CLIP_EDIT duration_label]
    drv_check "the duration label counts the fields (end - begin + 2)" [expr {[$dl cget -text] eq "Duration: [expr {40 - 5 + 2}] fields"}] [$dl cget -text]
    # Continue: the toggle enables its time and sends it; off sends 0.0
    set tl [drv_var $ce CLIP_EDIT timeline_frame]
    set cb $tl.line3.continue
    set ct [drv_var $ce CLIP_EDIT continue_time]
    press $cb; drv_wait 500
    set got [engine "$object*POST*CONTINUE GET"]
    drv_check "Continue on sends its time (POST*CONTINUE SET)" [clip_num $got [frame_to_second [$ct get]]] "$got / [$ct get]"
    type_value $ct 20; drv_wait 500
    set got [engine "$object*POST*CONTINUE GET"]
    drv_check "a typed continue time reaches the engine" [clip_num $got [frame_to_second 20]] "$got / [frame_to_second 20]"
    press $cb; drv_wait 500
    drv_check "Continue off sends 0.0" [clip_num [engine "$object*POST*CONTINUE GET"] 0] [engine "$object*POST*CONTINUE GET"]
    # the output size: the label shows the scaled on-air size (screen_size_update, 250 ms later; no device to ask CHECK_IMAGE_SIZE)
    set ss [drv_var $ce CLIP_EDIT screen_size]
    set sl [drv_var $ce CLIP_EDIT screen_size_label]
    type_value $ss 50; drv_wait 1000
    set want "[expr {round($::objects(ON_AIR_WIDTH) * 0.5)}] x [expr {round($::objects(ON_AIR_HEIGHT) * 0.5)}]"
    drv_check "Output Size 50 % shows half the on-air size" [expr {[$sl cget -text] eq $want}] "[$sl cget -text] / $want"
    type_value $ss 100; drv_wait 1000
    drv_check "and 100 % the on-air size again" [expr {[$sl cget -text] eq "$::objects(ON_AIR_WIDTH) x $::objects(ON_AIR_HEIGHT)"}] [$sl cget -text]
    # the engine's view of the clip: start, end, no device, no name, no timecode, no stops, the scene
    set data [engine "$object*POST*DATA GET"]
    drv_check "POST*DATA GET holds the typed times, NONE, the scene" \
        [expr {[clip_num [lindex $data 0] [frame_to_second 5]] && [clip_num [lindex $data 1] [frame_to_second 40]] && [lindex $data 2] eq "NONE" && [lindex $data 6] eq $scene}] $data
    # the original refuses a record without a device (asked of the engine directly: the session never presses Record)
    drv_check "the engine refuses RECORD without a device" [string match "*Can not record without a Device*" [engine "$object*POST RECORD 0"]] [engine "$object*POST RECORD 0"]
}
