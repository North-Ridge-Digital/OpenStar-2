/* os2integ_shim.dll: in-process guard for integration runs of the i2 stack (see common.h).
 * x86 only.  Hooks are 5-byte jumps written over the start of the target function; the
 * trampoline holds the overwritten instructions (only prologue forms we recognise exactly)
 * followed by a jump back.  A function with an unknown prologue is not hooked; if it is a
 * guard that matters (network, process creation, shutdown) init fails and the process is
 * not started.
 */
#include "common.h"
#include <winternl.h>
#include <mswsock.h>
#include <objbase.h>
#include <wchar.h>
#include <stdio.h>
#include <stdarg.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(linker, "/EXPORT:os2i_shim_init=_os2i_shim_init@4")

typedef LONG NTSTATUS_T;
#define ST_ACCESS_DENIED        ((NTSTATUS_T)0xC0000022L)
#define ST_PRIVILEGE_NOT_HELD   ((NTSTATUS_T)0xC0000061L)
#define ST_OBJECT_NAME_NOT_FOUND ((NTSTATUS_T)0xC0000034L)
#define ST_BAD_NETWORK_PATH     ((NTSTATUS_T)0xC00000BEL)
#define NT_OK(s) ((s) >= 0)

static OS2I_CONF g_conf;
static HMODULE g_self;
static HANDLE g_log = INVALID_HANDLE_VALUE;
static HANDLE g_job;
static DWORD g_tls = TLS_OUT_OF_INDEXES;
static CRITICAL_SECTION g_logcs;
static WCHAR g_exe[MAX_PATH];
static DWORD g_session;
static volatile LONG g_ready;

/* ------------------------------------------------------------------------------------ log */

static int in_guard(void) { return g_tls != TLS_OUT_OF_INDEXES && TlsGetValue(g_tls) != NULL; }
static void set_guard(int on) { if (g_tls != TLS_OUT_OF_INDEXES) TlsSetValue(g_tls, on ? (LPVOID)1 : NULL); }

void slog(const char *fmt, ...)
{
    char buf[2048];
    int n;
    SYSTEMTIME st;
    va_list ap;
    DWORD wr;
    if (g_log == INVALID_HANDLE_VALUE) return;
    GetLocalTime(&st);
    n = _snprintf(buf, sizeof buf, "%02d:%02d:%02d.%03d %5lu %-24S ", st.wHour, st.wMinute, st.wSecond,
                  st.wMilliseconds, GetCurrentProcessId(), g_exe);
    if (n < 0) n = 0;
    va_start(ap, fmt);
    n += _vsnprintf(buf + n, sizeof buf - n - 3, fmt, ap);
    va_end(ap);
    if (n < 0 || n > (int)sizeof buf - 3) n = sizeof buf - 3;
    buf[n++] = '\r';
    buf[n++] = '\n';
    set_guard(1);
    EnterCriticalSection(&g_logcs);
    WriteFile(g_log, buf, n, &wr, NULL);
    LeaveCriticalSection(&g_logcs);
    set_guard(0);
}

/* ---------------------------------------------------------------------------- hook engine */

static BYTE *g_pool;
static int g_pool_used;

static BYTE *follow_stubs(BYTE *p)
{
    int k;
    /* only import-thunk style stubs (jmp [imm32]); a jmp rel32 at the start may be one of our own hooks */
    for (k = 0; k < 4 && p; k++) {
        if (p[0] == 0xFF && p[1] == 0x25) p = **(BYTE ***)(p + 2);
        else break;
    }
    return p;
}

/* returns 1 hooked, 0 export missing, -1 unknown prologue */
static int hook_at(BYTE *p, void *hook, void **orig)
{
    int n = 0, full = 0;
    BYTE *t;
    DWORD old;
    p = follow_stubs(p);
    if (p[0] == 0xB8 && p[5] == 0xBA && p[10] == 0xFF && p[11] == 0xD2 && p[12] == 0xC2) { n = 15; full = 1; } /* WOW64 ntdll syscall stub */
    else if (p[0] == 0xB8 && p[5] == 0xBA && p[10] == 0xFF && p[11] == 0xD2 && p[12] == 0xC3) { n = 13; full = 1; }
    else if (p[0] == 0x8B && p[1] == 0xFF && p[2] == 0x55 && p[3] == 0x8B && p[4] == 0xEC) n = 5;  /* mov edi,edi; push ebp; mov ebp,esp */
    else if (p[0] == 0x6A && p[2] == 0x68) n = 7;                                                  /* push imm8; push imm32 */
    else if (p[0] == 0x68) n = 5;                                                                  /* push imm32 */
    else return -1;
    if (g_pool_used + n + 8 > 65536) return -1;
    t = g_pool + g_pool_used;
    g_pool_used += (n + 5 + 15) & ~15;
    memcpy(t, p, n);
    if (!full) {
        t[n] = 0xE9;
        *(INT32 *)(t + n + 1) = (INT32)((p + n) - (t + n + 5));
    }
    *orig = t;
    if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) return -1;
    p[0] = 0xE9;
    *(INT32 *)(p + 1) = (INT32)((BYTE *)hook - (p + 5));
    VirtualProtect(p, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
    return 1;
}

typedef struct {
    const char *mod;
    const char *name;
    void *hook;
    void **orig;
    int critical;   /* 1: init fails if this can't be hooked while the module is loaded */
    int state;      /* 0 pending, 1 hooked, 2 missing export, -1 failed */
} HOOK;

/* --------------------------------------------------------------------- path rewriting */

static int wprefix_ci(const WCHAR *s, int slen, const WCHAR *upfx)
{
    int i, n = (int)wcslen(upfx);
    if (slen < n) return 0;
    for (i = 0; i < n; i++) {
        WCHAR c = s[i];
        if (c == L'/') c = L'\\';
        if (c >= L'a' && c <= L'z') c -= 32;
        else if (c > 127) c = (WCHAR)(ULONG_PTR)CharUpperW((LPWSTR)(ULONG_PTR)c);
        if (c != upfx[i]) return 0;
    }
    /* whole component: "C:\PROGRAM FILES\TWC" must not match "C:\PROGRAM FILES\TWCX" */
    return slen == n || s[n] == L'\\' || s[n] == L'/' || upfx[n - 1] == L'\\';
}

enum { RW_NONE, RW_REWRITTEN, RW_DENY_WRITE, RW_DENY_NET };

typedef struct {
    OBJECT_ATTRIBUTES oa;
    UNICODE_STRING us;
    WCHAR buf[2048];
} RW;

/* Opt-in shm_suffix: the TwcLibTsiiPipeline named pipe (pipeline I2jRpcSvr server, libtsii-jr client). */
static int twc_pipe_name(const UNICODE_STRING *name, HANDLE root)
{
    static const WCHAR *p[] = {
        L"\\??\\PIPE\\TwcLibTsiiPipeline",
        L"\\DEVICE\\NAMEDPIPE\\TwcLibTsiiPipeline",
        L"\\PIPE\\TwcLibTsiiPipeline",
        L"PIPE\\TwcLibTsiiPipeline"
    };
    const WCHAR *s = name->Buffer;
    int len = name->Length / 2, i;
    if (root) return len == 18 && wprefix_ci(s, len, L"TwcLibTsiiPipeline");
    for (i = 0; i < (int)(sizeof p / sizeof p[0]); i++) {
        int n = (int)wcslen(p[i]);
        if (len == n && wprefix_ci(s, len, p[i])) return 1;
    }
    return 0;
}

/* name: NT path (\??\C:\...).  write: the open could modify. */
static int rewrite_name(const UNICODE_STRING *name, HANDLE root, int write, RW *rw, const OBJECT_ATTRIBUTES *src)
{
    const WCHAR *s;
    int len, i, best = -1, bestlen = 0, off = 0;
    const WCHAR *dos;
    int doslen;
    if (!name || !name->Buffer) return RW_NONE;
    if (g_conf.shm_suffix[0] && twc_pipe_name(name, root)) {
        len = name->Length / 2;
        {
            int sl = (int)wcslen(g_conf.shm_suffix);
            if (len + sl >= (int)(sizeof rw->buf / 2)) return RW_NONE;
            memcpy(rw->buf, name->Buffer, len * 2);
            memcpy(rw->buf + len, g_conf.shm_suffix, sl * 2);
            rw->us.Buffer = rw->buf;
            rw->us.Length = (USHORT)((len + sl) * 2);
            rw->us.MaximumLength = rw->us.Length;
            rw->oa = *src;
            rw->oa.ObjectName = &rw->us;
            return RW_REWRITTEN;
        }
    }
    if (root) return RW_NONE;
    s = name->Buffer;
    len = name->Length / 2;
    if (wprefix_ci(s, len, L"\\??\\UNC\\") || wprefix_ci(s, len, L"\\DEVICE\\MUP\\") ||
        wprefix_ci(s, len, L"\\??\\GLOBALROOT\\DEVICE\\MUP") || wprefix_ci(s, len, L"\\DEVICE\\LANMANREDIRECTOR"))
        return RW_DENY_NET;
    if (wprefix_ci(s, len, L"\\??\\")) off = 4;
    else return RW_NONE;
    dos = s + off;
    doslen = len - off;
    for (i = 0; i < g_conf.n_redirect; i++) {
        int n = (int)wcslen(g_conf.redirect[i].src);
        if (n > bestlen && wprefix_ci(dos, doslen, g_conf.redirect[i].src)) { best = i; bestlen = n; }
    }
    if (best >= 0) {
        const WCHAR *dst = g_conf.redirect[best].dst;
        int dl = (int)wcslen(dst), rest = doslen - bestlen;
        if (4 + dl + rest >= (int)(sizeof rw->buf / 2)) return RW_NONE;
        memcpy(rw->buf, L"\\??\\", 8);
        memcpy(rw->buf + 4, dst, dl * 2);
        memcpy(rw->buf + 4 + dl, dos + bestlen, rest * 2);
        rw->us.Buffer = rw->buf;
        rw->us.Length = (USHORT)((4 + dl + rest) * 2);
        rw->us.MaximumLength = rw->us.Length;
        dos = rw->buf + 4;
        doslen = dl + rest;
    }
    if (write) {
        for (i = 0; i < g_conf.n_protect; i++)
            if (wprefix_ci(dos, doslen, g_conf.protect[i])) return RW_DENY_WRITE;
    }
    if (best < 0) return RW_NONE;
    rw->oa = *src;
    rw->oa.ObjectName = &rw->us;
    return RW_REWRITTEN;
}

#define FILE_WRITE_BITS (FILE_WRITE_DATA | FILE_APPEND_DATA | FILE_WRITE_EA | FILE_WRITE_ATTRIBUTES | DELETE | \
                         WRITE_DAC | WRITE_OWNER | GENERIC_WRITE | GENERIC_ALL | MAXIMUM_ALLOWED)

static void log_us(const char *what, const UNICODE_STRING *u)
{
    if (u && u->Buffer) slog("%s %.*S", what, u->Length / 2, u->Buffer);
}

/* --------------------------------------------------------------------- ntdll: files */

typedef NTSTATUS_T(NTAPI *NtCreateFile_t)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PIO_STATUS_BLOCK, PLARGE_INTEGER,
                                          ULONG, ULONG, ULONG, ULONG, PVOID, ULONG);
static NtCreateFile_t O_NtCreateFile;
static NTSTATUS_T NTAPI H_NtCreateFile(PHANDLE h, ACCESS_MASK acc, POBJECT_ATTRIBUTES oa, PIO_STATUS_BLOCK io,
                                       PLARGE_INTEGER al, ULONG fa, ULONG sh, ULONG disp, ULONG opt, PVOID ea, ULONG eal)
{
    RW rw;
    int r, write;
    if (in_guard() || !oa) return O_NtCreateFile(h, acc, oa, io, al, fa, sh, disp, opt, ea, eal);
    write = (acc & FILE_WRITE_BITS) || disp != FILE_OPEN || (opt & FILE_DELETE_ON_CLOSE);
    r = rewrite_name(oa->ObjectName, oa->RootDirectory, write, &rw, oa);
    if (r == RW_DENY_WRITE && !(acc & FILE_WRITE_BITS & ~MAXIMUM_ALLOWED) && (disp == FILE_OPEN || disp == FILE_OPEN_IF) &&
        !(opt & FILE_DELETE_ON_CLOSE)) {
        /* a read open of a protected file that only asked for MAXIMUM_ALLOWED or OPEN_IF: open it read-only, never create */
        if (acc & MAXIMUM_ALLOWED) acc = (acc & ~MAXIMUM_ALLOWED) | FILE_GENERIC_READ;
        disp = FILE_OPEN;
        r = rewrite_name(oa->ObjectName, oa->RootDirectory, 0, &rw, oa);
    }
    if (r == RW_DENY_WRITE) { log_us("DENY write (protected):", oa->ObjectName); return ST_ACCESS_DENIED; }
    if (r == RW_DENY_NET) { log_us("DENY network path:", oa->ObjectName); return ST_BAD_NETWORK_PATH; }
    if (r == RW_REWRITTEN && g_conf.verbose) { log_us("redirect", oa->ObjectName); }
    return O_NtCreateFile(h, acc, r == RW_REWRITTEN ? &rw.oa : oa, io, al, fa, sh, disp, opt, ea, eal);
}

typedef NTSTATUS_T(NTAPI *NtOpenFile_t)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PIO_STATUS_BLOCK, ULONG, ULONG);
static NtOpenFile_t O_NtOpenFile;
static NTSTATUS_T NTAPI H_NtOpenFile(PHANDLE h, ACCESS_MASK acc, POBJECT_ATTRIBUTES oa, PIO_STATUS_BLOCK io, ULONG sh, ULONG opt)
{
    RW rw;
    int r;
    if (in_guard() || !oa) return O_NtOpenFile(h, acc, oa, io, sh, opt);
    if ((acc & MAXIMUM_ALLOWED) && !(opt & FILE_DELETE_ON_CLOSE)) {
        r = rewrite_name(oa->ObjectName, oa->RootDirectory, 1, &rw, oa);
        if (r == RW_DENY_WRITE) acc = (acc & ~MAXIMUM_ALLOWED) | FILE_GENERIC_READ;
    }
    r = rewrite_name(oa->ObjectName, oa->RootDirectory, (acc & FILE_WRITE_BITS) || (opt & FILE_DELETE_ON_CLOSE), &rw, oa);
    if (r == RW_DENY_WRITE) { log_us("DENY write (protected):", oa->ObjectName); return ST_ACCESS_DENIED; }
    if (r == RW_DENY_NET) { log_us("DENY network path:", oa->ObjectName); return ST_BAD_NETWORK_PATH; }
    return O_NtOpenFile(h, acc, r == RW_REWRITTEN ? &rw.oa : oa, io, sh, opt);
}

