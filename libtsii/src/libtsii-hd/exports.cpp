// exports.cpp -- original: i2hd\libtsii\libtsii-hd\exports.cpp.
// The C entry points libtsii.dll resolves by name (ordinals 49-56). Addresses: libtsii-hd.dll.

#include "stdafx.h"
#include "board.h"
#include "exports.h"

extern "C" {

// 0x1001A540
__declspec(dllexport) void InitializeLibTsii()
{
}

// 0x1001A570
__declspec(dllexport) void TerminateLibTsii()
{
}

// 0x1001A5A0
__declspec(dllexport) tsii::Board* GetBoard(tsii::Mode mode)
{
    return tsii::Board::open(mode);
}

// 0x1001A5F0
__declspec(dllexport) tsii::Blender* GetBlender(tsii::Mode mode)
{
    return tsii::Board::getBlender(mode);
}

// 0x1001A640
__declspec(dllexport) tsii::Switcher* GetSwitcher(tsii::Mode mode)
{
    return tsii::Board::getSwitcher(mode);
}

// 0x1001A690
__declspec(dllexport) tsii::OfflineDecoder* GetOfflineDecoder(tsii::Mode mode)
{
    return tsii::Board::getOfflineDecoder(mode);
}

// 0x1001A6E0. Takes no argument although libtsii.dll passes one (cdecl, so harmless).
__declspec(dllexport) tsii::BoardInfo* GetBoardInfo()
{
    return tsii::Board::getBoardInfo();
}

// 0x1001A730
__declspec(dllexport) tsii::FilePlayer* GetFilePlayer(tsii::Mode mode)
{
    return tsii::Board::getFilePlayer(mode);
}

} // extern "C"
