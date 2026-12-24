/* TwcShmIpc.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * TWC shared-memory / named-pipe IPC primitives ("libtsii TwcShm IPC"):
 *  - TwcShmQueue    : lock-free-ish SPSC ring queue living in shared memory
 *                     (MCB in shm + per-process CCB view over the slot arena).
 *  - TwcShmMutex    : named Win32 mutex ("Global\TwcShmMtx<name>") with a
 *                     priority-boost while held (boost to 15, restore after).
 *  - TwcLocalMutex  : CRITICAL_SECTION wrapper with the same priority boost and
 *                     a >30 ms contention printf.
 *  - TwcShmEvent    : named ("Global\TwcShmEvt<name>") or anonymous Win32 event.
 *  - TwcShmMemory   : named file mapping ("Global\TwcShmMem<name>") mapped into
 *                     the process; aborts with a MessageBox if creation fails
 *                     ("Might need to run as administrator").
 *  - TwcShmPipe{Server,Client} : named-pipe ("\\.\pipe\<name>") message channel
 *                     with ReadFileEx/APC completion callbacks (see .c).
 *
 * Struct layouts below are taken verbatim from DWARF (decl_file:decl_line and
 * member offsets recorded in comments); typedef names are the DWARF typedef
 * names where recovered (types_external.h), the struct tag names are the IDA
 * anonymous tags where DWARF kept the struct anonymous.
 * Traceability: struct sizes/offsets cross-checked against decomp_raw/hd/TwcShmIpc.c
 * field accesses (e.g. TwcShmPipeServerRemote.oRead at +20 used as the APC
 * OVERLAPPED anchor).
 */
#ifndef TWC_SHM_IPC_H
#define TWC_SHM_IPC_H

#include <windows.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif

/* Magic stamped into TwcShmQueueMcb.beenInited at SysInit (0x11221144). */
#define TWC_SHM_QUEUE_INIT_MAGIC 287454020

/* ---------------------------------------------------------------------------
 * Shared-memory SPSC ring queue
 * ------------------------------------------------------------------------ */

/* TwcShmQueueMcb -- ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17, size 36.
 * Lives in shared memory; index fields are volatile (cross-process).
 * Local copy guarded by the umbrella's TWCTYPE macro so whichever definition
 * is seen first wins (F1: single definition site = TwcDwarfTypes.h). */
#ifndef TWCTYPE_TwcShmQueueMcb_DEFINED
#define TWCTYPE_TwcShmQueueMcb_DEFINED
typedef struct TwcShmQueueMcb_s {        /* IDA tag _twcanon_7f41 */
    int          beenInited;   /* +0  TWC_SHM_QUEUE_INIT_MAGIC once SysInit ran */
    int          numElem;      /* +4  ring capacity (slots) */
    int          elemSize;     /* +8  bytes per slot */
    volatile int numBusy;      /* +12 slots allocated and not yet freed */
    volatile int numReady;     /* +16 slots Put() but not yet Get() */
    volatile int nxtGet;       /* +20 consumer read index */
    volatile int nxtFree;      /* +24 consumer release index */
    volatile int nxtAlloc;     /* +28 producer alloc index */
    volatile int nxtPut;       /* +32 producer commit index */
} TwcShmQueueMcb;
#endif /* TWCTYPE_TwcShmQueueMcb_DEFINED */

/* TwcShmQueueCcb -- ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34, size 12.
 * Per-client (per-process) view over the MCQ + slot arena. */
#ifndef TWCTYPE_TwcShmQueueCcb_DEFINED
#define TWCTYPE_TwcShmQueueCcb_DEFINED
typedef struct TwcShmQueueCcb_s {        /* IDA tag _twcanon_800b */
    TwcShmQueueMcb * mcb;      /* +0 shared control block */
    unsigned char  * slotMem;  /* +4 base of numElem*elemSize slot arena */
    int              curSlot;  /* +8 slot held by this client, -1 if none */
} TwcShmQueueCcb;
#endif /* TWCTYPE_TwcShmQueueCcb_DEFINED */

