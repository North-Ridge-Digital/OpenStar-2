# Expert editor (main/expert_editor.itk, class EXPERT_EDIT): EXPERT*BACKSIDE, WIREFRAME, OUTLINE, WIREFRAME_WIDTH, TWOSIDED_LIGHTING, ZBUFFER_DRAW, LINE_ANTIA, DISPLAY_LIST, MIRROR,
# RENDER_MODE, TRANSPARENCY_MODE, SHADE_MODEL GET|SET (EXPERT::command 005C15A0). The draw mode radio (NORMAL / WIREFRAME / OUTLINE) is the pair of flags WIREFRAME and OUTLINE.
# Edits: backside, mirror, render mode, transparency mode, shade model, draw mode, wireframe width, line antialias; undo / redo / save follow.
proc expert_rows {ed path} {
    set rows {}
    foreach {var field} {mirror_var expert.mirror render_mode_var expert.render_mode transp_mode_var expert.transparency_mode shade_model_var expert.shade_model} {
        lappend rows [list $var [set ::EXPERT_EDIT::${var}($ed)] $path $field]
    }
    foreach {var field} {backside_var expert.backside twosided_lighting_var expert.twosided_lighting zbuffer_draw_var expert.zbuffer_draw line_antia_var expert.line_antialias display_list_var expert.display_list} {
        lappend rows [list $var [set ::EXPERT_EDIT::${var}($ed)] $path $field]
    }
    set mode $::EXPERT_EDIT::drawmode_var($ed)
    lappend rows [list "draw mode wireframe flag" [expr {$mode eq "MODE_WIREFRAME"}] $path expert.wireframe]
    lappend rows [list "draw mode outline flag" [expr {$mode eq "MODE_OUTLINE"}] $path expert.outline]
    lappend rows [list "wireframe width" [[drv_var $ed EXPERT_EDIT wireframe_width] get] $path expert.wireframe_width]
    return $rows
}

proc scenario_expert {path} {
    lassign [open_editor $path EXPERT EXPERT_EDIT "Expert"] loc ed
    set ex "$loc*EXPERT"
    set main [drv_var $ed EXPERT_EDIT main]
    check_fields "Expert editor" [expert_rows $ed $path]

    set edited {}
    # backside toggle
    press [drv_var $ed EXPERT_EDIT backside]; settle
    drv_check "backside toggle reached the document" [expr {[engine "$ex*BACKSIDE GET"] == 1 - [want $path expert.backside]}] [engine "$ex*BACKSIDE GET"]
    lappend edited "$path|expert.backside"
    # radios: mirror X, render mode, transparency mode, shade model (a value that differs from the file's)
    foreach {var field values cmd} {mirror_var expert.mirror {MIRROR_X MIRROR_Y} MIRROR render_mode_var expert.render_mode {ADD BLEND} RENDER_MODE
                                   transp_mode_var expert.transparency_mode {HIGH_QUALITY FASTEST} TRANSPARENCY_MODE shade_model_var expert.shade_model {FLAT SMOOTH} SHADE_MODEL} {
        set new [lindex $values 0]
        if {[want $path $field] eq $new} {set new [lindex $values 1]}
        set radio [find_radio $main $var $new]
        drv_check "radio $var=$new exists" [expr {$radio ne ""}] $radio
        if {$radio eq ""} continue
        press $radio; settle
        drv_check "$cmd radio reached the document" [expr {[engine "$ex*$cmd GET"] eq $new}] [engine "$ex*$cmd GET"]
        lappend edited "$path|$field"
    }
    # draw mode wireframe and its width
    set wire [find_radio $main drawmode_var MODE_WIREFRAME]
    press $wire; settle
    drv_check "draw mode wireframe reached the document (WIREFRAME 1, OUTLINE 0)" [expr {[engine "$ex*WIREFRAME GET"] == 1 && [engine "$ex*OUTLINE GET"] == 0}] "[engine "$ex*WIREFRAME GET"] [engine "$ex*OUTLINE GET"]"
    if {[want $path expert.wireframe] != 1} {lappend edited "$path|expert.wireframe"}
    if {[want $path expert.outline] == 1} {lappend edited "$path|expert.outline"}
    type_value [drv_var $ed EXPERT_EDIT wireframe_width] 3
    settle
    drv_check "wireframe width reached the document" [expr {abs([engine "$ex*WIREFRAME_WIDTH GET"] - 3.0) < 0.001}] [engine "$ex*WIREFRAME_WIDTH GET"]
    if {abs([want $path expert.wireframe_width] - 3.0) > 0.0015} {lappend edited "$path|expert.wireframe_width"}
    # line antialias
    press [drv_var $ed EXPERT_EDIT line_antia]; settle
    drv_check "line antialias toggle reached the document" [expr {[engine "$ex*LINE_ANTIA GET"] == 1 - [want $path expert.line_antialias]}] [engine "$ex*LINE_ANTIA GET"]
    lappend edited "$path|expert.line_antialias"
    drv_shot expert_edited
    check_saved "Expert editor" $edited
    set steps 8
    for {set i 0} {$i < $steps} {incr i} {ui_undo}
    drv_check "UI Undo restored the backside flag" [expr {[engine "$ex*BACKSIDE GET"] == [want $path expert.backside]}] [engine "$ex*BACKSIDE GET"]
    drv_check "UI Undo restored the mirror" [expr {[engine "$ex*MIRROR GET"] eq [want $path expert.mirror]}] [engine "$ex*MIRROR GET"]
    drv_check "UI Undo restored the shade model" [expr {[engine "$ex*SHADE_MODEL GET"] eq [want $path expert.shade_model]}] [engine "$ex*SHADE_MODEL GET"]
    drv_check "UI Undo restored the wireframe width" [expr {abs([engine "$ex*WIREFRAME_WIDTH GET"] - [want $path expert.wireframe_width]) < 0.001}] [engine "$ex*WIREFRAME_WIDTH GET"]
    check_fields "Expert editor after undo (it is the editor on screen)" [expert_rows $ed $path]
    for {set i 0} {$i < $steps} {incr i} {ui_redo}
    drv_check "UI Redo brought the line antialias edit back" [expr {[engine "$ex*LINE_ANTIA GET"] == 1 - [want $path expert.line_antialias]}] [engine "$ex*LINE_ANTIA GET"]
    for {set i 0} {$i < $steps} {incr i} {ui_undo}
}
