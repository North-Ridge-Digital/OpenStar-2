/* ===========================================================================
 * I2jHealthMon.c -- pipeline health monitor (1 Hz sampling + 21 health rules).
 *
 * Purpose in the pipeline
 * -----------------------
 * Once per second a dedicated Win32 thread snapshots the whole pipeline
 * (I2jHealthMon_TakeSample), converts the snapshot pairs into per-second
 * rates (I2jHealthMon_DiffSample / _ScaleSample) and their deltas, and runs
 * the 21 health rules (I2jHealthMon_Check; bit meanings in
 * include/I2jHealthMon.h).  Events update per-type totals and -- when enabled
 * by eventEnableMask -- print a "Health Event" line with the current sample
 * and the delta sample.  The timer backs off to 5 s checks after an event and
 * checks every second while healthy (20 s warm-up before the first check).
 *
 * Key data structures
 * -------------------
 * I2jHealthMon / I2jHealthMonSample / I2jHealthMonSampler
 * (include/I2jHealthMon.h).
 *
 * GStreamer hooks
 * ---------------
 * None directly; counters are read from sibling modules (TwcPadMonitor pad
 * probes, the Cirrus sink, TwcPcr, the VIZ shm) and from the encoder UDP
 * sink's "lates2" property.
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jPipeline/I2jHealthMon.c (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/I2jHealthMon.c (Hex-Rays 9.4 export)
 * I2jHealthMon_DiffSample keeps the binary's SIMD form (epi64/epi32 pairwise
 * subtractions across the struct fields; <emmintrin.h>).  I2jHealthMon_Check's
 * goto soup collapses to straight conditionals (semantics preserved; the
 * event-mask table in the header documents each bit).  Functions are __cdecl
 * (dropped); bogus (I2JPipeline *) casts on format strings dropped.
 * =========================================================================== */

#include <stdio.h>       /* sprintf, sscanf */
#include <string.h>      /* memset */
#include <glib.h>        /* g_printerr, g_print */
#include <windows.h>     /* CreateThread, Sleep */
#include <emmintrin.h>   /* SSE2 */
#include "I2jHealthMon.h"

/* --- cross-module declarations (owners named per DWARF) ------------------ */
/* ../I2JR_libtsii/TwcShm/TwcShmIpc.c -- prototypes live in TwcShmIpc.h */
#include "TwcShmIpc.h"
/* ../I2jGstLib/TwcOs.c */
double TwcOs_MemoryUsedMb(void);
double TwcOs_CpuSecs(void);
/* ../I2jGstLib/TwcSys.c */
void TwcSys_RegisterThread(const char *name, int id);

/* Event name table for display (DWARF I2jHealthMon_EventStrings :312, .rdata
 * 0x4aa520; 21 entries, one per mask bit in ascending order).  The last entry
 * really repeats "vidEncFrms" in the original. */
static const char *I2jHealthMon_EventStrings[21] = {
  "tsInCcErrs", "tsInBufs", "vitcMuds", "vitcJumps", "audDecFrms", "vidDecFrms",
  "vizFrms", "cirFrms", "cirFrmsOk", "cirSkips", "cirWaits", "cirLates",
  "cirTooLates", "audEncFrms", "vidEncFrms", "tsOutBufs", "ts", "udpLates",
  "cirPcrOk", "audEncFrmsHd", "vidEncFrms"
};

/* ---------------------------------------------------------------------------
 * I2jHealthMon_TakeSample  @ 0x47a9c0 .. 0x47ab7e
 * (src ../I2jPipeline/I2jHealthMon.c:38)
 * Snapshot every health counter of the pipeline into one 128-byte record:
 * stream/OS stamps, the eight pipeline stat counters, per-pad buffer counts
 * (TwcPadMonitor array slots 1,2,5..11), the VIZ frame count from shared
 * memory, the Cirrus sink counters (card_sink slots 128..132), the PCR driver
 * success count, the encoder UDP sink's "lates2" property and OS memory/CPU.
 * --------------------------------------------------------------------------- */
