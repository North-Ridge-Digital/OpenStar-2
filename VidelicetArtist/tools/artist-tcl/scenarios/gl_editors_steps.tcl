# artist-gl scenario (steps file of open_edit.tcl, select with ARTIST_STEPS=gl_editors_steps.tcl; run_editors.ps1 -Sessions gl): the OpenGL drawn pieces of the object editors in the real
# UI (docs/ARTIST_GL.md). The scene editor of domestic/Enhanced/LDLLive/Main/SpecialMessage (i2xD unit) is opened by double click; its pool panel's databases open the Object, Font and
# Image editors by a double click; the material, texture and transformation editors of its containers are opened through the property icons / the tree. Tk events only
# (`artist_editor_event` is the host's in-process mouse event for the native render windows: no operating system input). The windows' frames are compared with the offline frames of
# build\artist_editor_frames.exe (same functions, same size). The Image editor needs AutoLoadObjects 1 (ARTIST_CONFIG_DIR, a scratch copy of the unit's VIZ.cfg).
drv_check "scene editor opened by the double click" [drv_until {[$::objects(SCENE_EDIT) get_object] eq $::location} 20000] "[$objects(SCENE_EDIT) get_object]"
drv_wait 2500
set d [file dirname [info script]]
source $d/editors_common.tcl
source $d/editors_lib.tcl
source $d/a6_lib.tcl
source $d/a6_helpers.tcl

set gl_frames [file join $::env(ARTIST_SAVE_ROOT) glframes]
file mkdir $gl_frames
set gl_tool [file join [file dirname $::env(ARTIST_EXPECT_EXE)] artist_editor_frames.exe]
set gl_pool [file join [file dirname $::env(ARTIST_UNIT_CFG)] data]
# the pool folder of the domestic objects: domestic on the i2xD unit, domesticSD on an i2 SD unit (same object names below it)
set gl_domestic [expr {[file isdirectory [file join $gl_pool IMAGE domestic common]] ? "domestic" : "domesticSD"}]
# the containers of the scene (SpecialMessage of the i2xD / SD units by default; the IntelliStar 2 HD unit has no SpecialMessage: run_editors.ps1 gl_hd sets them for its scene)
set gl_material_path [expr {[info exists ::env(ARTIST_GL_MATERIAL)] ? $::env(ARTIST_GL_MATERIAL) : "1/1"}]
set gl_stat_paths [expr {[info exists ::env(ARTIST_GL_STATS)] ? $::env(ARTIST_GL_STATS) : {{1/1/1/1/1} Noggi {1/1/1/2} Text {1/1} Container}}]

