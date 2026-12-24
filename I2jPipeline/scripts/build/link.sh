#!/bin/sh
# link.sh -- link I2JPipeline.exe from the objects compile_gate.sh produced.
# usage: link.sh <obj dir> <sdk> <hd|jr> <out.exe>
#
# Libraries = the DLL import table of the originals (pefile):
#   HD: TwcDolbyDecoderApi TwcDolbyEncoderApi TwcNielsenApi libglib-2.0-0
#       libgobject-2.0-0 libgstaudio-1.0-0 libgstbase-1.0-0 libgstreamer-1.0-0
#       libgstvideo-1.0-0 IPHLPAPI KERNEL32 msvcrt PSAPI SHELL32 USER32 WINMM
#       WS2_32 ADVAPI32
#   Jr: the same plus TwcMSDKApi.
# libgcc is linked statically (the original has no libgcc_s DLL import).
# PE header as the original: image base 0x400000, no ASLR/NX flags
# (DllCharacteristics 0), relocations stripped (Characteristics 0x107).
#
# DWARF: the original carries DWARF 2 only, and the SDK's crash reporter
# (exchndl.dll, "Dr.MinGw loaded"; its BFD reads versions 2-4) walks the
# exe's .debug_info when a test case crashes.  Debian's mingw-w64 runtime
# objects (crt2.o, libmingw32/libmingwex/libmsvcrt/libmoldname.a) are built
# with DWARF 5; linked as they are, exchndl printed "BFD: Dwarf Error: found
# dwarf version '5' ..." into the program's output on every crash.  They are
# linked from --strip-debug copies in $O/rt-nodebug (-B for crt2.o, -L for
# the archives; both are searched before GCC's own directories), so every
# CU in the exe is one of ours, DWARF 2.
O=$1; SDK=$2; B=$3; OUT=$4
X=""; { [ "$B" = jr ] || [ "$B" = jr615 ]; } && X="-lTwcMSDKApi"
R="$O/rt-nodebug"; mkdir -p "$R"
for f in crt2.o libmingw32.a libmingwex.a libmsvcrt.a libmoldname.a; do
  i686-w64-mingw32-objcopy --strip-debug "$(i686-w64-mingw32-gcc -print-file-name=$f)" "$R/$f" || exit 1
done
exec i686-w64-mingw32-gcc -B"$R/" -L"$R" -o "$OUT" "$O"/*.o -L"$SDK/lib" \
  -lgstvideo-1.0 -lgstaudio-1.0 -lgstbase-1.0 -lgstreamer-1.0 -lgobject-2.0 -lglib-2.0 \
  -lTwcDolbyDecoderApi -lTwcDolbyEncoderApi -lTwcNielsenApi $X \
  -liphlpapi -lpsapi -lshell32 -luser32 -lwinmm -lws2_32 -ladvapi32 \
  -static-libgcc -Wl,--enable-stdcall-fixup \
  -Wl,--disable-dynamicbase,--disable-nxcompat,--disable-reloc-section
