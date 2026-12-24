# UI themes (docs/ARTIST_THEMES.md): tools/artist-tcl/themes.tcl in a plain Tk interpreter (no host, no Vizrt scripts).
# usage: tclsh86 artist_themes_test.tcl <tools/artist-tcl directory>
# Checks: the built-in themes are DoMaCB's (Lab White = Lab Dark's greys inverted), JSON themes load (base, partial colours, problems), every colour of the scripts'
# palette has a theme colour in every theme, no theme colour is itself a key of its table (no double remap), the key role pairs read (4.5:1), the state faces stay
# apart, the option database wrapper maps what main\startup.itk adds, the ttk scrollbar stand-in, the settings file.
package require Tk
wm withdraw .
set tools [lindex $argv 0]
set ::artist_theme_no_start 1
proc artist_log {text} {puts "log: $text"}
source [file join $tools themes.tcl]

set ::pass 0
set ::fail 0
proc same {a b} {expr {[::artist_theme::rgb $a] eq [::artist_theme::rgb $b]}}
proc check {name cond {detail ""}} {
    set ok [uplevel 1 [list expr $cond]]
    if {$ok} {incr ::pass} else {incr ::fail; puts "FAIL $name $detail"}
}
namespace import ::artist_theme::*
set tmp [file normalize [expr {[info exists env(TMP)] ? $env(TMP) : "."}]]
set tdir [file join $tmp artist_themes_test_[pid]]
file delete -force $tdir
file mkdir $tdir

# ---- built-ins --------------------------------------------------------------------------------------------------------------------------------------------------
set dark [::artist_theme::lab_dark]
set white [::artist_theme::lab_white]
check "lab dark panel" {[dict get $dark panel] eq "#262626" && [dict get $dark accent] eq "#5fb3a8" && [dict get $dark background] eq "#121212"}
foreach r {background panel panelShadow field fieldHover fieldActive text textDim viewport} {
    check "lab white $r inverted" {[dict get $white $r] eq [::artist_theme::invert [dict get $dark $r]]} "[dict get $white $r]"
}
check "lab white accent" {[dict get $white accent] eq "#2f8a7f" && [dict get $white accentText] eq "#f2fbfa"}

# ---- theme files ------------------------------------------------------------------------------------------------------------------------------------------------
set f [open [file join $tdir a-partial.json] w]
puts $f {{"name": "Test Partial", "base": "Lab White", "shadow": 2, "colors": {"accent": "#c03a8a", "panel": "#e0e0e0"}}}
close $f
set f [open [file join $tdir b-bad.json] w]
puts $f {{"name": "Bad", "colors": {"nonsense": "#123456", "text": "blue"}}}
close $f
set f [open [file join $tdir c-broken.json] w]
puts $f "\{\"name\": \"Broken\", \"colors\": "
close $f
set order [::artist_theme::load_themes [list [file join $tools themes] $tdir]]
check "built-ins first" {[lrange $order 0 1] eq {lab-dark lab-white}} $order
set ::env(EUK_THEMES) $tdir
set ::artist_config_dir $tdir
check "theme dirs: shipped, EUK_THEMES, config dir" {[lsearch -exact [::artist_theme::theme_dirs] [file normalize [file join $tools themes]]] >= 0 && [lsearch -exact [::artist_theme::theme_dirs] $tdir] >= 0 && [lsearch -exact [::artist_theme::theme_dirs] [file join $tdir themes]] >= 0}
unset ::env(EUK_THEMES)
unset ::artist_config_dir
check "lab amber shipped" {"lab-amber" in $order} $order
set amber [dict get $::artist_theme::themes lab-amber]
check "lab amber colours" {[dict get $amber accent] eq "#e0a03a" && [dict get $amber malignant] eq "#e0614f"}
set partial [dict get $::artist_theme::themes test-partial]
check "partial: base Lab White" {[dict get $partial field] eq [dict get $white field] && [dict get $partial accent] eq "#c03a8a" && [dict get $partial shadow] == 2}
check "bad file: problems reported" {[llength [lsearch -all $::artist_theme::problems *b-bad.json*]] == 2} $::artist_theme::problems
check "broken file: reported, not loaded" {[llength [lsearch -all $::artist_theme::problems *c-broken.json*]] == 1 && "broken" ni $order}
check "resolve classic" {[::artist_theme::resolve classic] eq "" && [::artist_theme::resolve ""] eq "" && [::artist_theme::resolve "Viz Classic"] eq ""}
check "resolve names" {[::artist_theme::resolve "Lab Dark"] eq "lab-dark" && [::artist_theme::resolve lab-light] eq "lab-white" && [::artist_theme::resolve "Lab White"] eq "lab-white"}
check "resolve unknown" {[catch {::artist_theme::resolve "no such"}]}
check "resolve file" {[::artist_theme::resolve [file join $tdir a-partial.json]] eq "test-partial"}
check "json escapes" {[::artist_theme::json_parse {{"a": "x\"y\u0041", "b": [1, -2.5e1, true, null], "c": {}}}] eq [list a "x\"yA" b {1 -2.5e1 1 {}} c {}]}

