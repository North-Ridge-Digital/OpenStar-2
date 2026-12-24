/* twcshmipc.c -- original: i2jr\pc\src\i2jr_libtsii\twcshm\twcshmipc.c (compiled as C).
 * Addresses: libtsii-jr.dll 6.11.0.1. Evidence: decomp_native/libtsii-jr/by_module/TwcShmIpc.c.
 * Cross-reference: G:\I2jPipeline\src\TwcShmIpc.c is the same source as built into
 * I2JPipeline.exe (MinGW); names and behaviour match function for function.
 */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <windows.h>
#include <stddef.h>   // offsetof
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "twcshmipc.h"

/* PDB S_LDATA32 */
static SECURITY_ATTRIBUTES SecAttr;
static SECURITY_DESCRIPTOR SecDesc;
static int inited;
static __int64 ticksPerSec;

static DWORD WINAPI TwcShmPipeServer_ServerThread(LPVOID lpParam);
static void CALLBACK TwcShmPipeServerRemote_RxCompletion(DWORD dwErr, DWORD cbBytesRead, LPOVERLAPPED lpOverLap);
static DWORD WINAPI TwcShmPipeClient_ClientThread(LPVOID lpParam);
static void CALLBACK TwcShmPipeClient_RxCompletion(DWORD dwErr, DWORD cbBytesRead, LPOVERLAPPED lpOverLap);

/* ---- TwcShmQueue ------------------------------------------------------------------------ */

/* 0x10011F50. Only the first process to get here formats the control block. */
void TwcShmQueue_SysInit(TwcShmQueueMcb* mcb, int numElem, int elemSize)
{
    if (mcb->beenInited != TWC_SHM_QUEUE_INIT_MAGIC)
    {
        memset(mcb, 0, sizeof(TwcShmQueueMcb));
        mcb->numElem = numElem;
        mcb->elemSize = elemSize;
        mcb->beenInited = TWC_SHM_QUEUE_INIT_MAGIC;
    }
}

/* 0x10011FE0 */
void TwcShmQueue_ClientInit(TwcShmQueueCcb* ccb, TwcShmQueueMcb* mcb, unsigned char* slotMem)
{
    ccb->mcb = mcb;
    ccb->slotMem = slotMem;
    ccb->curSlot = -1;
}

/* 0x10012030. A restarted producer gives back slots it allocated but never put. */
void TwcShmQueue_ProducerRestart(TwcShmQueueCcb* ccb)
{
    TwcShmQueueMcb* mcb = ccb->mcb;
    if (mcb->numBusy > 0 && mcb->nxtAlloc != mcb->nxtPut)
    {
        int n = (mcb->numElem + mcb->nxtAlloc - mcb->nxtPut) % mcb->numElem;
        mcb->numBusy -= n;
        mcb->nxtAlloc = (mcb->numElem + mcb->nxtAlloc - n) % mcb->numElem;
    }
}

/* 0x100120E0. A restarted consumer gives back slots it got but never freed. */
void TwcShmQueue_ConsumerRestart(TwcShmQueueCcb* ccb)
{
    TwcShmQueueMcb* mcb = ccb->mcb;
    if (mcb->numBusy > 0 && mcb->nxtGet != mcb->nxtFree)
    {
        int n = (mcb->numElem + mcb->nxtGet - mcb->nxtFree) % mcb->numElem;
        mcb->numBusy -= n;
        mcb->nxtGet = (mcb->numElem + mcb->nxtGet - n) % mcb->numElem;
    }
}

/* 0x10012190 */
unsigned char* TwcShmQueue_Alloc(TwcShmQueueCcb* ccb)
{
    TwcShmQueueMcb* mcb = ccb->mcb;
    if (mcb->numBusy == mcb->numElem)
        return NULL;
    ccb->curSlot = mcb->nxtAlloc;
    mcb->nxtAlloc = (mcb->nxtAlloc == mcb->numElem - 1) ? 0 : mcb->nxtAlloc + 1;
    ++mcb->numBusy;
    return &ccb->slotMem[mcb->elemSize * ccb->curSlot];
}

