/* TwcShmRpc.h -- reconstructed from DWARF (original:
 * ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h, decl lines 19..255).
 *
 * Purpose: request bookkeeping for the TwcShm RPC transport (libtsii
 * shared-memory RPC used by the pipeline controller / PRC clients to command the
 * pipeline: timers, file playback, program switches).  Two intrusive-list
 * data structures:
 *   TwcShmRqPool         - free-list allocator of TwcShmRpcRqLe request
 *                          blocks (malloc(0x134) blocks reused; monotonic
 *                          rqId stamping; mallocs counter for leaks),
 *   TwcShmRpcActiveRqMgr - doubly-linked (circular sentinel `head`) list of
 *                          in-flight requests, matched by rqId and optional
 *                          clientId, with batch extraction
 *                          (FindMatchingRqs unlinks every match into a
 *                          singly-linked chain via links.next).
 *
 * Binary traceability: I2JPipeline.exe, CU
 * ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c (12 functions at
 * 0x004056bc..0x00405895).  All structs below are DWARF-exact (sizes 8/308/
 * 12/8).
 */
#ifndef TWC_SHM_RPC_H
#define TWC_SHM_RPC_H

#include <glib.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif

/* ---- wire request union (original TwcShmRpc.h:19..169) ------------------
 * Enum bodies with no DWARF typedef name are canonicalized to the umbrella's
 * _twcanon_ tags and split from their typedefs (F1 dedupe). */

#ifndef TWCTAG__twcanon_1c7565_DEFINED
#define TWCTAG__twcanon_1c7565_DEFINED
enum _twcanon_1c7565 {                 /* h:19 */
    TwcShmRpcFc_Null          = 0,
    TwcShmRpcFc_Echo          = 1,
    TwcShmRpcFc_Timer         = 2,
    TwcShmRpcFc_PlayFile      = 3,
    TwcShmRpcFc_SwitchProgram = 4,
    TwcShmRpcFc_              = 5
};
#endif /* TWCTAG__twcanon_1c7565_DEFINED */
#ifndef TWCTYPE_TwcShmRpcFc_DEFINED
#define TWCTYPE_TwcShmRpcFc_DEFINED
typedef enum _twcanon_1c7565 TwcShmRpcFc;
#endif /* TWCTYPE_TwcShmRpcFc_DEFINED */

#ifndef TWCTAG__twcanon_1c75ea_DEFINED
#define TWCTAG__twcanon_1c75ea_DEFINED
enum _twcanon_1c75ea {                 /* h:31 */
    TwcShmRpcMsgType_Rqst   = 0,
    TwcShmRpcMsgType_Resp   = 1,
    TwcShmRpcMsgType_Notify = 2,
    TwcShmRpcMsgType_       = 3
};
#endif /* TWCTAG__twcanon_1c75ea_DEFINED */
#ifndef TWCTYPE_TwcShmRpcMsgType_DEFINED
#define TWCTYPE_TwcShmRpcMsgType_DEFINED
typedef enum _twcanon_1c75ea TwcShmRpcMsgType;
#endif /* TWCTYPE_TwcShmRpcMsgType_DEFINED */

/* Common request header (h:40, size 16) */

#ifndef TWCTAG__twcanon_1c76b1_DEFINED
#define TWCTAG__twcanon_1c76b1_DEFINED
enum _twcanon_1c76b1 {                 /* h:53 */
    TwcShmRpcTimerOp_SignalAtTimeCode = 0,
    TwcShmRpcTimerOp_SignalInFrames   = 1,
    TwcShmRpcTimerOp_CancelTimeCode   = 2
};
#endif /* TWCTAG__twcanon_1c76b1_DEFINED */
#ifndef TWCTYPE_TwcShmRpcTimerOp_DEFINED
#define TWCTYPE_TwcShmRpcTimerOp_DEFINED
typedef enum _twcanon_1c76b1 TwcShmRpcTimerOp;
#endif /* TWCTYPE_TwcShmRpcTimerOp_DEFINED */

/* Timer request (h:59, size 28) */

/* Timer request with expiration (h:70, size 32) */

#ifndef TWCTYPE_TwcShmRpcFilePlayerFmt_DEFINED
#define TWCTYPE_TwcShmRpcFilePlayerFmt_DEFINED
typedef enum _TwcShmRpcFilePlayerFmt {       /* h:82 */
    TwcShmRpcFilePlayerFmt_Default = 0,
    TwcShmRpcFilePlayerFmt_Sd704   = 1,
    TwcShmRpcFilePlayerFmt_Sd720   = 2,
    TwcShmRpcFilePlayerFmt_Hd      = 3
} TwcShmRpcFilePlayerFmt;
#endif /* TWCTYPE_TwcShmRpcFilePlayerFmt_DEFINED */

#ifndef TWCTYPE_TwcShmRpcFilePlayerEnc_DEFINED
#define TWCTYPE_TwcShmRpcFilePlayerEnc_DEFINED
typedef enum _TwcShmRpcFilePlayerEnc {       /* h:90 */
    TwcShmRpcFilePlayerEnc_Default = 0,
    TwcShmRpcFilePlayerEnc_Mpeg2   = 1,
    TwcShmRpcFilePlayerEnc_H264    = 2
} TwcShmRpcFilePlayerEnc;
#endif /* TWCTYPE_TwcShmRpcFilePlayerEnc_DEFINED */

