// blenderimpl.cpp -- original: i2hd\libtsii\libtsii-hd\blenderimpl.cpp.
// Frame loop against \\.\TS_II_BUS\Blender. The driver maps a TsiiUserFrame into the process on
// IOCTL_TSII_VIDEO_GET and takes it back on IOCTL_TSII_VIDEO_PUT. Addresses: libtsii-hd.dll.
// Evidence: decomp_native/libtsii-hd/by_module/BlenderImpl.c.

#include "stdafx.h"
#include "blenderimpl.h"
#include "board.h"
#include "exception.h"

namespace tsii {

// 0x10012340. Not opened overlapped: all Blender IOCTLs are synchronous.
// When the caller wants only 2 audio channels the 6-channel board audio is down-mixed.
BlenderImpl::BlenderImpl(Mode mode)
{
    state_ = AwaitStart;
    audioTempBuf_ = NULL;
    DWORD access = (mode != Status) ? (GENERIC_READ | GENERIC_WRITE) : GENERIC_READ;
    DWORD share = (mode == Status) ? (FILE_SHARE_READ | FILE_SHARE_WRITE) : FILE_SHARE_READ;
    handle_ = CreateFileW(L"\\\\.\\TS_II_BUS\\Blender", access, share, NULL, OPEN_EXISTING, 0, NULL);
    if (handle_ == INVALID_HANDLE_VALUE)
        throw Exception("unable to open tsii Blender\n");
    BoardInfo* bdi = Board::getBoardInfo();
    audioChannelsWanted_ = bdi->getNumAudioChannels();
    audioChannelOption_ = (audioChannelsWanted_ != 2) ? AudDirect : AudDownMix;
}

// 0x10012930. Hands back a frame still held by the caller before closing.
BlenderImpl::~BlenderImpl()
{
    if (handle_ != NULL && handle_ != INVALID_HANDLE_VALUE)
    {
        if (state_ == AwaitPut)
            putFrame();
        CloseHandle(handle_);
    }
    operator delete(audioTempBuf_);     // allocated with new[] (original mismatch kept)
}

// 0x10012A40
void BlenderImpl::start()
{
    DWORD nbytes;
    if (state_ != AwaitStart)
        throw Exception("You can only call Blender::start once!\n");
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_VIDEO_START, NULL, 0, NULL, 0, &nbytes, NULL);
    if (!rc)
        throw Exception("unable to start the Blender\n");
    state_ = AwaitGet;
}

// 0x10012C80. Blocks in the driver until a frame is free.
void BlenderImpl::getFrame()
{
    DWORD nbytes;
    if (state_ != AwaitGet)
        throw Exception("Cannot call Blender::getFrame() at this time\n");
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_VIDEO_GET, NULL, 0, &params_, sizeof(params_), &nbytes, NULL);
    if (!rc)
        throw Exception("unable to get frame from tsii Blender\n");
    if (audioChannelOption_ != AudDirect && audioTempBuf_ == NULL)
        audioTempBuf_ = (int*)new char[0x9630];     // 38448 = sizeof(TsiiUserFrame::audio)
    state_ = AwaitPut;
}

// 0x10012F00. For a 2-channel option the caller has rendered 6 big-endian 32-bit channels
// into audioTempBuf_; they are reduced to 2 channels in the frame here.
// Down-mix: L' = 75/128 L + 53/128 C, R' = 75/128 R + 53/128 C (each term pre-divided by 128).
void BlenderImpl::putFrame()
{
    DWORD nbytes;
    if (state_ != AwaitPut)
        throw Exception("unable to call Blender::putFrame() at this time\n");

    if (audioChannelOption_ != AudDirect)
    {
        int numSamples = (params_.uFrame->header.audioSize >> 2) / audioChannelsWanted_;
        int* src = audioTempBuf_;
        int* dst = (int*)params_.uFrame->audio;
        if (numSamples != 1601 && numSamples != 1602)
        {
            printf("numSamples = %d\n", numSamples);
            numSamples = 1601;
        }
        if (audioChannelOption_ == AudLeftRight)
        {
            for (int s = 0; s < numSamples; ++s)
            {
                int l = src[0];
                int r = src[1];
                dst[0] = l;
                dst[1] = r;
                src += 6;
                dst += 2;
            }
        }
        else if (audioChannelOption_ == AudDownMix)
        {
            for (int s = 0; s < numSamples; ++s)
            {
                int l = (int)_byteswap_ulong(src[0]);
                int r = (int)_byteswap_ulong(src[1]);
                int c = (int)_byteswap_ulong(src[2]);
                int lout = 53 * (c / 128) + 75 * (l / 128);
                int rout = 53 * (c / 128) + 75 * (r / 128);
                dst[0] = (int)_byteswap_ulong(lout);
                dst[1] = (int)_byteswap_ulong(rout);
                src += 6;
                dst += 2;
            }
        }
    }

    // Only the first byte (the frame handle) is passed in.
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_VIDEO_PUT, &params_, 1, NULL, 0, &nbytes, NULL);
    if (!rc)
        throw Exception("unable to put frame to tsii Blender\n");
    params_.uFrame = NULL;
    state_ = AwaitGet;
}

