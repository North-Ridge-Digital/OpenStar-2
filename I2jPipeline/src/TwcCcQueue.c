/* ===========================================================================
 * TwcCcQueue.c -- timestamped VBI (closed caption) record ring.
 *
 * Purpose in the pipeline
 * -----------------------
 * Carries closed-caption / VBI payloads captured from the incoming broadcast
 * alongside their PTS so that output legs can re-insert captions at the right
 * time.  The master source (broadcast decoder) owns the timeline; window
 * sources (picture-in-picture / graphics windows) remap their own PTS into
 * the master timeline and only contribute while the master has no record for
 * that time.  Consumers pull records by PTS with sub-frame windows (see
 * TwcCcQueue.h).
 *
 * Key data structures
 * -------------------
 * TwcCcQueue / TwcCcQueueEntry / TwcCcQueueSrc / TwcCcQueueConsumer
 * (include/TwcCcQueue.h); VBIData_t (../I2jGstLib/TwcMpeg.h).
 *
 * GStreamer hooks
 * ---------------
 * None directly (plain ring + GMutex); filled from the TS/demux caption path
 * and consumed by the frame/output managers.
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcCcQueue.c (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcCcQueue.c (Hex-Rays 9.4 export)
 * The static ring-append helper TwcCcQueue_AddVbi (DWARF decl
 * ../I2jGstLib/TwcCcQueue.c:190) was inlined at both insertion sites and is
 * restored below (INFER).  Window constants decode to 29.97 fps frame
 * periods: 0x1FD2289 == 33,366,665 ns == 1 frame - 1ns; 0x2FBB3CE ==
 * 50,049,998 ns == 1.5 frames; 0x3FA4512 == 66,733,330 ns == 2 frames - 2ns.
 * Functions are __cdecl (dropped); Hex-Rays' bogus casts ((I2JPipeline *)
 * format strings, (TwcA52MetaQueueSrc *) mutex args, (TwcCcQueue *) GType
 * args) are decompiler artifacts and are dropped.  The "%d\n" format of
 * TwcCcQueue_Dump was recovered from the binary's .rdata (string VA 0x492F40).
 * =========================================================================== */

#include <stdio.h>
#include <string.h>   /* memset, memcpy */
#include <glib.h>     /* GMutex, g_mutex_new/lock/unlock, g_printerr, g_malloc */
#include "TwcCcQueue.h"

/* One 29.97 fps frame period in nanoseconds (the ring's lookahead step). */
#define TWC_CC_FRAME_NS 33366666

/* CU-local declaration (DWARF ../I2jGstLib/TwcCcQueue.c:190; inlined at both
 * call sites in the binary). */
static void TwcCcQueue_AddVbi(TwcCcQueue *self, long long int pts,
                              VBIData_t *vbiData);

/* ---------------------------------------------------------------------------
 * TwcCcQueueSrc_Init  @ 0x411f54 .. 0x411f6d
 * (src ../I2jGstLib/TwcCcQueue.c:30)
 * Register a producer with the queue (not yet linked; see _Activate).
 * --------------------------------------------------------------------------- */
void TwcCcQueueSrc_Init(TwcCcQueueSrc *self, TwcCcQueue *ccq, gboolean is_master)
{
  self->next = NULL;
  self->ccq = ccq;
  self->is_master = is_master;
}

/* ---------------------------------------------------------------------------
 * TwcCcQueueSrc_Activate  @ 0x411f70 .. 0x411fb5
 * (src ../I2jGstLib/TwcCcQueue.c:40)
 * Link the producer into the queue: the master replaces mainSrc, window
 * sources are pushed onto the winSrcs list.
 * --------------------------------------------------------------------------- */