# ---- every theme: roles, contrast, tables -----------------------------------------------------------------------------------------------------------------------
foreach id $order {
    set t [dict get $::artist_theme::themes $id]
    set r [::artist_theme::derive $t]
    foreach {a b min} {
        text panel 4.5 text field 4.5 text fieldHover 4.5 text fieldActive 4.5 accentText select 4.5 text on 4.5 text toggle 4.5 text alert 4.5
        text okFace 4.5 text infoFace 4.5 alertText panel 4.5 warnText panel 4.5 okText panel 4.5 infoText panel 4.5 textDim panel 3.0
    } {
        set c [::artist_theme::contrast [dict get $r $a] [dict get $r $b]]
        check "$id contrast $a/$b" {$c >= $min} [format %.2f $c]
    }
    # the state faces stay apart from each other and from an idle button
    foreach {a b} {on field on toggle on alert toggle alert on panel alert field toggle field} {
        set c [::artist_theme::contrast [dict get $r $a] [dict get $r $b]]
        set same [expr {[dict get $r $a] eq [dict get $r $b]}]
        check "$id distinct $a/$b" {!$same && ($c >= 1.25 || [::artist_theme::hsl [dict get $r $a]] ne [::artist_theme::hsl [dict get $r $b]])} [format %.2f $c]
    }
    set tables [::artist_theme::build_tables $r]
    dict for {cls values} $::artist_theme::palette {
        set table [dict get $tables $cls]
        foreach v [lsort -unique $values] {
            if {[catch {winfo rgb . $v}]} continue  ;# a system colour name this Tk does not know is never seen at run time either
            check "$id $cls $v mapped" {[dict exists $table $v]}
        }
        dict for {from to} $table {
            check "$id $cls $from -> $to is a colour" {![catch {winfo rgb . $to}]}
            check "$id $cls $to is not a key (no double remap)" {![dict exists $table $to]} "from $from"
        }
    }
}

