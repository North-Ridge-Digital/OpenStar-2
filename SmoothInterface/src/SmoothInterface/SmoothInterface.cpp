// SmoothInterface.cpp - see SmoothInterface.h.

#include "SmoothInterface.h"

using namespace System;
using namespace System::Runtime::InteropServices;

namespace imagesmooth2
{
    SmoothImage::SmoothImage(array<int>^ workingBuffer, short imagewidth, short imageheight, short radius,
                             short scale, float round, short dropShadow, short gaussian, bool useAltColors)
    {
        // The image is copied to unmanaged memory owned by this object; Smooth_Image keeps
        // only the pointer.
        ptr = Marshal::AllocHGlobal((int)(workingBuffer->LongLength * sizeof(int)));
        Marshal::Copy(workingBuffer, 0, ptr, workingBuffer->Length);
        unsigned char* image = (unsigned char*)ptr.ToPointer();
        smoothImage = Smooth_Image::Create(image, imagewidth, imageheight, radius, scale, round,
                                           dropShadow, gaussian, useAltColors);
    }

    SmoothImage::SmoothImage(array<unsigned char>^ workingBuffer, short imagewidth, short imageheight,
                             short radius, short scale, float round, short dropShadow, short gaussian,
                             bool useAltColors)
    {
        ptr = Marshal::AllocHGlobal(workingBuffer->Length);
        Marshal::Copy(workingBuffer, 0, ptr, workingBuffer->Length);
        unsigned char* image = (unsigned char*)ptr.ToPointer();
        smoothImage = Smooth_Image::Create(image, imagewidth, imageheight, radius, scale, round,
                                           dropShadow, gaussian, useAltColors);
    }

    // Destructor and finalizer have the same body in the original (the finalizer does not
    // delegate to the destructor); smoothImage is not cleared after Delete.
    SmoothImage::~SmoothImage()
    {
        Marshal::FreeHGlobal(ptr);
        ptr = IntPtr::Zero;
        Smooth_Image::Delete(smoothImage);
    }

    SmoothImage::!SmoothImage()
    {
        Marshal::FreeHGlobal(ptr);
        ptr = IntPtr::Zero;
        Smooth_Image::Delete(smoothImage);
    }

    unsigned char* SmoothImage::ProcessImage()
    {
        return smoothImage->process_image();
    }

    unsigned int SmoothImage::GetPrecipitationScore(PrecipitationTypes type)
    {
        return smoothImage->GetPrecipitationScore((int)type);
    }

    unsigned int SmoothImage::GetPrecipitationDensity(PrecipitationTypes type)
    {
        return smoothImage->GetPrecipitationDensity((int)type);
    }

    int SmoothImage::loadColorValuesIfChanged()
    {
        return colorValues::instance()->loadColorValuesIfChanged();
    }
}
