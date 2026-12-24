/* ===========================================================================
 * TwcA52MetaQueue.c - timestamped queue of AC-3 (A/52) Dolby BSI metadata
 *              (TWC IntelliStar 2 HD I2 Pipeline, I2jGstLib).
 * ---------------------------------------------------------------------------
 * Purpose in the pipeline
 *   Keeps a timeline-stamped history of AC-3 bitstream metadata (parsed BSI:
 *   dialnorm, compre, DRC words, mixing levels, language codes, ...) so that
 *   downstream encoders/outputs can answer "what was the Dolby metadata in
 *   effect at PTS X" while audio is being encoded/muxed.  Producers are the
 *   A/52 metadata capture feeds (TwcA52MdCapture.c wraps a TwcA52MetaQueueSrc
 *   and pushes with TwcA52MetaQueueSrc_AddMd); the queue itself is embedded in
 *   I2JPipeline (I2JPipeline.a52MdQueue) and handed to output managers via
 *   TwcOutMgrClass.set_a52q.  Consumers (TwcA52MetaQueueConsumer) live in the
 *   encoder output path and query with TwcA52MetaQueueConsumer_FindMd.
 *
 * Key data structures
 *   TwcA52MetaQueue        - ring of TwcA52MetaQueueEntry (see include/).
 *   TwcA52MetaQueueSrc     - producer registration (master | window list).
 *   TwcA52MetaQueueConsumer- consumer cursor (lastIx/lastPts/delayNs).
 *   Contract: entry pts == -1 marks an empty slot; changes are deduped
 *   against lastData (TwcA52b_IsSame); the slot after each append is
 *   cleared to pts = -1 (scan end-marker).
 *
 * GStreamer hooks
 *   None directly (glib GMutex/g_malloc only); used between GStreamer
 *   elements via the TwcOutMgr/TwcA52MdCapture plumbing.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcA52MetaQueue.c
 *               (DWARF v2 CU in I2JPipeline.exe, MinGW/GCC 4.7.0, base 0x400000)
 * Refined from: decomp_raw/hd/TwcA52MetaQueue.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <string.h> /* memset/memcpy */
#include <glib.h>   /* g_mutex_*, g_malloc, g_free, g_printerr */
#include "TwcA52MetaQueue.h"

/* From ../I2jGstLib/TwcA52b.h (TwcA52b CU): compare/dump the BSI block. */
int  TwcA52b_IsSame(TwcA52b_bsi_t *bsil, TwcA52b_bsi_t *bsir);   /* TwcA52b.c:211 */
void TwcA52b_DumpMeta(TwcA52b_bsi_t *meta);                      /* TwcA52b.c:219 */

/* One 1536-sample AC-3 frame at 48 kHz = 32 ms (in ns) - the dedupe/update
 * horizon used for nextPts. */
#define TWCA52MDQ_FRAME_NS 32000000LL

/* Windows SAL defines OUT as an empty macro (winnt.h, pulled in via
 * TwcDwarfTypes.h -> windows.h); the decompiled label OUT below must survive
 * it.  Undefine before the first function. */
#undef OUT

/* ===========================================================================
 * FUNCTION : TwcA52MetaQueueSrc_Init
 * ADDRESS  : 0x0043b110 .. 0x0043b129   (IDA ea 0x43b110)
 * SOURCE   : ../I2jGstLib/TwcA52MetaQueue.c:29
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xd1730
 * SUMMARY  : Bind the source to its queue; record master/window role.
 * ========================================================================= */
void __cdecl TwcA52MetaQueueSrc_Init(TwcA52MetaQueueSrc *self, TwcA52MetaQueue *mdq, gboolean is_master)
{
  self->next = NULL;
  self->mdq = mdq;
  self->is_master = is_master;
}

/* ===========================================================================
 * FUNCTION : TwcA52MetaQueueSrc_Activate
 * ADDRESS  : 0x0043b12c .. 0x0043b171   (IDA ea 0x43b12c)
 * SOURCE   : ../I2jGstLib/TwcA52MetaQueue.c:39
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xd1788
 * SUMMARY  : Register with the queue under mdq->lock: master fills the
 *            mainSrc slot, window sources push onto winSrcs.
 * ========================================================================= */
void __cdecl TwcA52MetaQueueSrc_Activate(TwcA52MetaQueueSrc *self)
{
  TwcA52MetaQueue *mdq;

  mdq = self->mdq;
  self->next = NULL;
  g_mutex_lock(mdq->lock);
  if ( self->is_master != 0 )
  {
    mdq->mainSrc = self;
  }
  else
  {
    self->next = mdq->winSrcs;
    mdq->winSrcs = self;
  }
  g_mutex_unlock(mdq->lock);   /* (raw carried a spurious cast on the arg) */
}

