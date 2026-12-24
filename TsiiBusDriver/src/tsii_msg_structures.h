/*
 * tsii_msg_structures.h -- driver <-> Cirrus firmware structures (kernel frames, shared messaging).
 *
 * Source: shipped original i2jr\common\src\messages\tsii_msg_structures.h
 *   (captured: G:\i2cards\intellistar2hd\Program Files\TWC\tsiiDecoderAPI\LibTsii\i2jr\common\src\messages\).
 * Definitions are the header's; C_ASSERTs pin the offsets used by the driver code.
 */
#pragma once

#include "tsii_user_msg_structure.h"

typedef struct TsiiFrameHeaderStruct {
    TsiiUserFrameHeader user;                   /* 44 bytes (48 with alignment) */
    UINT64  hostFrameKernelLogicalAddress;      /* Logical Address (Quad-High/Low Parts) */
    /* These fields are used by the board to manage its dma buffers */
    UINT32  boardFrameIndex;
    UINT64  boardFrameVirtualAddress;
    UINT64  boardFramePhysicalAddress;
    /* Future */
    UINT32  videoFormat;                        /* 0 indicates 1080i */
    UINT32  audioFormat;                        /* 0 indicates 24bit 5.1 audio */
    /* Offsets from the start of this buffer to the data areas
     * Each buffer currently needs to be 512 byte aligned */
    UINT32  videoOffset;
    UINT32  audioOffset;
    UINT32  dataOffset;
    UINT32  sapOffset;
} TsiiFrameHeader, *PTsiiFrameHeader;
C_ASSERT(FIELD_OFFSET(TsiiFrameHeader, hostFrameKernelLogicalAddress) == 48);   /* 0x12410, 0x170F0 */
C_ASSERT(FIELD_OFFSET(TsiiFrameHeader, videoFormat) == 80);                     /* 0x12410 */
C_ASSERT(FIELD_OFFSET(TsiiFrameHeader, videoOffset) == 88);                     /* 0x12410 */
C_ASSERT(sizeof(TsiiFrameHeader) == 104);   /* "TsiiFrameHeader size = %d" prints 104 (0x12410) */

typedef struct TsiiFrameStruct {
    TsiiFrameHeader header;
    UINT8 pad1[512 - sizeof(TsiiFrameHeader)];
    UINT8 video[VIDEO_FRAME_SIZE];
    UINT8 audio[AUDIO_FRAME_SIZE];
    UINT8 data[DATA_FRAME_SIZE];
    UINT8 sap[SAP_AUDIO_FRAME_SIZE];            /* mono SAP duplicated in L&R */
    UINT8 pad2[0x3fff & (0x4000 - ((512 + VIDEO_FRAME_SIZE + AUDIO_FRAME_SIZE + DATA_FRAME_SIZE + SAP_AUDIO_FRAME_SIZE) & 0x3fff))];
} TsiiFrame, *PTsiiFrame;

#define TSII_FRAME_SIZE sizeof(TsiiFrame)
C_ASSERT(TSII_FRAME_SIZE == 0xB0000);           /* "TSII_FRAME_SIZE = 0x%x" (0x12120) */

/* ---- Shared Messaging -------------------------------------------------------------------- */
typedef enum {
    /* Either direction */
    ROLLOVER_OPCODE     = 0x0,      /* Rollover */
    TEST_OPCODE         = 0x1,      /* NOP message */
    /* From PC to Embedded */
    FRAME_OPCODE        = 0x10,     /* Output composite video, audio, CC */
    PCR_OPCODE          = 0x11,     /* PCR arrival */
    /* From Embedded to PC */
    STATS_OPCODE        = 0x20,     /* Stats KVP */
    DMA_RELEASE_OPCODE  = 0x21,     /* Release a DMA buffer */
} TSII_MSG_OPCODES;

