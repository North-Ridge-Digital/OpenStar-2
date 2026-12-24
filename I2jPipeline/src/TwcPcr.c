/* ===========================================================================
 * TwcPcr.c -- PCR tracking: TS-II card driver clock feed + stream skew.
 *
 * Purpose in the pipeline
 * -----------------------
 * Receives Program Clock References from the TWC MPEG-TS demux and
 *   (a) forwards each PCR to the IntelliStar 2 HD TS-II card driver
 *       (\\.\TS_II_BUS\Board, IOCTL 0x222466) in 27 MHz ticks so the
 *       hardware transport clock follows the incoming stream;
 *   (b) feeds the accumulated measured skew to the software stream clock
 *       (TwcStreamClock) for PTS correction;
 *   (c) keeps traceability counters and a 1-in-30-PCRs debug trace line.
 *
 * Key data structures
 * -------------------
 * TwcPcr (include/TwcPcr.h) -- the tracker object.
 * GstMpegTSBaseCallbacks -- 8-byte callback table {pcr_received,
 *       adj_pts_by_skew} handed to the demux's "set-callbacks" action signal;
 *       declared in THIS file per DWARF (../I2jGstLib/TwcPcr.c:34..41).
 *
 * GStreamer hooks
 * ---------------
 * No elements/properties here.  TwcPcr_Start emits the action signal
 *   g_signal_emit_by_name (demux, "set-callbacks", <callback table>,
 *                          <callback_data>, <int[4] scratch>)
 * on the mpegtsdemux (TwcMpegTSDemuxBase); its class handler is
 * mpegts_base_set_callbacks (base, callbacks, callback_data) (see
 * ../I2jGstLib/mpegtsdemux/mpegtsbase.c:191).  TwcPcr_Stop passes the
 * "remove" table (NULL callback) to detach.
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcPcr.c  (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcPcr.c (Hex-Rays 9.4 export)
 * Static helpers TwcPcr_driver_open/_close/_put_pcr (DWARF decl lines
 * 182/209/222) were inlined away by the compiler and have no standalone code;
 * their bodies below are re-expanded from the inline sites (INFER, marked).
 * Field accesses were mapped from raw offsets to the DWARF member names of
 * TwcPcr (all 13 offsets cross-checked).  Functions are __cdecl per DWARF
 * (keyword dropped).  Hex-Rays' bogus (I2JPipeline *) casts on format
 * strings / g_free() arguments are decompiler artifacts and are dropped.
 * File-scope data names/initializers were recovered from the shipped PE
 * (.data VAs 0x48d280 / 0x48d288).
 * =========================================================================== */

#include <string.h>       /* memset */
#include <stdio.h>
#include <glib.h>         /* g_printerr */
#include <gst/gst.h>      /* GstElement, g_signal_emit_by_name */
#include <windows.h>      /* CreateFileA, DeviceIoControl, GetLastError ... */
#include "TwcPcr.h"

/* ../I2jGstLib/TwcPcr.c:34 .. :41 -- demux callback table layout.  Local copy
 * guarded by the umbrella's TWCTYPE macro (F1 dedupe). */
#ifndef TWCTYPE_GstMpegTSBaseCallbacks_DEFINED
#define TWCTYPE_GstMpegTSBaseCallbacks_DEFINED
typedef struct {
    void (*pcr_received)(gpointer callback_data, gint pid,
                         gint64 pcr_ns, gint64 skew_ns);  /* +0 */
    gboolean adj_pts_by_skew;                             /* +4 */
} GstMpegTSBaseCallbacks;
#endif /* TWCTYPE_GstMpegTSBaseCallbacks_DEFINED */

/* ---- file-scope data ---------------------------------------------------- */

/* CU-local declarations (DWARF decl lines; none of these appear in
 * ../I2jGstLib/TwcPcr.h). */
void TwcPcr_pcr_received(gpointer callback_data, gint pid,
                         gint64 pcr_ns, gint64 skew_ns);   /* .c:127 */
