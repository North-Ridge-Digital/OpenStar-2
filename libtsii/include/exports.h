// exports.h -- original: i2\libtsii\include\exports.h (PDB source list).
// The C entry points every platform DLL (libtsii-hd.dll, libtsii-jr.dll, libtsii-nocard.dll)
// exports and libtsii.dll resolves with GetProcAddress (libtsii.dll 0x10012AF0). Pointer types
// from the PDB typedefs GetBoardFunc ... TerminateLibTsiiFunc.
#pragma once

#include "mode.h"

namespace tsii {
class Board;
class Blender;
class Switcher;
class OfflineDecoder;
class BoardInfo;
class FilePlayer;
}

extern "C" {
typedef tsii::Board*          (__cdecl *GetBoardFunc)(tsii::Mode);
typedef tsii::Blender*        (__cdecl *GetBlenderFunc)(tsii::Mode);
typedef tsii::Switcher*       (__cdecl *GetSwitcherFunc)(tsii::Mode);
typedef tsii::OfflineDecoder* (__cdecl *GetOfflineDecoderFunc)(tsii::Mode);
// libtsii.dll calls this with a Mode argument (Status), but GetBoardInfo in -hd/-jr takes none;
// harmless under __cdecl (caller cleans the stack).
typedef tsii::BoardInfo*      (__cdecl *GetBoardInfoFunc)(tsii::Mode);
typedef tsii::FilePlayer*     (__cdecl *GetFilePlayerFunc)(tsii::Mode);
typedef void                  (__cdecl *InitializeLibTsiiFunc)();
typedef void                  (__cdecl *TerminateLibTsiiFunc)();
}
