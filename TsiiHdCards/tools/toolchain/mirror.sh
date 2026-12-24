#!/bin/bash
# Unpack the toolchain debs (G:\OS2-stage\toolchain\debs) a second time onto the WSL disk
# (~/os2-stage/toolchain) and create the powerpc-linux-gnu-{gcc,g++,cpp} wrappers (the Debian
# binaries are named *-14). Copying the unpacked tree over /mnt/g is far slower than
# unpacking the 13 debs locally. env.sh prefers this copy when it exists.
set -e
DEBS=/mnt/g/OS2-stage/toolchain/debs
DST="$HOME/os2-stage/toolchain"
rm -rf "$DST"; mkdir -p "$DST/root" "$DST/debs" "$DST/bin"
cp "$DEBS"/*.deb "$DST/debs/"
for f in "$DST"/debs/*.deb; do dpkg-deb -x "$f" "$DST/root"; done
cd "$DST/bin"
for t in gcc g++ cpp; do
    printf '#!/bin/sh\nexec "$(dirname "$0")/../root/usr/bin/powerpc-linux-gnu-%s-14" "$@"\n' $t > powerpc-linux-gnu-$t
    chmod +x powerpc-linux-gnu-$t
done
for f in ../root/usr/bin/powerpc-linux-gnu-*; do b=$(basename "$f"); [ -e "$b" ] || ln -s "$f" "$b"; done
"$DST/bin/powerpc-linux-gnu-gcc" --version | head -1
