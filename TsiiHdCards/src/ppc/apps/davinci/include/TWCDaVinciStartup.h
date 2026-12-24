/*
 * TWCDaVinciStartup.h - the rendezvous between the PPC host and a DM6467 in the DM6467's
 * DDR2 (seen by the host through BAR4), and the decoder control/status messages.
 * Types from the DWARF of the decoder TWCDM6467Server (decoder/ppc/include/
 * TWCDaVinciStartup.h); every "_le32" field is little-endian (the DM6467's ARM byte order).
 *
 *   TWCRingInfo_t  at settings.decOffset (default 0x87800000): magic 0xDEADBEEx once the
 *                  DM6467 side is up, ipc_le32 = DM6467 address of the TWCIPCInfo_t
 *   TWCIPCInfo_t   magic 0xF7DFE66A from the DM6467; ipcBase/ipcLen = the window the host
 *                  may allocate FIFOs in; the host writes fifoOffset (its TWCFifoMaster
 *                  table) and then magic 0x08201995
 */
#ifndef TWCDAVINCISTARTUP_H
#define TWCDAVINCISTARTUP_H

/* magic values: TWCHostDM6467Create (decoder TWCDM6467Server 0x10002d18); names INFERRED */
#define TWC_RING_MAGIC          0xDEADBEE0u   /* compared with & 0xFFFFFFF0 */
#define TWC_RING_MAGIC_MASK     0xFFFFFFF0u
#define TWC_IPC_MAGIC_DSP       0xF7DFE66Au   /* written by the DM6467 */
#define TWC_IPC_MAGIC_HOST      0x08201995u   /* written by the host when its FIFO table is ready */

/* line 78, size 0x10 */
struct TWCIPCInfo_s {
    int magic_le32;
    int fifoOffset_le32;
    int ipcBase_le32;
    int ipcLen_le32;
};
typedef struct TWCIPCInfo_s TWCIPCInfo_t;                                 /* line 83 */

/* line 87, size 0x100 */
struct TWCRingInfo_s {
    int magic_le32;                     /* 0x00 */
    int ringSz_le32;                    /* 0x04 */
    int ipc_le32;                       /* 0x08 */
    int InWrite_le32;                   /* 0x0c */
    int OutRead_le32;                   /* 0x10 */
    unsigned char pad0[108];
    int InRead_le32;                    /* 0x80 */
    int OutWrite_le32;                  /* 0x84 */
    unsigned char pad2[120];
};
typedef struct TWCRingInfo_s TWCRingInfo_t;                               /* line 98 */

/* line 107 */
enum TWCDM6467CtrlMsgTypes_e {
    StartDecode = 0,
    StopDecode = 1,
    SetInput = 2,
};
typedef enum TWCDM6467CtrlMsgTypes_e TWCDM6467CtrlMsgTypes_t;             /* line 112 */

/* line 115 */
enum TWCDecodeMode_s {
    TWCDecodeMode_InHd = 1,
    TWCDecodeMode_OutHd = 2,
    TWCDecodeMode_Aud6Ch = 4,
    TWCDecodeMode_AudTPcm = 8,
    TWCDecodeMode_Offline = 16,
};
typedef enum TWCDecodeMode_s TWCDecodeMode_t;                             /* line 122 */

/* line 126, size 0x24 */
struct TWCDM6467InpMsg_s {
    TWCDM6467CtrlMsgTypes_t id;
    int audioPID;
    int videoPID;
    int pcrPID;
    int dataPID;
    unsigned int input;                 /* 0 = TS FIFO from the host, 1 = ASI (main()) */
    int audioOffsetInTics;
    int dpiPID;
    TWCDecodeMode_t decodeMode;
};
typedef struct TWCDM6467InpMsg_s TWCDM6467InpMsg_t;                       /* line 136 */

/* line 140, size 0x80 */
union TWCDM6467CtrlMsg_u {
    TWCDM6467CtrlMsgTypes_t type;
    TWCDM6467InpMsg_t in;
    unsigned char pad[128];
};
typedef union TWCDM6467CtrlMsg_u TWCDM6467CtrlMsg_t;                      /* line 144 */

/* line 147 */
enum TWCDM6467StatusMsgTypes_e {
    DecodeOK = 0,
    DecodeErr = 1,
    DecodeStats = 2,
};
typedef enum TWCDM6467StatusMsgTypes_e TWCDM6467StatusMsgTypes_t;         /* line 152 */

/* line 156, size 0x24 */
struct TWCDM6467DecStatsMsg_s {
    TWCDM6467StatusMsgTypes_t type;
    unsigned int decNum;
    unsigned int videoFrameCnt;
    unsigned int audioPid;
    unsigned int audioPidCnt;
    unsigned int videoPid;
    unsigned int videoPidCnt;
    unsigned int dataPid;
    unsigned int dataPidCnt;
};
typedef struct TWCDM6467DecStatsMsg_s TWCDM6467DecStatsMsg_t;             /* line 170 */

/* line 174, size 0x80 */
union TWCDM6467StatusMsg_u {
    TWCDM6467StatusMsgTypes_t type;
    TWCDM6467DecStatsMsg_t decStats;
    unsigned char pad[128];
};
typedef union TWCDM6467StatusMsg_u TWCDM6467StatusMsg_t;                  /* line 178 */

#endif
