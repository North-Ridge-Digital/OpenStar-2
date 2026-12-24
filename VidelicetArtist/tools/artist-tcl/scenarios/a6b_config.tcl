# A6b scenario 1: the Config view of the main window (config.itk and the CFG_EDITOR_*.itk editors) in the real UI, Tk events only.
#  1. every section of the list opens its editor (the list is the one config.itk builds for this unit);
#  2. the widgets show the unit's values: each is compared with an independent reading of the unit's VIZ.cfg (a6b_lib.tcl cfg_read, written from the file format);
#  3. the Save button without an edit writes <save root>\config\VIZ.cfg: the same bytes as the unit's file (the unit is never written);
#  4. edits through the widgets (typed entries with <Return>, toggles, radio buttons) reach the saved scratch file: the saved file equals the unit's file with exactly those values changed.
# Needs a6_lib.tcl, a6_helpers.tcl and a6b_lib.tcl (sourced by a6b_all.tcl).

proc chk_entry {c rel section key {numeric 0} {label ""}} {
    set w [cw $c $rel]
    set want [cfg_value $::unit_cfg $section $key]
    if {![winfo exists $w]} {drv_check "$section.$key: widget $rel exists" 0 $w; return}
    set got [$w get]
    set ok [expr {$got eq $want}]
    if {!$ok && $numeric && [string is double -strict $got] && [string is double -strict $want]} {set ok [expr {abs($got - $want) < 1e-6}]}
    drv_check "[expr {$label ne "" ? $label : "$section $key"}] shown as in the unit's VIZ.cfg" $ok "widget <$got> unit <$want>"
}
proc chk_check {c rel section key {label ""}} {
    set w [cw $c $rel]
    set want [cfg_value $::unit_cfg $section $key]
    if {![winfo exists $w]} {drv_check "$section.$key: widget $rel exists" 0 $w; return}
    set got [button_var $w]
    drv_check "[expr {$label ne "" ? $label : "$section $key"}] shown as in the unit's VIZ.cfg" [expr {$got eq $want}] "widget <$got> unit <$want>"
}
# the radio button of a group that is on: the variable's value
proc chk_radio {c rel section key {map {}} {label ""}} {
    set w [cw $c $rel]
    set want [cfg_value $::unit_cfg $section $key]
    if {$map ne ""} {set want [string map $map $want]}
    if {![winfo exists $w]} {drv_check "$section.$key: widget $rel exists" 0 $w; return}
    set got [button_var $w]
    drv_check "[expr {$label ne "" ? $label : "$section $key"}] shown as in the unit's VIZ.cfg" [expr {$got eq $want}] "widget <$got> unit <$want>"
}

section "config: open the view" {
    set ::unit_cfg [cfg_read [engine_cfg]]
    # the configuration the engine runs on: the HD copy (1080P_2997_SMPTE274) or an SD unit's own (USER_DEFINED <width> <height> <rate> ...)
    set ::out_sys [cfg_value $::unit_cfg VIDEO output_system]
    drv_check "the independent reader finds the unit's output system" [expr {[lindex $::out_sys 0] in {1080P_2997_SMPTE274 USER_DEFINED}}] $::out_sys
    set ::c [config_view]
    drv_check "the Config application button opens the editor" [expr {$::c ne "" && [winfo ismapped [config_main $::c]]}] $::c
    set hl [config_list $::c]
    set sections [$hl info children]
    # config.itk for this unit (product EVEREST, windows, system INCA: no Panasonic CGP; MAIN*HARDWARE*VIDEO_OUTPUT VIDEO_HARDWARE_CLIPSTATION, as stock answers on the unit's
    # files: VIDEO_OUTPUT is built, TARGA3200 is not (config.itk 183-205); no NR2 / NR21 key refusals shown): the list it builds
    set expected {ARCHIVE AUDIO CAMERA COMM CLOCK_FORMATS DATA_ROOT_DIRECTORY FTP_DEFAULT_URL DEVICEMANAGER EDITOR_PREFERENCES FONTCODE 3DIMPORT-OPTIONS GUI-IMAGE-IMPORT IMAGE_CONV IMPORT VIDEO SCREEN_LAYOUT RENDEROPTIONS SCENE_DEFAULT SENSOR VIDEO_OUTPUT SPACEBALL MAP_SERVER}
    drv_check "the section list is the one config.itk builds" [expr {$sections eq $expected}] $sections
    set ::config_sections $sections
}

