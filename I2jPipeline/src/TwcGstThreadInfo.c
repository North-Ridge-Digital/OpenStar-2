/* ===========================================================================
 * TwcGstThreadInfo.c - per-thread registry and CPU accounting (TWC
 *              IntelliStar 2 HD I2 Pipeline, I2jGstLib).
 * ---------------------------------------------------------------------------
 * Purpose in the pipeline
 *   Backs the pipeline's thread monitoring / debug commands (the telnet
 *   "threads" style listings and the TwcSys thread registration):
 *   TwcGstThreadMgr_RegisterThread() is called (via TwcSys_RegisterThread in
 *   I2JPipeline.c) whenever a pipeline thread starts ("CdEx", "Telnet",
 *   ...); unnamed OS threads are discovered with TwcGstThreadMgr_AddAllThreads
 *   (Toolhelp32 snapshot) and named "?-NN".  TwcGstThreadInfo_Print computes
 *   each thread's user/kernel CPU percentage over the interval since its
 *   previous sample (GetThreadTimes FILETIMEs vs wall clock) and prints
 *   "ID=%5d: u/k/t %5.2f %5.2f %5.2f (%5.2f) %s".  Optional priority
 *   overrides (TwcGstThreadPriOverride table, pattern-matched) are applied
 *   at registration through TwcShmThread_SetPriByTid.
 *
 * Key data structures
 *   TwcGstThreadInfo / TwcGstThreadPriOverride / TwcGstThreadMgr - see
 *   include/TwcGstThreadInfo.h.
 *
 * Threshold convention of TwcGstThreadInfo_Print/PrintList (from the asm)
 *   thresh >= 0 : print when total% >= thresh, OR always when the name does
 *                 not start with '?' (63) - i.e. known threads always print.
 *   thresh <  0 : print only when total% >= -thresh.
 *   PrintList parses "[pattern] [thresh]" from its wild_ argument
 *   (default thresh 0.1); a '*' pattern prints everything.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcGstThreadInfo.c
 *               (DWARF v2 CU in I2JPipeline.exe, MinGW/GCC 4.7.0, base 0x400000)
 * Refined from: decomp_raw/hd/TwcGstThreadInfo.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <stdio.h>    /* sprintf, sscanf */
#include <string.h>   /* memset */
#include <glib.h>     /* g_strdup, g_malloc0, g_free, g_slist_*, g_print,
                       * g_strrstr, g_pattern_match_simple, g_mutex_* */
#include <windows.h>  /* OpenThread, GetThreadTimes, CreateToolhelp32Snapshot */
#include <tlhelp32.h> /* THREADENTRY32, Thread32First/Next */
#include "TwcGstThreadInfo.h"

/* Original file-local declarations (DWARF decl lines 13 and 52 of this CU). */
HANDLE WINAPI OpenThread(DWORD dwDesiredAccess, BOOL bInheritHandle, DWORD dwThreadId);  /* stdcall import _OpenThread@12 */
static gint64 FileTimeToI64(FILETIME *ft);

/* From ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:178 (TwcShm CU). */
void TwcShmThread_SetPriByTid(int lvl, int tid);

/* Counter behind the "?-NN" names for auto-discovered threads.
 * Raw name: unk_no_45770. */
static int s_unknown_no;

/* DWARF: ../I2jGstLib/TwcGstThreadInfo.c:52 - FILETIME as 64-bit ticks.
 * (The raw inlines this into TwcGstThreadInfo_Print as SSE-lifted 64-bit
 * arithmetic; restored here under its DWARF name.) */
