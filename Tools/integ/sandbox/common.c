/* os2integ sandbox: conf parsing and injection, shared by the launcher and the shim. */
#include "common.h"
#include <wchar.h>
#include <stdlib.h>

static void trim(char *s)
{
    char *e;
    while (*s == ' ' || *s == '\t') memmove(s, s + 1, strlen(s));
    e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) *--e = 0;
}

static void to_wide(const char *s, WCHAR *d, int n)
{
    if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, d, n)) d[0] = 0;
}

static void norm_prefix(WCHAR *p)
{
    size_t n;
    WCHAR *q;
    for (q = p; *q; q++) { if (*q == L'/') *q = L'\\'; }
    n = wcslen(p);
    while (n > 3 && p[n - 1] == L'\\') p[--n] = 0;   /* keep "C:\" */
    if (n == 3 && p[2] == L'\\') p[2] = 0;           /* "I:\" -> "I:" (prefix match adds the '\') */
}

static void upcase(WCHAR *p)
{
    for (; *p; p++) *p = (WCHAR)(ULONG_PTR)CharUpperW((LPWSTR)(ULONG_PTR)*p);
}

int os2i_load_conf(const WCHAR *path, OS2I_CONF *c)
{
    HANDLE h;
    DWORD size, got;
    char *buf, *line, *next;
    WCHAR w[OS2I_MAX_PATH * 2];

    ZeroMemory(c, sizeof(*c));
    lstrcpynW(c->conf_path, path, OS2I_MAX_PATH);
    h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    size = GetFileSize(h, NULL);
    if (size == INVALID_FILE_SIZE || size > 1 << 20) { CloseHandle(h); return 0; }
    buf = (char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size + 2);
    if (!buf) { CloseHandle(h); return 0; }
    if (!ReadFile(h, buf, size, &got, NULL)) got = 0;
    CloseHandle(h);
    buf[got] = 0;

    for (line = buf; line && *line; line = next) {
        char *eq;
        next = strchr(line, '\n');
        if (next) *next++ = 0;
        trim(line);
        if (!*line || *line == '#') continue;
        eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        trim(line);
        trim(eq + 1);
        to_wide(eq + 1, w, OS2I_MAX_PATH * 2);
        if (!strcmp(line, "log")) lstrcpynW(c->log_path, w, OS2I_MAX_PATH);
        else if (!strcmp(line, "desktop")) lstrcpynW(c->desktop, w, 128);
        else if (!strcmp(line, "shim")) lstrcpynW(c->shim_path, w, OS2I_MAX_PATH);
        else if (!strcmp(line, "job")) lstrcpynW(c->job_name, w, 128);
        else if (!strcmp(line, "cpu_cap")) c->cpu_cap = atoi(eq + 1);
        else if (!strcmp(line, "priority")) c->normal_priority = !strcmp(eq + 1, "normal");
        else if (!strcmp(line, "verbose")) c->verbose = atoi(eq + 1);
        else if (!strcmp(line, "objtrace")) lstrcpynW(c->objtrace, w, OS2I_MAX_PATH);
        else if (!strcmp(line, "shm_suffix")) lstrcpynW(c->shm_suffix, w, 64);
        else if (!strcmp(line, "redirect") && c->n_redirect < OS2I_MAX_RULES) {
            WCHAR *bar = wcschr(w, L'|');
            OS2I_REDIRECT *r = &c->redirect[c->n_redirect];
            if (!bar) continue;
            *bar = 0;
            lstrcpynW(r->src, w, OS2I_MAX_PATH);
            lstrcpynW(r->dst, bar + 1, OS2I_MAX_PATH);
            norm_prefix(r->src);
            upcase(r->src);
            norm_prefix(r->dst);
            c->n_redirect++;
        } else if (!strcmp(line, "protect") && c->n_protect < OS2I_MAX_RULES) {
            lstrcpynW(c->protect[c->n_protect], w, OS2I_MAX_PATH);
            norm_prefix(c->protect[c->n_protect]);
            upcase(c->protect[c->n_protect]);
            c->n_protect++;
        } else if (!strcmp(line, "exec") && c->n_exec < OS2I_MAX_RULES) {
            lstrcpynW(c->exec_allow[c->n_exec], w, OS2I_MAX_PATH);
            norm_prefix(c->exec_allow[c->n_exec]);
            upcase(c->exec_allow[c->n_exec]);
            c->n_exec++;
        } else if (!strcmp(line, "host") && c->n_host < OS2I_MAX_RULES) {
            char *p;
            lstrcpynA(c->host_allow[c->n_host], eq + 1, 128);
            for (p = c->host_allow[c->n_host]; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
            c->n_host++;
        }
    }
    HeapFree(GetProcessHeap(), 0, buf);
    /* a run without a log, a shim path or a job name is not a sandboxed run */
    return c->log_path[0] && c->shim_path[0] && c->job_name[0];
}

static DWORD run_remote(HANDLE hp, LPTHREAD_START_ROUTINE fn, LPVOID arg, DWORD *code)
{
    HANDLE t = CreateRemoteThread(hp, NULL, 0, fn, arg, 0, NULL);
    DWORD w;
    if (!t) return GetLastError();
    /* the child runs below normal priority: on a busy PC its first thread (process init + shim
     * load) can take tens of seconds */
    w = WaitForSingleObject(t, 180000);
    if (w != WAIT_OBJECT_0) { CloseHandle(t); return WAIT_TIMEOUT; }
    GetExitCodeThread(t, code);
    CloseHandle(t);
    return 0;
}

int os2i_inject(HANDLE hp, const WCHAR *shim_path, DWORD init_rva, const WCHAR *conf_path, WCHAR *err, int errlen)
{
    SIZE_T len1 = (wcslen(shim_path) + 1) * sizeof(WCHAR);
    SIZE_T len = len1 + (wcslen(conf_path) + 1) * sizeof(WCHAR);
    LPVOID mem;
    DWORD rc, hmod = 0, ok = 0;
    BOOL wow = FALSE;
    LPTHREAD_START_ROUTINE ll = (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW");

    /* we are 32-bit; a 64-bit child (not WOW64) cannot take the shim */
    if (!IsWow64Process(hp, &wow) || !wow) {
        BOOL selfwow = FALSE;
        IsWow64Process(GetCurrentProcess(), &selfwow);
        if (selfwow) { lstrcpynW(err, L"child is 64-bit; the shim is 32-bit", errlen); return 0; }
    }
    mem = VirtualAllocEx(hp, NULL, len, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!mem) { wsprintfW(err, L"VirtualAllocEx %lu", GetLastError()); return 0; }
    if (!WriteProcessMemory(hp, mem, shim_path, len1, NULL) ||
        !WriteProcessMemory(hp, (BYTE *)mem + len1, conf_path, len - len1, NULL)) { wsprintfW(err, L"WriteProcessMemory %lu", GetLastError()); return 0; }
    rc = run_remote(hp, ll, mem, &hmod);
    if (rc || !hmod) { wsprintfW(err, L"LoadLibraryW in child failed (rc %lu, hmod %08lx)", rc, hmod); return 0; }
    rc = run_remote(hp, (LPTHREAD_START_ROUTINE)(ULONG_PTR)(hmod + init_rva), (BYTE *)mem + len1, &ok);
    VirtualFreeEx(hp, mem, 0, MEM_RELEASE);
    if (rc || ok != 1) { wsprintfW(err, L"shim init in child failed (rc %lu, result %lu)", rc, ok); return 0; }
    return 1;
}
