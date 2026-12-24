// blenderimpl.h -- original: i2hd\libtsii\libtsii-hd\blenderimpl.h. PDB UDT tsii::BlenderImpl (36 bytes).
#pragma once

#include "blender.h"
#include "tsii_ioctl.h"

namespace tsii {

class BlenderImpl : public Blender
{
    friend class Board;
public:
    virtual ~BlenderImpl();
    virtual void start();
    virtual void getFrame();
    virtual void putFrame();
    virtual unsigned char* videoPtr();
    virtual unsigned char* audioPtr();
    virtual unsigned char* dataPtr();
    virtual unsigned int videoPtrSize();
    virtual unsigned int audioPtrSize();
    virtual unsigned int dataPtrSize();
    virtual void getVITC(unsigned char& hour, unsigned char& minute, unsigned char& second, unsigned char& frame);
    virtual void setSizerParams(unsigned int x, unsigned int y, unsigned int w, unsigned int h);
    virtual void getSizerParams(unsigned int& x, unsigned int& y, unsigned int& w, unsigned int& h);
    virtual void setAudioChannelVolume(unsigned char ch0, unsigned char ch1, unsigned char ch2,
                                       unsigned char ch3, unsigned char ch4, unsigned char ch5);
    virtual void setAudioChannelOption(AudioChannelOption option);

private:
    BlenderImpl(Mode mode);

    enum BlenderState
    {
        AwaitStart = 0,
        AwaitGet   = 1,
        AwaitPut   = 2
    };

    Mode mode_;                             // +4  never assigned by the constructor
    HANDLE handle_;                         // +8
    VideoGetParams params_;                 // +12
    BlenderState state_;                    // +20
    AudioChannelOption audioChannelOption_; // +24
    int audioChannelsWanted_;               // +28
    int* audioTempBuf_;                     // +32 6-channel scratch the caller renders into
};

} // namespace tsii