section "config: every editor opens" {
    foreach s $::config_sections {
        config_select $::c $s
        set frames {}
        foreach f [winfo children [config_edit_frame $::c]] {if {[winfo ismapped $f]} {lappend frames [winfo name $f]}}
        drv_check "section $s: exactly one editor frame is mapped" [expr {[llength $frames] == 1}] $frames
    }
}

section "config: the widgets show the unit's values" {
    set c $::c
    config_select $c AUDIO
    chk_entry $c audio_.entry_frame.path_entry AUDIO clip_data_directory
    chk_check $c audio_.active.line1.active AUDIO active
    config_select $c CAMERA
    chk_check $c camera.vs_active_frame.l1.vs_active CAMERA VS_active
    chk_entry $c camera.studio.studio CAMERA studio
    chk_entry $c camera.command.studio CAMERA io_command
    chk_entry $c camera.setup.studio CAMERA setup
    chk_entry $c camera.onair_camera.frame.entry CAMERA default_onair_camera
    config_select $c COMM
    chk_entry $c comm.right.service COMMUNICATION service
    chk_entry $c comm.mulitcast_udp_raised_frame.mulitcast_ip_frame.mulitcast_ip COMMUNICATION MulticastIp
    chk_entry $c comm.mulitcast_udp_raised_frame.udp_multicast_port_changed.frame.entry COMMUNICATION UdpPort
    chk_radio $c comm.mulitcast_udp_raised_frame.mulitcast_udp_frame.none COMMUNICATION EnableUdpAndMulticast
    config_select $c CLOCK_FORMATS
    for {set n 0} {$n < 20} {incr n} {
        set side [expr {$n < 10 ? "left" : "right"}]
        chk_entry $c clock_formats.format_frame.frame.$side.entry$n.format_entry$n CLOCK_FORMATS Clock-format[expr {$n + 1}] 0 "CLOCK_FORMATS Clock-format[expr {$n + 1}]"
    }
    config_select $c DATA_ROOT_DIRECTORY
    chk_entry $c data_root_dir_.entry_frame.path_entry DATA_ROOT_DIRECTORY data_root_directory
    config_select $c FTP_DEFAULT_URL
    for {set n 1} {$n <= 5} {incr n} {
        chk_entry $c cfg_editor_ftp_default.line_$n.name_entry FTP_DEFAULT default$n-name
        chk_entry $c cfg_editor_ftp_default.line_$n.user_entry FTP_DEFAULT default$n-user
        chk_entry $c cfg_editor_ftp_default.line_$n.pass_entry FTP_DEFAULT default$n-pass
        chk_entry $c cfg_editor_ftp_default.line_$n.url_entry FTP_DEFAULT default$n-url
    }
    config_select $c EDITOR_PREFERENCES
    chk_check $c editorpreferences.interactive_mode.active EDITOR_OPTIONS InteractiveMode
    chk_check $c editorpreferences.mouse_over.active EDITOR_OPTIONS KeepMouseOver
    chk_check $c editorpreferences.menu_popup_scale.active EDITOR_OPTIONS EditorMenuPopUpScale
    chk_check $c editorpreferences.menu_popup_rotation.active EDITOR_OPTIONS EditorMenuPopUpRotation
    chk_check $c editorpreferences.menu_popup_center.active EDITOR_OPTIONS EditorMenuPopUpCenter
    chk_check $c editorpreferences.menu_popup_anim.active EDITOR_OPTIONS EditorMenuPopUpAnim
    chk_check $c editorpreferences.menu_popup_extrusion.active EDITOR_OPTIONS EditorMenuPopUpExtrusion
    chk_check $c editorpreferences.menu_popup_properties.active EDITOR_OPTIONS EditorMenuPopUpProperties
    chk_radio $c editorpreferences.scale_pivot_mode.none EDITOR_OPTIONS EditorScalePivotMode
    chk_radio $c editorpreferences.scale_direction_mode.none EDITOR_OPTIONS EditorScaleDirectionMode
    config_select $c 3DIMPORT-OPTIONS
    chk_check $c 3doptions.3d_frame.the_rest.obj_frame.tmp1.obj_unify 3DIMPORT_OPTIONS obj_unify
    chk_check $c 3doptions.3d_frame.the_rest.obj_frame.tmp2.obj_face 3DIMPORT_OPTIONS obj_recalc_face
    chk_entry $c 3doptions.3d_frame.the_rest.obj_frame.obj_angle.frame.entry 3DIMPORT_OPTIONS obj_shading_angle 1
    config_select $c GUI-IMAGE-IMPORT
    for {set n 1} {$n <= 9} {incr n} {
        chk_entry $c image_import.right.line$n.left_entry$n GUI-IMAGE-IMPORT combine$n-rgb
        chk_entry $c image_import.right.line$n.right_entry$n GUI-IMAGE-IMPORT combine$n-alpha
    }
    config_select $c IMAGE_CONV
    for {set n 1} {$n <= 9} {incr n} {
        chk_entry $c image_conv.right.line$n.left_entry$n IMAGE_CONV image_conv$n-replace
        chk_entry $c image_conv.right.line$n.right_entry$n IMAGE_CONV image_conv$n-with
    }
    foreach s {ARCHIVE IMPORT} {
        config_select $c $s
        for {set n 1} {$n <= 5} {incr n} {
            chk_entry $c cfg_editor_paths_$s.entry_frame($n).alias_entry($n) $s [string tolower $s]$n-alias
            chk_entry $c cfg_editor_paths_$s.entry_frame($n).path_entry($n) $s [string tolower $s]$n-path
        }
    }
    config_select $c VIDEO
    for {set n 1} {$n <= 4} {incr n} {
        set w [cw $c video.right.line$n.not_used]
        drv_check "VIDEO input_system$n shown as in the unit's VIZ.cfg" [expr {[winfo exists $w] && [string toupper [button_var $w]] eq [cfg_value $::unit_cfg VIDEO input_system$n]}] "widget <[button_var $w]> unit <[cfg_value $::unit_cfg VIDEO input_system$n]>"
    }
    config_select $c SCREEN_LAYOUT
    # 1080P_2997_SMPTE274: 1920 x 1080 at 29.97 frames (the engine's video system table, written by hand: Videosystem names); USER_DEFINED: the record's width, height and rate
    # (an SD unit: 720 480 29.970001, shown as 29.97); the aspect is VIDEO output_aspect shown with 3 decimals
    if {[lindex $::out_sys 0] eq "USER_DEFINED"} {
        lassign [lrange $::out_sys 1 3] want_w want_h want_rate
        set want_rate [format %.2f $want_rate]
    } else {
        lassign {1920 1080 29.97} want_w want_h want_rate
    }
    drv_check "SCREEN_LAYOUT width" [expr {[[cw $c screen_layout.top_frame.user_data.width.frame.entry] get] eq $want_w}] "[[cw $c screen_layout.top_frame.user_data.width.frame.entry] get] wanted $want_w"
    drv_check "SCREEN_LAYOUT height" [expr {[[cw $c screen_layout.top_frame.user_data.height.frame.entry] get] eq $want_h}] "[[cw $c screen_layout.top_frame.user_data.height.frame.entry] get] wanted $want_h"
    drv_check "SCREEN_LAYOUT frame rate" [expr {[[cw $c screen_layout.top_frame.user_data.frame_rate.frame.entry] get] eq $want_rate}] "[[cw $c screen_layout.top_frame.user_data.frame_rate.frame.entry] get] wanted $want_rate"
    drv_check "SCREEN_LAYOUT aspect is VIDEO output_aspect" [expr {abs([[cw $c screen_layout.top_frame.aspect.frame.entry] get] - [cfg_value $::unit_cfg VIDEO output_aspect]) < 0.001}] "[[cw $c screen_layout.top_frame.aspect.frame.entry] get] [cfg_value $::unit_cfg VIDEO output_aspect]"
    config_select $c RENDEROPTIONS
    chk_check $c renderoptions.graphics_setup.l1.line_aa RENDER_OPTIONS line_antialiasing
    chk_check $c renderoptions.ecs.l1.ecs RENDER_OPTIONS ecs
    chk_check $c renderoptions.displaylist_frame.l1.display_list RENDER_OPTIONS use_displaylist
    chk_check $c renderoptions.shders_frame.l1.shaders RENDER_OPTIONS use_shaders
    chk_check $c renderoptions.preshape_key_frame.l1.preshaped_key RENDER_OPTIONS preshaped_key
    chk_check $c renderoptions.use_nv_frame_counter_frame.l1.use_nvidia_frame_counter RENDER_OPTIONS use_nv_frame_counter
    chk_radio $c renderoptions.keep_editing_aspect.l1.off RENDER_OPTIONS keep_editing_aspect {0 OFF 1 ON}
    config_select $c SCENE_DEFAULT
    chk_entry $c scene_default.camera_frame.camera.near.frame.entry SCENE_DEFAULTS camera_near 1
    chk_entry $c scene_default.camera_frame.camera.far.frame.entry SCENE_DEFAULTS camera_far 1
    config_select $c SENSOR
    for {set n 1} {$n <= 10} {incr n} {
        chk_entry $c sensor.right.line$n.name$n SENSOR sensor$n-name
        chk_entry $c sensor.right.line$n.command$n SENSOR sensor$n-command
    }
    config_select $c SPACEBALL
    chk_radio $c spaceBall.spaceball_mode_frame.none CAMERA SpaceBallMode {0 NONE}
    foreach {n rel} {1 object_control_button 2 pan_only_button 3 tilt_only_button 4 roll_only_button 5 x_only_button 6 y_only_button 7 z_only_button 8 transformation_only_button 9 direction_only_button} {
        chk_entry $c spaceBall.space_ball_frame.button_frame.$rel.frame.entry CAMERA SpaceBallButton$n
    }
    config_select $c MAP_SERVER
    chk_entry $c map_server.attribution_frame.attribution_font_frame.attribution_font_name MAP_SERVER MapAttributionFont
    chk_check $c map_server.attribution_frame.attribution_bold.active MAP_SERVER MapAttributionBold
    chk_check $c map_server.attribution_frame.attribution_italic.active MAP_SERVER MapAttributionItalic
    drv_shot a6b_config_values
}

