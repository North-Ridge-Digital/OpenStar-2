#!/bin/bash
# Builds the Tcl/Tk stack the Artist host needs, with the MinGW toolchain on PATH (Strawberry's g++ here), into <root>/prefix.
# usage: build_all.sh <third_party_root>      (an absolute path of an EMPTY, git-ignored directory, e.g. <repo>/renders/third_party)
# Steps: download (checksummed against the md5 SourceForge publishes) -> extract each tarball into its own directory -> a `make` copy of gmake
# (the bundled packages' makefiles call `make`) -> Tcl 8.6.18 -> Tk 8.6.18 -> itcl 3.4.4 -> itk 3.4.2 -> Tix 8.4.3 -> smoke test.
# Versions, URLs and hashes: docs/ARTIST_TCL_HOST.md. Nothing is installed outside <root>; nothing downloaded is executed except what this builds.
set -e
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cygpath -m "$1")"
mkdir -p "$root"
bash "$here/download.sh" "$root"
bash "$here/extract.sh" "$root"
mkdir -p "$root/tools"
cp "$(command -v gmake)" "$root/tools/make.exe"
bash "$here/build_tcl.sh" "$root"
bash "$here/build_tk.sh" "$root"
bash "$here/build_tea.sh" "$root" itcl src-itcl/itcl3.4.4
bash "$here/build_itk.sh" "$root"
bash "$here/build_tix.sh" "$root"
echo "smoke test (opens a window for two seconds):"
"$root/prefix/bin/wish86.exe" "$here/itk_smoke.tcl" "$root/smoke.txt" 2000
sleep 3
cat "$root/smoke.txt"
