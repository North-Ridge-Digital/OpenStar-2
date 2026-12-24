# The two tool windows the main window's Exit button hides behind mouse chords (app_control.itk 315-316): Control + right button maps DEBUG_CONTROL
# (debug_control.itk), the middle button then Alt + middle button maps MAGIC_TOOLS (magic_tools.itk). Needs editors_common.tcl and editors_lib.tcl.

proc ht_exit_button {} {
    set app [drv_obj APP_CONTROL]
    return [drv_var $app APP_CONTROL exit_button]
}
proc ht_press {w spec {mods ""}} {
    set x [expr {[winfo width $w] / 2}]; set y [expr {[winfo height $w] / 2}]
    event generate $w <Enter> -x $x -y $y
    event generate $w <${mods}ButtonPress-$spec> -x $x -y $y
    event generate $w <${mods}ButtonRelease-$spec> -x $x -y $y
    drv_idle
}
proc ht_toggle {root var_part} {
    foreach w [all_descendants $root] {
        if {[winfo class $w] eq "Checkbutton" && [string match "*$var_part*" [$w cget -variable]]} {return $w}
    }
    return ""
}

proc scenario_debug_control {} {
    set exit [ht_exit_button]
    ht_press $exit 3 Control-
    drv_wait 800
    set dc [drv_obj DEBUG_CONTROL]
    set main [drv_var $dc DEBUG_CONTROL main]
    drv_check "Control + right button on Exit maps DEBUG_CONTROL" [winfo ismapped $main] ""
    if {![winfo ismapped $main]} return
    # Performance: the toggle shows MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE and sets it
    set perf [ht_toggle $main perf_button]
    set var [$perf cget -variable]
    set before [engine "MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE GET"]
    drv_check "the Performance toggle shows PERFORMANCE GET ($before)" [expr {[set $var] eq $before}] [set $var]
    click_widget $perf
    drv_wait 500
    set after [engine "MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE GET"]
    drv_check "a click flips PERFORMANCE" [expr {$after ne $before && $after eq [set $var]}] "$before -> $after (toggle [set $var])"
    click_widget $perf
    drv_wait 500
    drv_check "and back" [expr {[engine "MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE GET"] eq $before}] ""
    # HUD and CSCM show RENDERER*HUD GET / RENDERER*CSC GET
    set hud [ht_toggle $main hud_var]
    drv_log "OBSERVED RENDERER*HUD GET `[engine "RENDERER*HUD GET"]`, toggle [set [$hud cget -variable]]; RENDERER*CSC GET `[engine "RENDERER*CSC GET"]`, toggle [set [[ht_toggle $main cscm_var] cget -variable]]"
    drv_shot hidden_debug_control
    click_widget $main.quit
    drv_wait 500
    drv_check "the Exit image closes it" [expr {![winfo ismapped $main]}] ""
}

proc scenario_magic_tools {} {
    set exit [ht_exit_button]
    # the sequence <Button-2><Alt-Button-2>
    ht_press $exit 2
    ht_press $exit 2 Alt-
    drv_wait 800
    set mt [drv_obj MAGIC_TOOLS]
    set main [drv_var $mt MAGIC_TOOLS main]
    drv_check "middle then Alt + middle button on Exit maps MAGIC_TOOLS" [winfo ismapped $main] ""
    if {![winfo ismapped $main]} return
    # the controls show MAGIC*F?, I?, B? (MAGIC_STUFF::command 005DB6F0) and set them
    set fa ""; set ia ""
    foreach w [all_descendants $main] {
        if {[winfo class $w] eq "TixExControl"} {
            if {[$w cget -label] eq "FA"} {set fa $w}
            if {[$w cget -label] eq "IA"} {set ia $w}
        }
    }
    drv_check "the FA and IA controls exist" [expr {$fa ne "" && $ia ne ""}] ""
    if {$fa eq "" || $ia eq ""} return
    drv_check "FA shows MAGIC*FA GET" [same [$fa cget -value] [engine "MAGIC*FA GET"]] "[$fa cget -value] / [engine "MAGIC*FA GET"]"
    type_value $fa 1.25
    drv_wait 400
    drv_check "typing 1.25 into FA sets MAGIC*FA" [same [engine "MAGIC*FA GET"] 1.25] [engine "MAGIC*FA GET"]
    type_value $ia 7
    drv_wait 400
    drv_check "typing 7 into IA sets MAGIC*IA" [expr {[engine "MAGIC*IA GET"] eq "7"}] [engine "MAGIC*IA GET"]
    set ba [ht_toggle $main ":1"]
    foreach w [all_descendants $main] {if {[winfo class $w] eq "Checkbutton" && [$w cget -text] eq "BA"} {set ba $w}}
    click_widget $ba
    drv_wait 400
    drv_check "the BA toggle sets MAGIC*BA" [expr {[engine "MAGIC*BA GET"] eq "1"}] [engine "MAGIC*BA GET"]
    click_widget $ba
    drv_wait 400
    drv_check "and clears it" [expr {[engine "MAGIC*BA GET"] eq "0"}] [engine "MAGIC*BA GET"]
    type_value $fa 0
    type_value $ia 0
    drv_shot hidden_magic_tools
    foreach w [all_descendants $main] {if {[winfo class $w] eq "Button" && ![catch {$w cget -text} t] && $t eq "Dismiss"} {click_widget $w}}
    drv_wait 500
    drv_check "Dismiss closes it" [expr {![winfo ismapped $main]}] ""
}
