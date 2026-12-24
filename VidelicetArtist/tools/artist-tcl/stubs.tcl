# Stand-ins for commands of tix4180.dll that videlicet-artist does not implement yet. Each one only lets the scripts construct their windows;
# what it does not do is listed in docs/ARTIST_TCL_HOST.md. Loaded by videlicet-artist after the packages.

# togl: the OpenGL widget of the Stage editor's animation area (tix4180.dll Togl_Init + anim_editor.c). The scripts create it with
# `togl <path> -rgba true -double true -depth false -ident animation` and drive it through `<path> set <Name> <args>` / `get`.
# togl_anim.tcl is the replica of that widget (data model, drawing, mouse / key state machine, callback strings); what it does not replicate
# is listed in docs/ARTIST_ANIMATION.md ("The animation area widget (togl)"). A `set` / `get` verb it does not know is remembered like the earlier stub
# did and logged on stderr once.
source [file join [file dirname [info script]] togl_anim.tcl]

# Harness aid (A4a): ARTIST_VIRTUAL_SCREEN=<w>x<h> makes the scripts lay the UI out for a larger screen than the machine has (their screen size is `winfo screenwidth` /
# `screenheight`, since the engine answers MAIN*CONFIGURATION*GUI-OUTPUT*GEOMETRY as the constant SCREEN). On a 1366x768 test machine the container editors' lower parts (the
# Text editor's tabs, for example) get no room and are not mapped, so no mouse event can reach them. The window then extends beyond the physical screen; screen copies show the part
# that is on it (`wm geometry . +x+y` moves it). Not used by default.
if {[info exists ::env(ARTIST_VIRTUAL_SCREEN)] && [regexp {^([0-9]+)x([0-9]+)$} $::env(ARTIST_VIRTUAL_SCREEN) -> ::artist_virtual_w ::artist_virtual_h]} {
    rename winfo ::artist_winfo
    proc winfo {args} {
        switch -- [lindex $args 0] {
            screenwidth {return $::artist_virtual_w}
            screenheight {return $::artist_virtual_h}
        }
        return [uplevel 1 [linsert $args 0 ::artist_winfo]]
    }
} elseif {[llength [info commands artist_work_area]]} {
    # Normal use (no virtual screen): the original scripts size the main window to `winfo screenwidth` x `screenheight` at (-3, -3) and every dialog to its own idea of the
    # screen. The UI is laid out for the work area of the primary monitor (the monitor without the task bar) and every `wm geometry` is clamped into the work area of the
    # monitor the window mostly lies on (host commands artist_work_area / artist_clamp, window rectangles in include/videlicet/window_clamp.hpp): a window never spans
    # monitors and its bottom edge stays on the screen.
    lassign [artist_work_area] ::artist_work_x ::artist_work_y ::artist_work_w ::artist_work_h
    rename winfo ::artist_winfo
    proc winfo {args} {
        switch -- [lindex $args 0] {
            screenwidth {return $::artist_work_w}
            screenheight {return $::artist_work_h}
        }
        return [uplevel 1 [linsert $args 0 ::artist_winfo]]
    }
    rename wm ::artist_wm
    # the outer rectangle of a mapped window moved and shrunk into the work area of its monitor (client area made smaller by the overhang)
    proc ::artist_fit_frame {win} {
        update idletasks
        catch {
            lassign [artist_window_rect [::artist_wm frame $win]] ox oy ow oh
            lassign [artist_clamp $ox $oy $ow $oh] cx cy cw ch
            if {$cw != $ow || $ch != $oh || $cx != $ox || $cy != $oy} {
                set nw [expr {max(1, [::artist_winfo width $win] + $cw - $ow)}]
                set nh [expr {max(1, [::artist_winfo height $win] + $ch - $oh)}]
                ::artist_wm geometry $win ${nw}x${nh}+${cx}+${cy}
            }
        }
    }
    # <Map> reaches a toplevel's binding for its children too: only the toplevel's own first map runs the correction
    proc ::artist_fit_on_map {w win} {
        if {$w ne $win || ![info exists ::artist_fit_pending($win)]} return
        unset ::artist_fit_pending($win)
        after idle [list ::artist_fit_frame $win]
    }
    proc wm {args} {
        # `wm geometry <window> ?WxH?+X+Y`: both offsets measured from the left / top edge (the -X-Y forms anchor to the right / bottom edge and are left alone)
        if {[lindex $args 0] eq "geometry" && [llength $args] == 3 && [regexp {^(?:([0-9]+)x([0-9]+))?\+(-?[0-9]+)\+(-?[0-9]+)$} [lindex $args 2] -> w h x y]} {
            set win [lindex $args 1]
            if {$w eq ""} {
                set w [::artist_winfo width $win]
                set h [::artist_winfo height $win]
                if {$w <= 1 || $h <= 1} {set w [::artist_winfo reqwidth $win]; set h [::artist_winfo reqheight $win]}
            }
            lassign [artist_clamp $x $y $w $h] x y w h
            set result [::artist_wm geometry $win ${w}x${h}+${x}+${y}]
            # the geometry is the client area: a window that keeps a frame (the main window keeps 3 pixel borders at the sides after RemoveWindowBorder; the scripts hide them
            # with the offset -3) is larger outside. When the real rectangle (GetWindowRect) still runs off the work area, the client area is made smaller by the overhang.
            # A window that is not mapped yet gets the same correction when it first maps (the main window: its frame only exists then; round 4 found it 16 px too wide).
            if {[::artist_winfo ismapped $win]} {
                ::artist_fit_frame $win
            } elseif {![info exists ::artist_fit_pending($win)]} {
                set ::artist_fit_pending($win) 1
                bind $win <Map> [list +::artist_fit_on_map %W $win]
            }
            return $result
        }
        return [uplevel 1 [linsert $args 0 ::artist_wm]]
    }
}
