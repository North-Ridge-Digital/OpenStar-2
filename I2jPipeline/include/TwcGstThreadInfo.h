/* ===========================================================================
 * TwcGstThreadInfo.h - per-thread bookkeeping + thread manager for the TWC
 *              IntelliStar 2 HD I2 Pipeline (I2jGstLib).  Reconstructed from
 *              DWARF of I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2).
 *
 * TwcGstThreadInfo records one OS thread (display name, thread id, Win32
 * HANDLE, an approximate stack anchor and the FILETIME CPU accounting set).
 * TwcGstThreadMgr keeps a GSList of them under a GMutex and provides the
 * "threads" debug/telnet commands: register named threads (with optional
 * priority overrides matched by pattern), discover unnamed ones via the
 * Toolhelp32 snapshot, print per-thread CPU% (user/kernel/total, normalized
 * by CPU count), print thread priorities, and prune dead threads.
 *
 * Traceability
 * ------------
 * Types   : DWARF _twcanon_5db TwcGstThreadInfo (TwcGstThreadInfo.h:13,
 *           typedef :26), _twcanon_695 TwcGstThreadPriOverride (:48, :52),
 *           _twcanon_6da TwcGstThreadMgr (:55, :60) -
 *           include_raw/hd/types_twc.h:2279-2301
 * Original: ../I2jGstLib/TwcGstThreadInfo.c / TwcGstThreadInfo.h
 * INFERRED: struct tags (originals anonymous).
 * ========================================================================= */

#ifndef TWCGSTTHREADINFO_H
#define TWCGSTTHREADINFO_H

#include <glib.h>    /* GMutex, GSList, gchar, gint64 */
#include <windows.h> /* HANDLE, FILETIME, DWORD */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* DWARF: ../I2jGstLib/TwcGstThreadInfo.h:13  (size 56) */

/* DWARF: ../I2jGstLib/TwcGstThreadInfo.h:48  (size 8) - name-terminated
 * priority-override table: g_pattern_match_simple(name, registered_name)
 * matches => TwcShmThread_SetPriByTid(lvl, tid). */

/* DWARF: ../I2jGstLib/TwcGstThreadInfo.h:55  (size 12) */

/* --- thread record -------------------------------------------------- */
/* .c:23  ea=0x4013b0  Open the thread handle, snapshot times/stack anchor. */
void TwcGstThreadInfo_Init(TwcGstThreadInfo *self, const char *name_, int id_);
/* .c:42  ea=0x401430  Free name, close handle, free the record. */
void TwcGstThreadInfo_Destroy(TwcGstThreadInfo *self);
/* .c:60  ea=0x40145c  Update + report CPU% since the last call (see .c). */
void TwcGstThreadInfo_Print(TwcGstThreadInfo *self, double *uPct_, double *kPct_, double thresh);
/* .c:112 ea=0x401674  Print all (optionally pattern-filtered) + totals. */
void TwcGstThreadInfo_PrintList(GSList *thread_infos, const char *wild_);
/* .c:149 ea=0x401830  "ID=%5d: pri=%3d %s" listing. */
void TwcGstThreadInfo_PrintPriorityList(GSList *thread_infos, const char *wild);
/* .c:169 ea=0x4018dc  Drop entries whose thread has exited. */
void TwcGstThreadInfo_RemoveDeadThreads(GSList *thread_infos);

/* --- manager --------------------------------------------------------- */
/* .c:211 ea=0x401964 */
void TwcGstThreadMgr_Init(TwcGstThreadMgr *self, TwcGstThreadPriOverride *pri_tab);
/* .c:222 ea=0x401988  Add a named thread, applying pri_tab overrides. */
void TwcGstThreadMgr_RegisterThread(TwcGstThreadMgr *self, const char *name, int id);
/* .c:252 ea=0x401a88  Add id as "?-NN" unless already registered. */
void TwcGstThreadMgr_RegisterUnknownThread(TwcGstThreadMgr *self, int id);
/* .c:289 ea=0x401ba4  Toolhelp32 sweep: register all threads of this
 * process that are not yet known.  Returns 1 on a successful sweep. */
int TwcGstThreadMgr_AddAllThreads(TwcGstThreadMgr *self);
/* .c:332 ea=0x401d84  Locked TwcGstThreadInfo_PrintList. */
void TwcGstThreadMgr_PrintThreads(TwcGstThreadMgr *self, const char *wild);
/* .c:344 ea=0x401dc8  Locked TwcGstThreadInfo_PrintPriorityList. */
void TwcGstThreadMgr_PrintThreadPrioritys(TwcGstThreadMgr *self, const char *wild);
/* .c:356 ea=0x401ea4  Locked TwcGstThreadInfo_RemoveDeadThreads. */
void TwcGstThreadMgr_RemoveDeadThreads(TwcGstThreadMgr *self);

#endif /* TWCGSTTHREADINFO_H */