/* 0x10012260. Only commits when the held slot is the next one in order. */
void TwcShmQueue_Put(TwcShmQueueCcb* ccb)
{
    TwcShmQueueMcb* mcb = ccb->mcb;
    if (ccb->curSlot == mcb->nxtPut)
    {
        mcb->nxtPut = (mcb->nxtPut == mcb->numElem - 1) ? 0 : mcb->nxtPut + 1;
        ++mcb->numReady;
        ccb->curSlot = -1;
    }
}

/* 0x10012320 */
unsigned char* TwcShmQueue_Get(TwcShmQueueCcb* ccb)
{
    TwcShmQueueMcb* mcb = ccb->mcb;
    if (mcb->numReady == 0)
        return NULL;
    ccb->curSlot = mcb->nxtGet;
    mcb->nxtGet = (mcb->nxtGet == mcb->numElem - 1) ? 0 : mcb->nxtGet + 1;
    --mcb->numReady;
    return &ccb->slotMem[mcb->elemSize * ccb->curSlot];
}

/* 0x100123F0 */
void TwcShmQueue_Free(TwcShmQueueCcb* ccb)
{
    TwcShmQueueMcb* mcb = ccb->mcb;
    if (ccb->curSlot == mcb->nxtFree)
    {
        mcb->nxtFree = (mcb->nxtFree == mcb->numElem - 1) ? 0 : mcb->nxtFree + 1;
        --mcb->numBusy;
        ccb->curSlot = -1;
    }
}

/* ---- named objects ---------------------------------------------------------------------- */

/* 0x100124B0 */
int TwcShmMutex_Init(TwcShmMutex* m, const char* name)
{
    char fullName[260];
    m->name = _strdup(name);
    sprintf(fullName, "Global\\TwcShmMtx%s", name);
    m->ghMutex = CreateMutexA(TwcShm_GetSecurityAttributes(), FALSE, fullName);
    if (m->ghMutex != NULL)
        return 0;
    printf("CreateMutex error: %d\n", GetLastError());
    return 1;
}

/* 0x10012600. NULL DACL: everyone gets full access. */
SECURITY_ATTRIBUTES* TwcShm_GetSecurityAttributes(void)
{
    if (inited)
        return &SecAttr;
    if (!InitializeSecurityDescriptor(&SecDesc, SECURITY_DESCRIPTOR_REVISION)
        || !SetSecurityDescriptorDacl(&SecDesc, TRUE, NULL, FALSE))
        return NULL;
    SecAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    SecAttr.lpSecurityDescriptor = &SecDesc;
    SecAttr.bInheritHandle = TRUE;
    inited = 1;
    return &SecAttr;
}

/* 0x100126E0. Returns the WaitForSingleObject result (0 = acquired). */
DWORD TwcShmMutex_Lock(TwcShmMutex* m, int maxMs)
{
    HANDLE hThread = GetCurrentThread();
    int oldPri = GetThreadPriority(hThread);
    DWORD res;
    if (!SetThreadPriority(hThread, THREAD_PRIORITY_TIME_CRITICAL))
        printf("TwcShmMutex_Lock: pri boost failed\n");
    if (maxMs < 0)
        maxMs = -1;
    res = WaitForSingleObject(m->ghMutex, (DWORD)maxMs);
    if (res != 0)
    {
        if (!SetThreadPriority(hThread, oldPri))
            printf("TwcShmMutex_Lock: pri restore failed\n");
    }
    else
    {
        m->hThread = hThread;
        m->oldPri = oldPri;
    }
    return res;
}

