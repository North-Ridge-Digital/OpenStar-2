# Text editor (main/text_editor.itk, class TEXT_EDIT inside GEOMETRY_EDIT) on a container with a text geometry: GEOMETRY_EDIT asks `GEOM*<n>*TYPE GET` (GEOMETRY::get_type_name
# 004B0B10) to choose the TEXT editor, TEXT_EDIT reads GUI_TEXT, FONT, DIRECTION, ORIENTATION, VERTICAL_ORIENTATION, CHAR, STYLE / DETAIL, QUALITY, SHARPEN, LOD*SCALE and the
# members of the tab on show (KERNING / SHADOW / BOX); its constructor needs `CLOCK GET` (CLOCKPOOL::command 005435C0) and `MAIN*CONFIGURATION*CLOCK_FORMAT*<n> GET` (CONFIGURATION_DATA
# 00566C00) to build the CLOCK tab. Edits: the justification, the quality, the kerning on the KERNING tab, the shadow on the SHADOW tab (five undo steps), then a character typed
# into the text field (PROPERTY*TEXTCHANGED, GUI_TEXT SET; the original UI makes no undo step for typing). Not reconstructed (explicit errors): the CLOCK tab's own commands
# (CLOCK*...), GLYPH / IME, per character properties.
proc text_rows {te path} {
    set tf [drv_var $te TEXT_EDIT text_field]
    set rows {}
    lappend rows [list "text" [string trimright [$tf get 1.0 end-1c] "\n"] $path text.text]
    lappend rows [list "font" [drv_var $te TEXT_EDIT font_location] $path text.font]
    lappend rows [list "direction" $::TEXT_EDIT::direction_var($te) $path text.direction]
    lappend rows [list "justification" $::TEXT_EDIT::justification_var($te) $path text.orientation]
    lappend rows [list "vertical justification" $::TEXT_EDIT::v_justification_var($te) $path text.v_orientation]
    lappend rows [list "quality" $::TEXT_EDIT::quality_var($te) $path text.quality]
    lappend rows [list "sharpen" [[drv_var $te TEXT_EDIT sharpen] get] $path text.sharpen]
    lappend rows [list "lod scale" [[drv_var $te TEXT_EDIT lod_scale] get] $path geometry.lod_scale]
    set style [want $path text.style]
    lappend rows [list "style / detail" $::TEXT_EDIT::detail_var($te) $path [expr {$style eq "NONE" ? "geometry.detail" : "text.style"}]]
    return $rows
}
proc text_rows_kerning {te path} {
    return [list \
        [list "kerning" [[drv_var $te TEXT_EDIT kerning] get] $path text.kerning] \
        [list "line spacing" [[drv_var $te TEXT_EDIT line_spacing] get] $path text.line_spacing] \
        [list "word spacing" [[drv_var $te TEXT_EDIT word_spacing] get] $path text.word_spacing] \
        [list "fixed kerning" [button_var [find_check [drv_var $te TEXT_EDIT main] "Fixed"]] $path text.usefixed]]
}
proc text_rows_shadow {te path} {
    return [list \
        [list "use shadow" [button_var [find_check [drv_var $te TEXT_EDIT main] "Use Shadow"]] $path text.drop_shadow] \
        [list "soft shadow" [button_var [find_check [drv_var $te TEXT_EDIT main] "Soft Shadow"]] $path text.soft_shadow] \
        [list "soft level" $::TEXT_EDIT::soft_shadow_level_var($te) $path text.soft_shadow_level] \
        [list "shadow direction" [[drv_var $te TEXT_EDIT shadow_direction] get] $path text.drop_shadow_direction] \
        [list "shadow distance" [[drv_var $te TEXT_EDIT shadow_distance] get] $path text.drop_shadow_distance] \
        [list "shadow z offset" [[drv_var $te TEXT_EDIT shadow_offset] get] $path text.drop_shadow_z_offset] \
        [list "shadow material alpha" [[drv_var $te TEXT_EDIT shadow_alpha] get] $path text.material.alpha]]
}

