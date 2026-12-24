# Compatibility layer between the unit's UI scripts and the Tix we can build.
#
# The unit ships Tix 4.1.8.0 (tix4180.dll plus library\tix\*.tcl) and Vizrt changed six of those library files (Control, DirList, SHList,
# STList, SWindow, Utils; the changes are marked in the unit's own sources). The scripts use the changed behaviour. We run on stock Tix 8.4.3, whose
# class system does not allow a class to be defined twice (and which defines all its classes while `package require Tix` runs), and whose library has
# diverged from 4.1.8, so the unit's modified files cannot simply be loaded. This file re-creates the differences the scripts need, as our own code
# written from how the unit's scripts behave. Every entry names the option / method it adds and the script that needs it.
#
# Load it BEFORE `package require Tix`: it hooks `source` and patches the stock library files while Tix loads them. videlicet-artist does that.
# Differences that still stop the UI are listed in docs/ARTIST_TCL_HOST.md.

# -- 1. class declarations -------------------------------------------------------------------------------------------------------------
# Tix 4.1.8's tixWidgetClass ignored `#` comment lines inside its option block (library\everest\ExControl.itk has them); 8.4.3 reads every word
# as an option name ("unknown parsePtr->option #"). The wrapper removes the comments, and adds the options/methods the unit's modified classes have
# to the declaration of a few stock classes while they are defined.
proc ::artist_add {d key items} {
    set cur [expr {[dict exists $d $key] ? [dict get $d $key] : {}}]
    foreach i $items {lappend cur $i}
    dict set d $key $cur
    return $d
}
proc ::artist_class_patch {name spec} {
    set d {}
    foreach {k v} $spec {dict set d $k $v}
    switch -- $name {
        tixControl {
            # unit Control.tcl: a reset value and a reset method, a percent mode (value shown with " %")
            set d [::artist_add $d -method {reset}]
            set d [::artist_add $d -flag {-percent -resetvalue}]
            set d [::artist_add $d -forcecall {-resetvalue -percent}]
            set d [::artist_add $d -configspec [list {-percent percent Percent false} {-resetvalue resetvalue ResetValue "0.0"}]]
        }
        tixScrolledHList - tixScrolledTList - tixTree {
            # unit SHList.tcl / STList.tcl: -scanstep (pixels of a middle-button drag that scroll one line); accepted, the stock scan speed is kept
            set d [::artist_add $d -flag {-scanstep}]
            set d [::artist_add $d -configspec [list {-scanstep scanstep ScanStep 3}]]
        }
    }
    set out {}
    dict for {k v} $d {lappend out $k $v}
    return $out
}
proc ::artist_install_class_wrapper {} {
    if {[info exists ::artist_wrapped] || [llength [info commands ::tixWidgetClass]] == 0} return
    set ::artist_wrapped 1
    rename ::tixWidgetClass ::tixWidgetClass__tix843
    proc ::tixWidgetClass {name spec} {
        set lines {}
        foreach line [split $spec "\n"] {
            if {![regexp {^\s*#} $line]} {lappend lines $line}
        }
        return [uplevel 1 [list ::tixWidgetClass__tix843 $name [::artist_class_patch $name [join $lines "\n"]]]]
    }
}

# -- 2. hook `source`: patch the stock library files as Tix loads them -----------------------------------------------------------------------
rename ::source ::artist_source
proc ::source {args} {
    set file [lindex $args end]
    set in_tix 0
    if {[info exists ::tix_library] && [string equal -nocase [file dirname [file normalize $file]] [file normalize $::tix_library]]} {set in_tix 1}
    if {$in_tix} {::artist_install_class_wrapper}
    set code [catch {uplevel 1 [linsert $args 0 ::artist_source]} res opts]
    if {$in_tix && $code == 0 && [file tail $file] eq "Control.tcl"} {::artist_tix_control}
    if {$in_tix && $code == 0 && [file tail $file] eq "Tix.tcl"} {::artist_tix_unit_prefs}
    return -options $opts $res
}

# -- 3. tixControl (unit Control.tcl) ---------------------------------------------------------------------------------------------------
# Used by tixExControl (library\everest\ExControl.itk; 481 uses in main\*.itk). Entry value handling: numbers only, an expression is evaluated, a value
# that is not a number becomes the reset value, integers or three decimals (trailing zeros cut, at least one decimal kept), min/max clamping,
# optional percent display, -command only when the value changed. A frame on the right of the entry takes the widgets a subclass adds.
proc ::artist_tix_control {} {
    proc ::tixUnsetMegaWidget {w {type any}} {
        global tixMega
        if {[info exists tixMega($type,$w)]} {unset tixMega($type,$w)}
    }

    proc ::tixControl:InitWidgetRec {w} {
        upvar #0 $w data
        tixChainMethod $w InitWidgetRec
        set data(varInited) 0
        set data(serial) 0
        set data(oldValue) 0
        set data(w:resetvalue) 0.0
        set data(w:percent) 0
    }

    proc ::tixControl:ConstructFramedWidget {w frame} {
        upvar #0 $w data
        tixChainMethod $w ConstructFramedWidget $frame

        set data(w:entry) [entry $frame.entry]
        set data(w:incr) [button $frame.incr -bitmap [tix getbitmap incr] -takefocus 0]
        set data(w:decr) [button $frame.decr -bitmap [tix getbitmap decr] -takefocus 0]
        set data(w:frame) [frame $frame.frame]
        pack $data(w:frame) -side right -expand yes -fill none -anchor w
        pack $data(w:entry) -side left -expand yes -fill both
        pack $data(w:decr) -side bottom -fill both -expand yes
        pack $data(w:incr) -side top -fill both -expand yes

        $data(w:entry) delete 0 end
        $data(w:entry) insert 0 $data(-value)
        set data(entryfg) [$data(w:entry) cget -fg]
        set data(labelfg) [$data(w:label) cget -fg]
    }

    proc ::tixControl:config-resetvalue {w arg} {upvar #0 $w data; set data(w:resetvalue) $arg}
    proc ::tixControl:config-percent {w arg} {upvar #0 $w data; set data(w:percent) $arg}
    proc ::tixExControl:config-resetvalue {w arg} {upvar #0 $w data; set data(w:resetvalue) $arg}
    proc ::tixExControl:config-percent {w arg} {upvar #0 $w data; set data(w:percent) $arg}

    proc ::tixControl:reset {w} {
        upvar #0 $w data
        tixControl:SetValue $w $data(w:resetvalue) 0 0
    }

    proc ::tixControl:incr {w {by 1}} {
        upvar #0 $w data
        if {$data(-state) ne "disabled"} {
            tixControl:SetValue $w [$data(w:entry) get] 0 1
            tixControl:AdjustValue $w $by
        }
    }
    proc ::tixControl:decr {w {by 1}} {
        upvar #0 $w data
        if {$data(-state) ne "disabled"} {
            tixControl:SetValue $w [$data(w:entry) get] 0 1
            tixControl:AdjustValue $w [expr {0 - $by}]
        }
    }
    proc ::tixControl:invoke {w} {tixControl:Invoke $w 1}

    proc ::tixControl:SetValue {w newvalue noUpdate forced} {
        upvar #0 $w data
        set oldvalue $data(-value)
        set oldCursor [$data(w:entry) index insert]
        set oldSelection [$data(w:entry) selection present]

        if {$data(w:percent)} {set newvalue [string trim $newvalue {'%}]}
        # the entry text is evaluated as an expression (Tcl 8.0 `expr 0+$text`, so "2*3" works); text with substitution syntax is not evaluated
        if {[regexp {[][$\\;"{}]} $newvalue] || [catch {expr 0+$newvalue}]} {
            set newvalue $data(w:resetvalue)
            set data(-value) $data(w:resetvalue)
        } else {
            set newvalue [expr $newvalue]
            set data(-value) $newvalue
        }
        set changed 1
        if {$newvalue eq ""} {
            if {[string is true -strict $data(-allowempty)]} {set data(-value) ""}
            set newvalue 0
        } else {
            if {[string is true -strict $data(-integer)]} {
                set data(-value) [tixGetInt -nocomplain $newvalue]
            } else {
                set data(-value) [string trimright [format "%7.3f" $newvalue] 0]
                if {[string index $data(-value) end] eq "."} {append data(-value) "0"}
            }
        }
        set data(-value) [string trim $data(-value)]

        if {$data(-validatecmd) ne ""} {
            set data(-value) [tixEvalCmdBinding $w $data(-validatecmd) {} $newvalue]
            if {$oldvalue != $data(-value)} {set changed 1}
        } else {
            if {$data(-max) ne "" && $data(-value) > $data(-max)} {set data(-value) $data(-max)}
            if {$data(-min) ne "" && $data(-value) < $data(-min)} {set data(-value) $data(-min)}
        }
        if {!$noUpdate} {tixVariable:UpdateVariable $w}

        if {$forced || "x$newvalue" ne "x$data(-value)" || $changed} {
            $data(w:entry) delete 0 end
            $data(w:entry) insert 0 $data(-value)
            if {$data(w:percent)} {$data(w:entry) insert end " %"}
            $data(w:entry) icursor $oldCursor
        }
        if {!$data(-disablecallback) && $data(-command) ne ""} {
            if {![info exists data(varInited)]} {
                set bind(specs) ""
                if {$data(oldValue) != $data(-value) || $forced} {
                    tixEvalCmdBinding $w $data(-command) bind $w $data(-value)
                }
            }
        }
        set data(oldValue) $data(-value)
        if {$oldSelection} {$data(w:entry) selection range 0 end}
    }
}

# -- 4. colour scheme and fontset: the unit's TixGray / 14Point -------------------------------------------------------------------------------
# tix4180.dll defaults the application context to scheme "TixGray" and fontset "14Point" (its option table: "-scheme tixScheme TixScheme TixGray",
# fontset "14Point"), and Tix 4.1.8 applied them when it was loaded. The unit's library\tix\pref\TixGray.csc is Vizrt's own palette, not the stock
# one: bg #B1B1B1, light1_bg #D1D1D1 (lists, trees), dark1_bg #BFBFBF, input #202020, select_bg #7070C0. Tix 8.4.3 defaults to "WmDefault"
# (system colours, white lists), which is not what the UI looked like (checked by running the unit's TIXWISH.EXE + tix4180.dll on a test tree:
# hlist -background #D1D1D1, -selectbackground #7070C0; and the Viz Artist help screenshots). The application context here takes the same defaults,
# and a scheme / fontset whose .csc / .fsc file is in the unit's library\tix\pref is read from there (the unit's version wins over the stock file of
# the same name); any other name falls back to the stock Tix 8.4.3 pref directory. `tix cget -scheme` answers TixGray, `tix resetoptions` works
# as before. ARTIST_TIX_SCHEME / ARTIST_TIX_FONTSET override the defaults (for example WmDefault, the look before this change).
proc ::artist_tix_unit_pref_file {name ext} {
    if {![info exists ::env(VIZ_PATH)]} {return ""}
    set file [file join $::env(VIZ_PATH) library tix pref $name.$ext]
    if {[file readable $file]} {return $file}
    return ""
}
proc ::artist_tix_unit_prefs {} {
    if {[info exists ::artist_tix_prefs_installed]} return
    set ::artist_tix_prefs_installed 1
    rename ::tixAppContext:config-scheme ::tixAppContext:config-scheme__tix843
    proc ::tixAppContext:config-scheme {w value} {
        upvar #0 $w data
        set file [::artist_tix_unit_pref_file $value csc]
        if {$file eq "" || [info exists ::tix_priv(isSafe)]} {return [::tixAppContext:config-scheme__tix843 $w $value]}
        set data(-scheme) $value
        uplevel #0 [list ::artist_source $file]
        tixPref:SetScheme-Color:$value
    }
    rename ::tixAppContext:config-fontset ::tixAppContext:config-fontset__tix843
    proc ::tixAppContext:config-fontset {w value} {
        upvar #0 $w data
        set file [::artist_tix_unit_pref_file $value fsc]
        if {$file eq "" || [info exists ::tix_priv(isSafe)]} {return [::tixAppContext:config-fontset__tix843 $w $value]}
        set data(-fontset) $value
        uplevel #0 [list ::artist_source $file]
        tixPref:InitFontSet:$value
        if {[llength [info commands ::artist_tix_fontset_fonts]]} {::artist_tix_fontset_fonts}
        tixPref:SetFontSet:$value
    }
    rename ::tixAppContext:initstyle ::tixAppContext:initstyle__tix843
    proc ::tixAppContext:initstyle {w} {
        upvar #0 $w data
        set data(-scheme) [expr {[info exists ::env(ARTIST_TIX_SCHEME)] ? $::env(ARTIST_TIX_SCHEME) : "TixGray"}]
        set data(-fontset) [expr {[info exists ::env(ARTIST_TIX_FONTSET)] ? $::env(ARTIST_TIX_FONTSET) : "14Point"}]
        return [::tixAppContext:initstyle__tix843 $w]
    }
}
# -- 5. font sizes: Tk 8.0's negative sizes are cell heights -------------------------------------------------------------------------------
# The scripts make their fonts with negative (pixel) sizes (startup.itk: `font create EV_12 -family helvetica -size -14`, `default` -16 ...) and the
# fontset with XLFD pixel sizes (`-*-helvetica-medium-r-normal-*-14-*`). Tk 8.0 on Windows passed the pixel size to GDI as a positive lfHeight, the
# CELL height (ascent + descent), so the glyphs were smaller than Tk 8.6 draws them (8.6 passes it as the em height): measured with the unit's
# TIXWISH.EXE (Tk 8.0.3), {helvetica -14} is Arial 8 pt, linespace 14, "BannerMainGroup" 87 pixels; Tk 8.6 makes it Arial 10 pt, linespace 16,
# 116 pixels. GDI's cell-height rule is: the largest em size whose line spacing fits the requested height. That rule, applied here to a negative
# size given to `font create` / `font configure` (and to the fontset's XLFD pixel sizes), reproduces Tk 8.0's width and line spacing exactly for
# helvetica, courier and times, normal and bold, -6 to -26 (each size compared with `font measure` / `font metrics` in both). Positive (point)
# sizes are unchanged. ARTIST_TK80_FONT_SIZES=0 turns this off.
proc ::artist_cell_size {family weight slant cell} {
    set key [list $family $weight $slant $cell]
    if {[info exists ::artist_cell_sizes($key)]} {return $::artist_cell_sizes($key)}
    set em $cell
    for {set m $cell} {$m > 1} {incr m -1} {
        if {[::artist_font_tk metrics [list $family -$m $weight $slant] -linespace] <= $cell} {set em $m; break}
    }
    set ::artist_cell_sizes($key) $em
    return $em
}
proc ::artist_font_tk80_options {options} {
    # -size -n -> -size -m (cell height n), using the -family / -weight / -slant given in the same call
    if {[llength $options] % 2} {return $options}
    if {![dict exists $options -size]} {return $options}
    set size [dict get $options -size]
    if {![string is integer -strict $size] || $size >= 0} {return $options}
    set family [expr {[dict exists $options -family] ? [dict get $options -family] : "helvetica"}]
    set weight [expr {[dict exists $options -weight] ? [dict get $options -weight] : "normal"}]
    set slant [expr {[dict exists $options -slant] ? [dict get $options -slant] : "roman"}]
    dict set options -size -[::artist_cell_size $family $weight $slant [expr {-$size}]]
    return $options
}
if {![info exists ::env(ARTIST_TK80_FONT_SIZES)] || $::env(ARTIST_TK80_FONT_SIZES) ne "0"} {
    rename ::font ::artist_font_tk
    proc ::font {args} {
        set verb [lindex $args 0]
        if {$verb eq "create" && [llength $args] % 2 == 0} {
            # font create name ?options?
            set options [lrange $args 2 end]
            return [::artist_font_tk create [lindex $args 1] {*}[::artist_font_tk80_options $options]]
        }
        if {$verb eq "create" && [string match -* [lindex $args 1]]} {
            return [::artist_font_tk create {*}[::artist_font_tk80_options [lrange $args 1 end]]]
        }
        if {$verb eq "configure" && [llength $args] > 3 && [llength $args] % 2 == 0} {
            set name [lindex $args 1]
            set options [::artist_font_tk actual $name]
            foreach {k v} [lrange $args 2 end] {dict set options $k $v}
            set given [dict create]
            foreach {k v} [lrange $args 2 end] {dict set given $k $v}
            if {[dict exists $given -size]} {dict set given -size [dict get [::artist_font_tk80_options $options] -size]}
            return [::artist_font_tk configure $name {*}$given]
        }
        return [uplevel 1 [linsert $args 0 ::artist_font_tk]]
    }
    # the fontset's XLFD names (tixOption(font) ...) become Tk font descriptions with the cell-height size; called by config-fontset (section 4)
    proc ::artist_tix_fontset_fonts {} {
        global tixOption
        foreach key [array names tixOption *font] {
            set xlfd $tixOption($key)
            set f [split $xlfd -]
            if {[llength $f] < 8 || ![string is integer -strict [lindex $f 7]]} continue
            set family [lindex $f 2]
            set weight [expr {[string match -nocase bold* [lindex $f 3]] ? "bold" : "normal"}]
            set slant [expr {[string match -nocase {[io]} [lindex $f 4]] ? "italic" : "roman"}]
            set tixOption($key) [list $family -[::artist_cell_size $family $weight $slant [lindex $f 7]] $weight $slant]
        }
    }
}
