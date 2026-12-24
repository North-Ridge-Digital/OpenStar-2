/* TwcOs.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/TwcOs.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * Small Win32 OS-resource helpers used by the pipeline's periodic memory/CPU
 * logging (I2JPipeline memLogSecs / health monitor):
 *   TwcOs_PrintMemoryInfo : one-line dump of the process commit ("Mem") and its
 *                           peak ("Peak"), in MB.
 *   TwcOs_MemoryUsedMb    : current committed bytes (PagefileUsage) in MB.
 *   TwcOs_CpuSecs         : process CPU time (kernel+user) in seconds.
 * Both accessors cache their PROCESS_QUERY_INFORMATION|PROCESS_VM_READ handle.
 */
#ifndef TWC_OS_H
#define TWC_OS_H

#include <windows.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif

void   TwcOs_PrintMemoryInfo(DWORD processID);  /* 0 => current process */
double TwcOs_MemoryUsedMb(void);
double TwcOs_CpuSecs(void);

#ifdef __cplusplus
}
#endif
#endif /* TWC_OS_H */
