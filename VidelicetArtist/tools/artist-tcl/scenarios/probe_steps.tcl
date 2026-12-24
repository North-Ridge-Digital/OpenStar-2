# Bring-up probe (A4a): after the scene opened, select each container whose TREE PATH is in ARTIST_EDIT_PATHS (a Tcl list) and open every property editor of it one by
# one, so that the host's traffic log (--verbose) lists every command each editor sends. Not a test. Sourced by open_edit.tcl through ARTIST_STEPS.
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
source [file join [file dirname [info script]] editors_common.tcl]
foreach path $env(ARTIST_EDIT_PATHS) {
    set loc [container_location $name $path]
    drv_log "probe: container at $path is $loc"
    if {$loc eq ""} continue
    set hlist [select_container $path]
    set properties [drv_ask "$loc*PROPERTIES GET"]
    drv_log "probe: properties <$properties>"
    foreach prop $properties {
        drv_log "probe: ---- opening property $prop of $path"
        open_property $hlist $path $loc $prop
    }
}
drv_finish