static gboolean TwcPcr_driver_open(TwcPcr *self);          /* .c:182 */
static void TwcPcr_driver_close(TwcPcr *self);             /* .c:209 */
static gboolean TwcPcr_driver_put_pcr(TwcPcr *self, gint64 pcr); /* .c:222 */

/* Two "set-callbacks" tables (contents recovered from the shipped binary's
 * .data: attach at VA 0x48d280 = {0x0040FE58 == &TwcPcr_pcr_received, 0},
 * remove at VA 0x48d288 = {NULL, 1}).  DWARF names: _GstMpegTSBaseCallbacks
 * (:47) and _GstMpegTSBaseCallbacks_remove (:53).
 * adj_pts_by_skew semantics are implemented in mpegtsbase.c (whether the demux
 * shifts PTS by the measured skew).
 * ------------------------------------------------------------------------- */
static GstMpegTSBaseCallbacks _GstMpegTSBaseCallbacks = {
    TwcPcr_pcr_received,          /* +0 pcr_received  (PE .data 0x48d280) */
    0                             /* +4 adj_pts_by_skew == FALSE */
};
static GstMpegTSBaseCallbacks _GstMpegTSBaseCallbacks_remove = {
    NULL,                         /* +0 pcr_received == NULL -> detach */
    1                             /* +4 adj_pts_by_skew == TRUE */
};

/* most recent skew in us, for the "dif=" column of the trace line
 * (IDA local label lastSkewUs_45653 -> lastSkewUs; file-static). */
static int lastSkewUs;

/* ---------------------------------------------------------------------------
 * TwcPcr_driver_open  (src ../I2jGstLib/TwcPcr.c:182)
 * INFER: static helper, fully inlined into TwcPcr_Start in the binary (no
 * standalone code); body re-expanded from that site.  Opens the TS-II card
 * driver with read/write sharing and OVERLAPPED I/O.  The return value is
 * ignored at the call site.
 * --------------------------------------------------------------------------- */
static gboolean TwcPcr_driver_open(TwcPcr *self)
{
  self->driver_handle = CreateFileA(
      "\\\\.\\TS_II_BUS\\Board",
      0xC0000000u,          /* GENERIC_READ | GENERIC_WRITE */
      3u,                   /* FILE_SHARE_READ | FILE_SHARE_WRITE */
      NULL,
      3u,                   /* OPEN_EXISTING */
      0x40000000u,          /* FILE_FLAG_OVERLAPPED */
      NULL);
  if ( self->driver_handle == INVALID_HANDLE_VALUE )
  {
    g_printerr("TwcPcr: Unable to open the driver. %d\n", GetLastError());
    return FALSE;           /* INFER from the gboolean prototype */
  }
  g_printerr("TwcPcr: Good driver open\n");
  return TRUE;              /* INFER from the gboolean prototype */
}

/* ---------------------------------------------------------------------------
 * TwcPcr_driver_close  (src ../I2jGstLib/TwcPcr.c:209)
 * INFER: static helper, fully inlined into TwcPcr_Stop in the binary; body
 * re-expanded from that site.  Closes the driver handle if open.
 * --------------------------------------------------------------------------- */
static void TwcPcr_driver_close(TwcPcr *self)
{
  if ( self->driver_handle != INVALID_HANDLE_VALUE )
    CloseHandle(self->driver_handle);
  self->driver_handle = INVALID_HANDLE_VALUE;
}

/* ---------------------------------------------------------------------------
 * TwcPcr_driver_put_pcr  (src ../I2jGstLib/TwcPcr.c:222)
 * INFER: static helper, fully inlined into TwcPcr_pcr_received in the binary;
 * body re-expanded from that site.  Converts the PCR from nanoseconds to
 * 27 MHz ticks (ticks = ns * 27 / 1000) and sends it to the TS-II card driver
 * via IOCTL 0x222466 (8-byte input buffer).  Counts good/bad IOCTLs; logs
 * every 100th failure (1st, 101st, ...).  Return value is ignored at the
 * inlined call site (INFER: TRUE on IOCTL success).
 * --------------------------------------------------------------------------- */