void TwcCcQueueSrc_Activate(TwcCcQueueSrc *self)
{
  TwcCcQueue *ccq = self->ccq;

  self->next = NULL;
  g_mutex_lock(ccq->lock);
  if ( self->is_master != 0 )
  {
    ccq->mainSrc = self;
  }
  else
  {
    self->next = ccq->winSrcs;
    ccq->winSrcs = self;
  }
  g_mutex_unlock(ccq->lock);
}

/* ---------------------------------------------------------------------------
 * TwcCcQueueSrc_Deactivate  @ 0x411fb8 .. 0x41201d
 * (src ../I2jGstLib/TwcCcQueue.c:63)
 * Unlink the producer (master clears mainSrc; window sources are unlinked
 * from winSrcs).
 * --------------------------------------------------------------------------- */
void TwcCcQueueSrc_Deactivate(TwcCcQueueSrc *self)
{
  TwcCcQueue *ccq = self->ccq;
  TwcCcQueueSrc *winSrcs;

  g_mutex_lock(ccq->lock);
  if ( self->is_master != 0 )
  {
    ccq->mainSrc = NULL;
  }
  else
  {
    winSrcs = ccq->winSrcs;
    if ( winSrcs != NULL )
    {
      if ( self == winSrcs )
      {
        ccq->winSrcs = self->next;
      }
      else
      {
        while ( winSrcs->next != NULL )
        {
          if ( self == winSrcs->next )
          {
            winSrcs->next = self->next;
            break;
          }
          winSrcs = winSrcs->next;
        }
      }
    }
  }
  g_mutex_unlock(ccq->lock);
}

/* ---------------------------------------------------------------------------
 * TwcCcQueue_AddVbi  (src ../I2jGstLib/TwcCcQueue.c:190)
 * INFER: static ring-append helper, inlined at both call sites in the binary;
 * body re-expanded from those sites.  Overwrite the next ring slot with the
 * record and advance the nextPts lookahead by one 29.97 frame.
 * --------------------------------------------------------------------------- */
static void TwcCcQueue_AddVbi(TwcCcQueue *self, long long int pts,
                              VBIData_t *vbiData)
{
  int nextAdd = self->nextAdd;
  TwcCcQueueEntry *ent = &self->ents[nextAdd];

  memcpy(&ent->vbiData, vbiData, sizeof(ent->vbiData));
  ent->pts = pts;
  self->nextPts = pts + TWC_CC_FRAME_NS;
  ++nextAdd;
  if ( nextAdd == self->numEnts )
    nextAdd = 0;
  self->nextAdd = nextAdd;
}

/* ---------------------------------------------------------------------------
 * TwcCcQueueSrc_AddVbi  @ 0x412020 .. 0x412191
 * (src ../I2jGstLib/TwcCcQueue.c:100)
 * Producer entry point (caller holds no lock; the queue lock is taken here):
 *  - master: record at `pts' unless some window source covers that PTS
 *    (window legs own their intervals);
 *  - window source: first sample establishes the base_ts anchor; the record
 *    is written at the remapped PTS start_ts + (pts - base_ts) when it falls
 *    inside [start_ts, stop_ts).
 * --------------------------------------------------------------------------- */
void TwcCcQueueSrc_AddVbi(TwcCcQueueSrc *self, long long int pts,
                          VBIData_t *vbiData)
{
  TwcCcQueue *ccq = self->ccq;

  g_mutex_lock(ccq->lock);
  if ( self->is_master != 0 )
  {
    TwcCcQueueSrc *winSrcs = ccq->winSrcs;

    while ( winSrcs != NULL )
    {
      if ( winSrcs->start_ts <= pts && pts < winSrcs->stop_ts )
        goto out;                 /* covered by a window source: skip */
      winSrcs = winSrcs->next;
    }
    TwcCcQueue_AddVbi(ccq, pts, vbiData);
  }
  else
  {
    long long int t;

    if ( self->base_set != 0 )
    {
      t = self->start_ts + pts - self->base_ts;   /* remap onto master time */
      if ( self->start_ts > t )
        goto out;                 /* before this window */
    }
    else
    {
      self->base_set = 1;
      self->base_ts = pts;
      t = self->start_ts;
    }
    if ( self->stop_ts > t )
      TwcCcQueue_AddVbi(ccq, t, vbiData);
  }
out:
  g_mutex_unlock(ccq->lock);
}

