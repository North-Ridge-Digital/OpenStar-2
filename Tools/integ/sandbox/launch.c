/* os2integ_launch.exe: start one process tree of an integration run inside the sandbox.
 *
 *   os2integ_launch <conf> <rundir> <seconds> <cmdline...>
 *
 * - the run's conf is <rundir>\run.conf: the given conf plus job=<job name>;
 * - a job object (kill on close, no breakaway, below-normal priority, optional CPU cap, no
 *   reboot/desktop switch/display settings/system parameters/clipboard, die on unhandled
 *   exception so no WER window) holds every process of the run;
 * - the invisible desktop from the conf (created here if missing) is the only desktop the
 *   processes get;
 * - the root process starts suspended, joins the job, takes the shim (os2i_shim_init must
 *   return 1, else it is killed before its first instruction), then runs;
 * - stdout/stderr of the root go to <rundir>\root.out;
 * - the launcher returns when the job is empty, after <seconds> (0 = no limit), or when
 *   <rundir>\STOP appears.  On STOP/timeout it first sends Ctrl+C to the root's console
 *   (graceful stop; the i2 apps handle it), waits up to 30 s, then terminates the job.
 * The launcher writes <rundir>\launch.log: every process the job saw start and exit.
 */
#include "common.h"
#include <wchar.h>
#include <stdio.h>
#include <psapi.h>
#include <iphlpapi.h>
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")

static HANDLE g_log = INVALID_HANDLE_VALUE;

