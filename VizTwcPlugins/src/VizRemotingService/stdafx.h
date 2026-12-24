// stdafx.h - common includes of the VizRemotingService reconstruction.
//
// VizRemotingService.evp (FileDescription "VizRemoteInterface", TWC i2 7.0.0.19713) is a mixed
// C++/CLI image: VC9 /clr, CLR v2.0.50727, MSVCR90/MSVCP90/msvcm90, no PDB on the unit. All plugin
// code is compiled as IL (decomp_raw/VizRemotingService, IL listing VizRemotingService.il with
// method RVAs); the only native code is the CRT/mixed-mode startup, the export thunks and the SDK
// wrapper classes linked from evPluginLib.lib (decomp_native/VizRemotingService, sub_* functions
// without names because there is no PDB).
//
// Source file names are INFERRED (no PDB): one file per class, following the class names in the
// metadata. The three anonymous-namespace tags of the string literals (?A0x7ec237f9: plugin,
// ?A0x524832bc: DirectoryImpl, ?A0x85e00097: SceneImpl.Functions) show at least three translation
// units with literals of their own.
#pragma once

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <queue>
#include <vcclr.h>

#include <evCommon.h>
#include <evObjects.h>

// Debug output that is compiled out: every call site in the IL is guarded by a constant false
// condition ("if (1 == 0) voidTrace(...)", CVizRemotingService ctor IL 0x10001308, OnSave IL
// 0x100011d8), and voidTrace is a native vararg function (pinvokeimpl, IL listing). INFERRED:
// a TRACE macro of this shape.
inline void voidTrace(const char*, ...) {}
#define TRACE if (0) voidTrace
