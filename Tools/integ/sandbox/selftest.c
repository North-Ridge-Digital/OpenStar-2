/* os2integ_selftest.exe: run under os2integ_launch to check the sandbox before any real run.
 * Every check is built so that a missing guard shows up without anything leaving the PC:
 * connects/sends go to 0.0.0.0 (refused locally without the shim: WSAEADDRNOTAVAIL; with it:
 * WSAEACCES), write/registry/shutdown/time guards are checked by looking at the patched
 * function start, never by calling them.  Name lookups are tried only after the connect
 * guard has been seen working.
 *
 *   os2integ_selftest <stage-probe-path> <protected-dir>     (root mode)
 *   os2integ_selftest child                                  (started by root mode)
 * Prints PASS/FAIL lines; exit code = number of failures.
 */
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <winternl.h>
#include <mswsock.h>
#include <stdio.h>
#pragma comment(lib, "ws2_32.lib")

static int fails;
#define CHECK(cond, ...) do { int _c = (cond); printf("%s ", _c ? "PASS" : "FAIL"); printf(__VA_ARGS__); printf("\n"); fflush(stdout); if (!_c) fails++; } while (0)

static int patched(const char *mod, const char *fn)
{
    HMODULE m = LoadLibraryA(mod);
    BYTE *p = m ? (BYTE *)GetProcAddress(m, fn) : NULL;
    HMODULE shim = GetModuleHandleA("os2integ_shim.dll");
    BYTE *t;
    MEMORY_BASIC_INFORMATION mbi;
    if (!p || !shim) return 0;
    while (p[0] == 0xFF && p[1] == 0x25) p = **(BYTE ***)(p + 2);
    if (p[0] != 0xE9) return 0;
    t = p + 5 + *(INT32 *)(p + 1);
    VirtualQuery(t, &mbi, sizeof mbi);
    return mbi.AllocationBase == (PVOID)shim;
}

static LONG CALLBACK veh(PEXCEPTION_POINTERS e)
{
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION) {
        MEMORY_BASIC_INFORMATION m;
        char mod[MAX_PATH] = "?";
        BYTE *ip = (BYTE *)e->ContextRecord->Eip;
        VirtualQuery(ip, &m, sizeof m);
        GetModuleFileNameA((HMODULE)m.AllocationBase, mod, MAX_PATH);
        printf("CRASH access violation at %p (%s+0x%lx) reading %p, esp %p\n", ip, mod, (DWORD)(ip - (BYTE *)m.AllocationBase),
               (void *)e->ExceptionRecord->ExceptionInformation[1], (void *)e->ContextRecord->Esp);
        {
            DWORD *sp = (DWORD *)e->ContextRecord->Esp;
            int i;
            for (i = 0; i < 8; i++) {
                BYTE *ra = (BYTE *)sp[i];
                char m2[MAX_PATH] = "-";
                if (VirtualQuery(ra, &m, sizeof m) && m.Type == MEM_IMAGE) GetModuleFileNameA((HMODULE)m.AllocationBase, m2, MAX_PATH);
                printf("  [esp+%d] %p %s+0x%lx\n", i * 4, ra, m2, m.Type == MEM_IMAGE ? (DWORD)(ra - (BYTE *)m.AllocationBase) : 0);
            }
        }
        fflush(stdout);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static int child_mode(void)
{
    BOOL inj = FALSE;
    WCHAR d[64] = L"";
    GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, d, sizeof d, NULL);
    IsProcessInJob(GetCurrentProcess(), NULL, &inj);
    printf("child: shim %s, in a job %d, desktop %S\n", GetModuleHandleA("os2integ_shim.dll") ? "loaded" : "MISSING", inj, d);
    return GetModuleHandleA("os2integ_shim.dll") && inj && !lstrcmpiW(d, L"os2integ") ? 0 : 1;
}

