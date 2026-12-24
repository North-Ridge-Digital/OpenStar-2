/* objtrace.c -- opt-in trace of Viz 2.8 object construction/destruction (stock viz.exe, base 0x400000).
 * conf: objtrace=<file>   (only acts in viz.exe, only if both prologues match exactly)
 *
 * OBJECTBASE::OBJECTBASE(OBJECTBASE *parent), thiscall at 0x5E22E0: the entry hook saves (this, caller,
 * parent) on a per-thread shadow stack and replaces the return address; on return the record is written
 * with the object's first dwords (system_number is among them).
 * OBJECTBASE::~OBJECTBASE at 0x415B30: record at entry.
 * Record (48 bytes): kind (1 ctor / 2 dtor / 3 ctor unwound), thread id, caller return address, this,
 * parent (ctor), obj[0..6] (dwords at this+0..this+24; after the ctor body, before the dtor body).
 * Read-only towards viz: it patches two prologues with a jump and does not change any value.
 */
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include "common.h"

void slog(const char *fmt, ...);

#define CTOR_VA 0x005E22E0u
#define DTOR_VA 0x00415B30u
static const BYTE ctor_pro[7] = { 0x6A, 0xFF, 0x68, 0xCB, 0x81, 0x84, 0x00 };
static const BYTE dtor_pro[9] = { 0x56, 0x8B, 0xF1, 0xC7, 0x06, 0x6C, 0x27, 0x87, 0x00 };

typedef struct { DWORD kind, tid, ret, self, parent, obj[7]; } REC;
#define MAXREC (1u << 20)
static REC *g_buf;
static volatile LONG g_n, g_flushed, g_lost, g_unwound;
static HANDLE g_file;
static DWORD g_tls = TLS_OUT_OF_INDEXES;
static BYTE *g_tramp;             /* [0..31] ctor trampoline, [32..63] dtor trampoline */
static DWORD g_ctor_tramp, g_dtor_tramp;

typedef struct { int depth; DWORD ret[1024]; DWORD self[1024]; DWORD parent[1024]; DWORD slot[1024]; } SHADOW;

static SHADOW *shadow(void)
{
    SHADOW *s = (SHADOW *)TlsGetValue(g_tls);
    if (!s) {
        s = (SHADOW *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof *s);
        TlsSetValue(g_tls, s);
    }
    return s;
}

static void put(DWORD kind, DWORD ret, DWORD self, DWORD parent)
{
    LONG i = InterlockedIncrement(&g_n) - 1;
    REC *r;
    if ((DWORD)i >= MAXREC) { InterlockedIncrement(&g_lost); return; }
    r = &g_buf[i];
    r->kind = kind; r->tid = GetCurrentThreadId(); r->ret = ret; r->self = self; r->parent = parent;
    __try { memcpy(r->obj, (void *)self, sizeof r->obj); } __except (EXCEPTION_EXECUTE_HANDLER) { ZeroMemory(r->obj, sizeof r->obj); }
}

/* cdecl helpers called from the naked thunks */
/* slot = address of the return-address slot at entry. The entry must always be pushed (the landing
   needs it to return), so a full shadow stack is fatal by design: it cannot happen below 1024 nested
   constructors. */
static void __cdecl ctor_enter(DWORD self, DWORD ret, DWORD parent, DWORD slot)
{
    SHADOW *s = shadow();
    int d = s->depth;
    if (d >= 1024) { slog("objtrace: shadow stack overflow"); ExitProcess(0xDEAD0B1); }
    s->self[d] = self; s->ret[d] = ret; s->parent[d] = parent; s->slot[d] = slot; s->depth = d + 1;
}

/* esp_after = esp at the landing (the ctor has popped its return address and argument): the matching
   entry has slot in [esp_after-8, esp_after); deeper (lower) slots are constructors left by an exception. */
static DWORD __cdecl ctor_leave(DWORD esp_after)
{
    SHADOW *s = shadow();
    int d = s->depth - 1;
    while (d > 0 && s->slot[d] < esp_after - 8) {
        put(3, s->ret[d], s->self[d], s->parent[d]);
        InterlockedIncrement(&g_unwound);
        d--;
    }
    s->depth = d;
    put(1, s->ret[d], s->self[d], s->parent[d]);
    return s->ret[d];
}

static void __cdecl dtor_enter(DWORD self, DWORD ret)
{
    put(2, ret, self, 0);
}

void objtrace_ctor_landing(void);

