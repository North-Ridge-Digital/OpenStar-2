/* ===========================================================================
 * TwcLeakCheck.c -- debug allocation tracker (GLib GMemVTable wrapper).
 *
 * Purpose in the pipeline
 * -----------------------
 * Debug build facility for the IntelliStar 2 HD pipeline: replaces the GLib
 * allocator vtable so every malloc/realloc/free is accounted in a live-entry
 * table.  A debug command (TwcLeakCheck_Dump, wired to the telnet/console
 * command parser of I2JPipeline.c) prints allocator counters plus the
 * allocations made in a time-stamp window as 16-byte hex+ascii previews, and
 * can arm a targeted breakpoint trap for future allocations matching a stack
 * address pattern and/or a size.  Tracking starts `delay_secs` after startup
 * (TwcLeakCheck_OneHz is driven from the application's 1 Hz timer) so boot
 * allocations are excluded.
 *
 * Key data structures
 * -------------------
 * leakCheck (file-static TwcLeakCheck) -- the singleton tracker state.
 * TwcLeakCheckEntry table is caller-owned (TwcLeakCheck_Init receives it).
 *
 * GStreamer hooks
 * ---------------
 * None (g_mem_set_vtable + glib logging only).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcLeakCheck.c (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcLeakCheck.c (Hex-Rays 9.4 export)
 * Three CU-local statics (DWARF decl lines 56/85/347) were inlined away by the
 * compiler; their bodies are re-expanded from the inline sites (INFER, marked):
 *   TwcLeakCheck_FindEntry, TwcLeakCheck_CheckTrap, TwcLeakCheck_DumpOld.
 * The hex+ascii preview loop of _DumpOld appears in the binary fully unrolled
 * (GCC 4.7 loop unrolling); it is re-rolled here for readability (behavior
 * identical, marked INFER).  `leakCheck` is referenced only in this CU
 * (grep over decomp_raw) -> file-static.  __debugbreak() is the inline
 * int3 the binary has (it imports no DebugBreak; mingw-w64 <intrin.h>
 * provides the intrinsic).  Functions are __cdecl (dropped).
 * =========================================================================== */

#include <stdio.h>       /* printf, sprintf, sscanf */
#include <stdlib.h>      /* malloc, realloc, free, getenv */
#include <string.h>      /* memset */
#include <glib.h>        /* g_printerr, g_ascii_isprint, GMemVTable */
#include <windows.h>
#include <intrin.h>      /* __debugbreak: inline int3 */
#include "TwcLeakCheck.h"

/* The singleton tracker (IDA: leakCheck; only used in this CU). */
static TwcLeakCheck leakCheck;

/* CU-local declarations (DWARF decl lines; inlined away in the binary). */
static TwcLeakCheckEntry *TwcLeakCheck_FindEntry(TwcLeakCheck *self,
                                                 gpointer mem,
                                                 gboolean alloc); /* .c:56 */
static void TwcLeakCheck_CheckTrap(TwcLeakCheck *self,
                                   TwcLeakCheckEntry *ent);        /* .c:85 */
static void TwcLeakCheck_DumpOld(TwcLeakCheck *self, gint s_time,
                                 gint e_time);                     /* .c:347 */

/* ---------------------------------------------------------------------------
 * TwcLeakCheck_FindEntry  (src ../I2jGstLib/TwcLeakCheck.c:56)
 * INFER: static helper, inlined at all three call sites in the binary; body
 * re-expanded from those sites.  Scan the entry table from the top for an
 * entry whose allocation address equals `mem` (callers pass NULL to find a
 * free slot).  When `alloc` is set and no slot matches, append at cur_ents
 * (unless the table is full) and return that slot; otherwise return NULL.
 * --------------------------------------------------------------------------- */
static TwcLeakCheckEntry *TwcLeakCheck_FindEntry(TwcLeakCheck *self,
                                                 gpointer mem, gboolean alloc)
{
  gint i;

  for ( i = self->cur_ents - 1; i >= 0; --i )
    if ( self->ents[i].mem == mem )
      return &self->ents[i];
  if ( alloc == 0 )
    return NULL;
  if ( self->cur_ents >= self->max_ents )
    return NULL;
  i = self->cur_ents++;
  return &self->ents[i];
}

