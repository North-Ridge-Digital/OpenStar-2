# Key editor (main/key_editor.itk, class KEY_EDIT) on the container at tree path `path`: the widgets show the file's values, four edits through the widgets reach the
# document, UI Undo / Redo walk them, Save writes them and the A1 parser reads them back. Commands: KEY*DRAW_RGB|DRAW_KEY|AUTOMATIC_ALPHA|AAKO|ALPHA|RENDER_MODE GET|SET
# (KEY::command 005AF6D0, `ADD|BLEND|REV_SUBTRACT|SUBTRACT` of the four radio buttons).
proc key_widget_rows {ed path} {
    set alpha [drv_var $ed KEY_EDIT alpha]
    set auto $::KEY_EDIT::automatic_alpha_var($ed)
    return [list \
        [list "Draw RGB" $::KEY_EDIT::draw_rgb_var($ed) $path key.draw_rgb] \
        [list "Draw Key" $::KEY_EDIT::draw_key_var($ed) $path key.draw_key] \
        [list "Automatic Alpha" $auto $path key.automatic_alpha] \
        [list "Alpha" [$alpha get] $path key.alpha] \
        [list "Alpha as Key only" $::KEY_EDIT::aako_var($ed) $path key.aako] \
        [list "Render Mode" $::KEY_EDIT::render_mode_var($ed) $path key.render_mode]]
}

proc scenario_key {path} {
    lassign [open_editor $path KEY KEY_EDIT "Key"] loc ed
    check_fields "Key editor" [key_widget_rows $ed $path]
    set main [drv_var $ed KEY_EDIT main]
    set before_rgb [want $path key.draw_rgb]

    # edit 1: the Draw RGB toggle
    press [drv_var $ed KEY_EDIT draw_rgb]
    settle
    drv_check "Draw RGB toggle reached the document" [expr {[engine "$loc*KEY*DRAW_RGB GET"] eq (1 - $before_rgb)}] [engine "$loc*KEY*DRAW_RGB GET"]
    drv_check "Draw RGB toggle shows its new state" [expr {[[drv_var $ed KEY_EDIT draw_rgb] cget -text] eq ((1 - $before_rgb) ? "On" : "Off")}] [[drv_var $ed KEY_EDIT draw_rgb] cget -text]

    # edit 2: Automatic Alpha off (the alpha field is disabled while it is on), then the alpha value
    if {[engine "$loc*KEY*AUTOMATIC_ALPHA GET"] == 1} {
        press [drv_var $ed KEY_EDIT automatic_alpha]
        settle
    }
    drv_check "Automatic Alpha is off" [expr {[engine "$loc*KEY*AUTOMATIC_ALPHA GET"] == 0}] [engine "$loc*KEY*AUTOMATIC_ALPHA GET"]
    set alpha [drv_var $ed KEY_EDIT alpha]
    type_value $alpha 55
    settle
    drv_check "Alpha edit reached the document" [expr {abs([engine "$loc*KEY*ALPHA GET"] - 55.0) < 0.001}] [engine "$loc*KEY*ALPHA GET"]

    # edit 3: the render mode radio button "Add"
    press "$main.line5.add"
    settle
    drv_check "Render mode radio reached the document" [expr {[engine "$loc*KEY*RENDER_MODE GET"] eq "ADD"}] [engine "$loc*KEY*RENDER_MODE GET"]

    # edit 4: Alpha as Key only
    set before_aako [want $path key.aako]
    press [drv_var $ed KEY_EDIT aako]
    settle
    drv_check "Alpha as Key only reached the document" [expr {[engine "$loc*KEY*AAKO GET"] eq (1 - $before_aako)}] [engine "$loc*KEY*AAKO GET"]
    drv_shot key_edited

    set edited [list "$path|key.draw_rgb" "$path|key.alpha" "$path|key.render_mode" "$path|key.aako"]
    if {[want $path key.automatic_alpha] == 1} {lappend edited "$path|key.automatic_alpha"}
    # a render mode that already was ADD, or an alpha that already was 55, would not differ: drop those from the expectation
    if {[want $path key.render_mode] eq "ADD"} {set edited [lsearch -all -inline -not -exact $edited "$path|key.render_mode"]}
    if {abs([want $path key.alpha] - 55.0) < 0.0015} {set edited [lsearch -all -inline -not -exact $edited "$path|key.alpha"]}
    check_saved "Key editor" $edited

    # undo the four (five) edits with the UI's Undo button, the document and the shown editor return to the file's values; redo brings them back
    set undos 4
    if {[want $path key.automatic_alpha] == 1} {incr undos}
    for {set i 0} {$i < $undos} {incr i} {ui_undo}
    drv_check "UI Undo restored Draw RGB" [expr {[engine "$loc*KEY*DRAW_RGB GET"] eq [want $path key.draw_rgb]}] [engine "$loc*KEY*DRAW_RGB GET"]
    drv_check "UI Undo restored the render mode" [expr {[engine "$loc*KEY*RENDER_MODE GET"] eq [want $path key.render_mode]}] [engine "$loc*KEY*RENDER_MODE GET"]
    drv_check "UI Undo restored the alpha" [expr {abs([engine "$loc*KEY*ALPHA GET"] - [want $path key.alpha]) < 0.0015}] [engine "$loc*KEY*ALPHA GET"]
    drv_check "UI Undo restored Alpha as Key only" [expr {[engine "$loc*KEY*AAKO GET"] eq [want $path key.aako]}] [engine "$loc*KEY*AAKO GET"]
    drv_check "UI Undo restored Automatic Alpha" [expr {[engine "$loc*KEY*AUTOMATIC_ALPHA GET"] eq [want $path key.automatic_alpha]}] [engine "$loc*KEY*AUTOMATIC_ALPHA GET"]
    check_fields "Key editor after undo" [key_widget_rows $ed $path]
    for {set i 0} {$i < $undos} {incr i} {ui_redo}
    drv_check "UI Redo brought the render mode back" [expr {[engine "$loc*KEY*RENDER_MODE GET"] eq "ADD"}] [engine "$loc*KEY*RENDER_MODE GET"]
    drv_check "UI Redo brought the alpha back" [expr {abs([engine "$loc*KEY*ALPHA GET"] - 55.0) < 0.001}] [engine "$loc*KEY*ALPHA GET"]
    # undo again so that the next scenario starts from the file's state
    for {set i 0} {$i < $undos} {incr i} {ui_undo}
}
