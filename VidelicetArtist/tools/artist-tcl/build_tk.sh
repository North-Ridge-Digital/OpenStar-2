#!/bin/bash
# usage: build_tk.sh <third_party_root>   (Tk 8.6.18 against the Tcl build, installs into <root>/prefix)
set -e
R="$(cygpath -m "$1")"
export PATH="$(cygpath -u "$R/tools"):$PATH"
mkdir -p "$R/build-tk"
cd "$R/build-tk"
sh "$R/src-tk/tk8.6.18/win/configure" --prefix="$R/prefix" --enable-64bit --enable-shared --with-tcl="$R/build-tcl" > configure.log 2>&1
gmake -j8 > make.log 2>&1
gmake install INSTALL="sh $R/src-tk/tk8.6.18/unix/install-sh -c" > install.log 2>&1 || true
test -f "$R/prefix/bin/wish86.exe" -a -f "$R/prefix/include/tk.h" -a -d "$R/prefix/lib/tk8.6"
echo done