/* ---------------------------------------------------------------------------
 * TwcCcQueue_Init  @ 0x412194 .. 0x4121f9
 * (src ../I2jGstLib/TwcCcQueue.c:143)
 * Allocate the ring (numEnts * 128 bytes), prefill every entry's PTS with -1
 * (empty marker) and create the lock.
 * --------------------------------------------------------------------------- */
void TwcCcQueue_Init(TwcCcQueue *self, int numEnts)
{
  TwcCcQueueEntry *ents;
  int i;

  memset(self, 0, sizeof(TwcCcQueue));
  self->numEnts = numEnts;
  ents = (TwcCcQueueEntry *)g_malloc(numEnts << 7);   /* * sizeof(entry)==128 */
  self->ents = ents;
  self->nextPts = -1;
  for ( i = 0; i < numEnts; ++i )
    ents[i].pts = -1;             /* raw: both 32-bit halves set to -1 */
  self->lock = g_mutex_new();
}

/* ---------------------------------------------------------------------------
 * TwcCcQueue_Destroy  @ 0x4121fc .. 0x41221f
 * (src ../I2jGstLib/TwcCcQueue.c:164)
 * Free the ring (lock not destroyed here -- as decompiled).
 * --------------------------------------------------------------------------- */
void TwcCcQueue_Destroy(TwcCcQueue *self)
{
  if ( self->ents != NULL )
  {
    g_free(self->ents);
    self->ents = NULL;
  }
}

/* ---------------------------------------------------------------------------
 * TwcCcQueue_Dump  @ 0x412220 .. 0x412279
 * (src ../I2jGstLib/TwcCcQueue.c:176)
 * Print every entry's PTS in milliseconds ("%d\n", recovered from .rdata).
 * --------------------------------------------------------------------------- */
void TwcCcQueue_Dump(TwcCcQueue *self)
{
  int i;

  for ( i = 0; i < self->numEnts; ++i )
    g_printerr("%d\n", (unsigned int)(self->ents[i].pts / 1000000));
}

/* ---------------------------------------------------------------------------
 * TwcCcQueueConsumer_Init  @ 0x41227c .. 0x412294
 * (src ../I2jGstLib/TwcCcQueue.c:212)
 * Bind a consumer cursor to a queue (cursor at slot 0 / PTS 0).
 * --------------------------------------------------------------------------- */
void TwcCcQueueConsumer_Init(TwcCcQueueConsumer *self, TwcCcQueue *master)
{
  memset(self, 0, sizeof(TwcCcQueueConsumer));
  self->master = master;
}

/* ---------------------------------------------------------------------------
 * TwcCcQueueConsumer_FindVbi  @ 0x412294 .. 0x4123ec
 * (src ../I2jGstLib/TwcCcQueue.c:221)
 * Ring lookup for the output PTS `pts': scan all slots starting 10 slots
 * behind lastIx; candidates must have entry PTS strictly greater than lastPts
 * and lie in (pts, pts + 2 frames - 2ns] (d = entry PTS - pts in
 * [1, 66,733,330]); keep the closest, and a candidate within one frame
 * (d <= 33,366,665) wins immediately.  Returns the record (and advances the
 * cursor) unless the winner is the slot last returned -- then NULL.
 * --------------------------------------------------------------------------- */
