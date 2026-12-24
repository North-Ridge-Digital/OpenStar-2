/* TwcShmIpc.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c   (I2JR_libtsii shared IPC lib)
 *
 * PURPOSE: shared-memory and named-pipe IPC library used across the IntelliStar 2
 * host/card split ("TwcShm IPC").  Provides:
 *   - TwcShmQueue   : SPSC ring queue over shared memory (MCB + CCB pair) used by
 *                     the VizGst frame bridge (TwcVizGstClient.frameQCcb).
 *   - TwcShmMutex / TwcLocalMutex : named cross-process / process-local mutexes
 *                     that boost the acquiring thread to priority 15 while held
 *                     (priority inversion avoidance on the appliance).
 *   - TwcShmEvent / TwcShmMemory : named events and named file mappings
 *                     ("Global\TwcShmEvt/Mtx/Mem<name>", created with a NULL DACL
 *                     so any user session can open them).
 *   - TwcShmPipeServer/Remote/Client : "\\.\pipe\<name>" message-mode pipe channel
 *                     driven by ReadFileEx APC completions on the pipe thread.
 *                     This is the transport behind TWC.PipelineController debug /
 *                     control RPC (cf. TwcShmRpc in TwcShmRpc.h).
 *
 * KEY STRUCTURES: TwcShmQueueMcb/Ccb, TwcShmMutex, TwcLocalMutex, TwcShmEvent,
 * TwcShmMemory, TwcShmPipeServer, TwcShmPipeServerRemote, TwcShmPipeClient
 * (see include/TwcShmIpc.h).
 *
 * GStreamer hook-in: none directly (plain C IPC lib); consumers are TwcVizGst
 * (frame transfer to the Viz card) and I2jRpcSvr / I2jTimeKeeper (TwcShmMutex
 * around the shared TwcVizGst timestamp block).
 *
 * TRACEABILITY: every function keeps its IDA address and DWARF name.  Raw output
 * is decomp_raw/hd/TwcShmIpc.c.  Two completion routines decompiled to raw
 * LPOVERLAPPED negative indexing; those are rewritten to container_of form with
 * the arithmetic annotated (offsets verified against the DWARF struct layouts).
 */

#include "I2jBuildConfig.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "TwcShmIpc.h"

/* ---------------------------------------------------------------------------
 * File-scope state (IDA names preserved where recovered)
 * ------------------------------------------------------------------------ */

/* Shared security descriptor with a NULL DACL, built lazily by get_sec_attr();
 * lets pipe/mutex/mapping objects be opened from any session (incl. services).
 * DWARF statics: SecAttr_45741 (_SECURITY_ATTRIBUTES, 12 B),
 * SecDesc_45742 (SECURITY_DESCRIPTOR), inited_45743 (flag). */
static SECURITY_ATTRIBUTES  SecAttr_45741;
static SECURITY_DESCRIPTOR  SecDesc_45742;
static int                  inited_45743;

/* Cached performance-counter frequency (Tls-less global; DWARF static ticksPerSec). */
static LARGE_INTEGER        ticksPerSec;

/* Lazily init the NULL-DACL security attributes; returns NULL on failure. */
static SECURITY_ATTRIBUTES *get_sec_attr(void)
{
    if (inited_45743 != 0)
        return &SecAttr_45741;
    if (InitializeSecurityDescriptor(&SecDesc_45742, SECURITY_DESCRIPTOR_REVISION) != 0
        && SetSecurityDescriptorDacl(&SecDesc_45742, TRUE, NULL, FALSE) != 0) {
        SecAttr_45741.nLength = sizeof(SECURITY_ATTRIBUTES);
        SecAttr_45741.lpSecurityDescriptor = &SecDesc_45742;
        SecAttr_45741.bInheritHandle = TRUE;
        inited_45743 = 1;
        return &SecAttr_45741;
    }
    return NULL;
}

/* Inlined TwcLocalMutex_Lock idiom (priority boost + wait timing).  The binary
 * inlines this everywhere; kept as a helper here for readability, semantics
 * identical (see TwcLocalMutex_Lock at 0x404190).  [INFERRED: factoring only] */
static void local_mutex_lock_inline(TwcLocalMutex *m, HANDLE *outThread, int *outOldPri)
{
    LARGE_INTEGER t0, t1;
    LONGLONG waited;
    LARGE_INTEGER freq;

    *outThread = GetCurrentThread();
    *outOldPri = GetThreadPriority(*outThread);
    if (SetThreadPriority(*outThread, 15) == 0)
        puts("TwcLocalMutex_Lock: pri boost failed");
    QueryPerformanceCounter(&t0);
    EnterCriticalSection(&m->critSect);
    QueryPerformanceCounter(&t1);
    waited = t1.QuadPart - t0.QuadPart;
    freq = ticksPerSec;
    if (ticksPerSec.QuadPart == 0) {
        QueryPerformanceFrequency(&ticksPerSec);
        freq = ticksPerSec;
    }
    if (1000 * waited / freq.QuadPart > 30)
        printf("\nMutex wait = %d ms\n", (int)(1000 * waited / freq.QuadPart));
    m->hThread = *outThread;
    m->oldPri  = *outOldPri;
}

/* Companion unlock (restores the saved priority after leaving the CS). */
static void local_mutex_unlock_inline(TwcLocalMutex *m, HANDLE hThread, int oldPri)
{
    LeaveCriticalSection(&m->critSect);
    if (SetThreadPriority(hThread, oldPri) == 0)
        puts("TwcLocalMutex_Unlock: pri restore failed");
}

/* Inlined DeRef body (unlist + free when refCount drops to 0), used by both
 * TwcShmPipeServerRemote_DeRef and ..._DisconnectAndClose (the binary has it
 * duplicated inline in both).  [INFERRED: factoring only] */
