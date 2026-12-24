# More generated function editors (see ed_plugin_function.tcl): ControlObject (the plugin most scenes carry), ControlDPObject, Maxsize with its saved values.

# ControlObject (ControlObject.evp PLUGIN_GUI_STATUS 1000ADB0, the data offsets of the static field<T> members set during registration): the lines shown by the values,
# worked out from the decompile
proc fn_expect_ControlObject {path loc} {
    set v [dict create]
    foreach n {trio_loadable advanced use_custom_duration remap} {
        dict set v $n [engine "$loc*FUNCTION*ControlObject*$n GET"]
    }
    set trio [expr {[dict get $v trio_loadable] != 0}]
    set adv [expr {[dict get $v advanced] != 0}]
    set out [dict create]
    foreach n {layer state background cancel_continues} {dict set out $n $trio}
    foreach n {viz_layer use_all_directors} {dict set out $n [expr {!$trio}]}
    dict set out use_custom_duration $adv
    dict set out custom_duration [expr {[dict get $v use_custom_duration] != 0 && $adv}]
    foreach n {script channel entries in result pending_result_chunks namespace remap error} {dict set out $n $adv}
    dict set out map [expr {[dict get $v remap] != 0}]
    return $out
}

proc scenario_function_controlobject {path} {
    set plugin ControlObject
    lassign [fn_open $path $plugin] loc ge main
    if {$loc eq ""} return
    fn_check_values "Function editor (saved values)" $path $plugin $loc $main [fn_expect_ControlObject $path $loc]
    drv_shot fn_controlobject_open
    set adv0 [engine "$loc*FUNCTION*ControlObject*advanced GET"]
    drv_check "Advanced is off in the file" [expr {$adv0 == [want $path function.ControlObject.advanced]}] $adv0
    # Advanced on: the lines of the advanced page appear (script, channel, entries, in, result, ...), then the Use custom duration toggle and its duration
    fn_press_bool $main $plugin advanced "Show advanced"
    drv_check "Advanced reached the document" [expr {[engine "$loc*FUNCTION*ControlObject*advanced GET"] != $adv0}] [engine "$loc*FUNCTION*ControlObject*advanced GET"]
    fn_check_values "Function editor after Advanced" $path $plugin $loc $main [fn_expect_ControlObject $path $loc] engine
    fn_press_bool $main $plugin use_custom_duration "Use custom duration"
    fn_check_values "Function editor after Use custom duration" $path $plugin $loc $main [fn_expect_ControlObject $path $loc] engine
    drv_shot fn_controlobject_edited
    check_saved "Function editor (ControlObject)" [list "$path|function.ControlObject.advanced" "$path|function.ControlObject.use_custom_duration"]
    ui_undo; ui_undo
    drv_check "UI Undo restored Advanced and Use custom duration" [expr {[engine "$loc*FUNCTION*ControlObject*advanced GET"] == $adv0 && [engine "$loc*FUNCTION*ControlObject*use_custom_duration GET"] == [want $path function.ControlObject.use_custom_duration]}] [engine "$loc*FUNCTION*ControlObject*advanced GET"]
    fn_check_values "Function editor after Undo" $path $plugin $loc $main [fn_expect_ControlObject $path $loc]
}
