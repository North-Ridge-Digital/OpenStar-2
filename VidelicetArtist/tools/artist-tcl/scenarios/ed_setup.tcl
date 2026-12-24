# Scene Setup (main/scene_setup.itk class SCENE_SETUP with the video, audio and clipper editors inside, opened with the scene editor's "Setup" mode): every tab is compared with the
# file's values (artist_scene_dump, path "-", fields scene.*, targa*, sound*, clipper*, camera near/far / aspect / layout, S2V) and with the unit's VIZ.cfg (safe / title area), edited
# through the widgets, and the saved file must differ in exactly the edited fields (the differences accumulate over the tabs). The edits that the dialogs bracket with UNDO REMEMBER (mask
# invert, Virtual Set positions, clipper ...) are taken back by the UI's Undo at the end.
#
# Tabs that this unit does not show are reported (RAMpler: rampler_active = 0 in VIZ.cfg; Panasonic only controls: video input, CGP clips, full scene antialiasing).

proc cfg_value {section key} {
    set f [open $::env(ARTIST_UNIT_CFG) r]
    set data [read $f]
    close $f
    set current ""
    foreach line [split $data "\n"] {
        set line [string trim $line "\r \t"]
        if {[regexp {^SECTION\s+(\S+)} $line -> name]} {set current $name; continue}
        if {[regexp {^([A-Za-z0-9_.-]+)\s*=\s*(.*)$} $line -> k v] && $current eq $section && $k eq $key} {return $v}
    }
    return ""
}
proc setup_obj {} {return [drv_obj SCENE_SETUP]}
proc setup_main {} {return [drv_var [setup_obj] SCENE_SETUP main]}
proc setup_tab {name} {
    press [setup_main].switch.$name
    drv_wait 1500
}
proc setup_var {name} {return [drv_var [setup_obj] SCENE_SETUP $name]}
proc shown {w} {return [expr {[winfo exists $w] && [winfo ismapped $w]}]}
proc num_close {a b {tol 0.002}} {return [expr {abs($a - $b) <= $tol}]}
set ::setup_expected {}
proc add_expected {args} {foreach k $args {if {[lsearch -exact $::setup_expected $k] < 0} {lappend ::setup_expected $k}}}
proc drop_expected {args} {foreach k $args {set i [lsearch -exact $::setup_expected $k]; if {$i >= 0} {set ::setup_expected [lreplace $::setup_expected $i $i]}}}
proc save_check {title {derived {}}} {
    check_saved $title $::setup_expected $derived
}
set ::bg_derived {"-|scene.background_color.ambient" "-|scene.background_color.diffuse" "-|scene.background_color.specular" "-|scene.background_color.emission"}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- Background
proc setup_background {} {
    set s [setup_obj]
    setup_tab back
    set bg [setup_var background_frame]
    drv_check "the Background tab is on screen" [shown $bg] $bg
    set mask [expr {int([want - scene.mask_invert])}]
    set rows {}
    lappend rows [list "Key" [button_var $bg.line1.set] - scene.background_alpha]
    lappend rows [list "Background image optimize" [button_var $bg.line3.optimize.memory] - scene.background_image_optimize]
    check_fields "Background tab" $rows
    # the mask buttons have no dump field of their own: compare them with the bits of scene.mask_invert
    set bad {}
    for {set x 1} {$x <= 8} {incr x} {
        set expect [expr {($mask >> ($x - 1)) & 1}]
        set got [button_var $bg.line4.tmp.x$x]
        if {$got != $expect} {lappend bad "mask $x widget $got file $expect"}
    }
    drv_check "Mask Invert buttons 1..8 show the bits of the file's mask ($mask)" [expr {[llength $bad] == 0}] [join $bad "; "]
    set shadows [expr {int([want - scene.enable_shadows])}]
    set bits [expr {$shadows != 0 ? 6 : 8}]
    set bad {}
    for {set x 1} {$x <= 8} {incr x} {
        set st [$bg.line4.tmp.x$x cget -state]
        if {($x <= $bits) != ($st eq "normal")} {lappend bad "mask $x state $st"}
    }
    drv_check "Mask Invert buttons are enabled up to NUMBER_OF_MASK_BITS ($bits)" [expr {[llength $bad] == 0}] [join $bad "; "]
    set sh_text [$bg.line5.jaul_wuff_miau cget -text]
    drv_check "Shadows toggle shows the file's enable_shadows" [expr {$sh_text eq ($shadows ? "On" : "Off")}] "$sh_text / $shadows"
    set color [setup_var background_color]
    set rgb [$color get_color]
    set want_rgb [want - scene.background_color.color]
    drv_check "Background colour equals the file's" [vec_equal $rgb $want_rgb] "$rgb against $want_rgb"
    drv_check "no background image: empty icon, empty name, Active button disabled" [expr {[[setup_var image_name] cget -text] eq "" && [[setup_var background_image_active] cget -state] eq "disabled"}] "[[setup_var image_name] cget -text] [[setup_var background_image_active] cget -state]"
    set S "SCENE*$::scene_name"
    # ---- edits ----
    press $bg.line4.tmp.x3
    settle
    drv_check "Mask Invert 3 (real click) reached the document" [expr {[engine "$S*MASK_INVERT GET"] eq "1 2 4 5"}] [engine "$S*MASK_INVERT GET"]
    press $bg.line5.jaul_wuff_miau
    settle
    drv_check "the Shadows toggle reached the document (ENABLE_SHADOWS 0)" [expr {[engine "$S*ENABLE_SHADOWS GET"] == 0 && [$bg.line5.jaul_wuff_miau cget -text] eq "Off"}] "[engine "$S*ENABLE_SHADOWS GET"] [$bg.line5.jaul_wuff_miau cget -text]"
    drv_check "with the shadows off all eight mask buttons are enabled (NUMBER_OF_MASK_BITS 8)" [expr {[$bg.line4.tmp.x7 cget -state] eq "normal" && [$bg.line4.tmp.x8 cget -state] eq "normal" && [engine "$S*NUMBER_OF_MASK_BITS GET"] == 8}] "[engine "$S*NUMBER_OF_MASK_BITS GET"] [$bg.line4.tmp.x7 cget -state]"
    press $bg.line4.tmp.x7
    settle
    drv_check "Mask Invert 7 reached the document" [expr {[engine "$S*MASK_INVERT GET"] eq "1 2 4 5 7"}] [engine "$S*MASK_INVERT GET"]
    press $bg.line1.full
    settle
    drv_check "Key: Full Screen reached the document, the background colour's alpha is 1" [expr {[engine "$S*BACKGROUND*ALPHA GET"] eq "FULLSCREEN"}] [engine "$S*BACKGROUND*ALPHA GET"]
    set red [drv_var $color COLOR_EDIT rgb_r_value]
    type_value $red 51
    settle
    drv_check "the colour editor's red reached the background colour (COLOR SET)" [expr {abs([lindex [engine "$S*BACKGROUND*COLOR*COLOR GET"] 0] - 0.2) < 0.002}] [engine "$S*BACKGROUND*COLOR*COLOR GET"]
    # the image: delivered the way the drag and drop layer delivers a pool image (dd_receive_image)
    set image "IMAGE*domestic/interstate_clean_sign"
    deliver_drop [setup_obj] SCENE_SETUP dd_receive_image IMAGE $image
    settle
    drv_check "the dropped image reached the document (BACKGROUND*IMAGE SET)" [expr {[engine "$S*BACKGROUND*IMAGE GET"] eq $image}] [engine "$S*BACKGROUND*IMAGE GET"]
    drv_check "and was switched active (IMAGE*ACTIVE 1, button text Active)" [expr {[engine "$S*BACKGROUND*IMAGE*ACTIVE GET"] == 1 && [[setup_var background_image_active] cget -text] eq "Active"}] "[engine "$S*BACKGROUND*IMAGE*ACTIVE GET"] [[setup_var background_image_active] cget -text]"
    # the name label asks the pool image object (IMAGE*<location>*NAME GET, Imagepool::command 005D2580 -> PICTURE::command 005B9E70). BACKGROUND*IMAGE SET went through
    # TEXTURE::command 00669C60, whose root_get_object_for_location loaded the image into the pool, so on a unit that has the image (the i2xD unit, I:) the name answers and
    # the label shows it whatever AutoLoadObjects says; a unit without the file (the SD unit) answers the original's "unknown Image" and the label stays empty
    set nm [engine "$image*NAME GET"]
    set label [[setup_var image_name] cget -text]
    if {[string match "ERROR*" $nm]} {
        drv_check "the pool has no such image: NAME GET is the original's \"unknown Image\", the name label stays empty" [expr {[string match "*unknown Image*" $nm] && $label eq ""}] "$nm / <$label>"
    } else {
        drv_check "the image's NAME GET answers its name (the drop loaded it into the pool) and the name label shows it" [expr {$nm eq "interstate_clean_sign" && $label eq $nm}] "$nm / <$label>"
    }
    drv_check "the Background Image key button is enabled" [expr {[$bg.line1.bg cget -state] eq "normal"}] [$bg.line1.bg cget -state]
    press $bg.line1.bg
    settle
    drv_check "Key: Background Image reached the document" [expr {[engine "$S*BACKGROUND*ALPHA GET"] eq "BACKGROUND_IMAGE"}] [engine "$S*BACKGROUND*ALPHA GET"]
    drv_shot setup_background
    add_expected "-|scene.mask_invert" "-|scene.enable_shadows" "-|scene.background_alpha" "-|scene.background_color.color" "-|scene.background_image" "-|scene.background_image_active"
    save_check "Setup Background" $::bg_derived
    # the trash can: the image is reset, with the background image key selected the key falls back to Full Screen (BACKGROUND*IMAGE RESET)
    deliver_drop [setup_obj] SCENE_SETUP dd_delete_object IMAGE $image
    settle
    drv_check "the trash can reset the image (BACKGROUND*IMAGE RESET)" [expr {[string trim [engine "$S*BACKGROUND*IMAGE GET"]] eq ""}] [engine "$S*BACKGROUND*IMAGE GET"]
    drv_check "and the key fell back to Full Screen" [expr {[engine "$S*BACKGROUND*ALPHA GET"] eq "FULLSCREEN"}] [engine "$S*BACKGROUND*ALPHA GET"]
    drop_expected "-|scene.background_image"
    # the reset image is no longer active (the original's dd_delete_object only sends RESET; the document answers IMAGE*ACTIVE 0 afterwards)
    set act [engine "$S*BACKGROUND*IMAGE*ACTIVE GET"]
    drv_check "after the reset the background image is not active (as in the file)" [expr {$act == [want - scene.background_image_active]}] $act
    if {$act != [want - scene.background_image_active]} {add_expected "-|scene.background_image_active"} else {drop_expected "-|scene.background_image_active"}
    add_expected "-|scene.background_color.alpha"
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- Rendering
proc setup_rendering {} {
    set s [setup_obj]
    setup_tab rendering
    set rf [setup_var rendering_frame]
    set disp [$rf.scroll subwidget window]
    drv_check "the Rendering tab is on screen" [shown $rf] $rf
    set S "SCENE*$::scene_name"
    set zs [expr {int([want - scene.zsort])}]
    set zmode [dict get {0 OFF 65536 ON 131072 ORDER 196608 GROUP_ORDER} [expr {$zs & 0xFFFF0000}]]
    set rows [list \
        [list "Frame rate" [button_var $disp.rate.max] - scene.frame_rate] \
        [list "Culling" [expr {[$disp.culling.toggle cget -text] eq "Active" ? 1 : 0}] - scene.culling] \
        [list "Depth buffer" [button_var $disp.culling.toggle1] - scene.depth_buffer] \
        [list "Half height" [dict get {OFF 0 ON 1 AUTO 2} [button_var $disp.half_height.on]] - scene.half_height] \
        [list "FSAA" [dict get {NONE 0 EDGE 1 4_SAMPLES 2 8_SAMPLES 3} [button_var $disp.fsaa.none]] - scene.fsaa] \
        [list "Depth of field" [dict get {NONE 0 SAMPLE_1 1 SAMPLE_4 2 SAMPLE_8 3} [button_var $disp.defocus.none]] - scene.defocus] \
        [list "Flicker filter" [button_var $disp.flicker_filter.l0] - scene.flicker] \
        [list "Animation style" [button_var $disp.animation_style.old] - scene.animation_style] \
        [list "Ringing filter" [button_var $disp.ringing_filter.r_filter] - scene.ringing]]
    check_fields "Rendering tab" $rows
    drv_check "Zsort shows the file's mode ($zmode)" [expr {[button_var $disp.zsort_style.l0] eq $zmode}] "[button_var $disp.zsort_style.l0] / $zmode"
    set sa [[setup_var safe_area_value] get]; set ta [[setup_var title_area_value] get]
    drv_check "Safe / Title area equal the unit's VIZ.cfg ([cfg_value SAFE_AREA safe_area] / [cfg_value TITLE_AREA title_area])" [expr {[same $sa [cfg_value SAFE_AREA safe_area]] && [same $ta [cfg_value TITLE_AREA title_area]]}] "$sa $ta"
    set ak [button_var [setup_var auto_key_toggle]]
    drv_check "Auto Key plane equals the file's" [expr {$ak == [want - scene.use_auto_key]}] $ak
    set akp [want - scene.auto_key_pos]
    drv_check "Auto Key position equals the file's" [vec_equal "[[setup_var auto_key_pos_x] get] [[setup_var auto_key_pos_y] get] [[setup_var auto_key_pos_z] get]" $akp] "[[setup_var auto_key_pos_x] get] ..."
    # which of the groups are on screen on this unit
    foreach {name w} [list "Half Height" $disp.half_height "Full Scene Antialiasing" $disp.fsaa "Depth of Field" $disp.defocus "Flickerfilter" $disp.flicker_filter "Zsort" $disp.zsort_style "Animation Style" $disp.animation_style "Ringing Filter" $disp.ringing_filter] {
        drv_log "Rendering tab: $name on screen: [shown $w]"
    }
    # ---- edits (real clicks) ----
    press $disp.culling.toggle
    settle
    drv_check "Culling toggle reached the document" [expr {[engine "$S*CULLING GET"] == 0 && [$disp.culling.toggle cget -text] eq "Inactive"}] "[engine "$S*CULLING GET"] [$disp.culling.toggle cget -text]"
    press $disp.culling.toggle1
    settle
    drv_check "Depth buffer toggle reached the document" [expr {[engine "$S*DEPTH_BUFFER GET"] == 0}] [engine "$S*DEPTH_BUFFER GET"]
    if {[shown $disp.half_height.on]} {
        press $disp.half_height.on
        settle
        drv_check "Half Height Active reached the document (OUTPUT_HALF_HEIGHT ON)" [expr {[engine "$S*OUTPUT_HALF_HEIGHT GET"] eq "ON"}] [engine "$S*OUTPUT_HALF_HEIGHT GET"]
        add_expected "-|scene.half_height"
    }
    if {[shown $disp.fsaa.sample8]} {
        press $disp.fsaa.sample8
        settle
        drv_check "FSAA 8 Samples reached the document" [expr {[engine "$S*FSAA_MODE GET"] eq "8_SAMPLES"}] [engine "$S*FSAA_MODE GET"]
        add_expected "-|scene.fsaa"
    }
    press $disp.defocus.sample4
    settle
    drv_check "Depth of Field 4 Samples reached the document (DEFOCUS_MODE SAMPLE_4)" [expr {[engine "$S*DEFOCUS_MODE GET"] eq "SAMPLE_4"}] [engine "$S*DEFOCUS_MODE GET"]
    press $disp.flicker_filter.l1
    settle
    drv_check "Flickerfilter Level 1 reached the document" [expr {[engine "$S*FLICKER_FILTER GET"] == 1}] [engine "$S*FLICKER_FILTER GET"]
    press $disp.zsort_style.l2
    settle
    drv_check "Zsort Use Order reached the document (ZSORT*TRANSP ORDER)" [expr {[engine "$S*ZSORT*TRANSP GET"] eq "ORDER"}] [engine "$S*ZSORT*TRANSP GET"]
    press $disp.animation_style.new
    settle
    drv_check "Animation Style New reached the document" [expr {[engine "$S*ANIMATION_STYLE GET"] eq "NEW"}] [engine "$S*ANIMATION_STYLE GET"]
    press $disp.ringing_filter.r_filter
    settle
    drv_check "Ringing Filter toggle reached the document" [expr {[engine "$S*RINGING_FILTER GET"] == 0 && [$disp.ringing_filter.r_filter cget -text] eq "Inactive"}] "[engine "$S*RINGING_FILTER GET"] [$disp.ringing_filter.r_filter cget -text]"
    # auto key: toggle and position
    press [setup_var auto_key_toggle]
    settle
    drv_check "Auto Key Active reached the document (USE_AUTO_KEY)" [expr {[engine "$S*USE_AUTO_KEY GET"] == 1}] [engine "$S*USE_AUTO_KEY GET"]
    type_value [setup_var auto_key_pos_x] 12.5
    type_value [setup_var auto_key_pos_y] -3
    type_value [setup_var auto_key_pos_z] 7
    settle
    drv_check "Auto Key position reached the document (AUTO_KEY_POS)" [vec_equal [engine "$S*AUTO_KEY_POS GET"] {12.5 -3 7}] [engine "$S*AUTO_KEY_POS GET"]
    # screen area: configuration values (the dialog also sends MAIN*CONFIGURATION SAVE 500 ms later: refused, the unit's VIZ.cfg is read only)
    type_value [setup_var safe_area_value] 85
    type_value [setup_var title_area_value] 70
    drv_wait 1500
    drv_check "Safe / Title area reached the configuration (MAIN*CONFIGURATION*SAFE_AREA SET)" [expr {[same [engine "MAIN*CONFIGURATION*SAFE_AREA GET"] 85] && [same [engine "MAIN*CONFIGURATION*TITLE_AREA GET"] 70]}] "[engine "MAIN*CONFIGURATION*SAFE_AREA GET"] [engine "MAIN*CONFIGURATION*TITLE_AREA GET"]"
    drv_shot setup_rendering
    add_expected "-|scene.culling" "-|scene.depth_buffer" "-|scene.defocus" "-|scene.flicker" "-|scene.zsort" "-|scene.animation_style" "-|scene.ringing" "-|scene.use_auto_key" "-|scene.auto_key_pos"
    save_check "Setup Rendering" $::bg_derived
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- Camera
# The switch row (scene_setup.itk: radiobuttons -width 12, EV_14 = Arial 16 px on Windows -> 114 px each) is packed -side left in a frame that scene_edit.itk
# places -width (OUTPUT_GLX_WIDTH + OUTPUT_BUTTON_WIDTH 31). With an engine that licenses Audio and Virtual Set the row holds 8 buttons, 912 px; at an SD editor
# size (720 -> 751 px, 741 px inside the border and -padx 3) the packer gives Virtual Set the last 57 px and unmaps Camera (pack(n): the cavity is used up),
# so on that configuration the original's Camera tab cannot be clicked. The step checks that layout and then selects the tab with the button's own command
# (radiobutton invoke), which is what a click would run, so the Camera checks still cover the engine side.
proc setup_switch_reachable {name} {
    set row [setup_main].switch
    set b $row.$name
    if {[shown $b]} {return 1}
    set need 0
    foreach w [pack slaves $row] {incr need [winfo reqwidth $w]}
    set have [winfo width $row]
    drv_check "the $name switch is unmapped because the row ($need px) is wider than its frame ($have px)" [expr {$need > $have}] "[pack slaves $row]"
    $b invoke
    drv_wait 1500
    return 0
}
# A control the packer may have unmapped at the SD editor size (the user aspect sits right of the aspect radio buttons): Tk ignores `focus` on an unmapped window, so
# typing would go to the previous focus (round 4: the far plane's entry). When it is unmapped the step checks that its row is wider than the frame, then runs what
# <Return> runs in the control (tixControl:Invoke), so the engine side is still checked.
proc setup_control_reachable {control value} {
    set entry [$control subwidget entry]
    if {[winfo ismapped $entry]} {type_value $control $value; return 1}
    set row [winfo parent $control]
    set need 0
    foreach w [pack slaves $row] {incr need [winfo reqwidth $w]}
    set have [winfo width $row]
    drv_check "$control is unmapped because its row ($need px) is wider than its frame ($have px)" [expr {$need > $have || ![winfo ismapped $row]}] "[pack slaves $row] mapped [winfo ismapped $row]"
    $entry delete 0 end
    $entry insert 0 $value
    tixControl:Invoke $control 1
    drv_idle
    return 0
}
proc setup_camera {} {
    set s [setup_obj]
    if {[shown [setup_main].switch.camera]} {setup_tab camera} else {setup_switch_reachable camera}
    set cf [setup_var camera_frame]
    drv_check "the Camera tab is on screen" [shown $cf] $cf
    set S "SCENE*$::scene_name"
    set nf [want - scene.camera_near_far]
    set near [setup_var camera_near]; set far [setup_var camera_far]
    drv_check "Camera clipping planes equal the file's" [expr {[same [$near get] [lindex $nf 0]] && [same [$far get] [lindex $nf 1]]}] "[$near get] [$far get] against $nf"
    set ua [setup_var user_aspect]
    set aspect_radio $cf.camera_sub_frame.aspect.config
    drv_check "Camera Aspect equals the file's" [expr {[button_var $aspect_radio] eq [want - scene.camera_aspect]}] "[button_var $aspect_radio] / [want - scene.camera_aspect]"
    drv_check "User aspect equals the file's" [same [$ua get] [want - scene.user_aspect]] "[$ua get] / [want - scene.user_aspect]"
    set layout [want - scene.layout]
    set lt [setup_var use_toggle]
    drv_check "Layout toggle equals the file's layout type" [expr {[button_var $lt] == [lindex $layout 0] && [$lt cget -text] eq ([lindex $layout 0] ? "Active" : "Inactive")}] "[button_var $lt] [$lt cget -text] / $layout"
    # ---- edits ----
    type_value $near 2.5
    type_value $far 25000
    settle
    drv_check "near / far reached the document" [expr {abs([engine "$S*CAMERA_NEAR GET"] - 2.5) < 0.001 && abs([engine "$S*CAMERA_FAR GET"] - 25000) < 0.01}] "[engine "$S*CAMERA_NEAR GET"] [engine "$S*CAMERA_FAR GET"]"
    press $cf.camera_sub_frame.aspect.aspect_4x3
    settle
    drv_check "Camera Aspect 4:3 reached the document" [expr {[engine "$S*CAMERA_ASPECT GET"] eq "ASPECT_4X3"}] [engine "$S*CAMERA_ASPECT GET"]
    drv_check "the user aspect control is disabled unless User is chosen" [expr {[[$ua subwidget entry] cget -state] eq "disabled"}] [[$ua subwidget entry] cget -state]
    press $cf.camera_sub_frame.aspect.aspect_user
    settle
    drv_check "Camera Aspect User reached the document and enabled the control" [expr {[engine "$S*CAMERA_ASPECT GET"] eq "ASPECT_USER" && [[$ua subwidget entry] cget -state] ne "disabled"}] "[engine "$S*CAMERA_ASPECT GET"] [[$ua subwidget entry] cget -state]"
    setup_control_reachable $ua 1.5
    settle
    drv_check "the user aspect reached the document" [expr {abs([engine "$S*USER_ASPECT GET"] - 1.5) < 0.0001}] [engine "$S*USER_ASPECT GET"]
    # the Layout frame is packed only when a screen layout is configured (`if { $screen_layout_used == 0 } { pack forget $layout_frame }`; this unit's SECTION SCREEN_LAYOUT names none)
    drv_check "the Layout frame is hidden because VIZ.cfg configures no screen layout" [expr {![shown $lt]}] [shown $lt]
    if {[shown $lt]} {
        press $lt
        settle
        drv_check "the Layout toggle reached the document (LAYOUT*TYPE USE_LAYOUT)" [expr {[engine "$S*LAYOUT*TYPE GET"] eq "USE_LAYOUT" && [$lt cget -text] eq "Active"}] "[engine "$S*LAYOUT*TYPE GET"] [$lt cget -text]"
        add_expected "-|scene.layout"
    }
    drv_log "Camera tab: the layout list is on screen: [shown [setup_var layout_list]] (shown only when MAIN*CONFIGURATION*SCREEN_LAYOUT*n names a layout)"
    drv_shot setup_camera
    add_expected "-|scene.camera_near_far" "-|scene.camera_aspect" "-|scene.user_aspect"
    save_check "Setup Camera" $::bg_derived
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- Virtual Set
proc setup_s2v {} {
    set s [setup_obj]
    drv_check "the Virtual Set tab button is on screen (the engine answers @KEY GET NR2 as licensed)" [shown [setup_main].switch.s2v] ""
    setup_tab s2v
    set vf [setup_var virtual_frame]
    set S "SCENE*$::scene_name"
    set nl [setup_var names_list]
    set bad {}
    for {set i 0} {$i < 10} {incr i} {
        set name [lindex [want - scene.s2v$i] 0]
        set got [$nl item cget $i 1 -text]
        if {$got ne $name} {lappend bad "row $i widget <$got> file <$name>"}
    }
    drv_check "the ten Studio to Virtual names equal the file's" [expr {[llength $bad] == 0}] [join $bad "; "]
    set f0 [want - scene.s2v0]
    drv_check "the selected row's position and rotation equal the file's" [vec_equal "[[setup_var pos_x] get] [[setup_var pos_y] get] [[setup_var pos_z] get] [[setup_var rot_y] get]" [lrange $f0 1 4]] "[[setup_var pos_x] get] ... / $f0"
    drv_check "the name entry shows the selected name" [expr {[[setup_var s2v_name] get] eq [lindex $f0 0]}] [[setup_var s2v_name] get]
    # ---- edits: select row 3, position / rotation / name ----
    click_row $nl 2
    drv_check "clicking the row selects entry 2 (S2V*INDEX SET 2)" [expr {[engine "$S*S2V*INDEX GET"] == 2}] [engine "$S*S2V*INDEX GET"]
    type_value [setup_var pos_x] 100
    type_value [setup_var pos_y] 50.5
    type_value [setup_var rot_y] 15
    settle
    set a [engine "$S*S2V*2 GET"]
    drv_check "position / rotation typed into the controls reached the document (S2V*2 SET)" [vec_equal [lrange $a 1 4] {100 50.5 0 15}] $a
    set entry [setup_var s2v_name]
    focus -force $entry
    $entry delete 0 end
    $entry insert 0 studioA
    event generate $entry <Return>
    settle
    set a [engine "$S*S2V*2 GET"]
    drv_check "the new name reached the document and the list" [expr {[lindex $a 0] eq "studioA" && [$nl item cget 2 1 -text] eq "studioA"}] "$a / [$nl item cget 2 1 -text]"
    # CSC and HUD (run time editor state, not saved) and the virtual blue screen commands (refused: MAIN*GLOBAL*VBS_*)
    set csc [drv_var $s SCENE_SETUP csc_toggle]
    foreach w [list $vf $vf.s2v_frame $vf.vbs_frame $vf.csc_frame [winfo parent $vf] [winfo parent [winfo parent $vf]]] {
        drv_log "geometry $w: viewable [winfo viewable $w] root [winfo rootx $w] [winfo rooty $w] size [winfo width $w] x [winfo height $w] reqsize [winfo reqwidth $w] x [winfo reqheight $w]"
    }
    drv_log "CSC toggle geometry: viewable [winfo viewable $csc] root [winfo rootx $csc] [winfo rooty $csc] size [winfo width $csc] x [winfo height $csc], toplevel [winfo toplevel $csc] height [winfo height [winfo toplevel $csc]], screen [winfo screenwidth .] x [winfo screenheight .]"
    press $csc
    drv_check "the CSC toggle shows the calibration marker (CSC SHOW)" [expr {[engine "EDITOR*1*CSC GET"] == 1 && [$csc cget -text] eq "On"}] "[engine "EDITOR*1*CSC GET"] [$csc cget -text]"
    press $csc
    drv_check "and hides it again" [expr {[engine "EDITOR*1*CSC GET"] == 0}] [engine "EDITOR*1*CSC GET"]
    set hud [drv_var $s SCENE_SETUP hud_toggle]
    press $hud
    drv_check "the HUD toggle sets the head up display (HUD SET CAMERA)" [expr {[engine "EDITOR*1*HUD GET"] ne "" && [$hud cget -text] eq "On"}] "[engine "EDITOR*1*HUD GET"] [$hud cget -text]"
    press $hud
    drv_check "and clears it" [expr {[string trim [engine "EDITOR*1*HUD GET"]] eq ""}] [engine "EDITOR*1*HUD GET"]
    press $vf.vbs_frame.draw.cyc
    set vbs [engine "MAIN*GLOBAL*VBS_DRAW_MODE GET"]
    # Global::command 005C9680: GET answers draw_cyctype + 1 (Global::Global 006978D0 sets 1); the SET the cycle button sends reads the second argument of a one
    # argument record, which ends the original process, so the engine answers it with an explicit stop and the mode stays the default
    drv_check "the virtual blue screen draw mode is the original's default (VBS_DRAW_MODE GET 2; the cycle's SET is an explicit stop)" [expr {$vbs eq "2"}] $vbs
    drv_shot setup_s2v
    add_expected "-|scene.s2v2" "-|scene.s2v_index"
    save_check "Setup Virtual Set" $::bg_derived
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- Video
proc setup_video {} {
    set s [setup_obj]
    setup_tab video
    set ve [setup_var video_editor]
    set list [drv_var $ve SCENE_SETUP_VIDEO_EDITOR targa_channel_list]
    set S "SCENE*$::scene_name"
    drv_check "the Video tab (channels) is on screen" [shown $list] $list
    set tnames {INACTIVE Inactive TARGA3200 DVE LIVE_VIDEO Texture}
    set bad {}
    for {set n 1} {$n <= 4} {incr n} {
        set t [want - targa$n.target]
        set got [$list item cget $n 1 -text]
        if {$got ne [dict get $tnames $t]} {lappend bad "channel $n widget <$got> file <$t>"}
    }
    drv_check "the four channel rows show the file's targets" [expr {[llength $bad] == 0}] [join $bad "; "]
    set fgt [expr {[want - targa.foreground_target] == 0 ? "Inactive" : "Active"}]
    set bgt [expr {[want - targa.background_target] == 0 ? "Inactive" : "Active"}]
    drv_check "the FG / BG graphics rows show the file's targets" [expr {[$list item cget 5 1 -text] eq $fgt && [$list item cget 0 1 -text] eq $bgt}] "[$list item cget 5 1 -text] [$list item cget 0 1 -text] / $fgt $bgt"
    proc vget {ve var} {return [[drv_var $ve SCENE_SETUP_VIDEO_EDITOR $var] get]}
    # channel 1 (selected): every control
    set p [want - targa1.position]; set sz [want - targa1.size]; set cr [want - targa1.crop]
    set bad {}
    foreach {label var expect} [list "pos x" pos_x [lindex $p 0] "pos y" pos_y [lindex $p 1] "size x" size_x [lindex $sz 0] "size y" size_y [lindex $sz 1] \
        "crop left" crop_left [lindex $cr 0] "crop right" crop_right [lindex $cr 1] "crop top" crop_top [lindex $cr 2] "crop bottom" crop_bottom [lindex $cr 3] \
        "volume" audio_volume [want - targa1.audio_volume] "alpha" alpha [want - targa1.alpha] "priority" priority [want - targa1.priority]] {
        if {![same [vget $ve $var] $expect]} {lappend bad "$label widget <[vget $ve $var]> file <$expect>"}
    }
    drv_check "Channel 1: position, size, crop, volume, alpha and priority equal the file's" [expr {[llength $bad] == 0}] [join $bad "; "]
    drv_check "Channel 1: target and format equal the file's" [expr {[button_var [drv_var $ve SCENE_SETUP_VIDEO_EDITOR target_frame].targa3200] eq [want - targa1.target] && [button_var [drv_var $ve SCENE_SETUP_VIDEO_EDITOR format_frame].rgb] eq [want - targa1.format]}] ""
    drv_log "Video tab: clip frame of channel 1 on screen: [shown [drv_var $ve SCENE_SETUP_VIDEO_EDITOR clip_frame]], CGP clips selector on screen: [shown [drv_var $ve SCENE_SETUP_VIDEO_EDITOR main].selector.cgp_clip]"
    # ---- edits of channel 1 ----
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR pos_x] 10
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR pos_y] -20
    settle
    drv_check "position reached the document (POS_X / POS_Y)" [vec_equal "[engine "$S*TARGA3200*CHANNEL*1*POS_X GET"] [engine "$S*TARGA3200*CHANNEL*1*POS_Y GET"]" {10 -20}] "[engine "$S*TARGA3200*CHANNEL*1*POS_X GET"] [engine "$S*TARGA3200*CHANNEL*1*POS_Y GET"]"
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR size_x] 50
    settle
    drv_check "size X reached the document and the locked Y followed" [vec_equal "[engine "$S*TARGA3200*CHANNEL*1*SIZE_X GET"] [engine "$S*TARGA3200*CHANNEL*1*SIZE_Y GET"]" {50 50}] "[engine "$S*TARGA3200*CHANNEL*1*SIZE_X GET"] [engine "$S*TARGA3200*CHANNEL*1*SIZE_Y GET"]"
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR crop_left] 5
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR crop_right] 6
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR crop_top] 7
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR crop_bottom] 8
    settle
    set c [list [engine "$S*TARGA3200*CHANNEL*1*CROP_LEFT GET"] [engine "$S*TARGA3200*CHANNEL*1*CROP_RIGHT GET"] [engine "$S*TARGA3200*CHANNEL*1*CROP_TOP GET"] [engine "$S*TARGA3200*CHANNEL*1*CROP_BOTTOM GET"]]
    drv_check "crop reached the document" [vec_equal $c {5 6 7 8}] $c
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR audio_volume] 80
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR alpha] 60
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR priority] 15
    settle
    drv_check "volume / alpha / priority reached the document" [expr {abs([engine "$S*TARGA3200*CHANNEL*1*AUDIO_VOLUME GET"] - 80) < 0.01 && abs([engine "$S*TARGA3200*CHANNEL*1*ALPHA GET"] - 60) < 0.01 && [engine "$S*TARGA3200*CHANNEL*1*PRIORITY GET"] == 15}] "[engine "$S*TARGA3200*CHANNEL*1*AUDIO_VOLUME GET"] [engine "$S*TARGA3200*CHANNEL*1*ALPHA GET"] [engine "$S*TARGA3200*CHANNEL*1*PRIORITY GET"]"
    set tf [drv_var $ve SCENE_SETUP_VIDEO_EDITOR target_frame]
    press $tf.live_video
    settle
    drv_check "Target Texture reached the document (TARGET SET LIVE_VIDEO) and the list row follows" [expr {[engine "$S*TARGA3200*CHANNEL*1*TARGET GET"] eq "LIVE_VIDEO" && [$list item cget 1 1 -text] eq "Texture"}] "[engine "$S*TARGA3200*CHANNEL*1*TARGET GET"] [$list item cget 1 1 -text]"
    # channel 2 (inactive): switch it on as DVE
    click_row $list 2
    press $tf.targa3200
    settle
    drv_check "Channel 2 target DVE reached the document" [expr {[engine "$S*TARGA3200*CHANNEL*2*TARGET GET"] eq "TARGA3200" && [$list item cget 2 1 -text] eq "DVE"}] "[engine "$S*TARGA3200*CHANNEL*2*TARGET GET"] [$list item cget 2 1 -text]"
    # foreground graphics priority (row 5) and background graphics target (row 0)
    click_row $list 5
    type_value [drv_var $ve SCENE_SETUP_VIDEO_EDITOR graphics_priority] 50
    settle
    drv_check "foreground graphics priority reached the document" [expr {[engine "$S*TARGA3200*FOREGROUND_GRAPHICS_PRIORITY GET"] == 50}] [engine "$S*TARGA3200*FOREGROUND_GRAPHICS_PRIORITY GET"]
    click_row $list 0
    press [drv_var $ve SCENE_SETUP_VIDEO_EDITOR targa_graphics_target_frame].inactive
    settle
    drv_check "background graphics target Inactive reached the document" [expr {[engine "$S*TARGA3200*BACKGROUND_GRAPHICS_TARGET GET"] eq "INACTIVE" && [$list item cget 0 1 -text] eq "Inactive"}] "[engine "$S*TARGA3200*BACKGROUND_GRAPHICS_TARGET GET"] [$list item cget 0 1 -text]"
    # channel 3 (a codec channel: the only ones with a clip, has_clip): switch it on, autorun, a clip name (refused: needs the video device), Show DVE Channels (run time)
    click_row $list 3
    press $tf.targa3200
    settle
    drv_check "Channel 3 target DVE reached the document" [expr {[engine "$S*TARGA3200*CHANNEL*3*TARGET GET"] eq "TARGA3200"}] [engine "$S*TARGA3200*CHANNEL*3*TARGET GET"]
    set cf [drv_var $ve SCENE_SETUP_VIDEO_EDITOR clip_frame]
    drv_check "the clip controls of channel 3 are on screen (DATA GET has_clip)" [shown $cf] [shown $cf]
    if {[shown $cf]} {
        press [drv_var $ve SCENE_SETUP_VIDEO_EDITOR clip_auto]
        settle
        drv_check "Clip Autorun reached the document (CLIP_AUTORUN SET 1)" [expr {[engine "$S*TARGA3200*CHANNEL*3*CLIP_AUTORUN GET"] == 1}] [engine "$S*TARGA3200*CHANNEL*3*CLIP_AUTORUN GET"]
        add_expected "-|targa3.autorun"
        set cn [drv_var $ve SCENE_SETUP_VIDEO_EDITOR clip_name]
        focus -force $cn
        $cn delete 0 end
        $cn insert 0 "x.avi"
        event generate $cn <Return>
        settle
        drv_check "a clip name is refused explicitly (CLIP_NAME SET needs VerifyRelativePath / GetClipLength): the document keeps no clip" [expr {[string trim [engine "$S*TARGA3200*CHANNEL*3*CLIP_NAME GET"]] eq ""}] "<[engine "$S*TARGA3200*CHANNEL*3*CLIP_NAME GET"]>"
    }
    set sdc "[drv_var $ve SCENE_SETUP_VIDEO_EDITOR video_targa3200].left_side.global.show_channels.active"
    set was [engine "$S*TARGA3200*GLOBAL*SHOW_TARGA_CHANNELS GET"]
    press $sdc
    drv_check "Show DVE Channels toggles SHOW_TARGA_CHANNELS (run time)" [expr {[engine "$S*TARGA3200*GLOBAL*SHOW_TARGA_CHANNELS GET"] != $was}] "$was -> [engine "$S*TARGA3200*GLOBAL*SHOW_TARGA_CHANNELS GET"]"
    add_expected "-|targa3.target"
    drv_shot setup_video
    add_expected "-|targa1.position" "-|targa1.size" "-|targa1.crop" "-|targa1.audio_volume" "-|targa1.alpha" "-|targa1.priority" "-|targa1.target" "-|targa2.target" "-|targa.foreground_priority" "-|targa.background_target"
    save_check "Setup Video" $::bg_derived
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- Audio
proc setup_audio {} {
    set s [setup_obj]
    drv_check "the Audio tab button is on screen (the unit's VIZ.cfg has SECTION AUDIO active = 1)" [shown [setup_main].switch.audio] ""
    setup_tab audio
    set ae [setup_var audio_editor]
    set list [drv_var $ae SCENE_SETUP_AUDIO_EDITOR audio_channel_list]
    set S "SCENE*$::scene_name"
    set bad {}
    for {set n 1} {$n <= 16} {incr n} {
        set act [want - sound$n.active]
        set d3 [lindex [want - sound$n.d3] 0]
        if {[$list item cget $n 1 -text] ne ($act ? "active" : "inactive") || [$list item cget $n 2 -text] ne ($d3 ? "active" : "inactive")} {
            lappend bad "track $n widget <[$list item cget $n 1 -text]/[$list item cget $n 2 -text]> file <$act/$d3>"
        }
    }
    drv_check "the 16 track rows show the file's State and 3d Audio" [expr {[llength $bad] == 0}] [join $bad "; "]
    proc aget {ae var} {return [[drv_var $ae SCENE_SETUP_AUDIO_EDITOR $var] get]}
    drv_check "Track 1: volume and balance equal the file's" [expr {[same [aget $ae audio_volume] [want - sound1.volume]] && [same [aget $ae audio_balance] [want - sound1.balance]]}] "[aget $ae audio_volume] [aget $ae audio_balance]"
    set dd [want - sound1.doppler]; set d3 [want - sound1.d3]
    drv_check "Track 1: attenuation, gain, doppler equal the file's" [expr {[same [aget $ae d3_audio_attenuation] [lindex $d3 2]] && [same [aget $ae d3_audio_gain] [lindex $d3 1]] && [same [aget $ae doppler_effect] [lindex $dd 1]]}] "[aget $ae d3_audio_attenuation] [aget $ae d3_audio_gain] [aget $ae doppler_effect] / $d3 $dd"
    # ---- edits of track 1 ----
    type_value [drv_var $ae SCENE_SETUP_AUDIO_EDITOR audio_volume] 70
    type_value [drv_var $ae SCENE_SETUP_AUDIO_EDITOR audio_balance] -30
    settle
    drv_check "volume / balance reached the document" [expr {abs([engine "$S*AUDIO*CHANNEL*1*AUDIO_VOLUME GET"] - 70) < 0.01 && abs([engine "$S*AUDIO*CHANNEL*1*AUDIO_BALANCE GET"] + 30) < 0.01}] "[engine "$S*AUDIO*CHANNEL*1*AUDIO_VOLUME GET"] [engine "$S*AUDIO*CHANNEL*1*AUDIO_BALANCE GET"]"
    set loc [container_location $::scene_name "1"]
    drag_container_to "1" [winfo parent [winfo parent [drv_var $ae SCENE_SETUP_AUDIO_EDITOR d3_track_toggle]]]
    settle
    drv_check "the dropped container reached the document (3D_SOUND*OBJECT SET)" [string match "*$loc*" [engine "$S*AUDIO*CHANNEL*1*3D_SOUND*OBJECT GET"]] [engine "$S*AUDIO*CHANNEL*1*3D_SOUND*OBJECT GET"]
    set tt [drv_var $ae SCENE_SETUP_AUDIO_EDITOR d3_track_toggle]
    drv_log "Audio tab: 3D tracking active after the drop: [engine "$S*AUDIO*CHANNEL*1*3D_SOUND*ACTIVE GET"]"
    if {[engine "$S*AUDIO*CHANNEL*1*3D_SOUND*ACTIVE GET"] != 1} {press $tt; settle}
    drv_check "the 3D tracking is active (toggle)" [expr {[engine "$S*AUDIO*CHANNEL*1*3D_SOUND*ACTIVE GET"] == 1}] [engine "$S*AUDIO*CHANNEL*1*3D_SOUND*ACTIVE GET"]
    type_value [drv_var $ae SCENE_SETUP_AUDIO_EDITOR d3_audio_attenuation] 400
    type_value [drv_var $ae SCENE_SETUP_AUDIO_EDITOR d3_audio_gain] 40
    settle
    drv_check "attenuation / gain reached the document" [expr {abs([engine "$S*AUDIO*CHANNEL*1*3D_ATTENUATION GET"] - 400) < 0.01 && abs([engine "$S*AUDIO*CHANNEL*1*3D_GAIN GET"] - 40) < 0.01}] "[engine "$S*AUDIO*CHANNEL*1*3D_ATTENUATION GET"] [engine "$S*AUDIO*CHANNEL*1*3D_GAIN GET"]"
    press [drv_var $ae SCENE_SETUP_AUDIO_EDITOR doppler_active]
    settle
    drv_check "the Doppler toggle reached the document" [expr {[engine "$S*AUDIO*CHANNEL*1*DOPPLER*ACTIVE GET"] == 1}] [engine "$S*AUDIO*CHANNEL*1*DOPPLER*ACTIVE GET"]
    type_value [drv_var $ae SCENE_SETUP_AUDIO_EDITOR doppler_effect] 55
    settle
    drv_check "the Doppler effect reached the document" [expr {abs([engine "$S*AUDIO*CHANNEL*1*DOPPLER*EFFECT GET"] - 55) < 0.01}] [engine "$S*AUDIO*CHANNEL*1*DOPPLER*EFFECT GET"]
    # track 2: switch it on
    click_row $list 2
    set at [drv_var $ae SCENE_SETUP_AUDIO_EDITOR active_toggle]
    set was [engine "$S*AUDIO*CHANNEL*2*ACTIVE GET"]
    press $at
    settle
    drv_check "the Active toggle of track 2 flipped the document" [expr {[engine "$S*AUDIO*CHANNEL*2*ACTIVE GET"] != $was}] "$was -> [engine "$S*AUDIO*CHANNEL*2*ACTIVE GET"]"
    drv_shot setup_audio
    add_expected "-|sound1.volume" "-|sound1.balance" "-|sound1.d3" "-|sound1.d3_object" "-|sound1.doppler" "-|sound2.active"
    save_check "Setup Audio" $::bg_derived
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- Clipper
proc setup_clipper {} {
    set s [setup_obj]
    setup_tab clipper
    set ce [setup_var clipper_editor]
    set list [drv_var $ce CLIPPER_EDITOR clipper_list]
    set S "SCENE*$::scene_name"
    drv_check "the Clipper tab is on screen" [shown $list] $list
    set bad {}
    for {set n 1} {$n <= 6} {incr n} {
        set act [want - clipper$n.active]
        set tog [$list item cget $n 1 -window]
        if {[$tog cget -text] ne ($act ? "on" : "off")} {lappend bad "clipper $n widget <[$tog cget -text]> file <$act>"}
    }
    drv_check "the six State toggles equal the file's" [expr {[llength $bad] == 0}] [join $bad "; "]
    proc cget_of {ce var} {return [[drv_var $ce CLIPPER_EDITOR $var] get]}
    set p [want - clipper1.position]; set r [want - clipper1.rotation]
    drv_check "Clipper 1 position / rotation equal the file's" [vec_equal "[cget_of $ce pos_x] [cget_of $ce pos_y] [cget_of $ce pos_z] [cget_of $ce rot_x] [cget_of $ce rot_y] [cget_of $ce rot_z]" "$p $r"] "[cget_of $ce pos_x] ..."
    # ---- edits ----
    type_value [drv_var $ce CLIPPER_EDITOR pos_x] 100
    type_value [drv_var $ce CLIPPER_EDITOR pos_y] 50
    type_value [drv_var $ce CLIPPER_EDITOR pos_z] -20
    settle
    drv_check "position reached the document" [vec_equal [engine "$S*CLIPPER1*POSITION GET"] {100 50 -20}] [engine "$S*CLIPPER1*POSITION GET"]
    type_value [drv_var $ce CLIPPER_EDITOR rot_x] 10
    type_value [drv_var $ce CLIPPER_EDITOR rot_y] 20
    # the Z rotation control exists but the original script does not pack it (`#pack $rot_z`): only X and Y are on screen
    drv_check "the Z rotation control is not on screen in the original" [expr {![shown [[drv_var $ce CLIPPER_EDITOR rot_z] subwidget entry]]}] ""
    settle
    drv_check "rotation reached the document" [vec_equal [engine "$S*CLIPPER1*ROTATION GET"] {10 20 0}] [engine "$S*CLIPPER1*ROTATION GET"]
    set rev [drv_var $ce CLIPPER_EDITOR reverse]
    press $rev
    settle
    drv_check "Reverse reached the document" [expr {[engine "$S*CLIPPER1*REVERSE GET"] == 1}] [engine "$S*CLIPPER1*REVERSE GET"]
    set tog [$list item cget 1 1 -window]
    press $tog
    settle
    drv_check "the State toggle of clipper 1 reached the document" [expr {[engine "$S*CLIPPER1*ACTIVE GET"] == 1 && [$tog cget -text] eq "on"}] "[engine "$S*CLIPPER1*ACTIVE GET"] [$tog cget -text]"
    # clipper 2 shows its own (file) values, then back to clipper 1
    click_row $list 2
    drv_check "clicking row 2 edits clipper 2" [expr {[cget_of $ce pos_x] == 0 && [cget_of $ce rot_x] == 0}] "[cget_of $ce pos_x] [cget_of $ce rot_x]"
    click_row $list 1
    drv_check "and row 1 shows clipper 1's edited position again" [expr {[cget_of $ce pos_x] == 100}] [cget_of $ce pos_x]
    set loc [container_location $::scene_name "1"]
    drag_container_to "1" [winfo parent [drv_var $ce CLIPPER_EDITOR track_container]]
    settle
    drv_check "the tracked container reached the document" [string match "*$loc*" [engine "$S*CLIPPER1*TRACK*OBJECT GET"]] [engine "$S*CLIPPER1*TRACK*OBJECT GET"]
    set tt [drv_var $ce CLIPPER_EDITOR track_toggle]
    drv_log "Clipper tab: tracking active after the drop: [engine "$S*CLIPPER1*TRACK*ACTIVE GET"] toggle text [$tt cget -text]"
    if {[engine "$S*CLIPPER1*TRACK*ACTIVE GET"] != 1} {press $tt; settle}
    drv_check "the tracking is active" [expr {[engine "$S*CLIPPER1*TRACK*ACTIVE GET"] == 1}] [engine "$S*CLIPPER1*TRACK*ACTIVE GET"]
    # copy a clipper with the mouse: the row of clipper 1 is dragged onto the row of clipper 3 (CLIPPER3 SET SCENE*..*CLIPPER1, CLIPPER_EDITOR::dd_receive_clipper)
    lassign [row_point $list 1] sx sy
    lassign [row_point $list 3] tx ty
    drv_drag $list $sx $sy $list $tx $ty
    settle
    drv_check "the dragged clipper copy reached the document (clipper 3 = clipper 1)" [expr {[vec_equal [engine "$S*CLIPPER3*POSITION GET"] {100 50 -20}] && [vec_equal [engine "$S*CLIPPER3*ROTATION GET"] {10 20 0}] \
        && [engine "$S*CLIPPER3*ACTIVE GET"] == 1 && [engine "$S*CLIPPER3*REVERSE GET"] == 1 && [string match "*$loc*" [engine "$S*CLIPPER3*TRACK*OBJECT GET"]]}] \
        "[engine "$S*CLIPPER3*POSITION GET"] [engine "$S*CLIPPER3*ROTATION GET"] [engine "$S*CLIPPER3*ACTIVE GET"] [engine "$S*CLIPPER3*TRACK*OBJECT GET"]"
    add_expected "-|clipper3.position" "-|clipper3.rotation" "-|clipper3.active" "-|clipper3.reverse" "-|clipper3.track_object" "-|clipper3.track_active"
    drv_shot setup_clipper
    add_expected "-|clipper1.position" "-|clipper1.rotation" "-|clipper1.reverse" "-|clipper1.active" "-|clipper1.track_object" "-|clipper1.track_active"
    save_check "Setup Clipper" $::bg_derived
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- Plugin
proc setup_plugin {} {
    set s [setup_obj]
    setup_tab plugin
    set pl [setup_var plugin_entry_list]
    set S "SCENE*$::scene_name"
    drv_check "the Plugin tab is on screen" [shown $pl] $pl
    drv_check "two scene plugins are listed (I2SceneExport, DataPool)" [expr {[llength [$pl info children]] == 2}] [$pl info children]
    set fl [engine "$S*FUNCTION GET"]
    drv_check "FUNCTION GET lists the file's plugins" [expr {$fl eq "FUNCTION*I2SceneExport FUNCTION*DataPool"}] $fl
    set bad {}
    # the active toggles live in frames inside the list: frame_<x>.active_<x>
    foreach {x name idx} {0 I2SceneExport 1 1 DataPool 2} {
        set w $pl.frame_$x.active_$x
        set file [lindex [want - scene.function$idx] 1]
        set got [button_var $w]
        if {$got != $file} {lappend bad "$name widget $got file $file"}
    }
    drv_check "the Active toggles equal the file's" [expr {[llength $bad] == 0}] [join $bad "; "]
    click_row $pl 1
    drv_log "Plugin tab: editor of the selected plugin opened (plugin_list_changed); FUNCTION*DataPool"
    # ---- edit: switch DataPool off ----
    set w $pl.frame_1.active_1
    press $w
    settle
    drv_check "the Active toggle of DataPool reached the document" [expr {[engine "$S*FUNCTION*DataPool*ACTIVE GET"] == 0}] [engine "$S*FUNCTION*DataPool*ACTIVE GET"]
    drv_shot setup_plugin
    add_expected "-|scene.function2"
    save_check "Setup Plugin" $::bg_derived
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- RAMpler
proc setup_rampler_absent {} {
    set s [setup_obj]
    drv_check "the RAMpler tab button is not on screen on this unit (rampler_active = [cfg_value RENDER_OPTIONS rampler_active] in VIZ.cfg)" [expr {![shown [setup_main].switch.rampler]}] [shown [setup_main].switch.rampler]
}

proc scenario_setup {} {
    set mode [press_mode Setup]
    drv_check "the Setup mode button exists" [expr {$mode ne ""}] $mode
    drv_check "the Setup dialog is on screen" [shown [setup_main]] [setup_main]
    setup_rampler_absent
    foreach tab {background rendering camera s2v video audio clipper plugin} {
        if {![selected setup_$tab] && ![selected setup]} continue
        setup_$tab
    }
    # ---- undo through the UI: the dialogs' undo brackets (mask invert, Virtual Set position, clipper edits) take the document back to the opening state ----
    set S "SCENE*$::scene_name"
    for {set i 0} {$i < 30} {incr i} {ui_undo}
    set mask [expr {int([want - scene.mask_invert])}]
    set bits {}
    for {set x 1} {$x <= 8} {incr x} {if {($mask >> ($x - 1)) & 1} {lappend bits $x}}
    drv_check "UI Undo (all steps) restored the mask invert" [expr {[string trim [engine "$S*MASK_INVERT GET"]] eq [join $bits " "]}] "[engine "$S*MASK_INVERT GET"] / $bits"
    drv_check "and the Virtual Set entry, the clipper and the shadows" [expr {[engine "$S*ENABLE_SHADOWS GET"] == [want - scene.enable_shadows] && [lindex [engine "$S*S2V*2 GET"] 0] eq [lindex [want - scene.s2v2] 0] && [engine "$S*CLIPPER1*REVERSE GET"] == 0}] "[engine "$S*ENABLE_SHADOWS GET"] [engine "$S*S2V*2 GET"] [engine "$S*CLIPPER1*REVERSE GET"]"
}