# the frame last painted into an editor's render window: snapshot name, then "w h"
proc frame_size {name} {
    lassign [artist_frame diff $name $name] count minx miny maxx maxy w h
    return [list $w $h]
}
proc frame_snap {name win} {
    if {[catch {artist_frame snapshot $name $win} err]} {return "ERROR $err"}
    return [frame_size $name]
}
# the number of grid pixels of a frame that differ from its corner pixel (a coarse measure of content)
proc frame_content {name {step 3}} {
    lassign [frame_size $name] w h
    set corner [artist_frame pixel $name 1 1]
    set n 0
    for {set y 1} {$y < $h} {incr y $step} {
        for {set x 1} {$x < $w} {incr x $step} {
            if {[artist_frame pixel $name $x $y] ne $corner} {incr n}
        }
    }
    return $n
}
# the number of pixels in which the snapshot differs from the offline frame of the same size (-1: the tool failed, -2: sizes differ)
proc offline_compare {snapshot kind location args} {
    lassign [frame_size $snapshot] w h
    set dir [file join $::gl_frames offline_$snapshot]
    file mkdir $dir
    if {[catch {exec $::gl_tool $::gl_pool $dir $kind $location $w $h {*}$args} out]} {
        drv_log "OBSERVED offline frame of $kind failed: $out"
        return -1
    }
    artist_frame save $snapshot [file join $::gl_frames $snapshot.ppm]
    set a [read_binary [file join $::gl_frames $snapshot.ppm]]
    set b [read_binary [file join $dir $kind.ppm]]
    if {[string length $a] != [string length $b]} {return -2}
    if {$a eq $b} {return 0}
    set n 0
    set ha [string first "\n255\n" $a]
    for {set i [expr {$ha + 5}]} {$i < [string length $a]} {incr i 3} {
        if {[string range $a $i [expr {$i + 2}]] ne [string range $b $i [expr {$i + 2}]]} {incr n}
    }
    return $n
}
# open an object of a pool database with a double click on its icon (the Object, Font and Image databases of the scene editor's pool panel)
proc open_pool_object {pool rel name klass} {
    set m [show_database $pool]
    goto_folder $m $pool $rel
    press_toggle $m detail
    set idx [lsearch -exact [names_in $m] $name]
    press_toggle $m symbol
    set tl [mgr_tlist $m]
    set cell [tlist_cell $tl $idx]
    drv_log "OBSERVED opening $pool*$rel/$name by a double click on its icon (list index $idx)"
    drv_click $tl [lindex $cell 0] [lindex $cell 1] 1 1
    drv_wait 6000
    return [drv_obj $klass]
}
proc close_editor_window {ed klass location} {
    if {$ed ne "" && [catch {find_button [drv_var $ed $klass main] Close} close] == 0 && $close ne ""} {click_widget $close; drv_wait 2000}
    drv_ask "$location CLOSE"
}
# a mouse drag into a render window: down at (x, y), moves to (x + dx, y + dy), up
proc render_drag {win x y dx dy button} {
    artist_editor_event $win down $x $y $button
    for {set i 1} {$i <= 8} {incr i} {
        artist_editor_event $win move [expr {$x + $dx * $i / 8}] [expr {$y + $dy * $i / 8}] $button
        drv_wait 80
    }
    artist_editor_event $win up [expr {$x + $dx}] [expr {$y + $dy}] $button
    drv_wait 700
}

section "GEOM editor window (GEOM_EDITOR::redraw 004B3550)" {
    set rel $::gl_domestic/icons/36Hr
    set ed [open_pool_object GEOM $rel Blank GEOM_EDIT]
    drv_check "the Geometry editor opened" [expr {$ed ne ""}] $ed
    if {$ed ne ""} {
        set eo [drv_var $ed GEOM_EDIT editor_object]
        set win [drv_var $ed GEOM_EDIT window_id]
        drv_check "EDITOR CREATE GEOM*<loc> answered an editor and the window was opened" [expr {[string match "EDITOR*" $eo] && $win > 0}] "$eo window $win"
        drv_wait 2500
        set size [frame_snap g0 $win]
        drv_check "the render window shows a frame" [expr {[lindex $size 0] > 8}] $size
        drv_check "the frame holds the bounding box of the geometry (not an empty frame)" [expr {[frame_content g0] > 100}] [frame_content g0]
        set n [offline_compare g0 geom $rel/Blank]
        drv_check "the window equals the offline frame (artist_editor_frames, same size)" [expr {$n == 0}] "$n pixels differ"
        lassign $size w h
        render_drag $win [expr {$w / 2}] [expr {$h / 2}] 60 20 middle
        frame_snap g1 $win
        lassign [artist_frame diff g0 g1] n1
        drv_check "a middle button drag turns the view (trackball)" [expr {$n1 > 20}] "$n1 pixels differ"
        render_drag $win [expr {$w / 2}] [expr {$h / 2}] 40 30 left
        frame_snap g2 $win
        lassign [artist_frame diff g1 g2] n2
        drv_check "a left button drag moves the view" [expr {$n2 > 20}] "$n2 pixels differ"
        render_drag $win [expr {$w / 2}] [expr {$h / 2}] 50 0 right
        frame_snap g3 $win
        lassign [artist_frame diff g2 g3] n3
        drv_check "a right button drag moves the view in z" [expr {$n3 > 20}] "$n3 pixels differ"
        drv_ask "$eo WINDOW_RESIZE 300 220"
        drv_wait 1500
        drv_shot gl_geom_editor
        close_editor_window $ed GEOM_EDIT "GEOM*$rel/Blank"
    }
}

