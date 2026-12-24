// fileplayer.h -- original: i2\libtsii\include\fileplayer.h (PDB source list).
// PDB UDT tsii::FilePlayer (libtsii.pdb 0x51E3) and enums FilePlayerFmt/Enc/Flags.
#pragma once

#include "dllimportexport.h"
#include "mode.h"

namespace tsii {

enum FilePlayerFmt
{
    FilePlayerFmt_Default = 0,
    FilePlayerFmt_Sd704   = 1,
    FilePlayerFmt_Sd720   = 2,
    FilePlayerFmt_Hd      = 3
};

enum FilePlayerEnc
{
    FilePlayerEnc_Default = 0,
    FilePlayerEnc_Mpeg2   = 1,
    FilePlayerEnc_H264    = 2
};

enum FilePlayerFlags
{
    FilePlayerFlag_None  = 0,
    FilePlayerFlag_UseId = 1,
    FilePlayerFlag_      = 2
};

class DLLEXPORT FilePlayer
{
public:
    virtual ~FilePlayer() {}                                                 // vft +0
    virtual void loadFile(const char* path, FilePlayerFmt fmt, FilePlayerEnc enc,
                          int broadcastProgram, FilePlayerFlags flags, unsigned int id) = 0; // +4
};

} // namespace tsii