/* ---------------------------------------------------------------------------
 * TwcLeakCheck_CheckTrap  (src ../I2jGstLib/TwcLeakCheck.c:85)
 * INFER: static helper, inlined at the two record sites in the binary; body
 * re-expanded from those sites.  Break into the debugger when a new record
 * matches the armed trap: ((stack_ptr XOR trap) & trap_mask) == 0 and
 * (trap_size == 0 or the size equals trap_size).
 * --------------------------------------------------------------------------- */
static void TwcLeakCheck_CheckTrap(TwcLeakCheck *self, TwcLeakCheckEntry *ent)
{
  if ( (((guintptr)self->trap ^ (guintptr)ent->stack_ptr)
        & (guintptr)self->trap_mask) == 0
    && ( self->trap_size == 0 || ent->size == self->trap_size ) )
  {
    __debugbreak();
  }
}

/* ---------------------------------------------------------------------------
 * TwcLeakCheck_DumpOld  (src ../I2jGstLib/TwcLeakCheck.c:347)
 * INFER: static helper, inlined into TwcLeakCheck_Dump in the binary; body
 * re-expanded from that site (the 16-byte hex+ascii formatting loop is
 * re-rolled from the compiler-unrolled form).  Print every live allocation
 * whose record time_stamp is strictly inside (s_time, e_time) -- at most the
 * first 1000 lines -- followed by a total line.
 * --------------------------------------------------------------------------- */
static void TwcLeakCheck_DumpOld(TwcLeakCheck *self, gint s_time, gint e_time)
{
  TwcLeakCheckEntry *ents;
  gint cur_ents, i, nOld, nBytes, ts;
  char buffer[156];

  TwcLocalMutex_Lock(&self->lock);
  ents = self->ents;
  TwcLocalMutex_Unlock(&self->lock);
  cur_ents = self->cur_ents;
  nOld = 0;
  nBytes = 0;
  for ( i = 0; i < cur_ents; ++i, ++ents )
  {
    const unsigned char *mem = (const unsigned char *)ents->mem;
    if ( ents->mem == NULL )
      continue;
    ts = ents->time_stamp;
    if ( s_time < ts && ts < e_time )
    {
      /* hex + ascii preview of the first 16 bytes (NOTE: mem may legally be
       * shorter than 16 bytes -- the binary reads all 16 unconditionally,
       * behavior preserved). */
      char *p = buffer;
      int k;
      for ( k = 0; k < 16; ++k )
      {
        if ( k != 0 && (k % 4) == 0 )
          *p++ = ' ';
        p += sprintf(p, "%02X", mem[k]);
      }
      *p++ = ' ';
      for ( k = 0; k < 16; ++k )
        p[k] = g_ascii_isprint(mem[k]) ? (char)mem[k] : '.';
      p[16] = '\0';

      if ( nOld <= 999 )
        g_printerr(" Old: sp= %08X, size=%7d, mem=%08X, ts=%5d %s\n",
                   ents->stack_ptr, ents->size, ents->mem, ents->time_stamp,
                   buffer);
      ++nOld;
      nBytes += ents->size;
      cur_ents = self->cur_ents;      /* re-read: the table can still grow */
    }
  }
  g_printerr("Total %2d, bytes=%d\n", nOld, nBytes);
}

/* ---------------------------------------------------------------------------
 * TwcLeakCheck_Free  @ 0x4114d8 .. 0x41155e
 * (src ../I2jGstLib/TwcLeakCheck.c:146)
 * Tracking free(): drop the matching table record (when tracking is on) and
 * free the block.  Called with the tracker lock held semantics (takes it).
 * --------------------------------------------------------------------------- */
