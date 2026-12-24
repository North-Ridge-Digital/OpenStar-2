// performancestats.h -- original: i2\libtsii\include\performancestats.h (PDB source list).
// Layout from PDB UDT tsii::PerformanceStats (sizeof 24; idleTime is the LAST field, at offset 20).
#pragma once

#include "dllimportexport.h"
#include "timecode.h"

namespace tsii {

struct DLLEXPORT PerformanceStats
{
#if defined(_MSC_VER) && _MSC_VER >= 1900
    // See VideoTimeCode: keeps v143 from exporting implicit move members.
    PerformanceStats() = default;
    PerformanceStats(const PerformanceStats&) = default;
    PerformanceStats& operator=(const PerformanceStats&) = default;
#endif

    unsigned long roundTripRenderTime;   // +0
    unsigned long timerTickResolution;   // +4
    unsigned char renderedFrameCount;    // +8
    unsigned char freeFrameCount;        // +9
    VideoTimeCode renderTime;            // +10
    VideoTimeCode videoTime;             // +14
    unsigned long idleTime;              // +20
};

} // namespace tsii