typedef NTSTATUS_T(NTAPI *NtQAF_t)(POBJECT_ATTRIBUTES, PVOID);
static NtQAF_t O_NtQueryAttributesFile, O_NtQueryFullAttributesFile;
static NTSTATUS_T NTAPI H_NtQueryAttributesFile(POBJECT_ATTRIBUTES oa, PVOID out)
{
    RW rw;
    int r;
    if (in_guard() || !oa) return O_NtQueryAttributesFile(oa, out);
    r = rewrite_name(oa->ObjectName, oa->RootDirectory, 0, &rw, oa);
    if (r == RW_DENY_NET) return ST_BAD_NETWORK_PATH;
    return O_NtQueryAttributesFile(r == RW_REWRITTEN ? &rw.oa : oa, out);
}
static NTSTATUS_T NTAPI H_NtQueryFullAttributesFile(POBJECT_ATTRIBUTES oa, PVOID out)
{
    RW rw;
    int r;
    if (in_guard() || !oa) return O_NtQueryFullAttributesFile(oa, out);
    r = rewrite_name(oa->ObjectName, oa->RootDirectory, 0, &rw, oa);
    if (r == RW_DENY_NET) return ST_BAD_NETWORK_PATH;
    return O_NtQueryFullAttributesFile(r == RW_REWRITTEN ? &rw.oa : oa, out);
}

typedef NTSTATUS_T(NTAPI *NtDeleteFile_t)(POBJECT_ATTRIBUTES);
static NtDeleteFile_t O_NtDeleteFile;
static NTSTATUS_T NTAPI H_NtDeleteFile(POBJECT_ATTRIBUTES oa)
{
    RW rw;
    int r;
    if (!oa) return O_NtDeleteFile(oa);
    r = rewrite_name(oa->ObjectName, oa->RootDirectory, 1, &rw, oa);
    if (r == RW_DENY_WRITE) { log_us("DENY delete (protected):", oa->ObjectName); return ST_ACCESS_DENIED; }
    if (r == RW_DENY_NET) return ST_BAD_NETWORK_PATH;
    return O_NtDeleteFile(r == RW_REWRITTEN ? &rw.oa : oa);
}

typedef NTSTATUS_T(NTAPI *NtSetInformationFile_t)(HANDLE, PIO_STATUS_BLOCK, PVOID, ULONG, ULONG);
static NtSetInformationFile_t O_NtSetInformationFile;
static NTSTATUS_T NTAPI H_NtSetInformationFile(HANDLE h, PIO_STATUS_BLOCK io, PVOID info, ULONG len, ULONG cls)
{
    /* FILE_RENAME_INFORMATION / FILE_LINK_INFORMATION (+Ex): ULONG flags; HANDLE root; ULONG len; WCHAR name[] */
    if ((cls == 10 || cls == 11 || cls == 65 || cls == 72) && info && len >= 12 && !in_guard()) {
        BYTE *b = (BYTE *)info;
        HANDLE root = *(HANDLE *)(b + 4);
        ULONG nl = *(ULONG *)(b + 8);
        UNICODE_STRING u;
        OBJECT_ATTRIBUTES dummy;
        RW rw;
        int r;
        if (nl > len - 12) nl = len - 12;
        u.Buffer = (PWSTR)(b + 12);
        u.Length = u.MaximumLength = (USHORT)nl;
        InitializeObjectAttributes(&dummy, &u, 0, root, NULL);
        r = rewrite_name(&u, root, 1, &rw, &dummy);
        if (r == RW_DENY_WRITE) { log_us("DENY rename/link target (protected):", &u); return ST_ACCESS_DENIED; }
        if (r == RW_DENY_NET) return ST_BAD_NETWORK_PATH;
        if (r == RW_REWRITTEN) {
            ULONG nlen = 12 + rw.us.Length + 2;
            BYTE *nb = (BYTE *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, nlen);
            NTSTATUS_T st;
            if (!nb) return ST_ACCESS_DENIED;
            memcpy(nb, b, 8);
            *(ULONG *)(nb + 8) = rw.us.Length;
            memcpy(nb + 12, rw.us.Buffer, rw.us.Length);
            st = O_NtSetInformationFile(h, io, nb, nlen, cls);
            HeapFree(GetProcessHeap(), 0, nb);
            return st;
        }
    }
    return O_NtSetInformationFile(h, io, info, len, cls);
}

/* ------------------------------------------------------------------ ntdll: registry */

typedef NTSTATUS_T(NTAPI *NtOpenKey_t)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES);
static NtOpenKey_t P_NtOpenKey;
#define KEY_WRITE_BITS (KEY_SET_VALUE | KEY_CREATE_SUB_KEY | KEY_CREATE_LINK | DELETE | WRITE_DAC | WRITE_OWNER | \
                        GENERIC_WRITE | GENERIC_ALL | MAXIMUM_ALLOWED)
static volatile LONG g_reglog;

typedef NTSTATUS_T(NTAPI *NtCreateKey_t)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, ULONG, PUNICODE_STRING, ULONG, PULONG);
static NtCreateKey_t O_NtCreateKey;
static NTSTATUS_T NTAPI H_NtCreateKey(PHANDLE h, ACCESS_MASK acc, POBJECT_ATTRIBUTES oa, ULONG ti, PUNICODE_STRING cls,
                                      ULONG opt, PULONG disp)
{
    NTSTATUS_T st;
    ACCESS_MASK ra = acc & ~KEY_WRITE_BITS;
    if (acc & (MAXIMUM_ALLOWED | GENERIC_ALL)) ra |= KEY_READ;
    if (!ra) ra = KEY_READ;
    st = P_NtOpenKey(h, ra, oa);
    if (NT_OK(st)) {
        if (disp) *disp = REG_OPENED_EXISTING_KEY;
        return st;
    }
    if (st == ST_OBJECT_NAME_NOT_FOUND) {
        if (InterlockedIncrement(&g_reglog) < 200 && oa) log_us("DENY registry key create:", oa->ObjectName);
        return ST_ACCESS_DENIED;
    }
    return st;
}
typedef NTSTATUS_T(NTAPI *NtCreateKeyTransacted_t)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, ULONG, PUNICODE_STRING, ULONG, HANDLE, PULONG);
static NtCreateKeyTransacted_t O_NtCreateKeyTransacted;
static NTSTATUS_T NTAPI H_NtCreateKeyTransacted(PHANDLE h, ACCESS_MASK a, POBJECT_ATTRIBUTES oa, ULONG ti, PUNICODE_STRING c, ULONG o, HANDLE t, PULONG d)
{
    if (oa) log_us("DENY registry transacted create:", oa->ObjectName);
    return ST_ACCESS_DENIED;
}
typedef NTSTATUS_T(NTAPI *NtSetValueKey_t)(HANDLE, PUNICODE_STRING, ULONG, ULONG, PVOID, ULONG);
static NtSetValueKey_t O_NtSetValueKey;
static NTSTATUS_T NTAPI H_NtSetValueKey(HANDLE h, PUNICODE_STRING n, ULONG ti, ULONG ty, PVOID d, ULONG ds)
{
    if (InterlockedIncrement(&g_reglog) < 200) log_us("DENY registry set value:", n);
    return ST_ACCESS_DENIED;
}
typedef NTSTATUS_T(NTAPI *NtDeleteKey_t)(HANDLE);
static NtDeleteKey_t O_NtDeleteKey;
static NTSTATUS_T NTAPI H_NtDeleteKey(HANDLE h) { slog("DENY registry delete key"); return ST_ACCESS_DENIED; }
typedef NTSTATUS_T(NTAPI *NtDeleteValueKey_t)(HANDLE, PUNICODE_STRING);
static NtDeleteValueKey_t O_NtDeleteValueKey;
static NTSTATUS_T NTAPI H_NtDeleteValueKey(HANDLE h, PUNICODE_STRING n) { log_us("DENY registry delete value:", n); return ST_ACCESS_DENIED; }
typedef NTSTATUS_T(NTAPI *NtRenameKey_t)(HANDLE, PUNICODE_STRING);
static NtRenameKey_t O_NtRenameKey;
static NTSTATUS_T NTAPI H_NtRenameKey(HANDLE h, PUNICODE_STRING n) { log_us("DENY registry rename:", n); return ST_ACCESS_DENIED; }

/* --------------------------------------------------- ntdll: time, power, drivers, sysinfo */

typedef NTSTATUS_T(NTAPI *NtSetSystemTime_t)(PLARGE_INTEGER, PLARGE_INTEGER);
static NtSetSystemTime_t O_NtSetSystemTime;
static NTSTATUS_T NTAPI H_NtSetSystemTime(PLARGE_INTEGER n, PLARGE_INTEGER p)
{
    if (!n) return O_NtSetSystemTime(n, p);
    slog("DENY set system time");
    return ST_PRIVILEGE_NOT_HELD;
}
typedef NTSTATUS_T(NTAPI *NtSetSystemInformation_t)(ULONG, PVOID, ULONG);
static NtSetSystemInformation_t O_NtSetSystemInformation;
static NTSTATUS_T NTAPI H_NtSetSystemInformation(ULONG cls, PVOID p, ULONG l)
{
    slog("DENY NtSetSystemInformation class %lu", cls);
    return ST_PRIVILEGE_NOT_HELD;
}
typedef NTSTATUS_T(NTAPI *Nt1_t)(ULONG);
typedef NTSTATUS_T(NTAPI *Nt3_t)(ULONG, ULONG, ULONG);
typedef NTSTATUS_T(NTAPI *Nt4_t)(ULONG, ULONG, ULONG, ULONG);
static Nt1_t O_NtShutdownSystem;
static Nt4_t O_NtInitiatePowerAction;
static Nt3_t O_NtSetSystemPowerState;
static NTSTATUS_T NTAPI H_NtShutdownSystem(ULONG a) { slog("DENY NtShutdownSystem(%lu)", a); return ST_PRIVILEGE_NOT_HELD; }
static NTSTATUS_T NTAPI H_NtInitiatePowerAction(ULONG a, ULONG b, ULONG c, ULONG d) { slog("DENY NtInitiatePowerAction"); return ST_PRIVILEGE_NOT_HELD; }
static NTSTATUS_T NTAPI H_NtSetSystemPowerState(ULONG a, ULONG b, ULONG c) { slog("DENY NtSetSystemPowerState"); return ST_PRIVILEGE_NOT_HELD; }
typedef NTSTATUS_T(NTAPI *NtLoadDriver_t)(PUNICODE_STRING);
static NtLoadDriver_t O_NtLoadDriver;
static NTSTATUS_T NTAPI H_NtLoadDriver(PUNICODE_STRING n) { log_us("DENY NtLoadDriver", n); return ST_PRIVILEGE_NOT_HELD; }

/* ------------------------------------------------------------- ntdll: other processes */

typedef NTSTATUS_T(NTAPI *NtOpenProcess_t)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, CLIENT_ID *);
static NtOpenProcess_t O_NtOpenProcess;
#define PROC_DANGER (PROCESS_TERMINATE | PROCESS_CREATE_THREAD | PROCESS_SET_SESSIONID | PROCESS_VM_OPERATION | \
                     PROCESS_VM_WRITE | PROCESS_DUP_HANDLE | PROCESS_CREATE_PROCESS | PROCESS_SET_QUOTA | \
                     PROCESS_SET_INFORMATION | PROCESS_SUSPEND_RESUME | WRITE_DAC | WRITE_OWNER | DELETE | \
                     GENERIC_WRITE | GENERIC_ALL | MAXIMUM_ALLOWED)
static NTSTATUS_T NTAPI H_NtOpenProcess(PHANDLE h, ACCESS_MASK acc, POBJECT_ATTRIBUTES oa, CLIENT_ID *cid)
{
    if (cid && (acc & PROC_DANGER) && (DWORD)(ULONG_PTR)cid->UniqueProcess != GetCurrentProcessId()) {
        HANDLE q = NULL;
        OBJECT_ATTRIBUTES qa;
        BOOL in = FALSE;
        InitializeObjectAttributes(&qa, NULL, 0, NULL, NULL);
        if (NT_OK(O_NtOpenProcess(&q, PROCESS_QUERY_LIMITED_INFORMATION, &qa, cid))) {
            if (!g_job || !IsProcessInJob(q, g_job, &in)) in = FALSE;
            CloseHandle(q);
        }
        if (!in) {
            ACCESS_MASK na = acc & ~PROC_DANGER;
            if (acc & (MAXIMUM_ALLOWED | GENERIC_ALL)) na |= PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | SYNCHRONIZE;
            if (!na) na = PROCESS_QUERY_LIMITED_INFORMATION;
            if (acc & (PROCESS_TERMINATE | PROCESS_CREATE_THREAD | PROCESS_VM_WRITE | PROCESS_SUSPEND_RESUME))
                slog("STRIP rights 0x%08lx on pid %lu (not in this run's job)", acc & PROC_DANGER, (DWORD)(ULONG_PTR)cid->UniqueProcess);
            acc = na;
        }
    }
    return O_NtOpenProcess(h, acc, oa, cid);
}

/* ---------------------------------------- ntdll: Global\ sections fall back to Local\ */

static int sub_ci(const WCHAR *s, int len, const WCHAR *needle)
{
    int i, k, n = (int)wcslen(needle);
    for (i = 0; i + n <= len; i++) {
        for (k = 0; k < n; k++) {
            WCHAR a = s[i + k], b = needle[k];
            if (a == L'/') a = L'\\';
            if (a >= L'a' && a <= L'z') a -= 32;
            if (a != b) break;
        }
        if (k == n) return 1;
    }
    return 0;
}

