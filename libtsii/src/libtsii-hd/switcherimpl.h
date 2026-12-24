// switcherimpl.h -- original: i2hd\libtsii\libtsii-hd\switcherimpl.h. PDB UDT tsii::SwitcherImpl (12 bytes).
#pragma once

#include "switcher.h"

namespace tsii {

class SwitcherImpl : public Switcher
{
    friend class Board;
public:
    virtual ~SwitcherImpl();
    virtual void switchInput(VideoTimeCode start, VideoTimeCode end, InputSource input,
                             unsigned int videoPid, unsigned int audioPid,
                             SwitchInputFlags flags, unsigned int id);
    virtual void forceSwitch(InputSource input, unsigned int videoPid, unsigned int audioPid);
    virtual int switchProgram(SwitchProgramFlags flags, VideoTimeCode switchTime, int nielId, int bcstId);

private:
    SwitcherImpl(Mode mode);
    void OpenDriver();
    void CloseDriver();

    Mode mode_;         // +4
    HANDLE handle_;     // +8 open only for the duration of a request
};

} // namespace tsii
