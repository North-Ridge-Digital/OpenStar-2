# The dynamic texture editor (Vizrt Viz Artist 2.8 scripts: dyna_texture_editor.itk, class DYNA_TEXTURE_EDITOR) on a texture whose picture is the pool's subscene picture
# IMAGE*dynamic/layer1 (a scene of the units: SCENE*Scene1, no pixel data). The Texture editor shows its "Edit..." button for `TEXTURE*DATA GET` field 24 = DYNAMIC
# (texture_editor.itk 771 / 867) and hands the editor the image location (field 17). The engine side: PICTURE::DynamicImageCommand 005B9730 and subSceneImageData::command
# 00663040; the picture as PICTURE::LoadWithSave 005BB440 loads it (a transition subscene becomes OTHER, ALWAYS, VIDEO x VIDEO). A pool picture is referenced (TEXTURE
# REFERENCE GET = YES, is_db), so the editor shows it read only (set_reference); Dereference (REFERENCE SET NO) is not pressed. Needs editors_common.tcl and editors_lib.tcl.

# the key of DYNA_TEXTURE_EDITOR's common arrays for the editor object `dt`
proc dt_key {dt} {
    foreach k [array names ::DYNA_TEXTURE_EDITOR::pixel_format_var] {
        if {$k eq $dt || [string match "*::[string trimleft $dt :]" $k]} {return $k}
    }
    return $dt
}
proc dt_common {dt var} {
    set k [dt_key $dt]
    if {[info exists ::DYNA_TEXTURE_EDITOR::${var}($k)]} {return [set ::DYNA_TEXTURE_EDITOR::${var}($k)]}
    return "(unset)"
}

