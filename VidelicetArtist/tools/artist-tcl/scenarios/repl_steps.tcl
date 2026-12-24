# Bring-up aid (A4a): after the scene opened, evaluate Tcl files that appear in $env(ARTIST_REPL) (cmd.tcl -> out.txt) until quit.txt appears, so that widgets and
# variables of the live UI can be inspected without a restart. Not a test. Sourced by open_edit.tcl through ARTIST_STEPS.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2000
source [file join [file dirname [info script]] editors_common.tcl]
set repl $env(ARTIST_REPL)
file mkdir $repl
file delete -force [file join $repl quit.txt] [file join $repl cmd.tcl] [file join $repl out.txt]
drv_log "repl ready in $repl"
set out [open [file join $repl ready.txt] w]; puts $out ready; close $out
while {![file exists [file join $repl quit.txt]]} {
    set cmd [file join $repl cmd.tcl]
    if {[file exists $cmd]} {
        set f [open $cmd r]; set body [read $f]; close $f
        file delete -force $cmd
        set code [catch {uplevel #0 $body} result opts]
        if {$code == 2} {set code 0}  ;# `return` in the sent script
        set f [open [file join $repl out.tmp] w]
        puts $f "code=$code"
        puts $f $result
        if {$code} {puts $f [dict get $opts -errorinfo]}
        close $f
        file rename -force [file join $repl out.tmp] [file join $repl out.txt]
    }
    drv_wait 150
}
drv_finish
