# Alpha editor (main/alpha_editor.itk, class ALPHA_EDIT): ALPHA*ALPHA GET|SET in percent (ALPHA::command 00536580). The widget shows the file's alpha, an edit reaches the document,
# a value above the control's maximum is clamped to 100 by the control itself (-max 100) before it is sent, and while the Alpha editor is the one on screen the UI's Undo / Redo
# update its widget (CONTAINER_EDITOR::commands ALPHA recomputes the shown property only; docs/ARTIST_SCENE_OPEN.md section 5).
proc scenario_alpha {path} {
    lassign [open_editor $path ALPHA ALPHA_EDIT "Alpha"] loc ed
    set a "$loc*ALPHA*ALPHA"
    set control [drv_var $ed ALPHA_EDIT alpha]
    check_fields "Alpha editor" [list [list "alpha" [$control get] $path alpha.alpha]]
    type_value $control 33
    settle
    drv_check "alpha edit reached the document" [expr {abs([engine "$a GET"] - 33.0) < 0.001}] [engine "$a GET"]
    drv_shot alpha_edited
    check_saved "Alpha editor" [list "$path|alpha.alpha"]
    ui_undo
    drv_check "UI Undo restored the alpha" [expr {abs([engine "$a GET"] - [want $path alpha.alpha]) < 0.001}] [engine "$a GET"]
    drv_check "the Alpha editor on screen follows the undo" [expr {abs([$control get] - [want $path alpha.alpha]) < 0.001}] [$control get]
    ui_redo
    drv_check "UI Redo brought the alpha back" [expr {abs([engine "$a GET"] - 33.0) < 0.001}] [engine "$a GET"]
    drv_check "the Alpha editor on screen follows the redo" [expr {abs([$control get] - 33.0) < 0.001}] [$control get]
    # a value above the maximum: the control clamps it to 100 and the clamped value is what is sent (the engine itself refuses a value above 100 with an error)
    type_value $control 120
    settle
    drv_check "120 typed into the control is clamped to 100 by the widget" [expr {abs([engine "$a GET"] - 100.0) < 0.001 && abs([$control get] - 100.0) < 0.001}] "doc [engine "$a GET"] widget [$control get]"
    drv_check "the engine refuses an alpha above 100 itself (ALPHA GET needs value between 0.0 and 100.0)" [string match "*between 0.0 and 100.0*" [engine "$a SET 120"]] [engine "$a SET 120"]
    ui_undo; ui_undo
    drv_check "UI Undo (twice) restored the file's alpha" [expr {abs([engine "$a GET"] - [want $path alpha.alpha]) < 0.001}] [engine "$a GET"]
}
