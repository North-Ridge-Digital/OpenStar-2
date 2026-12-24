/* ===========================================================================
 * TwcEmAudioMgr.c -- emergency-audio manager (auto failover to EM audio)
 *
 * Purpose in the pipeline
 * -----------------------
 * Watches the appliance's emergency ("EM") audio feed and failovers the audio
 * output between three sources behind a 'twc-input-selector' element
 * ("aud_em_mux"): the normal downmixed program audio ("Normal"/DownMix), the
 * EM audio feed ("EM") and a test tone ("Tone", an audiotestsrc).  In Auto
 * mode a GstPadProbe on the EM pad scans every buffer for non-silence: audio
 * present flips the selector to EM immediately; after 'emAudSilence'
 * consecutive silent buffers it falls back to Normal.  Every switch is
 * logged and counted (num_switches).
 *
 * Sub-pipeline built by TwcEmAudioMgr_Init (all in self->bin):
 *   norm_src (pad) -> audioconvert "aud_em_downmix" -> capsfilter "aud_em_caps"
 *     -> twcaudiolevel "aud_em_level" -> mux sink_1 ("Normal"/primary pad)
 *   audiotestsrc "aud_em_testsrc" -> capsfilter "aud_em_caps_em"
 *     -> twcqueue "aud_em_test_queue" -> mux sink_2 ("Tone"/test pad)
 *   em_src (pad) -> twcqueue "aud_em_norm_queue" -> mux sink_3 ("EM" pad,
 *     probe attached) ; mux "src" -> self->aud_em_out.
 * Both capsfilters force "audio/x-raw,channels=1,rate=48000,format=S16LE"
 * (S32LE when aud_32bit); twcaudiolevel gets 'gain' = emAudGainHd for 5.1
 * (num_chans == 6) else emAudGain.
 *
 * Key data structures
 * -------------------
 * - TwcEmAudioMgr (../I2jGstLib/TwcEmAudioMgr.h:25, size 112): bin + the two
 *   source pads (norm_src/em_src), format config (aud_32bit, num_chans,
 *   emAudGain/emAudGainHd, emAudSilence), the built elements/pads, the
 *   commanded vs active source (cmd_src/cur_src, TwcEmAudioMgrSrc:
 *   DownMix=0/EM=1/Tone=2/Auto=3) and silence_count/num_switches.
 *
 * Element inventory created here (factory, instance name):
 *   twc-input-selector "aud_em_mux"   (props used: sync-streams=1,
 *                                      sync-mode=0 (0x478629..478654),
 *                                      active-pad [pad object])
 *   audioconvert       "aud_em_downmix"
 *   capsfilter         "aud_em_caps", "aud_em_caps_em"   (prop: caps)
 *   twcaudiolevel      "aud_em_level"  (prop: gain, double)
 *   audiotestsrc       "aud_em_testsrc" (props: do-timestamp=1,
 *                                        samplesperbuffer=1536, is-live=1,
 *                                        volume=0.1  (0x47891c..47896f))
 *   twcqueue           "aud_em_test_queue", "aud_em_norm_queue"
 *                      (props: max-size-buffers=0, max-size-bytes=0,
 *                       max-size-time=200ms/3s, min-delay-time=2.2s --
 *                       0x4789ff..478a5a, 0x478b14..478b6f)
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcEmAudioMgr.c   Funcs: 4 @ 0x0047843c .. 0x00478da0
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/

#include "TwcEmAudioMgr.h"
#include <glib.h>
#include <gst/gst.h>
#include "TwcInputSelector.h"

/* TwcEmAudioMgr_GetSrcString: ../I2jGstLib/TwcEmAudioMgr.c:21, inlined at
 * every use.  GCC turned the switch into the CSWTCH table at .rdata 0x4a9dbc
 * = {"Normal","EM","Tone","Auto"}; the default is "??" (0x4a9b78). */
