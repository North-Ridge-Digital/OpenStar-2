# The container objects of A4b (shadow caster, shadow receiver, projector, projection target, clipper target, extrusion): no corpus scene carries one, so the scenario creates them the way
# the UI does: drags the icon of the Function pool (pool_editor.itk, `pack_drag_drop` gives "SHADOW_CASTER*Shadow_Caster" ...) onto the property list of the container editor
# (container_editor.itk `dd_receive_object` -> `<container>*SHADOW_CASTER SET <data>`). The editors are opened with the property icon of the Scene Tree row, compared with the
# engine's answers (the new object's defaults come from the constructors in the decompile, see docs/ARTIST_EDITORS.md), edited through their widgets, and the saved file is read
# back with the independent A1 parser (artist_scene_dump): the fields the widgets showed must be the file's values.

# the TixExControl below `root` with this label text
proc find_excontrol {root label} {
    foreach w [all_descendants $root] {
        if {[winfo class $w] ne "TixExControl"} continue
        if {![catch {$w cget -label} l] && $l eq $label} {return $w}
    }
    return ""
}
proc excontrol_get {w} {return [string trim [$w get] " %"]}
proc words_of {answer} {return [lsort -integer [string trim $answer]]}

set ::obj_expect {}
proc expect_field {field value {path "1/1"}} {dict set ::obj_expect "$path|$field" $value}
# the numbers whose check button "x<n>" of a frame is on (layer, lights, planes)
proc toggle_numbers {frame count} {
    set out {}
    for {set x 1} {$x <= $count} {incr x} {if {[button_var $frame.x$x]} {lappend out $x}}
    return $out
}
# the engine's list answer ("1 3 ") as dump text ("1 3")
proc numbers_text {answer} {return [join [words_of $answer] " "]}
proc ex {ed class var} {return [drv_var $ed $class $var]}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- shadow caster
proc obj_shadow_caster {path} {
    lassign [open_editor $path SHADOW_CASTER SHADOW_CASTER_EDITOR "Shadow caster"] loc ed
    set o "$loc*SHADOW_CASTER"
    set main [drv_var $ed SHADOW_CASTER_EDITOR main]
    set color [ex $ed SHADOW_CASTER_EDITOR color_control]
    drv_log "shadow caster defaults: layer <[engine "$o*LAYER GET"]> lights <[engine "$o*LIGHTS GET"]> alpha [engine "$o*ALPHA GET"] colour [engine "$o*COLOR GET"] auto fading [engine "$o*AUTO_FADING GET"]"
    set bad {}
    if {[toggle_numbers $main.layer_frame 8] ne [words_of [engine "$o*LAYER GET"]]} {lappend bad "layer"}
    if {[toggle_numbers $main.lights_frame 8] ne [words_of [engine "$o*LIGHTS GET"]]} {lappend bad "lights"}
    if {![same [excontrol_get [ex $ed SHADOW_CASTER_EDITOR alpha_control]] [engine "$o*ALPHA GET"]]} {lappend bad "alpha"}
    if {![vec_equal [$color get_color] [lrange [engine "$o*COLOR GET"] 0 2]]} {lappend bad "colour"}
    drv_check "Shadow caster: layer, lights, alpha and colour widgets equal the engine's answers" [expr {[llength $bad] == 0}] [join $bad ", "]
    set was_lights [words_of [engine "$o*LIGHTS GET"]]; set was_layer [words_of [engine "$o*LAYER GET"]]; set was_auto [engine "$o*AUTO_FADING GET"]
    press $main.lights_frame.x3
    settle
    press $main.layer_frame.x2
    settle
    type_value [ex $ed SHADOW_CASTER_EDITOR alpha_control] 55
    settle
    type_value [drv_var $color COLOR_EDIT rgb_r_value] 51
    settle
    press [ex $ed SHADOW_CASTER_EDITOR auto_fading_control]
    settle
    set lights [words_of [engine "$o*LIGHTS GET"]]; set layer [words_of [engine "$o*LAYER GET"]]
    # every press toggles: light 3 was off (now on), layer 2 was on (now off), auto fading flips
    drv_check "Shadow caster: the edits reached the document (lights, layer, alpha, colour red, auto fading)" [expr {([lsearch -exact $lights 3] >= 0) != ([lsearch -exact $was_lights 3] >= 0) \
        && ([lsearch -exact $layer 2] >= 0) != ([lsearch -exact $was_layer 2] >= 0) && abs([engine "$o*ALPHA GET"] - 55) < 0.01 \
        && abs([lindex [engine "$o*COLOR GET"] 0] - 0.2) < 0.003 && [engine "$o*AUTO_FADING GET"] != $was_auto && [[ex $ed SHADOW_CASTER_EDITOR auto_fading_control] cget -text] eq ([engine "$o*AUTO_FADING GET"] ? "On" : "Off")}] \
        "lights <$was_lights> -> <$lights> layer <$was_layer> -> <$layer> alpha [engine "$o*ALPHA GET"] colour [engine "$o*COLOR GET"] auto $was_auto -> [engine "$o*AUTO_FADING GET"]"
    expect_field shadow_caster.lights [join $lights " "]
    expect_field shadow_caster.layer [join $layer " "]
    expect_field shadow_caster.alpha [engine "$o*ALPHA GET"]
    expect_field shadow_caster.color [join [lrange [engine "$o*COLOR GET"] 0 2] " "]
    expect_field shadow_caster.auto_fading [engine "$o*AUTO_FADING GET"]
    expect_field shadow_caster.active [engine "$o*ACTIVE GET"]
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- shadow receiver
proc obj_shadow_receiver {path} {
    lassign [open_editor $path SHADOW_RECEIVER SHADOW_RECEIVER_EDITOR "Shadow receiver"] loc ed
    set o "$loc*SHADOW_RECEIVER"
    set C SHADOW_RECEIVER_EDITOR
    set main [drv_var $ed $C main]
    drv_log "shadow receiver defaults: layer <[engine "$o*LAYER GET"]> alpha [engine "$o*ALPHA GET"] clipping [engine "$o*CLIPPING GET"] culling [engine "$o*CULLING GET"] show [engine "$o*SHOW GET"] draw key [engine "$o*DRAW_KEY GET"] key value [engine "$o*KEY_VALUE GET"]"
    set bad {}
    if {[toggle_numbers $main.layer_frame 8] ne [words_of [engine "$o*LAYER GET"]]} {lappend bad "layer"}
    if {![same [excontrol_get [ex $ed $C alpha_control]] [engine "$o*ALPHA GET"]]} {lappend bad "alpha"}
    if {![same [excontrol_get [ex $ed $C key_value_control]] [engine "$o*KEY_VALUE GET"]]} {lappend bad "key value"}
    foreach {name var} {CLIPPING clipping_var CULLING culling_var SHOW show_var DRAW_KEY draw_key_var} {
        if {[button_var [ex $ed $C [string tolower ${name}]_control]] ne [engine "$o*$name GET"]} {lappend bad $name}
    }
    drv_check "Shadow receiver: layer, alpha, key value and the four switches equal the engine's answers" [expr {[llength $bad] == 0}] [join $bad ", "]
    press $main.layer_frame.x4
    settle
    type_value [ex $ed $C alpha_control] 40
    settle
    # the original disables Draw Key and Key Value while Show Receiver is on (recompute: `if { $show_receiver == 0 } {... normal} else {... disabled}`)
    drv_check "Shadow receiver: Key Value is disabled while Show Receiver is on" [expr {[[[ex $ed $C key_value_control] subwidget entry] cget -state] eq "disabled" && [engine "$o*SHOW GET"] == 1}] "[[[ex $ed $C key_value_control] subwidget entry] cget -state] show [engine "$o*SHOW GET"]"
    foreach name {show clipping culling draw_key} {
        press [ex $ed $C ${name}_control]
        settle
    }
    drv_check "Shadow receiver: switching Show Receiver off enabled Draw Key and Key Value" [expr {[[[ex $ed $C key_value_control] subwidget entry] cget -state] ne "disabled"}] [[[ex $ed $C key_value_control] subwidget entry] cget -state]
    type_value [ex $ed $C key_value_control] 70
    settle
    set layer [words_of [engine "$o*LAYER GET"]]
    drv_check "Shadow receiver: the edits reached the document" [expr {[lsearch -exact $layer 4] >= 0 && abs([engine "$o*ALPHA GET"] - 40) < 0.01 && abs([engine "$o*KEY_VALUE GET"] - 70) < 0.01 \
        && [engine "$o*CLIPPING GET"] == 0 && [engine "$o*CULLING GET"] == 0 && [engine "$o*SHOW GET"] == 0 && [engine "$o*DRAW_KEY GET"] == 1}] \
        "layer <$layer> alpha [engine "$o*ALPHA GET"] key [engine "$o*KEY_VALUE GET"] clipping [engine "$o*CLIPPING GET"] culling [engine "$o*CULLING GET"] show [engine "$o*SHOW GET"] draw key [engine "$o*DRAW_KEY GET"]"
    expect_field shadow_receiver.layer [join $layer " "]
    expect_field shadow_receiver.alpha [engine "$o*ALPHA GET"]
    expect_field shadow_receiver.key_alpha [engine "$o*KEY_VALUE GET"]
    expect_field shadow_receiver.clipping [engine "$o*CLIPPING GET"]
    expect_field shadow_receiver.culling [engine "$o*CULLING GET"]
    expect_field shadow_receiver.show [engine "$o*SHOW GET"]
    expect_field shadow_receiver.draw_key [engine "$o*DRAW_KEY GET"]
    expect_field shadow_receiver.active [engine "$o*ACTIVE GET"]
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- projector
proc obj_projector {path} {
    lassign [open_editor $path PROJECTOR PROJECTOR_EDITOR "Projector"] loc ed
    set o "$loc*PROJECTOR"
    set C PROJECTOR_EDITOR
    set main [drv_var $ed $C main]
    drv_log "projector defaults: layer <[engine "$o*LAYER GET"]> fovy [engine "$o*FOVY GET"] show [engine "$o*SHOW GET"]"
    set bad {}
    if {[toggle_numbers $main.layer_frame 8] ne [words_of [engine "$o*LAYER GET"]]} {lappend bad "layer"}
    if {![same [excontrol_get [ex $ed $C fovy_control]] [engine "$o*FOVY GET"]]} {lappend bad "fovy"}
    if {[button_var [ex $ed $C show_control]] ne [engine "$o*SHOW GET"]} {lappend bad "show"}
    drv_check "Projector: layer, fovy and show equal the engine's answers" [expr {[llength $bad] == 0}] [join $bad ", "]
    set was_layer [words_of [engine "$o*LAYER GET"]]; set was_show [engine "$o*SHOW GET"]
    press $main.layer_frame.x5
    settle
    type_value [ex $ed $C fovy_control] 60
    settle
    press [ex $ed $C show_control]
    settle
    set layer [words_of [engine "$o*LAYER GET"]]
    drv_check "Projector: the edits reached the document (layer 5 toggled, fovy 60, show toggled)" [expr {([lsearch -exact $layer 5] >= 0) != ([lsearch -exact $was_layer 5] >= 0) && abs([engine "$o*FOVY GET"] - 60) < 0.01 && [engine "$o*SHOW GET"] != $was_show}] \
        "layer <$was_layer> -> <$layer> fovy [engine "$o*FOVY GET"] show $was_show -> [engine "$o*SHOW GET"]"
    expect_field projector.layer [join $layer " "]
    expect_field projector.fovy [engine "$o*FOVY GET"]
    expect_field projector.show [engine "$o*SHOW GET"]
    expect_field projector.active [engine "$o*ACTIVE GET"]
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- projection target
proc obj_projection_target {path} {
    lassign [open_editor $path PROJECTION_TARGET PROJECTION_TARGET_EDITOR "Projection target"] loc ed
    set o "$loc*PROJECTION_TARGET"
    set C PROJECTION_TARGET_EDITOR
    set main [drv_var $ed $C main]
    drv_log "projection target defaults: layer <[engine "$o*LAYER GET"]> alpha [engine "$o*ALPHA GET"] culling [engine "$o*CULLING GET"]"
    drv_check "Projection target: the layer buttons equal the engine's answer" [expr {[toggle_numbers $main.layer_frame 8] eq [words_of [engine "$o*LAYER GET"]]}] "[toggle_numbers $main.layer_frame 8] / [engine "$o*LAYER GET"]"
    # the original packs only the layer buttons (alpha and culling are created but not packed: `#pack $alpha_control`)
    drv_check "Projection target: the Alpha and Culling controls are not on screen in the original" [expr {![shown [ex $ed $C alpha_control]] && ![shown [ex $ed $C culling_control]]}] ""
    press $main.layer_frame.x6
    settle
    set layer [words_of [engine "$o*LAYER GET"]]
    drv_check "Projection target: layer 6 reached the document" [expr {[lsearch -exact $layer 6] >= 0}] "layer <$layer>"
    expect_field projection_target.layer [join $layer " "]
    expect_field projection_target.alpha [engine "$o*ALPHA GET"]
    expect_field projection_target.culling [engine "$o*CULLING GET"]
    expect_field projection_target.active [engine "$o*ACTIVE GET"]
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- clipper target
proc obj_clipper_target {path} {
    lassign [open_editor $path CLIPPER_TARGET CLIPPER_TARGET_EDITOR "Clipper target"] loc ed
    set o "$loc*CLIPPER_TARGET"
    set C CLIPPER_TARGET_EDITOR
    set main [drv_var $ed $C main]
    drv_log "clipper target defaults: planes <[engine "$o*PLANES GET"]>"
    drv_check "Clipper target: the plane buttons equal PLANES GET" [expr {[toggle_numbers $main.layer_frame 6] eq [words_of [engine "$o*PLANES GET"]]}] "[toggle_numbers $main.layer_frame 6] / [engine "$o*PLANES GET"]"
    press $main.layer_frame.x2
    settle
    press $main.layer_frame.x5
    settle
    set planes [words_of [engine "$o*PLANES GET"]]
    drv_check "Clipper target: planes 2 and 5 reached the document" [expr {[lsearch -exact $planes 2] >= 0 && [lsearch -exact $planes 5] >= 0}] $planes
    expect_field clipper_target.planes [join $planes " "]
    expect_field clipper_target.active [engine "$o*ACTIVE GET"]
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- extrusion
proc obj_extrusion {path} {
    lassign [open_editor $path EXTRUSION EXTRUSION_EDIT "Extrusion"] loc ed
    set o "$loc*EXTRUSION"
    set C EXTRUSION_EDIT
    set main [drv_var $ed $C main]
    set simple $main.top_frame.simple_frame
    set expert $main.top_frame.expert_frame
    set radio_simple $main.top_frame.check.simple
    set radio_expert $main.top_frame.check.expert
    drv_log "extrusion defaults: backface [engine "$o*BACKFACE GET"] shading [engine "$o*SHADING_ANGLE GET"] depth [engine "$o*PATH*DEPTH GET"] bevel type [engine "$o*BTYPE GET"] size [engine "$o*BSIZE GET"] back [engine "$o*BBACK GET"] detail [engine "$o*BCLOSENESS GET"]"
    # ---- Simple mode: compare ----
    set bad {}
    if {![same [excontrol_get $simple.depth] [engine "$o*PATH*DEPTH GET"]]} {lappend bad "depth"}
    if {![same [excontrol_get $simple.bevel_size] [engine "$o*BSIZE GET"]]} {lappend bad "bevel size"}
    if {![same [excontrol_get $simple.shading_angle] [engine "$o*SHADING_ANGLE GET"]]} {lappend bad "shading angle"}
    if {![same [excontrol_get $simple.closeness] [engine "$o*BCLOSENESS GET"]]} {lappend bad "bevel detail"}
    if {[button_var $simple.backface] ne [engine "$o*BACKFACE GET"]} {lappend bad "backface"}
    if {[button_var $simple.line1.type1] ne [engine "$o*BTYPE GET"]} {lappend bad "bevel type"}
    drv_check "Extrusion (Simple): depth, bevel size, shading angle, bevel detail, backface and bevel type equal the engine's answers" [expr {[llength $bad] == 0}] [join $bad ", "]
    drv_log "extrusion simple frame: bevel back on screen [shown $simple.bevel_back]"
    # ---- Simple mode: edit ----
    type_value $simple.depth 20
    settle
    type_value $simple.bevel_size 3
    settle
    type_value $simple.shading_angle 40
    settle
    press $simple.line2.type2
    settle
    drv_check "Extrusion: the bevel type button reached the document (TYPE5)" [expr {[engine "$o*BTYPE GET"] eq "TYPE5"}] [engine "$o*BTYPE GET"]
    type_value $simple.closeness 4
    settle
    press $simple.backface
    settle
    if {[shown $simple.bevel_back]} {press $simple.bevel_back; settle}
    drv_check "Extrusion (Simple): the edits reached the document" [expr {abs([engine "$o*PATH*DEPTH GET"] - 20) < 0.01 && abs([engine "$o*BSIZE GET"] - 3) < 0.01 && abs([engine "$o*SHADING_ANGLE GET"] - 40) < 0.01         && abs([engine "$o*BCLOSENESS GET"] - 4) < 0.01 && [engine "$o*BACKFACE GET"] == 0}]         "depth [engine "$o*PATH*DEPTH GET"] bsize [engine "$o*BSIZE GET"] angle [engine "$o*SHADING_ANGLE GET"] detail [engine "$o*BCLOSENESS GET"] backface [engine "$o*BACKFACE GET"] back [engine "$o*BBACK GET"]"
    # ---- Expert mode: the path ----
    press $radio_expert
    settle
    drv_check "Extrusion: the Expert button reached the document (MODE SET 1) and shows the path controls" [expr {[engine "$o*MODE GET"] == 1 && [shown $expert.path.interpolate]}] "[engine "$o*MODE GET"] [shown $expert.path.interpolate]"
    drv_log "extrusion expert: interpolate [engine "$o*PATH*INTERPOLATE GET"] close [engine "$o*PATH*CLOSE_PATH GET"] follow [engine "$o*FOLLOW_PATH GET"] closeness [engine "$o*PATH*CLOSENESS GET"] points <[engine "$o*PATH*DATA GET"]>"
    press $expert.path.interpolate
    settle
    press $expert.path.close_path
    settle
    press $expert.path.follow_path
    settle
    type_value $expert.path.control.closeness 3
    settle
    drv_check "Extrusion (Expert path): interpolate, close path, follow path and detail reached the document" [expr {[engine "$o*PATH*INTERPOLATE GET"] == 1 && [engine "$o*PATH*CLOSE_PATH GET"] == 1 && [engine "$o*FOLLOW_PATH GET"] == 1 && abs([engine "$o*PATH*CLOSENESS GET"] - 3) < 0.001}]         "interpolate [engine "$o*PATH*INTERPOLATE GET"] close [engine "$o*PATH*CLOSE_PATH GET"] follow [engine "$o*FOLLOW_PATH GET"] closeness [engine "$o*PATH*CLOSENESS GET"]"
    # ---- Expert mode: points ----
    press $expert.check.point
    settle
    set add $expert.point.button_frame.add
    press $add
    settle
    press $add
    settle
    set data [engine "$o*PATH*DATA GET"]
    drv_log "extrusion points after two Add: $data"
    drv_check "Extrusion: Add twice created two points (PATH*SHAPE ADD)" [expr {[llength $data] >= 2}] $data
    type_value $expert.point.pos_frame.pos_x_widget 10
    type_value $expert.point.pos_frame.pos_y_widget 20
    type_value $expert.point.pos_frame.pos_z_widget 30
    settle
    set data [engine "$o*PATH*DATA GET"]
    drv_log "extrusion points after typing the position: $data"
    # ---- the handle editor of the point (HANDLE_EDITOR, library/everest): lock style, weights, angles, modes of the third point ----
    set h $expert.point.handle0
    press $h.right.frame.single
    settle
    type_value $h.left.left_smooth.left_weight 50
    settle
    type_value $h.left.left_smooth.left_angle 15
    settle
    type_value $h.left.right_smooth.right_weight 60
    settle
    type_value $h.left.right_smooth.right_angle 25
    settle
    press $h.left.right_radio.linear
    settle
    press $h.left.left_radio.linear
    settle
    set data [engine "$o*PATH*DATA GET"]
    set third [lindex $data 2]
    drv_log "extrusion third point after the handle edits: $third"
    drv_check "Extrusion: the handle editor reached the document (lock SINGLE, weights 50 / 60, angles 15 / 25, modes LINEAR)" [expr {[lindex $third 3] eq "LINEAR" && [lindex $third 6] eq "LINEAR" && [lindex $third 9] eq "SINGLE" \
        && abs([lindex $third 5] - 50) < 0.01 && abs([lindex $third 8] - 60) < 0.01 && abs([lindex $third 4] - 15) < 0.01 && abs([lindex $third 7] - 25) < 0.01}] $third
    # the expert spline: three typed values on the third point of four (the second Add inserted a point after the first one), the path switches
    set points [engine "$o*PATH*DATA GET"]
    expect_field extrusion.expert.points [llength $points]
    for {set i 0} {$i < [llength $points]} {incr i} {
        expect_field extrusion.expert.point[expr {$i + 1}].position [join [lrange [lindex $points $i] 0 2] " "]
    }
    # BEZIER_HANDLE::convert_data_to_string of the dump: "left_mode left_angle left_weight right_mode right_angle right_weight lock" with the numbers of the modes
    for {set i 0} {$i < [llength $points]} {incr i} {
        set pt [lindex $points $i]
        set modes {SMOOTH 0 LINEAR 1 JUMP 2}
        set locks {LOCKED 0 SINGLE 1 MIRROR 2}
        expect_field extrusion.expert.point[expr {$i + 1}].handle "[dict get $modes [lindex $pt 3]] [lindex $pt 4] [lindex $pt 5] [dict get $modes [lindex $pt 6]] [lindex $pt 7] [lindex $pt 8] [dict get $locks [lindex $pt 9]]"
    }
    expect_field extrusion.expert.interpolate [engine "$o*PATH*INTERPOLATE GET"]
    expect_field extrusion.expert.closed [engine "$o*PATH*CLOSE_PATH GET"]
    expect_field extrusion.expert.closeness [engine "$o*PATH*CLOSENESS GET"]
    expect_field extrusion.backface [engine "$o*BACKFACE GET"]
    expect_field extrusion.follow_path [engine "$o*FOLLOW_PATH GET"]
    expect_field extrusion.shading_angle [engine "$o*SHADING_ANGLE GET"]
    expect_field extrusion.mode [engine "$o*MODE GET"]
    expect_field extrusion.bevel_type [engine "$o*BTYPE GET"]
    expect_field extrusion.bevel_size [engine "$o*BSIZE GET"]
    expect_field extrusion.bevel_back [engine "$o*BBACK GET"]
    expect_field extrusion.bevel_closeness [engine "$o*BCLOSENESS GET"]
    expect_field extrusion.active [engine "$o*ACTIVE GET"]
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- shader
# the shader plugin is dragged out of the Function pool's Shader list (SHADER GET_BUILT_IN_GROUPS -> folders -> icons) onto the container editor: `<container>*SHADER_PLUGIN SET
# BUILT_IN*SHADER*Sepia`; the Shader editor (shader_editor.itk) shows the plugin's generated editor.
proc obj_shader {path} {
    set loc [container_location $::scene_name $path]
    set pool [drv_obj POOL_EDITOR]
    set misc [drv_var $pool POOL_EDITOR misc_pool]
    set ce [drv_obj CONTAINER_EDITOR]
    set prop "[drv_var $ce CONTAINER_EDITOR main].prop"
    press $misc.switch.shader
    settle
    set fl [drv_var $pool POOL_EDITOR folder_list_widget]
    drv_log "shader folders: [$fl info children]"
    drv_check "the Shader list has the registration's folders (SHADER GET_BUILT_IN_GROUPS)" [expr {[lsearch -exact [$fl info children] Filter] >= 0}] [$fl info children]
    click_row $fl Filter
    set tl [drv_var $pool POOL_EDITOR entry_list]
    # the icons of the folder are sorted by name: BlendImage Blur ColorCorrection RadialBlur Sepia Sharpen
    set want_index 4
    set px ""; set py ""
    for {set y 4} {$y < [winfo height $tl]} {incr y 8} {
        for {set x 4} {$x < [winfo width $tl]} {incr x 8} {
            if {[$tl nearest $x $y] == $want_index} {set px $x; set py $y; break}
        }
        if {$px ne ""} break
    }
    drv_check "the Shader list shows the Filter folder's icon number $want_index" [expr {$px ne ""}] "$px $py"
    drv_drag $tl $px $py $prop 30 30
    settle
    set props [engine "$loc*PROPERTIES GET"]
    drv_check "the drop of a shader plugin created the container's SHADER (SHADER_PLUGIN SET)" [expr {[lsearch -exact $props SHADER] >= 0}] $props
    set shader "$loc*SHADER"
    drv_check "SHADER NAME GET is the dropped plugin" [expr {[engine "$shader*NAME GET"] eq "Sepia"}] [engine "$shader*NAME GET"]
    lassign [open_editor $path SHADER SHADER_EDIT "Shader"] loc2 ed
    set main [drv_var $ed SHADER_EDIT main]
    set des [find_excontrol $main "Desaturation"]; set tone [find_excontrol $main "Tone"]
    drv_check "the generated editor shows the plugin's Desaturation and Tone controls" [expr {$des ne "" && $tone ne ""}] "$des $tone"
    if {$des eq "" || $tone eq ""} return
    drv_log "shader defaults: Desaturation [excontrol_get $des] Tone [excontrol_get $tone] / engine [engine "$shader*SHADER_PLUGIN*Desaturation GET"] [engine "$shader*SHADER_PLUGIN*Tone GET"]"
    drv_check "Desaturation and Tone equal the engine's answers" [expr {[same [excontrol_get $des] [engine "$shader*SHADER_PLUGIN*Desaturation GET"]] && [same [excontrol_get $tone] [engine "$shader*SHADER_PLUGIN*Tone GET"]]}] ""
    type_value $des 70
    settle
    type_value $tone 40
    settle
    drv_check "Desaturation and Tone reached the document" [expr {abs([engine "$shader*SHADER_PLUGIN*Desaturation GET"] - 70) < 0.01 && abs([engine "$shader*SHADER_PLUGIN*Tone GET"] - 40) < 0.01}] "[engine "$shader*SHADER_PLUGIN*Desaturation GET"] [engine "$shader*SHADER_PLUGIN*Tone GET"]"
    expect_field shader.name Sepia
    expect_field shader.param.Desaturation 70
    expect_field shader.param.Tone 40
    expect_field shader.active [engine "$shader*ACTIVE GET"]
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- property copy
# The Scene Tree drags a property: the icon of a property in the container's row is the drag source (`TREE_EDITOR::dd_pack_hlist`: "<PROP> <location of the object>"), dropped on the
# name of another container it becomes `<target>*<PROP> SET <source object>`: the class's operator= decides what is copied (SHADOW_CASTER: everything; PROJECTOR: layer, fovy, show).
proc obj_copy_properties {path} {
    set loc [container_location $::scene_name $path]
    set target "1/1/1"
    set tloc [container_location $::scene_name $target]
    drv_check "target container $target exists" [expr {$tloc ne ""}] $tloc
    set hlist [select_container $path]
    foreach prop {SHADOW_CASTER PROJECTOR} {
        set slot [lsearch [engine "$loc*PROPERTIES GET"] $prop]
        $hlist see $path
        drv_idle
        lassign [entry_point $hlist $path [expr {2 + $slot}]] px py
        set tbbox [$hlist info bbox $target]
        drv_drag $hlist $px $py $hlist [expr {[lindex $tbbox 2] - 6}] [expr {([lindex $tbbox 1] + [lindex $tbbox 3]) / 2}]
        settle
        drv_check "dragging the $prop icon of $path onto $target created the object there (CONTAINER $prop SET <object>)" [expr {[lsearch -exact [engine "$tloc*PROPERTIES GET"] $prop] >= 0}] [engine "$tloc*PROPERTIES GET"]
    }
    set src "$loc*SHADOW_CASTER"; set dst "$tloc*SHADOW_CASTER"
    set bad {}
    foreach f {LAYER LIGHTS ALPHA COLOR AUTO_FADING} {
        if {[engine "$src*$f GET"] ne [engine "$dst*$f GET"]} {lappend bad "$f [engine "$src*$f GET"] / [engine "$dst*$f GET"]"}
    }
    drv_check "SHADOW_CASTER copy: operator= copies layer, lights, alpha, colour and auto fading" [expr {[llength $bad] == 0}] [join $bad "; "]
    set src "$loc*PROJECTOR"; set dst "$tloc*PROJECTOR"
    set bad {}
    foreach f {LAYER FOVY SHOW} {
        if {[engine "$src*$f GET"] ne [engine "$dst*$f GET"]} {lappend bad "$f [engine "$src*$f GET"] / [engine "$dst*$f GET"]"}
    }
    drv_check "PROJECTOR copy: operator= copies layer, fovy and show" [expr {[llength $bad] == 0}] [join $bad "; "]
    foreach f {layer lights alpha auto_fading color} {expect_field shadow_caster.$f [dict get $::obj_expect "$path|shadow_caster.$f"] $target}
    expect_field shadow_caster.active 1 $target
    foreach f {layer fovy show} {expect_field projector.$f [dict get $::obj_expect "$path|projector.$f"] $target}
    expect_field projector.active 1 $target
}

# ---------------------------------------------------------------------------------------------------------------------------------------------------------------- scenario
proc scenario_objects {} {
    press_mode Function
    press_mode Container
    set path "1/1"
    set loc [container_location $::scene_name $path]
    drv_check "container $path exists" [expr {$loc ne ""}] $loc
    set hlist [select_container $path]
    set ce [drv_obj CONTAINER_EDITOR]
    set prop "[drv_var $ce CONTAINER_EDITOR main].prop"
    set pool [drv_obj POOL_EDITOR]
    set misc [drv_var $pool POOL_EDITOR misc_pool]
    drv_check "the Function pool (object icons) and the container editor are on screen" [expr {[shown $misc] && [shown $prop]}] "$misc [shown $misc] $prop [shown $prop]"
    drv_log "properties before: [engine "$loc*PROPERTIES GET"]"
    # ---- create the objects with real drags of the pool icons onto the property list ----
    foreach {type icon} {SHADOW_CASTER row2.shadow_caster SHADOW_RECEIVER row2.shadow_receiver PROJECTOR row2.projector PROJECTION_TARGET row2.projection_target CLIPPER_TARGET row2.clipper_target EXTRUSION row2.extrusion} {
        set w $misc.$icon
        drv_check "pool icon $type exists and is on screen" [shown $w] $w
        drv_drag $w 6 6 $prop 30 30
        settle
        set props [engine "$loc*PROPERTIES GET"]
        drv_check "the drop of the $type icon created the object (CONTAINER $type SET)" [expr {[lsearch -exact $props $type] >= 0}] $props
    }
    drv_shot objects_created
    obj_shadow_caster $path
    obj_shadow_receiver $path
    obj_projector $path
    obj_projection_target $path
    obj_clipper_target $path
    obj_extrusion $path
    obj_shader $path
    obj_copy_properties $path
    # ---- save: the independent A1 parser reads the objects the editors made ----
    drv_check "the UI's Save wrote the scene" [ui_save] $::save_file
    set saved [dump_load $::save_file]
    set bad {}
    dict for {key want_value} $::obj_expect {
        if {![dict exists $saved $key]} {lappend bad "$key missing"; continue}
        set got [dict get $saved $key]
        set ok [expr {[llength $got] == [llength $want_value]}]
        if {$ok} {foreach a $got b $want_value {if {![same $a $b]} {set ok 0}}}
        if {!$ok} {lappend bad "$key file <$got> engine <$want_value>"}
    }
    drv_check "Saved file: [dict size $::obj_expect] object fields read back by the A1 parser equal the engine's answers after the edits" [expr {[llength $bad] == 0}] [join $bad "; "]
    set extra {}
    foreach k [dump_diff $::exp $saved] {if {[string match "1/1|*" $k] == 0 && [string match "1/1/1|*" $k] == 0} {lappend extra $k}}
    drv_check "Saved file: no field outside container $path differs from the pool file" [expr {[llength $extra] == 0}] $extra
    # ---- UI Undo: every drop and every edit is a REMEMBER bracket; undoing them all takes the container back to its properties of the file ----
    set want_props [engine "$loc*PROPERTIES GET"]
    set steps 0
    while {$steps < 90 && [lsearch -exact [engine "$loc*PROPERTIES GET"] SHADOW_CASTER] >= 0} {ui_undo; incr steps}
    set after [engine "$loc*PROPERTIES GET"]
    drv_check "UI Undo ($steps steps) removed the objects again: the container has only TRANSFORMATION" [expr {$after eq "TRANSFORMATION"}] $after
    ui_redo
    set one [engine "$loc*PROPERTIES GET"]
    drv_check "UI Redo brought the oldest step back (a created object)" [expr {$one ne "TRANSFORMATION"}] $one
    ui_undo
}
