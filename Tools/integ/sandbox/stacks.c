/* os2integ_stacks.exe -- frame-pointer stacks of every thread of an x86 process (one sample).
 *   os2integ_stacks <pid> [max frames] [stack bytes to scan]
 * Each thread is suspended only while its context and frames are read. Prints module+offset and,
 * for the main image, the absolute address (matches a decompile at the preferred base).
 * Only for processes of a run (the caller checks); read-only apart from Suspend/Resume. */
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <stdio.h>

typedef struct { DWORD base, size; wchar_t name[64]; } MOD;
static MOD mods[1024];
static int nmods;

static void load_mods(HANDLE p)
{
    HMODULE hm[1024];
    DWORD need, i;
    if (!EnumProcessModulesEx(p, hm, sizeof hm, &need, LIST_MODULES_32BIT)) return;
    for (i = 0; i < need / sizeof(HMODULE) && nmods < 1024; i++) {
        MODULEINFO mi;
        if (!GetModuleInformation(p, hm[i], &mi, sizeof mi)) continue;
        mods[nmods].base = (DWORD)(ULONG_PTR)mi.lpBaseOfDll;
        mods[nmods].size = mi.SizeOfImage;
        GetModuleBaseNameW(p, hm[i], mods[nmods].name, 64);
        nmods++;
    }
}

static void where(DWORD a)
{
    int i;
    for (i = 0; i < nmods; i++)
        if (a >= mods[i].base && a < mods[i].base + mods[i].size) {
            wprintf(L"%08lX  %s+0x%lX\n", a, mods[i].name, a - mods[i].base);
            return;
        }
    wprintf(L"%08lX  ?\n", a);
}

int wmain(int argc, wchar_t **argv)
{
    DWORD pid = argc > 1 ? (DWORD)_wtoi(argv[1]) : 0;
    int maxf = argc > 2 ? _wtoi(argv[2]) : 40;
    int deep = argc > 3 ? _wtoi(argv[3]) : 256;   /* bytes of stack to scan from esp, up to 64 KB */
    if (deep > 65536) deep = 65536;
    HANDLE p, snap;
    THREADENTRY32 te;
    if (!pid) { wprintf(L"usage: os2integ_stacks <pid> [frames]\n"); return 2; }
    p = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!p) { wprintf(L"OpenProcess %lu\n", GetLastError()); return 1; }
    load_mods(p);
    snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    te.dwSize = sizeof te;
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
        HANDLE t;
        CONTEXT c;
        DWORD ebp, frame[2];
        int n;
        SIZE_T got;
        if (te.th32OwnerProcessID != pid) continue;
        t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
        if (!t) continue;
        SuspendThread(t);
        ZeroMemory(&c, sizeof c);
        c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
        if (GetThreadContext(t, &c)) {
            static DWORD sp[16384];
            int k;
            wprintf(L"--- thread %lu  eip ", te.th32ThreadID);
            where(c.Eip);
            /* raw scan of the top of the stack too: frame pointers are often omitted */
            got = 0;
            for (SIZE_T want = (SIZE_T)deep; want >= 4096 && !got; want /= 2)
                if (!ReadProcessMemory(p, (LPCVOID)(ULONG_PTR)c.Esp, sp, want, &got)) got = 0;
            if (!got) ReadProcessMemory(p, (LPCVOID)(ULONG_PTR)c.Esp, sp, 256, &got);
            if (got)
                for (k = 0; k < (int)(got / 4); k++) {
                    int m;
                    for (m = 0; m < nmods; m++)
                        if (sp[k] >= mods[m].base + 0x1000 && sp[k] < mods[m].base + mods[m].size) {
                            wprintf(L"   [esp+%04X] ", k * 4);
                            where(sp[k]);
                            break;
                        }
                }
            ebp = c.Ebp;
            wprintf(L"   ebp chain:\n");
            for (n = 0; n < maxf && ebp; n++) {
                if (!ReadProcessMemory(p, (LPCVOID)(ULONG_PTR)ebp, frame, sizeof frame, &got) || got != sizeof frame) break;
                wprintf(L"   ");
                where(frame[1]);
                if (frame[0] <= ebp) break;
                ebp = frame[0];
            }
        }
        ResumeThread(t);
        CloseHandle(t);
    }
    CloseHandle(snap);
    CloseHandle(p);
    return 0;
}