VBIData_t *TwcCcQueueConsumer_FindVbi(TwcCcQueueConsumer *self,
                                      long long int pts)
{
  TwcCcQueueEntry *ents;
  TwcCcQueueEntry *e;
  int numEnts, ix, i, best_ix, lastIx;
  long long int best, d;

  lastIx = self->lastIx;
  ents = self->master->ents;
  numEnts = self->master->numEnts;
  if ( numEnts <= 0 )
    return NULL;
  best_ix = -1;
  best = 99000000000LL;                       /* 99 s "far" sentinel */
  ix = (lastIx + numEnts - 10) % numEnts;     /* start 10 slots back */
  e = &ents[ix];
  for ( i = 0; i < numEnts; ++i )
  {
    if ( e->pts > self->lastPts )             /* raw: split 64-bit compare */
    {
      d = e->pts - pts;
      if ( (unsigned long long)(d - 1) <= 0x3FA4512 /* 2 frames - 2ns */
        && d < best )
      {
        if ( (unsigned int)d <= 0x1FD2289 /* 1 frame - 1ns */ )
        {
          best_ix = ix;
          break;                              /* good enough: take it now */
        }
        best_ix = ix;
        best = d;
      }
    }
    /* advance (circular) */
    ++ix;
    if ( ix == numEnts )
    {
      e = self->master->ents;
      ix = 0;
    }
    else
    {
      ++e;
    }
  }
  if ( best_ix != lastIx && best_ix >= 0 )
  {
    self->lastIx = best_ix;
    self->lastPts = pts;
    return &ents[best_ix].vbiData;
  }
  return NULL;
}

/* ---------------------------------------------------------------------------
 * TwcCcQueueConsumer_FindVbiTsm  @ 0x4123ec .. 0x412524
 * (src ../I2jGstLib/TwcCcQueue.c:303)
 * TSM (time-shift) variant of FindVbi: candidates are judged only by
 * d = entry PTS - pts in [0, 50,049,998] (1.5 frames; no lastPts monotonicity
 * check), the 5 slots in rmSlotIx[] (the last 5 records handed out) are
 * skipped, an immediate hit is d <= 33,366,665 (1 frame - 1ns).  The winner
 * is recorded into rmSlotIx (rotating rmIx 0..4) before its data is returned.
 * --------------------------------------------------------------------------- */
VBIData_t *TwcCcQueueConsumer_FindVbiTsm(TwcCcQueueConsumer *self,
                                         long long int pts)
{
  TwcCcQueueEntry *ents;
  TwcCcQueueEntry *e;
  int numEnts, ix, i, best_ix, rmIx;
  long long int best, d;

  numEnts = self->master->numEnts;
  ents = self->master->ents;
  ix = (numEnts + self->lastIx - 10) % numEnts;
  if ( numEnts <= 0 )
    return NULL;
  best_ix = -1;
  best = 99000000000LL;                       /* 99 s "far" sentinel */
  e = &ents[ix];
  for ( i = 0; i < numEnts; ++i )
  {
    if ( self->rmSlotIx[0] != ix
      && self->rmSlotIx[1] != ix
      && self->rmSlotIx[2] != ix
      && self->rmSlotIx[3] != ix
      && self->rmSlotIx[4] != ix )
    {
      d = e->pts - pts;
      if ( (unsigned long long)d <= 0x2FBB3CE /* 1.5 frames */
        && d < best )
      {
        if ( (unsigned int)d <= 0x1FD2289 /* 1 frame - 1ns */ )
        {
          best_ix = ix;
          break;                              /* good enough: take it now */
        }
        best_ix = ix;
        best = e->pts - pts;
      }
    }
    /* advance (circular) */
    ++ix;
    if ( ix == numEnts )
    {
      e = self->master->ents;
      ix = 0;
    }
    else
    {
      ++e;
    }
  }
  if ( best_ix < 0 )
    return NULL;
  self->lastIx = best_ix;
  self->lastPts = pts;
  rmIx = self->rmIx;
  self->rmSlotIx[rmIx] = best_ix;
  self->rmIx = ( rmIx == 4 ) ? 0 : rmIx + 1;
  return &ents[best_ix].vbiData;
}
