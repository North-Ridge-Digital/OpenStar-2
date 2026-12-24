# Offline geometry of scene_setup.itk's switch row (the Windows branch of startup.itk's option database); the toplevel stays withdrawn. Run: wish86 setup_row_width.tcl
wm withdraw .
font create EV_14 -family helvetica -size -16
option add *Radiobutton*font EV_14
option add *highlightThickness 0
option add *Radiobutton*borderWidth 1
option add *Radiobutton*highlightThickness 0
set f [frame .row]
set total 0
foreach {name text} {back Background video Video audio Audio rendering Rendering plugin Plugin clipper Clipper s2v {Virtual Set} camera {Camera }} {
    radiobutton $f.$name -text $text -value $name -width 12 -indicatoron 0 -variable v
    pack $f.$name -side left
    update idletasks
    set w [winfo reqwidth $f.$name]
    incr total $w
    puts "$name reqwidth $w (running $total)"
}
pack $f -side top -padx 3 -anchor w
update idletasks
puts "font actual: [font actual EV_14]"
puts "zero width: [font measure EV_14 0]"
puts "row reqwidth [winfo reqwidth $f] + padx 2*3"
exit
