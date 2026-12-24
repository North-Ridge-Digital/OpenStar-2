# The On Air and Post applications of the original UI (Vizrt Viz Artist 2.8 scripts): ON_AIR (on_air.itk) and POST_PROD (post_production.itk), entered and left with the
# application buttons of APP_CONTROL (app_control.itk add_db_application: radio buttons on current_active_db). Needs editors_common.tcl and editors_lib.tcl.
# The engine side: RENDER_EDITOR::command 00629F50 / renderbase_command 006375E0 (the on-air window verbs, UPDATE), System::command 00666CD0 (RENDERWINDOW_STATE),
# Communication::processCommandNow 00550C30 (MAIN*ONAIR GET_INFO). Safety: the on-air and post windows are children of Tk frames of this (hidden-desktop) session;
# the session never presses Record or a device control (post_production's clip editor is opened, not used).

proc oa_app_button {value} {return [find_radio . current_active_db $value]}
proc oa_app {} {return [$::objects(app_control) is_on_air]}

proc scenario_onair {} {
    set on [oa_app_button ON_AIR]
    drv_check "the On Air application button exists" [expr {$on ne ""}] ""
    if {$on eq ""} return
    set scene [$::objects(SCENE_EDIT) get_object]
    press $on; drv_wait 1500
    drv_check "On Air is the active application" [drv_until {[$::objects(app_control) is_on_air]} 10000] ""
    set oa [drv_obj ON_AIR]
    drv_check "an ON_AIR editor exists" [expr {$oa ne ""}] ""
    if {$oa eq ""} return
    set state [drv_var $oa ON_AIR renderwindow_state]
    drv_check "ON_AIR read MAIN*SYSTEM*RENDERWINDOW_STATE (SCREEN or PBUFFER: $state)" [expr {$state eq "SCREEN" || $state eq "PBUFFER"}] $state
    drv_check "the answer is VIZ.cfg's renderwindow_state" [expr {$state eq [engine "MAIN*SYSTEM*RENDERWINDOW_STATE GET"]}] $state
    drv_check "the ON_AIR frame is on screen" [winfo ismapped [drv_var $oa ON_AIR main]] ""
    drv_check "RENDERER*UPDATE SET 1 reached the on-air renderer" [expr {[engine "RENDERER*UPDATE GET"] eq "1"}] [engine "RENDERER*UPDATE GET"]
    set hq [engine "MAIN*CONFIGURATION*RENDER_OPTION*HQ_ANAMORPHIC GET"]
    set created [drv_var $oa ON_AIR is_window_created]
    set wid [drv_var $oa ON_AIR window_id]
    drv_log "OBSERVED on air: HQ_ANAMORPHIC $hq, renderwindow_state $state, window created '$created', window id '$wid'"
    if {$created eq "YES" && $state eq "SCREEN"} {
        drv_check "WINDOW_OPEN_ON_PARENT answered a window id" [string is integer -strict $wid] $wid
        set frame [drv_var $oa ON_AIR window_frame]
        drv_check "RENDERER WINDOW_GET_ID names the Tk frame" [expr {[engine "RENDERER WINDOW_GET_ID"] eq [format 0x%x [winfo id $frame]]}] "[engine "RENDERER WINDOW_GET_ID"] / [winfo id $frame]"
    } elseif {$created eq ""} {
        drv_check "no on-air window without the conditions of on_air.itk (HQ_ANAMORPHIC $hq)" [expr {$hq ne "0" || $state ne "SCREEN"}] ""
    }
    if {$scene ne ""} {
        drv_check "the renderer shows the scene editor's scene (RENDERER SET_OBJECT)" [expr {[engine "RENDERER GET_OBJECT"] eq $scene}] "[engine "RENDERER GET_OBJECT"] / $scene"
    }
    # the info panel: GET_INFO when going on air, again with Now
    set info [drv_var $oa ON_AIR on_air_info]
    drv_check "the info panel shows MAIN*ONAIR GET_INFO" [string match "Hostname:*Port:*Uptime:*" [$info cget -text]] [$info cget -text]
    $info configure -text ""
    set now ""
    foreach w [all_descendants [drv_var $oa ON_AIR main]] {
        if {[winfo class $w] eq "Button" && [$w cget -text] eq "Now"} {set now $w}
    }
    press $now; drv_wait 500
    drv_check "Now refreshes the info panel" [string match "Hostname:*" [$info cget -text]] [$info cget -text]
    # the animation control: Start / Stop / Reset are RENDERER*STAGE START / STOP / SHOW 0.0 on the main layer's scene
    set anim [drv_var $oa ON_AIR animation_control_frame]
    foreach b {play stop reset} {
        press $anim.$b; drv_wait 400
    }
    drv_log "OBSERVED after Start/Stop/Reset: [engine "SCENE*[string range $scene 6 end]*STAGE GET"]"
    drv_check "the animation buttons reached the scene's stage (no error)" [expr {![string match ERROR* [engine "RENDERER*STAGE SHOW 0.0"]]}] [engine "RENDERER*STAGE SHOW 0.0"]
    # leave On Air for the scene application
    press [oa_app_button SCENE]; drv_wait 2000
    drv_check "the Scene application is active again" [drv_until {![$::objects(app_control) is_on_air]} 10000] ""
    drv_check "the ON_AIR frame is gone" [expr {![winfo exists [drv_var $oa ON_AIR main]] || ![winfo ismapped [drv_var $oa ON_AIR main]]}] ""
    drv_check "the renderer has no object after On Air (RENDERER SET_OBJECT \"\")" [expr {$hq ne "0" || [engine "RENDERER GET_OBJECT"] eq ""}] [engine "RENDERER GET_OBJECT"]
}

