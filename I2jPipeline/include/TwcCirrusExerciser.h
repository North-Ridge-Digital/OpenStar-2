/* ===========================================================================
 * TwcCirrusExerciser.h - "CirrusDriverExerciser": background stress thread
 *              for the Cirrus output board's kernel driver (TWC IntelliStar 2
 *              HD I2 Pipeline).  Reconstructed from DWARF of I2JPipeline.exe
 *              (PE32 i386 MinGW/GCC 4.7.0, DWARF v2).
 *
 * The exerciser repeatedly issues DeviceIoControl(IOCTL 0x222016) against the
 * Cirrus device handle with the 12-byte command block self->Args as input,
 * pacing itself with self->SleepMs, while self->Args[0] is non-zero.  Error
 * paths print "CdEx: Error : %d, bytesReturned=%X".  The thread registers
 * with TwcSys_RegisterThread("CdEx", self->ThreadID).
 *
 * Traceability
 * ------------
 * Types   : DWARF _twcanon_e53ca (TwcCirrusExerciser.h:11, typedef at :18) -
 *           include_raw/hd/types_twc.h:4226
 * Original: ../I2jGstLib/TwcCirrusExerciser.c / TwcCirrusExerciser.h
 * INFERRED: struct tag "TwcCirrusExerciser_s" (original was anonymous);
 *           interpretation of Args[0] as the run/enable flag (from the asm
 *           test at ea=0x43f736 and the fact that &Args is the IOCTL input).
 * ========================================================================= */

#ifndef TWCCIRRUSEXERCISER_H
#define TWCCIRRUSEXERCISER_H

#include <windows.h> /* HANDLE, DWORD, LPVOID, LPTHREAD_START_ROUTINE */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* DWARF: ../I2jGstLib/TwcCirrusExerciser.h:11  (size 28, i386) */

/* ../I2jGstLib/TwcCirrusExerciser.c:16  ea=0x43f7f8
 * Zero the object, default SleepMs = 10, store the device handle. */
void TwcCirrusExerciser_Init(TwcCirrusExerciser *self, HANDLE hDevice);

/* ../I2jGstLib/TwcCirrusExerciser.c:69  ea=0x43f818
 * Spawn the worker thread (no-op if already running). */
void TwcCirrusExerciser_Start(TwcCirrusExerciser *self);

/* ../I2jGstLib/TwcCirrusExerciser.c:25  ea=0x43f724
 * Worker thread ("CdEx"): loops forever issuing IOCTL 0x222016.  Never
 * returns (DWARF: __stdcall __noreturn, LPTHREAD_START_ROUTINE shape). */
DWORD WINAPI TwcCirrusExerciser_Thread(LPVOID lpParam /* TwcCirrusExerciser * */);

#endif /* TWCCIRRUSEXERCISER_H */