void I2jHealthMon_TakeSample(I2JPipeline *pl, I2jHealthMonSample *s)
{
  long long time_ = 0;         /* stream clock time (0 when no clock) */
  long long ticks;
  int *card_sink = NULL;

  if ( pl->curClock != NULL )
    time_ = gst_clock_get_time(pl->curClock);
  /* INFER: TwcShmIpc.h reconstructs TwcShm_GetTicks() as LARGE_INTEGER
   * (QueryPerformanceCounter wrap); the decompiled caller keeps the ticks in
   * a __int64 -- flattened here via .QuadPart. */
  ticks = TwcShm_GetTicks().QuadPart;
  if ( pl->cirrus_out_mgr != NULL )
    card_sink = (int *)pl->cirrus_out_mgr->card_sink;   /* raw slot indices */

  s->ts = time_;
  s->tsOs = ticks;
  s->tsInBufs = *pl->stats.ptr[1];
  s->tsInCcErrs = *pl->stats.ptr[2];
  s->twcDataBits = *pl->stats.ptr[4];
  s->twcDataPkts = *pl->stats.ptr[5];
  s->vitcMuds = *pl->stats.ptr[6];
  s->vitcSims = *pl->stats.ptr[7];
  s->vitcJumps = *pl->stats.ptr[8];
  if ( pl->padMonitors[1] != NULL )
    s->vidDecFrms = pl->padMonitors[1]->buffers;
  if ( pl->padMonitors[2] != NULL )
    s->audDecFrms = pl->padMonitors[2]->buffers;
  if ( pl->vizGstClient.shm != NULL )
    s->vizFrms = pl->vizGstClient.shm->totVizFrames;
  if ( pl->padMonitors[5] != NULL )
    s->vidMixerOut = pl->padMonitors[5]->buffers;
  if ( pl->padMonitors[11] != NULL )
    s->cirFrms = pl->padMonitors[11]->buffers;
  if ( card_sink != NULL )
  {
    s->cirFrmsOk = card_sink[128];
    s->cirSkips = card_sink[129];
    s->cirWaits = card_sink[130];
    s->cirLates = card_sink[131];
    s->cirTooLates = card_sink[132];
    s->cirPcrOk = pl->twcPcr.nGoodDriver;
  }
  if ( pl->padMonitors[6] != NULL )
    s->vidEncFrms = pl->padMonitors[6]->buffers;
  if ( pl->padMonitors[7] != NULL )
    s->audEncFrms = pl->padMonitors[7]->buffers;
  if ( pl->padMonitors[8] != NULL )
    s->vidEncFrmsHd = pl->padMonitors[8]->buffers;
  if ( pl->padMonitors[9] != NULL )
    s->audEncFrmsHd = pl->padMonitors[9]->buffers;
  if ( pl->padMonitors[10] != NULL )
    s->tsOutBufs = pl->padMonitors[10]->buffers;
  if ( pl->enc_out_udp_sink != NULL )
    g_object_get(pl->enc_out_udp_sink, "lates2", &s->udpOutLates, NULL);
  s->memMb = TwcOs_MemoryUsedMb();
  s->cpuSecs = TwcOs_CpuSecs();
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_DiffSample  @ 0x47ab80 .. 0x47ac1e
 * (src ../I2jPipeline/I2jHealthMon.c:124)
 * s = l - r field-wise, in the binary's SSE2 form: the two 64-bit stamps as
 * one _mm_sub_epi64 and the 22 counters as six _mm_sub_epi32 quads (fields
 * 32..44, 48..60, 64..76, 80..92, 96..108, 112..124).  memMb is copied from
 * l (an absolute gauge), cpuSecs is differenced.
 * --------------------------------------------------------------------------- */
void I2jHealthMon_DiffSample(I2jHealthMonSample *s, I2jHealthMonSample *l,
                             I2jHealthMonSample *r)
{
  __m128i stamps;
  __m128i q48, q64, q80, q96, q112;

  stamps = _mm_sub_epi64(_mm_loadu_si128((const __m128i *)l),
                         _mm_loadu_si128((const __m128i *)r));
  q48 = _mm_sub_epi32(_mm_loadu_si128((const __m128i *)&l->vitcMuds),
                      _mm_loadu_si128((const __m128i *)&r->vitcMuds));
  q64 = _mm_sub_epi32(_mm_loadu_si128((const __m128i *)&l->audDecFrms),
                      _mm_loadu_si128((const __m128i *)&r->audDecFrms));
  q80 = _mm_sub_epi32(_mm_loadu_si128((const __m128i *)&l->cirFrmsOk),
                      _mm_loadu_si128((const __m128i *)&r->cirFrmsOk));
  q96 = _mm_sub_epi32(_mm_loadu_si128((const __m128i *)&l->cirTooLates),
                      _mm_loadu_si128((const __m128i *)&r->cirTooLates));
  q112 = _mm_sub_epi32(_mm_loadu_si128((const __m128i *)&l->audEncFrms),
                       _mm_loadu_si128((const __m128i *)&r->audEncFrms));
  *(__m128i *)&s->tsInCcErrs =
      _mm_sub_epi32(_mm_loadu_si128((const __m128i *)&l->tsInCcErrs),
                    _mm_loadu_si128((const __m128i *)&r->tsInCcErrs));
  *(__m128i *)&s->ts = stamps;
  s->memMb = l->memMb;
  s->cpuSecs = l->cpuSecs - r->cpuSecs;
  *(__m128i *)&s->vitcMuds = q48;
  *(__m128i *)&s->audDecFrms = q64;
  *(__m128i *)&s->cirFrmsOk = q80;
  *(__m128i *)&s->cirTooLates = q96;
  *(__m128i *)&s->audEncFrms = q112;
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_ScaleSample  @ 0x47ac20 .. 0x47ad26
 * (src ../I2jPipeline/I2jHealthMon.c:159)
 * Convert the diff sample into per-second rates: the elapsed seconds come
 * from the ts delta (rounded: (ts + 0.5e9) / 1e9).  cpuSecs is divided
 * plainly; the counter fields (tsInBufs, twcData*, vitcMuds, the codec and
 * delivery frame counts, cirPcrOk, tsOutBufs) are divided with rounding
 * (x + secs/2) / secs.  Event-style counters (CC errors, VITC sims/jumps,
 * Cirrus skips/waits/lates/too-lates, UDP lates) stay absolute.
 * --------------------------------------------------------------------------- */
void I2jHealthMon_ScaleSample(I2jHealthMonSample *s)
{
  long long secs_ll = (s->ts + 500000000LL) / 1000000000LL;
  int secs;

  if ( (int)secs_ll == 0 )
    return;
  secs = (int)secs_ll;
  s->cpuSecs = s->cpuSecs / (double)secs;
#define SCALE(field) s->field = ((secs / 2) + s->field) / secs
  SCALE(tsInBufs);
  SCALE(twcDataBits);
  SCALE(twcDataPkts);
  SCALE(vitcMuds);
  SCALE(vidDecFrms);
  SCALE(audDecFrms);
  SCALE(vizFrms);
  SCALE(vidMixerOut);
  SCALE(cirFrms);
  SCALE(cirFrmsOk);
  SCALE(cirPcrOk);
  SCALE(vidEncFrms);
  SCALE(vidEncFrmsHd);
  SCALE(audEncFrms);
  SCALE(audEncFrmsHd);
  SCALE(tsOutBufs);
#undef SCALE
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_PrintSample  @ 0x47ad28 .. 0x47ae73
 * (src ../I2jPipeline/I2jHealthMon.c:197)
 * Multi-line sample dump (TS / VITC / codecs / Viz / Cirrus / misc sections).
 * --------------------------------------------------------------------------- */
void I2jHealthMon_PrintSample(I2jHealthMonSample *s)
{
  g_printerr("  Ts:     InBufs=%d, CcErrs=%d, TwcData=%d(%d), OutBufs=%d\n",
             s->tsInBufs, s->tsInCcErrs, s->twcDataBits / 8, s->twcDataPkts,
             s->tsOutBufs);
  g_printerr("  VITC:   MpegUd=%d, Sim=%d, Jumps=%d\n",
             s->vitcMuds, s->vitcSims, s->vitcJumps);
  g_printerr("  Codecs: VidDec=%d, AudDec=%d, VidEnc=%d:%d, AudEnc=%d:%d\n",
             s->vidDecFrms, s->audDecFrms, s->vidEncFrms, s->vidEncFrmsHd,
             s->audEncFrms, s->audEncFrmsHd);
  g_printerr("  Viz:    Frms=%d\n", s->vizFrms);
  g_printerr("  Cirrus: Frms=%d, OK=%d, Skips=%d, Waits=%d, Late=%d, "
             "TooLate=%d, PcrOk=%d\n",
             s->cirFrms, s->cirFrmsOk, s->cirSkips, s->cirWaits, s->cirLates,
             s->cirTooLates, s->cirPcrOk);
  g_printerr("  Misc:   ts=%f, tsOs=%d ms., UdpLates=%d, Mem=%3.1f, Cpu=%3.1f\n",
             (double)s->ts / 1000000000.0,
             TwcShm_TicksToMs(s->tsOs),
             s->udpOutLates,
             s->memMb,
             100.0 * s->cpuSecs);
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_PrintSampleOneLine  @ 0x47ae74 .. 0x47af16
 * (src ../I2jPipeline/I2jHealthMon.c:237)
 * One-line sample dump (also used by the periodic health log).
 * --------------------------------------------------------------------------- */
void I2jHealthMon_PrintSampleOneLine(I2jHealthMonSample *s)
{
  g_printerr("TsIn=%d, CC=%d, Out=%d Vitc=%d, Sim=%d, Jmp=%d Dec=%d/%d, "
             "Enc=%d/%d:%d/%d Viz=%d Cir=%d, OK=%d, PcrOk=%d Ul=%d "
             "Mem=%3.1f, Cpu=%3.0f\n",
             s->tsInBufs, s->tsInCcErrs, s->tsOutBufs, s->vitcMuds, s->vitcSims,
             s->vitcJumps, s->vidDecFrms, s->audDecFrms, s->vidEncFrms,
             s->audEncFrms, s->vidEncFrmsHd, s->audEncFrmsHd, s->vizFrms,
             s->cirFrms, s->cirFrmsOk, s->cirPcrOk, s->udpOutLates, s->memMb,
             100.0 * s->cpuSecs);
}

/* ---------------------------------------------------------------------------
 * I2jHealthMonSampler_Init  @ 0x47af18 .. 0x47af28
 * (src ../I2jPipeline/I2jHealthMon.c:278)
 * Zero a standalone sampler.  (CU-only declaration in DWARF.)
 * --------------------------------------------------------------------------- */
void I2jHealthMonSampler_Init(I2jHealthMonSampler *self)
{
  memset(self, 0, sizeof(I2jHealthMonSampler));
}

/* ---------------------------------------------------------------------------
 * I2jHealthMonSampler_Sample  @ 0x47af28 .. 0x47af57
 * (src ../I2jPipeline/I2jHealthMon.c:286)
 * Flip the 2-deep ring and take the next sample into it.
 * --------------------------------------------------------------------------- */
void I2jHealthMonSampler_Sample(I2jHealthMonSampler *self,
                                I2JPipeline *pipeline)
{
  self->latestIx = ((unsigned char)self->latestIx + 1) & 1;
  I2jHealthMon_TakeSample(pipeline, &self->samples[self->latestIx]);
  ++self->n;
}

/* ---------------------------------------------------------------------------
 * I2jHealthMonSampler_GetDiff  @ 0x47af58 .. 0x47af98
 * (src ../I2jPipeline/I2jHealthMon.c:300)
 * Rate sample = newest - previous, scaled by the elapsed stream time.
 * --------------------------------------------------------------------------- */
void I2jHealthMonSampler_GetDiff(I2jHealthMonSampler *self,
                                 I2jHealthMonSample *s)
{
  I2jHealthMon_DiffSample(s, &self->samples[self->latestIx],
                          &self->samples[1 - self->latestIx]);
  I2jHealthMon_ScaleSample(s);
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_Init  @ 0x47af98 .. 0x47afb7
 * (src ../I2jPipeline/I2jHealthMon.c:341)
 * Zero the monitor; all events enabled (eventEnableMask -1).
 * --------------------------------------------------------------------------- */
void I2jHealthMon_Init(I2jHealthMon *self, I2JPipeline *pipeline)
{
  memset(self, 0, sizeof(I2jHealthMon));
  self->eventEnableMask = -1;
  self->pipeline = pipeline;
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_Start  @ 0x47afb8 .. 0x47b011
 * (src ../I2jPipeline/I2jHealthMon.c:352)
 * Spawn the 1 Hz worker thread (I2jHealthMon_TimerThread).
 * --------------------------------------------------------------------------- */
void I2jHealthMon_Start(I2jHealthMon *self)
{
  self->timerThreadHandle =
      CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)I2jHealthMon_TimerThread,
                   self, 0, &self->timerThreadID);
  if ( self->timerThreadHandle == NULL )
    g_printerr("I2jHealthMon: Can't create timer thread\n");
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_Print  @ 0x47b014 .. 0x47b02e
 * (src ../I2jPipeline/I2jHealthMon.c:372)
 * Print the newest rate sample (multi-line).
 * --------------------------------------------------------------------------- */
void I2jHealthMon_Print(I2jHealthMon *self)
{
  I2jHealthMon_PrintSample(&self->data[self->latestIx]);
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_PrintOneLine  @ 0x47b030 .. 0x47b0df
 * (src ../I2jPipeline/I2jHealthMon.c:377)
 * Print the newest rate sample (one line).  (Distinct code from
 * PrintSampleOneLine in the binary -- same format string.)
 * --------------------------------------------------------------------------- */
void I2jHealthMon_PrintOneLine(I2jHealthMon *self)
{
  I2jHealthMonSample *d = &self->data[self->latestIx];

  g_printerr("TsIn=%d, CC=%d, Out=%d Vitc=%d, Sim=%d, Jmp=%d Dec=%d/%d, "
             "Enc=%d/%d:%d/%d Viz=%d Cir=%d, OK=%d, PcrOk=%d Ul=%d "
             "Mem=%3.1f, Cpu=%3.0f\n",
             d->tsInBufs, d->tsInCcErrs, d->tsOutBufs, d->vitcMuds,
             d->vitcSims, d->vitcJumps, d->vidDecFrms, d->audDecFrms,
             d->vidEncFrms, d->audEncFrms, d->vidEncFrmsHd, d->audEncFrmsHd,
             d->vizFrms, d->cirFrms, d->cirFrmsOk, d->cirPcrOk, d->udpOutLates,
             d->memMb, 100.0 * d->cpuSecs);
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_PrintTotals  @ 0x47b0e0 .. 0x47b128
 * (src ../I2jPipeline/I2jHealthMon.c:382)
 * Print the per-event totals ("name count" lines for non-zero types).
 * --------------------------------------------------------------------------- */
void I2jHealthMon_PrintTotals(I2jHealthMon *self)
{
  int i;

  for ( i = 0; i < 21; ++i )
    if ( self->numEventsByType[i] != 0 )
      g_print("%12s %d\n", I2jHealthMon_EventStrings[i],
              self->numEventsByType[i]);
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_Check  @ 0x47b128 .. 0x47b457
 * (src ../I2jPipeline/I2jHealthMon.c:400)
 * Evaluate the 21 health rules (bit conditions documented in
 * include/I2jHealthMon.h) against the newest rate sample (`data') and the
 * rate deltas (`dataDelta').  For every set bit the per-type total is bumped
 * and the event name appended to a message; if any enabled bit is set the
 * "Health Event" report (sample + deltas) is printed.  Returns the event mask
 * (0 = healthy).  (The raw goto soup folds into the sequential rules below --
 * semantics preserved.)
 * --------------------------------------------------------------------------- */
int I2jHealthMon_Check(I2jHealthMon *self)
{
  I2jHealthMonSample *d = &self->data[self->latestIx];
  I2jHealthMonSample *dd = &self->dataDelta;
  int ev = 0;
  char msg[298];
  char *buf;
  int i;
  unsigned int bit;

  ev |= ( d->tsInCcErrs > 0 ) ? 0x1 : 0;
  if ( d->tsInBufs <= 99 && d->tsInBufs - dd->tsInBufs > 0 )
    ev |= 0x2;
  if ( dd->vitcMuds < -10 && d->vitcMuds <= 14 )
    ev |= 0x4;
  if ( d->vitcJumps > 0 )
    ev |= 0x8;
  if ( dd->audDecFrms <= -11 )
    ev |= 0x10;
  if ( dd->vidDecFrms < -10 && d->vidDecFrms <= 19 )
    ev |= 0x20;
  if ( dd->vizFrms < -5 && d->vizFrms <= 19 )
    ev |= 0x40;
  if ( dd->cirFrms <= -4 )
    ev |= 0x80;
  if ( dd->cirFrmsOk <= -4 )
    ev |= 0x100;
  if ( d->cirSkips > 0 )
    ev |= 0x200;
  if ( d->cirWaits > 0 )
    ev |= 0x400;
  if ( d->cirLates > 0 )
    ev |= 0x800;
  if ( d->cirTooLates > 0 )
    ev |= 0x1000;
  if ( dd->audEncFrms <= -6 )
    ev |= 0x2000;
  if ( dd->vidEncFrms < -5 && d->vidEncFrms <= 9 )
    ev |= 0x4000;
  if ( dd->tsOutBufs <= -21 )
    ev |= 0x8000;

  /* clock/timestamp sanity (bit 0x010000): the stream clock must sit within
   * +/-100 ms of its 1 s boundary and the OS tick step within 999..1100 ms. */
  {
    long long ts = d->ts;
    int ts_bad = 0;

    if ( (int)(ts >> 32) > 0 )
      ts_bad = 1;
    else if ( ts <= 999999999LL )
    {
      if ( 1000000000LL - ts > 100000000LL )
        ts_bad = 1;
    }
    else if ( (unsigned int)ts > 0x4190AB00u /* 1,100,000,000 */ )
      ts_bad = 1;
    if ( TwcShm_TicksToMs(d->tsOs) > 999 )
    {
      if ( TwcShm_TicksToMs(d->tsOs) > 1100 )
        ts_bad = 1;
    }
    else if ( 1000 - TwcShm_TicksToMs(d->tsOs) > 100 )
      ts_bad = 1;
    if ( ts_bad )
      ev |= 0x10000;
  }

  if ( d->udpOutLates > 0 )
    ev |= 0x20000;
  if ( dd->cirPcrOk < -5 )
    ev |= 0x40000;
  if ( dd->audEncFrmsHd <= -6 )
    ev |= 0x80000;
  if ( dd->vidEncFrmsHd < -5 && d->vidEncFrmsHd <= 9 )
    ev |= 0x100000;

  if ( ev == 0 )
    return 0;

  /* tally and name the set bits */
  buf = msg;
  for ( i = 0, bit = 1; i < 21; ++i, bit <<= 1 )
  {
    if ( (ev & (int)bit) != 0 )
    {
      ++self->numEventsByType[i];
      buf += sprintf(buf, "%s ", I2jHealthMon_EventStrings[i]);
    }
  }
  if ( (ev & (int)self->eventEnableMask) != 0 )
  {
    g_printerr("Health Event %08X %s\n", ev, msg);
    I2jHealthMon_PrintSample(&self->data[self->latestIx]);
    g_printerr("Deltas\n");
    I2jHealthMon_PrintSample(&self->dataDelta);
  }
  return ev;
}

/* ---------------------------------------------------------------------------
 * I2jHealthMon_TimerThread  @ 0x47b458 .. 0x47b56e
 * (src ../I2jPipeline/I2jHealthMon.c:468)
 * The 1 Hz worker (never returns): register with TwcSys, then every second
 * sample into the 2-deep ring, form the per-second rate sample (`data') and
 * the rate delta (`dataDelta') and every `tick' seconds run the health rules.
 * Scheduling as decompiled: first check after 20 s (warm-up); after a check
 * that raised events the next check is 5 s out, after a clean check the next
 * one is 1 s out.  Health events bump numHealthEvents (and numTsEvents for
 * the 0x010000 clock bit).
 * --------------------------------------------------------------------------- */
DWORD WINAPI I2jHealthMon_TimerThread(LPVOID lpParam)
{
  I2jHealthMon *self = (I2jHealthMon *)lpParam;
  int tick = 20;
  int ix = 1;

  TwcSys_RegisterThread("HealthMon", self->timerThreadID);
  for ( ;; )
  {
    int prev = ix ^ 1;
    int ev;

    Sleep(0x3E8u);                      /* 1000 ms */
    ++self->numSamples;
    I2jHealthMon_TakeSample(self->pipeline, &self->samples[ix]);
    I2jHealthMon_DiffSample(&self->data[ix], &self->samples[ix],
                            &self->samples[prev]);
    I2jHealthMon_DiffSample(&self->dataDelta, &self->data[ix],
                            &self->data[prev]);
    self->latestIx = ix;
    if ( tick == 0 || --tick == 0 )
    {
      ev = I2jHealthMon_Check(self);
      if ( ev != 0 )
      {
        ++self->numHealthEvents;
        if ( (ev & 0x10000) != 0 )
          ++self->numTsEvents;
        tick = 5;
      }
      else
      {
        tick = 0;
      }
    }
    ix = prev;
  }
}