static void llog(const WCHAR *fmt, ...)
{
    WCHAR w[2048];
    char a[4096];
    SYSTEMTIME st;
    va_list ap;
    int n;
    DWORD wr;
    GetLocalTime(&st);
    n = swprintf(w, 2048, L"%02d:%02d:%02d.%03d ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    va_start(ap, fmt);
    n += vswprintf(w + n, 2048 - n - 3, fmt, ap);
    va_end(ap);
    wcscat(w, L"\r\n");
    n = WideCharToMultiByte(CP_UTF8, 0, w, -1, a, sizeof a, NULL, NULL);
    if (n > 0 && g_log != INVALID_HANDLE_VALUE) WriteFile(g_log, a, n - 1, &wr, NULL);
    fputws(w, stdout);
    fflush(stdout);
}

static void pid_name(DWORD pid, WCHAR *out, DWORD n)
{
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    out[0] = 0;
    if (h) {
        QueryFullProcessImageNameW(h, 0, out, &n);
        CloseHandle(h);
    }
}

/* ---- tripwire: any socket of a job process on a non-loopback local or remote address */
static int pid_in(DWORD pid, const JOBOBJECT_BASIC_PROCESS_ID_LIST *l)
{
    DWORD i;
    for (i = 0; i < l->NumberOfProcessIdsInList; i++) if ((DWORD)l->ProcessIdList[i] == pid) return 1;
    return 0;
}
static int loop4(DWORD a) { return (ntohl(a) >> 24) == 127; }
static int loop6(const UCHAR *b)
{
    static const UCHAR lo[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
    return !memcmp(b, lo, 16) || (!memcmp(b, "\0\0\0\0\0\0\0\0\0\0\xff\xff", 12) && b[12] == 127);
}
static int zero6(const UCHAR *b) { static const UCHAR z[16] = {0}; return !memcmp(b, z, 16); }
static void fmt4(DWORD a, DWORD port, WCHAR *o) { const BYTE *b = (const BYTE *)&a; swprintf(o, 64, L"%u.%u.%u.%u:%u", b[0], b[1], b[2], b[3], ntohs((u_short)port)); }

/* returns 1 and fills msg on a violation */
static int socket_tripwire(HANDLE job, WCHAR *msg, int n)
{
    static BYTE pidbuf[sizeof(JOBOBJECT_BASIC_PROCESS_ID_LIST) + 4096 * sizeof(ULONG_PTR)];
    JOBOBJECT_BASIC_PROCESS_ID_LIST *l = (JOBOBJECT_BASIC_PROCESS_ID_LIST *)pidbuf;
    static BYTE buf[1 << 20];
    DWORD sz, i;
    WCHAR a1[64], a2[64];
    l->NumberOfAssignedProcesses = 4096;
    if (!QueryInformationJobObject(job, JobObjectBasicProcessIdList, l, sizeof pidbuf, NULL) || !l->NumberOfProcessIdsInList) return 0;
    sz = sizeof buf;
    if (GetExtendedTcpTable(buf, &sz, FALSE, AF_INET, TCP_TABLE_OWNER_PID_ALL, 0) == NO_ERROR) {
        MIB_TCPTABLE_OWNER_PID *t = (MIB_TCPTABLE_OWNER_PID *)buf;
        for (i = 0; i < t->dwNumEntries; i++) {
            MIB_TCPROW_OWNER_PID *r = &t->table[i];
            if (!pid_in(r->dwOwningPid, l)) continue;
            if (!loop4(r->dwLocalAddr) || (r->dwState != MIB_TCP_STATE_LISTEN && !loop4(r->dwRemoteAddr))) {
                fmt4(r->dwLocalAddr, r->dwLocalPort, a1);
                fmt4(r->dwRemoteAddr, r->dwRemotePort, a2);
                swprintf(msg, n, L"TCP pid %lu local %s remote %s state %lu", r->dwOwningPid, a1, a2, r->dwState);
                return 1;
            }
        }
    }
    sz = sizeof buf;
    if (GetExtendedTcpTable(buf, &sz, FALSE, AF_INET6, TCP_TABLE_OWNER_PID_ALL, 0) == NO_ERROR) {
        MIB_TCP6TABLE_OWNER_PID *t = (MIB_TCP6TABLE_OWNER_PID *)buf;
        for (i = 0; i < t->dwNumEntries; i++) {
            MIB_TCP6ROW_OWNER_PID *r = &t->table[i];
            if (!pid_in(r->dwOwningPid, l)) continue;
            if (!loop6(r->ucLocalAddr) || (r->dwState != MIB_TCP_STATE_LISTEN && !loop6(r->ucRemoteAddr) && !zero6(r->ucRemoteAddr))) {
                swprintf(msg, n, L"TCP6 pid %lu non-loopback (local port %u)", r->dwOwningPid, ntohs((u_short)r->dwLocalPort));
                return 1;
            }
        }
    }
    sz = sizeof buf;
    if (GetExtendedUdpTable(buf, &sz, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0) == NO_ERROR) {
        MIB_UDPTABLE_OWNER_PID *t = (MIB_UDPTABLE_OWNER_PID *)buf;
        for (i = 0; i < t->dwNumEntries; i++) {
            MIB_UDPROW_OWNER_PID *r = &t->table[i];
            if (pid_in(r->dwOwningPid, l) && !loop4(r->dwLocalAddr)) {
                fmt4(r->dwLocalAddr, r->dwLocalPort, a1);
                swprintf(msg, n, L"UDP pid %lu local %s", r->dwOwningPid, a1);
                return 1;
            }
        }
    }
    sz = sizeof buf;
    if (GetExtendedUdpTable(buf, &sz, FALSE, AF_INET6, UDP_TABLE_OWNER_PID, 0) == NO_ERROR) {
        MIB_UDP6TABLE_OWNER_PID *t = (MIB_UDP6TABLE_OWNER_PID *)buf;
        for (i = 0; i < t->dwNumEntries; i++) {
            MIB_UDP6ROW_OWNER_PID *r = &t->table[i];
            if (pid_in(r->dwOwningPid, l) && !loop6(r->ucLocalAddr)) {
                swprintf(msg, n, L"UDP6 pid %lu non-loopback (local port %u)", r->dwOwningPid, ntohs((u_short)r->dwLocalPort));
                return 1;
            }
        }
    }
    return 0;
}

int wmain(int argc, WCHAR **argv)
{
    OS2I_CONF c;
    WCHAR runconf[MAX_PATH], logpath[MAX_PATH], outpath[MAX_PATH], stoppath[MAX_PATH], abortpath[MAX_PATH], jobname[128], err[256];
    DWORD lastpoll = 0;
    int aborted = 0;
    WCHAR *cmd, deskname[128], *bs;
    HANDLE hjob, port, hout, hconf;
    HDESK desk;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION li;
    JOBOBJECT_BASIC_UI_RESTRICTIONS ui;
    JOBOBJECT_ASSOCIATE_COMPLETION_PORT acp;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    SECURITY_ATTRIBUTES sa;
    HMODULE shim;
    FARPROC initp;
    DWORD init_rva, seconds, start, wr;
    int i, stopping = 0;
    char *confbuf;
    DWORD conflen;
    size_t cl;

    if (argc < 5) {
        fwprintf(stderr, L"usage: os2integ_launch <conf> <rundir> <seconds> <cmdline...>\n");
        return 2;
    }
    seconds = (DWORD)_wtoi(argv[3]);
    CreateDirectoryW(argv[2], NULL);
    swprintf(logpath, MAX_PATH, L"%s\\launch.log", argv[2]);
    swprintf(outpath, MAX_PATH, L"%s\\root.out", argv[2]);
    swprintf(stoppath, MAX_PATH, L"%s\\STOP", argv[2]);
    swprintf(abortpath, MAX_PATH, L"%s\\ABORT", argv[2]);
    DeleteFileW(abortpath);
    swprintf(runconf, MAX_PATH, L"%s\\run.conf", argv[2]);
    swprintf(jobname, 128, L"os2integ_job_%lu", GetCurrentProcessId());
    DeleteFileW(stoppath);
    g_log = CreateFileW(logpath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);

    /* run.conf = conf + job= */
    hconf = CreateFileW(argv[1], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (hconf == INVALID_HANDLE_VALUE) { llog(L"cannot read conf %s", argv[1]); return 3; }
    conflen = GetFileSize(hconf, NULL);
    confbuf = (char *)malloc(conflen + 256);
    ReadFile(hconf, confbuf, conflen, &wr, NULL);
    CloseHandle(hconf);
    conflen = wr;
    conflen += sprintf(confbuf + conflen, "\r\njob=%S\r\n", jobname);
    hconf = CreateFileW(runconf, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    WriteFile(hconf, confbuf, conflen, &wr, NULL);
    CloseHandle(hconf);
    free(confbuf);

    hjob = CreateJobObjectW(NULL, jobname);
    if (!hjob) { llog(L"CreateJobObject failed %lu", GetLastError()); return 3; }
    if (!os2i_load_conf(runconf, &c)) { llog(L"conf %s incomplete (log, shim, job)", runconf); return 3; }

    ZeroMemory(&li, sizeof li);
    li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_PRIORITY_CLASS |
                                          JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION;
    /* NORMAL only together with a hard CPU-rate cap (the job enforces both) */
    li.BasicLimitInformation.PriorityClass = (c.normal_priority && c.cpu_cap > 0) ? NORMAL_PRIORITY_CLASS : BELOW_NORMAL_PRIORITY_CLASS;
    if (!SetInformationJobObject(hjob, JobObjectExtendedLimitInformation, &li, sizeof li)) { llog(L"job limits failed %lu", GetLastError()); return 3; }
    ui.UIRestrictionsClass = JOB_OBJECT_UILIMIT_EXITWINDOWS | JOB_OBJECT_UILIMIT_DESKTOP | JOB_OBJECT_UILIMIT_DISPLAYSETTINGS |
                             JOB_OBJECT_UILIMIT_SYSTEMPARAMETERS | JOB_OBJECT_UILIMIT_READCLIPBOARD | JOB_OBJECT_UILIMIT_WRITECLIPBOARD;
    if (!SetInformationJobObject(hjob, JobObjectBasicUIRestrictions, &ui, sizeof ui)) { llog(L"job UI limits failed %lu", GetLastError()); return 3; }
    if (c.cpu_cap > 0 && c.cpu_cap <= 100) {
        JOBOBJECT_CPU_RATE_CONTROL_INFORMATION cr;
        ZeroMemory(&cr, sizeof cr);
        cr.ControlFlags = JOB_OBJECT_CPU_RATE_CONTROL_ENABLE | JOB_OBJECT_CPU_RATE_CONTROL_HARD_CAP;
        cr.CpuRate = c.cpu_cap * 100;
        if (!SetInformationJobObject(hjob, JobObjectCpuRateControlInformation, &cr, sizeof cr)) { llog(L"cpu cap failed %lu", GetLastError()); return 3; }
        llog(L"cpu hard cap %d%% of the machine, priority %s", c.cpu_cap, c.normal_priority ? L"normal" : L"below normal");
    }
    port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 1);
    acp.CompletionKey = hjob;
    acp.CompletionPort = port;
    SetInformationJobObject(hjob, JobObjectAssociateCompletionPortInformation, &acp, sizeof acp);

    /* invisible desktop */
    bs = wcschr(c.desktop, L'\\');
    lstrcpynW(deskname, bs ? bs + 1 : c.desktop, 128);
    desk = OpenDesktopW(deskname, 0, FALSE, GENERIC_ALL);
    if (!desk) desk = CreateDesktopW(deskname, NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!desk) { llog(L"CreateDesktop %s failed %lu", deskname, GetLastError()); return 3; }

    /* RVA of os2i_shim_init */
    shim = LoadLibraryExW(c.shim_path, NULL, DONT_RESOLVE_DLL_REFERENCES);
    initp = shim ? GetProcAddress(shim, "os2i_shim_init") : NULL;
    if (!initp) { llog(L"shim %s has no os2i_shim_init (%lu)", c.shim_path, GetLastError()); return 3; }
    init_rva = (DWORD)((BYTE *)initp - (BYTE *)shim);

    /* the command line: everything after <seconds>, re-quoted */
    cl = 1;
    for (i = 4; i < argc; i++) cl += wcslen(argv[i]) + 3;
    cmd = (WCHAR *)calloc(cl, sizeof(WCHAR));
    for (i = 4; i < argc; i++) {
        if (i > 4) wcscat(cmd, L" ");
        if (wcschr(argv[i], L' ') || !argv[i][0]) { wcscat(cmd, L"\""); wcscat(cmd, argv[i]); wcscat(cmd, L"\""); }
        else wcscat(cmd, argv[i]);
    }

    sa.nLength = sizeof sa;
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;
    hout = CreateFileW(outpath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_ALWAYS, 0, NULL);

    /* no error boxes from the loader or critical errors; inherited by every child */
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);

    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    si.lpDesktop = c.desktop;
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = NULL;
    si.hStdOutput = hout;
    si.hStdError = hout;
    llog(L"run %s job %s desktop %s", argv[2], jobname, c.desktop);
    llog(L"cmd: %s", cmd);
    /* CREATE_NO_WINDOW: a console without a window. A new console *with* a window is handed to
       the default terminal (Windows Terminal), which opens it on the user's desktop whatever
       lpDesktop says. AttachConsole + Ctrl+C still work on a windowless console. */
    if (!CreateProcessW(NULL, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED | CREATE_NO_WINDOW, NULL,
                        NULL, &si, &pi)) {
        llog(L"CreateProcess failed %lu", GetLastError());
        return 4;
    }
    if (!AssignProcessToJobObject(hjob, pi.hProcess)) {
        llog(L"AssignProcessToJobObject failed %lu", GetLastError());
        TerminateProcess(pi.hProcess, 1);
        return 4;
    }
    {
        WCHAR img[MAX_PATH];
        DWORD n = MAX_PATH;
        QueryFullProcessImageNameW(pi.hProcess, 0, img, &n);
        if (!os2i_inject(pi.hProcess, c.shim_path, init_rva, runconf, err, 256)) {
            llog(L"shim injection into root failed: %s; killed", err);
            TerminateJobObject(hjob, 1);
            return 5;
        }
        llog(L"root pid %lu %s (shim in)", pi.dwProcessId, img);
    }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);

    start = GetTickCount();
    for (;;) {
        DWORD msg = 0, elapsed;
        ULONG_PTR key;
        LPOVERLAPPED ov = NULL;
        if (GetQueuedCompletionStatus(port, &msg, &key, &ov, 500)) {
            DWORD pid = (DWORD)(ULONG_PTR)ov;
            WCHAR name[MAX_PATH];
            if (msg == JOB_OBJECT_MSG_NEW_PROCESS) { pid_name(pid, name, MAX_PATH); llog(L"+ pid %lu %s", pid, name); }
            else if (msg == JOB_OBJECT_MSG_EXIT_PROCESS) llog(L"- pid %lu exited", pid);
            else if (msg == JOB_OBJECT_MSG_ABNORMAL_EXIT_PROCESS) llog(L"- pid %lu exited abnormally", pid);
            else if (msg == JOB_OBJECT_MSG_ACTIVE_PROCESS_ZERO) { llog(L"job empty"); break; }
            continue;
        }
        if (!aborted && GetTickCount() - lastpoll >= 1000) {
            WCHAR why[256];
            lastpoll = GetTickCount();
            if (socket_tripwire(hjob, why, 256) || GetFileAttributesW(abortpath) != INVALID_FILE_ATTRIBUTES) {
                if (GetFileAttributesW(abortpath) != INVALID_FILE_ATTRIBUTES) lstrcpyW(why, L"ABORT file (window/firewall tripwire, or shim tripwire: see shim.log)");
                llog(L"TRIPWIRE: %s; terminating the job", why);
                TerminateJobObject(hjob, 0xDEAD);
                aborted = 1;
                HANDLE ab = CreateFileW(abortpath, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL);
                if (ab != INVALID_HANDLE_VALUE) CloseHandle(ab);
                continue;
            }
        }
        elapsed = (GetTickCount() - start) / 1000;
        if (!stopping && ((seconds && elapsed >= seconds) || GetFileAttributesW(stoppath) != INVALID_FILE_ATTRIBUTES)) {
            llog(L"stop requested (%s); Ctrl+C to root", seconds && elapsed >= seconds ? L"time" : L"STOP file");
            FreeConsole();
            if (AttachConsole(pi.dwProcessId)) {
                SetConsoleCtrlHandler(NULL, TRUE);
                GenerateConsoleCtrlEvent(CTRL_C_EVENT, 0);
                FreeConsole();
            } else
                llog(L"AttachConsole failed %lu", GetLastError());
            stopping = GetTickCount();
        }
        if (stopping && GetTickCount() - stopping > 30000) {
            llog(L"grace period over; terminating the job");
            TerminateJobObject(hjob, 1);
            stopping = GetTickCount() + 600000;
        }
    }
    {
        DWORD code = 0;
        GetExitCodeProcess(pi.hProcess, &code);
        llog(L"root exit code 0x%08lx", code);
    }
    CloseHandle(hjob);
    CloseDesktop(desk);
    return 0;
}