static int global_to_local(POBJECT_ATTRIBUTES oa, RW *rw)
{
    const UNICODE_STRING *n;
    int len, total;
    if (!oa || !(n = oa->ObjectName) || !n->Buffer) return 0;
    len = n->Length / 2;
    if (oa->RootDirectory && wprefix_ci(n->Buffer, len, L"GLOBAL\\")) {
        int rest = len - 7;
        if (6 + rest >= (int)(sizeof rw->buf / 2)) return 0;
        memcpy(rw->buf, L"Local\\", 12);
        memcpy(rw->buf + 6, n->Buffer + 7, rest * 2);
        total = 6 + rest;
    } else if (!oa->RootDirectory && wprefix_ci(n->Buffer, len, L"\\BASENAMEDOBJECTS\\")) {
        WCHAR pre[64];
        int pl, rest = len - 18;
        pl = wsprintfW(pre, L"\\Sessions\\%lu\\BaseNamedObjects\\", g_session);
        if (pl + rest >= (int)(sizeof rw->buf / 2)) return 0;
        memcpy(rw->buf, pre, pl * 2);
        memcpy(rw->buf + pl, n->Buffer + 18, rest * 2);
        total = pl + rest;
    } else
        return 0;
    /* opt-in: keep this run's TwcShm control/frame sections apart from another run's Local\ ones */
    if (g_conf.shm_suffix[0] && sub_ci(rw->buf, total, L"TWCSHM")) {
        int sl = (int)wcslen(g_conf.shm_suffix);
        if (total + sl < (int)(sizeof rw->buf / 2)) {
            memcpy(rw->buf + total, g_conf.shm_suffix, sl * 2);
            total += sl;
        }
    }
    rw->buf[total] = 0;
    rw->us.Length = (USHORT)(total * 2);
    rw->us.Buffer = rw->buf;
    rw->us.MaximumLength = rw->us.Length;
    rw->oa = *oa;
    rw->oa.ObjectName = &rw->us;
    return 1;
}

typedef NTSTATUS_T(NTAPI *NtCreateSection_t)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PLARGE_INTEGER, ULONG, ULONG, HANDLE);
static NtCreateSection_t O_NtCreateSection;
static NTSTATUS_T NTAPI H_NtCreateSection(PHANDLE h, ACCESS_MASK a, POBJECT_ATTRIBUTES oa, PLARGE_INTEGER sz, ULONG pr, ULONG at, HANDLE f)
{
    NTSTATUS_T st = O_NtCreateSection(h, a, oa, sz, pr, at, f);
    RW rw;
    if ((st == ST_ACCESS_DENIED || st == ST_PRIVILEGE_NOT_HELD) && global_to_local(oa, &rw)) {
        st = O_NtCreateSection(h, a, &rw.oa, sz, pr, at, f);
        slog("global section -> session-local: %.*S (0x%08lx)", rw.us.Length / 2, rw.us.Buffer, st);
    }
    return st;
}
typedef NTSTATUS_T(NTAPI *NtOpen3_t)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES);
static NtOpen3_t O_NtOpenSection;
static NTSTATUS_T NTAPI H_NtOpenSection(PHANDLE h, ACCESS_MASK a, POBJECT_ATTRIBUTES oa)
{
    NTSTATUS_T st = O_NtOpenSection(h, a, oa);
    RW rw;
    if (st == ST_OBJECT_NAME_NOT_FOUND && global_to_local(oa, &rw)) {
        NTSTATUS_T s2 = O_NtOpenSection(h, a, &rw.oa);
        if (NT_OK(s2)) { slog("global section opened session-local: %.*S", rw.us.Length / 2, rw.us.Buffer); st = s2; }
    }
    return st;
}

/* Named pipe server create (CreateNamedPipeA/W): opt-in shm_suffix renames TwcLibTsiiPipeline. */
typedef NTSTATUS_T(NTAPI *NtCreateNamedPipeFile_t)(PHANDLE, ULONG, POBJECT_ATTRIBUTES, PIO_STATUS_BLOCK, ULONG, ULONG,
                                                  ULONG, ULONG, ULONG, ULONG, ULONG, ULONG, ULONG, PLARGE_INTEGER);
static NtCreateNamedPipeFile_t O_NtCreateNamedPipeFile;
static NTSTATUS_T NTAPI H_NtCreateNamedPipeFile(PHANDLE h, ULONG acc, POBJECT_ATTRIBUTES oa, PIO_STATUS_BLOCK io,
        ULONG share, ULONG disp, ULONG opt, ULONG ntype, ULONG rmode, ULONG cmode, ULONG maxinst,
        ULONG inq, ULONG outq, PLARGE_INTEGER timeout)
{
    RW rw;
    int r;
    if (in_guard() || !oa) return O_NtCreateNamedPipeFile(h, acc, oa, io, share, disp, opt, ntype, rmode, cmode, maxinst, inq, outq, timeout);
    r = rewrite_name(oa->ObjectName, oa->RootDirectory, 1, &rw, oa);
    if (r == RW_REWRITTEN) slog("pipe name -> %.*S", rw.us.Length / 2, rw.us.Buffer);
    return O_NtCreateNamedPipeFile(h, acc, r == RW_REWRITTEN ? &rw.oa : oa, io, share, disp, opt, ntype, rmode, cmode, maxinst, inq, outq, timeout);
}

/* ----------------------------------------------------------------------- Win32: misc */