static const gchar *TwcEmAudioMgr_GetSrcString(TwcEmAudioMgrSrc src)
{
  switch (src) {
  case TwcEmAudioMgrSrc_DownMix: return "Normal";
  case TwcEmAudioMgrSrc_EM:     return "EM";
  case TwcEmAudioMgrSrc_Tone:   return "Tone";
  case TwcEmAudioMgrSrc_Auto:   return "Auto";
  default:                      return "??";
  }
}

/* TwcEmAudioMgr_Probe @ 0x47843c   [0x0047843c .. 0x004785f9]
 *   orig ../I2jGstLib/TwcEmAudioMgr.c:85   DWARF .debug_info+0x1b2523
 *   Buffer probe on the EM pad (Auto mode only): scan each buffer for any
 *     non-zero sample -- audio present flips the selector to EM at once, all-
 *     zero buffers count toward emAudSilence and then fall back to Normal;
 *     switches are logged via TwcEmAudioMgr_GetSrcString.
 */
GstPadProbeReturn __cdecl TwcEmAudioMgr_Probe(GstPad *pad, GstPadProbeInfo *info, gpointer user_data)
{
  TwcEmAudioMgr *self = (TwcEmAudioMgr *)user_data;
  GstBuffer *buf;             /* was data */
  GstMapInfo map;             /* was v14[8]/v15/v16 (map.data at +8, map.size at +12) */
  guint nsamples;             /* was v5 */
  gint i;                     /* was v6/v13 */
  gint silentCtr;             /* was v7/v8 */
  TwcEmAudioMgrSrc prev;      /* was v9/v11 */
  const char *prevName;

  if ( (info->type & 0x10) == 0 )   /* data probes only (mask 0x10) */
    return GST_PAD_PROBE_OK;
  buf = (GstBuffer *)info->data;
  if ( buf == NULL || self->cmd_src != TwcEmAudioMgrSrc_Auto )
    return GST_PAD_PROBE_OK;
  gst_buffer_map(buf, &map, 1);     /* GST_MAP_READ */
  if ( self->aud_32bit != 0 )
  {
    /* 32-bit samples: look for any non-zero guint32 in the buffer */
    nsamples = map.size >> 2;
    if ( nsamples != 0 )
    {
      if ( *(guint32 *)map.data == 0 )
      {
        i = 0;
        while ( nsamples != ++i )
        {
          if ( ((guint32 *)map.data)[i] != 0 )
            goto LABEL_18;
        }
        goto LABEL_11;
      }
LABEL_18:                   /* audio present in this buffer */
      prev = self->cur_src;
      if ( prev != TwcEmAudioMgrSrc_EM )
      {
        self->cur_src = TwcEmAudioMgrSrc_EM;
        ++self->num_switches;
        g_object_set(self->aud_em_mux, "active-pad", self->aud_em_em_pad, NULL);
        if ( prev > TwcEmAudioMgrSrc_Auto )
          prevName = "??";
        else
          prevName = TwcEmAudioMgr_GetSrcString(prev);
        g_printerr("TwcEmAudioMgr: Switched from %s to %s\n", prevName, "EM");
      }
      self->silence_count = 0;
      goto LABEL_23;
    }
  }
  else
  {
    /* 16-bit samples: look for any non-zero guint16 in the buffer */
    nsamples = map.size >> 1;
    if ( nsamples != 0 )
    {
      if ( *(guint16 *)map.data == 0 )
      {
        i = 0;
        while ( nsamples != ++i )
        {
          if ( ((guint16 *)map.data)[i] != 0 )
            goto LABEL_18;
        }
        goto LABEL_11;
      }
      goto LABEL_18;
    }
  }
  if ( nsamples != 0 )
    goto LABEL_18;
LABEL_11:                   /* silent (or empty) buffer */
  silentCtr = self->silence_count;
  /* saturating silence counter; fall back after emAudSilence buffers */
  if ( silentCtr == 0x7FFFFFFF || (silentCtr = silentCtr + 1, self->silence_count = silentCtr, silentCtr >= self->emAudSilence) )
  {
    prev = self->cur_src;
    if ( prev != TwcEmAudioMgrSrc_DownMix )
    {
      self->cur_src = TwcEmAudioMgrSrc_DownMix;
      ++self->num_switches;
      g_object_set(self->aud_em_mux, "active-pad", self->aud_em_primary_pad, NULL);
      if ( prev > TwcEmAudioMgrSrc_Auto )
        prevName = "??";
      else
        prevName = TwcEmAudioMgr_GetSrcString(prev);
      g_printerr("TwcEmAudioMgr: Switched from %s to %s\n", prevName, "Normal");
    }
  }
LABEL_23:
  gst_buffer_unmap(buf, &map);
  return GST_PAD_PROBE_OK;
}

