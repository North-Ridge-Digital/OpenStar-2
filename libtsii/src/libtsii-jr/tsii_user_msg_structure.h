// tsii_user_msg_structure.h -- original: i2jr\common\src\messages\tsii_user_msg_structure.h.
// The JR variant of the TS_II_BUS frame layout (720x480, 16 bpp; PDB UDTs, sizes 48 / 720896).
// libtsii-jr includes it (through tsii_ioctl.h) but never uses it: JR frames travel through the
// TwcVizGst shared memory instead. Kept for completeness of the type record.
#pragma once

typedef struct TSII_VITC_STRUCT
{
    unsigned char hour;
    unsigned char minute;
    unsigned char second;
    unsigned char frame;
} TSII_VITC;

typedef struct TsiiUserFrameCc
{
    unsigned char isValid;
    unsigned char nu1;
    unsigned char ccData[2];
} TsiiUserFrameCc;

typedef struct TsiiUserFrameGpi
{
    unsigned char isValid;
    unsigned char gpiBits;
    unsigned char nu1[2];
} TsiiUserFrameGpi;

typedef struct TsiiUserFrameHeaderStruct
{
    unsigned int hostIndex;     // +0
    unsigned int nu1;           // +4
    __int64 pts27;              // +8  27 MHz PTS
    TsiiUserFrameCc cc;         // +16
    TsiiUserFrameGpi gpi;       // +20
    TSII_VITC vitc;             // +24
    unsigned int videoSize;     // +28
    unsigned int audioSize;     // +32
    unsigned int dataSize;      // +36
    unsigned int sapSize;       // +40
} TsiiUserFrameHeader;

typedef struct TsiiUserFrameStruct
{
    TsiiUserFrameHeader header;         // +0
    unsigned char pad1[464];            // +48
    unsigned char video[720 * 480 * 2]; // +512
    unsigned char audio[12816];         // +691712
    unsigned char data[1024];           // +704528
    unsigned char sap[12816];           // +705552
    unsigned char pad2[2528];           // +718368
} TsiiUserFrame;
