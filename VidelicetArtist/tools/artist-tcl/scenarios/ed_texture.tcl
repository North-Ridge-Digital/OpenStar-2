# Texture editor (main/texture_editor.itk, class TEXTURE_EDIT) on a container with a textured picture: the widgets show the values of `TEXTURE*DATA GET` (= the file's),
# seven edits through the radio buttons and entries reach the document (TEXTURE*MAPPING|ENVIRONMENT|WRAP|QUALITY|POSITION|ROTATION|CENTER SET, TEXTURE::command 00669C60),
# UI Undo / Redo walk them, Save writes them. Not reached (explicit errors, named in docs/ARTIST_EDITORS.md): TEXTURE*INFO GET (the loaded picture's size and memory), the
# picture-dependent COMPRESSION_LOCK GET, dynamic textures.
proc texture_widget_rows {ed path} {
    set rows {}
    foreach {var field} {mapping_var texture.mapping environment_var texture.environment quality_var texture.quality wrap_var texture.wrap optimize_var texture.optimize
                         compression_var texture.compression combine_var texture.combine resolution_function_var texture.effect_type} {
        lappend rows [list $var [set ::TEXTURE_EDIT::${var}($ed)] $path $field]
    }
    foreach {w field} {pos_x texture.pos_x pos_y texture.pos_y rot_x texture.rot_x rot_y texture.rot_y rot_z texture.rot_z scale_x texture.scale_x scale_y texture.scale_y
                       center_x texture.center_x center_y texture.center_y resolution_value texture.effect_value sharpen_value texture.sharpen blend_value texture.blend} {
        lappend rows [list $w [[drv_var $ed TEXTURE_EDIT $w] get] $path $field]
    }
    return $rows
}

proc scenario_texture {path} {
    lassign [open_editor $path TEXTURE TEXTURE_EDIT "Texture"] loc ed
    set tex "$loc*TEXTURE"
    set image [want $path texture.image]
    check_fields "Texture editor" [texture_widget_rows $ed $path]
    # the name label under the icon is the image's name: the last part of the pool location (Pool::Load gives a pool element that name, pool.cpp decompile 00612xxx)
    set label [[drv_var $ed TEXTURE_EDIT image_name] cget -text]
    drv_check "Texture editor shows the image name under the icon" [expr {$label eq [lindex [split $image /] end]}] "<$label> from $image"
    drv_check "Texture editor image location is the file's" [expr {[drv_var $ed TEXTURE_EDIT image_location] eq $image}] "[drv_var $ed TEXTURE_EDIT image_location] / $image"
    set main [drv_var $ed TEXTURE_EDIT main]

    # 1..4: radio buttons
    foreach {var value field cmd} {mapping_var VERTEX texture.mapping MAPPING environment_var DECAL texture.environment ENVIRONMENT wrap_var CLAMP texture.wrap WRAP quality_var LINEAR texture.quality QUALITY} {
        set radio [find_radio $main $var $value]
        drv_check "radio $var=$value exists" [expr {$radio ne ""}] $radio
        if {$radio eq ""} continue
        press $radio
        settle
        drv_check "$cmd radio reached the document" [expr {[engine "$tex*$cmd GET"] eq $value}] [engine "$tex*$cmd GET"]
    }
    # 5..7: numeric entries
    foreach {w value cmd field} {pos_x 0.25 "POSITION*X" texture.pos_x rot_z 30 "ROTATION*Z" texture.rot_z center_x 0.5 "CENTER*X" texture.center_x} {
        type_value [drv_var $ed TEXTURE_EDIT $w] $value
        settle
        drv_check "$w entry reached the document" [expr {abs([engine "$tex*$cmd GET"] - $value) < 0.0001}] [engine "$tex*$cmd GET"]
    }
    drv_shot texture_edited
    set edited [list "$path|texture.mapping" "$path|texture.environment" "$path|texture.wrap" "$path|texture.quality" "$path|texture.pos_x" "$path|texture.rot_z" "$path|texture.center_x"]
    foreach {field new} {texture.mapping VERTEX texture.environment DECAL texture.wrap CLAMP texture.quality LINEAR texture.pos_x 0.25 texture.rot_z 30 texture.center_x 0.5} {
        if {[same [want $path $field] $new]} {set edited [lsearch -all -inline -not -exact $edited "$path|$field"]}
    }
    check_saved "Texture editor" $edited

    for {set i 0} {$i < 7} {incr i} {ui_undo}
    drv_check "UI Undo restored the mapping" [expr {[engine "$tex*MAPPING GET"] eq [want $path texture.mapping]}] [engine "$tex*MAPPING GET"]
    drv_check "UI Undo restored the quality" [expr {[engine "$tex*QUALITY GET"] eq [want $path texture.quality]}] [engine "$tex*QUALITY GET"]
    drv_check "UI Undo restored the centre x" [expr {abs([engine "$tex*CENTER*X GET"] - [want $path texture.center_x]) < 0.0001}] [engine "$tex*CENTER*X GET"]
    # the editor shown is the Texture editor: its widgets follow the undo (CONTAINER_EDITOR::commands TEXTURE recomputes the shown editor)
    check_fields "Texture editor after undo" [texture_widget_rows $ed $path]
    for {set i 0} {$i < 7} {incr i} {ui_redo}
    drv_check "UI Redo brought the wrap back" [expr {[engine "$tex*WRAP GET"] eq "CLAMP"}] [engine "$tex*WRAP GET"]
    for {set i 0} {$i < 7} {incr i} {ui_undo}
}