section "FONT editor window and glyph bitmaps (FONT_EDITOR::redraw 0047D0F0, Fontpool::bitmap_all_characters 00480560)" {
    set rel $::gl_domestic/Akko
    file delete -force [file join $::env(ARTIST_SAVE_ROOT) font]
    set ed [open_pool_object FONT $rel Akko-Pro-Bold FONT_EDIT]
    drv_check "the Font editor opened" [expr {$ed ne ""}] $ed
    if {$ed ne ""} {
        set eo [drv_var $ed FONT_EDIT editor_object]
        set win [drv_var $ed FONT_EDIT window_id]
        drv_check "EDITOR CREATE FONT*<loc> answered an editor and the window was opened" [expr {[string match "EDITOR*" $eo] && $win > 0}] "$eo window $win"
        # the glyph bitmaps: FONT_CHARACTER_ICON lines made photo images, the files are below the save root
        set images [llength [lsearch -all -glob [image names] "char_img_*"]]
        set files [glob -nocomplain -directory [file join $::env(ARTIST_SAVE_ROOT) font] *.pgm]
        drv_check "GET_BITMAPS made the character images (one per used character)" [expr {$images >= 90 && $images == [llength $files]}] "$images images, [llength $files] files"
        set a [file join $::env(ARTIST_SAVE_ROOT) font 65.pgm]
        if {[file exists $a]} {
            set data [read_binary $a]
            drv_check "the glyph file of A is a 43 x 43 P5 bitmap" [expr {[string range $data 0 12] eq "P5 43 43 255 " && [string length $data] == 13 + 43 * 43}] "[string range $data 0 12] [string length $data] bytes"
            set dark 0
            binary scan [string range $data 13 end] c* bytes
            foreach b $bytes {if {($b & 0xff) < 100} {incr dark}}
            drv_check "the bitmap of A holds black strokes on the 170 gray background" [expr {$dark > 150 && [expr {[lindex $bytes 0] & 0xff}] == 170}] "$dark dark pixels, corner [expr {[lindex $bytes 0] & 0xff}]"
        } else {drv_log "FAIL the glyph file 65.pgm is missing: $files"}
        drv_wait 2500
        set size [frame_snap f0 $win]
        drv_check "the render window shows a frame" [expr {[lindex $size 0] > 8}] $size
        drv_check "the window is cleared to 0.7 gray (FONT_EDITOR::redraw)" [expr {[artist_frame pixel f0 2 2] eq "178 178 178"}] [artist_frame pixel f0 2 2]
        drv_ask "$eo*STRING SET Hello World"
        drv_wait 1500
        frame_snap f1 $win
        lassign [artist_frame diff f0 f1] n1
        drv_check "STRING SET draws the string" [expr {$n1 > 200}] "$n1 pixels differ"
        # the UI's own resolution (font_edit.itk: resolution_var starts at 1 and `RESOLUTION SET` follows it) is the one the editor has
        set ures [set ::FONT_EDIT::resolution_var($ed)]
        drv_log "OBSERVED the Font editor's resolution button is $ures"
        set n [offline_compare f1 font $rel/Akko-Pro-Bold --text "Hello World" --res $ures --mode f]
        drv_check "the window equals the offline frame (string, resolution $ures, filled)" [expr {$n == 0}] "$n pixels differ"
        drv_ask "$eo*DRAW_STYLE SET OUTLINE"
        drv_wait 1200
        frame_snap f2 $win
        lassign [artist_frame diff f1 f2] n2
        drv_check "DRAW_STYLE OUTLINE draws the outlines only" [expr {$n2 > 100}] "$n2 pixels differ"
        set n [offline_compare f2 font $rel/Akko-Pro-Bold --text "Hello World" --res $ures --mode o]
        drv_check "the outline window equals the offline frame" [expr {$n == 0}] "$n pixels differ"
        drv_ask "$eo*DRAW_STYLE SET FILLED"
        drv_ask "$eo*RESOLUTION SET 5"
        drv_wait 1200
        frame_snap f3 $win
        set n [offline_compare f3 font $rel/Akko-Pro-Bold --text "Hello World" --res 5 --mode f]
        drv_check "RESOLUTION SET 5: the window equals the offline frame" [expr {$n == 0}] "$n pixels differ"
        drv_shot gl_font_editor
        close_editor_window $ed FONT_EDIT "FONT*$rel/Akko-Pro-Bold"
    }
}