typedef BOOL(WINAPI *ISSEW_t)(LPWSTR, LPWSTR, DWORD, BOOL, BOOL, DWORD);
typedef BOOL(WINAPI *ISSEA_t)(LPSTR, LPSTR, DWORD, BOOL, BOOL, DWORD);
typedef DWORD(WINAPI *ISW_t)(LPWSTR, LPWSTR, DWORD, DWORD, DWORD);
typedef DWORD(WINAPI *ISA_t)(LPSTR, LPSTR, DWORD, DWORD, DWORD);
static ISSEW_t O_InitiateSystemShutdownExW;
static ISSEA_t O_InitiateSystemShutdownExA;
static ISW_t O_InitiateShutdownW;
static ISA_t O_InitiateShutdownA;
static BOOL WINAPI H_InitiateSystemShutdownExW(LPWSTR m, LPWSTR msg, DWORD t, BOOL f, BOOL r, DWORD why)
{ slog("DENY InitiateSystemShutdownExW(reboot=%d)", r); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static BOOL WINAPI H_InitiateSystemShutdownExA(LPSTR m, LPSTR msg, DWORD t, BOOL f, BOOL r, DWORD why)
{ slog("DENY InitiateSystemShutdownExA(reboot=%d)", r); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static DWORD WINAPI H_InitiateShutdownW(LPWSTR m, LPWSTR msg, DWORD g, DWORD f, DWORD r) { slog("DENY InitiateShutdownW"); return ERROR_ACCESS_DENIED; }
static DWORD WINAPI H_InitiateShutdownA(LPSTR m, LPSTR msg, DWORD g, DWORD f, DWORD r) { slog("DENY InitiateShutdownA"); return ERROR_ACCESS_DENIED; }
typedef BOOL(WINAPI *EWE_t)(UINT, DWORD);
static EWE_t O_ExitWindowsEx;
static BOOL WINAPI H_ExitWindowsEx(UINT f, DWORD r) { slog("DENY ExitWindowsEx(0x%x)", f); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
typedef BOOL(WINAPI *LWS_t)(void);
static LWS_t O_LockWorkStation;
static BOOL WINAPI H_LockWorkStation(void) { slog("DENY LockWorkStation"); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
typedef BOOLEAN(WINAPI *SSS_t)(BOOLEAN, BOOLEAN, BOOLEAN);
static SSS_t O_SetSuspendState;
static BOOLEAN WINAPI H_SetSuspendState(BOOLEAN a, BOOLEAN b, BOOLEAN c) { slog("DENY SetSuspendState"); return FALSE; }

typedef BOOL(WINAPI *RepEvW_t)(HANDLE, WORD, WORD, DWORD, PSID, WORD, DWORD, LPCWSTR *, LPVOID);
typedef BOOL(WINAPI *RepEvA_t)(HANDLE, WORD, WORD, DWORD, PSID, WORD, DWORD, LPCSTR *, LPVOID);
static RepEvW_t O_ReportEventW;
static RepEvA_t O_ReportEventA;
static BOOL WINAPI H_ReportEventW(HANDLE h, WORD ty, WORD cat, DWORD id, PSID sid, WORD n, DWORD ds, LPCWSTR *s, LPVOID d)
{ slog("event log (not written): type %u id %lu: %S", ty, id, (n && s && s[0]) ? s[0] : L""); return TRUE; }
static BOOL WINAPI H_ReportEventA(HANDLE h, WORD ty, WORD cat, DWORD id, PSID sid, WORD n, DWORD ds, LPCSTR *s, LPVOID d)
{ slog("event log (not written): type %u id %lu: %s", ty, id, (n && s && s[0]) ? s[0] : ""); return TRUE; }

/* service control: every change is refused; queries pass */
typedef BOOL(WINAPI *SvcBool2_t)(SC_HANDLE, DWORD);
typedef BOOL(WINAPI *StartSvcW_t)(SC_HANDLE, DWORD, LPCWSTR *);
typedef BOOL(WINAPI *CtlSvc_t)(SC_HANDLE, DWORD, LPSERVICE_STATUS);
typedef BOOL(WINAPI *CtlSvcEx_t)(SC_HANDLE, DWORD, DWORD, PVOID);
typedef BOOL(WINAPI *ChgCfgW_t)(SC_HANDLE, DWORD, DWORD, DWORD, LPCWSTR, LPCWSTR, LPDWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR);
typedef BOOL(WINAPI *ChgCfg2_t)(SC_HANDLE, DWORD, LPVOID);
typedef SC_HANDLE(WINAPI *CrSvcW_t)(SC_HANDLE, LPCWSTR, LPCWSTR, DWORD, DWORD, DWORD, DWORD, LPCWSTR, LPCWSTR, LPDWORD, LPCWSTR, LPCWSTR, LPCWSTR);
typedef BOOL(WINAPI *DelSvc_t)(SC_HANDLE);
static StartSvcW_t O_StartServiceW, O_StartServiceA;
static CtlSvc_t O_ControlService;
static CtlSvcEx_t O_ControlServiceExW, O_ControlServiceExA;
static ChgCfgW_t O_ChangeServiceConfigW, O_ChangeServiceConfigA;
static ChgCfg2_t O_ChangeServiceConfig2W, O_ChangeServiceConfig2A;
static CrSvcW_t O_CreateServiceW, O_CreateServiceA;
static DelSvc_t O_DeleteService;
static BOOL WINAPI H_StartServiceW(SC_HANDLE h, DWORD n, LPCWSTR *a) { slog("DENY StartService"); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static BOOL WINAPI H_ControlService(SC_HANDLE h, DWORD c, LPSERVICE_STATUS s) { slog("DENY ControlService(%lu)", c); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static BOOL WINAPI H_ControlServiceEx(SC_HANDLE h, DWORD c, DWORD l, PVOID p) { slog("DENY ControlServiceEx(%lu)", c); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static BOOL WINAPI H_ChangeServiceConfig(SC_HANDLE h, DWORD a, DWORD b, DWORD c, LPCWSTR d, LPCWSTR e, LPDWORD f, LPCWSTR g, LPCWSTR i, LPCWSTR j, LPCWSTR k)
{ slog("DENY ChangeServiceConfig"); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static BOOL WINAPI H_ChangeServiceConfig2(SC_HANDLE h, DWORD l, LPVOID p) { slog("DENY ChangeServiceConfig2"); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static SC_HANDLE WINAPI H_CreateService(SC_HANDLE a, LPCWSTR b, LPCWSTR c, DWORD d, DWORD e, DWORD f, DWORD g, LPCWSTR h, LPCWSTR i, LPDWORD j, LPCWSTR k, LPCWSTR l, LPCWSTR m)
{ slog("DENY CreateService"); SetLastError(ERROR_ACCESS_DENIED); return NULL; }
static BOOL WINAPI H_DeleteService(SC_HANDLE h) { slog("DENY DeleteService"); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }

/* ---------------------------------------------------------------------------- network */

static int is_loop4(const struct sockaddr_in *a) { return (ntohl(a->sin_addr.s_addr) >> 24) == 127; }
static int is_mcast4(const struct sockaddr_in *a) { DWORD x = ntohl(a->sin_addr.s_addr); return x >= 0xE0000000 && x <= 0xEFFFFFFF; }
static int is_loop6(const struct sockaddr_in6 *a)
{
    static const BYTE lo[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
    const BYTE *b = a->sin6_addr.s6_addr;
    if (!memcmp(b, lo, 16)) return 1;
    /* ::ffff:127.x.x.x */
    if (!memcmp(b, "\0\0\0\0\0\0\0\0\0\0\xff\xff", 12) && b[12] == 127) return 1;
    return 0;
}

static void fmt_addr(const struct sockaddr *a, int len, char *out, int n)
{
    out[0] = 0;
    if (!a) { lstrcpynA(out, "(null)", n); return; }
    if (a->sa_family == AF_INET && len >= (int)sizeof(struct sockaddr_in)) {
        const struct sockaddr_in *s = (const struct sockaddr_in *)a;
        const BYTE *b = (const BYTE *)&s->sin_addr;
        _snprintf(out, n, "%u.%u.%u.%u:%u", b[0], b[1], b[2], b[3], ntohs(s->sin_port));
    } else if (a->sa_family == AF_INET6 && len >= (int)sizeof(struct sockaddr_in6)) {
        const struct sockaddr_in6 *s = (const struct sockaddr_in6 *)a;
        const BYTE *b = s->sin6_addr.s6_addr;
        int i, k = _snprintf(out, n, "[");
        for (i = 0; i < 16 && k < n - 8; i += 2) k += _snprintf(out + k, n - k, "%x%s", (b[i] << 8) | b[i + 1], i < 14 ? ":" : "");
        _snprintf(out + k, n - k, "]:%u", ntohs(s->sin6_port));
    } else
        _snprintf(out, n, "family %d", a->sa_family);
    out[n - 1] = 0;
}

/* 1: may go there */
static int dest_ok(const struct sockaddr *a, int len)
{
    if (!a) return 1;
    if (a->sa_family == AF_INET && len >= (int)sizeof(struct sockaddr_in)) return is_loop4((const struct sockaddr_in *)a);
    if (a->sa_family == AF_INET6 && len >= (int)sizeof(struct sockaddr_in6)) return is_loop6((const struct sockaddr_in6 *)a);
    if (a->sa_family == AF_UNIX) return 1;
    return 0;
}

typedef int(WSAAPI *setsockopt_t)(SOCKET, int, int, const char *, int);
static setsockopt_t O_setsockopt;
typedef int(WSAAPI *bind_t)(SOCKET, const struct sockaddr *, int);
static bind_t O_bind;

/* An unbound socket would be bound implicitly to 0.0.0.0 / [::] by connect/sendto; bind it to
 * loopback first so that no socket of the run ever has a non-loopback local address. */
static void prebind_loopback(SOCKET s, const struct sockaddr *dest)
{
    struct sockaddr_storage cur;
    int len = sizeof cur;
    WSAPROTOCOL_INFOW pi;
    int pil = sizeof pi;
    if (getsockname(s, (struct sockaddr *)&cur, &len) == 0) return;   /* already bound */
    if (getsockopt(s, SOL_SOCKET, SO_PROTOCOL_INFOW, (char *)&pi, &pil) != 0) return;
    if (pi.iAddressFamily == AF_INET) {
        struct sockaddr_in a;
        ZeroMemory(&a, sizeof a);
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        O_bind(s, (struct sockaddr *)&a, sizeof a);
    } else if (pi.iAddressFamily == AF_INET6) {
        struct sockaddr_in6 a;
        ZeroMemory(&a, sizeof a);
        a.sin6_family = AF_INET6;
        if (dest && dest->sa_family == AF_INET6 && !memcmp(((const struct sockaddr_in6 *)dest)->sin6_addr.s6_addr, "\0\0\0\0\0\0\0\0\0\0\xff\xff", 12)) {
            a.sin6_addr.s6_addr[10] = a.sin6_addr.s6_addr[11] = 0xff;
            a.sin6_addr.s6_addr[12] = 127;
            a.sin6_addr.s6_addr[15] = 1;
        } else
            a.sin6_addr.s6_addr[15] = 1;
        O_bind(s, (struct sockaddr *)&a, sizeof a);
    }
}

/* Shim-side tripwire: create <run dir>\ABORT (the directory of the shim log); the launcher polls it
 * every second and terminates the job (launch.c). */
static void trip_abort(const char *why)
{
    WCHAR p[OS2I_MAX_PATH];
    WCHAR *slash;
    HANDLE h;
    lstrcpynW(p, g_conf.log_path, OS2I_MAX_PATH - 8);
    slash = wcsrchr(p, L'\\');
    if (!slash) return;
    lstrcpyW(slash + 1, L"ABORT");
    h = CreateFileW(p, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD w;
        WriteFile(h, why, lstrlenA(why), &w, NULL);
        CloseHandle(h);
    } else
        slog("TRIPWIRE: could not create %S (error %lu)", p, GetLastError());
}

static void prebind_loopback(SOCKET s, const struct sockaddr *dest);
static void force_mcast_loop(SOCKET s)
{
    prebind_loopback(s, NULL);
    struct in_addr lo;
    DWORD ttl = 1;
    lo.s_addr = htonl(INADDR_LOOPBACK);
    O_setsockopt(s, IPPROTO_IP, IP_MULTICAST_IF, (const char *)&lo, sizeof lo);
    O_setsockopt(s, IPPROTO_IP, IP_MULTICAST_TTL, (const char *)&ttl, sizeof ttl);
}

static volatile LONG g_netlog;
static void deny_net(const char *what, const struct sockaddr *a, int len)
{
    char b[96];
    if (InterlockedIncrement(&g_netlog) > 500) return;
    fmt_addr(a, len, b, sizeof b);
    slog("DENY %s to %s (not loopback)", what, b);
}

static int WSAAPI H_bind(SOCKET s, const struct sockaddr *a, int len)
{
    char b1[96];
    if (a && a->sa_family == AF_INET && len >= (int)sizeof(struct sockaddr_in) && !is_loop4((const struct sockaddr_in *)a)) {
        struct sockaddr_in n = *(const struct sockaddr_in *)a;
        fmt_addr(a, len, b1, sizeof b1);
        n.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        slog("bind %s -> 127.0.0.1:%u", b1, ntohs(n.sin_port));
        return O_bind(s, (struct sockaddr *)&n, sizeof n);
    }
    if (a && a->sa_family == AF_INET6 && len >= (int)sizeof(struct sockaddr_in6) && !is_loop6((const struct sockaddr_in6 *)a)) {
        struct sockaddr_in6 n = *(const struct sockaddr_in6 *)a;
        fmt_addr(a, len, b1, sizeof b1);
        memset(&n.sin6_addr, 0, 16);
        n.sin6_addr.s6_addr[15] = 1;
        n.sin6_scope_id = 0;
        slog("bind %s -> [::1]:%u", b1, ntohs(n.sin6_port));
        return O_bind(s, (struct sockaddr *)&n, sizeof n);
    }
    if (a && a->sa_family != AF_INET && a->sa_family != AF_INET6 && a->sa_family != AF_UNIX) {
        slog("DENY bind family %d", a->sa_family);
        WSASetLastError(WSAEACCES);
        return SOCKET_ERROR;
    }
    if (a && g_conf.verbose) { fmt_addr(a, len, b1, sizeof b1); slog("bind %s", b1); }
    return O_bind(s, a, len);
}

/* backstop below Winsock: an AFD bind with a non-loopback address and a fixed port did not come
 * through the bind() guard (port 0 binds are the implicit ones of clients, which the guards above
 * already pre-bind to loopback). */
typedef NTSTATUS_T(NTAPI *NtDeviceIoControlFile_t)(HANDLE, HANDLE, PVOID, PVOID, PIO_STATUS_BLOCK, ULONG, PVOID, ULONG, PVOID, ULONG);
static NtDeviceIoControlFile_t O_NtDeviceIoControlFile;
static NTSTATUS_T NTAPI H_NtDeviceIoControlFile(HANDLE f, HANDLE ev, PVOID apc, PVOID ctx, PIO_STATUS_BLOCK io, ULONG code,
                                                PVOID in, ULONG inl, PVOID out, ULONG outl)
{
    if (code == 0x12003 /* IOCTL_AFD_BIND */ && in && inl >= 4 + sizeof(struct sockaddr_in)) {
        const struct sockaddr *a = (const struct sockaddr *)((BYTE *)in + 4);
        int bad = 0;
        if (a->sa_family == AF_INET) {
            const struct sockaddr_in *a4 = (const struct sockaddr_in *)a;
            bad = !is_loop4(a4) && a4->sin_port != 0;
        } else if (a->sa_family == AF_INET6 && inl >= 4 + sizeof(struct sockaddr_in6)) {
            const struct sockaddr_in6 *a6 = (const struct sockaddr_in6 *)a;
            bad = !is_loop6(a6) && a6->sin6_port != 0;
        }
        if (bad) {
            char b[96];
            fmt_addr(a, inl - 4, b, sizeof b);
            slog("DENY AFD bind %s (not through the bind guard)", b);
            return ST_ACCESS_DENIED;
        }
    }
    return O_NtDeviceIoControlFile(f, ev, apc, ctx, io, code, in, inl, out, outl);
}
typedef int(WSAAPI *connect_t)(SOCKET, const struct sockaddr *, int);
static connect_t O_connect;
static int WSAAPI H_connect(SOCKET s, const struct sockaddr *a, int len)
{
    if (!dest_ok(a, len)) { deny_net("connect", a, len); WSASetLastError(WSAEACCES); return SOCKET_ERROR; }
    if (a) prebind_loopback(s, a);
    return O_connect(s, a, len);
}
typedef int(WSAAPI *WSAConnect_t)(SOCKET, const struct sockaddr *, int, LPWSABUF, LPWSABUF, LPQOS, LPQOS);
static WSAConnect_t O_WSAConnect;
static int WSAAPI H_WSAConnect(SOCKET s, const struct sockaddr *a, int len, LPWSABUF c, LPWSABUF d, LPQOS q, LPQOS g)
{
    if (!dest_ok(a, len)) { deny_net("WSAConnect", a, len); WSASetLastError(WSAEACCES); return SOCKET_ERROR; }
    if (a) prebind_loopback(s, a);
    return O_WSAConnect(s, a, len, c, d, q, g);
}
typedef int(WSAAPI *sendto_t)(SOCKET, const char *, int, int, const struct sockaddr *, int);
static sendto_t O_sendto;
static int WSAAPI H_sendto(SOCKET s, const char *buf, int n, int f, const struct sockaddr *a, int len)
{
    if (a && a->sa_family == AF_INET && len >= (int)sizeof(struct sockaddr_in) && is_mcast4((const struct sockaddr_in *)a))
        force_mcast_loop(s);
    else if (!dest_ok(a, len)) { deny_net("sendto", a, len); WSASetLastError(WSAEACCES); return SOCKET_ERROR; }
    if (a) prebind_loopback(s, a);
    return O_sendto(s, buf, n, f, a, len);
}
typedef int(WSAAPI *WSASendTo_t)(SOCKET, LPWSABUF, DWORD, LPDWORD, DWORD, const struct sockaddr *, int, LPWSAOVERLAPPED,
                                 LPWSAOVERLAPPED_COMPLETION_ROUTINE);
static WSASendTo_t O_WSASendTo;
static int WSAAPI H_WSASendTo(SOCKET s, LPWSABUF b, DWORD n, LPDWORD sent, DWORD f, const struct sockaddr *a, int len,
                              LPWSAOVERLAPPED o, LPWSAOVERLAPPED_COMPLETION_ROUTINE cr)
{
    if (a && a->sa_family == AF_INET && len >= (int)sizeof(struct sockaddr_in) && is_mcast4((const struct sockaddr_in *)a))
        force_mcast_loop(s);
    else if (!dest_ok(a, len)) { deny_net("WSASendTo", a, len); WSASetLastError(WSAEACCES); return SOCKET_ERROR; }
    if (a) prebind_loopback(s, a);
    return O_WSASendTo(s, b, n, sent, f, a, len, o, cr);
}
typedef int(WSAAPI *WSASendMsg_t)(SOCKET, LPWSAMSG, DWORD, LPDWORD, LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
static WSASendMsg_t O_WSASendMsg, R_WSASendMsgEx;
static int msg_ok(SOCKET s, LPWSAMSG m)
{
    const struct sockaddr *a = m ? m->name : NULL;
    int len = m ? m->namelen : 0;
    if (a && a->sa_family == AF_INET && len >= (int)sizeof(struct sockaddr_in) && is_mcast4((const struct sockaddr_in *)a)) {
        force_mcast_loop(s);
        prebind_loopback(s, a);
        return 1;
    }
    if (!dest_ok(a, len)) { deny_net("WSASendMsg", a, len); return 0; }
    if (a) prebind_loopback(s, a);
    return 1;
}
static int WSAAPI H_WSASendMsg(SOCKET s, LPWSAMSG m, DWORD f, LPDWORD n, LPWSAOVERLAPPED o, LPWSAOVERLAPPED_COMPLETION_ROUTINE cr)
{
    if (!msg_ok(s, m)) { WSASetLastError(WSAEACCES); return SOCKET_ERROR; }
    return O_WSASendMsg(s, m, f, n, o, cr);
}
static int WSAAPI W_WSASendMsgEx(SOCKET s, LPWSAMSG m, DWORD f, LPDWORD n, LPWSAOVERLAPPED o, LPWSAOVERLAPPED_COMPLETION_ROUTINE cr)
{
    if (!msg_ok(s, m)) { WSASetLastError(WSAEACCES); return SOCKET_ERROR; }
    return R_WSASendMsgEx(s, m, f, n, o, cr);
}

static int WSAAPI H_setsockopt(SOCKET s, int lvl, int opt, const char *v, int len)
{
    if (lvl == IPPROTO_IP && (opt == IP_ADD_MEMBERSHIP || opt == IP_DROP_MEMBERSHIP) && v && len >= (int)sizeof(struct ip_mreq)) {
        struct ip_mreq m = *(const struct ip_mreq *)v;
        m.imr_interface.s_addr = htonl(INADDR_LOOPBACK);
        if (opt == IP_ADD_MEMBERSHIP) {
            const BYTE *g = (const BYTE *)&m.imr_multiaddr;
            slog("multicast join %u.%u.%u.%u on 127.0.0.1", g[0], g[1], g[2], g[3]);
        }
        return O_setsockopt(s, lvl, opt, (const char *)&m, sizeof m);
    }
    if (lvl == IPPROTO_IP && (opt == IP_ADD_SOURCE_MEMBERSHIP || opt == IP_DROP_SOURCE_MEMBERSHIP) && v && len >= (int)sizeof(struct ip_mreq_source)) {
        struct ip_mreq_source m = *(const struct ip_mreq_source *)v;
        m.imr_interface.s_addr = htonl(INADDR_LOOPBACK);
        return O_setsockopt(s, lvl, opt, (const char *)&m, sizeof m);
    }
    if (lvl == IPPROTO_IP && opt == IP_MULTICAST_IF && v && len >= 4) {
        DWORD lo = htonl(INADDR_LOOPBACK);
        return O_setsockopt(s, lvl, opt, (const char *)&lo, sizeof lo);
    }
    if (lvl == IPPROTO_IP && opt == IP_MULTICAST_TTL && v && len >= 1) {
        DWORD ttl = len >= 4 ? *(const DWORD *)v : (BYTE)v[0];
        if (ttl > 1) {
            /* tripwire (lead 2026-12-19): a multicast TTL above 1 aborts the whole run; it is still
             * clamped to 1 for the moment until the launcher terminates the job */
            slog("TRIPWIRE: setsockopt IP_MULTICAST_TTL %lu on socket %lu (clamped to 1); aborting the run",
                 ttl, (unsigned long)s);
            trip_abort("multicast TTL > 1");
            ttl = 1;
        }
        return O_setsockopt(s, lvl, opt, (const char *)&ttl, len >= 4 ? 4 : len);
    }
    if (lvl == IPPROTO_IPV6 && (opt == IPV6_ADD_MEMBERSHIP || opt == IPV6_DROP_MEMBERSHIP) && v && len >= (int)sizeof(struct ipv6_mreq)) {
        struct ipv6_mreq m = *(const struct ipv6_mreq *)v;
        m.ipv6mr_interface = 1;   /* Loopback Pseudo-Interface 1 */
        return O_setsockopt(s, lvl, opt, (const char *)&m, sizeof m);
    }
    if (lvl == IPPROTO_IPV6 && opt == IPV6_MULTICAST_IF && v && len >= 4) {
        DWORD one = 1;
        return O_setsockopt(s, lvl, opt, (const char *)&one, sizeof one);
    }
    if (lvl == IPPROTO_IPV6 && opt == IPV6_MULTICAST_HOPS && v && len >= 4) {
        DWORD one = 1;
        return O_setsockopt(s, lvl, opt, (const char *)&one, sizeof one);
    }
    if ((lvl == IPPROTO_IP || lvl == IPPROTO_IPV6) && (opt == MCAST_JOIN_GROUP || opt == MCAST_LEAVE_GROUP ||
        opt == MCAST_JOIN_SOURCE_GROUP || opt == MCAST_LEAVE_SOURCE_GROUP) && v && len >= 4) {
        char tmp[512];
        if (len > (int)sizeof tmp) { WSASetLastError(WSAEINVAL); return SOCKET_ERROR; }
        memcpy(tmp, v, len);
        *(ULONG *)tmp = 1;   /* gr_interface / gsr_interface: loopback */
        return O_setsockopt(s, lvl, opt, tmp, len);
    }
    return O_setsockopt(s, lvl, opt, v, len);
}

typedef BOOL(PASCAL *ConnectEx_t)(SOCKET, const struct sockaddr *, int, PVOID, DWORD, LPDWORD, LPOVERLAPPED);
static ConnectEx_t R_ConnectEx;
static BOOL PASCAL W_ConnectEx(SOCKET s, const struct sockaddr *a, int len, PVOID b, DWORD n, LPDWORD sent, LPOVERLAPPED o)
{
    if (!dest_ok(a, len)) { deny_net("ConnectEx", a, len); WSASetLastError(WSAEACCES); return FALSE; }
    return R_ConnectEx(s, a, len, b, n, sent, o);
}

typedef int(WSAAPI *WSAIoctl_t)(SOCKET, DWORD, LPVOID, DWORD, LPVOID, DWORD, LPDWORD, LPWSAOVERLAPPED, LPWSAOVERLAPPED_COMPLETION_ROUTINE);
static WSAIoctl_t O_WSAIoctl;
static int WSAAPI H_WSAIoctl(SOCKET s, DWORD code, LPVOID in, DWORD inl, LPVOID out, DWORD outl, LPDWORD ret,
                             LPWSAOVERLAPPED o, LPWSAOVERLAPPED_COMPLETION_ROUTINE cr)
{
    int r;
    if (code == SIO_MULTICAST_SCOPE && in && inl >= sizeof(DWORD) && *(const DWORD *)in > 1) {
        /* legacy way to set the multicast TTL: same tripwire as IP_MULTICAST_TTL */
        DWORD one = 1;
        slog("TRIPWIRE: WSAIoctl SIO_MULTICAST_SCOPE %lu on socket %lu (clamped to 1); aborting the run",
             *(const DWORD *)in, (unsigned long)s);
        trip_abort("multicast scope > 1");
        return O_WSAIoctl(s, code, &one, sizeof one, out, outl, ret, o, cr);
    }
    r = O_WSAIoctl(s, code, in, inl, out, outl, ret, o, cr);
    if (r == 0 && code == SIO_GET_EXTENSION_FUNCTION_POINTER && in && inl >= sizeof(GUID) && out && outl >= sizeof(void *)) {
        static const GUID connectex = WSAID_CONNECTEX;
        static const GUID sendmsg = WSAID_WSASENDMSG;
        if (!memcmp(in, &connectex, sizeof(GUID))) {
            if (*(void **)out != (void *)W_ConnectEx) R_ConnectEx = *(ConnectEx_t *)out;
            *(void **)out = (void *)W_ConnectEx;
        } else if (!memcmp(in, &sendmsg, sizeof(GUID))) {
            if (*(void **)out != (void *)W_WSASendMsgEx) R_WSASendMsgEx = *(WSASendMsg_t *)out;
            *(void **)out = (void *)W_WSASendMsgEx;
        }
    }
    return r;
}

/* name resolution: only numeric addresses, localhost, this machine's own name and conf hosts */
static char g_host1[128], g_host2[256];
static int name_ok_a(const char *n)
{
    char l[256];
    int i;
    struct in6_addr a6;
    struct in_addr a4;
    if (!n || !*n) return 1;
    lstrcpynA(l, n, sizeof l);
    for (i = 0; l[i]; i++) if (l[i] >= 'A' && l[i] <= 'Z') l[i] += 32;
    i = lstrlenA(l);
    if (i && l[i - 1] == '.') l[i - 1] = 0;
    if (!lstrcmpA(l, "localhost") || !lstrcmpA(l, g_host1) || !lstrcmpA(l, g_host2)) return 1;
    for (i = 0; i < g_conf.n_host; i++) if (!lstrcmpA(l, g_conf.host_allow[i])) return 1;
    if (inet_pton(AF_INET, l, &a4) == 1 || inet_pton(AF_INET6, l, &a6) == 1) return 1;
    return 0;
}
static int name_ok_w(const WCHAR *n)
{
    char a[256];
    if (!n || !*n) return 1;
    if (!WideCharToMultiByte(CP_UTF8, 0, n, -1, a, sizeof a, NULL, NULL)) return 0;
    return name_ok_a(a);
}
static volatile LONG g_dnslog;
static void deny_name(const char *n)
{
    if (InterlockedIncrement(&g_dnslog) < 300) slog("DENY name lookup '%s'", n ? n : "");
}
static void deny_namew(const WCHAR *n)
{
    if (InterlockedIncrement(&g_dnslog) < 300) slog("DENY name lookup '%S'", n ? n : L"");
}

typedef int(WSAAPI *getaddrinfo_t)(PCSTR, PCSTR, const ADDRINFOA *, PADDRINFOA *);
static getaddrinfo_t O_getaddrinfo;
static int WSAAPI H_getaddrinfo(PCSTR n, PCSTR s, const ADDRINFOA *h, PADDRINFOA *r)
{
    if (!name_ok_a(n)) { deny_name(n); if (r) *r = NULL; WSASetLastError(WSAHOST_NOT_FOUND); return WSAHOST_NOT_FOUND; }
    return O_getaddrinfo(n, s, h, r);
}
typedef int(WSAAPI *GetAddrInfoW_t)(PCWSTR, PCWSTR, const ADDRINFOW *, PADDRINFOW *);
static GetAddrInfoW_t O_GetAddrInfoW;
static int WSAAPI H_GetAddrInfoW(PCWSTR n, PCWSTR s, const ADDRINFOW *h, PADDRINFOW *r)
{
    if (!name_ok_w(n)) { deny_namew(n); if (r) *r = NULL; WSASetLastError(WSAHOST_NOT_FOUND); return WSAHOST_NOT_FOUND; }
    return O_GetAddrInfoW(n, s, h, r);
}
typedef INT(WSAAPI *GetAddrInfoExW_t)(PCWSTR, PCWSTR, DWORD, LPGUID, const ADDRINFOEXW *, PADDRINFOEXW *, struct timeval *,
                                      LPOVERLAPPED, LPLOOKUPSERVICE_COMPLETION_ROUTINE, LPHANDLE);
static GetAddrInfoExW_t O_GetAddrInfoExW;
static INT WSAAPI H_GetAddrInfoExW(PCWSTR n, PCWSTR s, DWORD ns, LPGUID id, const ADDRINFOEXW *h, PADDRINFOEXW *r,
                                   struct timeval *t, LPOVERLAPPED o, LPLOOKUPSERVICE_COMPLETION_ROUTINE cr, LPHANDLE lh)
{
    if (!name_ok_w(n)) { deny_namew(n); if (r) *r = NULL; WSASetLastError(WSAHOST_NOT_FOUND); return WSAHOST_NOT_FOUND; }
    return O_GetAddrInfoExW(n, s, ns, id, h, r, t, o, cr, lh);
}
typedef INT(WSAAPI *GetAddrInfoExA_t)(PCSTR, PCSTR, DWORD, LPGUID, const ADDRINFOEXA *, PADDRINFOEXA *, struct timeval *,
                                      LPOVERLAPPED, LPLOOKUPSERVICE_COMPLETION_ROUTINE, LPHANDLE);
static GetAddrInfoExA_t O_GetAddrInfoExA;
static INT WSAAPI H_GetAddrInfoExA(PCSTR n, PCSTR s, DWORD ns, LPGUID id, const ADDRINFOEXA *h, PADDRINFOEXA *r,
                                   struct timeval *t, LPOVERLAPPED o, LPLOOKUPSERVICE_COMPLETION_ROUTINE cr, LPHANDLE lh)
{
    if (!name_ok_a(n)) { deny_name(n); if (r) *r = NULL; WSASetLastError(WSAHOST_NOT_FOUND); return WSAHOST_NOT_FOUND; }
    return O_GetAddrInfoExA(n, s, ns, id, h, r, t, o, cr, lh);
}
typedef struct hostent *(WSAAPI *gethostbyname_t)(const char *);
static gethostbyname_t O_gethostbyname;
static struct hostent *WSAAPI H_gethostbyname(const char *n)
{
    if (!name_ok_a(n)) { deny_name(n); WSASetLastError(WSAHOST_NOT_FOUND); return NULL; }
    return O_gethostbyname(n);
}
typedef struct hostent *(WSAAPI *gethostbyaddr_t)(const char *, int, int);
static gethostbyaddr_t O_gethostbyaddr;
static struct hostent *WSAAPI H_gethostbyaddr(const char *a, int len, int ty)
{
    if (ty == AF_INET && len >= 4 && (BYTE)a[0] == 127) return O_gethostbyaddr(a, len, ty);
    slog("DENY reverse lookup (gethostbyaddr)");
    WSASetLastError(WSANO_DATA);
    return NULL;
}
typedef int(WSAAPI *getnameinfo_t)(const SOCKADDR *, socklen_t, PCHAR, DWORD, PCHAR, DWORD, INT);
static getnameinfo_t O_getnameinfo;
static int WSAAPI H_getnameinfo(const SOCKADDR *a, socklen_t l, PCHAR h, DWORD hl, PCHAR s, DWORD sl, INT f)
{
    if (h && !dest_ok(a, l)) f |= NI_NUMERICHOST;
    return O_getnameinfo(a, l, h, hl, s, sl, f | NI_NUMERICSERV);
}
typedef INT(WSAAPI *GetNameInfoW_t)(const SOCKADDR *, socklen_t, PWCHAR, DWORD, PWCHAR, DWORD, INT);
static GetNameInfoW_t O_GetNameInfoW;
static INT WSAAPI H_GetNameInfoW(const SOCKADDR *a, socklen_t l, PWCHAR h, DWORD hl, PWCHAR s, DWORD sl, INT f)
{
    if (h && !dest_ok(a, l)) f |= NI_NUMERICHOST;
    return O_GetNameInfoW(a, l, h, hl, s, sl, f | NI_NUMERICSERV);
}
typedef BOOL(WINAPI *WSAConnectByNameW_t)(SOCKET, LPWSTR, LPWSTR, LPDWORD, LPSOCKADDR, LPDWORD, LPSOCKADDR, const struct timeval *, LPWSAOVERLAPPED);
static WSAConnectByNameW_t O_WSAConnectByNameW;
static BOOL WINAPI H_WSAConnectByNameW(SOCKET s, LPWSTR n, LPWSTR sv, LPDWORD a, LPSOCKADDR b, LPDWORD c, LPSOCKADDR d, const struct timeval *t, LPWSAOVERLAPPED o)
{
    slog("DENY WSAConnectByNameW '%S'", n ? n : L"");
    WSASetLastError(WSAEACCES);
    return FALSE;
}
typedef BOOL(WINAPI *WSAConnectByNameA_t)(SOCKET, LPCSTR, LPCSTR, LPDWORD, LPSOCKADDR, LPDWORD, LPSOCKADDR, const struct timeval *, LPWSAOVERLAPPED);
static WSAConnectByNameA_t O_WSAConnectByNameA;
static BOOL WINAPI H_WSAConnectByNameA(SOCKET s, LPCSTR n, LPCSTR sv, LPDWORD a, LPSOCKADDR b, LPDWORD c, LPSOCKADDR d, const struct timeval *t, LPWSAOVERLAPPED o)
{
    slog("DENY WSAConnectByNameA '%s'", n ? n : "");
    WSASetLastError(WSAEACCES);
    return FALSE;
}

/* dnsapi */
typedef LONG(WINAPI *DnsQueryW_t)(PCWSTR, WORD, DWORD, PVOID, PVOID *, PVOID *);
typedef LONG(WINAPI *DnsQueryA_t)(PCSTR, WORD, DWORD, PVOID, PVOID *, PVOID *);
typedef LONG(WINAPI *DnsQueryEx_t)(PVOID, PVOID, PVOID);
static DnsQueryW_t O_DnsQuery_W;
static DnsQueryA_t O_DnsQuery_A, O_DnsQuery_UTF8;
static DnsQueryEx_t O_DnsQueryEx;
static LONG WINAPI H_DnsQuery_W(PCWSTR n, WORD t, DWORD o, PVOID e, PVOID *r, PVOID *x)
{
    if (!name_ok_w(n)) { deny_namew(n); if (r) *r = NULL; return 9003; }
    return O_DnsQuery_W(n, t, o, e, r, x);
}
static LONG WINAPI H_DnsQuery_A(PCSTR n, WORD t, DWORD o, PVOID e, PVOID *r, PVOID *x)
{
    if (!name_ok_a(n)) { deny_name(n); if (r) *r = NULL; return 9003; }
    return O_DnsQuery_A(n, t, o, e, r, x);
}
static LONG WINAPI H_DnsQuery_UTF8(PCSTR n, WORD t, DWORD o, PVOID e, PVOID *r, PVOID *x)
{
    if (!name_ok_a(n)) { deny_name(n); if (r) *r = NULL; return 9003; }
    return O_DnsQuery_UTF8(n, t, o, e, r, x);
}
static LONG WINAPI H_DnsQueryEx(PVOID req, PVOID res, PVOID cancel)
{
    /* DNS_QUERY_REQUEST: ULONG Version; PCWSTR QueryName; ... */
    PCWSTR n = req ? *(PCWSTR *)((BYTE *)req + 4) : NULL;
    if (!name_ok_w(n)) { deny_namew(n); return 9003; }
    return O_DnsQueryEx(req, res, cancel);
}

/* iphlpapi ICMP */
typedef DWORD(WINAPI *IcmpSendEcho_t)(HANDLE, ULONG, LPVOID, WORD, PVOID, LPVOID, DWORD, DWORD);
typedef DWORD(WINAPI *IcmpSendEcho2_t)(HANDLE, HANDLE, PVOID, PVOID, ULONG, LPVOID, WORD, PVOID, LPVOID, DWORD, DWORD);
typedef DWORD(WINAPI *IcmpSendEcho2Ex_t)(HANDLE, HANDLE, PVOID, PVOID, ULONG, ULONG, LPVOID, WORD, PVOID, LPVOID, DWORD, DWORD);
typedef DWORD(WINAPI *Icmp6SendEcho2_t)(HANDLE, HANDLE, PVOID, PVOID, struct sockaddr_in6 *, struct sockaddr_in6 *, LPVOID, WORD, PVOID, LPVOID, DWORD, DWORD);
static IcmpSendEcho_t O_IcmpSendEcho;
static IcmpSendEcho2_t O_IcmpSendEcho2;
static IcmpSendEcho2Ex_t O_IcmpSendEcho2Ex;
static Icmp6SendEcho2_t O_Icmp6SendEcho2;
static int ip4_loop(ULONG a) { return (ntohl(a) >> 24) == 127; }
static DWORD WINAPI H_IcmpSendEcho(HANDLE h, ULONG d, LPVOID a, WORD b, PVOID c, LPVOID e, DWORD f, DWORD g)
{
    if (!ip4_loop(d)) { slog("DENY ICMP echo"); SetLastError(ERROR_ACCESS_DENIED); return 0; }
    return O_IcmpSendEcho(h, d, a, b, c, e, f, g);
}
static DWORD WINAPI H_IcmpSendEcho2(HANDLE h, HANDLE ev, PVOID apc, PVOID ctx, ULONG d, LPVOID a, WORD b, PVOID c, LPVOID e, DWORD f, DWORD g)
{
    if (!ip4_loop(d)) { slog("DENY ICMP echo"); SetLastError(ERROR_ACCESS_DENIED); return 0; }
    return O_IcmpSendEcho2(h, ev, apc, ctx, d, a, b, c, e, f, g);
}
static DWORD WINAPI H_IcmpSendEcho2Ex(HANDLE h, HANDLE ev, PVOID apc, PVOID ctx, ULONG src, ULONG d, LPVOID a, WORD b, PVOID c, LPVOID e, DWORD f, DWORD g)
{
    if (!ip4_loop(d)) { slog("DENY ICMP echo"); SetLastError(ERROR_ACCESS_DENIED); return 0; }
    return O_IcmpSendEcho2Ex(h, ev, apc, ctx, src, d, a, b, c, e, f, g);
}
static DWORD WINAPI H_Icmp6SendEcho2(HANDLE h, HANDLE ev, PVOID apc, PVOID ctx, struct sockaddr_in6 *s, struct sockaddr_in6 *d, LPVOID a, WORD b, PVOID c, LPVOID e, DWORD f, DWORD g)
{
    if (!d || !is_loop6(d)) { slog("DENY ICMPv6 echo"); SetLastError(ERROR_ACCESS_DENIED); return 0; }
    return O_Icmp6SendEcho2(h, ev, apc, ctx, s, d, a, b, c, e, f, g);
}

/* winhttp / wininet: only loopback servers; no proxy auto-detection */
static int server_ok_w(LPCWSTR s)
{
    WCHAR t[260];
    int n;
    if (!s) return 0;
    lstrcpynW(t, s, 260);
    n = lstrlenW(t);
    if (n > 2 && t[0] == L'[' && t[n - 1] == L']') { memmove(t, t + 1, (n - 2) * 2); t[n - 2] = 0; }
    if (!lstrcmpiW(t, L"localhost") || !lstrcmpiW(t, L"::1") || !wcsncmp(t, L"127.", 4)) return 1;
    return 0;
}
static int url_ok_w(LPCWSTR u)
{
    WCHAR h[260];
    const WCHAR *p;
    int i = 0;
    if (!u) return 0;
    p = wcsstr(u, L"://");
    if (!p) return 0;
    p += 3;
    if (*p == L'[') { p++; while (*p && *p != L']' && i < 259) h[i++] = *p++; }
    else while (*p && *p != L':' && *p != L'/' && i < 259) h[i++] = *p++;
    h[i] = 0;
    return server_ok_w(h);
}
typedef PVOID(WINAPI *WinHttpConnect_t)(PVOID, LPCWSTR, WORD, DWORD);
static WinHttpConnect_t O_WinHttpConnect;
static PVOID WINAPI H_WinHttpConnect(PVOID s, LPCWSTR n, WORD p, DWORD r)
{
    if (!server_ok_w(n)) { slog("DENY WinHttpConnect %S:%u", n ? n : L"", p); SetLastError(12029); return NULL; }
    return O_WinHttpConnect(s, n, p, r);
}
typedef BOOL(WINAPI *WinHttpGetProxyForUrl_t)(PVOID, LPCWSTR, PVOID, PVOID);
static WinHttpGetProxyForUrl_t O_WinHttpGetProxyForUrl;
static BOOL WINAPI H_WinHttpGetProxyForUrl(PVOID s, LPCWSTR u, PVOID o, PVOID i)
{ slog("DENY proxy auto-detection for %S", u ? u : L""); SetLastError(12180); return FALSE; }
typedef DWORD(WINAPI *WinHttpGetProxyForUrlEx_t)(PVOID, LPCWSTR, PVOID, DWORD_PTR);
static WinHttpGetProxyForUrlEx_t O_WinHttpGetProxyForUrlEx;
static DWORD WINAPI H_WinHttpGetProxyForUrlEx(PVOID r, LPCWSTR u, PVOID o, DWORD_PTR c)
{ slog("DENY proxy auto-detection (Ex) for %S", u ? u : L""); return 12180; }
typedef PVOID(WINAPI *InternetConnectW_t)(PVOID, LPCWSTR, WORD, LPCWSTR, LPCWSTR, DWORD, DWORD, DWORD_PTR);
typedef PVOID(WINAPI *InternetConnectA_t)(PVOID, LPCSTR, WORD, LPCSTR, LPCSTR, DWORD, DWORD, DWORD_PTR);
typedef PVOID(WINAPI *InternetOpenUrlW_t)(PVOID, LPCWSTR, LPCWSTR, DWORD, DWORD, DWORD_PTR);
typedef PVOID(WINAPI *InternetOpenUrlA_t)(PVOID, LPCSTR, LPCSTR, DWORD, DWORD, DWORD_PTR);
static InternetConnectW_t O_InternetConnectW;
static InternetConnectA_t O_InternetConnectA;
static InternetOpenUrlW_t O_InternetOpenUrlW;
static InternetOpenUrlA_t O_InternetOpenUrlA;
static PVOID WINAPI H_InternetConnectW(PVOID h, LPCWSTR s, WORD p, LPCWSTR u, LPCWSTR pw, DWORD sv, DWORD f, DWORD_PTR c)
{
    if (!server_ok_w(s)) { slog("DENY InternetConnect %S:%u", s ? s : L"", p); SetLastError(12029); return NULL; }
    return O_InternetConnectW(h, s, p, u, pw, sv, f, c);
}
static PVOID WINAPI H_InternetConnectA(PVOID h, LPCSTR s, WORD p, LPCSTR u, LPCSTR pw, DWORD sv, DWORD f, DWORD_PTR c)
{
    WCHAR w[260];
    if (!s || !MultiByteToWideChar(CP_ACP, 0, s, -1, w, 260) || !server_ok_w(w)) { slog("DENY InternetConnect %s:%u", s ? s : "", p); SetLastError(12029); return NULL; }
    return O_InternetConnectA(h, s, p, u, pw, sv, f, c);
}
static PVOID WINAPI H_InternetOpenUrlW(PVOID h, LPCWSTR u, LPCWSTR hd, DWORD l, DWORD f, DWORD_PTR c)
{
    if (!url_ok_w(u)) { slog("DENY InternetOpenUrl %S", u ? u : L""); SetLastError(12029); return NULL; }
    return O_InternetOpenUrlW(h, u, hd, l, f, c);
}
static PVOID WINAPI H_InternetOpenUrlA(PVOID h, LPCSTR u, LPCSTR hd, DWORD l, DWORD f, DWORD_PTR c)
{
    WCHAR w[1024];
    if (!u || !MultiByteToWideChar(CP_ACP, 0, u, -1, w, 1024) || !url_ok_w(w)) { slog("DENY InternetOpenUrl %s", u ? u : ""); SetLastError(12029); return NULL; }
    return O_InternetOpenUrlA(h, u, hd, l, f, c);
}

/* ------------------------------------------------------------------- audio: nothing plays */

static volatile LONG g_audiolog;
static void audio_denied(const char *what)
{
    if (InterlockedIncrement(&g_audiolog) < 100) slog("DENY audio device: %s", what);
}
static const GUID g_audio_clsids[] = {
    /* MMDeviceEnumerator, DirectSound, DirectSound8, DirectSoundCapture, DirectSoundCapture8, XAudio2 2.7,
       DirectShow DSoundRender, DirectShow AudioRender (waveOut), DirectSoundFullDuplex */
    {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}},
    {0x47D4D946, 0x62E8, 0x11CF, {0x93, 0xBC, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}},
    {0x3901CC3F, 0x84B5, 0x4FA4, {0xBA, 0x35, 0xAA, 0x81, 0x72, 0xB8, 0xA0, 0x9B}},
    {0xB0210780, 0x89CD, 0x11D0, {0xAF, 0x08, 0x00, 0xA0, 0xC9, 0x25, 0xCD, 0x16}},
    {0xE4BCAC13, 0x7F99, 0x4908, {0x9A, 0x8E, 0x74, 0xE3, 0xBF, 0x24, 0xB6, 0xE1}},
    {0x5A508685, 0xA254, 0x4FBA, {0x9B, 0x82, 0x9A, 0x24, 0xB0, 0x03, 0x06, 0xAF}},
    {0x79376820, 0x07D0, 0x11CF, {0xA2, 0x4D, 0x00, 0x20, 0xAF, 0xD7, 0x97, 0x67}},
    {0xE30629D1, 0x27E5, 0x11CE, {0x87, 0x5D, 0x00, 0x60, 0x8C, 0xB3, 0x7A, 0x2C}},
    {0xFEA4300C, 0x7959, 0x4147, {0xB2, 0x6A, 0x23, 0x77, 0xB9, 0xE7, 0xA9, 0x1D}},
};
static int audio_clsid(REFCLSID c)
{
    int i;
    if (!c) return 0;
    for (i = 0; i < (int)(sizeof g_audio_clsids / sizeof g_audio_clsids[0]); i++)
        if (!memcmp(c, &g_audio_clsids[i], sizeof(GUID))) return 1;
    return 0;
}
typedef HRESULT(WINAPI *CoCreateInstanceEx_t)(REFCLSID, IUnknown *, DWORD, COSERVERINFO *, DWORD, MULTI_QI *);
typedef HRESULT(WINAPI *CoCreateInstance_t)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
typedef HRESULT(WINAPI *CoGetClassObject_t)(REFCLSID, DWORD, LPVOID, REFIID, LPVOID *);
static CoCreateInstanceEx_t O_CoCreateInstanceEx;
static CoCreateInstance_t O_CoCreateInstance;
static CoGetClassObject_t O_CoGetClassObject;
static HRESULT WINAPI H_CoCreateInstanceEx(REFCLSID c, IUnknown *o, DWORD ctx, COSERVERINFO *si, DWORD n, MULTI_QI *r)
{
    if (audio_clsid(c)) { audio_denied("COM audio class"); return REGDB_E_CLASSNOTREG; }
    if ((si && si->pwszName && si->pwszName[0]) || (ctx & CLSCTX_REMOTE_SERVER && si)) {
        slog("DENY remote COM activation on %S", si && si->pwszName ? si->pwszName : L"?");
        return E_ACCESSDENIED;
    }
    return O_CoCreateInstanceEx(c, o, ctx, si, n, r);
}
static HRESULT WINAPI H_CoCreateInstance(REFCLSID c, LPUNKNOWN o, DWORD ctx, REFIID i, LPVOID *p)
{
    if (audio_clsid(c)) { audio_denied("COM audio class"); if (p) *p = NULL; return REGDB_E_CLASSNOTREG; }
    return O_CoCreateInstance(c, o, ctx, i, p);
}
static HRESULT WINAPI H_CoGetClassObject(REFCLSID c, DWORD ctx, LPVOID si, REFIID i, LPVOID *p)
{
    if (audio_clsid(c)) { audio_denied("COM audio class object"); if (p) *p = NULL; return REGDB_E_CLASSNOTREG; }
    if (si && ((COSERVERINFO *)si)->pwszName && ((COSERVERINFO *)si)->pwszName[0]) {
        slog("DENY remote COM class object on %S", ((COSERVERINFO *)si)->pwszName);
        return E_ACCESSDENIED;
    }
    return O_CoGetClassObject(c, ctx, si, i, p);
}
typedef HRESULT(WINAPI *DSC_t)(LPCGUID, LPVOID *, LPUNKNOWN);
static DSC_t O_DirectSoundCreate, O_DirectSoundCreate8, O_DirectSoundCaptureCreate, O_DirectSoundCaptureCreate8;
static HRESULT WINAPI H_DirectSoundCreate(LPCGUID g, LPVOID *p, LPUNKNOWN u) { audio_denied("DirectSoundCreate"); if (p) *p = NULL; return 0x88780078; /* DSERR_NODRIVER */ }
typedef HRESULT(WINAPI *DSFD_t)(LPCGUID, LPCGUID, LPVOID, LPVOID, HWND, DWORD, LPVOID *, LPVOID *, LPVOID *, LPUNKNOWN);
static DSFD_t O_DirectSoundFullDuplexCreate;
static HRESULT WINAPI H_DirectSoundFullDuplexCreate(LPCGUID a, LPCGUID b, LPVOID c, LPVOID d, HWND e, DWORD f, LPVOID *g, LPVOID *h, LPVOID *i, LPUNKNOWN j)
{ audio_denied("DirectSoundFullDuplexCreate"); return 0x88780078; }
typedef UINT(WINAPI *waveOpen_t)(LPVOID, UINT, LPVOID, DWORD_PTR, DWORD_PTR, DWORD);
static waveOpen_t O_waveOutOpen, O_waveInOpen;
static UINT WINAPI H_waveOutOpen(LPVOID h, UINT id, LPVOID f, DWORD_PTR cb, DWORD_PTR in, DWORD fl) { audio_denied("waveOutOpen"); return 6; /* MMSYSERR_NODRIVER */ }
static UINT WINAPI H_waveInOpen(LPVOID h, UINT id, LPVOID f, DWORD_PTR cb, DWORD_PTR in, DWORD fl) { audio_denied("waveInOpen"); return 6; }
typedef UINT(WINAPI *midiOutOpen_t)(LPVOID, UINT, DWORD_PTR, DWORD_PTR, DWORD);
static midiOutOpen_t O_midiOutOpen;
static UINT WINAPI H_midiOutOpen(LPVOID h, UINT id, DWORD_PTR cb, DWORD_PTR in, DWORD fl) { audio_denied("midiOutOpen"); return 6; }
typedef BOOL(WINAPI *PlaySound_t)(LPCVOID, HMODULE, DWORD);
static PlaySound_t O_PlaySoundW, O_PlaySoundA;
static BOOL WINAPI H_PlaySoundW(LPCVOID s, HMODULE m, DWORD f) { audio_denied("PlaySound"); return FALSE; }
typedef BOOL(WINAPI *sndPlaySound_t)(LPCVOID, UINT);
static sndPlaySound_t O_sndPlaySoundW, O_sndPlaySoundA;
static BOOL WINAPI H_sndPlaySoundW(LPCVOID s, UINT f) { audio_denied("sndPlaySound"); return FALSE; }
typedef DWORD(WINAPI *mciStr_t)(LPCVOID, LPVOID, UINT, HWND);
static mciStr_t O_mciSendStringW, O_mciSendStringA;
static DWORD WINAPI H_mciSendStringW(LPCVOID c, LPVOID r, UINT n, HWND h) { audio_denied("mciSendString"); return 263; }
typedef DWORD(WINAPI *mciCmd_t)(UINT, UINT, DWORD_PTR, DWORD_PTR);
static mciCmd_t O_mciSendCommandW, O_mciSendCommandA;
static DWORD WINAPI H_mciSendCommandW(UINT d, UINT m, DWORD_PTR a, DWORD_PTR b) { audio_denied("mciSendCommand"); return 263; }
typedef BOOL(WINAPI *Beep_t)(DWORD, DWORD);
static Beep_t O_Beep;
static BOOL WINAPI H_Beep(DWORD f, DWORD d) { audio_denied("Beep"); return TRUE; }
typedef BOOL(WINAPI *MessageBeep_t)(UINT);
static MessageBeep_t O_MessageBeep;
static BOOL WINAPI H_MessageBeep(UINT t) { audio_denied("MessageBeep"); return TRUE; }
typedef HRESULT(WINAPI *XAudio2Create_t)(LPVOID *, UINT32, UINT32);
static XAudio2Create_t O_XAudio2Create;
static HRESULT WINAPI H_XAudio2Create(LPVOID *p, UINT32 f, UINT32 pr) { audio_denied("XAudio2Create"); if (p) *p = NULL; return E_FAIL; }
typedef HRESULT(WINAPI *MFCAR_t)(LPVOID, LPVOID *);
static MFCAR_t O_MFCreateAudioRenderer;
static HRESULT WINAPI H_MFCreateAudioRenderer(LPVOID a, LPVOID *p) { audio_denied("MFCreateAudioRenderer"); if (p) *p = NULL; return E_FAIL; }
typedef HRESULT(WINAPI *MFCARA_t)(LPVOID *);
static MFCARA_t O_MFCreateAudioRendererActivate;
static HRESULT WINAPI H_MFCreateAudioRendererActivate(LPVOID *p) { audio_denied("MFCreateAudioRendererActivate"); if (p) *p = NULL; return E_FAIL; }

/* message boxes stay on the invisible desktop; their text goes to the log */
typedef int(WINAPI *MBTW_t)(HWND, LPCWSTR, LPCWSTR, UINT, WORD, DWORD);
typedef int(WINAPI *MBTA_t)(HWND, LPCSTR, LPCSTR, UINT, WORD, DWORD);
static MBTW_t O_MessageBoxTimeoutW;
static MBTA_t O_MessageBoxTimeoutA;
static int WINAPI H_MessageBoxTimeoutW(HWND h, LPCWSTR t, LPCWSTR c, UINT ty, WORD l, DWORD ms)
{
    slog("MESSAGE BOX '%S': %S", c ? c : L"", t ? t : L"");
    return O_MessageBoxTimeoutW(h, t, c, ty, l, ms);
}
static int WINAPI H_MessageBoxTimeoutA(HWND h, LPCSTR t, LPCSTR c, UINT ty, WORD l, DWORD ms)
{
    slog("MESSAGE BOX '%s': %s", c ? c : "", t ? t : "");
    return O_MessageBoxTimeoutA(h, t, c, ty, l, ms);
}

/* ------------------------------------------------------------------ process creation */

static DWORD g_init_rva;
static DWORD g_cp_tls = TLS_OUT_OF_INDEXES;

static int exec_allowed(const WCHAR *img)
{
    WCHAR u[OS2I_MAX_PATH];
    int i;
    lstrcpynW(u, img, OS2I_MAX_PATH);
    for (i = 0; u[i]; i++) if (u[i] == L'/') u[i] = L'\\';
    CharUpperW(u);
    for (i = 0; i < g_conf.n_exec; i++)
        if (wprefix_ci(u, lstrlenW(u), g_conf.exec_allow[i])) return 1;
    return 0;
}

/* DOS path through the redirect table; returns a heap copy or NULL if unchanged */
static WCHAR *redirect_dos(const WCHAR *p)
{
    int i, best = -1, bestlen = 0, len;
    WCHAR *r;
    if (!p) return NULL;
    len = lstrlenW(p);
    for (i = 0; i < g_conf.n_redirect; i++) {
        int n = lstrlenW(g_conf.redirect[i].src);
        if (n > bestlen && wprefix_ci(p, len, g_conf.redirect[i].src)) { best = i; bestlen = n; }
    }
    if (best < 0) return NULL;
    r = (WCHAR *)HeapAlloc(GetProcessHeap(), 0, (lstrlenW(g_conf.redirect[best].dst) + len - bestlen + 1) * 2);
    if (!r) return NULL;
    lstrcpyW(r, g_conf.redirect[best].dst);
    lstrcatW(r, p + bestlen);
    return r;
}

typedef BOOL(WINAPI *CPIW_t)(HANDLE, LPCWSTR, LPWSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID,
                             LPCWSTR, LPSTARTUPINFOW, LPPROCESS_INFORMATION, PHANDLE);
static CPIW_t O_CreateProcessInternalW;
static BOOL WINAPI H_CreateProcessInternalW(HANDLE tok, LPCWSTR app, LPWSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta,
                                            BOOL inh, DWORD flags, LPVOID env, LPCWSTR cwd, LPSTARTUPINFOW si,
                                            LPPROCESS_INFORMATION pi, PHANDLE newtok)
{
    WCHAR *rapp = NULL, *rcwd = NULL, *first = NULL;
    BYTE sibuf[sizeof(STARTUPINFOEXW) + 16];
    LPSTARTUPINFOW nsi = si;
    BOOL ok;
    DWORD gle;
    WCHAR img[OS2I_MAX_PATH], err[256];
    DWORD imgl = OS2I_MAX_PATH;

    if (tok) {
        slog("DENY CreateProcessAsUser: %S", cmd ? cmd : (app ? app : L""));
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    /* image path: explicit, or the first token of the command line */
    if (app) rapp = redirect_dos(app);
    else if (cmd) {
        const WCHAR *c = cmd, *e;
        int n;
        while (*c == L' ' || *c == L'\t') c++;
        if (*c == L'"') { c++; e = wcschr(c, L'"'); if (!e) e = c + lstrlenW(c); }
        else { e = c; while (*e && *e != L' ' && *e != L'\t') e++; }
        n = (int)(e - c);
        first = (WCHAR *)HeapAlloc(GetProcessHeap(), 0, (n + 1) * 2);
        if (first) {
            memcpy(first, c, n * 2);
            first[n] = 0;
            rapp = redirect_dos(first);   /* only an absolute redirected path becomes the explicit image */
        }
    }
    if (cwd) rcwd = redirect_dos(cwd);
    /* a new console with a window goes to the default terminal (Windows Terminal) on the
       user's desktop: make it windowless instead (DETACHED_PROCESS stays as it is) */
    if (flags & CREATE_NEW_CONSOLE) {
        flags = (flags & ~CREATE_NEW_CONSOLE) | CREATE_NO_WINDOW;
        slog("console made windowless: %S", cmd ? cmd : (app ? app : L""));
    }
    if (si && si->cb <= sizeof sibuf - 16) {
        memcpy(sibuf, si, si->cb);
        nsi = (LPSTARTUPINFOW)sibuf;
        if (g_conf.desktop[0]) nsi->lpDesktop = g_conf.desktop;
    }
    TlsSetValue(g_cp_tls, (LPVOID)1);
    ok = O_CreateProcessInternalW(NULL, rapp ? rapp : app, cmd, pa, ta, inh,
                                  (flags | CREATE_SUSPENDED) & ~CREATE_BREAKAWAY_FROM_JOB, env,
                                  rcwd ? rcwd : cwd, nsi, pi, newtok);
    gle = GetLastError();
    TlsSetValue(g_cp_tls, NULL);
    if (!ok) {
        slog("CreateProcess failed (%lu): %S", gle, cmd ? cmd : (app ? app : L""));
        goto out;
    }
    img[0] = 0;
    QueryFullProcessImageNameW(pi->hProcess, 0, img, &imgl);
    if (!exec_allowed(img)) {
        slog("DENY start of %S (not under an allowed directory); cmd: %S", img, cmd ? cmd : L"");
        TerminateProcess(pi->hProcess, 0xC0000022);
        CloseHandle(pi->hThread);
        CloseHandle(pi->hProcess);
        ZeroMemory(pi, sizeof *pi);
        ok = FALSE;
        gle = ERROR_ACCESS_DENIED;
        goto out;
    }
    if (!os2i_inject(pi->hProcess, g_conf.shim_path, g_init_rva, g_conf.conf_path, err, 256)) {
        slog("DENY start of %S: shim injection failed: %S", img, err);
        TerminateProcess(pi->hProcess, 0xC0000022);
        CloseHandle(pi->hThread);
        CloseHandle(pi->hProcess);
        ZeroMemory(pi, sizeof *pi);
        ok = FALSE;
        gle = ERROR_ACCESS_DENIED;
        goto out;
    }
    slog("started pid %lu: %S", pi->dwProcessId, cmd ? cmd : img);
    if (!(flags & CREATE_SUSPENDED)) ResumeThread(pi->hThread);
    gle = 0;
out:
    if (rapp) HeapFree(GetProcessHeap(), 0, rapp);
    if (rcwd) HeapFree(GetProcessHeap(), 0, rcwd);
    if (first) HeapFree(GetProcessHeap(), 0, first);
    SetLastError(gle);
    return ok;
}

/* any process creation that does not come through CreateProcessInternalW is refused */
typedef NTSTATUS_T(NTAPI *NtCreateUserProcess_t)(PHANDLE, PHANDLE, ACCESS_MASK, ACCESS_MASK, PVOID, PVOID, ULONG, ULONG, PVOID, PVOID, PVOID);
static NtCreateUserProcess_t O_NtCreateUserProcess;
static NTSTATUS_T NTAPI H_NtCreateUserProcess(PHANDLE a, PHANDLE b, ACCESS_MASK c, ACCESS_MASK d, PVOID e, PVOID f, ULONG g, ULONG h, PVOID i, PVOID j, PVOID k)
{
    if (!TlsGetValue(g_cp_tls)) { slog("DENY NtCreateUserProcess outside CreateProcess"); return ST_ACCESS_DENIED; }
    return O_NtCreateUserProcess(a, b, c, d, e, f, g, h, i, j, k);
}

/* ShellExecuteEx: only executables under the allowed directories (it then comes back through CreateProcess) */
typedef struct { DWORD cbSize; ULONG fMask; HWND hwnd; LPCWSTR lpVerb; LPCWSTR lpFile; } SEI_HEAD;
typedef BOOL(WINAPI *ShellExecuteExW_t)(SEI_HEAD *);
static ShellExecuteExW_t O_ShellExecuteExW;
static BOOL WINAPI H_ShellExecuteExW(SEI_HEAD *e)
{
    const WCHAR *f = e ? e->lpFile : NULL;
    WCHAR *r = f ? redirect_dos(f) : NULL;
    int ok = f && exec_allowed(r ? r : f) && (!e->lpVerb || !lstrcmpiW(e->lpVerb, L"open") || !e->lpVerb[0]);
    if (r) HeapFree(GetProcessHeap(), 0, r);
    if (!ok) { slog("DENY ShellExecuteEx %S %S", e && e->lpVerb ? e->lpVerb : L"", f ? f : L""); SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
    return O_ShellExecuteExW(e);
}

/* ------------------------------------------------------------------- loader watcher */

static void install_pending(void);
typedef NTSTATUS_T(NTAPI *LdrLoadDll_t)(PWSTR, PULONG, PUNICODE_STRING, PVOID *);
static LdrLoadDll_t O_LdrLoadDll;
static NTSTATUS_T NTAPI H_LdrLoadDll(PWSTR p, PULONG f, PUNICODE_STRING n, PVOID *h)
{
    NTSTATUS_T st = O_LdrLoadDll(p, f, n, h);
    if (NT_OK(st) && g_ready) install_pending();
    return st;
}

/* ----------------------------------------------------------------------------- table */

#define H(mod, fn, crit) { mod, #fn, (void *)H_##fn, (void **)&O_##fn, crit, 0 }
static HOOK g_hooks[] = {
    H("ntdll.dll", NtCreateFile, 1), H("ntdll.dll", NtOpenFile, 1), H("ntdll.dll", NtQueryAttributesFile, 1),
    H("ntdll.dll", NtQueryFullAttributesFile, 1), H("ntdll.dll", NtDeleteFile, 1), H("ntdll.dll", NtSetInformationFile, 1),
    H("ntdll.dll", NtCreateKey, 1), H("ntdll.dll", NtCreateKeyTransacted, 1), H("ntdll.dll", NtSetValueKey, 1),
    H("ntdll.dll", NtDeleteKey, 1), H("ntdll.dll", NtDeleteValueKey, 1), H("ntdll.dll", NtRenameKey, 1),
    H("ntdll.dll", NtSetSystemTime, 1), H("ntdll.dll", NtSetSystemInformation, 1), H("ntdll.dll", NtShutdownSystem, 1),
    H("ntdll.dll", NtInitiatePowerAction, 1), H("ntdll.dll", NtSetSystemPowerState, 1), H("ntdll.dll", NtLoadDriver, 1),
    H("ntdll.dll", NtOpenProcess, 1), H("ntdll.dll", NtCreateSection, 1), H("ntdll.dll", NtOpenSection, 1),
    H("ntdll.dll", NtCreateNamedPipeFile, 1),
    H("ntdll.dll", NtCreateUserProcess, 1), H("ntdll.dll", LdrLoadDll, 1), H("ntdll.dll", NtDeviceIoControlFile, 1),
    H("kernelbase.dll", CreateProcessInternalW, 1),
    H("ws2_32.dll", bind, 1), H("ws2_32.dll", connect, 1), H("ws2_32.dll", WSAConnect, 1), H("ws2_32.dll", sendto, 1),
    H("ws2_32.dll", WSASendTo, 1), H("ws2_32.dll", WSASendMsg, 1), H("ws2_32.dll", setsockopt, 1), H("ws2_32.dll", WSAIoctl, 1),
    H("ws2_32.dll", getaddrinfo, 1), H("ws2_32.dll", GetAddrInfoW, 1), H("ws2_32.dll", GetAddrInfoExW, 1),
    H("ws2_32.dll", GetAddrInfoExA, 0), H("ws2_32.dll", gethostbyname, 1), H("ws2_32.dll", gethostbyaddr, 1),
    H("ws2_32.dll", getnameinfo, 1), H("ws2_32.dll", GetNameInfoW, 1), H("ws2_32.dll", WSAConnectByNameW, 1),
    H("ws2_32.dll", WSAConnectByNameA, 1),
    H("advapi32.dll", InitiateSystemShutdownExW, 1), H("advapi32.dll", InitiateSystemShutdownExA, 1),
    H("advapi32.dll", InitiateShutdownW, 1), H("advapi32.dll", InitiateShutdownA, 1),
    H("advapi32.dll", ReportEventW, 0), H("advapi32.dll", ReportEventA, 0),
    H("sechost.dll", StartServiceW, 1), { "sechost.dll", "StartServiceA", (void *)H_StartServiceW, (void **)&O_StartServiceA, 1, 0 },
    H("sechost.dll", ControlService, 1),
    { "sechost.dll", "ControlServiceExW", (void *)H_ControlServiceEx, (void **)&O_ControlServiceExW, 0, 0 },
    { "sechost.dll", "ControlServiceExA", (void *)H_ControlServiceEx, (void **)&O_ControlServiceExA, 0, 0 },
    { "sechost.dll", "ChangeServiceConfigW", (void *)H_ChangeServiceConfig, (void **)&O_ChangeServiceConfigW, 1, 0 },
    { "sechost.dll", "ChangeServiceConfigA", (void *)H_ChangeServiceConfig, (void **)&O_ChangeServiceConfigA, 1, 0 },
    { "sechost.dll", "ChangeServiceConfig2W", (void *)H_ChangeServiceConfig2, (void **)&O_ChangeServiceConfig2W, 1, 0 },
    { "sechost.dll", "ChangeServiceConfig2A", (void *)H_ChangeServiceConfig2, (void **)&O_ChangeServiceConfig2A, 1, 0 },
    { "sechost.dll", "CreateServiceW", (void *)H_CreateService, (void **)&O_CreateServiceW, 1, 0 },
    { "sechost.dll", "CreateServiceA", (void *)H_CreateService, (void **)&O_CreateServiceA, 1, 0 },
    H("sechost.dll", DeleteService, 1),
    H("user32.dll", ExitWindowsEx, 1), H("user32.dll", LockWorkStation, 1),
    H("powrprof.dll", SetSuspendState, 1),
    H("iphlpapi.dll", IcmpSendEcho, 1), H("iphlpapi.dll", IcmpSendEcho2, 1), H("iphlpapi.dll", IcmpSendEcho2Ex, 1),
    H("iphlpapi.dll", Icmp6SendEcho2, 1),
    H("dnsapi.dll", DnsQuery_W, 1), H("dnsapi.dll", DnsQuery_A, 1), H("dnsapi.dll", DnsQuery_UTF8, 1), H("dnsapi.dll", DnsQueryEx, 1),
    H("winhttp.dll", WinHttpConnect, 1), H("winhttp.dll", WinHttpGetProxyForUrl, 1), H("winhttp.dll", WinHttpGetProxyForUrlEx, 1),
    H("wininet.dll", InternetConnectW, 1), H("wininet.dll", InternetConnectA, 1), H("wininet.dll", InternetOpenUrlW, 1),
    H("wininet.dll", InternetOpenUrlA, 1),
    /* shell32!ShellExecuteExW is a delay-load stub into windows.storage, which is loaded with shell32 */
    H("shell32.dll", ShellExecuteExW, 0), H("windows.storage.dll", ShellExecuteExW, 1),
    H("combase.dll", CoCreateInstanceEx, 1), H("combase.dll", CoCreateInstance, 1), H("combase.dll", CoGetClassObject, 1),
    H("dsound.dll", DirectSoundCreate, 1),
    { "dsound.dll", "DirectSoundCreate8", (void *)H_DirectSoundCreate, (void **)&O_DirectSoundCreate8, 1, 0 },
    { "dsound.dll", "DirectSoundCaptureCreate", (void *)H_DirectSoundCreate, (void **)&O_DirectSoundCaptureCreate, 1, 0 },
    { "dsound.dll", "DirectSoundCaptureCreate8", (void *)H_DirectSoundCreate, (void **)&O_DirectSoundCaptureCreate8, 1, 0 },
    H("dsound.dll", DirectSoundFullDuplexCreate, 1),
    H("winmm.dll", waveOutOpen, 1), H("winmm.dll", waveInOpen, 1), H("winmm.dll", midiOutOpen, 1),
    H("winmm.dll", PlaySoundW, 1), { "winmm.dll", "PlaySoundA", (void *)H_PlaySoundW, (void **)&O_PlaySoundA, 1, 0 },
    H("winmm.dll", sndPlaySoundW, 1), { "winmm.dll", "sndPlaySoundA", (void *)H_sndPlaySoundW, (void **)&O_sndPlaySoundA, 1, 0 },
    H("winmm.dll", mciSendStringW, 1), { "winmm.dll", "mciSendStringA", (void *)H_mciSendStringW, (void **)&O_mciSendStringA, 1, 0 },
    H("winmm.dll", mciSendCommandW, 1), { "winmm.dll", "mciSendCommandA", (void *)H_mciSendCommandW, (void **)&O_mciSendCommandA, 1, 0 },
    H("kernelbase.dll", Beep, 1), H("user32.dll", MessageBeep, 1),
    H("xaudio2_9.dll", XAudio2Create, 1), H("mf.dll", MFCreateAudioRenderer, 1), H("mf.dll", MFCreateAudioRendererActivate, 1),
    H("user32.dll", MessageBoxTimeoutW, 0), H("user32.dll", MessageBoxTimeoutA, 0),
};
#undef H

static CRITICAL_SECTION g_hookcs;
static volatile LONG g_fatal;

static void install_pending(void)
{
    int i;
    EnterCriticalSection(&g_hookcs);
    if (GetModuleHandleA("shell32.dll") && !GetModuleHandleA("windows.storage.dll")) LoadLibraryA("windows.storage.dll");
    for (i = 0; i < (int)(sizeof g_hooks / sizeof g_hooks[0]); i++) {
        HOOK *k = &g_hooks[i];
        HMODULE m;
        BYTE *p;
        int r;
        void *tmp;
        if (k->state) continue;
        m = GetModuleHandleA(k->mod);
        if (!m) continue;
        p = (BYTE *)GetProcAddress(m, k->name);
        if (!p) { k->state = 2; continue; }
        /* two names can lead to one body (shell32 stub -> windows.storage): already hooked then */
        {
            BYTE *q = follow_stubs(p);
            if (q[0] == 0xE9 && q + 5 + *(INT32 *)(q + 1) == (BYTE *)k->hook) {
                k->state = 1;
                if (k->orig && !*k->orig) slog("warn %s!%s: body hooked through another name, no trampoline", k->mod, k->name);
                continue;
            }
        }
        r = hook_at(p, k->hook, k->orig ? k->orig : &tmp);
        k->state = r == 1 ? 1 : -1;
        if (g_conf.verbose && r == 1) slog("hooked %s!%s at %p -> tramp %p", k->mod, k->name, follow_stubs(p), k->orig ? *k->orig : NULL);
        if (r != 1) {
            BYTE *q = follow_stubs(p);
            slog("%s hook %s!%s: prologue %02X %02X %02X %02X %02X", k->critical ? "FATAL" : "warn", k->mod, k->name,
                 q[0], q[1], q[2], q[3], q[4]);
            if (k->critical) InterlockedExchange(&g_fatal, 1);
        }
    }
    LeaveCriticalSection(&g_hookcs);
    if (g_fatal && g_ready) {
        slog("a guard could not be installed in a loaded module; terminating this process");
        TerminateProcess(GetCurrentProcess(), 0xC0000022);
    }
}

/* ------------------------------------------------------------------------------ init */

void objtrace_install(const WCHAR *exe, const WCHAR *path);

DWORD WINAPI os2i_shim_init(LPVOID conf_path)
{
    WCHAR full[MAX_PATH];
    DWORD n;
    char host[256];
    WSADATA wd;

    if (InterlockedCompareExchange(&g_ready, 0, 0)) return 1;
    if (!conf_path || !os2i_load_conf((const WCHAR *)conf_path, &g_conf)) return 0;
    InitializeCriticalSection(&g_logcs);
    InitializeCriticalSection(&g_hookcs);
    g_tls = TlsAlloc();
    g_cp_tls = TlsAlloc();
    n = GetModuleFileNameW(NULL, full, MAX_PATH);
    lstrcpynW(g_exe, n ? (wcsrchr(full, L'\\') ? wcsrchr(full, L'\\') + 1 : full) : L"?", MAX_PATH);
    ProcessIdToSessionId(GetCurrentProcessId(), &g_session);
    g_log = CreateFileW(g_conf.log_path, FILE_APPEND_DATA | SYNCHRONIZE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                        NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (g_log == INVALID_HANDLE_VALUE) return 0;
    g_job = OpenJobObjectW(JOB_OBJECT_QUERY, FALSE, g_conf.job_name);
    if (!g_job) { slog("FATAL cannot open job %S (%lu)", g_conf.job_name, GetLastError()); return 0; }
    g_init_rva = (DWORD)((BYTE *)os2i_shim_init - (BYTE *)g_self);
    g_pool = (BYTE *)VirtualAlloc(NULL, 65536, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!g_pool) return 0;
    P_NtOpenKey = (NtOpenKey_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtOpenKey");
    if (!P_NtOpenKey) return 0;
    /* the guards that matter most are installed now, before the process runs its own code */
    LoadLibraryW(L"ws2_32.dll");
    LoadLibraryW(L"advapi32.dll");
    LoadLibraryW(L"sechost.dll");
    LoadLibraryW(L"iphlpapi.dll");
    LoadLibraryW(L"dnsapi.dll");
    LoadLibraryW(L"combase.dll");
    if (!WSAStartup(MAKEWORD(2, 2), &wd)) {
        if (!gethostname(host, sizeof host)) {
            int i;
            lstrcpynA(g_host1, host, sizeof g_host1);
            for (i = 0; g_host1[i]; i++) if (g_host1[i] >= 'A' && g_host1[i] <= 'Z') g_host1[i] += 32;
        }
    }
    n = sizeof g_host2;
    if (GetComputerNameExA(ComputerNameDnsFullyQualified, g_host2, &n)) {
        int i;
        for (i = 0; g_host2[i]; i++) if (g_host2[i] >= 'A' && g_host2[i] <= 'Z') g_host2[i] += 32;
    }
    install_pending();
    if (g_fatal) { slog("FATAL: guards missing; refusing to run"); return 0; }
    objtrace_install(g_exe, g_conf.objtrace);
    InterlockedExchange(&g_ready, 1);
    slog("shim ready (job %S, desktop %S)", g_conf.job_name, g_conf.desktop);
    return 1;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r)
{
    if (why == DLL_PROCESS_ATTACH) {
        g_self = h;
        DisableThreadLibraryCalls(h);
    }
    return TRUE;
}
