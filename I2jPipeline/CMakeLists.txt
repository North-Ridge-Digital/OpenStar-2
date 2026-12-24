# CMakeLists.txt -- CMake build of I2JPipeline.exe from the reconstructed sources.
#
# STATUS (2026-12-18): both configurations (hd, jr) compile and link with the
# shell scripts in scripts/build/ (wsl_gate.sh -> compile_gate.sh -> link.sh,
# flags in flags.sh), which are the VERIFIED build path; see
# docs/BUILD_STATUS.md and VERIFY.md.  This file mirrors those flags and
# libraries but has not itself been run against the SDK; if the two disagree,
# scripts/build/ is authoritative.
#
# Toolchain: i686-w64-mingw32-gcc 14 (win32 threads), PE32 i386, against the
# GLib 2.32.0 / GStreamer 1.0.7 / gst-plugins-base 1.0.7 headers and import
# libraries assembled by scripts/build/make_sdk.sh (I2J_SDK below).  The
# original was MinGW GCC 4.7.0 (DWARF producer).
#
# Former gaps, now closed: CMAKE-G1 (main() is C, src/I2JPipeline.c),
# CMAKE-G2 (Dolby SDK headers: the wrappers/ headers declare the vendor
# boundary), CMAKE-G3 (TsiiUserFrame from DWARF, include/), CMAKE-G4
# (TwcLocalMutex lives in TwcShmIpc.h, include/TwcLog.h), CMAKE-G5 (vararg
# tails and CSWTCH tables recovered from the binary).
#  CMAKE-G6  include/stubs/ and syntax_stubs/ are syntax-gate scaffolding,
#      never on the include path of a real build.
#  CMAKE-G7  src/_no_dwarf.c is an inventory of the CRT/import-thunk functions
#      without DWARF; it is not compiled (the MinGW CRT and import libs supply them).
#
# Verified #include inventory across src/*.c (see COVERAGE.md):
#   glib.h, glib-object.h ............ pkg-config glib-2.0, gobject-2.0
#   gst/gst.h, gst/gstclock.h ........ pkg-config gstreamer-1.0
#   gst/base/{gstbasesink,gstpushsrc,
#             gstbasetransform,
#             gstcollectpads}.h ...... pkg-config gstreamer-base-1.0
#   gst/video/{video,gstvideofilter}.h  pkg-config gstreamer-video-1.0
#   gst/audio/{audio,gstaudioencoder,
#              gstaudiodecoder}.h .... pkg-config gstreamer-audio-1.0
#   NO gst/app/*.h anywhere -> gstreamer-app-1.0 is intentionally NOT linked.

cmake_minimum_required(VERSION 3.13)
project(I2jPipeline C)

# Original binary is 32-bit; 64-bit builds will need pointer/long cleanup.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(WARNING "I2JPipeline.exe was PE32 i386 (MinGW/GCC 4.7.0); prefer a 32-bit MinGW toolchain.")
endif()

option(I2J_WITH_DOLBY "Compile the Dolby AC-3 encoder/decoder CUs (needs DolbyDec SDK headers)" ON)
option(I2J_WITH_SYNTAX_STUBS "Put include/stubs on the include path (FAKE glib/gst headers; syntax gating only)" OFF)

# Which of the two known builds of 6.14.1 to produce (docs/BUILDS.md):
#   hd -- G:\i2cards\...\I2JPipeline.exe, "Built Oct 16 2015 12:00:20" (92 CUs)
#   jr -- E:\Program Files (x86)\TWC\I2JrPipeline\I2jPipeline.exe,
#         "Built Oct 16 2015 12:00:59" (95 CUs: + TwcMSDKEncoder.c, TwcMsdk.c,
#         TwcVideoScaler.c; perf counters; Vista+ APIs)
set(I2J_BUILD "hd" CACHE STRING "Build variant: hd, jr (6.14.1) or jr615 (Jr 6.15.1, docs/V615.md)")
set_property(CACHE I2J_BUILD PROPERTY STRINGS hd jr jr615)
# jr615 = the Jr configuration plus I2J_V615=1, built with -mstackrealign
set(I2J_IS_JR OFF)
if(I2J_BUILD STREQUAL "jr" OR I2J_BUILD STREQUAL "jr615")
  set(I2J_IS_JR ON)
