# Feasibility smoke test: Tk + [incr Tcl] + [incr Tk] (+ Tix when present). Run with wish.
set out [list]
lappend out "tcl [info patchlevel] tk $tk_patchLevel"
lappend out "Itcl [package require Itcl]"
lappend out "Itk [package require Itk]"
if {![catch {package require Tix} v]} {lappend out "Tix $v"} else {lappend out "Tix FAILED: $v"}
itk::usual Button {}
itcl::class Greeter {
    inherit itk::Toplevel
    constructor {args} {
        itk_component add btn {button $itk_interior.b -text "itk widget alive"} {}
        pack $itk_component(btn) -padx 20 -pady 20
        eval itk_initialize $args
    }
}
Greeter .g -title "itk smoke"
if {[catch {
    tixHList .g.hl -columns 2
    .g.hl add a -text "tix hlist row"
    pack .g.hl
    tixComboBox .g.cb -label "combo"
    pack .g.cb
} err]} {lappend out "Tix widgets FAILED: $err"} else {lappend out "Tix widgets ok: [winfo class .g.hl] [winfo class .g.cb]"}
update
lappend out "window [winfo exists .g] [winfo geometry .g]"
set f [open [lindex $argv 0] w]
puts $f [join $out \n]
close $f
if {[llength $argv] > 1} {after [lindex $argv 1] exit} else {exit}
