// switcher.cpp -- original: workspace\i2\libtsii\libtsiinet\switcher.cpp
// Bodies from the original IL of TWC.Tsii.Switcher (decomp_raw/libtsiinet/TWC.Tsii/Switcher.cs).
#include "stdafx.h"
#include "switcher.h"
#include "util.h"

namespace TWC { namespace Tsii {

Switcher::Switcher(Board^ b, Permissions p)
{
    _switcher = b->GetSwitcher(p);
}

Switcher::~Switcher()
{
}

void Switcher::SwitchInput(VideoTimeCode startTime, VideoTimeCode endTime, InputSource input,
                           unsigned int videoPid, unsigned int audioPid)
{
    SwitchInput(startTime, endTime, input, videoPid, audioPid, (SwitchInputFlags)0, 0);
}

// flags is cast, not converted through Util (as in the original).
void Switcher::SwitchInput(VideoTimeCode startTime, VideoTimeCode endTime, InputSource input,
                           unsigned int videoPid, unsigned int audioPid, SwitchInputFlags flags, unsigned int id)
{
    printf("SwitchInput()\n");
    tsii::VideoTimeCode start;
    start.hour = startTime.hour;
    start.minute = startTime.minute;
    start.second = startTime.second;
    start.frame = startTime.frame;
    tsii::VideoTimeCode end;
    end.hour = endTime.hour;
    end.minute = endTime.minute;
    end.second = endTime.second;
    end.frame = endTime.frame;
    // Arguments are evaluated before the vtable load (as the VC10 IL does), so a bad input value
    // throws the managed "BUG" exception even when the native switcher is NULL.
    tsii::InputSource src = Util::toNative(input);
    _switcher->switchInput(start, end, src, videoPid, audioPid,
                           (tsii::SwitchInputFlags)flags, id);                      // vft +4
}

void Switcher::SwitchInputById(VideoTimeCode startTime, VideoTimeCode endTime, InputSource input,
                               unsigned int videoPid, unsigned int audioPid, unsigned int id)
{
    SwitchInput(startTime, endTime, input, videoPid, audioPid, SwitchInputFlags::SwitchInputFlag_UseId, id);
}

void Switcher::ForceSwitch(InputSource input, unsigned int videoPid, unsigned int audioPid)
{
    printf("ForceSwitch()\n");
    tsii::InputSource src = Util::toNative(input);                          // before the vtable load
    _switcher->forceSwitch(src, videoPid, audioPid);                        // vft +8
}

int Switcher::SwitchProgram(SwitchProgramFlags flags, VideoTimeCode switchTime, int nielId, int bcstId)
{
    tsii::VideoTimeCode t;
    t.hour = switchTime.hour;
    t.minute = switchTime.minute;
    t.second = switchTime.second;
    t.frame = switchTime.frame;
    tsii::SwitchProgramFlags f = Util::toNative(flags);                     // before the vtable load
    return _switcher->switchProgram(f, t, nielId, bcstId);                  // vft +12
}

}} // namespace TWC::Tsii
