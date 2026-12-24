# UI themes for Videlicet Artist (docs/ARTIST_THEMES.md). Our code; Vizrt's scripts are not touched.
#
# The stock Viz Artist look ("Viz Classic") is the default and stays exactly as the scripts make it: with Classic nothing below changes Tk. A theme is opt-in:
#   videlicet-artist ... --theme lab-dark            (this run; also: lab-white, classic, a theme's name, or the path of a .json theme file)
#   <config-dir>/videlicet-artist-ui.cfg             (the saved choice: `theme = lab-dark`; written by the Theme menu, a right click on the version text
#                                                     at the bottom right of the main window)
# The built-in themes are DoMaCB's "Lab Dark" and "Lab White" (Lab Light), ported from DoMaCB's src/Theme.cpp (the user's own app; colours, accent and the
# flat, square house style). Extra themes are JSON files in DoMaCB's format ({"name", "base", "shadow", "gap", "colors": {...}}), read from
# tools/artist-tcl/themes, $EUK_THEMES, ~/.euk/themes (DoMaCB's own user folder) and <config-dir>/themes (later files replace earlier ones of the same name).
#
# How a theme reaches the widgets (the scripts colour them in three ways):
#   1. the option database: the `option` command is wrapped, so the colours Tix's scheme and main\startup.itk add are mapped to the theme as they are added
#      (Tix's scheme is re-added through the wrapper when the theme starts, it ran before this file);
#   2. explicit colours (`-background red`, `-selectcolor #71C671`, canvas `-fill black`): the host's `artist_theme` command rewrites them on their way into
#      Tk, from tables this file fills (class of the option -> stock colour -> theme colour; src/artist/theme_remap.cpp);
#   3. what Tk draws natively on Windows (scrollbars) is replaced by themed ttk scrollbars; tixOption (read by some scripts) gets theme values.
# Stock colours keep their meaning: the green of an active (selected) button becomes the theme's accent, the yellow of a switched-on toggle its amber, the red of
# the Log button / warnings its red, the blue selection its selection colour; each is mixed into the panel colour until the theme's text reads on it (4.5:1).

namespace eval ::artist_theme {
    variable dir [file dirname [file normalize [info script]]]
    variable themes [dict create]       ;# id -> theme dict (DoMaCB roles + name, file, shadow, gap)
    variable order {}                   ;# ids in load order
    variable problems {}                ;# theme files that could not be read fully
    variable current ""                 ;# active theme id; "" = Viz Classic
    variable roles [dict create]        ;# the Tk roles of the active theme (derive)
    variable tables [dict create]       ;# class -> {stock theme ...}
    variable settings_file ""
    variable choice ""                  ;# the saved choice (menu)

    # DoMaCB's colour roles (src/Theme.hpp), in the order of its theme files
    variable role_names {background panel panelShadow field fieldHover fieldActive text textDim accent accentText malignant benign healthy viewport
        synKeyword synString synNumber synComment synCall synKey}