proc scenario_dyna_texture {} {
    set image "IMAGE*dynamic/layer1"
    set path 1/1
    set loc [container_location $::scene_name $path]
    # TEXTURE IMAGE SET makes the pool picture an element of the image pool (root_get_object_for_location), as a scene load does for its texture pictures: no LOAD
    drv_ask "$loc*IMAGE SET $image"
    settle
    lassign [open_editor $path TEXTURE TEXTURE_EDIT "Texture"] loc ed
    drv_check "the Texture editor holds the picture" [expr {[drv_var $ed TEXTURE_EDIT image_location] eq $image}] [drv_var $ed TEXTURE_EDIT image_location]
    drv_check "DATA GET field 24 is DYNAMIC" [expr {[set ::TEXTURE_EDIT::dynamic_var($ed)] eq "DYNAMIC"}] [set ::TEXTURE_EDIT::dynamic_var($ed)]
    drv_check "field 25 is YES (a pool picture)" [expr {[set ::TEXTURE_EDIT::dynamic_data_base_var($ed)] eq "YES"}] [set ::TEXTURE_EDIT::dynamic_data_base_var($ed)]
    set edit [drv_var $ed TEXTURE_EDIT image_edit_dynamic_texture]
    drv_check "the Edit... button is shown" [winfo ismapped $edit] $edit
    press $edit; settle
    set dt [drv_var $ed TEXTURE_EDIT dynamic_texture_editor]
    set main [drv_var $dt DYNA_TEXTURE_EDITOR main]
    drv_check "the dynamic texture editor is open" [winfo ismapped $main] $dt
    foreach {var command} [list pixel_format_var "$image*DYNAMIC*FORMAT GET" size_var_x "$image*DYNAMIC*WIDTH GET" size_var_y "$image*DYNAMIC*HEIGHT GET" \
                               image_type_var "$image*DYNAMIC GET" reference_dynamic_var "$loc*TEXTURE*REFERENCE GET" \
                               camera_update_mode_var "$image*DYNAMIC*SUBSCENE*UPDATE_MODE GET" camera_viewer_var "$image*DYNAMIC*SUBSCENE*VIEWER GET" \
                               draw_self_var "$image*DYNAMIC*SUBSCENE*DRAW_ME GET" use_pos_var "$image*DYNAMIC*SUBSCENE*CROP_SCENE*TYPE GET" \
                               scene_type_var "$image*DYNAMIC*SUBSCENE*TYPE GET" dynmaic_scene_location "$image*DYNAMIC*SUBSCENE*SCENE GET"] {
        set shown [dt_common $dt $var]
        set engine [engine $command]
        drv_check "$var shows `$command`" [expr {$shown eq $engine && ![string match ERROR* $engine]}] "$shown / $engine"
    }
    drv_check "the picture as LoadWithSave loads it: SUBSCENE, OTHER, ALWAYS, VIDEO, RGB" \
        [expr {[dt_common $dt image_type_var] eq "SUBSCENE" && [dt_common $dt scene_type_var] eq "OTHER" && [dt_common $dt camera_update_mode_var] eq "ALWAYS" && \
               [dt_common $dt size_var_x] eq "VIDEO" && [dt_common $dt pixel_format_var] eq "RGB"}] \
        "[dt_common $dt image_type_var] [dt_common $dt scene_type_var] [dt_common $dt camera_update_mode_var] [dt_common $dt size_var_x] [dt_common $dt pixel_format_var]"
    set name [drv_var $dt DYNA_TEXTURE_EDITOR dynmaic_scene_name]
    drv_check "the scene name label is Scene1" [expr {[$name cget -text] eq "Scene1"}] [$name cget -text]
    set camera [drv_var $dt DYNA_TEXTURE_EDITOR viewer_camera_id]
    drv_check "the Camera ID shows CAMERA GET" [expr {[$camera cget -value] == [engine "$image*DYNAMIC*SUBSCENE*CAMERA GET"]}] "[$camera cget -value]"
    drv_check "the Camera ID is shown for a CAMERA viewer" [winfo ismapped $camera] ""
    # a referenced (pool) picture is shown read only: set_reference disables the update mode, viewer and size rows
    set mode_row [drv_var $dt DYNA_TEXTURE_EDITOR proc_update_mode]
    set disabled 1
    foreach w [all_descendants $mode_row] {if {[winfo class $w] eq "Radiobutton" && [$w cget -state] ne "disabled"} {set disabled 0}}
    drv_check "a referenced picture is read only (Update Mode disabled)" $disabled ""
    set width_row [drv_var $dt DYNA_TEXTURE_EDITOR proc_width_line]
    set disabled 1
    foreach w [all_descendants $width_row] {if {[winfo class $w] eq "Radiobutton" && [$w cget -state] ne "disabled"} {set disabled 0}}
    drv_check "the Width row is disabled too" $disabled ""
    drv_check "the picture did not change (FORMAT, UPDATE_MODE)" [expr {[engine "$image*DYNAMIC*FORMAT GET"] eq "RGB" && [engine "$image*DYNAMIC*SUBSCENE*UPDATE_MODE GET"] eq "ALWAYS"}] ""
    dt_procedural $dt $image
}

