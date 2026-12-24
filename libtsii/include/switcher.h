// switcher.h -- original: i2\libtsii\include\switcher.h (PDB source list).
// PDB UDT tsii::Switcher (libtsii.pdb 0x51FE) and enums InputSource, SwitchInputFlags,
// SwitchProgramFlags (values from the PDB LF_ENUM records).
#pragma once

#include "dllimportexport.h"
#include "mode.h"
#include "timecode.h"

namespace tsii {

enum InputSource
{
    NullInputSrc           = 0,
    HdSdiInputSrc          = 1,
    OnlineDecoderInputSrc  = 2,
    OfflineDecoderInputSrc = 3,
    OfflineDecoderFlush    = 4
};

enum SwitchInputFlags
{
    SwitchInputFlag_None  = 0,
    SwitchInputFlag_UseId = 1,
    SwitchInputFlag_      = 2
};

enum SwitchProgramFlags
{
    SwitchProgramFlag_None      = 0,
    SwitchProgramFlag_Nielsen   = 1,
    SwitchProgramFlag_Broadcast = 2,
    SwitchProgramFlag_Immediate = 4,
    SwitchProgramFlag_          = 8
};

class DLLEXPORT Switcher
{
public:
    virtual ~Switcher() {}                                                   // vft +0
    virtual void switchInput(VideoTimeCode start, VideoTimeCode end, InputSource input,
                             unsigned int videoPid, unsigned int audioPid,
                             SwitchInputFlags flags, unsigned int id) = 0;   // +4
    virtual void forceSwitch(InputSource input, unsigned int videoPid, unsigned int audioPid) = 0; // +8
    // Returns a TwcShmRpcSwitchProgramRc on the JR backend (0 = OK, 2 = timeout ...); 0 on HD.
    virtual int switchProgram(SwitchProgramFlags flags, VideoTimeCode switchTime,
                              int nielsenId, int broadcastId) = 0;           // +12
};

} // namespace tsii
