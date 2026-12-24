// videotimecode.h -- original: workspace\i2\libtsii\libtsiinet\videotimecode.h
#pragma once

namespace TWC { namespace Tsii {

// Same field order as tsii::VideoTimeCode; copied field by field at every call site.
public value struct VideoTimeCode
{
    unsigned char hour;
    unsigned char minute;
    unsigned char second;
    unsigned char frame;
};

}} // namespace TWC::Tsii
