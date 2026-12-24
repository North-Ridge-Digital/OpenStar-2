// timecode.h -- original: i2\libtsii\include\timecode.h (PDB source list).
// Layout from PDB UDT tsii::VideoTimeCode (sizeof 4) and enum tsii::TimeSource.
#pragma once

#include <stdlib.h>   // _byteswap_ulong
#include "dllimportexport.h"

namespace tsii {

// SMPTE time code (BCD-free: plain binary fields).
struct DLLEXPORT VideoTimeCode
{
#if defined(_MSC_VER) && _MSC_VER >= 1900
    // VC10 had no move semantics. From VC14 on, the implicit move constructor / move assignment
    // of a dllexport class would be exported too; user-declared (defaulted) copy members
    // suppress them so the export table stays that of the original.
    VideoTimeCode() = default;
    VideoTimeCode(const VideoTimeCode&) = default;
    VideoTimeCode& operator=(const VideoTimeCode&) = default;
#endif

    unsigned char hour;
    unsigned char minute;
    unsigned char second;
    unsigned char frame;

    // 0x10011A80 (libtsii.dll), 0x10011C10 (-hd), 0x10016080 (-jr): the four bytes as a big-endian
    // integer, i.e. hour<<24 | minute<<16 | second<<8 | frame (the "vitc int" of TwcVitc.c).
    unsigned int ToInt()
    {
        return _byteswap_ulong(*(unsigned int*)this);
    }

    // 0x10011AF0 (libtsii.dll), 0x10011C80 (-hd), 0x100160F0 (-jr): inverse of ToInt.
    static void FromInt(int iv, VideoTimeCode* vitc)
    {
        vitc->hour   = (unsigned char)(iv >> 24);
        vitc->minute = (unsigned char)(iv >> 16);
        vitc->second = (unsigned char)(iv >> 8);
        vitc->frame  = (unsigned char)iv;
    }
};

// Which clock a timer is armed against (PDB enum tsii::TimeSource).
// INFERRED: declared in this header (it is used only together with VideoTimeCode).
enum TimeSource
{
    VideoTime  = 0,
    RenderTime = 1
};

} // namespace tsii