void TwcLeakCheck_Free(gpointer mem)
{
  TwcLeakCheckEntry *ent;

  if ( mem == NULL )
    return;
  TwcLocalMutex_Lock(&leakCheck.lock);
  ++leakCheck.frees;
  if ( leakCheck.run != 0 )
  {
    ent = TwcLeakCheck_FindEntry(&leakCheck, mem, FALSE);
    if ( ent != NULL )
      ent->mem = NULL;
  }
  free(mem);
  TwcLocalMutex_Unlock(&leakCheck.lock);
}

/* ---------------------------------------------------------------------------
 * TwcLeakCheck_Realloc  @ 0x411560 .. 0x41170f
 * (src ../I2jGstLib/TwcLeakCheck.c:188)
 * Tracking realloc(): on a moving realloc drop the old record and record the
 * new block; on an in-place realloc refresh the record (size/stack/time).
 * realloc(NULL, n) is counted as a malloc.  If tracking is on and realloc
 * fails (returns NULL) the binary deliberately hits __debugbreak; that
 * behavior is preserved.
 * --------------------------------------------------------------------------- */
gpointer TwcLeakCheck_Realloc(gpointer mem, gsize n_bytes)
{
  gpointer newmem;
  TwcLeakCheckEntry *ent;

  TwcLocalMutex_Lock(&leakCheck.lock);
  ++leakCheck.reallocs;
  newmem = realloc(mem, n_bytes);
  if ( newmem != mem )
  {
    if ( mem != NULL )
    {
      if ( leakCheck.run == 0 )
        goto out;
      ent = TwcLeakCheck_FindEntry(&leakCheck, mem, FALSE);  /* drop old rec */
      if ( ent != NULL )
        ent->mem = NULL;
    }
    else
    {
      ++leakCheck.mallocs;
      if ( leakCheck.run == 0 )
        goto out;
    }
    if ( newmem == NULL )
      goto alloc_failed;
    ent = TwcLeakCheck_FindEntry(&leakCheck, NULL, TRUE);    /* slot for new */
    if ( ent == NULL )
      goto out;                       /* entry table full: not tracked */
    ent->mem = newmem;
    ent->size = n_bytes;
    ent->stack_ptr = &mem;
    ent->time_stamp = leakCheck.time_stamp;
    TwcLeakCheck_CheckTrap(&leakCheck, ent);
  }
  else if ( leakCheck.run != 0 )
  {
    /* same block moved nowhere: refresh its record */
    ent = TwcLeakCheck_FindEntry(&leakCheck, newmem, FALSE);
    if ( ent != NULL )
    {
      ent->size = n_bytes;
      ent->stack_ptr = &mem;
      ent->time_stamp = leakCheck.time_stamp;
      TwcLeakCheck_CheckTrap(&leakCheck, ent);
    }
  }
  goto out;

alloc_failed:
  __debugbreak();                    /* (LABEL_21) */
out:
  TwcLocalMutex_Unlock(&leakCheck.lock);
  return newmem;
}

/* ---------------------------------------------------------------------------
 * TwcLeakCheck_Malloc  @ 0x411710 .. 0x4117f1
 * (src ../I2jGstLib/TwcLeakCheck.c:105)
 * Tracking malloc(): allocate and, once tracking is on, record the block
 * (allocating a table slot if needed) and test it against the armed trap.
 * --------------------------------------------------------------------------- */
gpointer TwcLeakCheck_Malloc(gsize n_bytes)
{
  gpointer mem;
  TwcLeakCheckEntry *ent;

  TwcLocalMutex_Lock(&leakCheck.lock);
  mem = malloc(n_bytes);
  if ( mem == NULL )
    goto out;
  ++leakCheck.mallocs;
  if ( leakCheck.run == 0 )
    goto out;
  ent = TwcLeakCheck_FindEntry(&leakCheck, NULL, TRUE);
  if ( ent == NULL )
    goto out;                        /* entry table full: not tracked */
  ent->mem = mem;
  ent->size = n_bytes;
  ent->stack_ptr = &mem;
  ent->time_stamp = leakCheck.time_stamp;
  TwcLeakCheck_CheckTrap(&leakCheck, ent);
out:
  TwcLocalMutex_Unlock(&leakCheck.lock);
  return mem;
}

