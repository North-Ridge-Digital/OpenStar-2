/* twcshmipc.h -- original: i2jr\pc\src\i2jr_libtsii\twcshm\twcshmipc.h (PDB source list of
 * libtsii-jr.dll). The same library is linked into I2JPipeline.exe (the other end of every
 * channel); names and layouts agree with G:\I2jPipeline\include\TwcShmIpc.h (DWARF of that
 * build) and with the libtsii-jr PDB UDTs (sizes quoted per struct).
 *
 *   TwcShmQueue    single-producer/single-consumer ring of fixed slots in shared memory
 *   TwcShmMutex    named mutex  "Global\TwcShmMtx<name>"; boosts the holder to priority 15
 *   TwcLocalMutex  CRITICAL_SECTION with the same boost and a >30 ms contention trace
 *   TwcShmEvent    named auto-reset event "Global\TwcShmEvt<name>" (or anonymous)
 *   TwcShmMemory   named page-file mapping "Global\TwcShmMem<name>"
 *   TwcShmPipe*    message-mode named pipe "\\.\pipe\<name>" with ReadFileEx APC receive
 * All named objects use a NULL DACL (TwcShm_GetSecurityAttributes) so any session can open them.
 */
#ifndef TWCSHMIPC_H
#define TWCSHMIPC_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TWC_SHM_QUEUE_INIT_MAGIC 287454020   /* 0x11223344 */

typedef struct TwcShmQueueMcb {     /* 36 bytes, lives in shared memory */
    int beenInited;
    int numElem;
    int elemSize;
    volatile int numBusy;
    volatile int numReady;
    volatile int nxtGet;
    volatile int nxtFree;
    volatile int nxtAlloc;
    volatile int nxtPut;
} TwcShmQueueMcb;

typedef struct TwcShmQueueCcb {     /* 12 bytes, per process */
    TwcShmQueueMcb* mcb;
    unsigned char* slotMem;
    int curSlot;
} TwcShmQueueCcb;

typedef struct TwcShmMutex {        /* 16 bytes */
    HANDLE ghMutex;
    char* name;
    HANDLE hThread;
    int oldPri;
} TwcShmMutex;

typedef struct TwcLocalMutex {      /* 32 bytes */
    CRITICAL_SECTION critSect;
    HANDLE hThread;
    int oldPri;
} TwcLocalMutex;

typedef struct TwcShmEvent {        /* 8 bytes */
    HANDLE handle;
    char* name;
} TwcShmEvent;

typedef struct TwcShmMemory {       /* 12 bytes */
    HANDLE handle;
    char* name;
    unsigned char* mem;
} TwcShmMemory;

typedef struct TwcShmPipeServer_s TwcShmPipeServer_s;
typedef struct TwcShmPipeServerRemote_s TwcShmPipeServerRemote_s;
typedef struct TwcShmPipeClient_s TwcShmPipeClient_s;

struct TwcShmPipeServerRemote_s {   /* 44 bytes; one connected client */
    TwcShmPipeServerRemote_s* next;
    TwcShmPipeServer_s* owner;
    int refCount;
    unsigned char* rxBuf;
    HANDLE hPipe;
    OVERLAPPED oRead;               /* +20: APC anchor, self = (char*)lpOverlapped - 20 */
    DWORD processId;
};

struct TwcShmPipeServer_s {         /* 108 bytes */
    char* name;
    int rxQueueLen;
    int txQueueLen;
    int rxMax;
    int txMax;
    unsigned char* client_data;
    int  (__cdecl *RemoteConnect)(unsigned char*, TwcShmPipeServer_s*, TwcShmPipeServerRemote_s*);
    void (__cdecl *RemoteDisconnect)(unsigned char*, TwcShmPipeServer_s*, TwcShmPipeServerRemote_s*);
    void (__cdecl *RemoteRx)(unsigned char*, TwcShmPipeServer_s*, TwcShmPipeServerRemote_s*, unsigned char*, int);
    TwcLocalMutex lock;
    TwcShmPipeServerRemote_s* nextRemote;
    TwcShmPipeServerRemote_s* remotes;
    HANDLE hConnectEvent;
    OVERLAPPED oConnect;
    HANDLE serverThreadHandle;
    DWORD serverThreadID;
};

struct TwcShmPipeClient_s {         /* 64 bytes */
    char* name;
    int rxMax;
    int txMax;
    unsigned char* client_data;
    void (__cdecl *Connect)(unsigned char*, TwcShmPipeClient_s*);
    void (__cdecl *Disconnect)(unsigned char*, TwcShmPipeClient_s*);
    void (__cdecl *Rx)(unsigned char*, TwcShmPipeClient_s*, unsigned char*, int);
    HANDLE clientThreadHandle;
    DWORD clientThreadID;
    unsigned char* rxBuf;
    HANDLE hPipe;
    OVERLAPPED oRead;               /* +44: APC anchor */
};

