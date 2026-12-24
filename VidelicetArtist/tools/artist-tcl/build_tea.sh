#!/bin/bash
# usage: build_tea.sh <third_party_root> <name> <srcdir-relative-to-root> [extra configure args...]
#   TEA-style extension built out-of-tree into <root>/build-<name>, installed into <root>/prefix
# gmake is the native Strawberry build; it expands SHELL to a path with a space ("C:/Program Files/Git/...")
# which breaks the generated install rules, so INSTALL is overridden with a plain `sh install-sh`.
set -e
R="$(cygpath -m "$1")"; N="$2"; S="$R/$3"; shift 3
export PATH="$(cygpath -u "$R/tools"):$PATH"
IS="sh $S/tclconfig/install-sh -c"
mkdir -p "$R/build-$N"
cd "$R/build-$N"
if [ ! -f Makefile ]; then
sh "$S/configure" --prefix="$R/prefix" --enable-64bit --enable-shared --with-tcl="$R/build-tcl" --with-tk="$R/build-tk" "$@" > configure.log 2>&1
fi
gmake -j8 > make.log 2>&1
gmake install INSTALL="$IS" INSTALL_DATA="$IS -m 644" INSTALL_PROGRAM="$IS" INSTALL_SCRIPT="$IS" > install.log 2>&1 || true
echo "done $N"