endif()
option(I2J_REPRODUCE_BANNER "Print the original 'Built Oct 16 2015 ...' banner instead of __DATE__/__TIME__" ON)
set(I2J_SDK "" CACHE PATH "SDK from scripts/build/make_sdk.sh (include/, lib/); empty = pkg-config")

if(NOT I2J_SDK)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(GLIB  REQUIRED glib-2.0 gobject-2.0)
  pkg_check_modules(GST   REQUIRED gstreamer-1.0 gstreamer-base-1.0
                                   gstreamer-video-1.0 gstreamer-audio-1.0)
endif()
# NOTE: gstreamer-app-1.0 not used by these sources (no gst/app includes).

# ---------------------------------------------------------------------------
# VERIFIED LINK DEPENDENCIES  (docs/BUILD_STATUS.md section 2; evidence =
# pefile import dump of the read-only I2JPipeline.exe, 18 distinct DLLs,
# 756 imported symbols, PE32 i386 console).
#
# I2JPipeline.exe imports exactly these non-system DLLs -- names verbatim as
# they appear in TwcGstSdk\bin and the appliance I2JrPipeline dir:
#   libglib-2.0-0.dll        (143 imports)  -> -lglib-2.0
#   libgobject-2.0-0.dll     ( 79)          -> -lgobject-2.0
#   libgstbase-1.0-0.dll     ( 29)          -> -lgstbase-1.0
#   libgstaudio-1.0-0.dll    ( 23)          -> -lgstaudio-1.0
#   libgstvideo-1.0-0.dll    (  7)          -> -lgstvideo-1.0
#   libgstreamer-1.0-0.dll   (305)          -> -lgstreamer-1.0
#   TwcDolbyDecoderApi.dll   (  8)  vendor  -> import lib must be generated
#   TwcDolbyEncoderApi.dll   (  6)  vendor  -> import lib must be generated
#   TwcNielsenApi.dll        ( 18)  vendor  -> import lib must be generated
# and from the OS: KERNEL32(58) msvcrt(58, two descriptors) WS2_32(15)
# ADVAPI32(2) USER32(1, MessageBoxA) SHELL32(1, ShellExecuteA)
# WINMM(1, timeBeginPeriod) IPHLPAPI(1) PSAPI(1).
#
# NOT imported (verified absences -- do NOT add to the link line):
#   libgstapp-1.0-0.dll, libintl-8.dll, libiconv-2.dll, libgmodule-2.0-0.dll,
#   any libgcc/mingwm10 DLL (libgcc is statically linked in the binary).
#   libintl-8/libgmodule-2.0-0 are TRANSITIVE deps of the SDK DLLs
#   (libglib-2.0-0.dll imports libintl-8.dll; libgstreamer-1.0-0.dll imports
#   libgmodule-2.0-0.dll + libintl-8.dll) and must simply be on PATH at run
#   time, next to the exe in TwcGstSdk\bin.
#
# Import libs: TwcGstSdk\bin ships each core lib as "X.dll + X.def" with NO
# .dll.a (the 150 plugin DLLs in TwcGstSdk\lib\gstreamer-1.0 DO ship .dll.a).
# Generate before linking:   dlltool -d X.def -l libX.dll.a
# The three vendor DLLs ship with no .def at all: gendef + dlltool, or
# dlltool -D TwcDolbyDecoderApi.dll -l libTwcDolbyDecoderApi.a.
#
# Not built here: I2jPipelineUtil.exe imports only KERNEL32(31) +
# MSVCR100D.dll(33) -- MSVC 2010 debug CRT, no DWARF; reconstructed with its
# own vcxproj in helpers/I2jPipelineUtil.  The four wrapper DLLs: wrappers/.
# ---------------------------------------------------------------------------

# ---------------------------------------------------------------------------
# Sources: all 92 DWARF compilation units of the HD I2JPipeline.exe (+3 for jr, see
# SRC_JR_MSDK) (+ the synthetic
# src/_no_dwarf.c inventory unit = 93 files; verified against
# decomp_raw/hd/_export_manifest.json), grouped by the
# original source tree recovered from DWARF CU paths (see README.md).
# ---------------------------------------------------------------------------

# --- ../I2jPipeline/  application front end ---------------------------------
set(SRC_APP
  src/I2JPipeline.c        # CMAKE-G1: main is asm-only; the other 41 fns are C
  src/I2jHealthMon.c
  src/I2jPcMgr.c           # perf counters: stub (hd) / full (jr, I2J_HAVE_PERFCOUNTERS)
  src/I2jRpcSvr.c
  src/I2jTimeKeeper.c
  src/SimViz.c
  src/TwcSys.c
)

