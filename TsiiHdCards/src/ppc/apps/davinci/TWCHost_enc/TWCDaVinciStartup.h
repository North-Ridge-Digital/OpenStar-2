/*
 * TWCDaVinciStartup.h (encoder revision) - the rendezvous between the PPC host and a DM6467
 * and the control/status messages of the encoder card (MISTRAL).
 *
 * No DWARF on the PPC side of the encoder. Ring/IPC blocks: unchanged from the decoder
 * revision (davinci/include/TWCDaVinciStartup.h, decoder DWARF); the encoder's
 * TWCHostDM6467Create (TWCEncServer 0x10003e6c) uses the same offsets and magics, and the
 * DWARF of the DM6467-side programs built from the same tree (davinci-arm/dsp/TWCEncode
 * types.h, TWCRingInfo_s / TWCIPCInfo_s) has the same layouts.
 * Message types: names from the same DM6467-side DWARF (TWCDM6467CtrlMsgTypes_e,
 * TWCDM6467StatusMsgTypes_e, TWCDM6467FifoAllocMsg_s); the SetOutput message has no DWARF
 * anywhere: its layout is what TWCEncServer main() (0x10002ba8) writes, field names INFERRED
 * from the environment variables that fill them.
 *
 * Every field is little-endian ("_le32" in the ring/IPC blocks; the message fields too, the
 * DM6467 is an ARM/C64x+ in little-endian mode): the PPC writes them byte-swapped.
 */
#ifndef TWCDAVINCISTARTUP_ENC_H
#define TWCDAVINCISTARTUP_ENC_H

/* magic values (TWCHostDM6467Create); names INFERRED */
#define TWC_RING_MAGIC          0xDEADBEE0u   /* compared with & 0xFFFFFFF0 */
#define TWC_RING_MAGIC_MASK     0xFFFFFFF0u
#define TWC_IPC_MAGIC_DSP       0xF7DFE66Au   /* written by the DM6467 */
#define TWC_IPC_MAGIC_HOST      0x08201995u   /* written by the host when its FIFO table is ready */

/* size 0x10 */
struct TWCIPCInfo_s {
    int magic_le32;
    int fifoOffset_le32;
    int ipcBase_le32;
    int ipcLen_le32;
};
typedef struct TWCIPCInfo_s TWCIPCInfo_t;

/* size 0x100 */
struct TWCRingInfo_s {
    int magic_le32;                     /* 0x00 */
    int ringSz_le32;                    /* 0x04 */
    int ipc_le32;                       /* 0x08 DM6467 address of the TWCIPCInfo_t; the
                                           DM6467 clears it when its side shuts down */
    int InWrite_le32;                   /* 0x0c */
    int OutRead_le32;                   /* 0x10 */
    unsigned char pad0[108];
    int InRead_le32;                    /* 0x80 */
    int OutWrite_le32;                  /* 0x84 */
    unsigned char pad2[120];
};
typedef struct TWCRingInfo_s TWCRingInfo_t;

/* host -> DM6467, over the "CtrlProducer" FIFO (id 0xABCD) */
enum TWCDM6467CtrlMsgTypes_e {
    StartApp = 0,                       /* sent once per DaVinci after the connection is up */
    AckAlloc = 1,                       /* answer to AppAllocFifo once the FIFO exists */
    StartProc = 2,                      /* sent when every DaVinci has reported AppReady */
    SetOutput = 3,                      /* TS mux parameters (DaVinci 0 and 1) */
    StopApp = 4,
};
typedef enum TWCDM6467CtrlMsgTypes_e TWCDM6467CtrlMsgTypes_t;

/* DM6467 -> host, over the "StatusConsumer" FIFO (id 0xABCE) */
enum TWCDM6467StatusMsgTypes_e {
    AppOK = 0,
    AppErr = 1,                         /* TWCEncServer: stops every DaVinci */
    AppAllocFifo = 2,                   /* TWCDM6467FifoAllocMsg_t: create a FIFO (host = producer) */
    AppReady = 3,
};
typedef enum TWCDM6467StatusMsgTypes_e TWCDM6467StatusMsgTypes_t;

/* size 0x18 (DM6467-side DWARF; the type field is declared with the ctrl enum there) */
struct TWCDM6467FifoAllocMsg_s {
    TWCDM6467CtrlMsgTypes_t type;
    unsigned int id;
    unsigned int fifoLen;
    unsigned int elements;
    unsigned int maxAlloc;
    unsigned int fixed;
};
typedef struct TWCDM6467FifoAllocMsg_s TWCDM6467FifoAllocMsg_t;

/* size 0x80 */
union TWCDM6467StatusMsg_u {
    TWCDM6467StatusMsgTypes_t type;
    TWCDM6467FifoAllocMsg_t alloc;
    unsigned char pad[128];
};
typedef union TWCDM6467StatusMsg_u TWCDM6467StatusMsg_t;

/*
 * SetOutput payload, size 0x38 (INFERRED type and field names; offsets and the source of
 * every value from TWCEncServer main() 0x10002ba8). Defaults are those of TWCEncServer.
 */
struct TWCDM6467OutputMsg_s {
    TWCDM6467CtrlMsgTypes_t type;       /* 0x00 SetOutput */
    unsigned int enable;                /* 0x04 always 1 */
    unsigned int toHost;                /* 0x08 1 when TWCEncServer has a tsOut argument
                                           (TS bundles wanted in the TSFifo) */
    unsigned int pmtPid;                /* 0x0c TSTORM_ENC_PMT_PID (31) */
    unsigned int vidPid;                /* 0x10 TSTORM_ENC_VID_PID (32) */
    unsigned int audPid;                /* 0x14 TSTORM_ENC_AUD_PID (33) */
    int audDelay;                       /* 0x18 TSTORM_ENC_AUD_DELAY (-3920) */
    unsigned int tsRate;                /* 0x1c TSTORM_ENC_TSRATE (20000000) */
    unsigned int dpiPid;                /* 0x20 TSTORM_ENC_DPI_PID (220) */
    unsigned int emaudio;               /* 0x24 environment variable "emaudio" (3) */
    unsigned int emaudPid;              /* 0x28 TSTORM_ENC_EMAUD_PID (audio PID + 1) */
    char emaudLang[4];                  /* 0x2c TSTORM_ENC_EMAUD_LANG ("spa"), 3 bytes copied */
    unsigned int emaudBsmod;            /* 0x30 TSTORM_ENC_EMAUD_BSMOD (0) */
    unsigned int emaudSilence;          /* 0x34 TSTORM_ENC_EMAUD_SILENCE (15) */
};
typedef struct TWCDM6467OutputMsg_s TWCDM6467OutputMsg_t;

/* size 0x80 */
union TWCDM6467CtrlMsg_u {
    TWCDM6467CtrlMsgTypes_t type;
    TWCDM6467OutputMsg_t out;
    unsigned char pad[128];
};
typedef union TWCDM6467CtrlMsg_u TWCDM6467CtrlMsg_t;

#endif
