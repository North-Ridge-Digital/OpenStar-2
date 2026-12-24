/* ===========================================================================
 * TwcCirrusExerciser.c - "CirrusDriverExerciser" stress thread (I2 Pipeline,
 *              TWC IntelliStar 2 HD).
 * ---------------------------------------------------------------------------
 * Purpose in the pipeline
 *   Debug/stress tool for the Cirrus output board driver: a dedicated thread
 *   ("CdEx") hammers DeviceIoControl(IOCTL 0x222016) with the 12-byte
 *   self->Args block as fast as self->SleepMs allows, for as long as
 *   Args[0] != 0.  It is started from the pipeline's debug-command console
 *   (cf. the PROP_DEBUG_STR "debug command" property) to exercise the Cirrus
 *   driver path ("I2jPipeline_CirrusDriverExerciser", per the CreateThread
 *   failure message).
 *
 * Key data structures
 *   TwcCirrusExerciser - see include/TwcCirrusExerciser.h (DWARF 28 bytes).
 *
 * Win32 usage (not GStreamer)
 *   CreateThread() + DeviceIoControl() against the Cirrus device HANDLE;
 *   TwcSys_RegisterThread() names the thread for the TWC thread manager.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcCirrusExerciser.c
 *               (DWARF v2 CU in I2JPipeline.exe, MinGW/GCC 4.7.0, base 0x400000)
 * Refined from: decomp_raw/hd/TwcCirrusExerciser.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <string.h>  /* memset */
#include <windows.h> /* Sleep, CreateThread, DeviceIoControl, GetLastError */
#include <glib.h>    /* g_print, g_printerr */
#include "TwcCirrusExerciser.h"

/* From ../I2jGstLib/TwcSys.h:32 (TwcSys CU) - names the current thread. */
void TwcSys_RegisterThread(const char *name, int id);

/* ===========================================================================
 * FUNCTION : TwcCirrusExerciser_Thread
 * ADDRESS  : 0x0043f724 .. 0x0043f7f6   (IDA ea 0x43f724)
 * SOURCE   : ../I2jGstLib/TwcCirrusExerciser.c:25
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe545a
 * SUMMARY  : Endless worker loop: while Args[0] != 0, issue IOCTL 0x222016
 *            (input = 12-byte Args) every SleepMs, logging failures; when
 *            disabled, idle-poll every 100 ms.
 * ========================================================================= */
/* (raw attribute: __noreturn - a MinGW.org macro; spelled out for toolchain
 * portability) */
DWORD WINAPI __attribute__((noreturn)) TwcCirrusExerciser_Thread(LPVOID lpParam)
{
  /* DWARF types this parameter as LPVOID; the asm indexes it as the
   * TwcCirrusExerciser object (offsets +0/+8/+12/+24 match the DWARF
   * layout exactly).  INFERRED: retype via a typed local. */
  TwcCirrusExerciser *self = (TwcCirrusExerciser *)lpParam;
  ULONG bytesReturned;

  TwcSys_RegisterThread("CdEx", self->ThreadID);
  while ( 1 )
  {
    bytesReturned = 0;
    if ( self->Args[0] != 0 )                       /* enabled? */
    {
      while ( 1 )
      {
        if ( self->SleepMs != 0 )
          Sleep(self->SleepMs);                     /* pace the hammering */
        if ( DeviceIoControl(
               self->hDevice,
               0x222016u,                           /* Cirrus driver IOCTL
                                                     * (device-specific code;
                                                     * decode unknown) */
               self->Args,                           /* lpInBuffer  = &Args[0] */
               0xCu,                                /* nInBufferSize = 12    */
               NULL,                                /* lpOutBuffer = none    */
               0,
               &bytesReturned,
               NULL) != 0 )
          break;                                    /* success: re-check pace */
        /* Failure: report GetLastError() and how many bytes the driver
         * claimed, then retry unless the exerciser was disabled. */
        g_print("CdEx: Error : %d, bytesReturned=%X\n",
                (int)GetLastError(), (unsigned int)bytesReturned);
        bytesReturned = 0;
        if ( self->Args[0] == 0 )
          goto IDLE;                                /* disabled while running */
      }
    }
    else
    {
IDLE:
      Sleep(0x64u);                                 /* idle poll: 100 ms */
    }
  }
}

/* ===========================================================================
 * FUNCTION : TwcCirrusExerciser_Init
 * ADDRESS  : 0x0043f7f8 .. 0x0043f817   (IDA ea 0x43f7f8)
 * SOURCE   : ../I2jGstLib/TwcCirrusExerciser.c:16
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe5580
 * SUMMARY  : memset the object to 0, set SleepMs = 10 ms, store the Cirrus
 *            device handle.
 * ========================================================================= */
void __cdecl TwcCirrusExerciser_Init(TwcCirrusExerciser *self, HANDLE hDevice)
{
  memset(self, 0, sizeof(TwcCirrusExerciser));
  self->SleepMs = 10;
  self->hDevice = hDevice;
}

/* ===========================================================================
 * FUNCTION : TwcCirrusExerciser_Start
 * ADDRESS  : 0x0043f818 .. 0x0043f876   (IDA ea 0x43f818)
 * SOURCE   : ../I2jGstLib/TwcCirrusExerciser.c:69
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe55d0
 * SUMMARY  : Create the "CdEx" worker thread once (guard: ThreadHandle ==
 *            NULL); on failure print the "I2jPipeline_CirrusDriverExerciser"
 *            error.
 * ========================================================================= */
void __cdecl TwcCirrusExerciser_Start(TwcCirrusExerciser *self)
{
  HANDLE Thread;

  if ( self->ThreadHandle == NULL )
  {
    Thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)TwcCirrusExerciser_Thread, self, 0, &self->ThreadID);
    self->ThreadHandle = Thread;
    if ( Thread == NULL )
      /* INFERRED: the odd (I2JPipeline *) cast in the raw output is
       * decompiler noise for the string literal argument of the variadic
       * g_printerr(); the format string is the feature's error message. */
      g_printerr("I2jPipeline_CirrusDriverExerciser: Can't create thread\n");
  }
}