section "IMAGE editor window (IMAGE_EDITOR::redraw 005CE490) and the image operations" {
    set rel $::gl_domestic/common
    set loc "IMAGE*$rel/17mai"
    set ed [open_pool_object IMAGE $rel 17mai IMAGE_EDIT]
    drv_check "the Image editor opened (AutoLoadObjects 1 loads the image on the first command)" [expr {$ed ne ""}] $ed
    if {$ed ne ""} {
        set eo [drv_var $ed IMAGE_EDIT editor_object]
        set win [drv_var $ed IMAGE_EDIT window_id]
        drv_check "EDITOR CREATE IMAGE*<loc> answered an editor and the window was opened" [expr {[string match "EDITOR*" $eo] && $win > 0}] "$eo window $win"
        drv_wait 2500
        set size [drv_ask "$loc*SIZE GET"]
        drv_log "OBSERVED the image is $size ([drv_ask "$loc*TYPE GET"])"
        # the image editor starts in a tool mode (its marching ants rectangle moves from frame to frame)
        drv_ask "$eo*MODE SET NONE"
        drv_wait 1500
        set s [frame_snap i0 $win]
        drv_check "the render window shows a frame" [expr {[lindex $s 0] > 8}] $s
        set n [offline_compare i0 image $rel/17mai]
        drv_check "the window equals the offline frame (colour view, zoom 1)" [expr {$n == 0}] "$n pixels differ"
        drv_check "IS_CHANGED is 0 before any operation" [expr {[engine "$loc IS_CHANGED"] eq "0"}] [engine "$loc IS_CHANGED"]
        engine "$loc*FLIP SET X"
        drv_wait 1500
        frame_snap i1 $win
        lassign [artist_frame diff i0 i1] n1
        drv_check "FLIP SET X changes the window" [expr {$n1 > 500}] "$n1 pixels differ"
        drv_check "and the image is changed" [expr {[engine "$loc IS_CHANGED"] eq "1"}] [engine "$loc IS_CHANGED"]
        engine "$loc*FLIP SET X"
        drv_wait 1500
        frame_snap i2 $win
        lassign [artist_frame diff i0 i2] n2
        drv_check "a second FLIP SET X restores the first frame" [expr {$n2 == 0}] "$n2 pixels differ"
        engine "$loc*INVERT SET RGB"
        drv_wait 1500
        frame_snap i3 $win
        lassign [artist_frame diff i0 i3] n3
        drv_check "INVERT SET RGB changes the window" [expr {$n3 > 500}] "$n3 pixels differ"
        engine "$loc*INVERT SET RGB"
        drv_wait 1200
        frame_snap i4 $win
        lassign [artist_frame diff i0 i4] n4
        drv_check "a second INVERT SET RGB restores it" [expr {$n4 == 0}] "$n4 pixels differ"
        set before [engine "$loc*SIZE GET"]
        lassign $before ow oh
        engine "$loc*CROP SET 4 4 4 4"
        drv_check "CROP SET 4 4 4 4 takes 4 pixels from every side" [expr {[engine "$loc*SIZE GET"] eq "[expr {$ow - 8}] [expr {$oh - 8}]"}] [engine "$loc*SIZE GET"]
        engine "$loc*SIZE SET 64 48"
        drv_check "SIZE SET 64 48" [expr {[engine "$loc*SIZE GET"] eq "64 48"}] [engine "$loc*SIZE GET"]
        drv_wait 1200
        frame_snap i5 $win
        set n [offline_compare i5 image $rel/17mai]
        drv_log "OBSERVED after CROP and SIZE the window differs from the offline frame of the unedited file in $n pixels (expected: it is another picture)"
        drv_check "the window shows the smaller picture centred on the 0.8 gray" [expr {[artist_frame pixel i5 3 3] eq "204 204 204"}] [artist_frame pixel i5 3 3]
        # MODE SET CROP: the marching ants rectangle at the picture's edge offsets, and the handles move the crop (EDITOR*n CROP is sent to the UI)
        drv_ask "$eo*MODE SET CROP"
        drv_ask "$eo*MODE/CROP SET 0 0 0 0"
        drv_wait 1500
        frame_snap i6 $win
        lassign [artist_frame diff i5 i6] n6
        drv_check "MODE SET CROP draws the rectangle" [expr {$n6 > 100}] "$n6 pixels differ"
        drv_shot gl_image_editor
        drv_ask "$eo CLOSE"
        drv_ask "$loc CLOSE"
        # the editor object of the UI is still there: close it with its button
        close_editor_window $ed IMAGE_EDIT $loc
    }
}