    # The scripts' palette: every colour literal of main\*.itk / library\everest that reaches a colour option, the values Tix's WmDefault scheme and Tk put in
    # the option database on Windows, and the tixOption values. Each is a key of the remap tables (class, stock value); the census of a full tour of the views
    # (docs/ARTIST_THEMES.md) found no others. Grey values are classified by lightness, chromatic ones by hue, see stock_role.
    variable palette {
        bg {black #000000 #202020 white #FFFFFF #ffffff #E9E9E9 #D0D0D0 #CBCBCB #C4C2C4 #c0c0c0 #C0C0C0 #B0C0B0 #b0c0b0 #C0C0A0 #818181 #707070 #606060
            gray grey lightgray lightgrey darkgrey darkgray gray55 gray77 gray86 gray92 gray95 lightgray
            #D1D1D1 #B1B1B1 #7070C0 #d1d1d1 #b1b1b1 #7070c0 #BFBFBF #7F7F7F #FAFAFA #bfbfbf #7f7f7f #fafafa
            SystemButtonFace SystemWindow SystemMenu SystemScrollbar SystemHighlight SystemButtonHighlight SystemButtonShadow SystemWindowFrame SystemInfoBackground
            red #F00000 #B00000 darkred orange yellow #ffff60 green darkgreen #71C671 #C6C641 blue darkblue lightblue purple
            #B09090 #A0A080 #A080A0 #A08080 #A040A0 #80A0A0 #8080A0 #40A0A0}
        fg {#131313 black #000000 white #FFFFFF #ffffff #606060 gray grey gray55 #FBA401 red #F00000 #B00000 darkred orange yellow green darkgreen blue darkblue
            purple SystemButtonText SystemWindowText SystemMenuText SystemDisabledText SystemGrayText SystemHighlightText SystemInfoText}
        activefg {black #000000 white SystemButtonText SystemHighlightText SystemMenuText SystemWindowText}
        activebg {#b0c0b0 #B0C0B0 SystemButtonFace SystemHighlight gray86 SystemMenu white lightgray}
        selectfg {#FFFFFF #ffffff white #000000 black SystemHighlightText SystemWindowText}
        selectbg {lightgray lightgrey lightblue SystemHighlight gray77 blue darkblue #7070C0 #7070c0}
        select {#71C671 #C6C641 yellow SystemWindow white #ffffff green}
        ink {black #000000 white gray grey lightgrey lightgray darkgrey red #F00000 darkred blue darkblue green darkgreen yellow orange purple #D0D0D0
             #CBCBCB #E9E9E9}
    }
    # option-database resource names (lower case) -> remap class; anything else is not a colour
    variable resource_class {
        background bg foreground fg activebackground activebg activeforeground activefg selectbackground selectbg selectforeground selectfg selectcolor select
        disabledforeground fg insertbackground fg highlightcolor fg highlightbackground bg troughcolor bg readonlybackground bg disabledbackground bg
        inactivebackground bg inactiveselectbackground selectbg seperatorbg bg separatorbg bg handlebg bg separatoractivebg activebg handleactivebg activebg
        buttonbackground bg
    }
}

# ---- colours ------------------------------------------------------------------------------------------------------------------------------------------------------
# {r g b} 0..255 of #rgb / #rrggbb / #rrggbbaa (alpha dropped: Tk has none) or of any name Tk knows (winfo rgb, 16 bit)
proc ::artist_theme::rgb {colour} {
    if {[regexp {^#([0-9a-fA-F]{3})$} $colour -> h]} {
        return [lmap c [split $h ""] {expr {[scan $c %x] * 17}}]
    }
    if {[regexp {^#([0-9a-fA-F]{4})([0-9a-fA-F]{4})([0-9a-fA-F]{4})$} $colour -> r g b]} {
        # Tk's 48 bit form (#rrrrggggbbbb): the top byte of each channel
        return [list [scan [string range $r 0 1] %x] [scan [string range $g 0 1] %x] [scan [string range $b 0 1] %x]]
    }
    if {[regexp {^#([0-9a-fA-F]{2})([0-9a-fA-F]{2})([0-9a-fA-F]{2})([0-9a-fA-F]{2})?$} $colour -> r g b]} {
        return [list [scan $r %x] [scan $g %x] [scan $b %x]]
    }
    if {[llength [info commands winfo]] && ![catch {winfo rgb . $colour} v]} {
        return [lmap c $v {expr {$c >> 8}}]
    }
    error "not a colour: $colour"
}
# Tk's 48 bit form (#rrrrggggbbbb) of a colour: the spelling of every colour a theme gives Tk. The scripts, Tix and Tk never write colours this way, so a theme
# colour that comes back to the remap (`$w configure -bg [option get ...]`, a value read with cget and set again) is never taken for a stock colour.
proc ::artist_theme::tk {colour} {
    return [format #%04x%04x%04x {*}[lmap c [rgb $colour] {expr {$c * 257}}]]
}
proc ::artist_theme::hex {rgb} {
    return [format #%02x%02x%02x {*}[lmap c $rgb {expr {max(0, min(255, int(round($c))))}}]]
}
# a over b, a's weight t
proc ::artist_theme::mix {a b t} {
    set out {}
    foreach x [rgb $a] y [rgb $b] {lappend out [expr {$x * $t + $y * (1.0 - $t)}]}
    return [hex $out]
}
proc ::artist_theme::invert {c} {return [hex [lmap x [rgb $c] {expr {255 - $x}}]]}
# WCAG relative luminance and contrast ratio
proc ::artist_theme::luminance {c} {
    set l {}
    foreach x [rgb $c] {
        set s [expr {$x / 255.0}]
        lappend l [expr {$s <= 0.03928 ? $s / 12.92 : pow(($s + 0.055) / 1.055, 2.4)}]
    }
    lassign $l r g b
    return [expr {0.2126 * $r + 0.7152 * $g + 0.0722 * $b}]
}
proc ::artist_theme::contrast {a b} {
    set la [luminance $a]
    set lb [luminance $b]
    if {$la < $lb} {lassign [list $la $lb] lb la}
    return [expr {($la + 0.05) / ($lb + 0.05)}]
}
# hue (degrees), saturation, lightness (0..1) of a colour
proc ::artist_theme::hsl {c} {
    lassign [lmap x [rgb $c] {expr {$x / 255.0}}] r g b
    set mx [expr {max($r, $g, $b)}]
    set mn [expr {min($r, $g, $b)}]
    set l [expr {($mx + $mn) / 2.0}]
    set d [expr {$mx - $mn}]
    if {$d < 1e-6} {return [list 0 0 $l]}
    set s [expr {$l > 0.5 ? $d / (2.0 - $mx - $mn) : $d / ($mx + $mn)}]
    if {$mx == $r} {
        set h [expr {60.0 * fmod(($g - $b) / $d + 6.0, 6.0)}]
    } elseif {$mx == $g} {
        set h [expr {60.0 * (($b - $r) / $d + 2.0)}]
    } else {
        set h [expr {60.0 * (($r - $g) / $d + 4.0)}]
    }
    return [list $h $s $l]
}
# A state colour as a face: `c` mixed into `panel`, as strong as possible (DoMaCB's selected header is the accent at 0.55 over the panel) while `text` keeps 4.5:1 on it.
proc ::artist_theme::face {c panel text} {
    foreach t {0.55 0.5 0.45 0.4 0.35 0.3 0.25 0.2 0.15} {
        set f [mix $c $panel $t]
        if {[contrast $text $f] >= 4.5} {return $f}
    }
    return [mix $c $panel 0.1]
}
# A colour as text on `bg`: `c` moved toward `text` until it reads (4.5:1).
proc ::artist_theme::ink {c bg text} {
    foreach t {1.0 0.9 0.8 0.7 0.6 0.5 0.4 0.3 0.2 0.1 0.0} {
        set f [mix $c $text $t]
        if {[contrast $f $bg] >= 4.5} {return $f}
    }
    return $text
}

# ---- the theme colour of our own drawing -------------------------------------------------------------------------------------------------------------------------
# A role of the active theme, or `classic` with no theme (togl_anim.tcl's animation canvas and other stand-in widgets of the host).
proc ::artist_theme::role {name classic} {
    variable current
    variable roles
    if {$current eq "" || ![dict exists $roles $name]} {return $classic}
    return [dict get $roles $name]
}

# togl_anim.tcl (the Stage editor's animation area, a Tk canvas following togl's GL drawing) draws in the classic GL clear colours: a 0.69 grey field,
# 0.5 grey grid, 0.31 / 0.42 tracks, black text / ticks / event keys and coloured keys, playhead and selection. Under a theme they take the theme's
# roles: the field is the viewport (Lab Dark #0b0b0b, Lab White #f4f4f4), the grid panelShadow, the tracks fieldActive, black text and keys the text;
# the hues keep their meaning - red the alert colour, yellow the toggle (benign), green healthy, cyan / blue the accent (selection) and
# violet the syntax keyword colour.
proc ::artist_theme::map_canvas {r g b} {
    variable current
    variable roles
    variable canvas_cache
    set classic [format #%02x%02x%02x [expr {int($r * 255 + 0.5)}] [expr {int($g * 255 + 0.5)}] [expr {int($b * 255 + 0.5)}]]
    if {$current eq "" || ![dict exists $roles viewport]} {return $classic}
    if {![info exists canvas_cache]} {set canvas_cache [dict create]}
    set key "$r,$g,$b"
    if {[dict exists $canvas_cache $key]} {return [dict get $canvas_cache $key]}
    lassign [hsl $classic] h s l
    if {$s < 0.15} {
        if {$l >= 0.65} {set out [dict get $roles viewport]} elseif {$l >= 0.45} {set out [dict get $roles panelShadow]} elseif {$l >= 0.28} {set out [dict get $roles fieldActive]} else {set out [dict get $roles text]}
    } elseif {$h < 20 || $h >= 335} {
        set out [dict get $roles alertText]
    } elseif {$h < 70} {
        set out [dict get $roles warnText]
    } elseif {$h < 170} {
        set out [dict get $roles okText]
    } elseif {$h < 265} {
        set out [dict get $roles accent]
    } else {
        set out [dict get $roles violetText]
    }
    dict set canvas_cache $key $out
    return $out
}

# The stock monochrome grey button pictures (INFO.PPM, EXIT.PPM, DOWN.PPM, the eye / lock / + / - toolbar icons: light grey tiles with dark glyphs)
# of the real UI (every Tk photo image created by the scripts): their light grey becomes the theme's panel, their dark glyph the theme's text,
# anti-aliased pixels the blend. Coloured artwork (the orange / black icons of the tree, Function pool and toolbars) is left alone, as are photos
# (photos, plates, colour pickers) and empty black images.
proc ::artist_theme::recolor_grey_images {} {
    variable roles
    variable grey_done
    if {![dict exists $roles panel] || ![dict exists $roles text]} {return 0}
    if {![info exists grey_done] || [string length $grey_done] == 0} {set grey_done [dict create]}
    lassign [rgb [dict get $roles panel]] pr pg pb
    lassign [rgb [dict get $roles text]] tr tg tb
    set done 0
    foreach img [image names] {
        if {[dict exists $grey_done $img]} continue
        if {[catch {image type $img} type] || $type ne "photo"} continue
        if {[catch {set iw [image width $img]; set ih [image height $img]}]} continue
        if {$iw < 2 || $ih < 2 || $iw * $ih > 8192} continue
        set step [expr {max(1, max($iw, $ih) / 8)}]
        set n 0; set light 0; set dark 0; set grey 1
        for {set y 0} {$y < $ih && $grey} {incr y $step} {
            for {set x 0} {$x < $iw} {incr x $step} {
                if {[catch {$img get $x $y} c]} {set grey 0; break}
                lassign $c r g b
                if {max($r, $g, $b) - min($r, $g, $b) > 24} {set grey 0; break}
                set l [expr {0.299 * $r + 0.587 * $g + 0.114 * $b}]
                if {$l >= 120 && $l <= 235} {incr light}
                if {$l <= 80} {incr dark}
                incr n
            }
        }
        if {!$grey || $n == 0 || $light < 0.2 * $n || $dark < 0.01 * $n} continue
        set rows {}
        for {set y 0} {$y < $ih} {incr y} {
            set row {}
            for {set x 0} {$x < $iw} {incr x} {
                lassign [$img get $x $y] r g b
                set l [expr {0.299 * $r + 0.587 * $g + 0.114 * $b}]
                set t [expr {min(1.0, max(0.0, $l / 191.0))}]
                lappend row [format #%02x%02x%02x [expr {int($pr * $t + $tr * (1.0 - $t) + 0.5)}] \
                    [expr {int($pg * $t + $tg * (1.0 - $t) + 0.5)}] [expr {int($pb * $t + $tb * (1.0 - $t) + 0.5)}]]
            }
            lappend rows $row
        }
        if {![catch {$img put $rows -to 0 0}]} {dict set grey_done $img 1; incr done}
    }
    return $done
}

# A face for text `fg`: `c` deepened (toward black for light text, toward white for dark text) until `fg` reads on it (4.5:1); `c` itself when it already does.
proc ::artist_theme::under {c fg} {
    set away [expr {[luminance $fg] > 0.4 ? "#000000" : "#ffffff"}]
    foreach t {1.0 0.95 0.9 0.85 0.8 0.75 0.7 0.65 0.6 0.5 0.4 0.3 0.2 0.1 0.0} {
        set f [mix $c $away $t]
        if {[contrast $fg $f] >= 4.5} {return $f}
    }
    return $away
}

# ---- the themes -------------------------------------------------------------------------------------------------------------------------------------------------
# DoMaCB src/Theme.cpp labDark(): flat and square, panels of one grey on a much darker background, each with a hard offset shadow in a grey between the two.
proc ::artist_theme::lab_dark {} {
    return [dict create name "Lab Dark" file "" shadow 4 gap 8 \
        background #121212 panel #262626 panelShadow #3c3c3c field #1c1c1c fieldHover #333333 fieldActive #3d3d3d \
        text #e4e4e4 textDim #8c8c8c accent #5fb3a8 accentText #0e1a18 malignant #e0614f benign #d9a441 healthy #6fbf73 viewport #0b0b0b \
        synKeyword #c792c9 synString #a8c98a synNumber #e3a86b synComment #6f6f6f synCall #7fb8e0 synKey #9fd3cb]
}
# DoMaCB labWhite(): "just invert that": every grey of Lab Dark flips; the hues stay, a little deeper for contrast.
proc ::artist_theme::lab_white {} {
    set t [lab_dark]
    dict set t name "Lab White"
    foreach r {background panel panelShadow field fieldHover fieldActive text textDim viewport} {
        dict set t $r [invert [dict get $t $r]]
    }
    foreach {r c} {accent #2f8a7f accentText #f2fbfa malignant #c0412f benign #a8740f healthy #3d8c41 synKeyword #8a3c8f synString #4d7a2a synNumber #a85a14
                   synComment #8a8a8a synCall #1f6aa0 synKey #24766c} {
        dict set t $r $c
    }
    return $t
}
# "Lab Dark" -> lab-dark
proc ::artist_theme::id_of {name} {
    return [string trim [regsub -all {[^a-z0-9]+} [string tolower $name] -] -]
}

# A small JSON reader for theme files: objects, strings, numbers, true / false / null, arrays. Objects become dicts.
proc ::artist_theme::json_parse {text} {
    set pos 0
    set v [json_value $text pos]
    json_ws $text pos
    if {$pos != [string length $text]} {error "text after the JSON value at offset $pos"}
    return $v
}
proc ::artist_theme::json_ws {text posVar} {
    upvar 1 $posVar pos
    while {$pos < [string length $text] && [string is space [string index $text $pos]]} {incr pos}
}
proc ::artist_theme::json_value {text posVar} {
    upvar 1 $posVar pos
    json_ws $text pos
    set c [string index $text $pos]
    switch -- $c {
        "\{" {
            incr pos
            set d [dict create]
            json_ws $text pos
            if {[string index $text $pos] eq "\}"} {incr pos; return $d}
            while 1 {
                json_ws $text pos
                if {[string index $text $pos] ne "\""} {error "expected a key at offset $pos"}
                set k [json_value $text pos]
                json_ws $text pos
                if {[string index $text $pos] ne ":"} {error "expected : at offset $pos"}
                incr pos
                dict set d $k [json_value $text pos]
                json_ws $text pos
                set c [string index $text $pos]
                incr pos
                if {$c eq "\}"} {return $d}
                if {$c ne ","} {error "expected , or \} at offset [expr {$pos - 1}]"}
            }
        }
        "\[" {
            incr pos
            set l {}
            json_ws $text pos
            if {[string index $text $pos] eq "\]"} {incr pos; return $l}
            while 1 {
                lappend l [json_value $text pos]
                json_ws $text pos
                set c [string index $text $pos]
                incr pos
                if {$c eq "\]"} {return $l}
                if {$c ne ","} {error "expected , or \] at offset [expr {$pos - 1}]"}
            }
        }
        "\"" {
            incr pos
            set s ""
            while {$pos < [string length $text]} {
                set c [string index $text $pos]
                incr pos
                if {$c eq "\""} {return $s}
                if {$c eq "\\"} {
                    set e [string index $text $pos]
                    incr pos
                    switch -- $e {
                        n {append s \n} t {append s \t} r {append s \r} b {append s \b} f {append s \f}
                        u {append s [format %c 0x[string range $text $pos [expr {$pos + 3}]]]; incr pos 4}
                        default {append s $e}
                    }
                } else {
                    append s $c
                }
            }
            error "unterminated string"
        }
        default {
            if {[regexp -start $pos {\A-?[0-9]+(\.[0-9]+)?([eE][-+]?[0-9]+)?} $text num]} {
                incr pos [string length $num]
                return $num
            }
            foreach {word value} {true 1 false 0 null ""} {
                if {[string range $text $pos [expr {$pos + [string length $word] - 1}]] eq $word} {
                    incr pos [string length $word]
                    return $value
                }
            }
            error "unexpected character '$c' at offset $pos"
        }
    }
}

# Reads one theme file (DoMaCB's loadThemes rules: start from Lab Dark, or from "base"; "name" defaults to the file name; unknown colours are problems)
proc ::artist_theme::read_theme_file {path} {
    variable themes
    variable problems
    variable role_names
    set f [open $path r]
    fconfigure $f -encoding utf-8
    set text [read $f]
    close $f
    set v [json_parse $text]
    if {[catch {dict size $v}]} {error "not a JSON object"}
    set t [lab_dark]
    if {[dict exists $v base]} {
        set base [id_of [dict get $v base]]
        if {[dict exists $themes $base]} {
            set t [dict get $themes $base]
        } else {
            lappend problems "$path: unknown base theme '[dict get $v base]'"
        }
    }
    dict set t name [file rootname [file tail $path]]
    if {[dict exists $v name]} {dict set t name [dict get $v name]}
    dict set t file $path
    foreach k {shadow gap} {
        if {[dict exists $v $k] && [string is double -strict [dict get $v $k]]} {dict set t $k [dict get $v $k]}
    }
    if {[dict exists $v colors]} {
        dict for {k c} [dict get $v colors] {
            if {$k ni $role_names} {
                lappend problems "$path: unknown colour '$k'"
            } elseif {![regexp {^#([0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$} $c]} {
                lappend problems "$path: colour '$k' is not #rgb/#rrggbb/#rrggbbaa"
            } else {
                dict set t $k [hex [rgb $c]]
            }
        }
    }
    return $t
}

proc ::artist_theme::theme_dirs {} {
    variable dir
    set dirs [list [file join $dir themes]]
    if {[info exists ::env(EUK_THEMES)]} {lappend dirs $::env(EUK_THEMES)}
    if {[info exists ::env(USERPROFILE)]} {lappend dirs [file join $::env(USERPROFILE) .euk themes]}
    if {[info exists ::artist_config_dir] && $::artist_config_dir ne ""} {lappend dirs [file join $::artist_config_dir themes]}
    return $dirs
}

# Built-ins first, then every readable theme file found (later names replace earlier), as DoMaCB's loadThemes.
proc ::artist_theme::load_themes {{dirs ""}} {
    variable themes
    variable order
    variable problems
    set themes [dict create]
    set order {}
    set problems {}
    foreach t [list [lab_dark] [lab_white]] {
        set id [id_of [dict get $t name]]
        dict set themes $id $t
        lappend order $id
    }
    if {$dirs eq ""} {set dirs [theme_dirs]}
    foreach d $dirs {
        if {$d eq "" || ![file isdirectory $d]} continue
        foreach path [lsort [glob -nocomplain -directory $d *.json]] {
            if {[catch {read_theme_file $path} t]} {
                lappend problems "$path: $t"
                continue
            }
            set id [id_of [dict get $t name]]
            if {$id ni $order} {lappend order $id}
            dict set themes $id $t
        }
    }
    return $order
}

# "classic" / "" -> ""; an id, a name or a .json path -> the theme's id (a path is loaded first); error when unknown
proc ::artist_theme::resolve {request} {
    variable themes
    variable order
    set request [string trim $request]
    if {$request eq "" || [id_of $request] in {classic viz-classic viz none default}} {return ""}
    if {[string match -nocase *.json $request] && [file exists $request]} {
        set t [read_theme_file $request]
        set id [id_of [dict get $t name]]
        if {$id ni $order} {lappend order $id}
        dict set themes $id $t
        return $id
    }
    set id [id_of $request]
    if {$id eq "lab-light"} {set id lab-white}  ;# the name the user knows Lab White by
    if {[dict exists $themes $id]} {return $id}
    error "unknown theme '$request' (known: classic [join $order { }])"
}

# ---- roles: DoMaCB's colours as the parts of the Artist UI -------------------------------------------------------------------------------------------------------
proc ::artist_theme::derive {t} {
    set panel [dict get $t panel]
    set text [dict get $t text]
    set r [dict create]
    foreach k {background panel panelShadow field fieldHover fieldActive text textDim accent accentText viewport} {dict set r $k [dict get $t $k]}
    # the selection (lists, trees, text): accent with accentText on it, the accent deepened where the pair is below 4.5:1 (Lab White's is 3.9:1 in DoMaCB)
    dict set r select [under [dict get $t accent] [dict get $t accentText]]
    # the faces of state buttons: selected radio button (stock green) = accent, switched-on toggle (stock yellow) = benign, alert (stock red) = malignant;
    # healthy and the blues / purples of category colours as faces too
    dict set r on [face [dict get $t accent] $panel $text]
    dict set r toggle [face [dict get $t benign] $panel $text]
    dict set r alert [face [dict get $t malignant] $panel $text]
    dict set r okFace [face [dict get $t healthy] $panel $text]
    dict set r infoFace [face [dict get $t synCall] $panel $text]
    dict set r violetFace [face [dict get $t synKeyword] $panel $text]
    # state colours as text / lines on the panel
    dict set r alertText [ink [dict get $t malignant] $panel $text]
    dict set r warnText [ink [dict get $t benign] $panel $text]
    dict set r okText [ink [dict get $t healthy] $panel $text]
    dict set r infoText [ink [dict get $t synCall] $panel $text]
    dict set r violetText [ink [dict get $t synKeyword] $panel $text]
    return $r
}

# The theme colour of a stock colour `value` used as option class `cls` (bg fg activebg activefg selectbg selectfg select ink).
proc ::artist_theme::stock_role {cls value roles} {
    # exceptions first: the scripts' own palette (main\startup.itk) and Tix's
    set exact {
        bg,black background bg,#000000 background bg,#202020 field
        bg,#d1d1d1 field bg,#b1b1b1 panel bg,#7070c0 select bg,#B0C0B0 field bg,#b0c0b0 fieldHover bg,#C0C0A0 field bg,#71C671 on bg,#C6C641 toggle
        bg,#E9E9E9 panel bg,#D0D0D0 fieldActive bg,#CBCBCB fieldActive
        bg,SystemHighlight select bg,lightblue select bg,#7070C0 select bg,#D1D1D1 field bg,#B1B1B1 panel bg,#FAFAFA field bg,#fafafa field bg,SystemWindow field bg,SystemInfoBackground fieldActive bg,#ffff60 toggle
        bg,SystemButtonShadow panelShadow bg,SystemButtonHighlight fieldActive bg,SystemWindowFrame panelShadow
        fg,#131313 textDim fg,#FBA401 text fg,SystemHighlightText accentText fg,SystemDisabledText textDim fg,SystemGrayText textDim fg,#606060 textDim fg,gray55 textDim
        select,#71C671 on select,green on select,#C6C641 toggle select,yellow toggle
        activebg,#b0c0b0 fieldHover activebg,#B0C0B0 fieldHover activebg,SystemHighlight select
        activefg,SystemHighlightText accentText
        ink,white field ink,#E9E9E9 panel ink,#CBCBCB fieldActive ink,#D0D0D0 fieldHover
    }
    if {[dict exists $exact $cls,$value]} {return [dict get $roles [dict get $exact $cls,$value]]}
    switch -- $cls {
        selectbg {return [dict get $roles select]}
        selectfg {return [dict get $roles accentText]}
        activefg {return [dict get $roles text]}
    }
    lassign [hsl $value] h s l
    set chromatic [expr {$s > 0.3 && $l > 0.12 && $l < 0.9}]
    if {$chromatic} {
        # by hue family
        if {$h < 20 || $h >= 335} {set fam red} elseif {$h < 70} {set fam yellow} elseif {$h < 170} {set fam green} elseif {$h < 265} {set fam blue} else {set fam violet}
        switch -- $cls {
            bg - activebg - select {
                if {$s < 0.45} {
                    # muted category colours (the Stage editor's track styles, #A08080 ...): keep the hue, as a face on the theme's panel
                    return [face $value [dict get $roles panel] [dict get $roles text]]
                }
                return [dict get $roles [dict get {red alert yellow toggle green on blue infoFace violet violetFace} $fam]]
            }
            default {
                return [dict get $roles [dict get {red alertText yellow warnText green okText blue infoText violet violetText} $fam]]
            }
        }
    }
    # neutral greys by lightness
    switch -- $cls {
        bg - select {
            if {$l >= 0.97} {return [dict get $roles field]}
            if {$l >= 0.6} {return [dict get $roles panel]}
            if {$l >= 0.3} {return [dict get $roles fieldActive]}
            if {$l >= 0.1} {return [dict get $roles field]}
            return [dict get $roles background]
        }
        activebg {return [dict get $roles fieldHover]}
        ink {
            if {$l >= 0.75} {return [dict get $roles fieldActive]}
            if {$l >= 0.35} {return [dict get $roles textDim]}
            return [dict get $roles text]
        }
        default {
            # fg: black and white text both become the theme's text; mid greys (disabled) its dim text
            if {$l >= 0.3 && $l < 0.65} {return [dict get $roles textDim]}
            return [dict get $roles text]
        }
    }
}

# class -> {stock theme ...} for every palette entry
proc ::artist_theme::build_tables {roles} {
    variable palette
    set out [dict create]
    dict for {cls values} $palette {
        set pairs {}
        foreach v [lsort -unique $values] {
            if {[catch {stock_role $cls $v $roles} to]} continue  ;# a system colour name this Tk does not know
            lappend pairs $v [tk $to]
        }
        dict set out $cls $pairs
    }
    return $out
}

# a colour for option class `cls`: the table entry, else (option database only, never the C side) the same rules as the palette
proc ::artist_theme::map_colour {cls value} {
    variable tables
    variable roles
    variable current
    if {[info exists ::env(ARTIST_THEME_CENSUS)]} {incr ::artist_theme::option_census([list $cls $value])}
    if {$current eq ""} {return $value}
    if {[dict exists $tables $cls]} {
        set t [dict get $tables $cls]
        if {[dict exists $t $value]} {return [dict get $t $value]}
    }
    if {[string length $value] == 13 && [string index $value 0] eq "#"} {return $value}  ;# already a theme colour
    if {[catch {stock_role $cls $value $roles} to]} {return $value}
    return [tk $to]
}

# ---- settings ---------------------------------------------------------------------------------------------------------------------------------------------------
proc ::artist_theme::settings_path {} {
    if {[info exists ::artist_config_dir] && $::artist_config_dir ne ""} {return [file join $::artist_config_dir videlicet-artist-ui.cfg]}
    return ""
}
proc ::artist_theme::read_setting {} {
    set p [settings_path]
    if {$p eq "" || ![file readable $p]} {return ""}
    set f [open $p r]
    set lines [split [read $f] \n]
    close $f
    foreach line $lines {
        if {[regexp {^\s*theme\s*=\s*(.*?)\s*$} $line -> v]} {return $v}
    }
    return ""
}
proc ::artist_theme::write_setting {id} {
    set p [settings_path]
    if {$p eq ""} {error "no configuration directory"}
    set v [expr {$id eq "" ? "classic" : $id}]
    set f [open $p w]
    puts $f "# Videlicet Artist UI settings (docs/ARTIST_THEMES.md). theme = classic | lab-dark | lab-white | <name of a JSON theme>"
    puts $f "theme = $v"
    close $f
}

# ---- applying a theme -------------------------------------------------------------------------------------------------------------------------------------------
# Tk / Tix widget creation commands whose widgets the remap covers (the scripts' own and those Tix and itk create inside their mega widgets)
variable ::artist_theme::widget_commands {button label frame radiobutton checkbutton entry text canvas listbox scale menu menubutton toplevel message
    labelframe spinbox panedwindow tixHList tixTList tixInputOnly tixGrid tixDisplayStyle}

proc ::artist_theme::option_wrapper {args} {
    if {[lindex $args 0] eq "add" && [llength $args] in {3 4}} {
        set pattern [lindex $args 1]
        set resource [string tolower [lindex [split [string map {* .} $pattern] .] end]]
        variable resource_class
        if {[dict exists $resource_class $resource]} {
            lset args 2 [map_colour [dict get $resource_class $resource] [lindex $args 2]]
        }
    }
    return [uplevel 1 [list ::artist_theme::tk_option {*}$args]]
}

# themed ttk scrollbars instead of the native Windows ones (which ignore every colour option): a `scrollbar` command that makes a ttk::scrollbar and drops
# the classic options it does not have
variable ::artist_theme::classic_scrollbar_options {-activebackground -activerelief -background -bg -borderwidth -bd -elementborderwidth -highlightbackground
    -highlightcolor -highlightthickness -jump -relief -repeatdelay -repeatinterval -troughcolor -width}
proc ::artist_theme::scrollbar_args {words} {
    variable classic_scrollbar_options
    set out {}
    foreach {k v} $words {
        if {$k in $classic_scrollbar_options} continue
        lappend out $k $v
    }
    return $out
}
proc ::artist_theme::scrollbar {path args} {
    set opts [scrollbar_args $args]
    set orient vertical
    if {[dict exists $opts -orient]} {set orient [dict get $opts -orient]}
    set style [expr {[string match h* $orient] ? "Artist.Horizontal.TScrollbar" : "Artist.Vertical.TScrollbar"}]
    ::ttk::scrollbar $path -style $style {*}$opts
    rename ::$path ::artist_theme::sb::$path
    interp alias {} ::$path {} ::artist_theme::scrollbar_cmd $path
    bind $path <Destroy> +[list ::artist_theme::scrollbar_gone %W $path]
    return $path
}
namespace eval ::artist_theme::sb {}
proc ::artist_theme::scrollbar_cmd {path sub args} {
    switch -glob -- $sub {
        conf* {
            if {[llength $args] == 1 && [lindex $args 0] in $::artist_theme::classic_scrollbar_options} {
                set o [lindex $args 0]
                return [list $o [string range $o 1 end] {} {} [scrollbar_classic_value $o]]
            }
            if {[llength $args] > 1} {set args [scrollbar_args $args]}
            return [uplevel 1 [list ::artist_theme::sb::$path configure {*}$args]]
        }
        cget {
            if {[lindex $args 0] in $::artist_theme::classic_scrollbar_options} {return [scrollbar_classic_value [lindex $args 0]]}
        }
        activate {
            # classic `activate ?element?`: ttk has no active element; report none
            return ""
        }
    }
    return [uplevel 1 [list ::artist_theme::sb::$path $sub {*}$args]]
}
proc ::artist_theme::scrollbar_classic_value {o} {
    switch -- $o {
        -width {return 14}
        -borderwidth - -bd {return 1}
        -elementborderwidth {return -1}
        -highlightthickness {return 0}
        -jump {return 0}
        -relief {return sunken}
        -activerelief {return raised}
        -repeatdelay {return 300}
        -repeatinterval {return 100}
        default {return [dict get $::artist_theme::roles panel]}
    }
}
proc ::artist_theme::scrollbar_gone {w path} {
    if {$w ne $path} return
    catch {interp alias {} ::$path {}}
}

proc ::artist_theme::style_ttk {r} {
    catch {ttk::style theme use clam}
    foreach o {Vertical Horizontal} {
        ttk::style configure Artist.$o.TScrollbar -background [dict get $r fieldActive] -troughcolor [dict get $r field] \
            -bordercolor [dict get $r panelShadow] -lightcolor [dict get $r fieldActive] -darkcolor [dict get $r fieldActive] \
            -arrowcolor [dict get $r text] -gripcount 0 -arrowsize 14 -relief flat
        ttk::style map Artist.$o.TScrollbar -background [list pressed [dict get $r accent] active [dict get $r fieldHover]] \
            -arrowcolor [list disabled [dict get $r textDim]] \
            -lightcolor [list pressed [dict get $r accent] active [dict get $r fieldHover]] \
            -darkcolor [list pressed [dict get $r accent] active [dict get $r fieldHover]]
    }
}

# Tix's tixOption entries the scripts read (tixOption(inactive_fg), light1_bg, active_fg, select_bg) and Tix's own classes use for defaults
proc ::artist_theme::set_tix_options {r} {
    global tixOption
    if {![array exists tixOption]} return
    foreach {k role} {bg panel fg text dark1_bg fieldActive dark1_fg text dark2_bg fieldActive dark2_fg text inactive_bg fieldActive inactive_fg text
                      light1_bg field light1_fg text light2_bg field light2_fg text active_bg fieldHover active_fg text disabled_fg textDim
                      input1_bg field input2_bg field output1_bg field output2_bg panel select_fg accentText select_bg select selector toggle
                      list_bg field textbackground field input1_fg text disabled_bg panel} {
        set tixOption($k) [tk [dict get $r $role]]
    }
}

# The option-database entries of the theme beyond what the scripts and Tix add (low priority: they only fill gaps)
proc ::artist_theme::add_base_options {r} {
    set p 20
    foreach {pattern role} {
        *Background panel *background panel *Foreground text *foreground text *activeBackground fieldHover *activeForeground text
        *selectBackground select *selectForeground accentText *selectColor field *disabledForeground textDim *insertBackground text
        *highlightColor accent *highlightBackground panel *troughColor field *readonlyBackground field *disabledBackground panel
        *Entry.background field *Text.background field *Listbox.background field *Canvas.background panel *TixHList.background field
        *TixTList.background field *Menu.background panel *Menu.activeBackground select *Menu.activeForeground accentText *Menu.selectColor accent
    } {
        ::artist_theme::tk_option add $pattern [tk [dict get $r $role]] $p
    }
}

# Tix's colour scheme ran in the host's prologue (`tix initstyle`), before the wrapper existed: its options are added again, now through the wrapper
proc ::artist_theme::readd_tix_scheme {} {
    if {[llength [info commands tix]] == 0} return
    if {[catch {
        # the unit's TixGray (tix_compat.tcl, the default) or Tix 8.4.3's WmDefault (ARTIST_TIX_SCHEME=WmDefault), whichever the host loaded
        if {[tix cget -scheme] eq "WmDefault" && [llength [info commands ::wm_default::addoptions]]} {::wm_default::addoptions}
        set scheme ::tixPref:SetScheme-Color:[tix cget -scheme]
        if {[llength [info commands $scheme]]} {$scheme}
    } err]} {
        artist_log "theme: Tix scheme: $err"
    }
}

# Applies theme `id` before startup.itk runs (the scripts' options and widgets come after). Returns the theme's name.
proc ::artist_theme::activate {id} {
    variable themes
    variable current
    variable roles
    variable tables
    variable widget_commands
    set t [dict get $themes $id]
    set roles [derive $t]
    set tables [build_tables $roles]
    set current $id
    catch {set canvas_cache [dict create]}
    # 1. the option database: wrap `option`, re-add Tix's scheme through the wrapper, fill the gaps
    if {![llength [info commands ::artist_theme::tk_option]]} {
        rename ::option ::artist_theme::tk_option
        interp alias {} ::option {} ::artist_theme::option_wrapper
    }
    readd_tix_scheme
    add_base_options $roles
    set_tix_options $roles
    # 2. explicit colours: the remap tables, the creation commands, the main window
    if {[llength [info commands artist_theme]]} {
        dict for {cls pairs} $tables {artist_theme table $cls $pairs}
        artist_theme hook {*}[lmap c $widget_commands {expr {[llength [info commands ::$c]] ? $c : [continue]}}]
        artist_theme patch .
        # 4. the object editor windows drawn by our GL code (src/artist_gl.cpp): the font editor's panel and glyphs, the image editor's surround
        catch {artist_theme gl [dict get $roles panel] [dict get $roles text] [dict get $roles panel]}
    }
    . configure -background [tk [dict get $roles background]]
    # 3. native widgets: themed ttk scrollbars
    style_ttk $roles
    if {![llength [info commands ::artist_theme::tk_scrollbar]]} {
        rename ::scrollbar ::artist_theme::tk_scrollbar
        interp alias {} ::scrollbar {} ::artist_theme::scrollbar
    }
    return [dict get $t name]
}

# ---- the Theme menu: a right click on the version / information text at the bottom right of the main window ----------------------------------------------------
proc ::artist_theme::menu_post {X Y} {
    variable order
    variable themes
    variable choice
    set m .artist_theme_menu
    catch {destroy $m}
    menu $m -tearoff 0
    $m add command -label "Theme (applies at the next start)" -state disabled
    $m add separator
    set ::artist_theme::menu_choice [expr {$choice eq "" ? "classic" : $choice}]
    $m add radiobutton -label "Viz Classic" -value classic -variable ::artist_theme::menu_choice -command {::artist_theme::choose classic}
    foreach id $order {
        set name [dict get [dict get $themes $id] name]
        if {$id eq "lab-white"} {append name " (Lab Light)"}
        $m add radiobutton -label $name -value $id -variable ::artist_theme::menu_choice -command [list ::artist_theme::choose $id]
    }
    $m add separator
    $m add command -label "Reload theme files" -command {::artist_theme::load_themes}
    tk_popup $m $X $Y
}
proc ::artist_theme::choose {id} {
    variable choice
    variable current
    set choice [expr {$id eq "classic" ? "" : $id}]
    if {[catch {write_setting $choice} err]} {
        artist_log "theme: could not save the setting: $err"
        return
    }
    set name [expr {$choice eq "" ? "Viz Classic" : [dict get [dict get $::artist_theme::themes $choice] name]}]
    artist_log "theme: '$name' saved in [settings_path]; it applies at the next start"
    set cur [expr {$current eq "" ? "Viz Classic" : [dict get [dict get $::artist_theme::themes $current] name]}]
    if {$choice ne $current} {
        catch {tk_messageBox -parent . -icon info -title "Theme" -message "Theme '$name' is saved and applies when Videlicet Artist starts next.\nThis session keeps '$cur'."}
    }
}

proc ::artist_theme::after_startup {} {
    # the stock grey button pictures on the main window's widgets become theme greys (only with a theme; Classic leaves them untouched)
    if {$::artist_theme::current ne ""} {
        set n [recolor_grey_images]
        if {$n > 0} {artist_log "theme: recoloured $n grey icon images"}
    }
    # the information label of app_control (the version text, bottom right); found by class and place so no script is read
    foreach w [list .toplevel.bottom.information] {
        if {[winfo exists $w]} {
            bind $w <Button-3> {::artist_theme::menu_post %X %Y}
        }
    }
    bind . <Control-Shift-Key-T> {::artist_theme::menu_post [winfo pointerx .] [winfo pointery .]}
}

# ---- start ------------------------------------------------------------------------------------------------------------------------------------------------------
proc ::artist_theme::start {} {
    variable choice
    load_themes
    foreach p $::artist_theme::problems {artist_log "theme: $p"}
    set choice [read_setting]
    set request $choice
    # the harness's ARTIST_THEME (tools/artist-tcl/theme_tour.ps1), then --theme
    if {[info exists ::env(ARTIST_THEME)] && $::env(ARTIST_THEME) ne ""} {set request $::env(ARTIST_THEME)}
    if {[info exists ::artist_theme_request] && $::artist_theme_request ne ""} {set request $::artist_theme_request}
    if {[catch {resolve $choice} choice]} {set choice ""}
    if {[catch {resolve $request} id]} {
        artist_log "theme: $id; Viz Classic is used"
        return
    }
    if {$id eq ""} {
        if {[info exists ::env(ARTIST_THEME_CENSUS)]} {census_start}
        artist_log "theme: Viz Classic"
        return
    }
    if {[info exists ::env(ARTIST_THEME_CENSUS)]} {artist_theme census on}
    artist_log "theme: [activate $id]"
}

# Census (ARTIST_THEME_CENSUS=<file>): every colour option / value the scripts, Tix and Tk pass, written by census_dump; with Viz Classic the hooks run with empty
# tables, so the stock look is unchanged while the colours are counted. Used to build and check `palette` (docs/ARTIST_THEMES.md).
proc ::artist_theme::census_start {} {
    variable widget_commands
    if {![llength [info commands ::artist_theme::tk_option]]} {
        rename ::option ::artist_theme::tk_option
        interp alias {} ::option {} ::artist_theme::option_wrapper
    }
    artist_theme census on
    readd_tix_scheme
    artist_theme hook {*}[lmap c $widget_commands {expr {[llength [info commands ::$c]] ? $c : [continue]}}]
    artist_theme patch .
}
proc ::artist_theme::census_dump {{file ""}} {
    if {$file eq ""} {set file $::env(ARTIST_THEME_CENSUS)}
    set f [open $file w]
    foreach {k n} [artist_theme census get] {puts $f "widget $k $n"}
    foreach k [lsort [array names ::artist_theme::option_census]] {puts $f "option [lindex $k 0] - {[lindex $k 1]} $::artist_theme::option_census($k)"}
    close $f
}

if {[llength [info commands artist_log]] && ![info exists ::artist_theme_no_start]} {
    ::artist_theme::start
}
