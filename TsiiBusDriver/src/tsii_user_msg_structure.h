/*
 * tsii_user_msg_structure.h -- frame layout shared by user mode and TS_II_BUS (I2Jr).
 *
 * Source: shipped original i2jr\common\src\messages\tsii_user_msg_structure.h
 *   (captured: G:\i2cards\intellistar2hd\Program Files\TWC\tsiiDecoderAPI\LibTsii\i2jr\common\src\messages\).
 * Definitions are the header's; the C_ASSERTs pin the offsets the driver's code uses
 * (user frame init 0x16330, BlenderSendRenderedFrame 0x170F0, TSII_FRAME_SIZE 0xB0000 in 0x12120).
 */
#pragma once

#define VIDEO_FRAME_W   720
#define VIDEO_FRAME_H   480
#define VIDEO_FRAME_D   2

/* 720x480x2 Luma + Chroma (YCrYCb) 422 format */
#define VIDEO_FRAME_SIZE            (VIDEO_FRAME_W * VIDEO_FRAME_H * VIDEO_FRAME_D)

#define AUDIO_CHANNEL_COUNT         2   /* Stereo for I2SD? */
#define SAP_AUDIO_CHANNEL_COUNT     AUDIO_CHANNEL_COUNT
#define AUDIO_CHANNEL_SIZE          4   /* 32 bits/sample */

/* NOTE2: We need to be wary of dropframes effect on this 48Khz audio sample rate. 48000/29.97 != 1600 */
#define AUDIO_SAMPLES_MAX_PER_FRAME 1602
#define AUDIO_FRAME_SIZE        (AUDIO_SAMPLES_MAX_PER_FRAME * AUDIO_CHANNEL_COUNT * AUDIO_CHANNEL_SIZE)
#define SAP_AUDIO_FRAME_SIZE    (AUDIO_SAMPLES_MAX_PER_FRAME * SAP_AUDIO_CHANNEL_COUNT * AUDIO_CHANNEL_SIZE)
#define DATA_FRAME_SIZE         1024

#define TOTAL_FRAME_PAYLOAD_SIZE (VIDEO_FRAME_SIZE + AUDIO_FRAME_SIZE + DATA_FRAME_SIZE + SAP_AUDIO_FRAME_SIZE)

typedef struct TSII_VITC_STRUCT {
    UINT8 hour;
    UINT8 minute;
    UINT8 second;
    UINT8 frame;
} TSII_VITC, *PTSII_VITC;

/* Closed caption data */
typedef struct {
    unsigned char isValid;      /* Nonzero if data is good */
    unsigned char nu1;          /* Align */
    unsigned char ccData[2];    /* CC data bytes */
} TsiiUserFrameCc;

/* GPI (output relays) */
typedef struct {
    unsigned char isValid;      /* Nonzero if data is good */
    unsigned char gpiBits;      /* GPI data bits (initially only LSB) */
    unsigned char nu1[2];       /* Align */
} TsiiUserFrameGpi;

typedef struct TsiiUserFrameHeaderStruct {
    UINT32           hostIndex;
    UINT32           nu1;        /* Align to 8 byte boundary */
    INT64            pts27;      /* Presentation timestamp in 27 MHz (non-wrapping) */
    TsiiUserFrameCc  cc;         /* Closed captioning data */
    TsiiUserFrameGpi gpi;        /* GPI */
    TSII_VITC        vitc;       /* 4 bytes */
    UINT32           videoSize;  /* Bytes */
    UINT32           audioSize;  /* Samples (1601 or 1602) */
    UINT32           dataSize;   /* Bytes */
    UINT32           sapSize;    /* Samples (1601 or 1602) */
} TsiiUserFrameHeader, *PTsiiUserFrameHeader;

typedef struct TsiiUserFrameStruct {
    TsiiUserFrameHeader header;
    UINT8 pad1[512 - sizeof(TsiiUserFrameHeader)];  /* This has to match the TsiiFrame!!! */
    UINT8 video[VIDEO_FRAME_SIZE];
    UINT8 audio[AUDIO_FRAME_SIZE];
    UINT8 data[DATA_FRAME_SIZE];
    UINT8 sap[SAP_AUDIO_FRAME_SIZE];                /* mono SAP duplicated in L&R */
    /* The ARM DMA needs to xfer 16k size chunks so pad out if needed */
    UINT8 pad2[0x3fff & (0x4000 - ((512 + VIDEO_FRAME_SIZE + AUDIO_FRAME_SIZE + DATA_FRAME_SIZE + SAP_AUDIO_FRAME_SIZE) & 0x3fff))];
} TsiiUserFrame, *PTsiiUserFrame;

C_ASSERT(FIELD_OFFSET(TsiiUserFrameHeader, pts27) == 8);
C_ASSERT(FIELD_OFFSET(TsiiUserFrameHeader, vitc) == 24);
C_ASSERT(FIELD_OFFSET(TsiiUserFrameHeader, videoSize) == 28);
C_ASSERT(FIELD_OFFSET(TsiiUserFrameHeader, audioSize) == 32);
C_ASSERT(FIELD_OFFSET(TsiiUserFrameHeader, sapSize) == 40);
C_ASSERT(sizeof(TsiiUserFrameHeader) == 48);                    /* 0x16330 copies a 48-byte header */
C_ASSERT(FIELD_OFFSET(TsiiUserFrame, video) == 512);            /* 0x170F0 */
C_ASSERT(FIELD_OFFSET(TsiiUserFrame, audio) == 691712);         /* 0x170F0 */
C_ASSERT(FIELD_OFFSET(TsiiUserFrame, data) == 704528);          /* 0x170F0 */
C_ASSERT(FIELD_OFFSET(TsiiUserFrame, sap) == 705552);           /* 0x170F0 */
C_ASSERT(sizeof(TsiiUserFrame) == 0xB0000);                     /* TSII_FRAME_SIZE in 0x12120 */
