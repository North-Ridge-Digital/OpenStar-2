# Source in WSL (distro trivalent): PowerPC cross toolchain for the card software.
#
# The toolchain is Debian trixie's powerpc-linux-gnu cross gcc 14.2.0 / binutils 2.44 /
# glibc 2.41 headers, unpacked (not installed) by tools/toolchain/fetch.sh into
# G:\OS2-stage\toolchain\root. Compiling from /mnt/g is slow (every exec goes through 9p),
# so tools/toolchain/mirror.sh copies it to ~/os2-stage/toolchain on the WSL disk; when the
# mirror exists it is used.
T=/mnt/g/OS2-stage/toolchain
if [ -x "$HOME/os2-stage/toolchain/bin/powerpc-linux-gnu-gcc" ]; then
    T="$HOME/os2-stage/toolchain"
fi
export PATH="$T/bin:$T/root/usr/bin:$PATH"
export LD_LIBRARY_PATH="$T/root/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