proc press_save {c} {
    set save [find_button [config_main $c] Save]
    drv_check "the Save button exists" [expr {$save ne ""}] $save
    file delete -force [file dirname [scratch_cfg]]
    answer_dialogs 12000 ""
    click_widget $save
    drv_wait 3500
    drv_log "dialogs seen: $::dialog_seen"
    return $save
}

# The unit's VIZ.cfg was written by a Viz build that also knows two keys of BACKGROUND_LOADER (LogLevelDebug, ForceQuality); the viz.exe of this unit (2014-02-18) does not contain
# either name (a scan of the file for the byte strings finds 0 occurrences), so its CONFIGURATION_DATA::Save does not write them: the expected saved file is the unit's file without
# those two lines. `edits` is a list of {section key value}: the first line of that key inside the section gets the value.
# The Import view lists its directory when the UI starts and writes it back (import.itk 831: `MAIN*CONFIGURATION*IMPORT*PATH_DEFAULT SET $current_dir`). On the unit that is the
# saved import-default itself; on this PC the unit's C:/Program Files/vizrt/viz does not exist and the view lists the host's VIZ_PATH instead: the saved file then carries that.
proc import_default_edit {} {
    set now [engine "MAIN*CONFIGURATION*IMPORT*PATH_DEFAULT GET"]
    return [list IMPORT import-default $now]
}
proc expected_cfg_text {edits} {
    lappend edits [import_default_edit]
    set drop {{BACKGROUND_LOADER LogLevelDebug} {BACKGROUND_LOADER ForceQuality}}
    set out {}
    set section ""
    foreach line [cfg_lines [engine_cfg]] {
        if {[regexp {^SECTION (.*)$} $line -> name]} {set section [string trim $name]}
        set key ""
        if {[set eq [string first " = " $line]] > 0} {set key [string range $line 0 [expr {$eq - 1}]]} elseif {[string match "* =" $line]} {set key [string range $line 0 end-2]}
        if {$key ne "" && [lsearch -exact $drop [list $section $key]] >= 0} continue
        foreach e $edits {
            lassign $e es ek ev
            if {$es eq $section && $ek eq $key} {set line "$key = $ev"; break}
        }
        lappend out $line
    }
    # the split leaves an empty last element for the final newline: the join puts the line ends back
    return [join $out "\r\n"]
}

