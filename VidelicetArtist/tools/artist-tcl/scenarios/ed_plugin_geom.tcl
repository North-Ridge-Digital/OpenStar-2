# Geometry editor for a plugin geometry (main/geometry_editor.itk GEOMETRY_EDIT -> main/generate_edit.itk GENERATE_EDIT, the editor generated from the plugin's registration): the
# Geometry editor asks `GEOM*<n>*TYPE GET` (the plugin's name, GEOMETRY::get_type_name 004B0B10), the generated editor asks `BUILT_IN*GEOM*<plugin>*PARAMETER GET`
# (PluginHandler::built_in_command 00604D80, from the plugin registration catalog) and `GEOM*<n>*DATA GET` (Plugin::command 00607C60: every parameter's value with its enabled / shown
# flags), and sends `<param> SET <value>` for an edit. The values the widgets show are the file's; edits go through the labelled controls. A plugin whose registration the catalog has
# only in part (an evRegisterInfoText with a run-time text: Rectangle, ...) or that changes parameter states at run time (evSendGuiStatus / evSendGuiParameterShow: Scroller, Nquad,
# DataText, ...) stays explicit errors; this scenario needs a complete one (Noggi).
proc plugin_label_control {root label} {
    foreach w [all_descendants $root] {
        if {[winfo class $w] eq "Label" && ![catch {$w cget -text} t] && $t eq $label} {
            set p [winfo parent $w]
            if {[winfo class $p] eq "TixExControl"} {return $p}
        }
    }
    return ""
}
# {name label type} of the visible numeric parameters of a plugin, from PARAMETER GET
proc plugin_numeric_params {kind plugin} {
    set out {}
    foreach item [engine "BUILT_IN*$kind*$plugin*PARAMETER GET"] {
        lassign $item name label type
        if {$type eq "FLOAT" || $type eq "INT"} {lappend out [list $name $label $type]}
    }
    return $out
}

# {name label type} of the visible parameters that DATA GET lists as a single number (every type but INFO, STRING, TEXT, FILE, DIR, COLOR, PUSHBUTTON and the font / image / container ones)
proc plugin_data_params {kind plugin} {
    set out {}
    foreach item [engine "BUILT_IN*$kind*$plugin*PARAMETER GET"] {
        lassign $item name label type
        if {$type in {FLOAT INT BOOL RADIO LIST HLIST}} {lappend out [list $name $label $type]}
    }
    return $out
}

proc scenario_plugin_geom {path plugin} {
    lassign [open_editor $path GEOM GEOMETRY_EDIT "Geometry"] loc ge
    set geom "GEOM*[string range $loc [expr {[string last # $loc] + 1}] end]"
    drv_check "GEOMETRY::get_type_name answers the plugin's name" [expr {[engine "$geom*TYPE GET"] eq $plugin}] [engine "$geom*TYPE GET"]
    # the generated editor is the one of the plugin that has this object
    set cur ""
    foreach g [itcl::find objects -class GENERATE_EDIT] {
        if {![catch {set o [$g info variable ::GENERATE_EDIT::object -value]}] && $o eq $geom} {set cur $g}
    }
    drv_check "the generated editor of the plugin is on this object" [expr {$cur ne ""}] $cur
    if {$cur eq ""} return
    set main [$cur info variable ::GENERATE_EDIT::main -value]
    drv_check "the generated editor is on screen" [winfo ismapped $main] $main
    set params [plugin_numeric_params GEOM $plugin]
    drv_check "PARAMETER GET lists the plugin's numeric parameters" [expr {[llength $params] > 0}] [llength $params]
    set rows {}
    foreach p $params {
        lassign $p name label type
        set control [plugin_label_control $main $label]
        if {$control eq ""} {lappend rows [list $label "<no control>" $path plugin.param.$name]; continue}
        lappend rows [list $label [$control get] $path plugin.param.$name]
    }
    check_fields "Plugin geometry editor ($plugin)" $rows
    # DATA GET against the file: the numeric values in registration order
    set data [engine "$geom*DATA GET"]
    set dparams [plugin_data_params GEOM $plugin]
    set bad {}
    set i 0
    foreach element $data {
        # the first element is the info text: { "text" show }, the others { value enabled shown }
        if {[llength $element] == 3 && [string is double -strict [lindex $element 0]]} {
            set p [lindex $dparams $i]
            if {$p ne ""} {
                lassign $p name label type
                if {![same [lindex $element 0] [want $path plugin.param.$name]]} {lappend bad "$name <[lindex $element 0]> / <[want $path plugin.param.$name]>"}
                if {[lindex $element 1] != 1 || [lindex $element 2] != 1} {lappend bad "$name flags [lrange $element 1 2]"}
            }
            incr i
        }
    }
    drv_check "DATA GET equals the file's parameter values (all enabled and shown: the plugin never changes parameter states)" [expr {[llength $bad] == 0 && $i == [llength $dparams]}] "$i values; [join $bad {; }]"

    # edits through the labelled controls: the first two numeric parameters
    set edits {}
    foreach p [lrange $params 0 1] {
        lassign $p name label type
        set control [plugin_label_control $main $label]
        set new [expr {[want $path plugin.param.$name] + 10}]
        type_value $control $new
        settle
        drv_check "$label edit reached the document ($name SET)" [expr {abs([engine "$geom*$name GET"] - $new) < 0.001}] [engine "$geom*$name GET"]
        lappend edits "$path|plugin.param.$name"
    }
    drv_shot plugin_geom_edited
    check_saved "Plugin geometry editor ($plugin)" $edits
    ui_undo; ui_undo
    foreach p [lrange $params 0 1] {
        lassign $p name label type
        drv_check "UI Undo restored $name" [expr {abs([engine "$geom*$name GET"] - [want $path plugin.param.$name]) < 0.001}] [engine "$geom*$name GET"]
    }
    set c0 [plugin_label_control $main [lindex [lindex $params 0] 1]]
    drv_check "the generated editor follows the undo" [expr {abs([$c0 get] - [want $path plugin.param.[lindex [lindex $params 0] 0]]) < 0.001}] [$c0 get]
    ui_redo; ui_redo
    drv_check "UI Redo brought the first edit back" [expr {abs([engine "$geom*[lindex [lindex $params 0] 0] GET"] - ([want $path plugin.param.[lindex [lindex $params 0] 0]] + 10)) < 0.001}] [engine "$geom*[lindex [lindex $params 0] 0] GET"]
    ui_undo; ui_undo
}
