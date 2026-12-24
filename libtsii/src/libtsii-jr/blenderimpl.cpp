// blenderimpl.cpp -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\blenderimpl.cpp.
// Frame loop of the renderer against I2JPipeline's TwcVizGst shared memory. Each getFrame takes
// a slot from the frame queue and stamps it with the next drop-frame time code / pts on the
// renderer timeline (timestamp[1]), which is kept between 0 and 30 frames ahead of the
// pipeline's output timeline (timestamp[0]). putFrame commits the slot and wakes the pipeline.
// Addresses: libtsii-jr.dll 6.11.0.1. Evidence: decomp_native/libtsii-jr/by_module/BlenderImpl.c.
//
// Errors are thrown as tsii::Exception* (new), unlike libtsii-hd.

#include "stdafx.h"
#include "blenderimpl.h"
#include "exception.h"
#include "timecode.h"
#include "twcshm/twcvitc.h"

namespace tsii {

static const __int64 OneFrameNs = 33366666;     // 1001/30 ms in ns

// Audio samples (48 kHz) per 29.97 fps frame; the 5-frame pattern sums to 8008.
// PDB S_LDATA32 audioSamplesPerVideo, 5 x unsigned long (20 bytes) at .rdata 0x10022FA4.
static const unsigned long audioSamplesPerVideo[5] = { 1602, 1601, 1602, 1602, 1601 };

// 0x100167B0. Becomes the (single) Viz client of the shared memory: blocks until the pipeline
// is up. 6-channel pipelines get 6-channel audio, otherwise a stereo down-mix.
BlenderImpl::BlenderImpl(Mode mode, _TwcVizGstClient* vizGstClient_)
{
    (void)mode;
    state_ = AwaitStart;
    updateFrameHdr_ = NULL;
    shutdown_ = false;
    fss = 0;
    aud_size_ix = 0;
    vizGstClient = vizGstClient_;
    TwcVizGstClient_UpgradeToVizRole(vizGstClient);
    firstPts = vizGstClient->shm->timestamp[0].pts;
    if (vizGstClient->shm->audChans == 6)
        audFmt = TwcVizGstAudFmt_66;
    else
        audFmt = TwcVizGstAudFmt_62_dmx;
    volOvrrideCnt = 0;
}

// 0x10016940
BlenderImpl::~BlenderImpl()
{
    shutdown_ = true;
}

// 0x100169B0
void BlenderImpl::start()
{
    if (state_ != AwaitStart)
        throw new Exception("You can only call Blender::start once!\n");
    updateFrameHdr_ = NULL;
    state_ = AwaitGet;
}

// 0x10016DB0
void BlenderImpl::getFrame()
{
    if (state_ != AwaitGet)
        throw new Exception("Cannot call Blender::getFrame() at this time\n");

    // Wait until the pipeline has produced at least one frame since we attached.
    while (firstPts == vizGstClient->shm->timestamp[0].pts)
        Sleep(30);

    // Get a free slot (unless we still hold one from a dropped frame).
    while (updateFrameHdr_ == NULL)
    {
        TwcShmMutex_Lock(&vizGstClient->shmMutex, -1);
        updateFrameHdr_ = (TwcVizGstFrameHeader*)TwcShmQueue_Alloc(&vizGstClient->frameQCcb);
        TwcShmMutex_Unlock(&vizGstClient->shmMutex);
        if (updateFrameHdr_ != NULL)
            break;
        TwcShmEvent_Wait(&vizGstClient->lclEvent, 1000);
    }

    TwcVizGstFrameHeader* frameHdr = updateFrameHdr_;
    TwcVizGstShm* shm;
    int framesAhead;
    TwcShmMutex_Lock(&vizGstClient->shmMutex, -1);
    for (;;)
    {
        shm = vizGstClient->shm;
        framesAhead = vitcSnDiff(shm->timestamp[1].vitcSn, shm->timestamp[0].vitcSn);
        int framesAheadPts = (int)((shm->timestamp[1].pts - shm->timestamp[0].pts) / OneFrameNs);
        int framesAheadDiff = framesAhead - framesAheadPts;
        if ((framesAheadDiff >= -3 && framesAheadDiff <= 3) || framesAheadPts <= -30 || framesAheadPts >= 60)
        {
            // Time code and pts agree (or pts is unusable): only resync if far out of range.
            if (framesAhead < -5 || framesAhead > 300)
            {
                printf("BlenderTs: Resync.  Frames Ahead %d:%d, diff=%d\n", framesAhead, framesAheadPts, framesAheadDiff);
                shm->timestamp[1] = shm->timestamp[0];
                fss = 0;
                framesAhead = 0;
            }
        }
        else
        {
            // Time code and pts disagree: trust pts and rebuild the time code from it.
            printf("BlenderTs: Small Resync: Frames Ahead %d:%d\n", framesAhead, framesAheadPts);
            shm->timestamp[1] = shm->timestamp[0];
            fss = 0;
            framesAhead = framesAheadPts;
            shm->timestamp[1].pts = shm->timestamp[1].pts + OneFrameNs * framesAheadPts;
            int vitcSn = framesAhead + shm->timestamp[1].vitcSn;
            if (vitcSn >= TWC_VITC_FRAMES_PER_DAY_DF)
                vitcSn -= TWC_VITC_FRAMES_PER_DAY_DF;
            if (vitcSn < 0)
                vitcSn += TWC_VITC_FRAMES_PER_DAY_DF;
            shm->timestamp[1].vitcSn = vitcSn;
        }
        if (framesAhead < 30)
            break;
        // Renderer is a second or more ahead: let the pipeline catch up.
        TwcShmMutex_Unlock(&vizGstClient->shmMutex);
        Sleep(30);
        TwcShmMutex_Lock(&vizGstClient->shmMutex, -1);
    }

    if (vizGstClient->shm->fastMode != 0 && framesAhead > 15)
    {
        // Fast mode: render into the same slot again without advancing time.
        drop_frame = true;
        TwcShmMutex_Unlock(&vizGstClient->shmMutex);
    }
    else
    {
        drop_frame = false;
        shm = vizGstClient->shm;
        int vitcSn = shm->timestamp[1].vitcSn + 1;
        if (vitcSn >= TWC_VITC_FRAMES_PER_DAY_DF)
            vitcSn -= TWC_VITC_FRAMES_PER_DAY_DF;
        shm->timestamp[1].vitcSn = vitcSn;
        shm->timestamp[1].vitc = serialTcToVitc(vitcSn, 1);
        // 33366666 ns, plus 1 ns on two frames out of three (keeps 3 frames = 100100000 ns).
        __int64 pts = (fss % 3 != 0) + OneFrameNs;
        frameHdr->timeDur = pts;
        pts += shm->timestamp[1].pts;
        shm->timestamp[1].pts = pts;
        TwcShmMutex_Unlock(&vizGstClient->shmMutex);
        ++fss;
        frameHdr->timeStamp = vizGstClient->shm->timestamp[1];
        frameHdr->audSamples = audioSamplesPerVideo[aud_size_ix];
        aud_size_ix = (aud_size_ix == 4) ? 0 : aud_size_ix + 1;
    }
    state_ = AwaitPut;
    ticksAtGet_ = TwcShm_GetTicks();
}

// 0x10017580. A dropped frame keeps its slot for the next getFrame.
void BlenderImpl::putFrame()
{
    if (state_ != AwaitPut)
        throw new Exception("unable to call Blender::putFrame() at this time\n");
    if (!drop_frame)
    {
        updateFrameHdr_->audFmt = audFmt;
        TwcShmMutex_Lock(&vizGstClient->shmMutex, -1);
        TwcShmQueue_Put(&vizGstClient->frameQCcb);
        TwcShmMutex_Unlock(&vizGstClient->shmMutex);
        TwcShmEvent_Wake(&vizGstClient->rmtEvent);
        updateFrameHdr_ = NULL;
    }
    state_ = AwaitGet;
    ++vizGstClient->shm->totVizFrames;
}

// 0x10017790
unsigned char* BlenderImpl::videoPtr()
{
    return (unsigned char*)updateFrameHdr_ + vizGstClient->shm->vidOffset;
}

// 0x100177E0
unsigned char* BlenderImpl::audioPtr()
{
    return (unsigned char*)updateFrameHdr_ + vizGstClient->shm->audOffset;
}

// 0x10017830
unsigned char* BlenderImpl::dataPtr()
{
    printf("libtsii dataPtr() is not supported!\n");
    return NULL;
}

// 0x100178A0. 32 bpp.
unsigned int BlenderImpl::videoPtrSize()
{
    return 4 * vizGstClient->shm->vidHeight * vizGstClient->shm->vidWidth;
}

// 0x10017900. 6 channels x 4 bytes, or 2 x 4 for the 2-in/2-out format.
unsigned int BlenderImpl::audioPtrSize()
{
    int ns = updateFrameHdr_->audSamples;
    if (audFmt != TwcVizGstAudFmt_22)
        return 24 * ns;
    return 8 * ns;
}

// 0x10017980
unsigned int BlenderImpl::dataPtrSize()
{
    printf("libtsii dataPtrSize is not supported\n");
    return 0;
}

// 0x100179F0
void BlenderImpl::getVITC(unsigned char& hour, unsigned char& minute, unsigned char& second, unsigned char& frame)
{
    VideoTimeCode vitc;
    if (state_ != AwaitPut)
        throw new Exception("unable to call Blender::getVITC() at this time\n");
    VideoTimeCode::FromInt(updateFrameHdr_->timeStamp.vitc, &vitc);
    hour = vitc.hour;
    minute = vitc.minute;
    second = vitc.second;
    frame = vitc.frame;
}

// 0x10017BC0. The sizer is not supported by the pipeline: only the state is checked.
void BlenderImpl::setSizerParams(unsigned int x, unsigned int y, unsigned int w, unsigned int h)
{
    (void)x; (void)y; (void)w; (void)h;
    if (state_ != AwaitPut)
        throw new Exception("unable to call Blender::setSizerParams() at this time\n");
}

// 0x10017ED0. Reports position 0,0 and leaves width/height as passed in.
void BlenderImpl::getSizerParams(unsigned int& x, unsigned int& y, unsigned int& w, unsigned int& h)
{
    x = 0;
    y = 0;
    w = w;
    h = h;
}

// 0x10017D10. Levels for 6 channels; the 2 spare entries are cleared.
void BlenderImpl::setAudioChannelVolume(unsigned char ch0, unsigned char ch1, unsigned char ch2,
                                        unsigned char ch3, unsigned char ch4, unsigned char ch5)
{
    if (state_ != AwaitPut)
        throw new Exception("unable to call Blender::setAudioChannelVolume() at this time\n");
    updateFrameHdr_->audLevel[0] = ch0;
    updateFrameHdr_->audLevel[1] = ch1;
    updateFrameHdr_->audLevel[2] = ch2;
    updateFrameHdr_->audLevel[3] = ch3;
    updateFrameHdr_->audLevel[4] = ch4;
    updateFrameHdr_->audLevel[5] = ch5;
    updateFrameHdr_->audLevel[6] = 0;
    updateFrameHdr_->audLevel[7] = 0;
}

// 0x10017F40. The pipeline does the mixing; the option only selects the frame's audio format.
void BlenderImpl::setAudioChannelOption(AudioChannelOption option)
{
    if (option == AudDirect)
        audFmt = (vizGstClient->shm->audChans != 6) ? TwcVizGstAudFmt_22 : TwcVizGstAudFmt_66;
    else if (option == AudLeftRight)
        audFmt = TwcVizGstAudFmt_62_lr;
    else
        audFmt = TwcVizGstAudFmt_62_dmx;
}

} // namespace tsii