static gint64 FileTimeToI64(FILETIME *ft)
{
  return *(gint64 *)ft;
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadInfo_Init
 * ADDRESS  : 0x004013b0 .. 0x0040142f   (IDA ea 0x4013b0)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:23
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x89b
 * SUMMARY  : Fill a record: g_strdup(name), id, OpenThread(0x40) handle,
 *            stack anchor = &local, initial GetSystemTimeAsFileTime/
 *            GetThreadTimes samples.
 * ========================================================================= */
void __cdecl TwcGstThreadInfo_Init(TwcGstThreadInfo *self, const char *name_, int id_)
{
  char dummy;

  self->name = (char *)g_strdup(name_);
  self->id = id_;
  self->handle = OpenThread(0x40u, 0, id_);   /* THREAD_QUERY_INFORMATION */
  self->stack = &dummy;                       /* anchor near the caller's stack */
  GetSystemTimeAsFileTime(&self->last_time);
  GetThreadTimes(self->handle, &self->creation_time, &self->exit_time, &self->kernel_time, &self->user_time);
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadInfo_Destroy
 * ADDRESS  : 0x00401430 .. 0x0040145b   (IDA ea 0x401430)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:42
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x974
 * SUMMARY  : Free the name, close the thread handle, free the record.
 * ========================================================================= */
void __cdecl TwcGstThreadInfo_Destroy(TwcGstThreadInfo *self)
{
  g_free(self->name);
  CloseHandle(self->handle);
  g_free(self);
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadInfo_Print
 * ADDRESS  : 0x0040145c .. 0x00401671   (IDA ea 0x40145c)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:60
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x9af
 * SUMMARY  : Sample the thread's CPU times and report user%/kernel%/total%
 *            (total also divided by the CPU count) per the threshold
 *            convention in the file header.  Always returns the percentages
 *            through uPct_/kPct_ (0/0 when GetThreadTimes fails).
 * ========================================================================= */
void __cdecl TwcGstThreadInfo_Print(TwcGstThreadInfo *self, double *uPct_, double *kPct_, double thresh)
{
  double k_pct;
  double u_pct;
  double total;
  double wall;
  FILETIME now;
  FILETIME kernel_time;
  FILETIME user_time;
  SYSTEM_INFO si;

  k_pct = 0.0;
  u_pct = 0.0;
  GetSystemTimeAsFileTime(&now);
  if ( GetThreadTimes(self->handle, &self->creation_time, &self->exit_time, &kernel_time, &user_time) == 0 )
    goto OUTPUT;                               /* no times available: 0/0 */

  /* Deltas over the interval since the previous sample.  The raw lifts the
   * 64-bit FILETIME subtracts into SSE unpacks; they equal
   * FileTimeToI64(a) - FileTimeToI64(b) (INFERRED equivalence). */
  wall = (double)(FileTimeToI64(&now) - FileTimeToI64(&self->last_time));
  k_pct = 100.0 * (double)(FileTimeToI64(&kernel_time) - FileTimeToI64(&self->kernel_time)) / wall;
  u_pct = (double)(FileTimeToI64(&user_time) - FileTimeToI64(&self->user_time)) * 100.0 / wall;
  self->kernel_time = kernel_time;
  self->user_time = user_time;
  self->last_time = now;
  GetSystemInfo(&si);
  total = u_pct + k_pct;
  if ( thresh >= 0.0 )
  {
    /* Known threads (name not starting with '?', ASCII 63) always print. */
    if ( self->name[0] != 63 || total >= thresh )
      goto PRINT;
    goto OUTPUT;
  }
  if ( total >= -thresh )
  {
PRINT:
    g_print(
      "ID=%5d: u/k/t %5.2f %5.2f %5.2f (%5.2f) %s\n",
      self->id,
      u_pct,
      k_pct,
      total,
      total / (double)si.dwNumberOfProcessors,
      self->name);
  }
OUTPUT:   /* (raw label OUT - clashes with the windows.h OUT macro) */
  *uPct_ = u_pct;
  *kPct_ = k_pct;
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadInfo_PrintList
 * ADDRESS  : 0x00401674 .. 0x0040182e   (IDA ea 0x401674)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:112
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xbce
 * SUMMARY  : Parse "[pattern] [thresh]" from wild_, print matching threads
 *            via TwcGstThreadInfo_Print ('*' or empty pattern = all), then
 *            the totals line "          u/k/t ...".
 * ========================================================================= */
void __cdecl TwcGstThreadInfo_PrintList(GSList *thread_infos, const char *wild_)
{
  GSList *it;
  TwcGstThreadInfo *data;
  double ut;
  double kt;
  double thresh;
  double u;
  double k;
  SYSTEM_INFO si;
  char wild_buf[284];

  thresh = 0.1;
  /* NOTE (faithful): sscanf("%s") is unbounded into wild_buf[284]. */
  if ( wild_ == NULL || *wild_ == 0 || (sscanf(wild_, "%s %lf", wild_buf, &thresh), wild_buf[0] == 42) )
  {
    /* No pattern, or pattern '*': print every thread. */
    if ( thread_infos != NULL )
    {
      it = thread_infos;
      kt = 0.0;
      ut = 0.0;
      do
      {
        TwcGstThreadInfo_Print((TwcGstThreadInfo *)it->data, &u, &k, thresh);
        ut = ut + u;
        kt = kt + k;
        it = it->next;
      }
      while ( it != NULL );
      goto TOTALS;
    }
  }
  else
  {
    /* Pattern filter: substring match against the thread names. */
    if ( thread_infos == NULL )
      goto ZERO;
    it = thread_infos;
    kt = 0.0;
    ut = 0.0;
    do
    {
      data = (TwcGstThreadInfo *)it->data;
      if ( wild_buf[0] == 0 || g_strrstr(data->name, wild_buf) != NULL )
      {
        TwcGstThreadInfo_Print(data, &u, &k, thresh);
        ut = ut + u;
        kt = kt + k;
      }
      it = it->next;
    }
    while ( it != NULL );
    goto TOTALS;
  }
ZERO:
  kt = 0.0;
  ut = 0.0;
TOTALS:
  GetSystemInfo(&si);
  g_print(
    "          u/k/t %5.2f %5.2f %5.2f (%5.2f)\n",
    ut,
    kt,
    ut + kt,
    (ut + kt) / (double)si.dwNumberOfProcessors);
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadInfo_PrintPriorityList
 * ADDRESS  : 0x00401830 .. 0x004018dc   (IDA ea 0x401830)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:149
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xdda
 * SUMMARY  : "ID=%5d: pri=%3d %s" listing of GetThreadPriority(handle),
 *            optionally filtered by substring match on the name.
 * ========================================================================= */
void __cdecl TwcGstThreadInfo_PrintPriorityList(GSList *thread_infos, const char *wild)
{
  GSList *it;
  TwcGstThreadInfo *data;
  int prio;

  /* (The raw duplicates the loop for wild == NULL; combined here - same
   * output.  INFERRED restructuring.) */
  for ( it = thread_infos; it != NULL; it = it->next )
  {
    data = (TwcGstThreadInfo *)it->data;
    if ( wild != NULL && *wild != 0 && g_strrstr(data->name, wild) == NULL )
      continue;
    prio = GetThreadPriority(data->handle);
    g_print("ID=%5d: pri=%3d %s\n", data->id, prio, data->name);
  }
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadInfo_RemoveDeadThreads
 * ADDRESS  : 0x004018dc .. 0x00401964   (IDA ea 0x4018dc)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:169
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xeea
 * SUMMARY  : Walk the list; when GetExitCodeThread != 259 (STILL_ACTIVE),
 *            free the record and unlink the node.
 * ========================================================================= */
void __cdecl TwcGstThreadInfo_RemoveDeadThreads(GSList *thread_infos)
{
  GSList *prev;
  TwcGstThreadInfo *data;
  GSList *next;
  GSList *it;
  DWORD exitCode;

  /* INFERRED init (see note): the raw leaves 'prev' uninitialized until the
   * first surviving node is seen, then passes it to g_slist_delete_link()
   * even for a dead head node. */
  prev = NULL;
  it = thread_infos;
  if ( thread_infos != NULL )
  {
    do
    {
      while ( 1 )
      {
        data = (TwcGstThreadInfo *)it->data;
        exitCode = 0;
        next = it->next;
        GetExitCodeThread(data->handle, &exitCode);
        if ( exitCode == 259 )               /* STILL_ACTIVE: keep */
          break;
        g_free(data->name);
        CloseHandle(data->handle);
        g_free(data);
        g_slist_delete_link(prev, it);
        it = next;
        if ( next == NULL )
          return;
      }
      prev = it;
      it = next;
    }
    while ( next != NULL );
  }
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadMgr_Init
 * ADDRESS  : 0x00401964 .. 0x00401988   (IDA ea 0x401964)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:211
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfa9
 * SUMMARY  : Zero the manager, store the priority-override table, create the
 *            GMutex.
 * ========================================================================= */
void __cdecl TwcGstThreadMgr_Init(TwcGstThreadMgr *self, TwcGstThreadPriOverride *pri_tab)
{
  memset(self, 0, sizeof(TwcGstThreadMgr));
  self->pri_tab = pri_tab;
  self->lock = g_mutex_new();
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadMgr_RegisterThread
 * ADDRESS  : 0x00401988 .. 0x00401a85   (IDA ea 0x401988)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:222
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1004
 * SUMMARY  : Apply every pri_tab entry whose pattern matches name (via
 *            TwcShmThread_SetPriByTid), create the 56-byte record (same
 *            fields as TwcGstThreadInfo_Init) and append it to thread_infos
 *            under the lock.
 * ========================================================================= */
void __cdecl TwcGstThreadMgr_RegisterThread(TwcGstThreadMgr *self, const char *name, int id)
{
  TwcGstThreadInfo *rec;
  TwcGstThreadPriOverride *pri_tab;
  char dummy;

  rec = (TwcGstThreadInfo *)g_malloc0(56);   /* sizeof(TwcGstThreadInfo) */
  /* All matching override entries apply (the raw loops with break/continue
   * per entry; equivalent loop - INFERRED restructuring). */
  for ( pri_tab = self->pri_tab; pri_tab->name != NULL; ++pri_tab )
  {
    if ( g_pattern_match_simple(pri_tab->name, name) != 0 )
      TwcShmThread_SetPriByTid(pri_tab->lvl, id);
  }
  rec->name = g_strdup(name);
  rec->id = id;
  rec->handle = OpenThread(0x40u, 0, id);
  rec->stack = &dummy;
  GetSystemTimeAsFileTime(&rec->last_time);
  GetThreadTimes(rec->handle, &rec->creation_time, &rec->exit_time, &rec->kernel_time, &rec->user_time);
  g_mutex_lock(self->lock);
  self->thread_infos = (GSList *)g_slist_append(self->thread_infos, rec);
  g_mutex_unlock(self->lock);   /* (raw carried a spurious cast on the arg) */
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadMgr_RegisterUnknownThread
 * ADDRESS  : 0x00401a88 .. 0x00401ba1   (IDA ea 0x401a88)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:252
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1241
 * SUMMARY  : Add id as "?-NN" (NN = ++s_unknown_no) unless a record for it
 *            already exists (checked under the lock; the record itself is
 *            built outside it - kept faithful).
 * ========================================================================= */
void __cdecl TwcGstThreadMgr_RegisterUnknownThread(TwcGstThreadMgr *self, int id)
{
  GSList *it;
  TwcGstThreadInfo *rec;
  char dummy;
  char unk_name[38];

  if ( self->lock != NULL )
  {
    g_mutex_lock(self->lock);
    it = self->thread_infos;
    if ( it != NULL )
    {
      while ( ((TwcGstThreadInfo *)it->data)->id != id )
      {
        it = it->next;
        if ( it == NULL )
          goto NOT_FOUND;
      }
      g_mutex_unlock(self->lock);            /* already registered */
    }
    else
    {
NOT_FOUND:
      g_mutex_unlock(self->lock);
      rec = (TwcGstThreadInfo *)g_malloc0(56);
      sprintf(unk_name, "?-%2d", ++s_unknown_no);
      rec->name = g_strdup(unk_name);
      rec->id = id;
      rec->handle = OpenThread(0x40u, 0, id);
      rec->stack = &dummy;
      GetSystemTimeAsFileTime(&rec->last_time);
      GetThreadTimes(rec->handle, &rec->creation_time, &rec->exit_time, &rec->kernel_time, &rec->user_time);
      g_mutex_lock(self->lock);
      self->thread_infos = (GSList *)g_slist_append(self->thread_infos, rec);
      g_mutex_unlock(self->lock);
    }
  }
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadMgr_AddAllThreads
 * ADDRESS  : 0x00401ba4 .. 0x00401d83   (IDA ea 0x401ba4)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:289
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13dc
 * SUMMARY  : Toolhelp32 thread snapshot: register every thread of this
 *            process not yet in thread_infos as "?-NN".  Returns 1 after a
 *            successful sweep, 0 on snapshot/enumeration failure.
 * ========================================================================= */
int __cdecl TwcGstThreadMgr_AddAllThreads(TwcGstThreadMgr *self)
{
  DWORD pid;
  HANDLE snap;
  GSList *it;
  TwcGstThreadInfo *rec;
  DWORD dwThreadId;
  char dummy;
  char buf[10];
  THREADENTRY32 te32;

  pid = GetCurrentProcessId();
  snap = CreateToolhelp32Snapshot(4u, 0);    /* TH32CS_SNAPTHREAD */
  if ( snap == (HANDLE)-1 )
    return 0;
  te32.dwSize = 28;                          /* sizeof(THREADENTRY32) */
  if ( Thread32First(snap, &te32) != 0 )
  {
    do
    {
      if ( te32.th32OwnerProcessID == pid && self->lock != NULL )
      {
        dwThreadId = te32.th32ThreadID;
        g_mutex_lock(self->lock);
        it = self->thread_infos;
        if ( it != NULL )
        {
          while ( dwThreadId != ((TwcGstThreadInfo *)it->data)->id )
          {
            it = it->next;
            if ( it == NULL )
              goto NOT_KNOWN;
          }
          g_mutex_unlock(self->lock);        /* already registered */
        }
        else
        {
NOT_KNOWN:
          g_mutex_unlock(self->lock);
          rec = (TwcGstThreadInfo *)g_malloc0(56);
          ++s_unknown_no;
          sprintf(buf, "?-%2d", s_unknown_no);
          rec->name = g_strdup(buf);
          rec->id = dwThreadId;
          rec->handle = OpenThread(0x40u, 0, dwThreadId);
          rec->stack = &dummy;
          GetSystemTimeAsFileTime(&rec->last_time);
          GetThreadTimes(rec->handle, &rec->creation_time, &rec->exit_time, &rec->kernel_time, &rec->user_time);
          g_mutex_lock(self->lock);
          self->thread_infos = (GSList *)g_slist_append(self->thread_infos, rec);
          g_mutex_unlock(self->lock);
        }
      }
    }
    while ( Thread32Next(snap, &te32) != 0 );
    CloseHandle(snap);
    return 1;
  }
  else
  {
    CloseHandle(snap);
    return 0;
  }
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadMgr_PrintThreads
 * ADDRESS  : 0x00401d84 .. 0x00401dc6   (IDA ea 0x401d84)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:332
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x164e
 * SUMMARY  : Locked TwcGstThreadInfo_PrintList(self->thread_infos, wild).
 * ========================================================================= */
void __cdecl TwcGstThreadMgr_PrintThreads(TwcGstThreadMgr *self, const char *wild)
{
  if ( self->lock != NULL )
  {
    g_mutex_lock(self->lock);
    TwcGstThreadInfo_PrintList(self->thread_infos, wild);
    g_mutex_unlock(self->lock);
  }
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadMgr_PrintThreadPrioritys
 * ADDRESS  : 0x00401dc8 .. 0x00401ea4   (IDA ea 0x401dc8)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:344
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x16ca
 * SUMMARY  : Locked TwcGstThreadInfo_PrintPriorityList(self->thread_infos,
 *            wild).
 * ========================================================================= */
void __cdecl TwcGstThreadMgr_PrintThreadPrioritys(TwcGstThreadMgr *self, const char *wild)
{
  if ( self->lock != NULL )
  {
    g_mutex_lock(self->lock);
    TwcGstThreadInfo_PrintPriorityList(self->thread_infos, wild);
    /* (The raw unlocks through a reinterpreted self pointer; it is
     * self->lock, the first member - normalized.) */
    g_mutex_unlock(self->lock);
  }
}

/* ===========================================================================
 * FUNCTION : TwcGstThreadMgr_RemoveDeadThreads
 * ADDRESS  : 0x00401ea4 .. 0x00401f52   (IDA ea 0x401ea4)
 * SOURCE   : ../I2jGstLib/TwcGstThreadInfo.c:356
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17df
 * SUMMARY  : Locked TwcGstThreadInfo_RemoveDeadThreads(self->thread_infos).
 * ========================================================================= */
void __cdecl TwcGstThreadMgr_RemoveDeadThreads(TwcGstThreadMgr *self)
{
  if ( self->lock != NULL )
  {
    g_mutex_lock(self->lock);
    TwcGstThreadInfo_RemoveDeadThreads(self->thread_infos);
    g_mutex_unlock(self->lock);   /* (raw unlocks *self, i.e. self->lock) */
  }
}
