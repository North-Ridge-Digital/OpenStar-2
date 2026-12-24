// switcherimpl.h -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\switcherimpl.h. PDB UDT (8 bytes).
#pragma once

#include "switcher.h"

namespace tsii {

class BoardImpl;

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
    SwitcherImpl(Mode mode, BoardImpl* b);

    BoardImpl* board;   // +4
};

} // namespace tsii
