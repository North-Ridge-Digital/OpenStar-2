// blender.h -- original: i2\libtsii\include\blender.h (PDB source list).
// PDB UDT tsii::Blender (libtsii.pdb 0x526E) with nested enum AudioChannelOption.
//
// The Blender is the frame loop of the renderer: start() once, then repeatedly getFrame(),
// draw into videoPtr()/audioPtr(), putFrame(). The accessors are only valid between getFrame
// and putFrame.
#pragma once

#include "dllimportexport.h"
#include "mode.h"

namespace tsii {

class DLLEXPORT Blender
{
public:
    virtual ~Blender() {}                       // libtsii.dll 0x10011F60; vft +0
    virtual void start() = 0;                   // +4
    virtual void getFrame() = 0;                // +8
    virtual void putFrame() = 0;                // +12
    virtual unsigned char* videoPtr() = 0;      // +16
    virtual unsigned char* audioPtr() = 0;      // +20
    virtual unsigned char* dataPtr() = 0;       // +24
    virtual unsigned int videoPtrSize() = 0;    // +28
    virtual unsigned int audioPtrSize() = 0;    // +32
    virtual unsigned int dataPtrSize() = 0;     // +36
    virtual void getVITC(unsigned char& hour, unsigned char& minute,
                         unsigned char& second, unsigned char& frame) = 0;                   // +40
    virtual void setSizerParams(unsigned int x, unsigned int y,
                                unsigned int width, unsigned int height) = 0;                // +44
    virtual void getSizerParams(unsigned int& x, unsigned int& y,
                                unsigned int& width, unsigned int& height) = 0;              // +48
    virtual void setAudioChannelVolume(unsigned char ch0, unsigned char ch1, unsigned char ch2,
                                       unsigned char ch3, unsigned char ch4, unsigned char ch5) = 0; // +52

    // How the 6-channel board audio is presented to the caller (PDB enum, nested).
    enum AudioChannelOption
    {
        AudDirect    = 0,
        AudLeftRight = 1,
        AudDownMix   = 2
    };
    virtual void setAudioChannelOption(AudioChannelOption option) = 0;                      // +56
};

} // namespace tsii
