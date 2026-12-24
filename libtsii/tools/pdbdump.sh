#!/bin/bash
P=/usr/bin/llvm-pdbutil-19; O=/mnt/g/OS2-stage/libtsii/pdb
for f in libtsii libtsii-hd libtsii-jr; do
  $P dump -modules -files "/mnt/g/OS2-stage/libtsii/orig/$f.pdb" > $O/$f.modules.txt 2>&1
  $P dump -types "/mnt/g/OS2-stage/libtsii/orig/$f.pdb" > $O/$f.types.txt 2>&1
  $P dump -symbols "/mnt/g/OS2-stage/libtsii/orig/$f.pdb" > $O/$f.symbols.txt 2>&1
  $P pretty -all -class-definitions=layout -no-system-libs "/mnt/g/OS2-stage/libtsii/orig/$f.pdb" > $O/$f.pretty.txt 2>&1
done
f="/mnt/g/OS2-stage/libtsii/orig/libtsiinet.pdb"
$P dump -modules -files "$f" > $O/libtsiinet.modules.txt 2>&1
$P dump -symbols "$f" > $O/libtsiinet.symbols.txt 2>&1
$P pretty -all -class-definitions=layout -no-system-libs "$f" > $O/libtsiinet.pretty.txt 2>&1
wc -l $O/*
