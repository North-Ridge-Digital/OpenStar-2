// tsii_user_msg_structure.h -- original: i2hd\common\messages\tsii_user_msg_structure.h.
// Layouts from the libtsii-hd PDB UDTs (TsiiUserFrameHeaderStruct 68 bytes,
// TsiiUserFrameStruct 8366128 bytes). The frame is driver memory mapped into the caller by
// IOCTL_TSII_VIDEO_GET; libtsii only reads and writes it in place.
#pragma once

typedef struct TSII_VITC_STRUCT
{
    unsigned char hour;
    unsigned char minute;
    unsigned char second;
    unsigned char frame;
} TSII_VITC;

typedef struct TsiiUserFrameHeaderStruct
{
    unsigned char hostIndex;                // +0
    unsigned char pad1[3];
    unsigned char* frameUserVirtualAddress; // +4
    TSII_VITC vitc;                         // +8  time code of this frame
    unsigned int videoSize;                 // +12
    unsigned int audioSize;                 // +16
    unsigned int dataSize;                  // +20
    unsigned int mpegSize;                  // +24
    unsigned int bkgHorizOffset;            // +28 sizer (background picture placement)
    unsigned int bkgVertOffset;             // +32
    unsigned int bkgWidth;                  // +36
    unsigned int bkgHeight;                 // +40
    unsigned int audioBlendChan0;           // +44 per-channel blend level
    unsigned int audioBlendChan1;
    unsigned int audioBlendChan2;
    unsigned int audioBlendChan3;
    unsigned int audioBlendChan4;
    unsigned int audioBlendChan5;           // +64
} TsiiUserFrameHeader;

typedef struct TsiiUserFrameStruct
{
    TsiiUserFrameHeader header;             // +0
    unsigned char pad[444];
    unsigned char video[1920 * 1080 * 4];   // +512     8294400 (32bpp 1080i)
    unsigned char audio[38448];             // +8294912 1602 samples * 6 ch * 4 bytes
    unsigned char data[32768];              // +8333360
} TsiiUserFrame;
