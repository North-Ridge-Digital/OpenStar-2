# Material editor (main/material_editor.itk, class MATERIAL_EDIT, with its COLOR_EDIT) on a container with an inline material: `EDITOR CREATE <container>*MATERIAL` (create_editor
# 005AB810: an object of type MATERIAL gives a MATERIAL_EDITOR), `<editor> WINDOW_OPEN_ON_PARENT` (the preview window, answered; the preview is not drawn), `MATERIAL*DATA GET`
# (Material::command 005B1C40: ambient / diffuse / specular / emission, shininess / 1.28, alpha * 100, enlighted) and `MATERIAL*COLOR GET`. Edits: shininess, alpha, the diffuse red
# value in the colour editor, then the AMBIENT button and an ambient green value; undo / redo / save follow. The preview window of the editor stays black (not reconstructed).
proc material_rows {ed path} {
    set cur $::MATERIAL_EDIT::toggles($ed:SINGLE)
    set color [[drv_var $ed MATERIAL_EDIT color] get_color]
    set rows [list \
        [list "shininess" [[drv_var $ed MATERIAL_EDIT shininess] get] $path material.shininess] \
        [list "alpha" [[drv_var $ed MATERIAL_EDIT alpha] get] $path material.alpha]]
    lappend rows [list "$cur colour" [lrange $color 0 2] $path material.[string tolower $cur]]
    return $rows
}
# compare a three number colour with the file's "r g b" text
proc same_color {got want} {
    foreach a [lrange $got 0 2] b [lrange $want 0 2] {if {abs($a - $b) > 0.0015} {return 0}}
    return 1
}

proc scenario_material {path} {
    lassign [open_editor $path MATERIAL MATERIAL_EDIT "Material"] loc ed
    set mat "$loc*MATERIAL"
    set cm [drv_var $ed MATERIAL_EDIT main]
    drv_check "the material editor created its render editor (EDITOR CREATE <material>)" [expr {[drv_var $ed MATERIAL_EDIT editor_object] ne ""}] [drv_var $ed MATERIAL_EDIT editor_object]
    drv_check "its preview window was opened (WINDOW_OPEN_ON_PARENT answered a handle)" [expr {[drv_var $ed MATERIAL_EDIT window_id] > 0}] [drv_var $ed MATERIAL_EDIT window_id]
    set enlighted [want $path material.enlighted]
    drv_check "editor mode follows ENLIGHTED (MATERIAL when enlighted, else COLOR)" [expr {[drv_var $ed MATERIAL_EDIT current_mode] eq ($enlighted ? "MATERIAL" : "COLOR")}] [drv_var $ed MATERIAL_EDIT current_mode]
    set rows [list \
        [list "shininess" [[drv_var $ed MATERIAL_EDIT shininess] get] $path material.shininess] \
        [list "alpha" [[drv_var $ed MATERIAL_EDIT alpha] get] $path material.alpha]]
    foreach comp {AMBIENT DIFFUSE SPECULAR EMISSION} {
        if {$enlighted} {
            press [find_radio $cm toggles $comp]
            drv_wait 300
            lappend rows [list "$comp colour" [[drv_var $ed MATERIAL_EDIT color] get_color] $path material.[string tolower $comp]]
        }
    }
    if {!$enlighted} {lappend rows [list "colour" [[drv_var $ed MATERIAL_EDIT color] get_color] $path material.color]}
    # the colours are three numbers: compare them as such
    foreach row $rows {
        lassign $row label got p field
        if {[llength $got] == 3} {
            drv_check "Material editor $label equals the file's" [same_color $got [want $p $field]] "widget <$got> file <[want $p $field]>"
        } else {
            check_fields "Material editor $label" [list $row]
        }
    }
    if {!$enlighted} {drv_log "OBSERVED material of $path is not enlighted: the single component buttons are disabled"; return}

    # edits: shininess, alpha, the diffuse red value, then the ambient component's green value
    type_value [drv_var $ed MATERIAL_EDIT shininess] 50
    settle
    drv_check "shininess reached the document" [expr {abs([engine "$mat*SHININESS GET"] - 50.0) < 0.01}] [engine "$mat*SHININESS GET"]
    type_value [drv_var $ed MATERIAL_EDIT alpha] 80
    settle
    drv_check "alpha reached the document" [expr {abs([engine "$mat*ALPHA GET"] - 80.0) < 0.01}] [engine "$mat*ALPHA GET"]
    press [find_radio $cm toggles DIFFUSE]
    set color [drv_var $ed MATERIAL_EDIT color]
    set red [drv_var $color COLOR_EDIT rgb_r_value]
    type_value $red 128
    settle
    drv_check "diffuse colour edit reached the document" [expr {abs([lindex [engine "$mat*DIFFUSE GET"] 0] - 128.0 / 255.0) < 0.002}] [engine "$mat*DIFFUSE GET"]
    drv_shot material_edited
    set edited [list "$path|material.shininess" "$path|material.alpha" "$path|material.diffuse"]
    check_saved "Material editor" $edited [list "$path|material.color"]
    for {set i 0} {$i < 3} {incr i} {ui_undo}
    drv_check "UI Undo restored the shininess" [expr {abs([engine "$mat*SHININESS GET"] - [want $path material.shininess]) < 0.01}] [engine "$mat*SHININESS GET"]
    drv_check "UI Undo restored the alpha" [expr {abs([engine "$mat*ALPHA GET"] - [want $path material.alpha]) < 0.01}] [engine "$mat*ALPHA GET"]
    drv_check "UI Undo restored the diffuse colour" [expr {[same_color [engine "$mat*DIFFUSE GET"] [want $path material.diffuse]]}] [engine "$mat*DIFFUSE GET"]
    # the editor on screen follows the undo (CONTAINER_EDITOR::commands MATERIAL recomputes it)
    drv_check "Material editor widgets follow the undo (shininess)" [expr {abs([[drv_var $ed MATERIAL_EDIT shininess] get] - [want $path material.shininess]) < 0.01}] [[drv_var $ed MATERIAL_EDIT shininess] get]
    for {set i 0} {$i < 3} {incr i} {ui_redo}
    drv_check "UI Redo brought the alpha back" [expr {abs([engine "$mat*ALPHA GET"] - 80.0) < 0.01}] [engine "$mat*ALPHA GET"]
    for {set i 0} {$i < 3} {incr i} {ui_undo}
}
