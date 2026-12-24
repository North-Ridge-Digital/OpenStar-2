#!/bin/bash
# usage: extract.sh <third_party_root>
cd "$1" || exit 1
for n in tcl tk itcl itk tix; do
  mkdir "src-$n" && tar -xzf dl-$n/*.tar.gz -C "src-$n" && echo "$n: $(ls src-$n)"
done
find . -type l | head