/* 0x10012830 */
int TwcShmMutex_Unlock(TwcShmMutex* m)
{
    HANDLE hThread = m->hThread;
    int oldPri = m->oldPri;
    ReleaseMutex(m->ghMutex);
    if (!SetThreadPriority(hThread, oldPri))
        printf("TwcShmMutex_Unlock: pri restore failed\n");
    return 0;
}

/* 0x100128E0 */
void TwcLocalMutex_Init(TwcLocalMutex* m)
{
    InitializeCriticalSection(&m->critSect);
}

/* 0x10012940 */
void TwcLocalMutex_Lock(TwcLocalMutex* m)
{
    HANDLE hThread = GetCurrentThread();
    int oldPri = GetThreadPriority(hThread);
    __int64 ticks, waitMs;
    if (!SetThreadPriority(hThread, THREAD_PRIORITY_TIME_CRITICAL))
        printf("TwcLocalMutex_Lock: pri boost failed\n");
    ticks = TwcShm_GetTicks();
    EnterCriticalSection(&m->critSect);
    ticks = TwcShm_GetTicks() - ticks;
    waitMs = TwcShm_TicksToMs(ticks);
    if (waitMs > 30)
        printf("\nMutex wait = %d ms\n", (int)waitMs);
    m->hThread = hThread;
    m->oldPri = oldPri;
}

/* 0x10012A90 */
void TwcLocalMutex_Unlock(TwcLocalMutex* m)
{
    HANDLE hThread = m->hThread;
    int oldPri = m->oldPri;
    LeaveCriticalSection(&m->critSect);
    if (!SetThreadPriority(hThread, oldPri))
        printf("TwcLocalMutex_Unlock: pri restore failed\n");
}

/* 0x10012B40. Auto-reset, initially clear. */
int TwcShmEvent_Init(TwcShmEvent* m, const char* name)
{
    char fullName[260];
    m->name = _strdup(name);
    sprintf(fullName, "Global\\TwcShmEvt%s", name);
    m->handle = CreateEventA(TwcShm_GetSecurityAttributes(), FALSE, FALSE, fullName);
    if (m->handle != NULL)
        return 0;
    printf("CreateEvent failed (%d)\n", GetLastError());
    return 1;
}

/* 0x10012CA0 */
int TwcShmEvent_InitLocal(TwcShmEvent* m)
{
    m->handle = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (m->handle != NULL)
        return 0;
    printf("CreateEvent failed (%d)\n", GetLastError());
    return 1;
}

/* 0x10012D50 */
void TwcShmEvent_Destroy(TwcShmEvent* m)
{
    if (!CloseHandle(m->handle))
        printf("DestroyEvent failed (%d)\n", GetLastError());
}

/* 0x10012DF0 */
DWORD TwcShmEvent_Wait(TwcShmEvent* m, int maxMs)
{
    if (maxMs < 0)
        maxMs = -1;
    return WaitForSingleObject(m->handle, (DWORD)maxMs);
}

/* 0x10012E70 */
int TwcShmEvent_Wake(TwcShmEvent* m)
{
    SetEvent(m->handle);
    return 0;
}

/* 0x10012ED0. Failure to create the mapping is fatal to the whole process: a message box
 * and exit(1) (creating Global\ objects needs SeCreateGlobalPrivilege). */
unsigned char* TwcShmMemory_Init(TwcShmMemory* m, const char* name, DWORD nBytes)
{
    char fullName[260];
    m->name = _strdup(name);
    sprintf(fullName, "Global\\TwcShmMem%s", name);
    m->handle = CreateFileMappingA(INVALID_HANDLE_VALUE, TwcShm_GetSecurityAttributes(),
                                   PAGE_READWRITE, 0, nBytes, fullName);
    if (m->handle == NULL)
    {
        printf("Could not create file mapping object (%d).\n", GetLastError());
        MessageBoxA(NULL, "Can't create shared Memory\n  Might need to run as administrator",
                    "Twc Shared Memory IPC", MB_OK);
        exit(1);
    }
    m->mem = (unsigned char*)MapViewOfFile(m->handle, FILE_MAP_ALL_ACCESS, 0, 0, nBytes);
    if (m->mem != NULL)
        return m->mem;
    printf("Could not map view of file (%d).\n", GetLastError());
    CloseHandle(m->handle);
    return NULL;
}

