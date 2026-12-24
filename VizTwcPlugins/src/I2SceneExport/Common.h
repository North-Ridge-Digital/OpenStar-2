// Common.h - helpers shared by the translation units of I2SceneExport.evp.
//
// INFERRED file name: the image has no PDB. Evidence for a shared header: the two helpers below
// exist four times in the image, each in a different anonymous namespace (?A0x4e33cb5c,
// ?A0x2a7f2f93, ?A0xb22d1cc7, ?A0x601be2c5 in decomp_raw/I2SceneExport/-Module-.cs), i.e. one
// header with `namespace { ... }` included by four .cpp files.
#pragma once

namespace
{
    // Viz runs at 30 frames per second in these computations (both rounding variants).
    // -Module-: ?A0x....SecondsToFramesUp / SecondsToFramesDown
    inline unsigned int SecondsToFramesUp(double seconds)
    {
        return (unsigned int)(seconds * 30.0 + 0.5);
    }

    inline unsigned int SecondsToFramesDown(double seconds)
    {
        return (unsigned int)(seconds * 30.0);
    }
}

// Disabled trace: every call site in the image is `if (1 == 0) voidTrace(...)`, the expansion of a
// compiled-out trace macro. voidTrace itself is native (vararg) code in the image.
void voidTrace(const char* format, ...);
#define SCENEEXPORT_TRACE if (1 == 0) voidTrace
