// offlinedecoderimpl.h -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\offlinedecoderimpl.h. PDB UDT (4 bytes).
#pragma once

#include "offlinedecoder.h"

namespace tsii {

// The JR pipeline plays files itself (FilePlayer); the offline decoder accepts and discards data.
class OfflineDecoderImpl : public OfflineDecoder
{
    friend class Board;
public:
    virtual ~OfflineDecoderImpl();
    virtual unsigned int getMaxChunkSize();
    virtual void write(unsigned char* data, unsigned int length);

private:
    OfflineDecoderImpl(Mode mode);
};

} // namespace tsii
