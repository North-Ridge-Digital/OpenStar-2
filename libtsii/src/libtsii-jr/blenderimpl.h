// blenderimpl.h -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\blenderimpl.h. PDB UDT (64 bytes).
#pragma once

#include "blender.h"
#include "twcshm/twcvizgst.h"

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
    BlenderImpl(Mode mode, _TwcVizGstClient* vizGstClient_);

    enum BlenderState
    {
        AwaitStart = 0,
        AwaitGet   = 1,
        AwaitPut   = 2
    };

    BlenderState state_;                    // +4
    bool shutdown_;                         // +8
    __int64 ticksAtGet_;                    // +16
    _TwcVizGstClient* vizGstClient;         // +24 (owned by BoardImpl)
    TwcVizGstFrameHeader* updateFrameHdr_;  // +28 slot being rendered
    int fss;                                // +32 frames since sync (drives the 1-in-3 pts rounding)
    __int64 firstPts;                       // +40
    int aud_size_ix;                        // +48 index into audioSamplesPerVideo
    TwcVizGstAudFmt audFmt;                 // +52
    int volOvrrideCnt;                      // +56
    bool drop_frame;                        // +60
};

} // namespace tsii