# --- ../I2jGstLib/  infrastructure ------------------------------------------
set(SRC_INFRA
  src/TwcGstPlugIns.c      # CMAKE-G2: references twc_dby_{enc,dec}_install
  src/TwcGstUtil.c
  src/TwcGstThreadInfo.c
  src/TwcLog.c             # CMAKE-G4: includes missing "TwcLocalMutex.h"
  src/TwcOs.c
  src/TwcNetIf.c
  src/TwcLeakCheck.c
  src/TwcTelnet.c
  src/TwcQueue.c
  src/TwcQueueArray.c
  src/TwcPadMonitor.c
  src/TwcStreamClock.c
  src/TwcPcr.c
)

# --- ../I2jGstLib/  ingest + decode bins ------------------------------------
set(SRC_INGEST
  src/TwcTsSrc.c
  src/TwcTsEsSrc.c
  src/TwcTsPgmMgr.c
  src/TwcTsMpe.c
  src/TwcTsCcChecker.c
  src/TwcTsToUdp.c
  src/TwcStarDataBin.c
  src/TwcDecodeBin.c
  src/TwcTsDecodeBin.c
  src/TwcEsDecodeBin.c
  src/TwcFileDecodeBin.c
  src/TwcBarAvBin.c
  src/TwcInputSelector.c
)

# --- ../I2jGstLib/mpegtsdemux/  TWC fork of gst-plugins-bad mpegtsdemux -----
set(SRC_MPEGTSDEMUX
  src/mpegtsbase.c
  src/gsttsdemux.c
  src/tsdemux.c
  src/mpegtsparse.c
  src/mpegtspacketizer.c
  src/pesparse.c
  src/gstmpegdesc.c
)

# --- ../I2jGstLib/mpegtsmux/  TWC fork of the Fluendo/GStreamer mpegtsmux ---
set(SRC_MPEGTSMUX
  src/mpegtsmux.c
  src/mpegtsmux_aac.c
  src/mpegtsmux_ttxt.c
  src/tsmux.c
  src/tsmuxstream.c
)

# --- ../I2jGstLib/  encode path + metadata ----------------------------------
set(SRC_ENCODE
  src/TwcEncoderOutMgr.c
  src/TwcEss.c
  src/TwcTsMuxEss.c
  src/TwcAc3EncConfig.c
  src/TwcA52b.c
  src/TwcA52MetaQueue.c
  src/TwcA52MdCapture.c
  src/TwcAudioLevel.c
  src/TwcAudioMixMeta.c
  src/TwcNielsenEncoder.c
  src/TwcH264Sei.c
  src/TwcMpegUserData.c
  src/TwcMpeg.c
  src/TwcCcQueue.c
  src/TwcCcDebug.c
  src/TwcDpiScte35.c
)

# --- ../I2jGstLib/DolbyEncoder/ + Dolby decoder  (GAP CMAKE-G2: vendor SDK) -------
set(SRC_DOLBY
  src/TwcAc3Enc.c          # Dolby Digital encoder SDK wrapper
  src/gstdbyenc.c          # "dbyenc" GstAudioEncoder element
  src/TwcDbyDec.c          # "twcdbydec" GstAudioDecoder element
)

# --- ../I2jGstLib/  compositing / graphics ----------------------------------
set(SRC_MIX
  src/TwcVideoMixer.c
  src/TwcVideoMixerBlend.c
  src/TwcAudioMixer.c
  src/TwcEmAudioMgr.c
  src/TwcFrameMux.c
  src/TwcFilmMode.c
  src/TwcVideoConvert.c
  src/TwcVideoAyuvToNv12.c
  src/TwcByteSwap.c
  src/TwcFrameTestData.c
  src/TwcGfxSrc.c
  src/TwcGfxDemux.c
)

# --- ../I2jGstLib/  output managers / physical outputs ----------------------
set(SRC_OUT
  src/TwcOutMgr.c
  src/TwcHdSdOutMgr.c
  src/TwcCirrusOutMgr.c
  src/TwcLocalOutMgr.c
  src/TwcMultiOutMgr.c
  src/TwcNullOutMgr.c
  src/TwcCirrusSink.c      # CMAKE-G3: TsiiUserFrame driver struct not in tree
  src/TwcCirrusMon.c
  src/TwcCirrusExerciser.c
  src/TwcUDPSink.c
)