proc scenario_text {path} {
    lassign [open_editor $path GEOM GEOMETRY_EDIT "Geometry"] loc ge
    set te [drv_obj TEXT_EDIT]
    drv_check "the Text editor is the one shown by the Geometry editor (TYPE GET = TEXT)" [expr {$te ne "" && [winfo ismapped [drv_var $te TEXT_EDIT main]]}] "$te"
    set main [drv_var $te TEXT_EDIT main]
    set tf [drv_var $te TEXT_EDIT text_field]
    check_fields "Text editor (font tab)" [text_rows $te $path]
    set name [lindex [split [want $path text.font] /] end]
    drv_check "font name under the icon" [expr {[[drv_var $te TEXT_EDIT font_name] cget -text] eq $name}] "<[[drv_var $te TEXT_EDIT font_name] cget -text]> / $name"
    set geom "GEOM*[string range $loc [expr {[string last # $loc] + 1}] end]"
    set orig_text [engine "$geom*TEXT GET"]

    # edits 1..5 (each is one undo step in the original UI: undo_remember in text_editor.itk): justification, quality, kerning, shadow distance and shadow use
    press [find_radio $main justification_var RIGHT]; settle
    drv_check "justification RIGHT reached the document" [expr {[engine "$geom*ORIENTATION GET"] eq "RIGHT"}] [engine "$geom*ORIENTATION GET"]
    set q [expr {[want $path text.quality] eq "HIGH" ? "NORMAL" : "HIGH"}]
    press [find_radio $main quality_var $q]; settle
    drv_check "quality radio reached the document" [expr {[engine "$geom*QUALITY GET"] eq $q}] [engine "$geom*QUALITY GET"]
    press [find_radio $main data_var KERNING]; drv_wait 800
    check_fields "Text editor (kerning tab)" [text_rows_kerning $te $path]
    type_value [drv_var $te TEXT_EDIT kerning] 1.5
    settle
    drv_check "kerning reached the document" [expr {abs([engine "$geom*KERNING GET"] - 1.5) < 0.0001}] [engine "$geom*KERNING GET"]
    press [find_radio $main data_var SHADOW]; drv_wait 800
    check_fields "Text editor (shadow tab)" [text_rows_shadow $te $path]
    # the distance field is disabled while the shadow is off: switch it on first when the file has it off, off last when the file has it on
    set shadow_on [want $path text.drop_shadow]
    if {!$shadow_on} {press [find_check $main "Use Shadow"]; settle}
    type_value [drv_var $te TEXT_EDIT shadow_distance] 12
    settle
    drv_check "shadow distance reached the document" [expr {abs([engine "$geom*DROP_SHADOW*DISTANCE GET"] - 12) < 0.0001}] [engine "$geom*DROP_SHADOW*DISTANCE GET"]
    if {$shadow_on} {press [find_check $main "Use Shadow"]; settle}
    drv_check "shadow toggle reached the document" [expr {[engine "$geom*DROP_SHADOW GET"] == 1 - $shadow_on}] [engine "$geom*DROP_SHADOW GET"]
    drv_shot text_edited
    set edited [list "$path|text.orientation" "$path|text.quality" "$path|text.kerning" "$path|text.drop_shadow" "$path|text.drop_shadow_distance"]
    if {[same [want $path text.orientation] RIGHT]} {set edited [lsearch -all -inline -not -exact $edited "$path|text.orientation"]}
    if {[same [want $path text.kerning] 1.5]} {set edited [lsearch -all -inline -not -exact $edited "$path|text.kerning"]}
    if {[same [want $path text.drop_shadow_distance] 12]} {set edited [lsearch -all -inline -not -exact $edited "$path|text.drop_shadow_distance"]}
    check_saved "Text editor" $edited

    # undo the five steps with the UI (the Text editor's object is `GEOM*<n>`: UNDO answers {GEOM <container>*GEOM}, which makes the editors of the container recompute)
    for {set i 0} {$i < 5} {incr i} {ui_undo}
    drv_check "UI Undo restored the justification" [expr {[engine "$geom*ORIENTATION GET"] eq [want $path text.orientation]}] [engine "$geom*ORIENTATION GET"]
    drv_check "UI Undo restored the quality" [expr {[engine "$geom*QUALITY GET"] eq [want $path text.quality]}] [engine "$geom*QUALITY GET"]
    drv_check "UI Undo restored the kerning" [expr {abs([engine "$geom*KERNING GET"] - [want $path text.kerning]) < 0.0001}] [engine "$geom*KERNING GET"]
    drv_check "UI Undo restored the shadow distance" [expr {abs([engine "$geom*DROP_SHADOW*DISTANCE GET"] - [want $path text.drop_shadow_distance]) < 0.0001}] [engine "$geom*DROP_SHADOW*DISTANCE GET"]
    drv_check "UI Undo restored the shadow use" [expr {[engine "$geom*DROP_SHADOW GET"] == [want $path text.drop_shadow]}] [engine "$geom*DROP_SHADOW GET"]
    # the Text editor on screen follows the undo
    check_fields "Text editor after undo (shadow tab shown)" [concat [text_rows $te $path] [text_rows_shadow $te $path]]
    press [find_radio $main data_var KERNING]; drv_wait 800
    check_fields "Text editor after undo (kerning tab)" [text_rows_kerning $te $path]
    for {set i 0} {$i < 5} {incr i} {ui_redo}
    drv_check "UI Redo brought the justification back" [expr {[engine "$geom*ORIENTATION GET"] eq "RIGHT"}] [engine "$geom*ORIENTATION GET"]
    drv_check "UI Redo brought the kerning back" [expr {abs([engine "$geom*KERNING GET"] - 1.5) < 0.0001}] [engine "$geom*KERNING GET"]
    for {set i 0} {$i < 5} {incr i} {ui_undo}
    press [find_radio $main data_var FONT]; drv_wait 800

    # the text: a character typed at the start of the text field (KeyPress inserts it, KeyRelease runs after_text_changed: PROPERTY*...*TEXTCHANGED, GUI_TEXT SET). The original
    # UI makes no undo step for typing (text_editor.itk has no undo_remember on this path), so it is checked with Save and put back with BackSpace
    focus -force $tf
    $tf mark set insert 1.0
    event generate $tf <KeyPress> -keysym x
    event generate $tf <KeyRelease> -keysym x
    drv_idle
    settle
    drv_check "typed character reached the document (TEXT GET)" [expr {[engine "$geom*TEXT GET"] eq "x[string trimright $orig_text \n]"}] "<[engine "$geom*TEXT GET"]> from <$orig_text>"
    check_saved "Text editor (typed text)" [list "$path|text.text"]
    $tf mark set insert 1.1
    event generate $tf <KeyPress> -keysym BackSpace
    event generate $tf <KeyRelease> -keysym BackSpace
    drv_idle
    settle
    drv_check "BackSpace put the text back" [expr {[engine "$geom*TEXT GET"] eq $orig_text}] "<[engine "$geom*TEXT GET"]>"
}

