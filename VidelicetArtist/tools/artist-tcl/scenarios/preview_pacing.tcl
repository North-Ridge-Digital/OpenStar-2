# Preview frame pacing driver (docs/ARTIST_TCL_HOST.md section 13): source through --eval-file after startup.itk (or run_scene.ps1 -Script).
# Opens $env(ARTIST_OPEN_SCENE) in the scene editor the way the Scene database does, starts the scene's stage for $env(ARTIST_PLAY_MS) milliseconds
# (default 12000), stops it and asks the host to write its buffered ARTIST_FRAME_LOG / ARTIST_TIMER_LOG lines (`artist_trace_flush`).
# Nothing is checked here: tools/artist-tcl/measure_preview.ps1 reads the [artist] frame= lines and prints the fps. No synthetic input is sent.
proc preview_note {t} {puts stderr "\[perf\] [clock milliseconds] $t"; flush stderr}
proc preview_run {} {
    set location $::env(ARTIST_OPEN_SCENE)
    set stack [$::objects(app_control) get_editor_stack SCENE]
    set result [$stack open SCENE_EDIT $location]
    preview_note "open <$result>"
    after 3000 preview_start
}
proc preview_start {} {
    set r [$::objects(communication) write_and_wait "$::env(ARTIST_OPEN_SCENE)*STAGE START"]
    preview_note "STAGE START <$r>"
    after [expr {[info exists ::env(ARTIST_PLAY_MS)] ? int($::env(ARTIST_PLAY_MS)) : 12000}] preview_stop
}
proc preview_stop {} {
    set r [$::objects(communication) write_and_wait "$::env(ARTIST_OPEN_SCENE)*STAGE STOP"]
    preview_note "STAGE STOP <$r>"
    after 800 preview_flush
}
proc preview_flush {} {
    catch {artist_trace_flush}
    preview_note "flushed"
    after 100 preview_exit
}
proc preview_exit {} {exit 0}
after 400 preview_run
