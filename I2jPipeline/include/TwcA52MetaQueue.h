/* ===========================================================================
 * TwcA52MetaQueue.h - timestamped queue of AC-3 (A/52) bitstream metadata
 *              (Dolby BSI) for the TWC IntelliStar 2 HD I2 Pipeline.
 *              Reconstructed from DWARF of I2JPipeline.exe (PE32 i386
 *              MinGW/GCC 4.7.0, DWARF v2).
 *
 * Model
 *   Producers ("sources", TwcA52MetaQueueSrc) push Dolby metadata updates
 *   with a PTS (TwcA52MetaQueueSrc_AddMd).  One source is the timeline
 *   "master"; any number of "window" sources feed a bounded PTS window
 *   [start_ts, stop_ts) (used when a local/independent stream is spliced in
 *   and its PTS must be rebased).  The queue keeps a ring of entries; an
 *   entry's pts == -1 marks an empty slot.  A metadata change is logged as
 *   "A52 MDQ: Dolby metadata update at %f".
 *   Consumers (TwcA52MetaQueueConsumer) ask for the metadata in effect at a
 *   PTS, compensating a decode delay (delayNs; default 80 ms, or N samples
 *   at 48 kHz via SetDelaySamples).  Consumers remember their last answer
 *   (lastIx/lastPts) and scan forward from there.
 *   Time base: nanoseconds.  nextPts = pts + 32000000 (one 1536-sample AC-3
 *   frame at 48 kHz = 32 ms).
 *
 * Traceability
 * ------------
 * Types   : DWARF TwcA52MetaQueueSrc_s (TwcA52MetaQueue.h:26),
 *           TwcA52MetaQueue_s (:56), TwcA52MetaQueueEntry _twcanon_12b0a (:16),
 *           TwcA52MetaQueueConsumer _twcanon_20fdd (:86) -
 *           include_raw/hd/types_twc.h:440/:450/:2554/:2616
 * Original: ../I2jGstLib/TwcA52MetaQueue.c / TwcA52MetaQueue.h
 * INFERRED: struct tags "TwcA52MetaQueueEntry_s"/"TwcA52MetaQueueConsumer_s"
 *           (originals anonymous); entry size 40 == 8 (pts) + 30 (bsi) + pad.
 * ========================================================================= */

#ifndef TWCA52METAQUEUE_H
#define TWCA52METAQUEUE_H

#include <glib.h>   /* GLib-2.0: gint64/gboolean/GMutex/g_malloc/g_free */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* From ../I2jGstLib/TwcA52b.h:23 - the parsed AC-3 BSI (bit stream
 * information) block, 30 bytes (struct TwcA52b_ebsi_s; typedef name
 * TwcA52b_bsi_t).  The full definition is owned by TwcA52b.h; it is
 * duplicated here so this header is self-contained.  Bitfield widths follow
 * the AC-3 BSI wire order recorded by DWARF (member list is exact; widths
 * INFERRED from the standard field sizes). */


/* DWARF: ../I2jGstLib/TwcA52MetaQueue.h:16  (size 40) */

/* DWARF: ../I2jGstLib/TwcA52MetaQueue.h:26  (size 40) */

/* DWARF: ../I2jGstLib/TwcA52MetaQueue.h:56  (size 72) */

/* DWARF: ../I2jGstLib/TwcA52MetaQueue.h:86  (size 24) */

/* --- producer side -------------------------------------------------------
 * ../I2jGstLib/TwcA52MetaQueue.h (Init :33-ish, AddMd :49) ---------------- */

/* .c:29  ea=0x43b110  Attach to a queue; is_master selects timeline role. */
void TwcA52MetaQueueSrc_Init(TwcA52MetaQueueSrc *self, TwcA52MetaQueue *mdq, gboolean is_master);
/* .c:39  ea=0x43b12c  Register (master slot or winSrcs list). */
void TwcA52MetaQueueSrc_Activate(TwcA52MetaQueueSrc *self);
/* .c:62  ea=0x43b174  Unregister. */
void TwcA52MetaQueueSrc_Deactivate(TwcA52MetaQueueSrc *self);
/* .c:99  ea=0x43b1dc  Record a metadata change at pts (ns). */
void TwcA52MetaQueueSrc_AddMd(TwcA52MetaQueueSrc *self, gint64 pts, TwcA52b_bsi_t *metaData);

/* --- queue ----------------------------------------------------------------
 * ../I2jGstLib/TwcA52MetaQueue.h ------------------------------------------ */

/* .c:142 ea=0x43b428  Allocate the ring (all slots pts = -1) + mutex. */
void TwcA52MetaQueue_Init(TwcA52MetaQueue *self, int numEnts);
/* .c:163 ea=0x43b490  Free the ring. */
void TwcA52MetaQueue_Destroy(TwcA52MetaQueue *self);
/* .c:175 ea=0x43b4b4  Debug print: level bit0 => dump lastData, bit2 => slots. */
void TwcA52MetaQueue_Dump(TwcA52MetaQueue *self, int level);

/* --- consumer side -------------------------------------------------------
 * ../I2jGstLib/TwcA52MetaQueue.h (Init :97, SetDelaySamples :100,
 * FindMd :103) ----------------------------------------------------------- */

/* .c:237 ea=0x43b558  Attach to master queue; delayNs = 80 ms. */
void TwcA52MetaQueueConsumer_Init(TwcA52MetaQueueConsumer *self, TwcA52MetaQueue *master);
/* .c:248 ea=0x43b580  delayNs = samples * 1e9 / 48000 (48 kHz audio). */
void TwcA52MetaQueueConsumer_SetDelaySamples(TwcA52MetaQueueConsumer *self, int samples);
/* .c:256 ea=0x43b5b8  Metadata in effect at pts (minus delay), or NULL. */
TwcA52b_bsi_t *TwcA52MetaQueueConsumer_FindMd(TwcA52MetaQueueConsumer *self, gint64 pts);

#endif /* TWCA52METAQUEUE_H */
