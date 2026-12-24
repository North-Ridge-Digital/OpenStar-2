# flags.sh -- compile flags and source list shared by the build scripts.
# Sourced (POSIX sh).  The CMake build (CMakeLists.txt) uses the same values.
#
# Dialect/target: DWARF DW_AT_producer "GNU C 4.7.0", DW_AT_language C89
# (gcc 4.7's default -std=gnu90), PE32 i386, SSE4.1 intrinsics in several CUs.
# -mms-bitfields is the MinGW default; -fno-strict-aliasing because the
# decompiled sources pun struct members (as noted in the per-file headers).
# -gdwarf-2 matches the original's DWARF version (and lets the SDK's gdb 7.5
# read the rebuild).  I2J_REPRODUCE_BANNER prints the original "Built ..."
# stamp (I2jBuildConfig.h); set I2J_LIVE_BANNER=1 for the compile time.
# I2J_SHM_NO_MSGBOX=1 (test builds only, default off): TwcShmMemory_Init
# logs instead of showing its "Can't create shared Memory" MessageBox.
# PSAPI_VERSION=1: the original imports GetProcessMemoryInfo from PSAPI.DLL
# (mingw-w64 otherwise maps it to KERNEL32 K32GetProcessMemoryInfo).
# -mno-stackrealign: GCC 4.7.0 (mingw.org) assumed a 16-byte aligned stack
# at every function entry and realigned only main (the original has
# `and $-16,%esp` in ___mingw_CRTStartup and _main only); Debian's
# i686-w64-mingw32 GCC 14 defaults to -mstackrealign, which realigns every
# function that keeps SSE values on the stack (115 HD / 122 Jr functions)
# and so hides the misaligned-stack fault the original takes in blend_ayuv
# (0x45351b HD / 0x45358b Jr, live-gfx elevated; docs/BUILD_STATUS.md 0.5).
# With the GCC 4.7 stack assumption, code GCC 4.7 -O2 never generated must
# not be generated either, or it faults where the original did not:
# -mno-stv (GCC 6+ moves 64-bit integer arithmetic into SSE registers with
# aligned stack operands, e.g. psubq 0xd0(%esp) in gst_videomixer2_collected)
# and -fno-tree-vectorize (GCC 12+ vectorizes at -O2; GCC 4.7 did not).
#
# Build jr615 (6.15.1 08/31/2018, the i2xD unit's Jr pipeline, docs/V615.md):
# the Jr configuration plus -DI2J_V615=1, compiled with -mstackrealign.  The
# 6.15.1 original realigns the stack in 139 functions (`and $0xfffffff0,%esp`
# in every function that keeps SSE/64-bit values on the stack, blend_ayuv
# included; 6.14.1: 2): the 3D Crew built 6.15.1 with -mstackrealign, which
# removes the 6.14.1 live-gfx crash.  -mno-stv/-fno-tree-vectorize stay
# (GCC 4.7 code generation).
i2j_sources() {  # <repo> <hd|jr|jr615>
  ls "$1"/src/*.c | grep -v '/_no_dwarf\.c$' | grep -v -E '/(TwcMsdk|TwcMSDKEncoder|TwcVideoScaler)\.c$'
  if [ "$2" = jr ] || [ "$2" = jr615 ]; then ls "$1"/src/TwcMsdk.c "$1"/src/TwcMSDKEncoder.c "$1"/src/TwcVideoScaler.c; fi
}
i2j_cflags() {  # <repo> <sdk> <hd|jr|jr615>
  d=""; sr=-mno-stackrealign
  [ "$3" = jr ] && d="-DI2J_BUILD_JR=1 -I$1/wrappers/TwcMSDKApi"
  [ "$3" = jr615 ] && { d="-DI2J_BUILD_JR=1 -DI2J_V615=1 -I$1/wrappers/TwcMSDKApi"; sr=-mstackrealign; }
  [ "${I2J_LIVE_BANNER:-0}" = 1 ] || d="$d -DI2J_REPRODUCE_BANNER=1"
  [ "${I2J_SHM_NO_MSGBOX:-0}" = 1 ] && d="$d -DI2J_SHM_NO_MSGBOX=1"
  echo "-std=gnu90 -O2 -g -gdwarf-2 -msse4.1 -mssse3 $sr -mno-stv -fno-tree-vectorize -mms-bitfields -fno-strict-aliasing \
 -Werror=implicit-function-declaration -Wall -Wno-unused -Wno-pointer-sign \
 -DPSAPI_VERSION=1 $d -I$1/include -I$1/wrappers/TwcDolbyDecoderApi -I$1/wrappers/TwcDolbyEncoderApi -I$1/wrappers/TwcNielsenApi \
 -I$2/include/glib-2.0 -I$2/lib/glib-2.0/include -I$2/include/gstreamer-1.0"
}
