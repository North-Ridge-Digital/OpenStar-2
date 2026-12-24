# End-to-end scenario in the real Viz Artist UI: open a corpus scene from the Scene database (double click), check the Scene Tree and the Container / Alpha /
# Transformation editors against the scene file read by the A1 parser (tests/recon/artist_scene_expect), edit values in the editors, undo / redo from the UI,
# save to the scratch save root and compare/reload the saved file.
#
# environment: ARTIST_SCENE_NAME  scene location below the pool ("domestic/Enhanced/LDLLive/Main/SpecialMessage")
#              ARTIST_SCENE_FILE  the scene's .peak file in the (read only) pool, for the independent expectation and the byte comparison
#              ARTIST_EXPECT_EXE  artist_scene_expect.exe          ARTIST_SAVE_ROOT  the save root the host was started with
#              ARTIST_EDIT_CONTAINER  name of a container with an ALPHA object (the container the edits go to)
set name $env(ARTIST_SCENE_NAME)
set location "SCENE*$name"
set scene_file $env(ARTIST_SCENE_FILE)
set expect_exe $env(ARTIST_EXPECT_EXE)
set save_file [file join $env(ARTIST_SAVE_ROOT) scene "$name.peak"]
set edit_container $env(ARTIST_EDIT_CONTAINER)

proc all_entries {hlist {parent ""}} {
    set out {}
    foreach e [$hlist info children $parent] {
        lappend out $e
        lappend out {*}[all_entries $hlist $e]
    }
    return $out
}
proc read_binary {file} {set f [open $file rb]; set d [read $f]; close $f; return $d}

# ---- the independent expectation: the scene file through the A1 parser --------------------------------------------------------------------------------
proc load_expect {file} {
    set rows {}
    foreach line [split [string trim [exec $::expect_exe $file]] "\n"] {
        set f [split $line "\t"]
        lappend rows [list path [lindex $f 0] name [lindex $f 1] active [lindex $f 2] locked [lindex $f 3] pos [lindex $f 4] rot [lindex $f 5] scale [lindex $f 6] alpha [lindex $f 7]]
    }
    return $rows
}
set expect [load_expect $scene_file]
drv_log "expectation: [llength $expect] containers from $scene_file"

# ---- step 1: the Scene database: navigate to the folder, double click the scene's icon --------------------------------------------------------------------
set manager ""
foreach m [itcl::find objects -class POOL_MANAGER] {
    if {[drv_var $m POOL_MANAGER application] eq "SCENE"} {set manager $m}
}
drv_check "scene database found" [expr {$manager ne ""}] $manager
set dir_list [drv_var $manager POOL_MANAGER dir_list]
set dir_hlist [$dir_list get_hlist]
set dir_tree [drv_var $dir_list POOL_DIRLIST dir_tree]
# the folder tree has a header row: widget y = row y + the header's height
set header_height [lindex [$dir_hlist header size 0] 1]
set folders [lrange [split $name /] 0 end-1]
set scene_name [lindex [split $name /] end]
set path "SCENE"
foreach folder $folders {
    set parent $path
    append path /$folder
    # expand the parent folder with its '+' indicator when the folder is not listed yet (the opencmd lists the sub folders through GET_GROUPS_DETAIL)
    drv_log "folder $path exists: [$dir_hlist info exists $path]; entries: [all_entries $dir_hlist]"
    if {![$dir_hlist info exists $path]} {
        set bbox [$dir_hlist info bbox $parent]
        drv_log "indicator click at parent bbox $bbox"
        # the '+' box sits at 10 + 12 pixels per level (hlist.indent 12) in the row
        set depth [expr {[llength [split $parent /]] - 1}]
        drv_click $dir_hlist [expr {10 + 12 * $depth}] [expr {$header_height + ([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
        drv_wait 800
    }
}
if {[$dir_hlist info exists $path]} {
    set bbox [$dir_hlist info bbox $path]
    drv_click $dir_hlist [expr {[lindex $bbox 0] + 50}] [expr {$header_height + ([lindex $bbox 1] + [lindex $bbox 3]) / 2}]
    drv_wait 1000
} else {
    drv_check "folder $path visible" 0 "no entry"
    drv_finish
}
drv_log "folder selected: [$dir_hlist info selection]"
set tlist [[drv_var $manager POOL_MANAGER scrolled_tlist] subwidget tlist]
# the database lists the folder in name order (the view button "Name"): the entry of the scene is at its position in the folder listing the engine answers
set listing [drv_ask "SCENE*[join $folders /] GET_DETAIL"]
set index -1
set count 0
foreach item $listing {
    if {[lindex $item 0] eq $location} {set index $count}
    incr count
}
drv_check "scene listed in its folder" [expr {$index >= 0 && $count == [$tlist info size]}] "index $index of $count, tlist size [$tlist info size]"

# scroll the list so that the entry is on screen (a folder with many scenes does not fit the list)
if {$index >= 0} {$tlist see $index; drv_idle; drv_wait 300}
# the cell of the entry: the points of the widget whose nearest entry it is
set sx 0; set sy 0; set sn 0
set points {}
set w [winfo width $tlist]; set h [winfo height $tlist]
for {set yy 4} {$yy < $h} {incr yy 6} {
    for {set xx 4} {$xx < $w} {incr xx 6} {
        if {[$tlist nearest $xx $yy] == $index} {incr sx $xx; incr sy $yy; incr sn; lappend points [list $xx $yy]}
    }
}
drv_check "database cell found" [expr {$sn > 0}] "$sn points"
# the cell's centre: the point of the cell nearest to the centroid (the cells are not always convex in the view's point set)
set cx0 [expr {$sx / $sn}]; set cy0 [expr {$sy / $sn}]
set best ""; set bestd 1e12
foreach pt $points {
    lassign $pt px py
    set dd [expr {($px - $cx0) * ($px - $cx0) + ($py - $cy0) * ($py - $cy0)}]
    if {$dd < $bestd} {set bestd $dd; set best $pt}
}
lassign $best cx cy
drv_log "double click on the scene's icon at $cx,$cy"
drv_shot open_edit_1_database
drv_click $tlist $cx $cy 1 1
# the second half is a separate file so that other scenarios (the A4a editor scenarios) reuse the opening: ARTIST_STEPS names the file in this directory
set steps_file open_edit_steps.tcl
if {[info exists ::env(ARTIST_STEPS)] && $::env(ARTIST_STEPS) ne ""} {set steps_file $::env(ARTIST_STEPS)}
source [file join [file dirname [info script]] $steps_file]