/* ---- timing / priority ------------------------------------------------------------------ */

/* 0x10013100 */
__int64 TwcShm_GetTicks(void)
{
    LARGE_INTEGER ticks;
    QueryPerformanceCounter(&ticks);
    return ticks.QuadPart;
}

/* 0x100131A0 */
__int64 TwcShm_TicksToUs(__int64 ticks)
{
    if (ticksPerSec == 0)
        QueryPerformanceFrequency((LARGE_INTEGER*)&ticksPerSec);
    return 1000000 * ticks / ticksPerSec;
}

/* 0x10013240 */
__int64 TwcShm_TicksToMs(__int64 ticks)
{
    if (ticksPerSec == 0)
        QueryPerformanceFrequency((LARGE_INTEGER*)&ticksPerSec);
    return 1000 * ticks / ticksPerSec;
}

/* 0x100132E0 */
int TwcShmThread_GetPri(void)
{
    return GetThreadPriority(GetCurrentThread());
}

/* 0x10013350 */
void TwcShmThread_SetPri(int lvl)
{
    if (!SetThreadPriority(GetCurrentThread(), lvl))
        printf("TwcShmThread_SetPri: pri boost failed\n");
}

/* 0x100133E0 */
void TwcShmThread_SetPriByTid(int lvl, DWORD tid)
{
    HANDLE hThread = OpenThread(THREAD_SET_INFORMATION, FALSE, tid);
    if (!SetThreadPriority(hThread, lvl))
        printf("TwcShmThread_SetPriByTid: pri boost failed, err=%d\n", GetLastError());
    CloseHandle(hThread);
}

/* ---- pipe server (I2JPipeline side; present but unused in libtsii-jr) ------------------- */