static gboolean TwcPcr_driver_put_pcr(TwcPcr *self, gint64 pcr)
{
  HANDLE hDevice;
  gint64 inBuffer[5];        /* only inBuffer[0..0] is sent (8 bytes) */
  DWORD bytesReturned[4];    /* DWARF array shape; only [0] is read */
  DWORD lastError;
  gint nBad;

  hDevice = self->driver_handle;
  if ( hDevice == INVALID_HANDLE_VALUE )
    return FALSE;            /* INFER: driver not open */

  inBuffer[0] = 27 * pcr / 1000;   /* ns -> 27 MHz PCR ticks */
  if ( DeviceIoControl(hDevice, 0x222466, inBuffer, 8u, NULL, 0,
                       bytesReturned, NULL) != 0 )
  {
    ++self->nGoodDriver;
    return TRUE;
  }
  nBad = self->nBadDriver + 1;
  self->nBadDriver = nBad;
  if ( nBad % 100 == 1 )
  {
    DWORD bytes = bytesReturned[0];
    lastError = GetLastError();
    g_printerr("TwcPcr_driver_put_pcr: Error : %d, bytesReturned=%X\n",
               lastError, bytes);
  }
  return FALSE;
}

/* ---------------------------------------------------------------------------
 * TwcPcr_pcr_received  @ 0x40fe58 .. 0x4101a2
 * (src ../I2jGstLib/TwcPcr.c:127)
 * Demux "pcr_received" callback (callback_data == the TwcPcr).  Ignores PCRs
 * of other PIDs; records the PCR, feeds it to the driver, feeds the skew
 * accumulator to the stream clock (note: the PREVIOUS accumulator value is
 * applied first, then the new sample is folded in at 1/256), stores the
 * instantaneous |skew| in us and prints a trace line every 30th PCR when
 * trace_level bit 0 is set.
 * --------------------------------------------------------------------------- */
void TwcPcr_pcr_received(gpointer callback_data, gint pid,
                         gint64 pcr_ns, gint64 skew_ns)
{
  TwcPcr *self = (TwcPcr *)callback_data;
  int myPid;
  TwcStreamClock *streamClock;
  gint logCount;
  gint skew_us;

  myPid = self->pcrPid;
  if ( myPid != pid )
    return;

  self->lastPcr = pcr_ns;
  ++self->nCallbacks;
  TwcPcr_driver_put_pcr(self, pcr_ns);   /* INFER: inlined in the binary */

  streamClock = self->twcStreamClock;
  if ( streamClock != NULL )
  {
    twc_stream_clock_set_skew(streamClock, -self->skewAccum);
    self->skewAccum += skew_ns / 256;
  }

  /* |skew| in microseconds (C truncating division kept as decompiled) */
  skew_us = (int)skew_ns / -1000;
  if ( (int)skew_ns / 1000 >= 0 )
    skew_us = (int)skew_ns / 1000;
  self->skewUs = skew_us;

  logCount = self->logCount;
  if ( logCount != 0 )
  {
    logCount -= 1;
  }
  else
  {
    if ( (self->trace_level & 1) != 0 )
    {
      gint64 ns, hr;
      gint min, sec;

      if ( (int)(pcr_ns >> 32) == -1 && (int)pcr_ns == -1 )  /* == (gint64)-1 */
      {
        /* placeholder time for an unset PCR */
        ns = 999999999;
        sec = 99;
        min = 99;
        hr = 99;
      }
      else
      {
        ns = pcr_ns % 0x3B9ACA00uLL;          /* 1e9  -> ns field */
        sec = (gint)(pcr_ns / 0x3B9ACA00uLL % 0x3C);        /* seconds */
        min = (gint)(pcr_ns / 0xDF8475800uLL % 0x3C);       /* 60e9 -> minutes */
        hr = pcr_ns / 0x34630B8A000uLL;       /* 3.6e12 -> hours */
      }
      g_printerr(
          "TwcPcr callback: pid=%d, pcr=%u:%02u:%02u.%09u, nCb=%d, "
          "nGoodDriver=%d, skew=%4d, dif=%3d, accum=%d us\n",
          myPid,
          (unsigned)hr, min, sec, (unsigned)ns,
          self->nCallbacks,
          self->nGoodDriver,
          (int)skew_ns / 1000,
          (int)skew_ns / 1000 - lastSkewUs,
          (unsigned int)(self->skewAccum / 1000LL));
      lastSkewUs = (int)skew_ns / 1000;
    }
    logCount = 29;
  }
  self->logCount = logCount;
}

