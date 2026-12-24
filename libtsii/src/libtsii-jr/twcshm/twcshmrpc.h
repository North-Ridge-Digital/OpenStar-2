/* twcshmrpc.h -- original: i2jr\pc\src\i2jr_libtsii\twcshm\twcshmrpc.h.
 * Messages exchanged over the "TwcLibTsiiPipeline" pipe between libtsii-jr (client) and
 * I2JPipeline (server), plus the request pool / active-request list used on both sides.
 * Layouts: libtsii-jr PDB UDTs (sizes quoted), names as in G:\I2jPipeline\include\TwcShmRpc.h.
 */
#ifndef TWCSHMRPC_H
#define TWCSHMRPC_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum TwcShmRpcFc {
    TwcShmRpcFc_Null = 0,
    TwcShmRpcFc_Echo = 1,
    TwcShmRpcFc_Timer = 2,
    TwcShmRpcFc_PlayFile = 3,
    TwcShmRpcFc_SwitchProgram = 4,
    TwcShmRpcFc_ = 5
} TwcShmRpcFc;

typedef enum TwcShmRpcMsgType {
    TwcShmRpcMsgType_Rqst = 0,
    TwcShmRpcMsgType_Resp = 1,
    TwcShmRpcMsgType_Notify = 2,
    TwcShmRpcMsgType_ = 3
} TwcShmRpcMsgType;

typedef enum TwcShmRpcTimerOp {
    TwcShmRpcTimerOp_SignalAtTimeCode = 0,
    TwcShmRpcTimerOp_SignalInFrames = 1,
    TwcShmRpcTimerOp_CancelTimeCode = 2
} TwcShmRpcTimerOp;

typedef enum TwcShmRpcFilePlayerFmt {
    TwcShmRpcFilePlayerFmt_Default = 0,
    TwcShmRpcFilePlayerFmt_Sd704 = 1,
    TwcShmRpcFilePlayerFmt_Sd720 = 2,
    TwcShmRpcFilePlayerFmt_Hd = 3
} TwcShmRpcFilePlayerFmt;

typedef enum TwcShmRpcFilePlayerEnc {
    TwcShmRpcFilePlayerEnc_Default = 0,
    TwcShmRpcFilePlayerEnc_Mpeg2 = 1,
    TwcShmRpcFilePlayerEnc_H264 = 2
} TwcShmRpcFilePlayerEnc;

typedef enum TwcShmRpcFilePlayerFlags {
    TwcShmRpcFilePlayerFlags_UseId = 1,
    TwcShmRpcFilePlayerFlags_Load = 2,
    TwcShmRpcFilePlayerFlags_Play = 4,
    TwcShmRpcFilePlayerFlags_ = 5
} TwcShmRpcFilePlayerFlags;

typedef enum TwcShmRpcSwitchProgramFlags {
    TwcShmRpcSwitchProgramFlag_None = 0,
    TwcShmRpcSwitchProgramFlag_Nielsen = 1,
    TwcShmRpcSwitchProgramFlag_Broadcast = 2,
    TwcShmRpcSwitchProgramFlag_Immediate = 4,
    TwcShmRpcSwitchProgramFlag_ = 8
} TwcShmRpcSwitchProgramFlags;

typedef enum TwcShmRpcSwitchProgramRc {
    TwcShmRpcSwitchProgramRc_OK = 0,
    TwcShmRpcSwitchProgramRc_NotNeeded = -1,
    TwcShmRpcSwitchProgramRc_BadPgm = 1,
    TwcShmRpcSwitchProgramRc_Timeout = 2,
    TwcShmRpcSwitchProgramRc_Error = 3,
    TwcShmRpcSwitchProgramRc_ = 4
} TwcShmRpcSwitchProgramRc;

typedef struct TwcShmRpcRqBase {        /* 16 */
    int fc;                             /* TwcShmRpcFc */
    int rqType;                         /* TwcShmRpcMsgType */
    int rqId;                           /* stamped by TwcShmRqPool_Alloc */
    unsigned char* clientId;            /* opaque to the server; echoed back */
} TwcShmRpcRqBase;