/* TwcEmAudioMgr_Init @ 0x4785fc   [0x004785fc .. 0x00478c7c]
 *   orig ../I2jGstLib/TwcEmAudioMgr.c:161   DWARF .debug_info+0x1b272f
 *   Build the EM-audio sub-pipeline (downmix/caps/level/selector, test tone
 *     branch, EM branch with the silence probe), link everything into
 *     self->bin and start in Auto/DownMix mode.
 */
gboolean __cdecl TwcEmAudioMgr_Init(TwcEmAudioMgr *self)
{
  GstPad *src, *sink;
  GstCaps *caps;
  gchar *capsStr;
  gdouble gain;
  /* INFERRED: the failure path (0x478c4c) passes only the format to
   * g_printerr -- no store to the %s slot on any edge, i.e. the source
   * printed a variable that is never assigned.  Kept as such. */
  const char *errStr;

  if ( self->emAudSilence <= 0 )        /* 0x47860c / 0x478c64 */
    self->emAudSilence = 60;

  /* output selector */
  self->aud_em_mux = gst_element_factory_make("twc-input-selector", "aud_em_mux");
  g_object_set(self->aud_em_mux, "sync-streams", 1, "sync-mode", 0, NULL);
  gst_bin_add_many(self->bin, self->aud_em_mux, NULL);
  self->aud_em_out = gst_element_get_static_pad(self->aud_em_mux, "src");

  /* primary branch: norm_src -> audioconvert -> capsfilter -> twcaudiolevel -> mux */
  src = self->norm_src;
  self->aud_em_downmix = gst_element_factory_make("audioconvert", "aud_em_downmix");
  gst_bin_add(self->bin, self->aud_em_downmix);
  sink = gst_element_get_static_pad(self->aud_em_downmix, "sink");
  if ( gst_pad_link(src, sink) != GST_PAD_LINK_OK )
    goto fail;
  gst_object_unref(src);
  gst_object_unref(sink);
  src = gst_element_get_static_pad(self->aud_em_downmix, "src");

  capsStr = g_strdup_printf("audio/x-raw,channels=1,rate=48000,format=%s",
                            self->aud_32bit ? "S32LE" : "S16LE");
  caps = gst_caps_from_string(capsStr);
  g_free(capsStr);
  self->aud_em_caps = gst_element_factory_make("capsfilter", "aud_em_caps");
  g_object_set(self->aud_em_caps, "caps", caps, NULL);
  gst_bin_add_many(self->bin, self->aud_em_caps, NULL);
  self->aud_em_caps_em = gst_element_factory_make("capsfilter", "aud_em_caps_em");
  g_object_set(self->aud_em_caps_em, "caps", caps, NULL);
  gst_bin_add_many(self->bin, self->aud_em_caps_em, NULL);
  gst_caps_unref(caps);
  sink = gst_element_get_static_pad(self->aud_em_caps, "sink");
  if ( gst_pad_link(src, sink) != GST_PAD_LINK_OK )
    goto fail;
  gst_object_unref(src);
  gst_object_unref(sink);
  src = gst_element_get_static_pad(self->aud_em_caps, "src");

  gain = self->num_chans == 6 ? self->emAudGainHd : self->emAudGain;   /* 0x478822 */
  self->aud_em_level = gst_element_factory_make("twcaudiolevel", "aud_em_level");
  g_object_set(self->aud_em_level, "gain", gain, NULL);
  gst_bin_add(self->bin, self->aud_em_level);
  sink = gst_element_get_static_pad(self->aud_em_level, "sink");
  if ( gst_pad_link(src, sink) != GST_PAD_LINK_OK )
    goto fail;
  gst_object_unref(src);
  gst_object_unref(sink);
  src = gst_element_get_static_pad(self->aud_em_level, "src");
  sink = gst_element_get_request_pad(self->aud_em_mux, "sink_%u");
  if ( gst_pad_link(src, sink) != GST_PAD_LINK_OK )
    goto fail;
  gst_object_unref(sink);
  gst_object_unref(src);
  self->aud_em_primary_pad = sink;

  /* tone branch: audiotestsrc -> capsfilter -> twcqueue -> mux */
  self->aud_em_testsrc = gst_element_factory_make("audiotestsrc", "aud_em_testsrc");
  g_object_set(self->aud_em_testsrc, "do-timestamp", 1, "samplesperbuffer", 1536,
               "is-live", 1, "volume", 0.1, NULL);
  gst_bin_add(self->bin, self->aud_em_testsrc);
  src = gst_element_get_static_pad(self->aud_em_testsrc, "src");
  sink = gst_element_get_static_pad(self->aud_em_caps_em, "sink");
  if ( gst_pad_link(src, sink) != GST_PAD_LINK_OK )
    goto fail;
  gst_object_unref(src);
  gst_object_unref(sink);
  src = gst_element_get_static_pad(self->aud_em_caps_em, "src");
  self->aud_em_test_queue = gst_element_factory_make("twcqueue", "aud_em_test_queue");
  g_object_set(self->aud_em_test_queue, "max-size-buffers", 0, "max-size-bytes", 0,
               "max-size-time", (guint64)200000000, "min-delay-time", (guint64)2200000000LL, NULL);
  gst_bin_add(self->bin, self->aud_em_test_queue);
  sink = gst_element_get_static_pad(self->aud_em_test_queue, "sink");
  if ( gst_pad_link(src, sink) != GST_PAD_LINK_OK )
    goto fail;
  gst_object_unref(src);
  gst_object_unref(sink);
  src = gst_element_get_static_pad(self->aud_em_test_queue, "src");
  sink = gst_element_get_request_pad(self->aud_em_mux, "sink_%u");
  if ( gst_pad_link(src, sink) != GST_PAD_LINK_OK )
    goto fail;
  gst_object_unref(src);
  gst_object_unref(sink);
  self->aud_em_test_pad = sink;

  /* EM branch: em_src -> twcqueue -> mux, silence probe on the mux pad */
  src = self->em_src;
  self->aud_em_norm_queue = gst_element_factory_make("twcqueue", "aud_em_norm_queue");
  g_object_set(self->aud_em_norm_queue, "max-size-buffers", 0, "max-size-bytes", 0,
               "max-size-time", (guint64)3000000000LL, "min-delay-time", (guint64)2200000000LL, NULL);
  gst_bin_add(self->bin, self->aud_em_norm_queue);
  sink = gst_element_get_static_pad(self->aud_em_norm_queue, "sink");
  if ( gst_pad_link(src, sink) != GST_PAD_LINK_OK )
    goto fail;
  gst_object_unref(src);
  gst_object_unref(sink);
  src = gst_element_get_static_pad(self->aud_em_norm_queue, "src");
  sink = gst_element_get_request_pad(self->aud_em_mux, "sink_%u");
  if ( gst_pad_link(src, sink) != GST_PAD_LINK_OK )
    goto fail;
  gst_pad_add_probe(sink, GST_PAD_PROBE_TYPE_BUFFER, TwcEmAudioMgr_Probe, self, NULL);
  gst_object_unref(src);
  gst_object_unref(sink);
  self->aud_em_em_pad = sink;
  self->cmd_src = TwcEmAudioMgrSrc_Auto;
  self->cur_src = TwcEmAudioMgrSrc_DownMix;
  self->silence_count = 0x7FFFFFFF;   /* force the first silent buffer to trip */
  return 1;

fail:
  g_printerr("TwcEmAudioMgr: %s\n", errStr);
  return 0;
}