void  TwcShmQueue_SysInit(TwcShmQueueMcb *mcb, int numElem, int elemSize);
void  TwcShmQueue_ClientInit(TwcShmQueueCcb *ccb, TwcShmQueueMcb *mcb, void *slotMem);
void  TwcShmQueue_ProducerRestart(TwcShmQueueCcb *ccb);   /* drop un-Put allocs */
void  TwcShmQueue_ConsumerRestart(TwcShmQueueCcb *ccb);   /* drop un-Get/Free slots */
void *TwcShmQueue_Alloc(TwcShmQueueCcb *ccb);             /* NULL when full */
void  TwcShmQueue_Put(TwcShmQueueCcb *ccb);               /* commit curSlot */
void *TwcShmQueue_Get(TwcShmQueueCcb *ccb);               /* NULL when empty */
void  TwcShmQueue_Free(TwcShmQueueCcb *ccb);              /* release curSlot */

/* ---------------------------------------------------------------------------
 * Synchronization primitives
 * ------------------------------------------------------------------------ */

/* TwcShmMutex -- ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71, size 16. */
#ifndef TWCTYPE_TwcShmMutex_DEFINED
#define TWCTYPE_TwcShmMutex_DEFINED
typedef struct TwcShmMutex_s {           /* IDA tag _twcanon_8062 */
    HANDLE   ghMutex;   /* +0  named Win32 mutex */
    char   * name;      /* +4  strdup()ed base name */
    HANDLE   hThread;   /* +8  owner thread (set on Lock) */
    int      oldPri;    /* +12 owner's saved priority */
} TwcShmMutex;
#endif /* TWCTYPE_TwcShmMutex_DEFINED */

/* TwcLocalMutex -- ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95, size 32. */
#ifndef TWCTYPE_TwcLocalMutex_DEFINED
#define TWCTYPE_TwcLocalMutex_DEFINED
typedef struct TwcLocalMutex_s {          /* IDA tag _twcanon_9a08 */
    CRITICAL_SECTION critSect; /* +0 */
    HANDLE           hThread;  /* +24 owner thread (set on Lock) */
    int              oldPri;   /* +28 owner's saved priority */
} TwcLocalMutex;
#endif /* TWCTYPE_TwcLocalMutex_DEFINED */

/* TwcShmEvent -- ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115, size 8. */
#ifndef TWCTYPE_TwcShmEvent_DEFINED
#define TWCTYPE_TwcShmEvent_DEFINED
typedef struct TwcShmEvent_s {            /* IDA tag _twcanon_80c2 */
    HANDLE handle;   /* +0 */
    char * name;     /* +4 (named variant only; InitLocal leaves NULL) */
} TwcShmEvent;
#endif /* TWCTYPE_TwcShmEvent_DEFINED */

/* TwcShmMemory -- ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143, size 12. */
#ifndef TWCTYPE_TwcShmMemory_DEFINED
#define TWCTYPE_TwcShmMemory_DEFINED
typedef struct TwcShmMemory_s {           /* IDA tag _twcanon_80fe */
    HANDLE          handle;  /* +0 file-mapping handle */
    char          * name;    /* +4 */
    unsigned char * mem;     /* +8 mapped view (NULL if MapViewOfFile failed) */
} TwcShmMemory;
#endif /* TWCTYPE_TwcShmMemory_DEFINED */

int  TwcShmMutex_Init(TwcShmMutex *m, const char *name);
int  TwcShmMutex_Lock(TwcShmMutex *m, int maxMs);   /* maxMs<0 => INFINITE */
int  TwcShmMutex_Unlock(TwcShmMutex *m);

void TwcLocalMutex_Init(TwcLocalMutex *m);
void TwcLocalMutex_Lock(TwcLocalMutex *m);
void TwcLocalMutex_Unlock(TwcLocalMutex *m);

int  TwcShmEvent_Init(TwcShmEvent *m, const char *name);  /* auto-reset, named */
int  TwcShmEvent_InitLocal(TwcShmEvent *m);               /* auto-reset, anon */
void TwcShmEvent_Destroy(TwcShmEvent *m);
int  TwcShmEvent_Wait(TwcShmEvent *m, int maxMs);         /* maxMs<0 => INFINITE */
int  TwcShmEvent_Wake(TwcShmEvent *m);