# the meaning of the stock state colours, Lab Dark
set r [::artist_theme::derive $dark]
set tb [::artist_theme::build_tables $r]
check "active green -> accent face" {[same [dict get [dict get $tb select] #71C671] [dict get $r on]]}
check "toggle yellow -> amber face" {[same [dict get [dict get $tb select] #C6C641] [dict get $r toggle]]}
check "red background -> alert face" {[same [dict get [dict get $tb bg] red] [dict get $r alert]]}
check "red text -> alert text" {[same [dict get [dict get $tb fg] red] [dict get $r alertText]]}
check "black text -> text" {[same [dict get [dict get $tb fg] black] "#e4e4e4"]}
check "black background -> background" {[same [dict get [dict get $tb bg] black] "#121212"]}
check "entry orange -> text" {[same [dict get [dict get $tb fg] #FBA401] "#e4e4e4"]}
check "selection -> accent" {[same [dict get [dict get $tb selectbg] SystemHighlight] "#5fb3a8"] && [same [dict get $r select] "#5fb3a8"] && [same [dict get [dict get $tb selectfg] #FFFFFF] "#0e1a18"]}
check "radio button face -> field" {[same [dict get [dict get $tb bg] #B0C0B0] "#1c1c1c"]}
check "stage track styles keep their hue" {[lindex [::artist_theme::hsl [dict get [dict get $tb bg] #A040A0]] 0] > 270 && ![same [dict get [dict get $tb bg] #A040A0] [dict get [dict get $tb bg] #40A0A0]]}
check "light greys -> panel" {[same [dict get [dict get $tb bg] SystemButtonFace] "#262626"] && [same [dict get [dict get $tb bg] gray86] "#262626"]}
check "TixGray: list face -> field, face -> panel, selection -> select" {[same [dict get [dict get $tb bg] #D1D1D1] "#1c1c1c"] && [same [dict get [dict get $tb bg] #B1B1B1] "#262626"] && [same [dict get [dict get $tb selectbg] #7070C0] [dict get $r select]]}
check "white background -> field" {[same [dict get [dict get $tb bg] white] "#1c1c1c"]}

# ---- the option database (what main\startup.itk adds, through the wrapper) --------------------------------------------------------------------------------------
::artist_theme::load_themes [list [file join $tools themes]]
::artist_theme::activate lab-dark
option add *Radiobutton*background #B0C0B0
option add *Radiobutton*selectColor #71C671
option add *Entry*Background #202020
option add *Entry*Foreground #FBA401
option add *disabledForeground #606060
option add *Button*padX 4
radiobutton .r -indicatoron 0 -text x
entry .e
label .l
button .b
check "option db radio face" {[same [.r cget -background] "#1c1c1c"]} [.r cget -background]
check "option db radio selected" {[same [.r cget -selectcolor] [dict get $::artist_theme::roles on]]} [.r cget -selectcolor]
check "option db entry" {[same [.e cget -background] "#1c1c1c"] && [same [.e cget -foreground] "#e4e4e4"]} "[.e cget -background] [.e cget -foreground]"
check "option db disabled text" {[same [.l cget -disabledforeground] "#8c8c8c"]} [.l cget -disabledforeground]
check "option db label" {[same [.l cget -background] "#262626"] && [same [.l cget -foreground] "#e4e4e4"]} "[.l cget -background] [.l cget -foreground]"
check "option db non-colour untouched" {[.b cget -padx] == 4}
check "option get" {[same [option get .r background Background] "#1c1c1c"]}
check "main window background" {[same [. cget -background] "#121212"]}

# ---- the host's own drawing: the animation canvas (togl_anim) and the stock grey button pictures -------------------------------------------
set r [::artist_theme::derive $dark]
set ::artist_theme::roles $r
set ::artist_theme::current lab-dark
check "canvas field -> viewport" {[::artist_theme::map_canvas 0.69 0.69 0.69] eq [dict get $r viewport]}
check "canvas grid -> panelShadow" {[::artist_theme::map_canvas 0.5 0.5 0.5] eq [dict get $r panelShadow]}
check "canvas track -> fieldActive" {[::artist_theme::map_canvas 0.313 0.313 0.313] eq [dict get $r fieldActive]}
check "canvas black -> text" {[::artist_theme::map_canvas 0 0 0] eq [dict get $r text]}
check "canvas hues" {[::artist_theme::map_canvas 0.8 0 0] eq [dict get $r alertText] && [::artist_theme::map_canvas 0.9 0.9 0] eq [dict get $r warnText] && [::artist_theme::map_canvas 0 0.7 0.7] eq [dict get $r accent] && [::artist_theme::map_canvas 0.3 0.6 0.3] eq [dict get $r okText]}
set ::artist_theme::current ""
check "canvas classic untouched" {[::artist_theme::map_canvas 0.69 0.69 0.69] eq "#b0b0b0" && [::artist_theme::map_canvas 0 0 0] eq "#000000"}
check "role classic" {[::artist_theme::role viewport black] eq "black"}
set ::artist_theme::current lab-dark
check "role themed" {[::artist_theme::role viewport black] eq [dict get $r viewport]}
image create photo theme_test_grey -width 2 -height 2
theme_test_grey put {{#bfbfbf #bfbfbf} {#000000 #bfbfbf}} -to 0 0
image create photo theme_test_color -width 2 -height 2
theme_test_color put {{#fba401 #000000} {#000000 #fba401}} -to 0 0
button .tg -image theme_test_grey
button .tc -image theme_test_color
check "grey picture recoloured" {[::artist_theme::recolor_grey_images] == 1}
check "grey background -> panel" {[lmap c [theme_test_grey get 0 0] {expr {$c}}] eq [::artist_theme::rgb [dict get $r panel]]} [theme_test_grey get 0 0]
check "grey glyph -> text" {[lmap c [theme_test_grey get 0 1] {expr {$c}}] eq [::artist_theme::rgb [dict get $r text]]} [theme_test_grey get 0 1]
check "coloured picture untouched" {[lmap c [theme_test_color get 0 0] {expr {$c}}] eq {251 164 1}}
check "grey picture not recoloured twice" {[::artist_theme::recolor_grey_images] == 0}
destroy .tg .tc; image delete theme_test_grey; image delete theme_test_color

# ---- scrollbars ------------------------------------------------------------------------------------------------------------------------------------------------
scrollbar .s -orient vertical -width 15 -troughcolor red -takefocus 0
check "scrollbar is ttk" {[winfo class .s] eq "TScrollbar"} [winfo class .s]
check "scrollbar classic cget" {[.s cget -width] == 14 && [.s cget -orient] eq "vertical"}
.s configure -troughcolor blue -command {}
.s set 0.25 0.5
check "scrollbar set / get" {[.s get] eq {0.25 0.5}} [.s get]
destroy .s
check "scrollbar command gone with the widget" {[llength [info commands .s]] == 0}
scrollbar .s -orient horizontal
check "scrollbar path reusable" {[winfo class .s] eq "TScrollbar"}

# ---- settings ---------------------------------------------------------------------------------------------------------------------------------------------------
set ::artist_config_dir $tdir
check "no setting" {[::artist_theme::read_setting] eq ""}
::artist_theme::write_setting lab-white
check "setting written" {[::artist_theme::read_setting] eq "lab-white"}
::artist_theme::write_setting ""
check "classic written" {[::artist_theme::read_setting] eq "classic" && [::artist_theme::resolve [::artist_theme::read_setting]] eq ""}

file delete -force $tdir
puts "artist_themes: pass=$::pass fail=$::fail"
exit [expr {$::fail > 0 ? 1 : 0}]
