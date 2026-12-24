// offlinedecoder.h -- original: i2\libtsii\include\offlinedecoder.h (PDB source list).
// PDB UDT tsii::OfflineDecoder (libtsii.pdb 0x527E).
#pragma once

#include "dllimportexport.h"
#include "mode.h"

namespace tsii {

class DLLEXPORT OfflineDecoder
{
public:
    virtual ~OfflineDecoder() {}                                     // vft +0
    virtual unsigned int getMaxChunkSize() = 0;                      // +4
    virtual void write(unsigned char* data, unsigned int length) = 0;  // +8
};

} // namespace tsii
