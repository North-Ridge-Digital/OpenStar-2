// SmoothInterface.h - managed wrapper of imagesmooth2.dll (TWC IntelliStar 2, build 7.1.0.19781).
//
// Reconstructed from E:\Program Files (x86)\TWC\i2\SmoothInterface.dll (VC9 C++/CLI, mixed,
// imports imagesmooth2.dll).  The managed surface (namespace, type and member names,
// signatures, marshalling attributes, Dispose pattern) follows the original metadata as
// shown by ILSpy in decomp_raw/SmoothInterface/imagesmooth2/.
//
// Callers on the unit:
//   TWC.SE.GDIImageUtil.GDIRadarFullSteps.DoSmoothing      (int[] ctor, ProcessImage, scores)
//   TWC.I2.PlaylistManagement.ImageCutter.loadColorValuesIfChanged (static reload check)

#pragma once

#include "../imagesmooth2/imagesmooth2.h"

namespace imagesmooth2
{
    // Values match PRECIP_TYPES / the accumulator index of Smooth_Image::GetPrecipitationScore.
    public enum class PrecipitationTypes
    {
        None = 0,
        Rain = 1,
        Mix = 2,
        Snow = 3,
        Total = 4
    };

    public ref class SmoothImage : System::IDisposable
    {
    public:
        // workingBuffer: width*height 32-bpp pixels (B,G,R,X per int on little-endian).
        SmoothImage(array<int>^ workingBuffer, short imagewidth, short imageheight, short radius,
                    short scale, float round, short dropShadow, short gaussian, bool useAltColors);
        SmoothImage(array<unsigned char>^ workingBuffer, short imagewidth, short imageheight,
                    short radius, short scale, float round, short dropShadow, short gaussian,
                    bool useAltColors);
        ~SmoothImage();
        !SmoothImage();

        // Returns the native output buffer (width*height*4 bytes, B,G,R,A); valid until Dispose.
        unsigned char* ProcessImage();
        unsigned int GetPrecipitationScore(PrecipitationTypes type);
        unsigned int GetPrecipitationDensity(PrecipitationTypes type);
        // 1 = palette (re)loaded, 0 = unchanged, -4 = file not found, -n = tinyxml2 error n.
        static int loadColorValuesIfChanged();

    private:
        Smooth_Image* smoothImage;
        System::IntPtr ptr;
    };
}