section "MATERIAL editor window (MATERIAL_EDITOR::redraw 005DC3D0, Material::draw_icon 005B3AF0)" {
    lassign [open_editor $::gl_material_path MATERIAL MATERIAL_EDIT "Material"] mloc med
    if {$med ne ""} {
        set win [drv_var $med MATERIAL_EDIT window_id]
        drv_wait 2500
        set s [frame_snap m0 $win]
        drv_check "the preview window shows a frame" [expr {[lindex $s 0] > 8}] $s
        drv_check "the preview window is cleared to black and the sphere is drawn" [expr {[artist_frame pixel m0 1 1] eq "0 0 0" && [frame_content m0] > 200}] "[artist_frame pixel m0 1 1] [frame_content m0]"
        set data [engine "$mloc*MATERIAL*DATA GET"]
        set n [offline_compare m0 material "" --material $data]
        drv_check "the window equals the offline frame of the container's material" [expr {$n == 0}] "$n pixels differ (DATA GET: $data)"
        # a change of the material redraws the preview
        engine "$mloc*MATERIAL*COLOR SET 1 0 0"
        drv_wait 2500
        frame_snap m1 $win
        lassign [artist_frame diff m0 m1] n1
        drv_check "COLOR SET changes the preview" [expr {$n1 > 500}] "$n1 pixels differ"
        drv_shot gl_material_editor
    }
}

section "BOUNDING_BOX / STATISTICS in the transformation editor (CONTAINER::get_bounding_box_gui_style 0057B6F0, get_statistics 0058A290)" {
    foreach {path title} $::gl_stat_paths {
        set loc [container_location $::scene_name $path]
        set bb [drv_ask "$loc*BOUNDING_BOX GET"]
        set stat [drv_ask "$loc*STATISTICS GET"]
        drv_log "OBSERVED container $path ($title): BOUNDING_BOX GET <$bb> STATISTICS GET <$stat>"
        lassign [open_editor $path TRANSFORMATION TRANSFORMATION_EDITOR "Transformation"] tloc te
        drv_wait 3000
        if {$te ne ""} {
            set sx [[drv_var $te TRANSFORMATION_EDITOR object_size_x] cget -text]
            set st [[drv_var $te TRANSFORMATION_EDITOR object_stat] cget -text]
            drv_log "OBSERVED the transformation editor shows size x <$sx> stat <$st>"
            if {![string match "ERROR*" $bb]} {
                drv_check "container $path: BOUNDING_BOX GET answers nine numbers" [expr {[llength $bb] == 9}] $bb
                drv_check "container $path: the Size label is the box width" [expr {[string trim $sx] eq [format %7.2f [lindex $bb 6]] || [string trim $sx] eq [string trim [format %7.2f [lindex $bb 6]]]}] "label <$sx> bb <[lindex $bb 6]>"
            }
            if {![string match "ERROR*" $stat]} {
                drv_check "container $path: the Stat label shows the answer" [expr {$st eq "C [lindex $stat 0] V [lindex $stat 1]"}] "label <$st> answer <$stat>"
            }
        }
    }
}

section "TEXTURE INFO / COMPRESSION_LOCK with a picture (TEXTURE::command 00669C60)" {
    set loc [container_location $::scene_name "1/1"]
    drv_ask "$loc*IMAGE SET IMAGE*$::gl_domestic/common/17mai"
    set lock [drv_ask "$loc*TEXTURE*COMPRESSION_LOCK GET"]
    set info [drv_ask "$loc*TEXTURE*INFO GET"]
    drv_log "OBSERVED TEXTURE COMPRESSION_LOCK GET <$lock>, INFO GET <$info>"
    drv_check "COMPRESSION_LOCK GET answers YES or NO for a pool picture" [expr {$lock in {YES NO}}] $lock
    drv_check "INFO GET is the explicit stop for the texture memory (no engine frame defined the texture)" [expr {[string match "ERROR*" $info] || [llength $info] == 3}] $info
}
drv_finish