typedef struct TwcShmRpcTimerRqInfo {   /* 28 */
    TwcShmRpcRqBase base;
    unsigned char timeSource;           /* tsii::TimeSource */
    unsigned char timerOp;              /* TwcShmRpcTimerOp */
    unsigned char nu1[2];
    unsigned int time;                  /* vitc int (VideoTimeCode::ToInt) or frame count */
    unsigned int handle;                /* client event HANDLE, set on expiry */
} TwcShmRpcTimerRqInfo;

typedef struct TwcShmRpcTimerRqInfoExt {    /* 32 (server side) */
    TwcShmRpcTimerRqInfo tmrBase;
    unsigned int expTime;
} TwcShmRpcTimerRqInfoExt;

typedef struct TwcShmRpcPlayFileRqInfo {    /* 300 */
    TwcShmRpcRqBase base;
    TwcShmRpcFilePlayerFlags flags;
    unsigned int id;
    char filePath[256];
    TwcShmRpcFilePlayerFmt fmt;
    TwcShmRpcFilePlayerEnc enc;
    int bcstPgm;
    unsigned int vitcStart;
    unsigned int vitcEnd;
} TwcShmRpcPlayFileRqInfo;

typedef struct TwcShmRpcSwitchProgramRqInfo {   /* 36 */
    TwcShmRpcRqBase base;
    TwcShmRpcSwitchProgramRc rc;        /* filled in by the reply */
    TwcShmRpcSwitchProgramFlags flags;
    unsigned int switchTime;
    int nielId;
    int bcstId;
} TwcShmRpcSwitchProgramRqInfo;

typedef union TwcShmRpcRq {             /* 300 */
    TwcShmRpcRqBase base;
    TwcShmRpcTimerRqInfo timer;
    TwcShmRpcTimerRqInfoExt timerExt;
    TwcShmRpcPlayFileRqInfo playFile;
    TwcShmRpcSwitchProgramRqInfo switchProgram;
} TwcShmRpcRq;

typedef struct TwcShmRpcLe_s {          /* 8 */
    struct TwcShmRpcLe_s* next;
    struct TwcShmRpcLe_s* prev;
} TwcShmRpcLe_s;

typedef struct TwcShmRpcRqLe_s {        /* 308 */
    TwcShmRpcLe_s links;
    TwcShmRpcRq rq;
} TwcShmRpcRqLe_s;

typedef struct TwcShmRqPool {           /* 12 */
    TwcShmRpcRqLe_s* free;              /* singly linked through links.next */
    int rqId;
    int mallocs;
} TwcShmRqPool;

typedef struct TwcShmRpcActiveRqMgr {   /* 8: circular list, head is the sentinel */
    TwcShmRpcLe_s head;
} TwcShmRpcActiveRqMgr;

void TwcShmRpcLe_Unlink(TwcShmRpcLe_s* self);
void TwcShmRqPool_Init(TwcShmRqPool* self);
void TwcShmRqPool_Destroy(TwcShmRqPool* self);
TwcShmRpcRqLe_s* TwcShmRqPool_Alloc(TwcShmRqPool* self);
void TwcShmRqPool_Free(TwcShmRqPool* self, TwcShmRpcRqLe_s* rq);
void TwcShmRqPool_FreeSList(TwcShmRqPool* self, TwcShmRpcRqLe_s* rq);
int  TwcShmRqPool_GetFreeSize(TwcShmRqPool* self);
void TwcShmRpcActiveRqMgr_Init(TwcShmRpcActiveRqMgr* self);
void TwcShmRpcActiveRqMgr_ActivateRq(TwcShmRpcActiveRqMgr* self, TwcShmRpcRqLe_s* rq);
TwcShmRpcRqLe_s* TwcShmRpcActiveRqMgr_FindRq(TwcShmRpcActiveRqMgr* self, int rqId, unsigned char* clientId, int dq);
TwcShmRpcRqLe_s* TwcShmRpcActiveRqMgr_FindMatchingRqs(TwcShmRpcActiveRqMgr* self, unsigned char* userData,
                                                       int (__cdecl *MatchFn)(unsigned char*, TwcShmRpcRqLe_s*));
int  TwcShmRpcActiveRqMgr_GetSize(TwcShmRpcActiveRqMgr* self);

#ifdef __cplusplus
}
#endif

#endif /* TWCSHMRPC_H */