/* 0x100134B0 */
void TwcShmPipeServer_Init(TwcShmPipeServer_s* self, const char* name, unsigned char* client_data,
                           int  (__cdecl *RemoteConnect)(unsigned char*, TwcShmPipeServer_s*, TwcShmPipeServerRemote_s*),
                           void (__cdecl *RemoteDisconnect)(unsigned char*, TwcShmPipeServer_s*, TwcShmPipeServerRemote_s*),
                           void (__cdecl *RemoteRx)(unsigned char*, TwcShmPipeServer_s*, TwcShmPipeServerRemote_s*, unsigned char*, int))
{
    memset(self, 0, sizeof(TwcShmPipeServer_s));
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

/* 0x10013590 */
int TwcShmPipeServer_Start(TwcShmPipeServer_s* self)
{
    TwcLocalMutex_Init(&self->lock);
    self->hConnectEvent = CreateEventA(NULL, TRUE, TRUE, NULL);
    if (self->hConnectEvent == NULL)
    {
        printf("TwcShmPipeServer: CreateEvent failed with %d.\n", GetLastError());
        return 1;
    }
    self->oConnect.hEvent = self->hConnectEvent;
    self->serverThreadHandle = CreateThread(NULL, 0, TwcShmPipeServer_ServerThread, self, 0, &self->serverThreadID);
    if (self->serverThreadHandle == NULL)
    {
        printf("TwcShmPipeServer: Can't create service thread\n");
        return 2;
    }
    return 0;
}

/* 0x100136D0. Caller frees *pids_ with free(). */
int TwcShmPipeServer_GetRemotePids(TwcShmPipeServer_s* self, unsigned int** pids_)
{
    int n = 0;
    unsigned int* pids = NULL;
    TwcShmPipeServerRemote_s* rmt;
    TwcLocalMutex_Lock(&self->lock);
    for (rmt = self->remotes; rmt != NULL; rmt = rmt->next)
        ++n;
    if (n != 0)
    {
        pids = (unsigned int*)malloc(4 * n);
        if (pids != NULL)
        {
            int i = 0;
            for (rmt = self->remotes; rmt != NULL; rmt = rmt->next)
                pids[i++] = rmt->processId;
        }
    }
    TwcLocalMutex_Unlock(&self->lock);
    *pids_ = pids;
    return n;
}

/* 0x10013800. Accept loop: one pipe instance per client, connect completion via
 * hConnectEvent, receive via APCs while waiting alertably. */
static DWORD WINAPI TwcShmPipeServer_ServerThread(LPVOID lpParam)
{
    TwcShmPipeServer_s* self = (TwcShmPipeServer_s*)lpParam;
    int fConnected = 0;
    TwcShmPipeServerRemote_s* rmt = NULL;
    DWORD dwWait, cbRet;
    int len = (int)strlen(self->name);
    char* pipeName = (char*)malloc(len + 14);
    strcpy(pipeName, "\\\\.\\pipe\\");
    strcat(pipeName, self->name);

    do
    {
        for (;;)
        {
            if (rmt == NULL)
            {
                DWORD err;
                rmt = (TwcShmPipeServerRemote_s*)malloc(sizeof(TwcShmPipeServerRemote_s));
                self->nextRemote = rmt;
                memset(rmt, 0, sizeof(TwcShmPipeServerRemote_s));
                rmt->rxBuf = (unsigned char*)malloc(self->rxMax);
                rmt->owner = self;
                rmt->hPipe = CreateNamedPipeA(pipeName,
                                              PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,
                                              PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
                                              PIPE_UNLIMITED_INSTANCES,
                                              self->txQueueLen, self->rxQueueLen, 5000,
                                              TwcShm_GetSecurityAttributes());
                if (rmt->hPipe == INVALID_HANDLE_VALUE)
                {
                    printf("TwcShmPipeServer: CreateNamedPipe failed with %d.\n", GetLastError());
                    return 1;
                }
                fConnected = ConnectNamedPipe(rmt->hPipe, &self->oConnect);
                if (fConnected)
                {
                    printf("TwcShmPipeServer: ConnectNamedPipe failed with %d.\n", GetLastError());
                    return 2;
                }
                err = GetLastError();
                if (err == ERROR_PIPE_CONNECTED)
                {
                    if (!SetEvent(self->hConnectEvent))
                    {
                        printf("TwcShmPipeServer: ConnectNamedPipe failed with %d.\n", GetLastError());
                        return 0;
                    }
                }
                else if (err != ERROR_IO_PENDING)
                {
                    printf("TwcShmPipeServer: ConnectNamedPipe failed with %d.\n", GetLastError());
                    return 0;
                }
            }

            dwWait = WaitForSingleObjectEx(self->hConnectEvent, INFINITE, TRUE);
            if (dwWait != 0)
                break;

            if (!fConnected)
            {
                fConnected = GetOverlappedResult(rmt->hPipe, &self->oConnect, &cbRet, FALSE);
                if (!fConnected)
                    printf("TwcShmPipeServer: Overlapped ConnectNamedPipe (%d)\n", GetLastError());
            }
            if (fConnected)
            {
                TwcLocalMutex_Lock(&self->lock);
                TwcShmPipeServerRemote_Ref(rmt);
                rmt->next = self->remotes;
                self->remotes = rmt;
                TwcLocalMutex_Unlock(&self->lock);
                GetNamedPipeClientProcessId(rmt->hPipe, &rmt->processId);
                if (self->RemoteConnect(self->client_data, self, rmt) != 0)
                    TwcShmPipeServerRemote_DeRef(rmt);
                else
                    TwcShmPipeServerRemote_RxStart(rmt);
                rmt = NULL;
                self->nextRemote = NULL;
            }
        }
    } while (dwWait == WAIT_IO_COMPLETION);

    printf("TwcShmPipeServer: WaitForSingleObjectEx (%d)\n", GetLastError());
    return 0;
}

/* 0x10013D10 */
void TwcShmPipeServerRemote_Ref(TwcShmPipeServerRemote_s* self)
{
    ++self->refCount;
}

/* 0x10013D60 */
void TwcShmPipeServerRemote_DeRef(TwcShmPipeServerRemote_s* self)
{
    TwcShmPipeServer_s* own = self->owner;
    TwcLocalMutex_Lock(&own->lock);
    if (--self->refCount == 0)
    {
        TwcShmPipeServerRemote_s* pred = NULL;
        TwcShmPipeServerRemote_s* p;
        for (p = own->remotes; p != NULL; p = p->next)
        {
            if (p == self)
            {
                if (pred != NULL)
                    pred->next = p->next;
                else
                    own->remotes = p->next;
                break;
            }
            pred = p;
        }
        free(self->rxBuf);
        free(self);
    }
    TwcLocalMutex_Unlock(&own->lock);
}

/* 0x10013EA0. Synchronous write despite the name. */
int TwcShmPipeServerRemote_TxAsynch(TwcShmPipeServerRemote_s* self, unsigned char* txData, DWORD txDataLen)
{
    DWORD cbWritten;
    if (WriteFile(self->hPipe, txData, txDataLen, &cbWritten, NULL))
        return 0;
    printf("TwcShmPipeServer: Write file failed\n");
    return 1;
}

/* 0x10013F80 */
void TwcShmPipeServerRemote_RxStart(TwcShmPipeServerRemote_s* self)
{
    if (!ReadFileEx(self->hPipe, self->rxBuf, self->owner->rxMax, &self->oRead,
                    TwcShmPipeServerRemote_RxCompletion))
        TwcShmPipeServerRemote_DisconnectAndClose(self);
}

/* 0x10014020 */
static void CALLBACK TwcShmPipeServerRemote_RxCompletion(DWORD dwErr, DWORD cbBytesRead, LPOVERLAPPED lpOverLap)
{
    TwcShmPipeServerRemote_s* self =
        (TwcShmPipeServerRemote_s*)((char*)lpOverLap - offsetof(TwcShmPipeServerRemote_s, oRead));
    if (dwErr != 0)
    {
        TwcShmPipeServerRemote_DisconnectAndClose(self);
        return;
    }
    if (cbBytesRead != 0)
        self->owner->RemoteRx(self->owner->client_data, self->owner, self, self->rxBuf, cbBytesRead);
    TwcShmPipeServerRemote_RxStart(self);
}

/* 0x100140E0 */
void TwcShmPipeServerRemote_DisconnectAndClose(TwcShmPipeServerRemote_s* self)
{
    TwcShmPipeServer_s* own = self->owner;
    if (self->hPipe != NULL)
    {
        if (!DisconnectNamedPipe(self->hPipe))
            printf("TwcShmPipeServer: DisconnectNamedPipe failed with %d.\n", GetLastError());
        CloseHandle(self->hPipe);
        printf("Client Disconnect\n");
        self->hPipe = NULL;
        own->RemoteDisconnect(own->client_data, own, self);
        TwcShmPipeServerRemote_DeRef(self);
    }
}

/* ---- pipe client (used by libtsii-jr BoardImpl) ----------------------------------------- */

/* 0x10014210 */
void TwcShmPipeClient_Init(TwcShmPipeClient_s* self, const char* name, unsigned char* client_data,
                           void (__cdecl *Connect)(unsigned char*, TwcShmPipeClient_s*),
                           void (__cdecl *Disconnect)(unsigned char*, TwcShmPipeClient_s*),
                           void (__cdecl *Rx)(unsigned char*, TwcShmPipeClient_s*, unsigned char*, int))
{
    memset(self, 0, sizeof(TwcShmPipeClient_s));
    self->hPipe = INVALID_HANDLE_VALUE;
    self->name = _strdup(name);
    self->client_data = client_data;
    self->Connect = Connect;
    self->Disconnect = Disconnect;
    self->Rx = Rx;
    self->rxMax = 1024;
    self->txMax = 1024;
}

/* 0x100142E0 */
int TwcShmPipeClient_Start(TwcShmPipeClient_s* self)
{
    self->rxBuf = (unsigned char*)malloc(self->rxMax);
    self->clientThreadHandle = CreateThread(NULL, 0, TwcShmPipeClient_ClientThread, self, 0, &self->clientThreadID);
    if (self->clientThreadHandle != NULL)
        return 0;
    printf("TwcShmPipeClient: Can't create client service thread\n");
    return 2;
}

/* 0x100143B0. Never returns: (re)connects once a second while disconnected and otherwise
 * sleeps alertably so the receive APCs can run on this thread. */
static DWORD WINAPI TwcShmPipeClient_ClientThread(LPVOID lpParam)
{
    TwcShmPipeClient_s* self = (TwcShmPipeClient_s*)lpParam;
    DWORD dwMode;
    int len = (int)strlen(self->name);
    char* pipeName = (char*)malloc(len + 14);
    strcpy(pipeName, "\\\\.\\pipe\\");
    strcat(pipeName, self->name);

    for (;;)
    {
        if (self->hPipe == INVALID_HANDLE_VALUE)
        {
            self->hPipe = CreateFileA(pipeName, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                                      OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
            if (self->hPipe == INVALID_HANDLE_VALUE)
            {
                Sleep(1000);
                continue;
            }
            dwMode = PIPE_READMODE_MESSAGE;
            if (!SetNamedPipeHandleState(self->hPipe, &dwMode, NULL, NULL))
                printf("TwcShmPipeClient: SetNamedPipeHandleState error\n");
            self->Connect(self->client_data, self);
            TwcShmPipeClient_RxStart(self);
        }
        SleepEx(5000, TRUE);
    }
}

/* 0x100145C0. Returns 2 when not connected, 1 on write failure. */
int TwcShmPipeClient_TxAsynch(TwcShmPipeClient_s* self, unsigned char* txData, DWORD txDataLen)
{
    DWORD cbWritten;
    if (self->hPipe == INVALID_HANDLE_VALUE)
        return 2;
    if (WriteFile(self->hPipe, txData, txDataLen, &cbWritten, NULL))
        return 0;
    printf("TwcShmPipeClient: Write file failed\n");
    return 1;
}

/* 0x100146B0 */
void TwcShmPipeClient_RxStart(TwcShmPipeClient_s* self)
{
    if (!ReadFileEx(self->hPipe, self->rxBuf, self->rxMax, &self->oRead, TwcShmPipeClient_RxCompletion))
        TwcShmPipeClient_DisconnectAndClose(self);
}

/* 0x10014750 */
static void CALLBACK TwcShmPipeClient_RxCompletion(DWORD dwErr, DWORD cbBytesRead, LPOVERLAPPED lpOverLap)
{
    TwcShmPipeClient_s* self =
        (TwcShmPipeClient_s*)((char*)lpOverLap - offsetof(TwcShmPipeClient_s, oRead));
    if (dwErr != 0)
    {
        TwcShmPipeClient_DisconnectAndClose(self);
        return;
    }
    if (cbBytesRead != 0)
        self->Rx(self->client_data, self, self->rxBuf, cbBytesRead);
    TwcShmPipeClient_RxStart(self);
}

/* 0x10014800 */
void TwcShmPipeClient_DisconnectAndClose(TwcShmPipeClient_s* self)
{
    if (self->hPipe != INVALID_HANDLE_VALUE)
    {
        CloseHandle(self->hPipe);
        printf("TwcShmPipeClient: Client Disconnect\n");
        self->hPipe = INVALID_HANDLE_VALUE;
        self->Disconnect(self->client_data, self);
    }
}
