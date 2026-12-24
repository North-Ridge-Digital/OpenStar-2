# Driver for the original Viz Artist UI running in videlicet-artist: helpers that find the real widgets and press them with `event generate`, and read the
# engine back through the same command path (`$objects(communication) write_and_wait`). Sourced through --eval-file after startup.itk finished; a scenario
# (a proc named in $env(ARTIST_SCENARIO)) runs from the event loop so the UI keeps processing events and the engine keeps running fields.
# Every check prints "[drive] PASS|FAIL <name>: <detail>" to stderr; the run ends with "[drive] SUMMARY pass=<n> fail=<n>" and exits.
global objects
set ::drv_pass 0
set ::drv_fail 0

proc drv_log {text} {puts stderr "\[drive\] $text"}
# Harness runs are silent: Tk's `bell` (XBell -> MessageBeep on Windows, rung by the Tk bindings of entries, listboxes and text on keys they refuse) would play the
# system sound on the desktop's speakers; it is replaced by a log line. The host plays no audio of its own (it never sets EngineOptions::audio_sink).
if {[llength [info commands bell]] && ![llength [info commands ::drv_tk_bell]]} {
    rename bell ::drv_tk_bell
    proc bell {args} {drv_log "OBSERVED bell (silenced) $args"}
}
if {[info exists ::env(ARTIST_HEARTBEAT)]} {
    proc drv_beat {} {drv_log "tcl-beat"; after 4000 drv_beat}
    after 4000 drv_beat
}

proc drv_check {name ok {detail ""}} {
    if {$ok} {incr ::drv_pass; drv_log "PASS $name: $detail"} else {incr ::drv_fail; drv_log "FAIL $name: $detail"}
    return $ok
}

# Foreign input: the sessions press widgets with `event generate`, but the UI's windows cover the screen, so a user's real click or key can land in them
# (back_sd 68 / 69 on 2026-12-18: a tree click from outside the driver selected another container in the middle of the Undo walk). Every 250 ms the driver reads
# the host's count of real button / key presses that reached the UI thread (`artist_input presses`, thread-local Win32 hooks: `event generate` makes none) and
# logs those it did not send itself through SendInput (artist_input is wrapped below); drv_finish counts them. Pointer movement and input into other programs
# do not count (the desktop's idle time, `artist_input idle`, is only reported in the summary).
set ::drv_foreign 0
set ::drv_own_input_ms 0
set ::drv_presses 0
if {[llength [info commands artist_input]] && ![catch {artist_input presses} ::drv_presses_answer]} {
    set ::drv_presses [lindex $::drv_presses_answer 0]
    set ::drv_start_idle [artist_input idle]
    set ::drv_start_ms [clock milliseconds]
    rename artist_input ::drv_raw_input
    proc artist_input {args} {
        if {[lindex $args 0] in {move button key}} {set ::drv_own_input_ms [clock milliseconds]}
        set r [::drv_raw_input {*}$args]
        if {[lindex $args 0] in {move button key}} {set ::drv_own_input_ms [clock milliseconds]}
        return $r
    }
    proc drv_watch_input {} {
        if {![catch {::drv_raw_input presses} answer]} {
            lassign $answer count ago
            if {$count > $::drv_presses} {
                set at [expr {[clock milliseconds] - $ago}]
                # a press of this driver's SendInput arrives a few ms after the call: 400 ms of margin
                if {$at > $::drv_own_input_ms + 400} {
                    incr ::drv_foreign [expr {$count - $::drv_presses}]
                    drv_log "OBSERVED foreign click or key press in the UI (not sent by the driver), $ago ms ago: checks after this may be disturbed"
                }
                set ::drv_presses $count
            }
        }
        after 250 drv_watch_input
    }
    after 250 drv_watch_input
}

# the engine, asked through the UI's own communication object (a numbered command, answered text returned)
proc drv_ask {command} {
    global objects
    return [$objects(communication) write_and_wait $command]
}