void TwcShmQueue_SysInit(TwcShmQueueMcb* mcb, int numElem, int elemSize);
void TwcShmQueue_ClientInit(TwcShmQueueCcb* ccb, TwcShmQueueMcb* mcb, unsigned char* slotMem);
void TwcShmQueue_ProducerRestart(TwcShmQueueCcb* ccb);
void TwcShmQueue_ConsumerRestart(TwcShmQueueCcb* ccb);
unsigned char* TwcShmQueue_Alloc(TwcShmQueueCcb* ccb);
void TwcShmQueue_Put(TwcShmQueueCcb* ccb);
unsigned char* TwcShmQueue_Get(TwcShmQueueCcb* ccb);
void TwcShmQueue_Free(TwcShmQueueCcb* ccb);

SECURITY_ATTRIBUTES* TwcShm_GetSecurityAttributes(void);

int   TwcShmMutex_Init(TwcShmMutex* m, const char* name);
DWORD TwcShmMutex_Lock(TwcShmMutex* m, int maxMs);
int   TwcShmMutex_Unlock(TwcShmMutex* m);

void TwcLocalMutex_Init(TwcLocalMutex* m);
void TwcLocalMutex_Lock(TwcLocalMutex* m);
void TwcLocalMutex_Unlock(TwcLocalMutex* m);

int   TwcShmEvent_Init(TwcShmEvent* m, const char* name);
int   TwcShmEvent_InitLocal(TwcShmEvent* m);
void  TwcShmEvent_Destroy(TwcShmEvent* m);
DWORD TwcShmEvent_Wait(TwcShmEvent* m, int maxMs);
int   TwcShmEvent_Wake(TwcShmEvent* m);

unsigned char* TwcShmMemory_Init(TwcShmMemory* m, const char* name, DWORD nBytes);

__int64 TwcShm_GetTicks(void);
__int64 TwcShm_TicksToUs(__int64 ticks);
__int64 TwcShm_TicksToMs(__int64 ticks);

int  TwcShmThread_GetPri(void);
void TwcShmThread_SetPri(int lvl);
void TwcShmThread_SetPriByTid(int lvl, DWORD tid);

void TwcShmPipeServer_Init(TwcShmPipeServer_s* self, const char* name, unsigned char* client_data,
                           int  (__cdecl *RemoteConnect)(unsigned char*, TwcShmPipeServer_s*, TwcShmPipeServerRemote_s*),
                           void (__cdecl *RemoteDisconnect)(unsigned char*, TwcShmPipeServer_s*, TwcShmPipeServerRemote_s*),
                           void (__cdecl *RemoteRx)(unsigned char*, TwcShmPipeServer_s*, TwcShmPipeServerRemote_s*, unsigned char*, int));
int  TwcShmPipeServer_Start(TwcShmPipeServer_s* self);
int  TwcShmPipeServer_GetRemotePids(TwcShmPipeServer_s* self, unsigned int** pids_);
void TwcShmPipeServerRemote_Ref(TwcShmPipeServerRemote_s* self);
void TwcShmPipeServerRemote_DeRef(TwcShmPipeServerRemote_s* self);
int  TwcShmPipeServerRemote_TxAsynch(TwcShmPipeServerRemote_s* self, unsigned char* txData, DWORD txDataLen);
void TwcShmPipeServerRemote_RxStart(TwcShmPipeServerRemote_s* self);
void TwcShmPipeServerRemote_DisconnectAndClose(TwcShmPipeServerRemote_s* self);

void TwcShmPipeClient_Init(TwcShmPipeClient_s* self, const char* name, unsigned char* client_data,
                           void (__cdecl *Connect)(unsigned char*, TwcShmPipeClient_s*),
                           void (__cdecl *Disconnect)(unsigned char*, TwcShmPipeClient_s*),
                           void (__cdecl *Rx)(unsigned char*, TwcShmPipeClient_s*, unsigned char*, int));
int  TwcShmPipeClient_Start(TwcShmPipeClient_s* self);
int  TwcShmPipeClient_TxAsynch(TwcShmPipeClient_s* self, unsigned char* txData, DWORD txDataLen);
void TwcShmPipeClient_RxStart(TwcShmPipeClient_s* self);
void TwcShmPipeClient_DisconnectAndClose(TwcShmPipeClient_s* self);

#ifdef __cplusplus
}
#endif

#endif /* TWCSHMIPC_H */