#ifndef TWCTYPE_TwcShmRpcFilePlayerFlags_DEFINED
#define TWCTYPE_TwcShmRpcFilePlayerFlags_DEFINED
typedef enum _TwcShmRpcFilePlayerFlags {     /* h:97 */
    TwcShmRpcFilePlayerFlags_UseId = 1,
    TwcShmRpcFilePlayerFlags_Load  = 2,
    TwcShmRpcFilePlayerFlags_Play  = 4,
    TwcShmRpcFilePlayerFlags_      = 5
} TwcShmRpcFilePlayerFlags;
#endif /* TWCTYPE_TwcShmRpcFilePlayerFlags_DEFINED */

/* Play-file request (h:104, size 300) */

#ifndef TWCTYPE_TwcShmRpcSwitchProgramFlags_DEFINED
#define TWCTYPE_TwcShmRpcSwitchProgramFlags_DEFINED
typedef enum _TwcShmRpcSwitchProgramFlags { /* h:129 */
    TwcShmRpcSwitchProgramFlag_None      = 0,
    TwcShmRpcSwitchProgramFlag_Nielsen   = 1,
    TwcShmRpcSwitchProgramFlag_Broadcast = 2,
    TwcShmRpcSwitchProgramFlag_Immediate = 4,
    TwcShmRpcSwitchProgramFlag_          = 8
} TwcShmRpcSwitchProgramFlags;
#endif /* TWCTYPE_TwcShmRpcSwitchProgramFlags_DEFINED */

#ifndef TWCTYPE_TwcShmRpcSwitchProgramRc_DEFINED
#define TWCTYPE_TwcShmRpcSwitchProgramRc_DEFINED
typedef enum _TwcShmRpcSwitchProgramRc {    /* h:138 */
    TwcShmRpcSwitchProgramRc_OK       =  0,
    TwcShmRpcSwitchProgramRc_NotNeeded = -1,
    TwcShmRpcSwitchProgramRc_BadPgm   =  1,
    TwcShmRpcSwitchProgramRc_Timeout  =  2,
    TwcShmRpcSwitchProgramRc_Error    =  3,
    TwcShmRpcSwitchProgramRc_         =  4
} TwcShmRpcSwitchProgramRc;
#endif /* TWCTYPE_TwcShmRpcSwitchProgramRc_DEFINED */

/* Switch-program request (h:147, size 36) */

/* Full request (h:162, size 300) */

/* ---- list plumbing (implemented in TwcShmRpc.c) ------------------------- */

/* Intrusive doubly-linked list node (h:176, size 8) */

/* Request + list node (h:190, size 308) */

/* Free-list pool of TwcShmRpcRqLe (h:200, size 12; `free` is a singly-linked
 * chain threaded through links.next) */

/* Active-request manager (h:229, size 8): circular doubly-linked list with
 * sentinel node `head` (empty list: head.next == head.prev == &head) */

/* Match predicate for FindMatchingRqs */
#ifndef TWCTYPE_TwcShmRpcRqMatchFn_DEFINED
#define TWCTYPE_TwcShmRpcRqMatchFn_DEFINED
typedef int (*TwcShmRpcRqMatchFn)(unsigned char *userData, TwcShmRpcRqLe *rq);
#endif /* TWCTYPE_TwcShmRpcRqMatchFn_DEFINED */

/* --- API (prototype locations = original header decl lines) -------------- */
void            TwcShmRpcLe_Unlink(TwcShmRpcLe *self);

void            TwcShmRqPool_Init(TwcShmRqPool *self);            /* h:209 */
TwcShmRpcRqLe * TwcShmRqPool_Alloc(TwcShmRqPool *self);           /* h:215 */
void            TwcShmRqPool_Free(TwcShmRqPool *self, TwcShmRpcRqLe *rq);
void            TwcShmRqPool_FreeSList(TwcShmRqPool *self,
                                       TwcShmRpcRqLe *rq);        /* h:221 */
void            TwcShmRqPool_Destroy(TwcShmRqPool *self);
int             TwcShmRqPool_GetFreeSize(TwcShmRqPool *self);     /* h:224 */

void            TwcShmRpcActiveRqMgr_Init(TwcShmRpcActiveRqMgr *self); /* h:236 */
void            TwcShmRpcActiveRqMgr_ActivateRq(TwcShmRpcActiveRqMgr *self,
                                                 TwcShmRpcRqLe *rq);    /* h:242 */
TwcShmRpcRqLe * TwcShmRpcActiveRqMgr_FindRq(TwcShmRpcActiveRqMgr *self,
                                             int rqId,
                                             unsigned char *clientId,
                                             int dq);
TwcShmRpcRqLe * TwcShmRpcActiveRqMgr_FindMatchingRqs(
                    TwcShmRpcActiveRqMgr *self, unsigned char *userData,
                    TwcShmRpcRqMatchFn MatchFn);                  /* h:250 */
int             TwcShmRpcActiveRqMgr_GetSize(TwcShmRpcActiveRqMgr *self); /* h:255 */

#ifdef __cplusplus
}
#endif
#endif /* TWC_SHM_RPC_H */
