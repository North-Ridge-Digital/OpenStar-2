# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcEmAudioMgr.c  (GROUP 3)

FILE = "TwcEmAudioMgr.c"
CU = "../I2jGstLib/TwcEmAudioMgr.c"

SRC_HEADER = r"""/* ===========================================================================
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
 *                                      sync-mode [value lost in export],
 *                                      active-pad [pad object])
 *   audioconvert       "aud_em_downmix"
 *   capsfilter         "aud_em_caps", "aud_em_caps_em"   (prop: caps)
 *   twcaudiolevel      "aud_em_level"  (prop: gain, double)
 *   audiotestsrc       "aud_em_testsrc" (props: do-timestamp=1,
 *                                        samplesperbuffer [value lost])
 *   twcqueue           "aud_em_test_queue", "aud_em_norm_queue"
 *                      (props: max-size-buffers=0, max-size-bytes [list
 *                       truncated in export -- see note in TwcEmAudioMgr_Init])
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcEmAudioMgr.c   Funcs: 4 @ 0x0047843c .. 0x00478da0
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcEmAudioMgr.h"',
    "#include <glib.h>",
    "#include <gst/gst.h>",
    '#include "TwcInputSelector.h"',
]

SRC_PRELUDE = r"""/* Name table for the TwcEmAudioMgrSrc enum ("Normal"/"EM"/"Tone"/"Auto";
 * values in .data, not part of the function export -- INFERRED from the
 * "Switched from %s to %s" prints and the enum order). */
extern const char *const CSWTCH_4[4];"""

H_INTRO = r"""/* ===========================================================================
 * TwcEmAudioMgr.h -- reconstructed interface of ../I2jGstLib/TwcEmAudioMgr.c
 *
 * Emergency-audio failover manager: builds the twc-input-selector based
 * audio source mux and auto-switches Normal/EM/Tone by scanning EM buffers
 * for silence.  Types reconstructed from .debug_info (original header
 * ../I2jGstLib/TwcEmAudioMgr.h not recovered; +off = DWARF member offset).
 * ===========================================================================*/"""

H_INCLUDES = [
    "#include <glib.h>",
    "#include <gst/gst.h>",
]

SUMMARIES = {
    "TwcEmAudioMgr_Probe":
        "Buffer probe on the EM pad (Auto mode only): scan each buffer for any "
        "non-zero sample -- audio present flips the selector to EM at once, "
        "all-zero buffers count toward emAudSilence and then fall back to "
        "Normal; switches are logged via the CSWTCH_4 name table.",
    "TwcEmAudioMgr_Init":
        "Build the EM-audio sub-pipeline (downmix/caps/level/selector, test "
        "tone branch, EM branch with the silence probe), link everything into "
        "self->bin and start in Auto/DownMix mode.",
    "TwcEmAudioMgr_SetSrc":
        "Command a source (Auto resolves to DownMix until the probe acts); on "
        "change, point the selector's active-pad at the right branch pad, "
        "count and log the switch.",
    "TwcEmAudioMgr_DisplayStatus":
        "Print the control mode (cmd_src), the active source (cur_src) and the "
        "switch counter.",
}

EDITS = [
    # ---- Probe: full typed rewrite (offset soup -> TwcEmAudioMgr fields) ----
    (r"""{
  gpointer data; // edi
  unsigned int v5; // edx
  int v6; // eax
  int v7; // eax
  int v8; // eax
  unsigned int v9; // ebp
  const char *v10; // eax
  unsigned int v11; // ebp
  const char *v12; // eax
  int v13; // eax
  _BYTE v14[8]; // [esp+10h] [ebp-5Ch] BYREF
  _DWORD *v15; // [esp+18h] [ebp-54h]
  unsigned int v16; // [esp+1Ch] [ebp-50h]

  if ( (info->type & 0x10) == 0 )
    return GST_PAD_PROBE_OK;
  data = info->data;
  if ( data == nullptr || *((_DWORD *)user_data + 23) != 3 )
    return GST_PAD_PROBE_OK;
  gst_buffer_map(data, v14, 1);
  if ( *((_DWORD *)user_data + 3) != 0 )
  {
    v5 = v16 >> 2;
    if ( v16 >> 2 != 0 )
    {
      if ( *v15 == 0 )
      {
        v6 = 0;
        while ( v5 != ++v6 )
        {
          if ( v15[v6] != 0 )
            goto LABEL_18;
        }
        goto LABEL_11;
      }
LABEL_18:
      v11 = *((_DWORD *)user_data + 24);
      if ( v11 != 1 )
      {
        *((_DWORD *)user_data + 24) = 1;
        ++*((_DWORD *)user_data + 26);
        g_object_set(*((_DWORD *)user_data + 15), "active-pad", *((_DWORD *)user_data + 22), 0);
        if ( v11 > 3 )
          v12 = "??";
        else
          v12 = CSWTCH_4[v11];
        g_printerr((I2JPipeline *)"TwcEmAudioMgr: Switched from %s to %s\n", v12, "EM");
      }
      *((_DWORD *)user_data + 25) = 0;
      goto LABEL_23;
    }
  }
  else
  {
    v5 = v16 >> 1;
    if ( v16 >> 1 != 0 )
    {
      if ( *(_WORD *)v15 == 0 )
      {
        v13 = 0;
        while ( v5 != ++v13 )
        {
          if ( *((_WORD *)v15 + v13) != 0 )
            goto LABEL_18;
        }
        goto LABEL_11;
      }
      goto LABEL_18;
    }
  }
  if ( v5 != 0 )
    goto LABEL_18;
LABEL_11:
  v7 = *((_DWORD *)user_data + 25);
  if ( v7 == 0x7FFFFFFF || (v8 = v7 + 1, *((_DWORD *)user_data + 25) = v8, v8 >= *((_DWORD *)user_data + 10)) )
  {
    v9 = *((_DWORD *)user_data + 24);
    if ( v9 != 0 )
    {
      *((_DWORD *)user_data + 24) = 0;
      ++*((_DWORD *)user_data + 26);
      g_object_set(*((_DWORD *)user_data + 15), "active-pad", *((_DWORD *)user_data + 20), 0);
      if ( v9 > 3 )
        v10 = "??";
      else
        v10 = CSWTCH_4[v9];
      g_printerr((I2JPipeline *)"TwcEmAudioMgr: Switched from %s to %s\n", v10, "Normal");
    }
  }
LABEL_23:
  gst_buffer_unmap(data, v14);
  return GST_PAD_PROBE_OK;
}""",
     r"""{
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
  if ( buf == nullptr || self->cmd_src != TwcEmAudioMgrSrc_Auto )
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
        g_object_set(self->aud_em_mux, "active-pad", self->aud_em_em_pad, 0);
        if ( prev > TwcEmAudioMgrSrc_Auto )
          prevName = "??";
        else
          prevName = CSWTCH_4[prev];
        g_printerr((I2JPipeline *)"TwcEmAudioMgr: Switched from %s to %s\n", prevName, "EM");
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
      g_object_set(self->aud_em_mux, "active-pad", self->aud_em_primary_pad, 0);
      if ( prev > TwcEmAudioMgrSrc_Auto )
        prevName = "??";
      else
        prevName = CSWTCH_4[prev];
      g_printerr((I2JPipeline *)"TwcEmAudioMgr: Switched from %s to %s\n", prevName, "Normal");
    }
  }