__declspec(naked) void objtrace_ctor_hook(void)
{
    __asm {
        push ecx
        push edx
        lea eax, [esp + 8]             ; address of the return slot
        push eax
        push dword ptr [esp + 16]      ; parent (orig [esp+4])
        push dword ptr [esp + 16]      ; caller return (orig [esp])
        push ecx                       ; this
        call ctor_enter
        add esp, 16
        pop edx
        pop ecx
        mov dword ptr [esp], offset objtrace_ctor_landing
        jmp dword ptr [g_ctor_tramp]
    }
}

__declspec(naked) void objtrace_ctor_landing(void)
{
    __asm {
        push eax                       ; ctor's return value (this)
        push edx
        push eax                       ; slot for the real return address
        lea eax, [esp + 12]            ; esp at the landing
        push eax
        call ctor_leave
        add esp, 4
        mov dword ptr [esp], eax
        mov eax, dword ptr [esp + 8]
        mov edx, dword ptr [esp + 4]
        ret 8                          ; to the caller; drops the saved edx/eax
    }
}

__declspec(naked) void objtrace_dtor_hook(void)
{
    __asm {
        push ecx
        push edx
        push dword ptr [esp + 8]       ; caller return
        push ecx                       ; this
        call dtor_enter
        add esp, 8
        pop edx
        pop ecx
        jmp dword ptr [g_dtor_tramp]
    }
}

static DWORD WINAPI flusher(LPVOID p)
{
    for (;;) {
        LONG n = g_n, f = g_flushed;
        DWORD w;
        Sleep(500);
        if ((DWORD)n > MAXREC) n = MAXREC;
        if (n > f) {
            /* records are complete once written; wait a moment so a record in progress finishes */
            Sleep(20);
            WriteFile(g_file, &g_buf[f], (n - f) * sizeof(REC), &w, NULL);
            g_flushed = n;
        }
    }
}

static int patch(DWORD va, const BYTE *pro, int len, BYTE *tramp, void *hook)
{
    DWORD old;
    BYTE *p = (BYTE *)va;
    int i;
    if (memcmp(p, pro, len)) return 0;
    memcpy(tramp, pro, len);                        /* the copied instructions are position-independent */
    tramp[len] = 0xE9;
    *(DWORD *)(tramp + len + 1) = (DWORD)(p + len) - (DWORD)(tramp + len + 5);
    if (!VirtualProtect(p, len, PAGE_EXECUTE_READWRITE, &old)) return 0;
    p[0] = 0xE9;
    *(DWORD *)(p + 1) = (DWORD)hook - (DWORD)(p + 5);
    for (i = 5; i < len; i++) p[i] = 0x90;
    VirtualProtect(p, len, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, len);
    return 1;
}

void objtrace_install(const WCHAR *exe, const WCHAR *path)
{
    if (!path || !*path || lstrcmpiW(exe, L"viz.exe")) return;
    if ((DWORD)GetModuleHandleW(NULL) != 0x400000u) { slog("objtrace: viz base is not 0x400000; not hooked"); return; }
    if (memcmp((void *)CTOR_VA, ctor_pro, sizeof ctor_pro) || memcmp((void *)DTOR_VA, dtor_pro, sizeof dtor_pro)) {
        slog("objtrace: prologues differ (not stock viz 2.8 pl5 HF 8.3411?); not hooked");
        return;
    }
    g_buf = (REC *)VirtualAlloc(NULL, MAXREC * sizeof(REC), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    g_tramp = (BYTE *)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    g_tls = TlsAlloc();
    g_file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    if (!g_buf || !g_tramp || g_tls == TLS_OUT_OF_INDEXES || g_file == INVALID_HANDLE_VALUE) { slog("objtrace: setup failed"); return; }
    g_ctor_tramp = (DWORD)g_tramp;
    g_dtor_tramp = (DWORD)(g_tramp + 32);
    CloseHandle(CreateThread(NULL, 0, flusher, NULL, 0, NULL));
    if (!patch(CTOR_VA, ctor_pro, sizeof ctor_pro, g_tramp, objtrace_ctor_hook) ||
        !patch(DTOR_VA, dtor_pro, sizeof dtor_pro, g_tramp + 32, objtrace_dtor_hook)) {
        slog("objtrace: patch failed");
        return;
    }
    slog("objtrace: OBJECTBASE ctor 0x%08X / dtor 0x%08X hooked -> %S (48-byte records)", CTOR_VA, DTOR_VA, path);
}