section "config: Save without an edit" {
    set c $::c
    press_save $c
    drv_check "Save wrote the scratch VIZ.cfg below the save root" [file exists [scratch_cfg]] [scratch_cfg]
    drv_check "the restart question was shown" [expr {[lsearch -glob $::dialog_seen "*restart viz*"] >= 0}] $::dialog_seen
    if {[file exists [scratch_cfg]]} {
        set saved [cfg_read [scratch_cfg]]
        set diff [cfg_diff $::unit_cfg $saved]
        # the two keys this viz.exe does not write are in the HD copy's file; a unit file without them saves without a difference
        set unknown {{BACKGROUND_LOADER LogLevelDebug 0 <missing>} {BACKGROUND_LOADER ForceQuality 1 <missing>}}
        set others {}
        set imp [import_default_edit]
        drv_log "OBSERVED import-default after the Import view's startup write: <[lindex $imp 2]>"
        foreach item $diff {
            if {[lrange $item 0 1] eq {IMPORT import-default} && [lindex $item 3] eq [lindex $imp 2]} continue
            if {$item ni $unknown} {lappend others $item}
        }   ;# not `d`: a global here, a6b_all.tcl sources the next part from $d
        drv_check "the saved file has the unit's values except the two keys this viz.exe does not know" [expr {$others eq {}}] [lrange $diff 0 5]
        drv_check "the saved file is the unit's VIZ.cfg byte for byte (less those two lines)" [expr {[read_binary [scratch_cfg]] eq [expected_cfg_text {}]}] "[file size [scratch_cfg]] [string length [expected_cfg_text {}]]"
    }
    drv_check "the unit's VIZ.cfg was not touched" [expr {[file mtime $::env(ARTIST_UNIT_CFG)] == $::unit_cfg_mtime}] [file mtime $::env(ARTIST_UNIT_CFG)]
}

