#!/bin/bash
# usage: build.sh <tarball> <name> <config-target> [patch...]
# Builds in tmpfs (/tmp/cirrus-uboot/<name>), copies u-boot, u-boot.bin, u-boot.map, System.map, build.log back to G:.
set -e
export PATH=/tmp/tc/arm-2009q1/bin:$PATH
TB=$1; NAME=$2; CFG=$3; shift 3
W=/tmp/cirrus-uboot/$NAME; R=/mnt/g/OS2-stage/cirrus/uboot/out/$NAME
rm -rf $W; mkdir -p $W $R; tar xzf $TB -C $W --strip-components=1
cd $W
for p in "$@"; do patch -p1 < $p; done
make CROSS_COMPILE=arm-none-linux-gnueabi- $CFG 2>&1 | tail -2
( time make CROSS_COMPILE=arm-none-linux-gnueabi- -j8 SUBDIRS= u-boot.bin ) > build.log 2>&1 || { grep -n -i "error" build.log | head -20; tail -20 build.log; cp build.log $R/; exit 1; }
tail -4 build.log
mkdir -p $R; cp u-boot u-boot.bin u-boot.map System.map build.log include/config.h $R/ 2>/dev/null; ls $R | head
ls -la $R
