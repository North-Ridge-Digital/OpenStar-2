#!/bin/bash
# usage: download.sh <third_party_root>
set -u
cd "$1" || exit 1
dl(){ d=$1; url=$2; f=$3; md5=$4
  mkdir "$d" && curl -sSL -m 600 -o "$d/$f" "$url" && echo "$f md5 expected $md5 got $(md5sum "$d/$f" | cut -d' ' -f1) sha256 $(sha256sum "$d/$f" | cut -d' ' -f1) size $(stat -c %s "$d/$f")"; }
dl dl-tcl "https://sourceforge.net/projects/tcl/files/Tcl/8.6.18/tcl8.6.18-src.tar.gz/download" tcl8.6.18-src.tar.gz acfe0c9f7d0c626ecf026e834a888da6
dl dl-tk "https://sourceforge.net/projects/tcl/files/Tcl/8.6.18/tk8.6.18-src.tar.gz/download" tk8.6.18-src.tar.gz 63a13111a136118ec72faee1228143e6
dl dl-itcl "https://sourceforge.net/projects/incrtcl/files/%5BIncr%20Tcl_Tk%5D-source/itcl%203.4.4/itcl3.4.4.tar.gz/download" itcl3.4.4.tar.gz 74feb037705c6bfadf5a375bcb6c4483
dl dl-itk "https://sourceforge.net/projects/incrtcl/files/%5BIncr%20Tcl_Tk%5D-source/Itk%203.4.2/itk3.4.2.tar.gz/download" itk3.4.2.tar.gz e05b7a47f3dd026345d98fa3a4cdfde1
dl dl-tix "https://sourceforge.net/projects/tix/files/tix/8.4.3/Tix8.4.3-src.tar.gz/download" Tix8.4.3-src.tar.gz 2b8bf4b10a852264678182652f477e59