section "config: edits through the widgets reach the saved file" {
    set c $::c
    set edits {}
    # COMM: the Tcp port entry (typed + <Return>), the Additional Communication radio button (Udp) and the Udp port control
    config_select $c COMM
    type_entry [cw $c comm.right.service] 6101
    lappend edits {COMMUNICATION service 6101}
    click_widget [cw $c comm.mulitcast_udp_raised_frame.mulitcast_udp_frame.udp]
    drv_wait 500
    lappend edits {COMMUNICATION EnableUdpAndMulticast 1}
    type_entry [cw $c comm.mulitcast_udp_raised_frame.udp_multicast_port_changed.frame.entry] 6200
    lappend edits {COMMUNICATION UdpPort 6200}
    drv_check "COMM: the engine answers the new service" [expr {[engine "MAIN*CONFIGURATION*COMMUNICATION*SERVICE GET"] eq "6101"}] [engine "MAIN*CONFIGURATION*COMMUNICATION*SERVICE GET"]
    # AUDIO
    config_select $c AUDIO
    type_entry [cw $c audio_.entry_frame.path_entry] ./data/audio2
    lappend edits {AUDIO clip_data_directory ./data/audio2}
    # CAMERA
    config_select $c CAMERA
    type_entry [cw $c camera.studio.studio] Studio1
    lappend edits {CAMERA studio Studio1}
    click_widget [cw $c camera.vs_active_frame.l1.vs_active]
    drv_wait 500
    lappend edits {CAMERA VS_active 0}
    # CLOCK_FORMATS
    config_select $c CLOCK_FORMATS
    type_entry [cw $c clock_formats.format_frame.frame.right.entry10.format_entry10] hh:mm:ss.d
    lappend edits {CLOCK_FORMATS Clock-format11 hh:mm:ss.d}
    # EDITOR_PREFERENCES
    config_select $c EDITOR_PREFERENCES
    click_widget [cw $c editorpreferences.interactive_mode.active]
    drv_wait 400
    lappend edits {EDITOR_OPTIONS InteractiveMode 1}
    click_widget [cw $c editorpreferences.menu_popup_scale.active]
    drv_wait 400
    lappend edits {EDITOR_OPTIONS EditorMenuPopUpScale 0}
    # 3DIMPORT-OPTIONS
    config_select $c 3DIMPORT-OPTIONS
    click_widget [cw $c 3doptions.3d_frame.the_rest.obj_frame.tmp2.obj_face]
    drv_wait 400
    lappend edits {3DIMPORT_OPTIONS obj_recalc_face 1}
    type_entry [cw $c 3doptions.3d_frame.the_rest.obj_frame.obj_angle.frame.entry] 45
    lappend edits {3DIMPORT_OPTIONS obj_shading_angle 45}
    # GUI-IMAGE-IMPORT, IMAGE_CONV
    config_select $c GUI-IMAGE-IMPORT
    type_entry [cw $c image_import.right.line1.left_entry1] _rgb
    type_entry [cw $c image_import.right.line1.right_entry1] _a
    lappend edits {GUI-IMAGE-IMPORT combine1-rgb _rgb} {GUI-IMAGE-IMPORT combine1-alpha _a}
    config_select $c IMAGE_CONV
    type_entry [cw $c image_conv.right.line2.left_entry2] aa
    type_entry [cw $c image_conv.right.line2.right_entry2] bb
    lappend edits {IMAGE_CONV image_conv2-replace aa} {IMAGE_CONV image_conv2-with bb}
    # IMPORT, ARCHIVE paths
    config_select $c IMPORT
    type_entry [cw $c cfg_editor_paths_IMPORT.entry_frame(1).alias_entry(1)] Imp1
    type_entry [cw $c cfg_editor_paths_IMPORT.entry_frame(1).path_entry(1)] ./imp1
    lappend edits {IMPORT import1-alias Imp1} {IMPORT import1-path ./imp1}
    config_select $c ARCHIVE
    type_entry [cw $c cfg_editor_paths_ARCHIVE.entry_frame(1).alias_entry(1)] Arc1
    type_entry [cw $c cfg_editor_paths_ARCHIVE.entry_frame(1).path_entry(1)] ./arc1
    lappend edits {ARCHIVE archive1-alias Arc1} {ARCHIVE archive1-path ./arc1}
    # SENSOR, FTP_DEFAULT_URL, SCENE_DEFAULT
    config_select $c SENSOR
    type_entry [cw $c sensor.right.line1.name1] S1
    type_entry [cw $c sensor.right.line1.command1] cmd1
    lappend edits {SENSOR sensor1-name S1} {SENSOR sensor1-command cmd1}
    config_select $c FTP_DEFAULT_URL
    type_entry [cw $c cfg_editor_ftp_default.line_1.name_entry] n1
    type_entry [cw $c cfg_editor_ftp_default.line_1.user_entry] u1
    type_entry [cw $c cfg_editor_ftp_default.line_1.pass_entry] p1
    type_entry [cw $c cfg_editor_ftp_default.line_1.url_entry] ftp://h/x
    lappend edits {FTP_DEFAULT default1-name n1} {FTP_DEFAULT default1-user u1} {FTP_DEFAULT default1-pass p1} {FTP_DEFAULT default1-url ftp://h/x}
    config_select $c SCENE_DEFAULT
    type_entry [cw $c scene_default.camera_frame.camera.near.frame.entry] 100
    lappend edits {SCENE_DEFAULTS camera_near 100}
    press_save $c
    if {[file exists [scratch_cfg]]} {
        set want [expected_cfg_text $edits]
        set got [read_binary [scratch_cfg]]
        set ok [expr {$got eq $want}]
        drv_check "the saved file is the unit's file with exactly the edited values changed" $ok "[string length $got] [string length $want]"
        if {!$ok} {
            # name the keys that differ
            set tmp [file join $::env(ARTIST_SAVE_ROOT) config expected.cfg]
            set f [open $tmp wb]; puts -nonewline $f $want; close $f
            drv_log "OBSERVED differing keys: [cfg_diff [cfg_read $tmp] [cfg_read [scratch_cfg]]]"
        }
        foreach e $edits {
            lassign $e es ek ev
            drv_check "saved $es $ek" [expr {[cfg_value [cfg_read [scratch_cfg]] $es $ek] eq $ev}] [cfg_value [cfg_read [scratch_cfg]] $es $ek]
        }
    } else {
        drv_check "Save wrote the scratch VIZ.cfg" 0 [scratch_cfg]
    }
    drv_check "the unit's VIZ.cfg was not touched" [expr {[file mtime $::env(ARTIST_UNIT_CFG)] == $::unit_cfg_mtime}] [file mtime $::env(ARTIST_UNIT_CFG)]
    drv_shot a6b_config_edits
}

section "config: the hardware keys and the device pool" {
    set c $::c
    # ALL_DEVICES: the DirectSound descriptions, then the boards' embedded audio; the i2xD's TSii (VideoOutStar::IsStarInstalled) adds "{Star Embedded Audio} " last, as
    # stock answers on the unit's files (integ/runs/cfgimp2-viz); DEFAULT_DEVICE is the first DirectSound description ("" when there is none)
    set all [engine "MAIN*CONFIGURATION*AUDIO*ALL_DEVICES GET"]
    drv_check "ALL_DEVICES ends with the TSii's {Star Embedded Audio}" [expr {[lindex $all end] eq "Star Embedded Audio"}] $all
    set def [engine "MAIN*CONFIGURATION*AUDIO*DEFAULT_DEVICE GET"]
    drv_check "DEFAULT_DEVICE is the first DirectSound device, or empty with none" [expr {[llength $all] == 1 ? $def eq "" : $def eq [lindex $all 0]}] "<$def> / $all"
    # the cfg's own audio device name still reads back
    drv_check "AUDIO DEVICE GET reads the cfg" [expr {[engine "MAIN*CONFIGURATION*AUDIO*DEVICE GET"] eq [cfg_value $::unit_cfg AUDIO device]}] [engine "MAIN*CONFIGURATION*AUDIO*DEVICE GET"]
    # the Device Manager section: its editor opens, the device pool (DEVICE*n) is hardware
    config_select $c DEVICEMANAGER
    set a [engine "DEVICE*1*PARAMETER*name GET"]
    # device 1 has no plugin (Inactive): DEVICE_PLUGIN::command 00594950 returns at once, as stock answers (integ/runs/cfgimp2-viz: empty)
    drv_check "an Inactive device answers nothing (DEVICE*1*PARAMETER*name GET)" [expr {$a eq ""}] [string range $a 0 160]
    # a key that does not exist
    set a [engine "MAIN*CONFIGURATION*COMMUNICATION*NO_SUCH_KEY GET"]
    drv_check "an unknown key is an error" [expr {[string match "ERROR*" $a]}] [string range $a 0 160]
}

# The VIDEO_OUTPUT section (CFG_EDITOR_VIDEO_OUTPUT.itk) and its "Show Video Output Editor" button: VIDEO_OUTPUT_CONFIG (video_output_config.itk, also Alt-v), the genlock source and
# the H / V phase of the output. Every widget is compared with the engine's answer; the edits are taken back (nothing is saved here).
section "config: the video output editors" {
    set c $::c
    config_select $c VIDEO_OUTPUT
    set toggle [cw $c video_output.line1.active]
    set want [expr {[cfg_value $::unit_cfg VIDEO_OUTPUT Quadro-Fx-4000-SDI-Output-Active] eq "" ? 0 : [cfg_value $::unit_cfg VIDEO_OUTPUT Quadro-Fx-4000-SDI-Output-Active]}]
    drv_check "VIDEO_OUTPUT: the Quadro toggle shows the engine's QUADRO_FX_4000_SDI_ACTIVE" [expr {[button_var $toggle] eq [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*QUADRO_FX_4000_SDI_ACTIVE GET"] && [$toggle cget -text] eq "Off"}] \
        "widget <[button_var $toggle]> [$toggle cget -text] engine <[engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*QUADRO_FX_4000_SDI_ACTIVE GET"]> cfg <$want>"
    click_widget $toggle
    drv_wait 500
    drv_check "the toggle sets it (SET 1) and reads On" [expr {[engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*QUADRO_FX_4000_SDI_ACTIVE GET"] eq "1" && [$toggle cget -text] eq "On"}] \
        "[engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*QUADRO_FX_4000_SDI_ACTIVE GET"] [$toggle cget -text]"
    click_widget $toggle
    drv_wait 500
    drv_check "and back (SET 0, Off)" [expr {[engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*QUADRO_FX_4000_SDI_ACTIVE GET"] eq "0" && [$toggle cget -text] eq "Off"}] \
        "[engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*QUADRO_FX_4000_SDI_ACTIVE GET"] [$toggle cget -text]"
    # VIDEO_OUTPUT_CONFIG: map places it only for a ClipStation, Targa, Matrox or Quadro output (video_output_config.itk map)
    click_widget [cw $c video_output.config]
    drv_wait 1000
    set vo .toplevel.video_output_config
    drv_check "Show Video Output Editor places the Video Output Configuration" [expr {[winfo exists $vo] && [winfo ismapped $vo]}] [winfo exists $vo]
    if {![winfo exists $vo] || ![winfo ismapped $vo]} return
    set g $vo.renderinfo.genlock
    set radios [lmap w [winfo children $g] {if {[winfo class $w] ne "Radiobutton"} continue; $w cget -value}]
    drv_check "the genlock sources of a ClipStation output: Freerun and Blackburst (no Tri-Level, no Digital Inputs)" [expr {$radios eq {FREERUN BLACKBURST}}] $radios
    drv_check "the selected genlock is the engine's GENLOCK" [expr {[button_var $g.freerun] eq [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*GENLOCK GET"]}] "[button_var $g.freerun] [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*GENLOCK GET"]"
    set h $vo.renderinfo.phase.tmp.h
    set v $vo.renderinfo.phase.tmp.v
    drv_check "H-Phase and V-Phase show the engine's values" [expr {abs([$h cget -value] - [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*H_PHASE GET"]) < 1e-4 && abs([$v cget -value] - [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*V_PHASE GET"]) < 1e-4}] \
        "[$h cget -value] [$v cget -value] / [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*H_PHASE GET"] [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*V_PHASE GET"]"
    drv_check "no Apply button (the phase is sent at once: not a Quadro output)" [expr {![winfo exists $vo.renderinfo.phase.apply]}]
    click_widget $g.blackburst
    drv_wait 500
    drv_check "Blackburst sets GENLOCK BLACKBURST" [expr {[engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*GENLOCK GET"] eq "BLACKBURST"}] [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*GENLOCK GET"]
    click_widget $g.freerun
    drv_wait 500
    drv_check "Freerun sets it back" [expr {[engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*GENLOCK GET"] eq "FREERUN"}] [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*GENLOCK GET"]
    type_entry [$v subwidget entry] 0.25
    drv_wait 500
    drv_check "a typed V-Phase reaches the engine (V_PHASE SET)" [expr {abs([engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*V_PHASE GET"] - 0.25) < 1e-4}] [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*V_PHASE GET"]
    type_entry [$h subwidget entry] 0.5
    drv_wait 500
    drv_check "a typed H-Phase reaches the engine (H_PHASE SET)" [expr {abs([engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*H_PHASE GET"] - 0.5) < 1e-4}] [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*H_PHASE GET"]
    type_entry [$v subwidget entry] 0
    type_entry [$h subwidget entry] 0
    drv_wait 500
    drv_check "both are set back to 0" [expr {[engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*V_PHASE GET"] == 0 && [engine "MAIN*CONFIGURATION*VIDEO_OUTPUT*H_PHASE GET"] == 0}]
    click_widget $vo.quit
    drv_wait 500
    drv_check "its Exit button removes it" [expr {![winfo ismapped $vo]}]
}