# --- ../I2jGstLib/prc/  pre-recorded clip playback --------------------------
set(SRC_PRC
  src/TwcPrcMgr.c
  src/TwcPrcPlayer.c
)

# --- ../../../../I2JR_libtsii/TwcShm/  shared IPC library --------------------
set(SRC_TWCshm
  src/TwcShmIpc.c
  src/TwcShmRpc.c
  src/TwcVitc.c
  src/TwcVizGst.c
)

set(I2J_SOURCES
  ${SRC_APP} ${SRC_INFRA} ${SRC_INGEST} ${SRC_MPEGTSDEMUX} ${SRC_MPEGTSMUX}
  ${SRC_ENCODE} ${SRC_MIX} ${SRC_OUT} ${SRC_PRC} ${SRC_TWCshm}
)
if(I2J_WITH_DOLBY)
  list(APPEND I2J_SOURCES ${SRC_DOLBY})
endif()

# --- Jr-only compilation units (absent from the HD DWARF: selected here, not
# by #if inside the files) ---------------------------------------------------
set(SRC_JR_MSDK
  src/TwcMsdk.c            # MSDK session helpers (TwcMsdkSession_*, TwcMsdkExtParams_*)
  src/TwcMSDKEncoder.c     # element "TwcMSDKEnc" (GstVideoEncoder, Quick Sync MPEG-2)
  src/TwcVideoScaler.c     # element "twcvideoscaler" (MSDK VPP)
)
if(I2J_IS_JR)
  list(APPEND I2J_SOURCES ${SRC_JR_MSDK})
elseif(NOT I2J_BUILD STREQUAL "hd")
  message(FATAL_ERROR "I2J_BUILD must be hd, jr or jr615")
endif()
# NOT compiled: src/_no_dwarf.c -- inventory doc of the 738 no-DWARF
# CRT/import-thunk functions (CMAKE-G7); resolve against the MinGW runtime instead.

add_library(i2jpipeline_core OBJECT ${I2J_SOURCES})

# Build switches (include/I2jBuildConfig.h; macro names INFERRED)
if(I2J_IS_JR)
  target_compile_definitions(i2jpipeline_core PRIVATE I2J_BUILD_JR=1)
  if(I2J_BUILD STREQUAL "jr615")
    target_compile_definitions(i2jpipeline_core PRIVATE I2J_V615=1)
    target_include_directories(i2jpipeline_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/wrappers/TwcMSDKApi)
  endif()
  # I2jPc.h: generated from the shipped counter manifest by the Windows SDK
  # tool ctrpp, as in the original (DWARF: ../I2jPipeline/PerfCounters/I2jPc.h).
  find_program(CTRPP_EXE ctrpp)
  if(CTRPP_EXE)
    add_custom_command(
      OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/gen/I2jPc.h
      COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/gen
      COMMAND ${CTRPP_EXE} -o ${CMAKE_CURRENT_BINARY_DIR}/gen/I2jPc.h -prefix I2jPc
              ${CMAKE_CURRENT_SOURCE_DIR}/resources/i2jPc.man
      DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/resources/i2jPc.man)
    target_sources(i2jpipeline_core PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/gen/I2jPc.h)
    target_include_directories(i2jpipeline_core PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/gen)
  else()
    message(WARNING "ctrpp (Windows SDK) not found: I2jPc.h for the jr perf counters is not generated")
  endif()
  target_include_directories(i2jpipeline_core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/wrappers/TwcMSDKApi)
endif()
if(I2J_REPRODUCE_BANNER)
  target_compile_definitions(i2jpipeline_core PRIVATE I2J_REPRODUCE_BANNER=1)
endif()

target_include_directories(i2jpipeline_core PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${GLIB_INCLUDE_DIRS}
  ${GST_INCLUDE_DIRS}
)
if(I2J_WITH_SYNTAX_STUBS)
  # FAKE glib/gst headers used during syntax gating -- only without a real SDK.
  target_include_directories(i2jpipeline_core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/stubs)
endif()