LABEL_23:
  gst_buffer_unmap(buf, &map);
  return GST_PAD_PROBE_OK;
}"""),

    # ---- Init: link plumbing cleanup (link(src,sink)/unref(obj) + notes) ----
    (r"""  v1 = (GstElement *)gst_element_factory_make("twc-input-selector", "aud_em_mux");
  self->aud_em_mux = v1;
  g_object_set(v1, "sync-streams", 1, "sync-mode");
  gst_bin_add_many(self->bin, self->aud_em_mux, 0);
  self->aud_em_out = gst_element_get_static_pad((TwcOutMgr *)self->aud_em_mux, (TwcOutMgrPadId)"src");
  norm_src = (TwcA52MdCapture *)self->norm_src;
  v3 = (GstElement *)gst_element_factory_make("audioconvert", "aud_em_downmix");
  self->aud_em_downmix = v3;
  gst_bin_add(self->bin, v3);
  static_pad = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_downmix, (TwcOutMgrPadId)"sink");
  v32 = (const char *)static_pad;
  if ( gst_pad_link(norm_src) != 0 )
    goto LABEL_17;
  gst_object_unref(norm_src, static_pad);
  gst_object_unref((TwcA52MdCapture *)static_pad, v33);
  v5 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_downmix, (TwcOutMgrPadId)"src");
  v6 = "S32LE";
  if ( self->aud_32bit == 0 )
    v6 = "S16LE";
  v7 = g_strdup_printf("audio/x-raw,channels=1,rate=48000,format=%s", v6);
  v8 = gst_caps_from_string(v7);
  g_free(v7);
  v9 = (GstElement *)gst_element_factory_make("capsfilter", "aud_em_caps");
  self->aud_em_caps = v9;
  g_object_set(v9, "caps", v8, 0);
  gst_bin_add_many(self->bin, self->aud_em_caps, 0);
  v10 = (GstElement *)gst_element_factory_make("capsfilter", "aud_em_caps_em");
  self->aud_em_caps_em = v10;
  g_object_set(v10, "caps", v8, 0);
  gst_bin_add_many(self->bin, self->aud_em_caps_em, 0);
  gst_mini_object_unref(v8);
  v11 = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_caps, (TwcOutMgrPadId)"sink");
  v32 = (const char *)v11;
  if ( gst_pad_link(v5) != 0 )
    goto LABEL_17;
  gst_object_unref(v5, v11);
  gst_object_unref((TwcA52MdCapture *)v11, v34);
  v12 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_caps, (TwcOutMgrPadId)"src");
  v13 = self->num_chans == 6 ? *(unsigned __int64 *)&self->emAudGainHd : *(unsigned __int64 *)&self->emAudGain;
  v14 = (GstElement *)gst_element_factory_make("twcaudiolevel", "aud_em_level");
  self->aud_em_level = v14;
  g_object_set(v14, "gain", v13, HIDWORD(v13));
  gst_bin_add(self->bin, self->aud_em_level);
  v15 = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_level, (TwcOutMgrPadId)"sink");
  v32 = (const char *)v15;
  if ( gst_pad_link(v12) != 0 )
    goto LABEL_17;
  gst_object_unref(v12, v15);
  gst_object_unref((TwcA52MdCapture *)v15, v35);
  v16 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_level, (TwcOutMgrPadId)"src");
  request_pad = (TwcA52MdCapture *)gst_element_get_request_pad(self->aud_em_mux, "sink_%u", v43);
  v32 = (const char *)request_pad;
  if ( gst_pad_link(v16) != 0 )
    goto LABEL_17;
  gst_object_unref(request_pad, (GstElement *)request_pad);
  gst_object_unref(v16, v36);
  self->aud_em_primary_pad = (GstPad *)request_pad;
  v18 = (GstElement *)gst_element_factory_make("audiotestsrc", "aud_em_testsrc");
  self->aud_em_testsrc = v18;
  g_object_set(v18, "do-timestamp", 1, "samplesperbuffer");
  gst_bin_add(self->bin, self->aud_em_testsrc);
  v19 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_testsrc, (TwcOutMgrPadId)"src");
  v20 = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_caps_em, (TwcOutMgrPadId)"sink");
  v32 = (const char *)v20;
  if ( gst_pad_link(v19) != 0 )
    goto LABEL_17;
  gst_object_unref(v19, v20);
  gst_object_unref((TwcA52MdCapture *)v20, v37);
  v21 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_caps_em, (TwcOutMgrPadId)"src");
  v22 = (GstElement *)gst_element_factory_make("twcqueue", "aud_em_test_queue");
  self->aud_em_test_queue = v22;
  g_object_set(v22, "max-size-buffers", 0, "max-size-bytes");
  gst_bin_add(self->bin, self->aud_em_test_queue);
  v23 = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_test_queue, (TwcOutMgrPadId)"sink");
  v32 = (const char *)v23;
  if ( gst_pad_link(v21) != 0 )
    goto LABEL_17;
  gst_object_unref(v21, v23);
  gst_object_unref((TwcA52MdCapture *)v23, v38);
  v24 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_test_queue, (TwcOutMgrPadId)"src");
  v25 = (GstElement *)gst_element_get_request_pad(self->aud_em_mux, "sink_%u", v44);
  v32 = (const char *)v25;
  if ( gst_pad_link(v24) != 0 )
    goto LABEL_17;
  gst_object_unref(v24, v25);
  gst_object_unref((TwcA52MdCapture *)v25, v39);
  self->aud_em_test_pad = (GstPad *)v25;
  em_src = (TwcA52MdCapture *)self->em_src;
  v27 = (GstElement *)gst_element_factory_make("twcqueue", "aud_em_norm_queue");
  self->aud_em_norm_queue = v27;
  g_object_set(v27, "max-size-buffers", 0, "max-size-bytes");
  gst_bin_add(self->bin, self->aud_em_norm_queue);
  v28 = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_norm_queue, (TwcOutMgrPadId)"sink");
  v32 = (const char *)v28;
  if ( gst_pad_link(em_src) != 0
    || (gst_object_unref(em_src, v28),
        gst_object_unref((TwcA52MdCapture *)v28, v40),
        v29 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_norm_queue, (TwcOutMgrPadId)"src"),
        v30 = (TwcA52MdCapture *)gst_element_get_request_pad(self->aud_em_mux, "sink_%u", v45),
        v32 = (const char *)v30,
        gst_pad_link(v29) != 0) )
  {
LABEL_17:
    g_printerr((I2JPipeline *)"TwcEmAudioMgr: %s\n", v32);
    return 0;
  }
  else
  {
    gst_pad_add_probe(v30, 16, TwcEmAudioMgr_Probe, self, 0);
    gst_object_unref(v29, v41);
    gst_object_unref(v30, v42);
    self->aud_em_em_pad = (GstPad *)v30;
    self->cmd_src = TwcEmAudioMgrSrc_Auto;
    self->cur_src = TwcEmAudioMgrSrc_DownMix;
    self->silence_count = 0x7FFFFFFF;
    return 1;
  }""",
     r"""  /* NOTE (marked, applies throughout): Hex-Rays smeared call arguments in
   * this function -- it kept each link's sink pad in the 'v32' temp and
   * printed gst_pad_link with one argument, and gave gst_object_unref a
   * phantom second argument.  The calls below show the real signatures:
   * gst_pad_link(src, sink), gst_object_unref(obj).  Several g_object_set
   * vararg lists are truncated in the export (a property name last, no
   * value, no NULL) and are kept verbatim. */
  v1 = (GstElement *)gst_element_factory_make("twc-input-selector", "aud_em_mux");
  self->aud_em_mux = v1;
  g_object_set(v1, "sync-streams", 1, "sync-mode");
  gst_bin_add_many(self->bin, self->aud_em_mux, 0);
  self->aud_em_out = gst_element_get_static_pad((TwcOutMgr *)self->aud_em_mux, (TwcOutMgrPadId)"src");
  norm_src = (TwcA52MdCapture *)self->norm_src;
  v3 = (GstElement *)gst_element_factory_make("audioconvert", "aud_em_downmix");
  self->aud_em_downmix = v3;
  gst_bin_add(self->bin, v3);
  static_pad = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_downmix, (TwcOutMgrPadId)"sink");
  if ( gst_pad_link((GstPad *)norm_src, (GstPad *)static_pad) != 0 )
    goto LABEL_17;
  gst_object_unref(norm_src);
  gst_object_unref(static_pad);
  v5 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_downmix, (TwcOutMgrPadId)"src");
  v6 = "S32LE";
  if ( self->aud_32bit == 0 )
    v6 = "S16LE";
  v7 = g_strdup_printf("audio/x-raw,channels=1,rate=48000,format=%s", v6);
  v8 = gst_caps_from_string(v7);
  g_free(v7);
  v9 = (GstElement *)gst_element_factory_make("capsfilter", "aud_em_caps");
  self->aud_em_caps = v9;
  g_object_set(v9, "caps", v8, 0);
  gst_bin_add_many(self->bin, self->aud_em_caps, 0);
  v10 = (GstElement *)gst_element_factory_make("capsfilter", "aud_em_caps_em");
  self->aud_em_caps_em = v10;
  g_object_set(v10, "caps", v8, 0);
  gst_bin_add_many(self->bin, self->aud_em_caps_em, 0);
  gst_mini_object_unref(v8);
  v11 = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_caps, (TwcOutMgrPadId)"sink");
  if ( gst_pad_link((GstPad *)v5, (GstPad *)v11) != 0 )
    goto LABEL_17;
  gst_object_unref(v5);
  gst_object_unref(v11);
  v12 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_caps, (TwcOutMgrPadId)"src");
  /* 32-bit vararg ABI: v13 is the 64-bit double 'gain' (emAudGainHd for 5.1,
   * else emAudGain); HIDWORD(v13) is its high half pushed separately. */
  v13 = self->num_chans == 6 ? *(unsigned __int64 *)&self->emAudGainHd : *(unsigned __int64 *)&self->emAudGain;
  v14 = (GstElement *)gst_element_factory_make("twcaudiolevel", "aud_em_level");
  self->aud_em_level = v14;
  g_object_set(v14, "gain", v13, HIDWORD(v13));
  gst_bin_add(self->bin, self->aud_em_level);
  v15 = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_level, (TwcOutMgrPadId)"sink");
  if ( gst_pad_link((GstPad *)v12, (GstPad *)v15) != 0 )
    goto LABEL_17;
  gst_object_unref(v12);
  gst_object_unref(v15);
  v16 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_level, (TwcOutMgrPadId)"src");
  request_pad = (TwcA52MdCapture *)gst_element_get_request_pad(self->aud_em_mux, "sink_%u", v43);
  if ( gst_pad_link((GstPad *)v16, (GstPad *)request_pad) != 0 )
    goto LABEL_17;
  gst_object_unref(request_pad);
  gst_object_unref(v16);
  self->aud_em_primary_pad = (GstPad *)request_pad;
  v18 = (GstElement *)gst_element_factory_make("audiotestsrc", "aud_em_testsrc");
  self->aud_em_testsrc = v18;
  g_object_set(v18, "do-timestamp", 1, "samplesperbuffer");
  gst_bin_add(self->bin, self->aud_em_testsrc);
  v19 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_testsrc, (TwcOutMgrPadId)"src");
  v20 = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_caps_em, (TwcOutMgrPadId)"sink");
  if ( gst_pad_link((GstPad *)v19, (GstPad *)v20) != 0 )
    goto LABEL_17;
  gst_object_unref(v19);
  gst_object_unref(v20);
  v21 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_caps_em, (TwcOutMgrPadId)"src");
  v22 = (GstElement *)gst_element_factory_make("twcqueue", "aud_em_test_queue");
  self->aud_em_test_queue = v22;
  g_object_set(v22, "max-size-buffers", 0, "max-size-bytes");
  gst_bin_add(self->bin, self->aud_em_test_queue);
  v23 = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_test_queue, (TwcOutMgrPadId)"sink");
  if ( gst_pad_link((GstPad *)v21, (GstPad *)v23) != 0 )
    goto LABEL_17;
  gst_object_unref(v21);
  gst_object_unref(v23);
  v24 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_test_queue, (TwcOutMgrPadId)"src");
  v25 = (GstElement *)gst_element_get_request_pad(self->aud_em_mux, "sink_%u", v44);
  if ( gst_pad_link((GstPad *)v24, (GstPad *)v25) != 0 )
    goto LABEL_17;
  gst_object_unref(v24);
  gst_object_unref(v25);
  self->aud_em_test_pad = (GstPad *)v25;
  em_src = (TwcA52MdCapture *)self->em_src;
  v27 = (GstElement *)gst_element_factory_make("twcqueue", "aud_em_norm_queue");
  self->aud_em_norm_queue = v27;
  g_object_set(v27, "max-size-buffers", 0, "max-size-bytes");
  gst_bin_add(self->bin, self->aud_em_norm_queue);
  v28 = (GstElement *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_norm_queue, (TwcOutMgrPadId)"sink");
  if ( gst_pad_link((GstPad *)em_src, (GstPad *)v28) != 0
    || (gst_object_unref(em_src),
        gst_object_unref(v28),
        v29 = (TwcA52MdCapture *)gst_element_get_static_pad((TwcOutMgr *)self->aud_em_norm_queue, (TwcOutMgrPadId)"src"),
        v30 = (TwcA52MdCapture *)gst_element_get_request_pad(self->aud_em_mux, "sink_%u", v45),
        gst_pad_link((GstPad *)v29, (GstPad *)v30) != 0) )
  {
LABEL_17:
    /* v32 held the failing gst_pad_link's sink pad (see NOTE); Hex-Rays lost
     * its definition on these edges -- the message prints that pad. */
    g_printerr((I2JPipeline *)"TwcEmAudioMgr: %s\n", v32);
    return 0;
  }
  else
  {
    gst_pad_add_probe((GstPad *)v30, 16, TwcEmAudioMgr_Probe, self, 0);
    gst_object_unref(v29);
    gst_object_unref(v30);
    self->aud_em_em_pad = (GstPad *)v30;
    self->cmd_src = TwcEmAudioMgrSrc_Auto;
    self->cur_src = TwcEmAudioMgrSrc_DownMix;
    self->silence_count = 0x7FFFFFFF;   /* force the first silent buffer to trip */
    return 1;
  }"""),

    # ---- SetSrc: comment the Auto resolution ----
    (r"""  v2 = TwcEmAudioMgrSrc_DownMix;
  if ( src != TwcEmAudioMgrSrc_Auto )
    v2 = src;""",
     r"""  /* Auto commands resolve to DownMix here; the probe performs the real
   * auto-switching while cmd_src == Auto. */
  v2 = TwcEmAudioMgrSrc_DownMix;
  if ( src != TwcEmAudioMgrSrc_Auto )
    v2 = src;"""),
]
