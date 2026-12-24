# A6b helpers: an independent reader of a VIZ.cfg (written here from the file format, not from the engine), the Config view and the Archive / Import views of the main window.
# Needs editors_common.tcl, editors_lib.tcl, a6_lib.tcl and a6_helpers.tcl (sourced first). The unit's VIZ.cfg (ARTIST_UNIT_CFG) is read only; the UI's Save writes
# <ARTIST_SAVE_ROOT>\config\VIZ.cfg (the host's scratch configuration), the archives <ARTIST_SAVE_ROOT>\archive.

proc scratch_cfg {} {return [file join $::env(ARTIST_SAVE_ROOT) config VIZ.cfg]}
# the VIZ.cfg the engine runs on (run_proof.ps1 ARTIST_ENGINE_CFG: the caller's configuration directory, else the unit's): the Config view shows it, Save writes its bytes
proc engine_cfg {} {expr {[info exists ::env(ARTIST_ENGINE_CFG)] && $::env(ARTIST_ENGINE_CFG) ne "" ? $::env(ARTIST_ENGINE_CFG) : $::env(ARTIST_UNIT_CFG)}}

# ---- the independent VIZ.cfg reader ---------------------------------------------------------------------------------------------------------------------
# the file as a list of lines (CRLF or LF), sections as {SECTION name} -> {key value}; values are what follows "key = " up to the end of the line
proc cfg_lines {file} {
    set text [read_binary $file]
    return [split [string map [list \r\n \n] $text] \n]
}
# array set via a dict: {SECTION key} -> value (the first occurrence wins, as the engine's readers stop at the first)
proc cfg_read {file} {
    set d [dict create]
    set section ""
    foreach line [cfg_lines $file] {
        if {[regexp {^SECTION (.*)$} $line -> name]} {set section [string trim $name]; continue}
        if {$section eq "" || [string index $line 0] eq "#"} continue
        set eq [string first " = " $line]
        if {$eq < 0} {
            if {[string match "* =" $line]} {set key [string range $line 0 end-2]; set value ""} else continue
        } else {
            set key [string range $line 0 [expr {$eq - 1}]]
            set value [string range $line [expr {$eq + 3}] end]
        }
        if {![dict exists $d [list $section $key]]} {dict set d [list $section $key] $value}
    }
    return $d
}
proc cfg_value {d section key} {
    if {[dict exists $d [list $section $key]]} {return [dict get $d [list $section $key]]}
    return "<none>"
}
# the keys whose value differs between two readings, as {section key old new}
proc cfg_diff {a b} {
    set out {}
    dict for {k v} $a {
        if {![dict exists $b $k]} {lappend out [list {*}$k $v "<missing>"]} elseif {[dict get $b $k] ne $v} {lappend out [list {*}$k $v [dict get $b $k]]}
    }
    dict for {k v} $b {if {![dict exists $a $k]} {lappend out [list {*}$k "<missing>" $v]}}
    return $out
}

# ---- the Config view -------------------------------------------------------------------------------------------------------------------------------------
proc config_view {} {
    set b [app_button CONFIG]
    if {$b eq ""} {return ""}
    click_widget $b
    drv_wait 2500
    return [drv_obj CONFIG]
}
proc config_main {c} {return [drv_var $c CONFIG main]}
proc config_list {c} {
    foreach w [all_descendants [config_main $c]] {if {[winfo class $w] in {TixHList HList}} {return $w}}
    return ""
}
proc config_edit_frame {c} {return "[config_main $c].frame.edit"}
# select a section with a click on its row (the list's browse command opens the editor)
proc config_select {c section} {
    set hl [config_list $c]
    lassign [tree_row_point $hl $section] rx ry
    drv_click $hl $rx $ry
    drv_wait 1200
}
# the widget `rel` below the editor frame
proc cw {c rel} {return "[config_edit_frame $c].$rel"}
# set an entry the way the other scenarios do (editors_common.tcl type_value): focus, replace the text, <Return> (the editors' own binding), then the focus leaves (FocusOut)
proc type_entry {w text {key Return}} {
    focus -force $w
    drv_idle
    $w delete 0 end
    $w insert 0 $text
    event generate $w <$key>
    drv_idle
    # a typing user also releases the key: some editors (clock formats) set their value on <Any-KeyRelease>
    event generate $w <KeyRelease> -keysym $key
    drv_idle
    event generate $w <FocusOut>
    drv_idle
    drv_wait 300
}
