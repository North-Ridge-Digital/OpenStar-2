/* os2integ_multi.exe -- start several programs in one sandbox job, in order.
 *   os2integ_multi <delay ms> <program> [args...] ;; <program> [args...] ;; ...
 * Each program runs with its own folder as working directory (as I2Service starts viz and
 * the pipeline). Waits for all; exits when the first one exits (the launcher then stops the job). */
#include <windows.h>
#include <stdio.h>

int wmain(int argc, wchar_t **argv)
{
    HANDLE h[16];
    int n = 0, i = 2, delay;
    if (argc < 3) { fwprintf(stderr, L"usage: os2integ_multi <delay ms> prog args ;; prog args ...\n"); return 2; }
    delay = _wtoi(argv[1]);
    while (i < argc && n < 16) {
        wchar_t cmd[8192], dir[MAX_PATH], *p;
        STARTUPINFOW si;
        PROCESS_INFORMATION pi;
        int first = i;
        cmd[0] = 0;
        for (; i < argc && wcscmp(argv[i], L";;"); i++) {
            wcscat_s(cmd, 8192, L"\"");
            wcscat_s(cmd, 8192, argv[i]);
            wcscat_s(cmd, 8192, L"\" ");
        }
        i++;
        wcscpy_s(dir, MAX_PATH, argv[first]);
        p = wcsrchr(dir, L'\\');
        if (p) *p = 0;
        ZeroMemory(&si, sizeof si);
        si.cb = sizeof si;
        if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) {
            wprintf(L"multi: start failed %lu: %s\n", GetLastError(), cmd);
            return 3;
        }
        wprintf(L"multi: started pid %lu: %s\n", pi.dwProcessId, cmd);
        fflush(stdout);
        CloseHandle(pi.hThread);
        h[n++] = pi.hProcess;
        if (i < argc) Sleep(delay);
    }
    {
        DWORD w = WaitForMultipleObjects(n, h, FALSE, INFINITE), code = 0;
        GetExitCodeProcess(h[w - WAIT_OBJECT_0], &code);
        wprintf(L"multi: program %lu exited 0x%08lx\n", w - WAIT_OBJECT_0, code);
    }
    return 0;
}