/* ---------------------------------------------------------------------------
 * TwcLeakCheck_Init  @ 0x4117f4 .. 0x411898
 * (src ../I2jGstLib/TwcLeakCheck.c:293)
 * Install the tracking GMemVTable (malloc/realloc/free; calloc/try_* left
 * NULL = untouched glib defaults), arm immediate tracking when delay_secs <= 0
 * and print the G_SLICE environment setting (it must be unset/"malloc" for
 * g_mem_set_vtable to have effect).  CU-only declaration in DWARF.
 * --------------------------------------------------------------------------- */
void TwcLeakCheck_Init(TwcLeakCheckEntry *entrys, int max_ents, int delay_secs)
{
  GMemVTable vt;             /* raw: 6 zeroed pointer slots */
  char *gslice;

  TwcLocalMutex_Init(&leakCheck.lock);
  leakCheck.delay_secs = delay_secs;
  leakCheck.max_ents = max_ents;
  leakCheck.ents = entrys;
  leakCheck.trap_mask = (gpointer)-1;
  memset(&vt, 0, sizeof(GMemVTable));
  vt.malloc = TwcLeakCheck_Malloc;    /* raw slot 0 */
  vt.realloc = TwcLeakCheck_Realloc;  /* raw slot 1 */
  vt.free = TwcLeakCheck_Free;        /* raw slot 2 */
  g_mem_set_vtable(&vt);
  if ( delay_secs <= 0 )
    leakCheck.run = 1;
  gslice = getenv("G_SLICE");
  if ( gslice == NULL )
    gslice = "Undefined";
  printf("G_SLICE=%s\n", gslice);
}

/* ---------------------------------------------------------------------------
 * TwcLeakCheck_OneHz  @ 0x411898 .. 0x4118c9
 * (src ../I2jGstLib/TwcLeakCheck.c:331)
 * 1 Hz tick: enable tracking once delay_secs seconds have elapsed.
 * --------------------------------------------------------------------------- */
void TwcLeakCheck_OneHz(void)
{
  if ( ++leakCheck.time_stamp == leakCheck.delay_secs )
  {
    leakCheck.run = 1;
    g_printerr("Leak Checking started\n");
  }
}

/* ---------------------------------------------------------------------------
 * TwcLeakCheck_Dump  @ 0x4118cc .. 0x411de0
 * (src ../I2jGstLib/TwcLeakCheck.c:431)
 * Debug-command handler.  Parameters:
 *   prms = "<s_time> <e_time> <trap_sp> <trap_mask> <trap_size>" (%d %d %X %X %d)
 * Prints the allocator counters; when s_time != 0 dumps the old allocations
 * with records in (s_time, e_time); when trap_sp != 0 arms the allocation
 * trap ((stack XOR trap_mask), size filter trap_size).
 * --------------------------------------------------------------------------- */
void TwcLeakCheck_Dump(char *prms)
{
  gint s_time = 0, e_time;
  gint trap_sp = 0, trap_mask = -1, trap_size = 0;

  sscanf(prms, "%d %d %X %X %d", &s_time, &e_time, &trap_sp, &trap_mask,
         &trap_size);
  g_printerr(
      "mallocs   %d\nfrees     %d\nreallocs  %d\nlive      %d\ncur_ents  %d\n"
      "ts        %d\n",
      leakCheck.mallocs,
      leakCheck.frees,
      leakCheck.reallocs,
      leakCheck.mallocs - leakCheck.frees,
      leakCheck.cur_ents,
      leakCheck.time_stamp);
  if ( s_time != 0 )
    TwcLeakCheck_DumpOld(&leakCheck, s_time, e_time);
  if ( trap_sp != 0 )
  {
    leakCheck.trap_mask = (gpointer)(guintptr)trap_mask;
    leakCheck.trap = (gpointer)(guintptr)trap_sp;
    leakCheck.trap_size = trap_size;
  }
}