/* TwcEmAudioMgr_SetSrc @ 0x478c7c   [0x00478c7c .. 0x00478d45]
 *   orig ../I2jGstLib/TwcEmAudioMgr.c:409   DWARF .debug_info+0x1b2fec
 *   Command a source (Auto resolves to DownMix until the probe acts); on
 *     change, point the selector's active-pad at the right branch pad, count
 *     and log the switch.
 */
gboolean __cdecl TwcEmAudioMgr_SetSrc(TwcEmAudioMgr *self, TwcEmAudioMgrSrc src)
{
  TwcEmAudioMgrSrc v2;
  TwcEmAudioMgrSrc cur_src;
  const char *v4;
  const char *v5;
  GstPad *aud_em_em_pad;

  /* Auto commands resolve to DownMix here; the probe performs the real
   * auto-switching while cmd_src == Auto. */
  v2 = TwcEmAudioMgrSrc_DownMix;
  if ( src != TwcEmAudioMgrSrc_Auto )
    v2 = src;
  self->cmd_src = src;
  cur_src = self->cur_src;
  if ( v2 != cur_src )
  {
    self->cur_src = v2;
    ++self->num_switches;
    if ( v2 == TwcEmAudioMgrSrc_EM )
    {
      aud_em_em_pad = self->aud_em_em_pad;
    }
    else
    {
      if ( v2 != TwcEmAudioMgrSrc_Tone )
      {
        g_object_set(self->aud_em_mux, "active-pad", self->aud_em_primary_pad, NULL);
        if ( (unsigned int)v2 > TwcEmAudioMgrSrc_Auto )
        {
          v4 = "??";
          if ( (unsigned int)cur_src <= TwcEmAudioMgrSrc_Auto )
          {
LABEL_8:
            v5 = TwcEmAudioMgr_GetSrcString(cur_src);
LABEL_9:
            g_printerr("TwcEmAudioMgr: Switched from %s to %s\n", v5, v4);
            return 1;
          }
LABEL_14:
          v5 = "??";
          goto LABEL_9;
        }
LABEL_13:
        v4 = TwcEmAudioMgr_GetSrcString(v2);
        if ( (unsigned int)cur_src <= TwcEmAudioMgrSrc_Auto )
          goto LABEL_8;
        goto LABEL_14;
      }
      aud_em_em_pad = self->aud_em_test_pad;
    }
    g_object_set(self->aud_em_mux, "active-pad", aud_em_em_pad, NULL);
    goto LABEL_13;
  }
  return 1;
}

