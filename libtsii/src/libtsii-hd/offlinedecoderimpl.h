// offlinedecoderimpl.h -- original: i2hd\libtsii\libtsii-hd\offlinedecoderimpl.h. PDB UDT (12 bytes).
#pragma once

#include "offlinedecoder.h"

namespace tsii {

class OfflineDecoderImpl : public OfflineDecoder
{
    friend class Board;
public:
    virtual ~OfflineDecoderImpl();
    virtual unsigned int getMaxChunkSize();
    virtual void write(unsigned char* data, unsigned int length);

private:
    OfflineDecoderImpl(Mode mode);

    Mode mode_;         // +4 never assigned
    HANDLE handle_;     // +8
};

} // namespace tsii