// 0x10013390
unsigned char* BlenderImpl::videoPtr()
{
    return params_.uFrame->video;
}

// 0x100133E0
unsigned char* BlenderImpl::audioPtr()
{
    if (audioChannelOption_ != AudDirect)
        return (unsigned char*)audioTempBuf_;
    return params_.uFrame->audio;
}

// 0x10013440
unsigned char* BlenderImpl::dataPtr()
{
    return params_.uFrame->data;
}

// 0x10013490
unsigned int BlenderImpl::videoPtrSize()
{
    return params_.uFrame->header.videoSize;
}

// 0x100134D0. The scratch buffer holds 6 channels for every 2 in the frame.
unsigned int BlenderImpl::audioPtrSize()
{
    if (audioChannelOption_ != AudDirect)
        return 3 * params_.uFrame->header.audioSize;
    return params_.uFrame->header.audioSize;
}

// 0x10013530
unsigned int BlenderImpl::dataPtrSize()
{
    return params_.uFrame->header.dataSize;
}

// 0x10013570
void BlenderImpl::setAudioChannelVolume(unsigned char ch0, unsigned char ch1, unsigned char ch2,
                                        unsigned char ch3, unsigned char ch4, unsigned char ch5)
{
    if (state_ != AwaitPut)
        throw Exception("unable to call Blender::setAudioChannelVolume() at this time\n");
    params_.uFrame->header.audioBlendChan0 = ch0;
    params_.uFrame->header.audioBlendChan1 = ch1;
    params_.uFrame->header.audioBlendChan2 = ch2;
    params_.uFrame->header.audioBlendChan3 = ch3;
    params_.uFrame->header.audioBlendChan4 = ch4;
    params_.uFrame->header.audioBlendChan5 = ch5;
}

// 0x10013700
void BlenderImpl::getVITC(unsigned char& hour, unsigned char& minute, unsigned char& second, unsigned char& frame)
{
    if (state_ != AwaitPut)
        throw Exception("unable to call Blender::getVITC() at this time\n");
    hour = params_.uFrame->header.vitc.hour;
    minute = params_.uFrame->header.vitc.minute;
    second = params_.uFrame->header.vitc.second;
    frame = params_.uFrame->header.vitc.frame;
}

// 0x10013870
void BlenderImpl::setSizerParams(unsigned int x, unsigned int y, unsigned int w, unsigned int h)
{
    if (state_ != AwaitPut)
        throw Exception("unable to call Blender::setSizerParams() at this time\n");
    params_.uFrame->header.bkgHorizOffset = x;
    params_.uFrame->header.bkgVertOffset = y;
    params_.uFrame->header.bkgWidth = w;
    params_.uFrame->header.bkgHeight = h;
}

// 0x100139E0. No state check.
void BlenderImpl::getSizerParams(unsigned int& x, unsigned int& y, unsigned int& w, unsigned int& h)
{
    x = params_.uFrame->header.bkgHorizOffset;
    y = params_.uFrame->header.bkgVertOffset;
    w = params_.uFrame->header.bkgWidth;
    h = params_.uFrame->header.bkgHeight;
}

// 0x10013A60
void BlenderImpl::setAudioChannelOption(AudioChannelOption option)
{
    audioChannelOption_ = option;
}

} // namespace tsii