/* ---------------------------------------------------------------------------
 * TwcPcr_Init  @ 0x4101a4 .. 0x4101bd
 * (src ../I2jGstLib/TwcPcr.c:62)
 * Zero-init the tracker and mark the driver handle closed.
 * --------------------------------------------------------------------------- */
void TwcPcr_Init(TwcPcr *self)
{
  memset(self, 0, sizeof(TwcPcr));
  self->driver_handle = INVALID_HANDLE_VALUE;
}

/* ---------------------------------------------------------------------------
 * TwcPcr_Start  @ 0x4101c0 .. 0x41027a
 * (src ../I2jGstLib/TwcPcr.c:71)
 * Optionally open the TS-II card driver, then attach the "pcr_received"
 * callback table to the demux via its "set-callbacks" action signal.
 * --------------------------------------------------------------------------- */
void TwcPcr_Start(TwcPcr *self, GstElement *demux, gboolean sendToDriver)
{
  int nu[4];   /* passed by reference as the signal's 3rd argument (DWARF
                * name 'nu'); the demux-side handler
                * mpegts_base_set_callbacks() takes (base, callbacks,
                * callback_data) -- the extra 16-byte scratch is not visible
                * from this CU. */

  self->sendToDriver = sendToDriver;
  if ( sendToDriver != 0 )
    TwcPcr_driver_open(self);          /* INFER: inlined in the binary */
  self->demux = demux;
  g_signal_emit_by_name(demux, "set-callbacks",
                        &_GstMpegTSBaseCallbacks, self, nu);
}

/* ---------------------------------------------------------------------------
 * TwcPcr_Stop  @ 0x410294 .. 0x4102ef
 * (src ../I2jGstLib/TwcPcr.c:108)
 * Detach the callbacks (NULL pcr_received) from the demux and close the
 * driver.  CU-only declaration in DWARF (not in TwcPcr.h).
 * --------------------------------------------------------------------------- */
void TwcPcr_Stop(TwcPcr *self)
{
  GstElement *demux;
  int nu[4];   /* see TwcPcr_Start */

  demux = self->demux;
  if ( demux != NULL )
  {
    g_signal_emit_by_name(demux, "set-callbacks",
                          &_GstMpegTSBaseCallbacks_remove, NULL, nu);
    self->demux = NULL;
  }
  TwcPcr_driver_close(self);           /* INFER: inlined in the binary */
}

/* ---------------------------------------------------------------------------
 * TwcPcr_SetPid  @ 0x41027c .. 0x410288
 * (src ../I2jGstLib/TwcPcr.c:92)
 * Select the MPEG-TS PID whose PCRs are tracked.
 * --------------------------------------------------------------------------- */
void TwcPcr_SetPid(TwcPcr *self, int pcrPid)
{
  self->pcrPid = pcrPid;
}

/* ---------------------------------------------------------------------------
 * TwcPcr_SetMasterClock  @ 0x410288 .. 0x410294
 * (src ../I2jGstLib/TwcPcr.c:100)
 * Attach the software stream clock that receives the skew updates.
 * --------------------------------------------------------------------------- */
void TwcPcr_SetMasterClock(TwcPcr *self, TwcStreamClock *twcStreamClock)
{
  self->twcStreamClock = twcStreamClock;
}
