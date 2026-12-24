# Dumps every command the modern stack defines (Tcl, Tk, itcl, itk, Tix), for the script census.
# usage: wish86 dump_commands.tcl <out-file>
# One name per line, namespace qualified; the autoload index (procs that exist but are not loaded yet) is included,
# and every itcl/itk/tix class name (a class name is also a command).
package require Itcl
package require Itk
package require Tix
set names {}
proc walk {ns} {
    global names
    foreach c [info commands ${ns}::*] {lappend names $c}
    foreach child [namespace children $ns] {walk $child}
}
walk ::
foreach n [array names auto_index] {
    lappend names [expr {[string match ::* $n] ? $n : "::$n"}]
}
set f [open [lindex $argv 0] w]
foreach n [lsort -unique $names] {puts $f $n}
close $f
exit