/* ===========================================================================
 * FUNCTION : TwcA52MetaQueueSrc_Deactivate
 * ADDRESS  : 0x0043b174 .. 0x0043b1d9   (IDA ea 0x43b174)
 * SOURCE   : ../I2jGstLib/TwcA52MetaQueue.c:62
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xd17eb
 * SUMMARY  : Unregister under mdq->lock: clear mainSrc, or unlink self from
 *            the winSrcs singly-linked list.
 * ========================================================================= */
void __cdecl TwcA52MetaQueueSrc_Deactivate(TwcA52MetaQueueSrc *self)
{
  TwcA52MetaQueue *mdq;
  TwcA52MetaQueueSrc *winSrcs;

  mdq = self->mdq;
  g_mutex_lock(mdq->lock);
  if ( self->is_master != 0 )
  {
    mdq->mainSrc = NULL;
  }
  else
  {
    winSrcs = mdq->winSrcs;
    if ( winSrcs != NULL )
    {
      if ( self == winSrcs )
      {
        mdq->winSrcs = self->next;         /* unlink head */
      }
      else
      {
        while ( winSrcs->next != NULL )    /* unlink interior/tail */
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
  g_mutex_unlock(mdq->lock);
}

/* ===========================================================================
 * FUNCTION : TwcA52MetaQueueSrc_AddMd
 * ADDRESS  : 0x0043b1dc .. 0x0043b426   (IDA ea 0x43b1dc)
 * SOURCE   : ../I2jGstLib/TwcA52MetaQueue.c:99
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xd1879
 * SUMMARY  : Append a metadata change (deduped vs lastData) at pts.  Master
 *            pts is absolute; window-source pts is rebased via base_ts and
 *            clipped to [start_ts, stop_ts).  Master updates are ignored
 *            while a window source covers pts.
 * ========================================================================= */
void __cdecl TwcA52MetaQueueSrc_AddMd(TwcA52MetaQueueSrc *self, gint64 pts, TwcA52b_bsi_t *metaData)
{
  TwcA52MetaQueue *mdq;
  TwcA52MetaQueueSrc *winSrcs;
  TwcA52MetaQueueEntry *ent;
  int slot, next;
  gint64 eff_pts;   /* pts on the shared timeline after window rebasing */
  gint64 start_ts;

  eff_pts = pts;
  mdq = self->mdq;
  g_mutex_lock(mdq->lock);
  if ( self->is_master != 0 )
  {
    /* Master feed: skip if any window source currently covers this PTS
     * (the window source owns the metadata for its splice window). */
    winSrcs = mdq->winSrcs;
    if ( winSrcs != NULL )
    {
      while ( winSrcs->start_ts > pts || pts >= winSrcs->stop_ts )
      {
        winSrcs = winSrcs->next;
        if ( winSrcs == NULL )
          goto ADD_MASTER;
      }
      goto OUT;
    }
ADD_MASTER:
    if ( TwcA52b_IsSame(metaData, &mdq->lastData) != 0 )
      goto OUT;                    /* no change since lastData */
    memcpy(&mdq->lastData, metaData, sizeof(mdq->lastData));
    ++mdq->numAdded;
    next = mdq->nextAdd;
    ent = &mdq->ents[next];
    memcpy(&ent->metaData, metaData, sizeof(ent->metaData));
    mdq->nextPts = pts + TWCA52MDQ_FRAME_NS;
    slot = next + 1;
    if ( next + 1 == mdq->numEnts )
    {
      slot = 0;                    /* ring wrap */
    }
    mdq->ents[slot].pts = -1;      /* clear the following slot (end marker) */
    ent->pts = eff_pts;
    g_printerr("A52 MDQ: Dolby metadata update at %f\n", (double)eff_pts / 1000000000.0);
    mdq->nextAdd = slot;
    goto OUT;
  }
  /* Window feed: rebase the source-local pts onto the timeline.  The first
   * update establishes base_ts and lands exactly at start_ts. */
  if ( self->base_set != 0 )
  {
    start_ts = self->start_ts;
    eff_pts = start_ts + pts - self->base_ts;
    if ( start_ts > eff_pts )
      goto OUT;                    /* rebase landed before the window */
  }
  else
  {
    self->base_set = 1;
    self->base_ts = pts;
    eff_pts = self->start_ts;
  }
  if ( self->stop_ts > eff_pts && TwcA52b_IsSame(metaData, &mdq->lastData) == 0 )
  {
    /* Same append sequence as the master path (the raw duplicates it). */
    memcpy(&mdq->lastData, metaData, sizeof(mdq->lastData));
    ++mdq->numAdded;
    slot = mdq->nextAdd;
    ent = &mdq->ents[slot];
    memcpy(&ent->metaData, metaData, sizeof(ent->metaData));
    mdq->nextPts = eff_pts + TWCA52MDQ_FRAME_NS;
    next = slot + 1;
    if ( slot + 1 == mdq->numEnts )
    {
      next = 0;                    /* ring wrap */
    }
    mdq->ents[next].pts = -1;      /* clear the following slot (end marker) */
    ent->pts = eff_pts;
    g_printerr("A52 MDQ: Dolby metadata update at %f\n", (double)eff_pts / 1000000000.0);
    mdq->nextAdd = next;
  }
OUT:
  g_mutex_unlock(mdq->lock);
}

/* ===========================================================================
 * FUNCTION : TwcA52MetaQueue_Init
 * ADDRESS  : 0x0043b428 .. 0x0043b48f   (IDA ea 0x43b428)
 * SOURCE   : ../I2jGstLib/TwcA52MetaQueue.c:142
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xd1a76
 * SUMMARY  : Zero the queue, allocate numEnts ring slots (all pts = -1),
 *            nextPts = -1, create the GMutex.
 * ========================================================================= */
void __cdecl TwcA52MetaQueue_Init(TwcA52MetaQueue *self, int numEnts)
{
  TwcA52MetaQueueEntry *ent;
  TwcA52MetaQueueEntry *end;

  memset(self, 0, sizeof(TwcA52MetaQueue));
  self->numEnts = numEnts;
  ent = (TwcA52MetaQueueEntry *)g_malloc(40 * numEnts);  /* sizeof(entry) == 40 */
  self->ents = ent;
  self->nextPts = -1;
  end = &ent[numEnts];
  if ( numEnts > 0 )
  {
    do
    {
      ent->pts = -1;               /* raw: LODWORD/HIDWORD = -1 (empty slot) */
      ++ent;
    }
    while ( ent != end );
  }
  /* INFERRED: g_mutex_new() takes no arguments; the stray operand in the raw
   * is a decompiler artifact of the old (pre-2.32) GLib API. */
  self->lock = g_mutex_new();
}

/* ===========================================================================
 * FUNCTION : TwcA52MetaQueue_Destroy
 * ADDRESS  : 0x0043b490 .. 0x0043b4b3   (IDA ea 0x43b490)
 * SOURCE   : ../I2jGstLib/TwcA52MetaQueue.c:163
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xd1aee
 * SUMMARY  : Free the ring and clear the pointer (mutex not destroyed here).
 * ========================================================================= */
void __cdecl TwcA52MetaQueue_Destroy(TwcA52MetaQueue *self)
{
  if ( self->ents != NULL )
  {
    g_free(self->ents);
    self->ents = NULL;
  }
}

/* ===========================================================================
 * FUNCTION : TwcA52MetaQueue_Dump
 * ADDRESS  : 0x0043b4b4 .. 0x0043b557   (IDA ea 0x43b4b4)
 * SOURCE   : ../I2jGstLib/TwcA52MetaQueue.c:175
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xd1b34
 * SUMMARY  : Debug print for the telnet/debug console: level bit2 dumps each
 *            slot's pts (ms), always prints numAdded, level bit0 dumps the
 *            last BSI block.
 * ========================================================================= */
void __cdecl TwcA52MetaQueue_Dump(TwcA52MetaQueue *self, int level)
{
  int i;
  int slot;

  if ( (level & 2) != 0 && self->numEnts > 0 )
  {
    i = 0;
    slot = 0;
    do
      g_printerr("Slot %d: pts=%d ms\n", slot++, (unsigned int)(self->ents[i++].pts / 1000000));
    while ( self->numEnts > slot );
  }
  g_printerr("numAdded                %d\n", self->numAdded);
  if ( (level & 1) != 0 && self->numAdded != 0 )
    TwcA52b_DumpMeta(&self->lastData);
}

/* ===========================================================================
 * FUNCTION : TwcA52MetaQueueConsumer_Init
 * ADDRESS  : 0x0043b558 .. 0x0043b57e   (IDA ea 0x43b558)
 * SOURCE   : ../I2jGstLib/TwcA52MetaQueue.c:237
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xd1bd7
 * SUMMARY  : Zero the consumer, attach to the master queue, default look
 *            ahead delay 80 ms (80000000 ns).
 * ========================================================================= */
void __cdecl TwcA52MetaQueueConsumer_Init(TwcA52MetaQueueConsumer *self, TwcA52MetaQueue *master)
{
  memset(self, 0, sizeof(TwcA52MetaQueueConsumer));
  self->master = master;
  self->delayNs = 80000000;
}

/* ===========================================================================
 * FUNCTION : TwcA52MetaQueueConsumer_SetDelaySamples
 * ADDRESS  : 0x0043b580 .. 0x0043b5b6   (IDA ea 0x43b580)
 * SOURCE   : ../I2jGstLib/TwcA52MetaQueue.c:248
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xd1c49
 * SUMMARY  : Set the look-ahead delay from a 48 kHz sample count:
 *            delayNs = samples * 1e9 / 48000.
 * ========================================================================= */
void __cdecl TwcA52MetaQueueConsumer_SetDelaySamples(TwcA52MetaQueueConsumer *self, int samples)
{
  self->delayNs = 1000000000LL * samples / 48000;
}

/* ===========================================================================
 * FUNCTION : TwcA52MetaQueueConsumer_FindMd
 * ADDRESS  : 0x0043b5b8 .. 0x0043b74b   (IDA ea 0x43b5b8)
 * SOURCE   : ../I2jGstLib/TwcA52MetaQueue.c:256
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xd1c70
 * SUMMARY  : Walk the ring from lastIx (up to numEnts slots, stopping at the
 *            pts == -1 end marker) and return the newest entry that is at
 *            least delayNs older than pts.  Remembers the answer in
 *            lastIx/lastPts.  Two slightly different acceptance tests are
 *            used depending on whether a previous answer exists (see below).
 * ========================================================================= */
TwcA52b_bsi_t *__cdecl TwcA52MetaQueueConsumer_FindMd(TwcA52MetaQueueConsumer *self, gint64 pts)
{
  int lastIx;
  TwcA52MetaQueueEntry *ent;
  gint64 ent_pts;
  int steps;
  TwcA52MetaQueueEntry *sel;   /* candidate entry (latest match wins) */
  int scanned;
  TwcA52MetaQueueEntry *ents;
  gint64 last_pts;
  int numEnts;
  int ix;

  lastIx = self->lastIx;
  ents = self->master->ents;
  ent = &ents[lastIx];
  numEnts = self->master->numEnts;
  if ( numEnts <= 0 )
    return NULL;
  ent_pts = ent->pts;
  if ( ent_pts == -1 )         /* raw: (HIDWORD(pts) & pts) == -1 */
    return NULL;
  last_pts = self->lastPts;
  ix = -1;
  if ( last_pts != 0 )
  {
    /* Subsequent query: accept entries whose pts differs from the previous
     * answer and that are at least delayNs in the past; scan the whole ring,
     * keeping the LAST (newest) match in ix. */
    steps = 0;
    while ( 1 )
    {
      if ( ent_pts != last_pts && pts - ent_pts >= self->delayNs )
        ix = lastIx;
      if ( ++lastIx == numEnts )
      {
        ent = self->master->ents;   /* ring wrap */
        lastIx = 0;
        if ( ++steps == numEnts )
          goto DONE;
      }
      else
      {
        ++ent;
        if ( ++steps == numEnts )
          goto DONE;
      }
      ent_pts = ent->pts;
      if ( ent_pts == -1 )         /* end marker: no more entries */
        goto DONE;
    }
  }
  /* First query (lastPts == 0): additionally accept entries at or after pts
   * (pts <= ent_pts), i.e. a not-yet-effective change still wins. */
  scanned = 0;
  do
  {
    if ( ent_pts != 0 && (pts - ent_pts >= self->delayNs || pts <= ent_pts) )
    {
      ix = lastIx++;
      if ( lastIx == numEnts )
      {
WRAP2:
        ent = self->master->ents;
        lastIx = 0;
        goto NEXT2;
      }
    }
    else if ( ++lastIx == numEnts )
    {
      goto WRAP2;
    }
    ++ent;
NEXT2:
    if ( ++scanned == numEnts )
      break;
    ent_pts = ent->pts;
  }
  while ( ent_pts != -1 );
DONE:
  if ( ix >= 0 )
  {
    sel = &ents[ix];
    self->lastIx = ix;
    self->lastPts = sel->pts;
    return &sel->metaData;
  }
  return NULL;
}