# a displayed number against the engine's answer (the tixExControls show the value they were given)
proc dt_same_number {shown engine} {
    if {[string is double -strict $shown] && [string is double -strict $engine]} {return [expr {abs($shown - $engine) < 1e-4}]}
    return [expr {$shown eq $engine}]
}
# one of the editor's own handlers (private methods of DYNA_TEXTURE_EDITOR) after setting the variable its widget is bound to: the procedural widgets of a pool (referenced)
# picture are disabled (set_reference), so the handlers are run as the widgets would run them. The commands they send are the editor's (dyna_texture_editor.itk 1180 ..).
proc dt_handler {dt var value method} {
    set ::DYNA_TEXTURE_EDITOR::${var}([dt_key $dt]) $value
    if {[catch {namespace inscope ::DYNA_TEXTURE_EDITOR [list $dt $method]} err]} {drv_log "OBSERVED $method: $err"; return 0}
    settle
    return 1
}
# PROCEDURAL (synthetic: no unit picture is procedural): the editor's Procedural row turns the in-memory pool picture procedural (DYNAMIC SET PROCEDURAL, PROCEDURAL*TYPE SET,
# PICTURE::setIsDynamic 005B8C40, proceduralImageData::command 0061B540); for each type the editor's recompute shows what the engine answers. Nothing is saved; Dereference
# is not pressed.
proc dt_procedural {dt image} {
    set p "$image*DYNAMIC*PROCEDURAL"
    set widgets {
        NOISE {proc_noise_turbulence_1 TURBULENCE_1 proc_noise_turbulence_2 TURBULENCE_2 proc_noise_turbulence_3 TURBULENCE_3 proc_noise_frequency FREQUENCY
               proc_noise_exponent EXPONENT proc_noise_scale_x FACTOR_X proc_noise_scale_y FACTOR_Y}
        GRID {proc_grid_width WIDTH_X proc_grid_height WIDTH_Y proc_grid_num_x LINES_X proc_grid_num_y LINES_Y proc_grid_power POWER}
        GRADIENT {}
        LIGHTBLUR {proc_lightblur_pos_x POS_X proc_lightblur_pos_y POS_Y proc_lightblur_spread SPREAD proc_lightblur_power POWER}
    }
    set commons {NOISE {proc_noise_default_var TYPE} GRID {proc_grid_interpolation_var INTERPOLATION} GRADIENT {proc_gradient_direction_var DIRECTION}
                 LIGHTBLUR {proc_lightblur_interpolation_var INTERPOLATION}}
    foreach type {NOISE GRID GRADIENT LIGHTBLUR} {
        set ran [dt_handler $dt procedural_type_var $type procedural_type_changed]
        drv_check "the editor's procedural_type_changed ran for $type" $ran ""
        drv_check "$type: the picture is PROCEDURAL $type (DYNAMIC GET, PROCEDURAL*TYPE GET)" \
            [expr {[engine "$image*DYNAMIC GET"] eq "PROCEDURAL" && [engine "$p*TYPE GET"] eq $type}] "[engine "$image*DYNAMIC GET"] [engine "$p*TYPE GET"]"
        drv_check "$type: the editor shows PROCEDURAL / $type" [expr {[dt_common $dt image_type_var] eq "PROCEDURAL" && [dt_common $dt procedural_type_var] eq $type}] \
            "[dt_common $dt image_type_var] [dt_common $dt procedural_type_var]"
        set bad {}
        foreach {w word} [dict get $widgets $type] {
            set shown [[drv_var $dt DYNA_TEXTURE_EDITOR $w] cget -value]
            set engine [engine "$p*$type*$word GET"]
            if {![dt_same_number $shown $engine]} {lappend bad "$word $shown/$engine"}
        }
        foreach {var word} [dict get $commons $type] {
            set shown [dt_common $dt $var]
            set engine [engine "$p*$type*$word GET"]
            if {$shown ne $engine} {lappend bad "$word $shown/$engine"}
        }
        drv_check "$type: every field the editor shows is the engine's (constructor defaults)" [expr {[llength $bad] == 0}] $bad
        set alpha [[drv_var $dt DYNA_TEXTURE_EDITOR main_alpha] cget -value]
        drv_check "$type: colour A alpha shows COLOR_A GET * 100" [dt_same_number $alpha [expr {[lindex [engine "$p*$type*COLOR_A GET"] 3] * 100.0}]] "$alpha [engine "$p*$type*COLOR_A GET"]"
    }
    # the type handlers: noise default set, gradient direction, light blur interpolation (each sends its SET and recomputes)
    dt_handler $dt procedural_type_var NOISE procedural_type_changed
    dt_handler $dt proc_noise_default_var MARBLE proc_noise_default_changed
    drv_check "Default Set Marble: updateNoiseType's marble values (FREQUENCY 4, EXPONENT 1.5)" \
        [expr {[engine "$p*NOISE*TYPE GET"] eq "MARBLE" && [engine "$p*NOISE*FREQUENCY GET"] eq "4" && [dt_same_number [[drv_var $dt DYNA_TEXTURE_EDITOR proc_noise_frequency] cget -value] 4]}] \
        "[engine "$p*NOISE*TYPE GET"] [engine "$p*NOISE*FREQUENCY GET"] [[drv_var $dt DYNA_TEXTURE_EDITOR proc_noise_frequency] cget -value]"
    dt_handler $dt procedural_type_var GRADIENT procedural_type_changed
    dt_handler $dt proc_gradient_direction_var DIAGONAL proc_gradient_direction_changed
    drv_check "Gradient Diagonal: DIRECTION SET DIAGONAL" [expr {[engine "$p*GRADIENT*DIRECTION GET"] eq "DIAGONAL" && [dt_common $dt proc_gradient_direction_var] eq "DIAGONAL"}] \
        [engine "$p*GRADIENT*DIRECTION GET"]
    dt_handler $dt procedural_type_var LIGHTBLUR procedural_type_changed
    dt_handler $dt proc_lightblur_interpolation_var SPLINE proc_lightblur_interpolation_changed
    drv_check "LightBlur Spline: INTERPOLATION SET SPLINE" [expr {[engine "$p*LIGHTBLUR*INTERPOLATION GET"] eq "SPLINE"}] [engine "$p*LIGHTBLUR*INTERPOLATION GET"]
    drv_check "the picture keeps its size modes and format (VIDEO, RGB)" [expr {[engine "$image*DYNAMIC*WIDTH GET"] eq "VIDEO" && [engine "$image*DYNAMIC*FORMAT GET"] eq "RGB"}] \
        "[engine "$image*DYNAMIC*WIDTH GET"] [engine "$image*DYNAMIC*FORMAT GET"]"
    dt_viewport $dt $image
}

