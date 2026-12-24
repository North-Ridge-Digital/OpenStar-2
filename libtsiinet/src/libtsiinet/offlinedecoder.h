// offlinedecoder.h -- original: workspace\i2\libtsii\libtsiinet\offlinedecoder.h
#pragma once

#include "board.h"

namespace TWC { namespace Tsii {

public ref class OfflineDecoder
{
public:
    OfflineDecoder(Board^ b, Permissions p);
    ~OfflineDecoder();

    void Write(array<unsigned char>^ chunk);

private:
    tsii::OfflineDecoder* _decoder;
};

}} // namespace TWC::Tsii
