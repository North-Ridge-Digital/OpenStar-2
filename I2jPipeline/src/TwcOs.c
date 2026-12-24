/* TwcOs.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jGstLib/TwcOs.c
 *
 * PURPOSE: Win32 process-resource probes (memory + CPU) for the pipeline's
 * health/memory logging.  MB conversions use the binary's 2^-20 constant
 * (0.00000095367432).  "Memory" is the process COMMIT charge (PagefileUsage /
 * PeakPagefileUsage from PROCESS_MEMORY_COUNTERS), not the working set -- that
 * is what the decompiled offsets +32/+36 select.
 *
 * KEY STRUCTURES: none of its own; statics hProcess_45130 / hProcess_451438
 * cache the OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ) handles.
 *
 * GStreamer hook-in: none.
 *
 * TRACEABILITY: raw output decomp_raw/hd/TwcOs.c; address comments per function.
 * The SSE moves in the raw (_mm_cvtsi32_si128(...).m128i_i64[0]) are the
 * compiler's zero-extension of the 32-bit counter fields; rewritten as plain
 * casts (arithmetic unchanged).
 */

#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <glib.h>
#include "TwcOs.h"

#define BYTES_PER_MB_INV 0.00000095367432   /* 2^-20, raw constant */
#define QUERY_ACCESS (PROCESS_QUERY_INFORMATION | PROCESS_VM_READ) /* 0x410 */

/* Cached process handles (DWARF statics). */
static HANDLE hProcess_45130;   /* used by TwcOs_MemoryUsedMb */
static HANDLE hProcess_45138;   /* used by TwcOs_CpuSecs */

/* ===========================================================================
 * FUNCTION : TwcOs_PrintMemoryInfo
 * ADDRESS  : 0x0043f554 .. 0x0043f602   (IDA ea 0x43f554)
 * SOURCE   : ../I2jGstLib/TwcOs.c:19
 * SUMMARY  : Print "Mem %8.3f Peak %8.3f" (MB) for the given process
 *            (processID 0 => this process).  Opens/closes its own handle.
 * ========================================================================= */
void TwcOs_PrintMemoryInfo(DWORD processID)
{
    DWORD  pid = (processID == 0) ? GetCurrentProcessId() : processID;
    HANDLE hProcess = OpenProcess(QUERY_ACCESS, FALSE, pid);

    if (hProcess != NULL) {
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc)) != 0)
            g_printerr("Mem %8.3f Peak %8.3f\n",
                       (double)(DWORDLONG)pmc.PagefileUsage * BYTES_PER_MB_INV,
                       (double)(DWORDLONG)pmc.PeakPagefileUsage * BYTES_PER_MB_INV);
        CloseHandle(hProcess);
    }
}

/* ===========================================================================
 * FUNCTION : TwcOs_MemoryUsedMb
 * ADDRESS  : 0x0043f604 .. 0x0043f67e   (IDA ea 0x43f604)
 * SOURCE   : ../I2jGstLib/TwcOs.c:51
 * SUMMARY  : Current committed bytes (PagefileUsage) of this process in MB,
 *            0.0 on failure.  Caches the query handle in hProcess_45130.
 * ========================================================================= */
double TwcOs_MemoryUsedMb(void)
{
    HANDLE hProcess = hProcess_45130;

    if (hProcess == NULL) {
        hProcess = OpenProcess(QUERY_ACCESS, FALSE, GetCurrentProcessId());
        hProcess_45130 = hProcess;
        if (hProcess == NULL)
            return 0.0;
    }
    {
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc)) != 0)
            return (double)(DWORDLONG)pmc.PagefileUsage * BYTES_PER_MB_INV;
    }
    return 0.0;
}

/* ===========================================================================
 * FUNCTION : TwcOs_CpuSecs
 * ADDRESS  : 0x0043f680 .. 0x0043f721   (IDA ea 0x43f680)
 * SOURCE   : ../I2jGstLib/TwcOs.c:89
 * SUMMARY  : Process CPU seconds (kernel + user FILETIMEs / 1e7), 0.0 if no
 *            query handle.  Caches the handle in hProcess_45138.
 * ========================================================================= */
double TwcOs_CpuSecs(void)
{
    HANDLE    hProcess = hProcess_45138;
    FILETIME  CreationTime, ExitTime, KernelTime, UserTime;
    ULARGE_INTEGER k, u;

    if (hProcess == NULL) {
        hProcess = OpenProcess(QUERY_ACCESS, FALSE, GetCurrentProcessId());
        hProcess_45138 = hProcess;
        if (hProcess == NULL)
            return 0.0;
    }
    GetProcessTimes(hProcess, &CreationTime, &ExitTime, &KernelTime, &UserTime);
    k.LowPart  = KernelTime.dwLowDateTime;
    k.HighPart = KernelTime.dwHighDateTime;
    u.LowPart  = UserTime.dwLowDateTime;
    u.HighPart = UserTime.dwHighDateTime;
    return (double)(k.QuadPart + u.QuadPart) / 10000000.0;
}
