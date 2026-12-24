/* hiddesk.c -- run a program on a separate, invisible desktop.
 *
 * usage: hiddesk.exe <timeout s> <program> [args...]
 *
 * The test harness (run_cli_tests.sh) starts both the original and the
 * rebuilt I2JPipeline.exe through this launcher so that no window or dialog
 * can appear on the user's desktop.  Example: TwcShmMemory_Init (original
 * 0x4044dc, src/TwcShmIpc.c) shows MessageBoxA "Can't create shared Memory /
 * Might need to run as administrator" and waits for OK when
 * CreateFileMappingA("Global\\TwcShmMem...") fails, which it does in a
 * non-elevated process (the Global\ namespace needs SeCreateGlobalPrivilege;
 * on the unit the pipeline runs as a service/administrator).  On the hidden
 * desktop the box is created but nobody sees it; the program blocks until
 * the timeout, exactly as it would with nobody pressing OK.
 *
 * Nothing is elevated and no privilege or policy is changed: CreateDesktop
 * in the caller's own window station needs no special rights.
 *
 * stdin/stdout/stderr are passed through.  Exit code: the program's, or 124
 * after the timeout (the program is terminated), like timeout(1).
 *
 * Build: i686-w64-mingw32-gcc -O2 -o hiddesk.exe hiddesk.c
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void append_arg(char *cmd, size_t cap, const char *a)
{
    /* quote per the MSVCRT rules: backslashes before a quote are doubled */
    size_t n = strlen(cmd);
    const char *p;
    if (n && n + 1 < cap) cmd[n++] = ' ';
    if (n + 1 < cap) cmd[n++] = '"';
    for (p = a; *p && n + 4 < cap; p++) {
        size_t bs = 0;
        while (p[bs] == '\\') bs++;
        if (p[bs] == '"' || p[bs] == 0) {
            size_t k;
            for (k = 0; k < bs * 2 && n + 2 < cap; k++) cmd[n++] = '\\';
            p += bs;
            if (*p == 0) break;
            cmd[n++] = '\\'; cmd[n++] = '"';
        } else {
            size_t k;
            for (k = 0; k < bs && n + 2 < cap; k++) cmd[n++] = '\\';
            p += bs;
            cmd[n++] = *p;
        }
    }
    if (n + 1 < cap) cmd[n++] = '"';
    cmd[n] = 0;
}

int main(int argc, char **argv)
{
    static char cmd[32768];
    char winsta[256], desk[512];
    HDESK hd;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    DWORD ms, rc = 0, len = 0;
    int i;

    if (argc < 3) {
        fprintf(stderr, "usage: hiddesk <timeout s> <program> [args...]\n");
        return 2;
    }
    ms = (DWORD)(atof(argv[1]) * 1000.0);
    cmd[0] = 0;
    for (i = 2; i < argc; i++) append_arg(cmd, sizeof cmd, argv[i]);

    if (!GetUserObjectInformationA(GetProcessWindowStation(), UOI_NAME, winsta, sizeof winsta, &len))
        strcpy(winsta, "WinSta0");
    hd = CreateDesktopA("I2jTestHidden", NULL, NULL, 0, GENERIC_ALL, NULL);
    if (hd == NULL) {
        fprintf(stderr, "hiddesk: CreateDesktop failed (%lu); not starting the program\n", GetLastError());
        return 2;
    }
    snprintf(desk, sizeof desk, "%s\\I2jTestHidden", winsta);

    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    si.lpDesktop = desk;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    SetHandleInformation(si.hStdInput, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    SetHandleInformation(si.hStdOutput, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    SetHandleInformation(si.hStdError, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);

    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        fprintf(stderr, "hiddesk: CreateProcess failed (%lu)\n", GetLastError());
        CloseDesktop(hd);
        return 127;
    }
    if (WaitForSingleObject(pi.hProcess, ms) == WAIT_TIMEOUT) {
        TerminateProcess(pi.hProcess, 124);
        WaitForSingleObject(pi.hProcess, 5000);
        rc = 124;
    } else {
        GetExitCodeProcess(pi.hProcess, &rc);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseDesktop(hd);
    ExitProcess(rc);
}
