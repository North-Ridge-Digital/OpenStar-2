#!/bin/bash
# Fetch and unpack (no install, no root) the PowerPC cross toolchain used for the card
# software: Debian trixie packages, 13 debs (~40 MB download), into G:\OS2-stage\toolchain.
#   usage (inside WSL trivalent): tools/toolchain/fetch.sh
set -e
D=/mnt/g/OS2-stage/toolchain
mkdir -p "$D/debs" "$D/root"
cd "$D/debs"
apt-get download \
    gcc-14-powerpc-linux-gnu gcc-14-powerpc-linux-gnu-base cpp-14-powerpc-linux-gnu \
    g++-14-powerpc-linux-gnu binutils-powerpc-linux-gnu \
    libc6-powerpc-cross libc6-dev-powerpc-cross linux-libc-dev-powerpc-cross \
    libgcc-14-dev-powerpc-cross libgcc-s1-powerpc-cross libatomic1-powerpc-cross \
    libstdc++-14-dev-powerpc-cross libstdc++6-powerpc-cross
for f in *.deb; do dpkg-deb -x "$f" "$D/root"; done
cp "$(dirname "$0")/env.sh" "$D/env.sh"
echo "unpacked into $D/root; run tools/toolchain/mirror.sh for a fast copy on the WSL disk"
