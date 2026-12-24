// performancestats.h -- original: workspace\i2\libtsii\libtsiinet\performancestats.h
#pragma once

#include "videotimecode.h"

namespace TWC { namespace Tsii {

// Field order is the original metadata order and differs from tsii::PerformanceStats
// (idleTime is second here, last natively); Board::QueryPerformance copies member by member.
// unsigned long gives the original modopt(IsLong) on the UInt32 fields.
public value struct PerformanceStats
{
    unsigned long roundTripRenderTime;
    unsigned long idleTime;
    unsigned long timerTickResolution;
    unsigned char renderedFrameCount;
    unsigned char freeFrameCount;
    VideoTimeCode renderTime;
    VideoTimeCode videoTime;
};

}} // namespace TWC::Tsii