typedef struct TsiiMsgqAdminStruct {
    UINT32 start;       /* NOTE: This is an offset from the Start of BAR. */
    UINT32 end;         /* BAR offset just past the end of buffer */
    UINT32 next_wr;     /* The BAR offset to write the next cmd. */
    UINT32 next_rd;     /* The BAR offset to start reading queued cmds. */
} TsiiMsgqAdmin, *PTsiiMsgqAdmin;

typedef enum {
    MSGQ_FROM_PC = 0,
    MSGQ_TO_PC   = 1
} TSII_MSGQ_NUM;

typedef struct TsiiMsgqStruct {
    UINT32        embedded_sync;    /* Switch between 0 and 1 until PC syncs */
    UINT32        pc_sync;          /* Embedded sets to 0, PC sets to 1 */
    TsiiMsgqAdmin queues[2];
} TsiiMsgq, *PTsiiMsgq;
/* D0Entry 0x13B50: downstream (FROM_PC) admin at BAR2+8, upstream (TO_PC) admin at BAR2+24. */
C_ASSERT(FIELD_OFFSET(TsiiMsgq, queues) + MSGQ_FROM_PC * sizeof(TsiiMsgqAdmin) == 8);
C_ASSERT(FIELD_OFFSET(TsiiMsgq, queues) + MSGQ_TO_PC * sizeof(TsiiMsgqAdmin) == 24);

#define MSG_SIGNATURE 0x13377331
typedef struct TsiiMsgHeaderStruct {
    UINT32  signature;  /* 0x13377331 */
    UINT16  msgSize;
    UINT8   command;
    UINT8   opcode;
    UINT64  dmaPtr;
    UINT32  dmaSize;
} TsiiMsgHeader, *PTsiiMsgHeader;
C_ASSERT(FIELD_OFFSET(TsiiMsgHeader, opcode) == 7 && FIELD_OFFSET(TsiiMsgHeader, dmaPtr) == 8);
C_ASSERT(sizeof(TsiiMsgHeader) == 24);  /* filler message size in TsiiSendSharedMessage 0x19670 */

typedef struct TsiiFillerMsgStruct {
    TsiiMsgHeader header;
} TsiiFillerMsg, *PTsiiFillerMsg;

typedef struct TsiiFrameMsgStruct {
    TsiiMsgHeader header;
    UINT8 hostIndex;
    UINT8 boardIndex;
    UINT8 reserved[2];
} TsiiFrameMsg, *PTsiiFrameMsg;
C_ASSERT(FIELD_OFFSET(TsiiFrameMsg, hostIndex) == 24 && sizeof(TsiiFrameMsg) == 32);   /* 0x170F0, 0x19E40 */

typedef struct TsiiDriverInitMsgStruct {
    TsiiMsgHeader header;
    INT64 currentTime;          /* original: time_t (64-bit) */
} TsiiDriverInitMsg, *PTsiiDriverInitMsg;
C_ASSERT(sizeof(TsiiDriverInitMsg) == 32);                                              /* 0x137B0 */

typedef struct TsiiPcrMsgStruct {
    TsiiMsgHeader header;
    UINT32 timer_val;
    UINT64 pcr;
} TsiiPcrMsg, *PTsiiPcrMsg;
C_ASSERT(FIELD_OFFSET(TsiiPcrMsg, pcr) == 32 && sizeof(TsiiPcrMsg) == 40);              /* 0x18F40 */

typedef struct TsiiKeyValueStruct {
    TsiiMsgHeader header;       /* 16 bytes (sic; 24) */
    UINT8 kLen;                 /* 1 byte */
    UINT8 vLen;                 /* 1 byte */
    UINT8 key[256];             /* 256 bytes */
    UINT8 value[256];           /* 256 bytes */
} TsiiKeyValueParams, *PTsiiKeyValueParams;
C_ASSERT(FIELD_OFFSET(TsiiKeyValueParams, kLen) == 24);                                 /* 0x1B760 */
C_ASSERT(FIELD_OFFSET(TsiiKeyValueParams, key) == 26);                                  /* 0x1B760 */
C_ASSERT(FIELD_OFFSET(TsiiKeyValueParams, value) == 282);                               /* 0x1B760 */