proc scenario_post {} {
    set post [oa_app_button POST_PROD]
    drv_check "the Post application button exists" [expr {$post ne ""}] ""
    if {$post eq ""} return
    # APP_CONTROL unpacks the Post button when the device manager has no write plugin (app_control.itk 680: the device manager's have_write_plugin), as on this unit:
    # no click reaches it, so the session `invoke`s it (its own command, open_db_application POST_PROD) as a click would
    drv_log "OBSERVED Post button: mapped [winfo ismapped $post], have_write_plugin [$::objects(device_manager) have_write_plugin]"
    if {[winfo ismapped $post]} {press $post} else {$post invoke}
    drv_wait 2500
    set pp [drv_obj POST_PROD]
    drv_check "a POST_PROD editor exists" [expr {$pp ne ""}] ""
    if {$pp eq ""} return
    set object [drv_var $pp POST_PROD editor_object]
    drv_check "the post renderer is $object" [expr {$object eq "POST" || $object eq "RENDERER"}] $object
    drv_check "the POST_PROD frame is on screen" [winfo ismapped [drv_var $pp POST_PROD main]] ""
    # POST_PROD::map keeps the window id in a method-local `window_id` (the class declares none; its destructor's lookup finds nothing): the engine's WINDOW_GET_ID shows
    # the window's parent
    drv_check "the post window is marked created" [expr {[drv_var $pp POST_PROD is_window_created] eq "YES"}] ""
    set frame [drv_var $pp POST_PROD window_frame]
    drv_check "POST WINDOW_GET_ID names the post Tk frame" [expr {[engine "$object WINDOW_GET_ID"] eq [format 0x%x [winfo id $frame]]}] "[engine "$object WINDOW_GET_ID"] / [winfo id $frame]"
    set scene [$::objects(SCENE_EDIT) get_object]
    drv_check "the clip editor gave the post renderer the scene (SET_OBJECT)" [expr {[engine "$object GET_OBJECT"] eq $scene}] "[engine "$object GET_OBJECT"] / $scene"
    set data [engine "$object*POST*DATA GET"]
    drv_check "POST*POST*DATA GET names the scene and the start / end times" [expr {[llength $data] >= 7 && [lindex $data 6] eq $scene}] $data
    # the clip editor session (editors_clip.tcl, ed_clip.tcl) works the clip editor here, while Post is open
    if {[info commands scenario_clip_body] ne ""} {
        if {[catch {scenario_clip_body $pp $object $scene} err]} {drv_check "scenario_clip_body ran to its end" 0 $err}
    }
    press [oa_app_button SCENE]; drv_wait 2000
    drv_check "the Scene application is active again after Post" [expr {![winfo ismapped [drv_var $pp POST_PROD main]]}] ""
    drv_check "leaving Post cleared the post renderer's object (SET_OBJECT \"\")" [expr {[engine "$object GET_OBJECT"] eq ""}] [engine "$object GET_OBJECT"]
}