# the first live [incr Tcl] object of a class, and one of its (private) variables
proc drv_obj {class} {
    set found [itcl::find objects -class $class]
    if {[llength $found] == 0} {return ""}
    return [lindex $found 0]
}
proc drv_var {obj class name} {
    set value [$obj info variable ::${class}::${name} -value]
    # [incr Tcl] `#auto` names are relative to the namespace the object was made in; give the fully qualified command when the value is a live object
    if {[string length $value] > 0 && [llength $value] == 1 && [string first : $value] == -1} {
        foreach o [itcl::find objects] {
            if {[namespace tail $o] eq $value} {return $o}
        }
    }
    return $value
}

# let the UI and the engine run for a while (the event loop pumps the engine through its timer)
proc drv_wait {ms} {
    set ::drv_wait_done 0
    after $ms {set ::drv_wait_done 1}
    vwait ::drv_wait_done
}
proc drv_idle {} {update idletasks; update}

# wait until `script` (a boolean expression) holds, at most `ms`
proc drv_until {script ms} {
    set end [expr {[clock milliseconds] + $ms}]
    while {[clock milliseconds] < $end} {
        if {[uplevel #0 [list expr $script]]} {return 1}
        drv_wait 50
    }
    return 0
}

# press a mouse button on a widget at x y (Tk event generate: the same binding path as a real click)
proc drv_click {w x y {button 1} {double 0}} {
    # `event generate` does not take the Double modifier: a double click is two press/release pairs with time stamps inside the double click interval
    set t [expr {[clock milliseconds] & 0x7FFFFFFF}]
    event generate $w <Enter> -x $x -y $y -time $t
    event generate $w <Motion> -x $x -y $y -time [incr t 2]
    event generate $w <ButtonPress-$button> -x $x -y $y -time [incr t 10]
    event generate $w <ButtonRelease-$button> -x $x -y $y -time [incr t 40]
    if {$double} {
        event generate $w <ButtonPress-$button> -x $x -y $y -time [incr t 60]
        event generate $w <ButtonRelease-$button> -x $x -y $y -time [incr t 40]
    }
    drv_idle
}

# screenshots of this process's windows through tools/artist-tcl/screenshot.ps1 (PrintWindow needs this thread to pump messages: the PowerShell script runs in
# the background while the event loop keeps going)
proc drv_shot {name} {
    if {![info exists ::env(ARTIST_RUN_DIR)] || ![info exists ::env(ARTIST_TOOLS_DIR)]} {return}
    set dir $::env(ARTIST_RUN_DIR)
    file delete -force [file join $dir ${name}_screen.png]
    exec powershell -NoProfile -ExecutionPolicy Bypass -File [file join $::env(ARTIST_TOOLS_DIR) screenshot.ps1] -ProcessId [pid] -OutDir $dir -Name $name -ScreenOnly > NUL 2> NUL &
    set png [file join $dir ${name}_screen.png]
    drv_until "\[file exists {$png}\]" 40000
    drv_wait 1500
    drv_log "screenshot $name saved"
}

proc drv_finish {} {
    if {[info exists ::drv_start_ms] && ![catch {::drv_raw_input idle} idle]} {
        set run [expr {[clock milliseconds] - $::drv_start_ms}]
        drv_log "OBSERVED desktop input: idle [expr {$::drv_start_idle / 1000}] s at the start, [expr {$idle / 1000}] s at the end of a [expr {$run / 1000}] s session ([expr {$idle >= $run ? "none during the session" : "input during the session (any program)"}]); foreign presses in the UI: $::drv_foreign"
    }
    drv_log "SUMMARY pass=$::drv_pass fail=$::drv_fail"
    exit [expr {$::drv_fail > 0 ? 1 : 0}]
}

if {[info exists ::env(ARTIST_SCENARIO_FILE)]} {
    if {[catch {source $::env(ARTIST_SCENARIO_FILE)} err opts]} {
        drv_check "scenario ran to its end" 0 $err
        drv_log "errorInfo: [dict get $opts -errorinfo]"
        drv_finish
    }
}
