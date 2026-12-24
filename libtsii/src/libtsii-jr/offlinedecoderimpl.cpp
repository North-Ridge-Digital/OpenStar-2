// offlinedecoderimpl.cpp -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\offlinedecoderimpl.cpp.

#include "stdafx.h"
#include "offlinedecoderimpl.h"

namespace tsii {

// 0x1001CCA0
OfflineDecoderImpl::OfflineDecoderImpl(Mode mode)
{
    (void)mode;
}

// 0x1001CD70
OfflineDecoderImpl::~OfflineDecoderImpl()
{
}

// 0x1001CDD0
unsigned int OfflineDecoderImpl::getMaxChunkSize()
{
    return 10240;
}

// 0x1001CE10: data is discarded.
void OfflineDecoderImpl::write(unsigned char* data, unsigned int length)
{
    (void)data; (void)length;
}

} // namespace tsii
