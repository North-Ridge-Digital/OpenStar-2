# DROP / UNPROJECT and a real drag and drop of a pool icon onto the viewport (scene_edit.itk ogl_drag_drop / dd_receive_object). Sourced by ed_viewport.tcl.
proc scenario_viewport_drop {} {
    lassign $::vp_geo ax ay bx by cx cy dx dy scale w h
    set locA [container_location $::scene_name "1/1"]
    set locB [container_location $::scene_name "1/2"]
    set locD [container_location $::scene_name "1/4"]
    drv_check "DROP on box A answers A's location" [expr {[engine "EDITOR*1 DROP [expr {int($ax)}] [expr {int($ay)}]"] eq $locA}] [engine "EDITOR*1 DROP [expr {int($ax)}] [expr {int($ay)}]"]
    drv_check "DROP on box D (in front of B) answers D's location" [expr {[engine "EDITOR*1 DROP [expr {int($dx)}] [expr {int($dy)}]"] eq $locD}] [engine "EDITOR*1 DROP [expr {int($dx)}] [expr {int($dy)}]"]
    drv_check "DROP on the background answers no container" [expr {[engine "EDITOR*1 DROP 520 200"] eq ""}] "<[engine {EDITOR*1 DROP 520 200}]>"
    drv_check "DROP -1 -1 (the pointer left the window) answers no container" [expr {[engine "EDITOR*1 DROP -1 -1"] eq ""}] "<[engine {EDITOR*1 DROP -1 -1}]>"
    drv_check "DROP does not change the edited object" [expr {[edited_path] eq "1/1" || [edited_path] eq ""}] "edited <[edited_path]>"
    # UNPROJECT: the point of the plane 500 units in front of the camera that the pixel shows; camera 1 looks down -z from z = 500, so the plane is z = 0
    foreach {px py} {300 250 100 80} {
        lassign [px_to_world $px $py] wx wy
        set answer [engine "EDITOR*1 UNPROJECT $px $py"]
        drv_check "UNPROJECT $px $py answers the point of the z = 0 plane under that pixel ([format %.3f $wx] [format %.3f $wy] 0)" \
            [expr {[llength $answer] == 3 && abs([lindex $answer 0] - $wx) < 0.1 && abs([lindex $answer 1] - $wy) < 0.1 && abs([lindex $answer 2]) < 0.1}] "answer <$answer>"
    }
    drv_check "UNPROJECT -1 -1 answers nothing" [expr {[engine "EDITOR*1 UNPROJECT -1 -1"] eq ""}] "<[engine {EDITOR*1 UNPROJECT -1 -1}]>"
    # a real drag and drop of the Function pool's Shadow caster icon onto box B in the viewport: the drop target is the container the DROP command finds
    press_mode Function
    set pool [drv_obj POOL_EDITOR]
    set misc [drv_var $pool POOL_EDITOR misc_pool]
    set icon $misc.row2.shadow_caster
    drv_check "the Shadow caster pool icon is on screen" [shown $icon] $icon
    set before [engine "$locB*PROPERTIES GET"]
    drv_drag $icon 6 6 $::vp_frame [expr {$bx + 60}] [expr {$by + 55}]
    drv_wait 1500
    set after [engine "$locB*PROPERTIES GET"]
    drv_check "dropping the icon on box B in the viewport created B's shadow caster" [expr {[lsearch -exact $after SHADOW_CASTER] >= 0 && [lsearch -exact $before SHADOW_CASTER] < 0}] "<$before> -> <$after>"
    drv_check "no other box got one" [expr {[lsearch -exact [engine "$locA*PROPERTIES GET"] SHADOW_CASTER] < 0 && [lsearch -exact [engine "$locD*PROPERTIES GET"] SHADOW_CASTER] < 0}] "A [engine "$locA*PROPERTIES GET"] D [engine "$locD*PROPERTIES GET"]"
    # dropped onto the empty background a property type is refused (ogl_drag_drop answers NOT_OK without a target)
    set before_all [engine "SCENE*$::scene_name*TREE GET"]
    drv_drag $icon 6 6 $::vp_frame 520 200
    drv_wait 1200
    drv_check "dropping the icon on the empty background changes nothing" [expr {[engine "SCENE*$::scene_name*TREE GET"] eq $before_all && [lsearch -exact [engine "$locA*PROPERTIES GET"] SHADOW_CASTER] < 0}] "properties of A [engine "$locA*PROPERTIES GET"]"
    drv_shot viewport_9_end
}
