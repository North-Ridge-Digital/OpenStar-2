#!/bin/bash
# usage: build_tcl.sh <third_party_root>   (Tcl 8.6.18 with MinGW, out-of-tree build, install into <root>/prefix)
# gmake (the native Strawberry build) expands SHELL to "C:/Program Files/Git/usr/bin/sh.exe", whose space breaks the generated install rules, so
# INSTALL is overridden with a plain `sh install-sh`. The documentation install step still fails; the binaries, headers and libraries it installs
# before that are all that is needed (checked below).
set -e
R="$(cygpath -m "$1")"
export PATH="$(cygpath -u "$R/tools"):$PATH"
mkdir -p "$R/build-tcl" "$R/prefix"
cd "$R/build-tcl"
sh "$R/src-tcl/tcl8.6.18/win/configure" --prefix="$R/prefix" --enable-64bit --enable-shared > configure.log 2>&1
gmake -j8 > make.log 2>&1
gmake install INSTALL="sh $R/src-tcl/tcl8.6.18/unix/install-sh -c" > install.log 2>&1 || true
test -f "$R/prefix/bin/tclsh86.exe" -a -f "$R/prefix/include/tcl.h" -a -d "$R/prefix/lib/tcl8.6"
echo done
