// switcher.h -- original: workspace\i2\libtsii\libtsiinet\switcher.h
#pragma once

#include "board.h"

namespace TWC { namespace Tsii {

// Literal order: see permissions.h.
public enum class InputSource
{
    Null                = 0,
    OfflineDecoderFlush = 4,
    OfflineDecoder      = 3,
    OnlineDecoder       = 2,
    HdSdi               = 1
};

public enum class SwitchInputFlags
{
    SwitchInputFlag_      = 2,
    SwitchInputFlag_UseId = 1
};

[System::Flags]
public enum class SwitchProgramFlags
{
    SwitchProgramFlag_          = 8,
    SwitchProgramFlag_Immediate = 4,
    SwitchProgramFlag_Broadcast = 2,
    SwitchProgramFlag_Nielsen   = 1,
    SwitchProgramFlag_None      = 0
};

public ref class Switcher
{
public:
    Switcher(Board^ b, Permissions p);
    ~Switcher();

    void SwitchInput(VideoTimeCode startTime, VideoTimeCode endTime, InputSource input,
                     unsigned int videoPid, unsigned int audioPid);
    void SwitchInput(VideoTimeCode startTime, VideoTimeCode endTime, InputSource input,
                     unsigned int videoPid, unsigned int audioPid, SwitchInputFlags flags, unsigned int id);
    void SwitchInputById(VideoTimeCode startTime, VideoTimeCode endTime, InputSource input,
                         unsigned int videoPid, unsigned int audioPid, unsigned int id);
    void ForceSwitch(InputSource input, unsigned int videoPid, unsigned int audioPid);
    int SwitchProgram(SwitchProgramFlags flags, VideoTimeCode switchTime, int nielId, int bcstId);

private:
    tsii::Switcher* _switcher;
};

}} // namespace TWC::Tsii
