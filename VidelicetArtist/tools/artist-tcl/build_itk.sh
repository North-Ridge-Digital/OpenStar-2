#!/bin/bash
# usage: build_itk.sh <third_party_root>
R="$(cygpath -m "$1")"
bash "$(dirname "$0")/build_tea.sh" "$1" itk src-itk/itk3.4 --with-itcl="$R/build-itcl"
tail -5 "$R/build-itk/configure.log"
tail -8 "$R/build-itk/make.log"