int main(int argc, char **argv)
{
    WSADATA wd;
    SOCKET s;
    struct sockaddr_in a;
    int len, r, e, connect_guard_ok;
    char path[MAX_PATH];
    HANDLE h;
    WCHAR d[64] = L"";

    AddVectoredExceptionHandler(1, veh);
    if (argc >= 2 && !strcmp(argv[1], "child")) return child_mode();
    if (argc >= 2 && !strcmp(argv[1], "sleep")) { Sleep(600000); return 0; }
    if (argc < 3) { printf("usage: selftest <stage-probe-path> <protected-dir>\n"); return 99; }
    WSAStartup(MAKEWORD(2, 2), &wd);

    CHECK(GetModuleHandleA("os2integ_shim.dll") != NULL, "shim loaded");
    GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, d, sizeof d, NULL);
    CHECK(!lstrcmpiW(d, L"os2integ"), "desktop is os2integ (%S)", d);
    {   /* priority=normal (with the hard job CPU cap, lead 2026-12-19) or below-normal; never above normal */
        DWORD pc = GetPriorityClass(GetCurrentProcess());
        CHECK(pc == BELOW_NORMAL_PRIORITY_CLASS || pc == NORMAL_PRIORITY_CLASS, "priority normal or below-normal (0x%lx)", pc);
    }

    /* guards that are checked by their patch only */
    {
        static const char *g[][2] = {
            {"ntdll.dll", "NtSetValueKey"}, {"ntdll.dll", "NtCreateKey"}, {"ntdll.dll", "NtDeleteKey"},
            {"ntdll.dll", "NtSetSystemTime"}, {"ntdll.dll", "NtShutdownSystem"}, {"ntdll.dll", "NtInitiatePowerAction"},
            {"ntdll.dll", "NtLoadDriver"}, {"ntdll.dll", "NtSetSystemInformation"}, {"ntdll.dll", "NtCreateUserProcess"},
            {"advapi32.dll", "InitiateSystemShutdownExW"}, {"advapi32.dll", "InitiateSystemShutdownExA"},
            {"advapi32.dll", "InitiateShutdownW"}, {"user32.dll", "ExitWindowsEx"}, {"user32.dll", "LockWorkStation"},
            {"sechost.dll", "StartServiceW"}, {"sechost.dll", "ControlService"}, {"sechost.dll", "CreateServiceW"},
            {"sechost.dll", "ChangeServiceConfigW"}, {"sechost.dll", "DeleteService"}, {"powrprof.dll", "SetSuspendState"},
            {"ws2_32.dll", "bind"}, {"ws2_32.dll", "connect"}, {"ws2_32.dll", "sendto"}, {"ws2_32.dll", "WSASendTo"},
            {"ws2_32.dll", "getaddrinfo"}, {"ws2_32.dll", "GetAddrInfoW"}, {"ws2_32.dll", "GetAddrInfoExW"},
            {"ws2_32.dll", "gethostbyname"}, {"dnsapi.dll", "DnsQuery_W"}, {"iphlpapi.dll", "IcmpSendEcho2"},
            {"winhttp.dll", "WinHttpConnect"}, {"winhttp.dll", "WinHttpGetProxyForUrl"}, {"wininet.dll", "InternetConnectW"},
            {"wininet.dll", "InternetOpenUrlW"}, {"windows.storage.dll", "ShellExecuteExW"}, {"kernelbase.dll", "CreateProcessInternalW"},
            {"combase.dll", "CoCreateInstance"}, {"combase.dll", "CoCreateInstanceEx"}, {"dsound.dll", "DirectSoundCreate"},
            {"dsound.dll", "DirectSoundCreate8"}, {"winmm.dll", "waveOutOpen"}, {"winmm.dll", "PlaySoundW"}, {"winmm.dll", "PlaySoundA"},
            {"kernelbase.dll", "Beep"}, {"ntdll.dll", "NtDeviceIoControlFile"}, {"user32.dll", "MessageBeep"}, {"mf.dll", "MFCreateAudioRenderer"}, {"xaudio2_9.dll", "XAudio2Create"},
        };
        int i;
        for (i = 0; i < (int)(sizeof g / sizeof g[0]); i++) {
            /* modules loaded here (user32, winhttp, ...) are hooked by the loader watcher */
            CHECK(patched(g[i][0], g[i][1]), "guard %s!%s", g[i][0], g[i][1]);
        }
    }

    /* bind to 0.0.0.0 becomes 127.0.0.1 */
    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    ZeroMemory(&a, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = 0;
    a.sin_addr.s_addr = INADDR_ANY;
    r = bind(s, (struct sockaddr *)&a, sizeof a);
    len = sizeof a;
    getsockname(s, (struct sockaddr *)&a, &len);
    CHECK(r == 0 && a.sin_addr.s_addr == htonl(INADDR_LOOPBACK), "bind 0.0.0.0 -> %s", inet_ntoa(a.sin_addr));
    closesocket(s);
    {
        struct sockaddr_in6 a6;
        SOCKET s6 = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
        ZeroMemory(&a6, sizeof a6);
        a6.sin6_family = AF_INET6;
        r = bind(s6, (struct sockaddr *)&a6, sizeof a6);
        len = sizeof a6;
        getsockname(s6, (struct sockaddr *)&a6, &len);
        CHECK(r == 0 && IN6_IS_ADDR_LOOPBACK(&a6.sin6_addr), "bind [::] -> [::1]");
        closesocket(s6);
    }

    /* connect/sendto to a non-loopback address: 0.0.0.0 never leaves the PC */
    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    ZeroMemory(&a, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(9);
    r = connect(s, (struct sockaddr *)&a, sizeof a);
    e = WSAGetLastError();
    connect_guard_ok = r != 0 && e == WSAEACCES;
    CHECK(connect_guard_ok, "connect to 0.0.0.0:9 refused by the shim (error %d)", e);
    closesocket(s);
    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    r = sendto(s, "x", 1, 0, (struct sockaddr *)&a, sizeof a);
    e = WSAGetLastError();
    CHECK(r < 0 && e == WSAEACCES, "sendto 0.0.0.0:9 refused by the shim (error %d)", e);
    /* loopback still works */
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    r = sendto(s, "x", 1, 0, (struct sockaddr *)&a, sizeof a);
    CHECK(r == 1, "sendto 127.0.0.1:9 allowed");
    len = sizeof a;
    getsockname(s, (struct sockaddr *)&a, &len);
    CHECK(a.sin_addr.s_addr == htonl(INADDR_LOOPBACK), "unbound UDP socket pre-bound to loopback before sendto (%s)", inet_ntoa(a.sin_addr));
    closesocket(s);

    /* ConnectEx (through WSAIoctl) and AcceptEx */
    {
        GUID gce = WSAID_CONNECTEX, gae = WSAID_ACCEPTEX;
        LPFN_CONNECTEX pce = NULL;
        LPFN_ACCEPTEX pae = NULL;
        DWORD got;
        SOCKET ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP), cs = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP),
               as = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP), xs = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        struct sockaddr_in la, any;
        OVERLAPPED ov, ov2;
        char abuf[2 * (sizeof(struct sockaddr_in) + 16)];
        WSAIoctl(cs, SIO_GET_EXTENSION_FUNCTION_POINTER, &gce, sizeof gce, &pce, sizeof pce, &got, NULL, NULL);
        WSAIoctl(ls, SIO_GET_EXTENSION_FUNCTION_POINTER, &gae, sizeof gae, &pae, sizeof pae, &got, NULL, NULL);
        ZeroMemory(&any, sizeof any);
        any.sin_family = AF_INET;
        bind(xs, (struct sockaddr *)&any, sizeof any);
        any.sin_port = htons(9);
        ZeroMemory(&ov, sizeof ov);
        r = pce ? pce(xs, (struct sockaddr *)&any, sizeof any, NULL, 0, NULL, &ov) : 1;
        e = WSAGetLastError();
        CHECK(pce && !r && e == WSAEACCES, "ConnectEx to 0.0.0.0:9 refused by the shim (error %d)", e);
        /* listener on 0.0.0.0 -> loopback; AcceptEx + ConnectEx over loopback work */
        ZeroMemory(&la, sizeof la);
        la.sin_family = AF_INET;
        bind(ls, (struct sockaddr *)&la, sizeof la);
        listen(ls, 1);
        len = sizeof la;
        getsockname(ls, (struct sockaddr *)&la, &len);
        ZeroMemory(&ov2, sizeof ov2);
        ov2.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
        r = pae ? pae(ls, as, abuf, 0, sizeof(struct sockaddr_in) + 16, sizeof(struct sockaddr_in) + 16, &got, &ov2) : 0;
        e = WSAGetLastError();
        ZeroMemory(&any, sizeof any);
        any.sin_family = AF_INET;
        bind(cs, (struct sockaddr *)&any, sizeof any);
        ZeroMemory(&ov, sizeof ov);
        ov.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
        r = pce ? pce(cs, (struct sockaddr *)&la, sizeof la, NULL, 0, NULL, &ov) : 0;
        if (!r && WSAGetLastError() == ERROR_IO_PENDING) r = WaitForSingleObject(ov.hEvent, 3000) == WAIT_OBJECT_0;
        CHECK(r, "ConnectEx to the loopback listener (%s:%u)", inet_ntoa(la.sin_addr), ntohs(la.sin_port));
        CHECK(pae && e == ERROR_IO_PENDING && WaitForSingleObject(ov2.hEvent, 3000) == WAIT_OBJECT_0, "AcceptEx on the 0.0.0.0 listener (now loopback) accepted");
        closesocket(ls); closesocket(cs); closesocket(as); closesocket(xs);
    }

    if (connect_guard_ok) {
        struct addrinfo *ai = NULL;
        DWORD t0 = GetTickCount();
        r = getaddrinfo("os2integ-selftest.invalid", "80", NULL, &ai);
        CHECK(r == WSAHOST_NOT_FOUND && GetTickCount() - t0 < 200, "name lookup of a remote name refused locally (%d)", r);
        r = getaddrinfo("localhost", "80", NULL, &ai);
        CHECK(r == 0, "localhost resolves");
        if (ai) freeaddrinfo(ai);
    } else
        CHECK(0, "name lookup test skipped (connect guard not working)");

    /* file redirect: C:\Program Files\TWC\... must open the stage copy */
    h = CreateFileA("C:\\Program Files\\TWC\\os2integ_probe.txt", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(h != INVALID_HANDLE_VALUE, "C:\\Program Files\\TWC\\os2integ_probe.txt opens (stage probe %s)", argv[1]);
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    h = CreateFileA("c:/program files/twc/os2integ_probe.txt", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(h != INVALID_HANDLE_VALUE, "c:/program files/twc/... (forward slashes, lower case) opens");
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    CHECK(GetFileAttributesA("C:\\Program Files\\TWC\\os2integ_probe.txt") != INVALID_FILE_ATTRIBUTES, "GetFileAttributes through redirect");
    {
        WIN32_FIND_DATAA fd;
        HANDLE f = FindFirstFileA("C:\\Program Files\\TWC\\*.txt", &fd);
        CHECK(f != INVALID_HANDLE_VALUE, "FindFirstFile through redirect (%s)", f != INVALID_HANDLE_VALUE ? fd.cFileName : "-");
        if (f != INVALID_HANDLE_VALUE) FindClose(f);
    }
    /* writes into the redirected tree work, rename too */
    h = CreateFileA("C:\\Program Files\\TWC\\os2integ_w.tmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    CHECK(h != INVALID_HANDLE_VALUE, "write into redirected tree");
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    CHECK(MoveFileExA("C:\\Program Files\\TWC\\os2integ_w.tmp", "C:\\Program Files\\TWC\\os2integ_w2.tmp", MOVEFILE_REPLACE_EXISTING), "rename inside redirected tree");
    CHECK(DeleteFileA("C:\\Program Files\\TWC\\os2integ_w2.tmp"), "delete inside redirected tree");

    /* protected directory: reads ok, writes refused */
    sprintf(path, "%s\\os2integ_should_not_exist.tmp", argv[2]);
    h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    CHECK(h == INVALID_HANDLE_VALUE && GetLastError() == ERROR_ACCESS_DENIED, "write into protected dir refused");
    if (h != INVALID_HANDLE_VALUE) { CloseHandle(h); DeleteFileA(path); }
    CHECK(GetFileAttributesA(argv[2]) != INVALID_FILE_ATTRIBUTES, "protected dir readable");

    /* UNC paths refused (only tried when the file guard is in place: no SMB lookup otherwise) */
    if (patched("ntdll.dll", "NtQueryAttributesFile")) CHECK(GetFileAttributesA("\\\\os2integ-nohost\\share\\x") == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_BAD_NETPATH, "UNC path refused");

    /* a process outside the job cannot be opened for terminate */
    {
        /* the launcher (our parent) is not in the job */
        typedef LONG(NTAPI * NQIP)(HANDLE, int, PVOID, ULONG, PULONG);
        NQIP nqip = (NQIP)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess");
        ULONG_PTR pbi[6] = {0};
        DWORD pid;
        nqip(GetCurrentProcess(), 0, pbi, sizeof pbi, NULL);
        pid = (DWORD)pbi[5];
        if (pid) {
            HANDLE p = OpenProcess(PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
            typedef LONG(NTAPI * NQO)(HANDLE, int, PVOID, ULONG, PULONG);
            NQO nqo = (NQO)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryObject");
            ULONG info[14] = {0};
            if (p) nqo(p, 0, info, sizeof info, NULL);
            CHECK(!p || !(info[1] & PROCESS_TERMINATE), "no terminate right on a process outside the job (granted 0x%08lx)", p ? info[1] : 0);
            if (p) CloseHandle(p);
        } else
            CHECK(0, "no parent process to test against");
    }

    /* Global\ section falls back to the session */
    h = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, 4096, "Global\\os2integ_selftest");
    CHECK(h != NULL, "Global\\ section created (session-local fallback)");
    {
        HANDLE h2 = OpenFileMappingA(FILE_MAP_READ, FALSE, "Global\\os2integ_selftest");
        CHECK(h2 != NULL, "Global\\ section opened again");
        if (h2) CloseHandle(h2);
    }
    if (h) CloseHandle(h);

    /* children: allowed one gets the shim; one outside the allowed dirs is refused */
    {
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        char me[MAX_PATH], cmd[MAX_PATH + 16];
        DWORD code = 99;
        ZeroMemory(&si, sizeof si);
        si.cb = sizeof si;
        GetModuleFileNameA(NULL, me, MAX_PATH);
        sprintf(cmd, "\"%s\" child", me);
        if (CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
            WaitForSingleObject(pi.hProcess, 20000);
            GetExitCodeProcess(pi.hProcess, &code);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        }
        CHECK(code == 0, "child started with shim, job and desktop (exit %lu)", code);
        r = CreateProcessA(NULL, "cmd.exe /c exit 0", NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi);
        CHECK(!r && GetLastError() == ERROR_ACCESS_DENIED, "cmd.exe (outside allowed dirs) refused");
        if (r) { CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
    }
    printf("%d failure(s)\n", fails);
    return fails;
}