/* TwcEmAudioMgr_DisplayStatus @ 0x478d48   [0x00478d48 .. 0x00478da0]
 *   orig ../I2jGstLib/TwcEmAudioMgr.c:431   DWARF .debug_info+0x1b30e0
 *   Print the control mode (cmd_src), the active source (cur_src) and the
 *     switch counter.
 */
void __cdecl TwcEmAudioMgr_DisplayStatus(TwcEmAudioMgr *self)
{
  TwcEmAudioMgrSrc cur_src;
  const char *v2;
  TwcEmAudioMgrSrc cmd_src;
  const char *v4;

  cur_src = self->cur_src;
  if ( (unsigned int)cur_src > TwcEmAudioMgrSrc_Auto )
  {
    v2 = "??";
    cmd_src = self->cmd_src;
    if ( (unsigned int)cmd_src <= TwcEmAudioMgrSrc_Auto )
      goto LABEL_3;
LABEL_6:
    v4 = "??";
    goto LABEL_4;
  }
  v2 = TwcEmAudioMgr_GetSrcString(cur_src);
  cmd_src = self->cmd_src;
  if ( (unsigned int)cmd_src > TwcEmAudioMgrSrc_Auto )
    goto LABEL_6;
LABEL_3:
  v4 = TwcEmAudioMgr_GetSrcString(cmd_src);
LABEL_4:
  g_printerr(
    "EM Status:\nControl Mode:    %s\nActive Source:   %s\nN Switches:      %d\n",
    v4,
    v2,
    self->num_switches);
}
