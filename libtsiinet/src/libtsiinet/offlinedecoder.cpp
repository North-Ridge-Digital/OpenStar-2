// offlinedecoder.cpp -- original: workspace\i2\libtsii\libtsiinet\offlinedecoder.cpp
// Bodies from the original IL of TWC.Tsii.OfflineDecoder.
#include "stdafx.h"
#include "offlinedecoder.h"

namespace TWC { namespace Tsii {

OfflineDecoder::OfflineDecoder(Board^ b, Permissions p)
{
    printf("OfflineDecoder::ctor()\n");
    _decoder = b->GetOfflineDecoder(p);
}

OfflineDecoder::~OfflineDecoder()
{
}

// chunk[0] is pinned, so an empty array throws IndexOutOfRangeException (as in the original).
void OfflineDecoder::Write(array<unsigned char>^ chunk)
{
    printf("OfflineDecoder::Write()\n");
    pin_ptr<unsigned char> p = &chunk[0];
    _decoder->write(p, chunk->Length);                                      // vft +8
}

}} // namespace TWC::Tsii
