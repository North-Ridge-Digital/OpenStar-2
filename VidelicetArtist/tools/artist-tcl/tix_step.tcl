# Developer harness: load Tix 8.4.3 and the compat layer, then run one Tcl command per line and log the results (a wish on Windows has no console).
# usage: wish86 tix_step.tcl <log file> <compat file or -> <commands, one per line>
# Never create tixDirList / file dialogs here: they enumerate drive letters.
set log [open [lindex $argv 0] w]
fconfigure $log -buffering none
proc L {m} {global log; puts $log $m}
proc bgerror {m} {L "bgerror: $m"}
if {[catch {package require Itcl; package require Itk} v]} {L "FAILED: $v
$errorInfo"; exit}
if {[lindex $argv 1] ne "-"} {
    if {[catch {source [lindex $argv 1]} r]} {L "compat ERROR: $r
$errorInfo"; exit} else {L "compat loaded"}
}
if {[catch {package require Tix} v]} {L "FAILED: $v
$errorInfo"; exit}
L "Tix $v"
foreach line [split [lindex $argv 2] "\n"] {
    if {[string trim $line] eq ""} continue
    L "run: $line"
    if {[catch {uplevel #0 $line} r]} {L "  ERROR: $r"} else {L "  ok: $r"}
}
update
L "done"
exit
