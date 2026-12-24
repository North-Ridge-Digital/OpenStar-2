# A6a bring-up probe: opens each database of the main window (Scene, Object, Material, Font, Image) with its application button and prints what the pool manager holds.
# Tk events only (the application buttons are invoked the way a click does). The traffic log (.err of the run) shows the commands each database sends.
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl

proc app_button {value} {
    foreach w [all_descendants .] {
        if {[winfo class $w] eq "Radiobutton" && [catch {$w cget -value} v] == 0 && $v eq $value && [string match "*app$value" $w]} {return $w}
    }
    return ""
}

proc pool_manager_of {app} {
    foreach m [itcl::find objects -class POOL_MANAGER] {
        if {[drv_var $m POOL_MANAGER application] eq $app} {return $m}
    }
    return ""
}

foreach app {SCENE GEOM MATERIAL FONT IMAGE} {
    set b [app_button $app]
    drv_log "application button $app: $b"
    if {$b eq ""} continue
    click_widget $b
    drv_wait 2500
    set m [pool_manager_of $app]
    drv_log "pool manager $app: $m mapped [expr {$m ne "" ? [winfo ismapped [drv_var $m POOL_MANAGER main]] : -1}]"
    if {$m eq ""} continue
    set dl [drv_var $m POOL_MANAGER dir_list]
    set hl [$dl get_hlist]
    drv_log "$app folders: [$hl info children]"
    drv_log "$app current: [$dl get_current]"
    set tl [[drv_var $m POOL_MANAGER scrolled_tlist] subwidget tlist]
    drv_log "$app tlist size: [$tl info size]"
    drv_shot a6_probe_$app
}
drv_finish
