/*
 * Kernel-mode run-time pieces that WDK 7600 linked from BufferOverflowK.lib for an x86 driver
 * (gs_support.c, secchk.c, gs_report.c in the original PDBs) and that WDK 10.0.26100 does not
 * ship for x86. Behaviour follows the originals' copies:
 *   ___security_init_cookie  tsii_bus.sys 0x21B8D   seed from KeTickCount, default 0xBB40E64E
 *   @__security_check_cookie@4 0x1B698            compare, else report
 *   ___report_gsfailure      0x1B6AD              KeBugCheckEx(0xF7, cookie, ~cookie, complement, 0)
 * plus ___guard_check_icall_fptr, which the WDK 10 WdfDriverEntry.lib stub references.
 *
 * KeTickCount: the generated ntoskrnl.lib (build/implib) carries it as a DATA import
 * (__imp__KeTickCount, as the originals import it). WDK 10's x86 KeQueryTickCount macro reads
 * *(PKSYSTEM_TIME *)&KeTickCount, i.e. expects _KeTickCount to be the import slot, which is what
 * Microsoft's x86 ntoskrnl.lib provides; the alternatename below gives the same.
 * __except_handler4 and its helpers come from the MSVC static libvcruntime.lib (chandler4.c,
 * exsup4.asm), as the original's came from the WDK 7600 CRT objects of the same names.
 *
 * Library code: not part of the 3D Crew's sources; tools/verify.py normalises it away.
 */
#include <ntddk.h>

#pragma comment(linker, "/alternatename:_KeTickCount=__imp__KeTickCount")

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E

ULONG_PTR __security_cookie = DEFAULT_SECURITY_COOKIE;
ULONG_PTR __security_cookie_complement = ~(ULONG_PTR)DEFAULT_SECURITY_COOKIE;

DECLSPEC_NORETURN void __cdecl __report_gsfailure(ULONG_PTR StackCookie)
{
    KeBugCheckEx(0xF7, StackCookie, __security_cookie, __security_cookie_complement, 0);
}

/* v143 /GS range check on fixed-size local arrays (not in the 2012 compiler, so no original
   counterpart): same bugcheck as a cookie failure, sub-code 8 (FAST_FAIL_RANGE_CHECK_FAILURE) */
DECLSPEC_NORETURN void __cdecl __report_rangecheckfailure(void)
{
    KeBugCheckEx(0xF7, 8, __security_cookie, __security_cookie_complement, 0);
}

void __fastcall __security_check_cookie(ULONG_PTR StackCookie)
{
    if (StackCookie != __security_cookie)
        __report_gsfailure(StackCookie);
}

void __cdecl __security_init_cookie(void)
{
    if (__security_cookie == 0 || __security_cookie == DEFAULT_SECURITY_COOKIE) {
        __security_cookie = (ULONG_PTR)&__security_cookie ^ (*(PKSYSTEM_TIME *)&KeTickCount)->LowPart;
        if (__security_cookie == 0)
            __security_cookie = DEFAULT_SECURITY_COOKIE;
    }
    __security_cookie_complement = ~__security_cookie;
}

static void __fastcall KmrtCheckICallNop(ULONG_PTR Target) { UNREFERENCED_PARAMETER(Target); }
void* __guard_check_icall_fptr = (void*)KmrtCheckICallNop;

/* Referenced by libvcruntime's chandler4.obj (__except_handler4); user-mode concerns only. */
int __cdecl _filter_x86_sse2_floating_point_exception(int ExceptionCode) { return ExceptionCode; }
int __cdecl _IsNonwritableInCurrentImage(void *Target) { UNREFERENCED_PARAMETER(Target); return 0; }