unsigned char *TwcShmMemory_Init(TwcShmMemory *m, const char *name, int nBytes);

/* ---------------------------------------------------------------------------
 * Timing / thread-priority helpers
 * ------------------------------------------------------------------------ */

LARGE_INTEGER TwcShm_GetTicks(void);                  /* QueryPerformanceCounter */
long long     TwcShm_TicksToUs(long long ticks);
long long     TwcShm_TicksToMs(long long ticks);

int  TwcShmThread_GetPri(void);
void TwcShmThread_SetPri(int lvl);
void TwcShmThread_SetPriByTid(int lvl, int tid);

/* ---------------------------------------------------------------------------
 * Named-pipe server / client  ("\\.\pipe\<name>", message mode)
 * ------------------------------------------------------------------------ */


/* TwcShmPipeServerRemote -- TwcShmIpc.h:246, size 44. One connected client.
 * NOTE: oRead at +20 doubles as the APC anchor: TwcShmPipeServerRemote_RxCompletion
 * recovers `self` as (lpOverLap - 1) = &oRead - offsetof(...,oRead). */

/* TwcShmPipeServer -- TwcShmIpc.h:188, size 108. */

/* TwcShmPipeClient -- TwcShmIpc.h:276, size 64.
 * oRead at +44 is the APC anchor for TwcShmPipeClient_RxCompletion (recovered
 * there as container_of(lpOverLap, TwcShmPipeClient, oRead)). */

void TwcShmPipeServer_Init(TwcShmPipeServer *self,
                           const char *name,
                           unsigned char *client_data,
                           int  (*RemoteConnect)(unsigned char *, TwcShmPipeServer *, TwcShmPipeServerRemote *),
                           void (*RemoteDisconnect)(unsigned char *, TwcShmPipeServer *, TwcShmPipeServerRemote *),
                           void (*RemoteRx)(unsigned char *, TwcShmPipeServer *, TwcShmPipeServerRemote *, unsigned char *, int));
int  TwcShmPipeServer_Start(TwcShmPipeServer *self);   /* 0 ok, 1 event fail, 2 thread fail */
int  TwcShmPipeServer_GetRemotePids(TwcShmPipeServer *self, unsigned int **pids_);
DWORD WINAPI TwcShmPipeServer_ServerThread(LPVOID lpParam);

void TwcShmPipeServerRemote_Ref(TwcShmPipeServerRemote *self);
void TwcShmPipeServerRemote_DeRef(TwcShmPipeServerRemote *self);
int  TwcShmPipeServerRemote_TxAsynch(TwcShmPipeServerRemote *self, unsigned char *txData, int txDataLen);
void TwcShmPipeServerRemote_DisconnectAndClose(TwcShmPipeServerRemote *self);
void TwcShmPipeServerRemote_RxStart(TwcShmPipeServerRemote *self);
void CALLBACK TwcShmPipeServerRemote_RxCompletion(DWORD dwErr, DWORD cbBytesRead, LPOVERLAPPED lpOverLap);

void TwcShmPipeClient_Init(TwcShmPipeClient *self,
                           const char *name,
                           unsigned char *client_data,
                           void (*Connect)(unsigned char *, TwcShmPipeClient *),
                           void (*Disconnect)(unsigned char *, TwcShmPipeClient *),
                           void (*Rx)(unsigned char *, TwcShmPipeClient *, unsigned char *, int));
int  TwcShmPipeClient_Start(TwcShmPipeClient *self);   /* 0 ok, 2 thread fail */
int  TwcShmPipeClient_TxAsynch(TwcShmPipeClient *self, unsigned char *txData, int txDataLen);
void TwcShmPipeClient_RxStart(TwcShmPipeClient *self);
void TwcShmPipeClient_DisconnectAndClose(TwcShmPipeClient *self);
DWORD WINAPI TwcShmPipeClient_ClientThread(LPVOID lpParam);
void CALLBACK TwcShmPipeClient_RxCompletion(DWORD dwErr, DWORD cbBytesRead, LPOVERLAPPED lpOverLap);

#ifdef __cplusplus
}
#endif
#endif /* TWC_SHM_IPC_H */