# A text with per character properties (the file's GEOM_TEXT has a non-default property list): the editor fills from the file as usual; typing a character is refused by the engine
# with an explicit "not reconstructed" error (GEOM_TEXT::text_changed_for_properties / init_props), so the document keeps the text
proc scenario_text_with_properties {path} {
    lassign [open_editor $path GEOM GEOMETRY_EDIT "Geometry"] loc ge
    set te [drv_obj TEXT_EDIT]
    set tf [drv_var $te TEXT_EDIT text_field]
    check_fields "Text editor (text with properties)" [text_rows $te $path]
    set geom "GEOM*[string range $loc [expr {[string last # $loc] + 1}] end]"
    set orig_text [engine "$geom*TEXT GET"]
    drv_check "the file's text has per character properties" [expr {[want $path text.properties] > 0}] [want $path text.properties]
    focus -force $tf
    $tf mark set insert 1.0
    event generate $tf <KeyPress> -keysym x
    event generate $tf <KeyRelease> -keysym x
    drv_idle
    settle
    set answer [engine "$geom*GUI_TEXT SET x$orig_text"]
    drv_check "GUI_TEXT SET of a text with properties is an explicit error" [string match "*per character properties*" $answer] $answer
    drv_check "the document keeps the text" [expr {[engine "$geom*TEXT GET"] eq $orig_text}] "<[engine "$geom*TEXT GET"]>"
    # the widget shows the typed character (the UI does not know), but the engine's text is unchanged: put the field back
    $tf delete 1.0 end
    $tf insert 1.0 $orig_text
}