# the render window of the scene editor (EDITOR*1 WINDOW_GET_ID), as ed_stage.tcl finds it
proc dt_render_frame {} {
    set hex [string trim [drv_ask "EDITOR*1 WINDOW_GET_ID"]]
    set stack [list .]
    while {[llength $stack]} {
        set w [lindex $stack 0]; set stack [lrange $stack 1 end]
        if {[format 0x%x [winfo id $w]] eq $hex} {return $w}
        foreach c [winfo children $w] {lappend stack $c}
    }
    return ""
}
# pixels of a viewport snapshot (every 4th) whose red, green or blue channel leads the others by 80
proc dt_dominant {name w h} {
    set r 0; set g 0; set b 0
    for {set y 0} {$y < $h} {incr y 4} {for {set x 0} {$x < $w} {incr x 4} {
        lassign [artist_frame pixel $name $x $y] pr pg pb
        if {$pr > $pg + 80 && $pr > $pb + 80} {incr r}
        if {$pg > $pr + 80 && $pg > $pb + 80} {incr g}
        if {$pb > $pr + 80 && $pb > $pg + 80} {incr b}
    }}
    return [list $r $g $b]
}
proc dt_snap {vp name} {
    set end [expr {[clock milliseconds] + 20000}]
    while {[catch {artist_frame snapshot $name [winfo id $vp]} err]} {
        if {[clock milliseconds] > $end} {error $err}
        drv_wait 250
    }
}
# the viewport draws the texture's pool element (TEXTURE::draw 00668B10 through PICTURE::updateDynamicImage 005B8940): a red -> blue gradient, then an all-green one, must
# change the viewport's pixels accordingly (container 1/1 holds the texture)
proc dt_viewport {dt image} {
    set p "$image*DYNAMIC*PROCEDURAL"
    set vp [dt_render_frame]
    drv_check "the scene editor's render window is found" [expr {$vp ne ""}] $vp
    if {$vp eq ""} return
    set w [winfo width $vp]; set h [winfo height $vp]
    dt_handler $dt procedural_type_var GRADIENT procedural_type_changed
    dt_handler $dt proc_gradient_direction_var HORIZONTAL proc_gradient_direction_changed
    drv_ask "$p*GRADIENT*COLOR_A SET 1 0 0 1"
    drv_ask "$p*GRADIENT*COLOR_B SET 0 0 1 1"
    settle; drv_wait 1500
    dt_snap $vp dyna_gradient
    set first [dt_dominant dyna_gradient $w $h]
    drv_ask "$p*GRADIENT*COLOR_A SET 0 1 0 1"
    drv_ask "$p*GRADIENT*COLOR_B SET 0 1 0 1"
    settle; drv_wait 1500
    dt_snap $vp dyna_green
    set second [dt_dominant dyna_green $w $h]
    drv_log "OBSERVED viewport ${w}x$h dominant red/green/blue: red->blue gradient <$first>, green <$second>"
    lassign $first r1 g1 b1; lassign $second r2 g2 b2
    drv_check "the viewport shows the procedural picture: red and blue pixels for the red -> blue gradient" [expr {$r1 > 20 && $b1 > 20}] $first
    drv_check "and green ones once both colours are green (the engine's pixels reach the viewport)" [expr {$g2 > $g1 + 20 && $r2 < $r1 && $b2 < $b1}] "$first -> $second"
}
