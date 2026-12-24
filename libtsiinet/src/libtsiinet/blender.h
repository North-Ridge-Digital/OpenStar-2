// blender.h -- original: workspace\i2\libtsii\libtsiinet\blender.h
#pragma once

#include "board.h"

namespace TWC { namespace Tsii {

// The pointer/size fields are never assigned in the original (the constructor only fetches the
// native blender), so every property returns 0 / null.
public ref class Blender
{
public:
    Blender(Board^ b, Permissions p);
    ~Blender();

    void Start();
    void GetFrame();
    void PutFrame();
    void GetVitc(unsigned char& hour, unsigned char& minute, unsigned char& second, unsigned char& frame);
    void SetAudioChannelVolume(unsigned char ch0, unsigned char ch1, unsigned char ch2,
                               unsigned char ch3, unsigned char ch4, unsigned char ch5);
    void SetSizerParams(unsigned int xPos, unsigned int yPos, unsigned int width, unsigned int height);
    void GetSizerParams(unsigned int& xPos, unsigned int& yPos, unsigned int& width, unsigned int& height);

    property unsigned int DataPtrSize { unsigned int get() { return dataPtrSize; } }
    property unsigned char* DataPtr { unsigned char* get() { return dataPtr; } }
    property unsigned int AudioPtrSize { unsigned int get() { return audioPtrSize; } }
    property unsigned char* AudioPtr { unsigned char* get() { return audioPtr; } }
    property unsigned int VideoPtrSize { unsigned int get() { return videoPtrSize; } }
    property unsigned char* VideoPtrX { unsigned char* get() { return videoPtr; } }
    property System::IntPtr VideoPtr { System::IntPtr get() { return System::IntPtr(videoPtr); } }

private:
    tsii::Blender* _blender;
    unsigned char* videoPtr;
    unsigned char* audioPtr;
    unsigned char* dataPtr;
    unsigned int videoPtrSize;
    unsigned int audioPtrSize;
    unsigned int dataPtrSize;
};

}} // namespace TWC::Tsii