static void remote_unref_inline(TwcShmPipeServerRemote *self)
{
    TwcShmPipeServer *owner = self->owner;
    HANDLE hThread;
    int oldPri;

    local_mutex_lock_inline(&owner->lock, &hThread, &oldPri);
    if (self->refCount-- == 1) {
        TwcShmPipeServerRemote *remotes = owner->remotes;
        if (remotes != NULL) {
            if (self == remotes) {
                owner->remotes = self->next;
            } else {
                while (remotes->next != NULL) {
                    if (self == remotes->next) {
                        remotes->next = self->next;
                        break;
                    }
                    remotes = remotes->next;
                }
            }
        }
        free(self->rxBuf);
        free(self);
        /* self is gone: restore priority using the values the lock stashed in
         * the mutex struct before we freed it (matches raw code reading
         * owner->lock.hThread/oldPri at this point). */
        hThread = owner->lock.hThread;
        oldPri  = owner->lock.oldPri;
    }
    local_mutex_unlock_inline(&owner->lock, hThread, oldPri);
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeClient_ClientThread
 * ADDRESS  : 0x00403b78 .. 0x00403cf6   (IDA ea 0x403b78)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1099
 * SUMMARY  : Client service thread: reconnect loop over \\.\pipe\<name>;
 *            on connect runs Connect cb and arms one ReadFileEx (APC), then
 *            sleeps in alertable state (SleepEx 5000 ms) pumping completions.
 * ========================================================================= */
DWORD WINAPI __declspec(noreturn) TwcShmPipeClient_ClientThread(LPVOID lpParam)
{
    TwcShmPipeClient *self = (TwcShmPipeClient *)lpParam;
    char *pipeName = (char *)malloc(strlen(self->name) + 14);
    DWORD dwMode[11];

    strcpy(pipeName, "\\\\.\\pipe\\");
    strcpy(pipeName + 9, self->name);
    for (;;) {
        if (self->hPipe != INVALID_HANDLE_VALUE)
            goto pump;                       /* already connected: just pump */
        self->hPipe = CreateFileA(pipeName, GENERIC_READ | GENERIC_WRITE, 0,
                                  NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
        if (self->hPipe == INVALID_HANDLE_VALUE) {
            Sleep(1000);                     /* server not up yet: retry in 1 s */
        } else {
            dwMode[0] = PIPE_READMODE_MESSAGE;
            if (SetNamedPipeHandleState(self->hPipe, dwMode, NULL, NULL) == 0)
                puts("TwcShmPipeClient: SetNamedPipeHandleState error");
            self->Connect(self->client_data, self);
            if (ReadFileEx(self->hPipe, self->rxBuf, self->rxMax,
                           &self->oRead, TwcShmPipeClient_RxCompletion) == 0
                && self->hPipe != INVALID_HANDLE_VALUE) {
                CloseHandle(self->hPipe);
                puts("TwcShmPipeClient: Client Disconnect");
                self->hPipe = INVALID_HANDLE_VALUE;
                self->Disconnect(self->client_data, self);
            }
pump:
            SleepEx(5000, TRUE);             /* alertable wait: runs APCs */
        }
    }
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeClient_RxCompletion
 * ADDRESS  : 0x00403cf8 .. 0x00403da1   (IDA ea 0x403cf8)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1211
 * SUMMARY  : APC for one client message; invokes Rx cb then re-arms ReadFileEx.
 * NOTE     : raw decomp shows this as lpOverLap[-1].xxx negative OVERLAPPED
 *            indexing.  lpOverLap == &self->oRead (TwcShmPipeClient.oRead +44),
 *            so lpOverLap[-1].hEvent     == self->hPipe      (+40)
 *               lpOverLap[-1].Internal   == self->Rx         (+24)
 *               lpOverLap[-1].OffsetHigh == self->rxBuf      (+36)
 *               lpOverLap[-2].Offset     == self->client_data(+12)
 *               lpOverLap[-2].Internal   == self->rxMax      (+4)
 *               lpOverLap[-2].hEvent     == self->Disconnect (+20)
 *            i.e. container_of(lpOverLap, TwcShmPipeClient, oRead) -- rewritten
 *            below in that form (arithmetic only, no semantic change).
 * ========================================================================= */
void CALLBACK TwcShmPipeClient_RxCompletion(DWORD dwErr, DWORD cbBytesRead, LPOVERLAPPED lpOverLap)
{
    TwcShmPipeClient *self =
        (TwcShmPipeClient *)((char *)lpOverLap - offsetof(TwcShmPipeClient, oRead));

    if (dwErr == 0) {
        if (cbBytesRead != 0)
            self->Rx(self->client_data, self, self->rxBuf, (int)cbBytesRead);
        if (ReadFileEx(self->hPipe, self->rxBuf, self->rxMax,
                       &self->oRead, TwcShmPipeClient_RxCompletion) != 0)
            return;
    }
    if (self->hPipe != INVALID_HANDLE_VALUE) {
        CloseHandle(self->hPipe);
        puts("TwcShmPipeClient: Client Disconnect");
        self->hPipe = INVALID_HANDLE_VALUE;
        self->Disconnect(self->client_data, self);
    }
}

/* ===========================================================================
 * FUNCTION : TwcShmQueue_SysInit
 * ADDRESS  : 0x00403da4 .. 0x00403dd2   (IDA ea 0x403da4)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:37
 * SUMMARY  : One-time init of the shared queue control block (guarded by the
 *            0x11221144 beenInited magic so a re-init keeps ring contents).
 * ========================================================================= */
void TwcShmQueue_SysInit(TwcShmQueueMcb *mcb, int numElem, int elemSize)
{
    if (mcb->beenInited != TWC_SHM_QUEUE_INIT_MAGIC) {
        memset(mcb, 0, sizeof(TwcShmQueueMcb));
        mcb->numElem  = numElem;
        mcb->elemSize = elemSize;
        mcb->beenInited = TWC_SHM_QUEUE_INIT_MAGIC;
    }
}

/* ===========================================================================
 * FUNCTION : TwcShmQueue_ClientInit
 * ADDRESS  : 0x00403dd4 .. 0x00403ded   (IDA ea 0x403dd4)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:59
 * SUMMARY  : Bind a client (process-local) view to the shared MCQ + slot arena.
 * ========================================================================= */
void TwcShmQueue_ClientInit(TwcShmQueueCcb *ccb, TwcShmQueueMcb *mcb, void *slotMem)
{
    ccb->mcb     = mcb;
    ccb->slotMem = (unsigned char *)slotMem;
    ccb->curSlot = -1;
}

/* ===========================================================================
 * FUNCTION : TwcShmQueue_ProducerRestart
 * ADDRESS  : 0x00403df0 .. 0x00403e31   (IDA ea 0x403df0)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:69
 * SUMMARY  : Producer resync: roll nxtAlloc back to nxtPut, abandoning any
 *            allocated-but-uncommitted slots (after a crash/flush).
 * ========================================================================= */
void TwcShmQueue_ProducerRestart(TwcShmQueueCcb *ccb)
{
    TwcShmQueueMcb *mcb = ccb->mcb;

    if (mcb->numBusy > 0 && mcb->nxtAlloc != mcb->nxtPut) {
        int numElem = mcb->numElem;
        int nAbandon = (numElem + mcb->nxtAlloc - mcb->nxtPut) % numElem;
        mcb->numBusy -= nAbandon;
        mcb->nxtAlloc = (numElem + mcb->nxtAlloc - nAbandon) % numElem;
    }
}

/* ===========================================================================
 * FUNCTION : TwcShmQueue_ConsumerRestart
 * ADDRESS  : 0x00403e34 .. 0x00403e75   (IDA ea 0x403e34)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:88
 * SUMMARY  : Consumer resync: roll nxtGet back to nxtFree, re-consuming any
 *            Get-but-un-Freed slots (keeps the slot accounting consistent).
 * ========================================================================= */
void TwcShmQueue_ConsumerRestart(TwcShmQueueCcb *ccb)
{
    TwcShmQueueMcb *mcb = ccb->mcb;

    if (mcb->numBusy > 0 && mcb->nxtGet != mcb->nxtFree) {
        int numElem = mcb->numElem;
        int nRewind = (numElem + mcb->nxtGet - mcb->nxtFree) % numElem;
        mcb->numBusy -= nRewind;
        mcb->nxtGet = (numElem + mcb->nxtGet - nRewind) % numElem;
    }
}

/* ===========================================================================
 * FUNCTION : TwcShmQueue_Alloc
 * ADDRESS  : 0x00403e78 .. 0x00403eb8   (IDA ea 0x403e78)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:107
 * SUMMARY  : Producer: claim the next free slot (NULL when ring is full).
 * ========================================================================= */
void *TwcShmQueue_Alloc(TwcShmQueueCcb *ccb)
{
    TwcShmQueueMcb *mcb = ccb->mcb;
    int numElem = mcb->numElem;
    int nxtAlloc;

    if (mcb->numBusy == numElem)
        return NULL;
    nxtAlloc = mcb->nxtAlloc;
    ccb->curSlot = nxtAlloc;
    mcb->nxtAlloc = (nxtAlloc == numElem - 1) ? 0 : nxtAlloc + 1;
    ++mcb->numBusy;
    return &ccb->slotMem[mcb->elemSize * nxtAlloc];
}

/* ===========================================================================
 * FUNCTION : TwcShmQueue_Put
 * ADDRESS  : 0x00403eb8 .. 0x00403ef4   (IDA ea 0x403eb8)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:123
 * SUMMARY  : Producer: commit the held slot (only if still at nxtPut).
 * ========================================================================= */
void TwcShmQueue_Put(TwcShmQueueCcb *ccb)
{
    TwcShmQueueMcb *mcb = ccb->mcb;

    if (ccb->curSlot == mcb->nxtPut) {
        mcb->nxtPut = (mcb->nxtPut == mcb->numElem - 1) ? 0 : mcb->nxtPut + 1;
        ++mcb->numReady;
        ccb->curSlot = -1;
    }
}

/* ===========================================================================
 * FUNCTION : TwcShmQueue_Get
 * ADDRESS  : 0x00403ef4 .. 0x00403f35   (IDA ea 0x403ef4)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:141
 * SUMMARY  : Consumer: claim the next ready slot (NULL when ring is empty).
 * ========================================================================= */
void *TwcShmQueue_Get(TwcShmQueueCcb *ccb)
{
    TwcShmQueueMcb *mcb = ccb->mcb;
    int nxtGet;

    if (mcb->numReady == 0)
        return NULL;
    nxtGet = mcb->nxtGet;
    ccb->curSlot = nxtGet;
    mcb->nxtGet = (nxtGet == mcb->numElem - 1) ? 0 : nxtGet + 1;
    --mcb->numReady;
    return &ccb->slotMem[mcb->elemSize * nxtGet];
}

/* ===========================================================================
 * FUNCTION : TwcShmQueue_Free
 * ADDRESS  : 0x00403f38 .. 0x00403f74   (IDA ea 0x403f38)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:165
 * SUMMARY  : Consumer: release the held slot (only if still at nxtFree).
 * ========================================================================= */
void TwcShmQueue_Free(TwcShmQueueCcb *ccb)
{
    TwcShmQueueMcb *mcb = ccb->mcb;

    if (ccb->curSlot == mcb->nxtFree) {
        mcb->nxtFree = (mcb->nxtFree == mcb->numElem - 1) ? 0 : mcb->nxtFree + 1;
        --mcb->numBusy;
        ccb->curSlot = -1;
    }
}

/* ===========================================================================
 * FUNCTION : TwcShmMutex_Init
 * ADDRESS  : 0x00403f74 .. 0x0040408f   (IDA ea 0x403f74)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:211
 * SUMMARY  : Create named cross-process mutex "Global\TwcShmMtx<name>" with the
 *            shared NULL-DACL security descriptor.  0 ok, 1 on CreateMutex fail.
 * ========================================================================= */
int TwcShmMutex_Init(TwcShmMutex *m, const char *name)
{
    CHAR  fullName[268];
    HANDLE ghMutex;

    m->name = _strdup(name);
    sprintf(fullName, "Global\\TwcShmMtx%s", name);
    ghMutex = CreateMutexA(get_sec_attr(), FALSE, fullName);
    m->ghMutex = ghMutex;
    if (ghMutex == NULL) {
        printf("CreateMutex error: %d\n", (int)GetLastError());
        return 1;
    }
    return 0;
}

/* ===========================================================================
 * FUNCTION : TwcShmMutex_Lock
 * ADDRESS  : 0x00404090 .. 0x00404136   (IDA ea 0x404090)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:239
 * SUMMARY  : Boost thread priority to 15, wait for the mutex (maxMs<0 => wait
 *            forever), record owner thread/priority for Unlock.  Returns the
 *            WaitForSingleObject result (0 == WAIT_OBJECT_0).
 * ========================================================================= */
int TwcShmMutex_Lock(TwcShmMutex *m, int maxMs)
{
    HANDLE hThread = GetCurrentThread();
    int    nPriority = GetThreadPriority(hThread);
    DWORD  dwMaxMs = (maxMs >= 0) ? (DWORD)maxMs : INFINITE;
    DWORD  rc;

    if (SetThreadPriority(hThread, 15) == 0)
        puts("TwcShmMutex_Lock: pri boost failed");
    rc = WaitForSingleObject(m->ghMutex, dwMaxMs);
    if (rc == WAIT_OBJECT_0) {
        m->hThread = hThread;
        m->oldPri  = nPriority;
        return (int)rc;
    }
    /* timeout/abandon: drop the boost again */
    if (SetThreadPriority(hThread, nPriority) != 0)
        return (int)rc;
    puts("TwcShmMutex_Lock: pri restore failed");
    return (int)rc;
}

/* ===========================================================================
 * FUNCTION : TwcShmMutex_Unlock
 * ADDRESS  : 0x00404138 .. 0x00404179   (IDA ea 0x404138)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:280
 * SUMMARY  : Release the mutex and restore the owner thread's saved priority.
 * ========================================================================= */
int TwcShmMutex_Unlock(TwcShmMutex *m)
{
    HANDLE hThread = m->hThread;
    int    nPriority = m->oldPri;

    ReleaseMutex(m->ghMutex);
    if (SetThreadPriority(hThread, nPriority) == 0)
        puts("TwcShmMutex_Unlock: pri restore failed");
    return 0;
}

/* ===========================================================================
 * FUNCTION : TwcLocalMutex_Init
 * ADDRESS  : 0x0040417c .. 0x00404190   (IDA ea 0x40417c)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:304
 * SUMMARY  : Init the process-local CRITICAL_SECTION mutex.
 * ========================================================================= */
void TwcLocalMutex_Init(TwcLocalMutex *m)
{
    InitializeCriticalSection(&m->critSect);
}

/* ===========================================================================
 * FUNCTION : TwcLocalMutex_Lock
 * ADDRESS  : 0x00404190 .. 0x0040429f   (IDA ea 0x404190)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:312
 * SUMMARY  : Priority-boosted EnterCriticalSection; prints when the wait
 *            exceeded 30 ms (contention diagnostic).
 * ========================================================================= */
void TwcLocalMutex_Lock(TwcLocalMutex *m)
{
    HANDLE hThread;
    int    oldPri;

    local_mutex_lock_inline(m, &hThread, &oldPri);
}

/* ===========================================================================
 * FUNCTION : TwcLocalMutex_Unlock
 * ADDRESS  : 0x004042a0 .. 0x004042e6   (IDA ea 0x4042a0)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:345
 * SUMMARY  : LeaveCriticalSection + restore the Lock-time priority.
 * ========================================================================= */
void TwcLocalMutex_Unlock(TwcLocalMutex *m)
{
    HANDLE hThread = m->hThread;
    int    nPriority = m->oldPri;

    LeaveCriticalSection(&m->critSect);
    if (SetThreadPriority(hThread, nPriority) == 0)
        puts("TwcLocalMutex_Unlock: pri restore failed");
}

/* ===========================================================================
 * FUNCTION : TwcShmEvent_Init
 * ADDRESS  : 0x004042e8 .. 0x0040440b   (IDA ea 0x4042e8)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:368
 * SUMMARY  : Create named auto-reset event "Global\TwcShmEvt<name>". 0 ok, 1 fail.
 * ========================================================================= */
int TwcShmEvent_Init(TwcShmEvent *m, const char *name)
{
    CHAR   fullName[268];
    HANDLE handle;

    m->name = _strdup(name);
    sprintf(fullName, "Global\\TwcShmEvt%s", name);
    handle = CreateEventA(get_sec_attr(), FALSE, FALSE, fullName);
    m->handle = handle;
    if (handle == NULL) {
        printf("CreateEvent failed (%d)\n", (int)GetLastError());
        return 1;
    }
    return 0;
}

/* ===========================================================================
 * FUNCTION : TwcShmEvent_InitLocal
 * ADDRESS  : 0x0040440c .. 0x00404466   (IDA ea 0x40440c)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:395
 * SUMMARY  : Create an anonymous auto-reset event (process-local use). 0 ok, 1 fail.
 * ========================================================================= */
int TwcShmEvent_InitLocal(TwcShmEvent *m)
{
    HANDLE handle = CreateEventA(NULL, FALSE, FALSE, NULL);

    m->handle = handle;
    if (handle == NULL) {
        printf("CreateEvent failed (%d)\n", (int)GetLastError());
        return 1;
    }
    return 0;
}

/* ===========================================================================
 * FUNCTION : TwcShmEvent_Destroy
 * ADDRESS  : 0x00404468 .. 0x00404497   (IDA ea 0x404468)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:416
 * SUMMARY  : Close the event handle.
 * ========================================================================= */
void TwcShmEvent_Destroy(TwcShmEvent *m)
{
    if (CloseHandle(m->handle) == 0)
        printf("DestroyEvent failed (%d)\n", (int)GetLastError());
}

/* ===========================================================================
 * FUNCTION : TwcShmEvent_Wait
 * ADDRESS  : 0x00404498 .. 0x004044c2   (IDA ea 0x404498)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:434
 * SUMMARY  : WaitForSingleObject wrapper (maxMs<0 => INFINITE).
 * ========================================================================= */
int TwcShmEvent_Wait(TwcShmEvent *m, int maxMs)
{
    DWORD dwMilliseconds = (maxMs >= 0) ? (DWORD)maxMs : INFINITE;

    return (int)WaitForSingleObject(m->handle, dwMilliseconds);
}

/* ===========================================================================
 * FUNCTION : TwcShmEvent_Wake
 * ADDRESS  : 0x004044c4 .. 0x004044dc   (IDA ea 0x4044c4)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:450
 * SUMMARY  : SetEvent (pulse the auto-reset event).
 * ========================================================================= */
int TwcShmEvent_Wake(TwcShmEvent *m)
{
    SetEvent(m->handle);
    return 0;
}

/* ===========================================================================
 * FUNCTION : TwcShmMemory_Init
 * ADDRESS  : 0x004044dc .. 0x0040468c   (IDA ea 0x4044dc)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:464
 * SUMMARY  : Create+map named shared memory "Global\TwcShmMem<name>" (page-file
 *            backed, nBytes).  Fatal (MessageBox + exit(1)) if the mapping
 *            cannot be created -- needs SeCreateGlobalPrivilege (admin/service).
 *            Returns the mapped view, or NULL if MapViewOfFile failed.
 * ========================================================================= */
unsigned char *TwcShmMemory_Init(TwcShmMemory *m, const char *name, int nBytes)
{
    CHAR   fullName[268];
    HANDLE handle;
    unsigned char *mem;

    m->name = _strdup(name);
    sprintf(fullName, "Global\\TwcShmMem%s", name);
    handle = CreateFileMappingA(INVALID_HANDLE_VALUE, get_sec_attr(),
                                PAGE_READWRITE, 0, nBytes, fullName);
    m->handle = handle;
    if (handle == NULL) {
        printf("Could not create file mapping object (%d).\n", (int)GetLastError());
#ifndef I2J_SHM_NO_MSGBOX
        MessageBoxA(NULL, "Can't create shared Memory\n  Might need to run as administrator",
                    "Twc Shared Memory IPC", MB_OK);
#else
        /* Test-only build option (not the original's behaviour, off by
         * default): log instead of the modal box, for unattended runs. */
        printf("Can't create shared Memory\n  Might need to run as administrator\n");
#endif
        exit(1);
    }
    mem = (unsigned char *)MapViewOfFile(handle, FILE_MAP_ALL_ACCESS, 0, 0, nBytes);
    m->mem = mem;
    if (mem == NULL) {
        printf("Could not map view of file (%d).\n", (int)GetLastError());
        CloseHandle(m->handle);
    }
    return mem;
}

/* ===========================================================================
 * FUNCTION : TwcShm_GetTicks
 * ADDRESS  : 0x0040468c .. 0x004046a8   (IDA ea 0x40468c)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:520
 * SUMMARY  : Raw performance-counter snapshot.
 * ========================================================================= */
LARGE_INTEGER TwcShm_GetTicks(void)
{
    LARGE_INTEGER ticks;

    QueryPerformanceCounter(&ticks);
    return ticks;
}

/* ===========================================================================
 * FUNCTION : TwcShm_TicksToUs
 * ADDRESS  : 0x004046a8 .. 0x0040470b   (IDA ea 0x4046a8)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:532
 * SUMMARY  : Convert performance ticks to microseconds (freq cached in
 *            ticksPerSec, lazily initialized).
 * ========================================================================= */
long long TwcShm_TicksToUs(long long ticks)
{
    LARGE_INTEGER freq = ticksPerSec;

    if (ticksPerSec.QuadPart == 0) {
        QueryPerformanceFrequency(&ticksPerSec);
        freq = ticksPerSec;
    }
    return 1000000 * ticks / freq.QuadPart;
}

/* ===========================================================================
 * FUNCTION : TwcShm_TicksToMs
 * ADDRESS  : 0x0040470c .. 0x0040476f   (IDA ea 0x40470c)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:543
 * SUMMARY  : Convert performance ticks to milliseconds.
 * ========================================================================= */
long long TwcShm_TicksToMs(long long ticks)
{
    LARGE_INTEGER freq = ticksPerSec;

    if (ticksPerSec.QuadPart == 0) {
        QueryPerformanceFrequency(&ticksPerSec);
        freq = ticksPerSec;
    }
    return 1000 * ticks / freq.QuadPart;
}

/* ===========================================================================
 * FUNCTION : TwcShmThread_GetPri
 * ADDRESS  : 0x00404770 .. 0x00404785   (IDA ea 0x404770)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:558
 * SUMMARY  : GetThreadPriority(GetCurrentThread()).
 * ========================================================================= */
int TwcShmThread_GetPri(void)
{
    return GetThreadPriority(GetCurrentThread());
}

/* ===========================================================================
 * FUNCTION : TwcShmThread_SetPri
 * ADDRESS  : 0x00404788 .. 0x004047c1   (IDA ea 0x404788)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:569
 * SUMMARY  : Set current thread priority (error message on failure).
 * ========================================================================= */
void TwcShmThread_SetPri(int lvl)
{
    if (SetThreadPriority(GetCurrentThread(), lvl) == 0)
        puts("TwcShmThread_SetPri: pri boost failed");
}

/* ===========================================================================
 * FUNCTION : TwcShmThread_SetPriByTid
 * ADDRESS  : 0x004047c4 .. 0x00404823   (IDA ea 0x4047c4)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:580
 * SUMMARY  : Set priority of an arbitrary thread by id (THREAD_SET_INFORMATION).
 * ========================================================================= */
void TwcShmThread_SetPriByTid(int lvl, int tid)
{
    HANDLE hThread = OpenThread(THREAD_SET_INFORMATION, FALSE, (DWORD)tid);

    if (SetThreadPriority(hThread, lvl) == 0)
        printf("TwcShmThread_SetPriByTid: pri boost failed, err=%d\n", (int)GetLastError());
    CloseHandle(hThread);
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeServer_Init
 * ADDRESS  : 0x00404824 .. 0x00404884   (IDA ea 0x404824)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:617
 * SUMMARY  : Init a pipe server: stash callbacks, default queue sizes 2048 and
 *            max message sizes 1024.
 * ========================================================================= */
void TwcShmPipeServer_Init(TwcShmPipeServer *self,
                           const char *name,
                           unsigned char *client_data,
                           int  (*RemoteConnect)(unsigned char *, TwcShmPipeServer *, TwcShmPipeServerRemote *),
                           void (*RemoteDisconnect)(unsigned char *, TwcShmPipeServer *, TwcShmPipeServerRemote *),
                           void (*RemoteRx)(unsigned char *, TwcShmPipeServer *, TwcShmPipeServerRemote *, unsigned char *, int))
{
    memset(self, 0, sizeof(TwcShmPipeServer));
    self->name = _strdup(name);
    self->client_data = client_data;
    self->RemoteConnect = RemoteConnect;
    self->RemoteDisconnect = RemoteDisconnect;
    self->RemoteRx = RemoteRx;
    self->rxQueueLen = 2048;
    self->txQueueLen = 2048;
    self->rxMax = 1024;
    self->txMax = 1024;
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeServer_Start
 * ADDRESS  : 0x00404884 .. 0x00404943   (IDA ea 0x404884)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:646
 * SUMMARY  : Create the manual-reset connect event and spawn the server accept
 *            thread.  0 ok, 1 CreateEvent fail, 2 CreateThread fail.
 * ========================================================================= */
int TwcShmPipeServer_Start(TwcShmPipeServer *self)
{
    HANDLE hEvent;
    HANDLE hThread;

    InitializeCriticalSection(&self->lock.critSect);
    hEvent = CreateEventA(NULL, TRUE, TRUE, NULL);   /* manual-reset, initially set */
    self->hConnectEvent = hEvent;
    if (hEvent == NULL) {
        printf("TwcShmPipeServer: CreateEvent failed with %d.\n", (int)GetLastError());
        return 1;
    }
    self->oConnect.hEvent = hEvent;
    hThread = CreateThread(NULL, 0, TwcShmPipeServer_ServerThread, self,
                           0, &self->serverThreadID);
    self->serverThreadHandle = hThread;
    if (hThread == NULL) {
        puts("TwcShmPipeServer: Can't create service thread");
        return 2;
    }
    return 0;
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeServer_GetRemotePids
 * ADDRESS  : 0x00404944 .. 0x00404aec   (IDA ea 0x404944)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:690
 * SUMMARY  : Snapshot the connected remote process ids under the lock.  Returns
 *            the count; *pids_ gets a malloc()ed array (may be NULL when 0).
 * ========================================================================= */
int TwcShmPipeServer_GetRemotePids(TwcShmPipeServer *self, unsigned int **pids_)
{
    TwcShmPipeServerRemote *remotes;
    unsigned int *pids = NULL;
    int n = 0;
    HANDLE hThread;
    int oldPri;

    local_mutex_lock_inline(&self->lock, &hThread, &oldPri);
    remotes = self->remotes;
    if (remotes != NULL) {
        TwcShmPipeServerRemote *r = remotes;
        unsigned int *p;
        do {
            ++n;
            r = r->next;
        } while (r != NULL);
        p = (unsigned int *)malloc(4 * n);
        pids = p;
        if (p != NULL) {
            do {
                *p++ = remotes->processId;
                remotes = remotes->next;
            } while (remotes != NULL);
        }
    }
    local_mutex_unlock_inline(&self->lock, hThread, oldPri);
    *pids_ = pids;
    return n;
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeServerRemote_Ref
 * ADDRESS  : 0x00404aec .. 0x00404af4   (IDA ea 0x404aec)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:888
 * SUMMARY  : Bump the remote's refcount.
 * ========================================================================= */
void TwcShmPipeServerRemote_Ref(TwcShmPipeServerRemote *self)
{
    ++self->refCount;
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeServerRemote_DeRef
 * ADDRESS  : 0x00404af4 .. 0x00404cb8   (IDA ea 0x404af4)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:896
 * SUMMARY  : Drop a reference; on the last one, unlist from owner->remotes and
 *            free rxBuf + the remote struct (under the server lock).
 * ========================================================================= */
void TwcShmPipeServerRemote_DeRef(TwcShmPipeServerRemote *self)
{
    remote_unref_inline(self);
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeServerRemote_TxAsynch
 * ADDRESS  : 0x00404cb8 .. 0x00404d0d   (IDA ea 0x404cb8)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:930
 * SUMMARY  : Blocking WriteFile on the pipe ("Asynch" by name only -- the write
 *            passes no OVERLAPPED).  0 ok, 1 on failure.
 * ========================================================================= */
int TwcShmPipeServerRemote_TxAsynch(TwcShmPipeServerRemote *self, unsigned char *txData, int txDataLen)
{
    DWORD cbWritten;

    if (WriteFile(self->hPipe, txData, txDataLen, &cbWritten, NULL) != 0)
        return 0;
    puts("TwcShmPipeServer: Write file failed");
    return 1;
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeServerRemote_DisconnectAndClose
 * ADDRESS  : 0x00404d10 .. 0x00404f58   (IDA ea 0x404d10)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:999
 * SUMMARY  : Tear down a remote: DisconnectNamedPipe + CloseHandle, notify the
 *            owner via RemoteDisconnect, then drop the list reference.  Note
 *            the body is the DeRef unlist/free idiom inlined again (kept as a
 *            helper call here).
 * ========================================================================= */
void TwcShmPipeServerRemote_DisconnectAndClose(TwcShmPipeServerRemote *self)
{
    TwcShmPipeServer *owner = self->owner;

    if (self->hPipe == NULL)
        return;
    if (DisconnectNamedPipe(self->hPipe) == 0)
        printf("TwcShmPipeServer: DisconnectNamedPipe failed with %d.\n", (int)GetLastError());
    CloseHandle(self->hPipe);
    puts("Client Disconnect");
    self->hPipe = NULL;
    owner->RemoteDisconnect(owner->client_data, owner, self);
    remote_unref_inline(self);   /* drop the list reference (frees at 0) */
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeServerRemote_RxStart
 * ADDRESS  : 0x00404f58 .. 0x00404fa5   (IDA ea 0x404f58)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:954
 * SUMMARY  : Arm the first (or next) ReadFileEx on the remote; failure tears the
 *            remote down.
 * ========================================================================= */
void TwcShmPipeServerRemote_RxStart(TwcShmPipeServerRemote *self)
{
    if (ReadFileEx(self->hPipe, self->rxBuf, self->owner->rxMax,
                   &self->oRead, TwcShmPipeServerRemote_RxCompletion) == 0)
        TwcShmPipeServerRemote_DisconnectAndClose(self);
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeServerRemote_RxCompletion
 * ADDRESS  : 0x00404fa8 .. 0x0040502d   (IDA ea 0x404fa8)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:973
 * SUMMARY  : APC for one server-side message: owner->RemoteRx(...) then re-arm.
 * NOTE     : raw form is again negative OVERLAPPED indexing.  With
 *            TwcShmPipeServerRemote.oRead at +20, lpOverLap - 1 == self and
 *              lpOverLap[-1].InternalHigh == self->owner   (+4)
 *              lpOverLap[-1].OffsetHigh   == self->rxBuf   (+12)
 *              lpOverLap[-1].hEvent       == self->hPipe   (+16)
 *              owner->RemoteRx            at owner+32,
 *              owner->client_data         at owner+20,
 *              owner->rxMax               at owner+12 (read as *(owner+12)).
 *            Rewritten via container_of; offsets verified against
 *            TwcShmPipeServerRemote_s / TwcShmPipeServer_s in the header.
 * ========================================================================= */
void CALLBACK TwcShmPipeServerRemote_RxCompletion(DWORD dwErr, DWORD cbBytesRead, LPOVERLAPPED lpOverLap)
{
    TwcShmPipeServerRemote *self =
        (TwcShmPipeServerRemote *)((char *)lpOverLap - offsetof(TwcShmPipeServerRemote, oRead));
    TwcShmPipeServer *owner;

    if (dwErr == 0) {
        if (cbBytesRead != 0) {
            owner = self->owner;
            owner->RemoteRx(owner->client_data, owner, self, self->rxBuf, (int)cbBytesRead);
        }
        owner = self->owner;
        if (ReadFileEx(self->hPipe, self->rxBuf, owner->rxMax,
                       &self->oRead, TwcShmPipeServerRemote_RxCompletion) != 0)
            return;
    }
    TwcShmPipeServerRemote_DisconnectAndClose(self);
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeServer_ServerThread
 * ADDRESS  : 0x00405030 .. 0x004054d4   (IDA ea 0x405030)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:727
 * SUMMARY  : Accept loop: CreateNamedPipeA (message mode, 255 instances,
 *            5000 ms default timeout), overlapped ConnectNamedPipe.  Handles
 *            ERROR_PIPE_CONNECTED (535: connect already done => SetEvent) and
 *            ERROR_IO_PENDING (997).  On connect: link the remote into
 *            remotes (refCount 1), call RemoteConnect (nonzero => reject and
 *            DeRef), then arm ReadFileEx on it.  Waits on hConnectEvent with
 *            alertable WaitForSingleObjectEx so the APCs run on this thread.
 * ========================================================================= */
DWORD WINAPI TwcShmPipeServer_ServerThread(LPVOID lpParam)
{
    TwcShmPipeServer *self = (TwcShmPipeServer *)lpParam;
    TwcShmPipeServerRemote *remote = NULL;
    char *pipeName = (char *)malloc(strlen(self->name) + 14);
    DWORD rc;

    strcpy(pipeName, "\\\\.\\pipe\\");
    strcpy(pipeName + 9, self->name);
    for (;;) {
        if (remote != NULL) {
            /* wait (alertably) for the overlapped connect to complete */
            rc = WaitForSingleObjectEx(self->hConnectEvent, INFINITE, TRUE);
            if (rc == WAIT_IO_COMPLETION)
                continue;                       /* APC ran; re-wait */
            if (rc != WAIT_OBJECT_0) {
                printf("TwcShmPipeServer: WaitForSingleObjectEx (%d)\n", (int)GetLastError());
                return 0;
            }
            {
                DWORD cbRet[2];
                if (GetOverlappedResult(remote->hPipe, &self->oConnect, cbRet, FALSE) == 0) {
                    printf("TwcShmPipeServer: Overlapped ConnectNamedPipe (%d)\n", (int)GetLastError());
                    continue;
                }
            }
            /* connected: link remote into the list (refCount 1) */
            {
                HANDLE hThread;
                int oldPri;
                local_mutex_lock_inline(&self->lock, &hThread, &oldPri);
                ++remote->refCount;
                remote->next = self->remotes;
                self->remotes = remote;
                local_mutex_unlock_inline(&self->lock, hThread, oldPri);
            }
#ifdef I2J_HAVE_VISTA_API
            /* jr only (0x405030 .. 0x4054e8): record the client's PID; the field
             * exists in both builds, the HD build leaves it 0 (Vista+ API) */
            GetNamedPipeClientProcessId(remote->hPipe, &remote->processId);
#endif
            if (self->RemoteConnect(self->client_data, self, remote) != 0) {
                TwcShmPipeServerRemote_DeRef(remote);       /* rejected */
            } else if (ReadFileEx(remote->hPipe, remote->rxBuf, remote->owner->rxMax,
                                  &remote->oRead, TwcShmPipeServerRemote_RxCompletion) == 0) {
                TwcShmPipeServerRemote_DisconnectAndClose(remote);
            }
            self->nextRemote = NULL;
        }
        /* (re)create one pipe instance for the next client */
        remote = (TwcShmPipeServerRemote *)malloc(0x2C /* sizeof(TwcShmPipeServerRemote) */);
        self->nextRemote = remote;
        memset(remote, 0, sizeof(TwcShmPipeServerRemote));
        remote->rxBuf = (unsigned char *)malloc(self->rxMax);
        remote->owner = self;
        remote->hPipe = CreateNamedPipeA(
                pipeName,
                PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,  /* 0x40000003 */
                PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT, /* 6 */
                255,                            /* max instances */
                self->txQueueLen, self->rxQueueLen,
                5000,                           /* default timeout ms */
                get_sec_attr());
        if (remote->hPipe == INVALID_HANDLE_VALUE) {
            printf("TwcShmPipeServer: CreateNamedPipe failed with %d.\n", (int)GetLastError());
            return 1;
        }
        if (ConnectNamedPipe(remote->hPipe, &self->oConnect) != 0) {
            /* synchronous success is unexpected for an overlapped open */
            printf("TwcShmPipeServer: ConnectNamedPipe failed with %d.\n", (int)GetLastError());
            return 2;
        }
        {
            DWORD err = GetLastError();
            if (err == ERROR_PIPE_CONNECTED /* 535 */) {
                if (SetEvent(self->hConnectEvent) == 0) {
                    printf("TwcShmPipeServer: ConnectNamedPipe failed with %d.\n", (int)GetLastError());
                    return 0;
                }
            } else if (err != ERROR_IO_PENDING /* 997 */) {
                printf("TwcShmPipeServer: ConnectNamedPipe failed with %d.\n", (int)GetLastError());
                return 0;
            }
        }
    }
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeClient_Init
 * ADDRESS  : 0x004054d4 .. 0x0040552d   (IDA ea 0x4054d4)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1044
 * SUMMARY  : Init a pipe client with connect/disconnect/rx callbacks; max
 *            message sizes default 1024/1024.
 * ========================================================================= */
void TwcShmPipeClient_Init(TwcShmPipeClient *self,
                           const char *name,
                           unsigned char *client_data,
                           void (*Connect)(unsigned char *, TwcShmPipeClient *),
                           void (*Disconnect)(unsigned char *, TwcShmPipeClient *),
                           void (*Rx)(unsigned char *, TwcShmPipeClient *, unsigned char *, int))
{
    memset(self, 0, sizeof(TwcShmPipeClient));
    self->hPipe = INVALID_HANDLE_VALUE;
    self->name = _strdup(name);
    self->client_data = client_data;
    self->Connect = Connect;
    self->Disconnect = Disconnect;
    self->Rx = Rx;
    self->rxMax = 1024;
    self->txMax = 1024;
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeClient_Start
 * ADDRESS  : 0x00405530 .. 0x0040559e   (IDA ea 0x405530)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1069
 * SUMMARY  : Alloc rxBuf and spawn the client connect/pump thread. 0 ok, 2 fail.
 * ========================================================================= */
int TwcShmPipeClient_Start(TwcShmPipeClient *self)
{
    HANDLE hThread;

    self->rxBuf = (unsigned char *)malloc(self->rxMax);
    hThread = CreateThread(NULL, 0, TwcShmPipeClient_ClientThread, self,
                           0, &self->clientThreadID);
    self->clientThreadHandle = hThread;
    if (hThread != NULL)
        return 0;
    puts("TwcShmPipeClient: Can't create client service thread");
    return 2;
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeClient_TxAsynch
 * ADDRESS  : 0x004055a0 .. 0x00405605   (IDA ea 0x4055a0)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1166
 * SUMMARY  : Write one message (no OVERLAPPED). 2 if not connected, 0 ok, 1 fail.
 * ========================================================================= */
int TwcShmPipeClient_TxAsynch(TwcShmPipeClient *self, unsigned char *txData, int txDataLen)
{
    DWORD cbWritten;

    if (self->hPipe == INVALID_HANDLE_VALUE)
        return 2;
    if (WriteFile(self->hPipe, txData, txDataLen, &cbWritten, NULL) != 0)
        return 0;
    puts("TwcShmPipeClient: Write file failed");
    return 1;
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeClient_RxStart
 * ADDRESS  : 0x00405608 .. 0x0040567a   (IDA ea 0x405608)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1192
 * SUMMARY  : Arm ReadFileEx; on immediate failure disconnect + notify.
 * ========================================================================= */
void TwcShmPipeClient_RxStart(TwcShmPipeClient *self)
{
    if (ReadFileEx(self->hPipe, self->rxBuf, self->rxMax,
                   &self->oRead, TwcShmPipeClient_RxCompletion) == 0
        && self->hPipe != INVALID_HANDLE_VALUE) {
        CloseHandle(self->hPipe);
        puts("TwcShmPipeClient: Client Disconnect");
        self->hPipe = INVALID_HANDLE_VALUE;
        self->Disconnect(self->client_data, self);
    }
}

/* ===========================================================================
 * FUNCTION : TwcShmPipeClient_DisconnectAndClose
 * ADDRESS  : 0x0040567c .. 0x004056ba   (IDA ea 0x40567c)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1236
 * SUMMARY  : Close the client pipe and notify via Disconnect.
 * ========================================================================= */
void TwcShmPipeClient_DisconnectAndClose(TwcShmPipeClient *self)
{
    if (self->hPipe != INVALID_HANDLE_VALUE) {
        CloseHandle(self->hPipe);
        puts("TwcShmPipeClient: Client Disconnect");
        self->hPipe = INVALID_HANDLE_VALUE;
        self->Disconnect(self->client_data, self);
    }
}