# SSE intrinsics: <emmintrin.h>/<tmmintrin.h>/<smmintrin.h>/<pmmintrin.h> are
# used (src/TwcCirrusSink.c, src/TwcGstUtil.c, src/I2jHealthMon.c, ...).
target_compile_options(i2jpipeline_core PRIVATE
  -mssse3 -msse4.1
  $<$<C_COMPILER_ID:GNU>:-Wno-unused-but-set-variable -Wno-pointer-sign>
)
target_link_libraries(i2jpipeline_core PRIVATE
  ${GST_LIBRARIES} ${GLIB_LIBRARIES}
  # --- every non-CRT import of I2JPipeline.exe, verified (see block above) ---
  TwcDolbyDecoderApi       # 8 imports: TwcDolbyDecoderApi_udc_* (src/TwcDbyDec.c)
  TwcDolbyEncoderApi       # 6 imports: TwcDolbyEncoderApi_enc_* (src/TwcAc3Enc.c)
  TwcNielsenApi            # 18 imports: TwcNielsenEnc_* (src/TwcNielsenEncoder.c)
  $<$<BOOL:${I2J_IS_JR}>:TwcMSDKApi>   # jr: 14 imports TwcMSDKApi_MFX* (src/TwcMsdk.c, TwcMSDKEncoder.c, TwcVideoScaler.c)
  ws2_32          # 15: winsock2 -- src/TwcUDPSink.c, src/TwcTsToUdp.c, src/TwcTelnet.c, ...
  iphlpapi        # 1: GetAdaptersAddresses -- src/TwcNetIf.c
  psapi           # 1: GetProcessMemoryInfo -- src/TwcOs.c / src/TwcGstThreadInfo.c
  user32          # 1: MessageBoxA
  shell32         # 1: ShellExecuteA
  winmm           # 1: timeBeginPeriod (scheduler resolution)
  advapi32        # 2: InitializeSecurityDescriptor/SetSecurityDescriptorDacl
                  #    (named-pipe DACL -- src/TwcShmIpc.c / TwcOs.c plumbing);
                  #    jr: + 6 Perf* (src/I2jPcMgr.c)
  # msvcrt(58) + KERNEL32(58) come with the MinGW CRT implicitly.
)

# ---------------------------------------------------------------------------
# Executable.  Flags as scripts/build/flags.sh and link.sh: gnu90 -O2,
# DWARF 2, PSAPI_VERSION=1, static libgcc, image base 0x400000 without
# ASLR/NX/relocations (the original PE header).
if(I2J_SDK)
  target_include_directories(i2jpipeline_core PRIVATE
    ${I2J_SDK}/include/glib-2.0 ${I2J_SDK}/lib/glib-2.0/include ${I2J_SDK}/include/gstreamer-1.0
    ${CMAKE_CURRENT_SOURCE_DIR}/wrappers/TwcDolbyDecoderApi
    ${CMAKE_CURRENT_SOURCE_DIR}/wrappers/TwcDolbyEncoderApi
    ${CMAKE_CURRENT_SOURCE_DIR}/wrappers/TwcNielsenApi)
endif()
target_compile_options(i2jpipeline_core PRIVATE
  -std=gnu90 -O2 -g -gdwarf-2 -mno-stv -fno-tree-vectorize -mms-bitfields -fno-strict-aliasing
  # 6.14.1 (hd, jr): GCC 4.7 assumed 16-byte stack alignment; 6.15.1 was
  # built with stack realignment (docs/V615.md, scripts/build/flags.sh)
  $<IF:$<STREQUAL:${I2J_BUILD},jr615>,-mstackrealign,-mno-stackrealign>)
target_compile_definitions(i2jpipeline_core PRIVATE PSAPI_VERSION=1)
add_executable(I2JPipeline $<TARGET_OBJECTS:i2jpipeline_core>)
target_link_libraries(I2JPipeline PRIVATE
  gstvideo-1.0 gstaudio-1.0 gstbase-1.0 gstreamer-1.0 gobject-2.0 glib-2.0
  TwcDolbyDecoderApi TwcDolbyEncoderApi TwcNielsenApi
  $<$<BOOL:${I2J_IS_JR}>:TwcMSDKApi>
  iphlpapi psapi shell32 user32 winmm ws2_32 advapi32)
if(I2J_SDK)
  target_link_directories(I2JPipeline PRIVATE ${I2J_SDK}/lib)
endif()
target_link_options(I2JPipeline PRIVATE -static-libgcc -Wl,--enable-stdcall-fixup
  -Wl,--disable-dynamicbase,--disable-nxcompat,--disable-reloc-section)
