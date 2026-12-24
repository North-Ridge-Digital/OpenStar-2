# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcNullOutMgr.c  (GROUP 3)

FILE = "TwcNullOutMgr.c"
CU = "../I2jGstLib/TwcNullOutMgr.c"

SRC_HEADER = r"""/* ===========================================================================
 * TwcNullOutMgr.c -- 'null' TwcOutMgr backend (discard outputs)
 *
 * Purpose in the pipeline
 * -----------------------
 * TwcOutMgr subclass (GType "TwcNullOutMgr", derived from TwcOutMgr via
 * twc_out_mgr_get_type) that sinks every requested output path into
 * queue -> fakesink chains instead of a real encoder/SDI/Cirrus output.
 * Used for runs where an output is configured but intentionally not played
 * (e.g. audio-only checks): it still exposes TwcOutMgr pads so the upstream
 * frame/audio muxers stay identical, but the data goes nowhere.  Each
 * instance numbers its elements ("nullout_*_<instance>").
 *
 * Key data structures
 * -------------------
 * - TwcNullOutMgr (../I2jGstLib/TwcNullOutMgr.h:30, size 64): TwcOutMgr base
 *   + do_audio/do_audio_em/do_dpi switches + per-path queue/sink element
 *   pairs (vid_frame_queue/vid_sink, aud_frame_queue[2]/aud_sink[2],
 *   dpi_queue/dpi_sink) + instance ordinal.
 * - TwcOutMgrClass vfuncs installed by the (GCC-inlined) class_init:
 *   get_pad (+72), open (+76), set_ccq (+80).
 *
 * GStreamer hooks: no element of its own; it builds stock "queue" and
 * "fakesink" elements inside the caller's GstBin.  No pads/properties/signals
 * are registered here (pads come from TwcOutMgr's contract: TWC_OUT_MGR_PAD_ID
 * _VID/_AUD/_AUD_EM/_DPI -> each chain head's "sink" pad).
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcNullOutMgr.c   Funcs: 8 @ 0x00447548 .. 0x00447d8c
 * Each function keeps address + original source line + DWARF DIE locator.
 * IDA renamed the file-static helpers with dedup suffixes (get_pad_4, open_4,
 * set_ccq_3); they are restored to their DWARF names (_get_pad, _open,
 * _set_ccq) below.
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcNullOutMgr.h"',
    "#include <glib.h>",
    "#include <glib-object.h>",
    "#include <gst/gst.h>",
    '#include "TwcOutMgr.h"',
    '#include "TwcCcQueue.h"',
]

SRC_PRELUDE = r"""/* File-scope statics (IDA data symbols; _NNNN suffixes are IDA dedup tags).
 * Table values live in .data and were not part of the function export. */
static int inst_16150;                    /* instance ordinal counter */
static const gchar *name_queue_16118[2];  /* [aud, aud_em] queue basenames */
static const gchar *name_sink_16119[2];   /* [aud, aud_em] fakesink basenames */
static GType g_define_type_id__volatile_16097;  /* G_DEFINE_TYPE_ONCE storage */
static gpointer twc_null_out_mgr_parent_class;  /* cached parent class */

/* NOTE: twc_null_out_mgr_class_init (../I2jGstLib/TwcNullOutMgr.c:223) has no
 * standalone body in the binary: GCC inlined it into
 * twc_null_out_mgr_class_intern_init below (the three vfunc stores). */"""

H_INTRO = r"""/* ===========================================================================
 * TwcNullOutMgr.h -- reconstructed interface of ../I2jGstLib/TwcNullOutMgr.c
 *
 * The discard backend of the TwcOutMgr family (see TwcOutMgr.h): builds
 * queue->fakesink chains per output path so mux/encode paths run unchanged
 * while the data is dropped.  Types reconstructed from .debug_info
 * (original header ../I2jGstLib/TwcNullOutMgr.h not recovered; +off = offset).
 * ===========================================================================*/"""

H_INCLUDES = [
    "#include <glib.h>",
    "#include <glib-object.h>",
    "#include <gst/gst.h>",
    '#include "TwcOutMgr.h"',
]

# IDA dedup names -> DWARF original names (word-boundary renames on bodies).
RENAME = {
    "get_pad_4": "_get_pad",
    "open_4": "_open",
    "set_ccq_3": "_set_ccq",
    "open_audio": "_open_audio",
}

SUMMARIES = {
    "twc_null_out_mgr_init":
        "Instance init: hand out the next instance ordinal from the file-static "
        "counter (used in the generated element names).",
    "twc_null_out_mgr_class_intern_init":
        "GType intern-init (G_DEFINE_TYPE boilerplate): cache the parent class, "
        "then -- with twc_null_out_mgr_class_init inlined -- install the three "
        "TwcOutMgrClass vfuncs get_pad/open/set_ccq.",
    "_open_audio":
        "Build one audio discard chain (ix 0 = audio, 1 = EM audio): name_queue/"
        "name_sink-derived 'queue' + 'fakesink' instance names, 2-buffer queue, "
        "synced fakesink, added to bin and linked.",
    "_set_ccq":
        "TwcOutMgrClass.set_ccq override: type-check only -- the null backend "
        "deliberately drops the CC queue (nothing is stored; matches the asm).",
    "_get_pad":
        "TwcOutMgrClass.get_pad override: hand out the 'sink' pad of the queue "
        "at the head of the requested chain (VID/AUD/AUD_EM/DPI), honouring the "
        "do_audio/do_audio_em/do_dpi switches; NULL when the path is off.",
    "_open":
        "TwcOutMgrClass.open override: build the video queue->fakesink chain, "
        "optionally the audio/EM-audio chains (_open_audio) and the DPI chain, "
        "all named 'nullout_*_<instance>' and linked inside the caller's bin.",
    "twc_null_out_mgr_get_type":
        "G_DEFINE_TYPE_ONCE boilerplate: register 'TwcNullOutMgr' as a static "
        "GType deriving from twc_out_mgr_get_type() (class size 100, instance "
        "size 64).",
    "twc_null_out_mgr_new":
        "g_object_new() wrapper returning a fresh TwcNullOutMgr (declared to "
        "return TwcBarAvBin* in DWARF -- the header's historic signature).",
}

EDITS = [
    # -- instance counter cleanup --
    ("""{
  int v1; // eax

  v1 = inst_16150;
  self->instance = inst_16150;
  inst_16150 = v1 + 1;
}""",
     """{
  /* per-instance ordinal; feeds the 'nullout_*_%d' element names */
  self->instance = inst_16150++;
}"""),

    # -- class intern init: identify the inlined class_init vfunc stores --
    ("""  twc_null_out_mgr_parent_class = (gpointer)g_type_class_peek_parent(klass);
  g_type_check_class_cast(klass, 80);
  *((_DWORD *)klass + 18) = get_pad_4;
  *((_DWORD *)klass + 19) = open_4;
  *((_DWORD *)klass + 20) = set_ccq_3;""",
     """  twc_null_out_mgr_parent_class = (gpointer)g_type_class_peek_parent(klass);
  g_type_check_class_cast(klass, 80);   /* G_TYPE_CHECK_CLASS_CAST(klass, TW_TYPE_OUT_MGR): GType id 80 is baked in */
  /* twc_null_out_mgr_class_init (../I2jGstLib/TwcNullOutMgr.c:223) is inlined
   * here; these are its TwcOutMgrClass vfunc installs (offsets +72/+76/+80): */
  *((_DWORD *)klass + 18) = _get_pad;
  *((_DWORD *)klass + 19) = _open;
  *((_DWORD *)klass + 20) = _set_ccq;"""),

    # -- _open_audio: typed element stores + vararg truncation note --
    ("""  v7 = ix + 8;
  self->aud_frame_queue[ix] = v10;
  v8 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", name_sink_16119[ix], self->instance);
  v11 = gst_element_factory_make("fakesink", v8);
  g_free(v8);
  *((_DWORD *)&self->base.bin + v7) = v11;
  g_object_set(*((_DWORD *)&self->base.base.ref_count + v7), "max-size-buffers", 2, "max-size-bytes");
  g_object_set(*((_DWORD *)&self->base.bin + v7), "sync", 1, 0);
  gst_bin_add_many(bin, *((_DWORD *)&self->base.base.ref_count + v7), *((_DWORD *)&self->base.bin + v7));
  if ( gst_element_link_many(*((_DWORD *)&self->base.base.ref_count + v7), *((_DWORD *)&self->base.bin + v7), 0) != 0 )
    return 1;""",
     """  self->aud_frame_queue[ix] = v10;               /* chain head; raw v7 = ix+8 addressed it via base offsets */
  v8 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", name_sink_16119[ix], self->instance);
  v11 = gst_element_factory_make("fakesink", v8);
  g_free(v8);
  self->aud_sink[ix] = (GstElement *)v11;
  /* Hex-Rays artifact (marked): the first g_object_set vararg list looks
   * truncated (a property name last, no value, no trailing NULL).  Verbatim
   * from the export; the intended call is at most
   * g_object_set(q, "max-size-buffers", 2, "max-size-bytes", <val>, NULL). */
  g_object_set(self->aud_frame_queue[ix], "max-size-buffers", 2, "max-size-bytes");
  g_object_set(self->aud_sink[ix], "sync", 1, 0);
  gst_bin_add_many(bin, self->aud_frame_queue[ix], self->aud_sink[ix]);
  if ( gst_element_link_many(self->aud_frame_queue[ix], self->aud_sink[ix], 0) != 0 )
    return 1;"""),

    # -- _set_ccq: no-op override note --
    ("""  g_type_check_instance_cast(self_, (TwcCcQueue *)g_define_type_id__volatile_16097);
}""",
     """  /* INFERRED (marked): G_TYPE_CHECK_INSTANCE_CAST(self_,
   * twc_null_out_mgr_get_type(), TwcNullOutMgr).  _set_ccq is a no-op
   * override: the null backend deliberately drops the CC queue. */
  g_type_check_instance_cast(self_, (TwcCcQueue *)g_define_type_id__volatile_16097);
}"""),

    # -- _get_pad: type the v2 temp before the field accesses below --
    ("""  int v2; // eax
  int v4; // edi
  GType type; // eax
  int v6; // eax
""",
     """  TwcNullOutMgr *v2;   /* was 'int v2; // eax': the dropped cast result */
  int v4;
  GType type;
  int v6;
"""),

    # -- _get_pad: recover dropped cast assignment + typed fields --
    ("""  g_type_check_instance_cast(self_, (TwcCcQueue *)g_define_type_id__volatile_16097);
  switch ( padId )
  {
    case TWC_OUT_MGR_PAD_ID_AUD:
      if ( *(_DWORD *)(v2 + 16) == 0 )
        return nullptr;
      return gst_element_get_static_pad(*(TwcOutMgr **)(v2 + 36), (TwcOutMgrPadId)"sink");
    case TWC_OUT_MGR_PAD_ID_VID:
      return gst_element_get_static_pad(*(TwcOutMgr **)(v2 + 28), (TwcOutMgrPadId)"sink");
    case TWC_OUT_MGR_PAD_ID_DPI:
      if ( *(_DWORD *)(v2 + 24) == 0 )
        return nullptr;
      return gst_element_get_static_pad(*(TwcOutMgr **)(v2 + 52), (TwcOutMgrPadId)"sink");
    default:
      if ( padId == TWC_OUT_MGR_PAD_ID_AUD_EM && *(_DWORD *)(v2 + 16) != 0 && *(_DWORD *)(v2 + 20) != 0 )
        return gst_element_get_static_pad(*(TwcOutMgr **)(v2 + 40), (TwcOutMgrPadId)"sink");
      return nullptr;
  }""",
     """  /* INFERRED (marked): G_TYPE_CHECK_INSTANCE_CAST(self_,
   * twc_null_out_mgr_get_type(), TwcNullOutMgr).  Hex-Rays dropped the
   * cast-result assignment that defines v2 below (v2 == self_); recovered
   * from use, field names per the DWARF layout of TwcNullOutMgr. */
  v2 = (TwcNullOutMgr *)g_type_check_instance_cast(self_, (TwcCcQueue *)g_define_type_id__volatile_16097);
  switch ( padId )
  {
    case TWC_OUT_MGR_PAD_ID_AUD:
      if ( v2->do_audio == 0 )
        return nullptr;
      return gst_element_get_static_pad((GstElement *)v2->aud_frame_queue[0], "sink");
    case TWC_OUT_MGR_PAD_ID_VID:
      return gst_element_get_static_pad((GstElement *)v2->vid_frame_queue, "sink");
    case TWC_OUT_MGR_PAD_ID_DPI:
      if ( v2->do_dpi == 0 )
        return nullptr;
      return gst_element_get_static_pad((GstElement *)v2->dpi_queue, "sink");
    default:
      if ( padId == TWC_OUT_MGR_PAD_ID_AUD_EM && v2->do_audio != 0 && v2->do_audio_em != 0 )
        return gst_element_get_static_pad((GstElement *)v2->aud_frame_queue[1], "sink");
      return nullptr;
  }"""),

    # -- _open: recover dropped cast assignment + typed element stores --
    ("""  g_type_check_instance_cast(self_, (TwcCcQueue *)g_define_type_id__volatile_16097);
  v3 = v2;
  v2->base.bin = bin;
  v4 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_vid_frame_queue", v2->instance);
  v5 = gst_element_factory_make("queue", v4);
  g_free(v4);
  v3->vid_frame_queue = (GstElement *)v5;
  v6 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_vid_sink", v3->instance);
  v7 = gst_element_factory_make("fakesink", v6);
  g_free(v6);
  v3->vid_sink = (GstElement *)v7;
  g_object_set(v3->vid_frame_queue, "max-size-buffers", 2, "max-size-bytes");
  g_object_set(v3->vid_sink, "sync", 1, 0);
  gst_bin_add_many(bin, v3->vid_frame_queue, v3->vid_sink);
  if ( gst_element_link_many(v3->vid_frame_queue, v3->vid_sink, 0) != 0
    && (v3->do_audio == 0
     || open_audio(v3, 0, bin) != 0 && (v3->do_audio == 0 || v3->do_audio_em == 0 || open_audio(v3, 1, bin) != 0)) )
  {
    if ( v3->do_dpi == 0 )
      return 1;
    v9 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_dpi_queue", v3->instance);
    v10 = gst_element_factory_make("queue", v9);
    g_free(v9);
    v3->dpi_queue = (GstElement *)v10;
    v11 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_dpi_sink", v3->instance);
    v12 = gst_element_factory_make("fakesink", v11);
    g_free(v11);
    v3->dpi_sink = (GstElement *)v12;
    g_object_set(v3->dpi_queue, "max-size-buffers", 2, "max-size-bytes");
    g_object_set(v3->dpi_sink, "sync", 0, "async");
    gst_bin_add_many(bin, v3->dpi_queue, v3->dpi_sink);
    if ( gst_element_link_many(v3->dpi_queue, v3->dpi_sink, 0) != 0 )
      return 1;
  }""",
     """  /* INFERRED (marked): G_TYPE_CHECK_INSTANCE_CAST(self_,
   * twc_null_out_mgr_get_type(), TwcNullOutMgr); Hex-Rays dropped the
   * cast-result assignment that defines v2 below (v2 == self_). */
  v2 = (TwcNullOutMgr *)g_type_check_instance_cast(self_, (TwcCcQueue *)g_define_type_id__volatile_16097);
  v3 = v2;
  v2->base.bin = bin;
  v4 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_vid_frame_queue", v2->instance);
  v5 = gst_element_factory_make("queue", v4);
  g_free(v4);
  v3->vid_frame_queue = (GstElement *)v5;
  v6 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_vid_sink", v3->instance);
  v7 = gst_element_factory_make("fakesink", v6);
  g_free(v6);
  v3->vid_sink = (GstElement *)v7;
  /* Hex-Rays artifact (marked): vararg list looks truncated (property name
   * last, no value, no trailing NULL); see the same note in _open_audio. */
  g_object_set(v3->vid_frame_queue, "max-size-buffers", 2, "max-size-bytes");
  g_object_set(v3->vid_sink, "sync", 1, 0);
  gst_bin_add_many(bin, v3->vid_frame_queue, v3->vid_sink);
  if ( gst_element_link_many(v3->vid_frame_queue, v3->vid_sink, 0) != 0
    && (v3->do_audio == 0
     || open_audio(v3, 0, bin) != 0 && (v3->do_audio == 0 || v3->do_audio_em == 0 || open_audio(v3, 1, bin) != 0)) )
  {
    if ( v3->do_dpi == 0 )
      return 1;
    v9 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_dpi_queue", v3->instance);
    v10 = gst_element_factory_make("queue", v9);
    g_free(v9);
    v3->dpi_queue = (GstElement *)v10;
    v11 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_dpi_sink", v3->instance);
    v12 = gst_element_factory_make("fakesink", v11);
    g_free(v11);
    v3->dpi_sink = (GstElement *)v12;
    g_object_set(v3->dpi_queue, "max-size-buffers", 2, "max-size-bytes");
    /* Hex-Rays artifact (marked): vararg list truncated as above. */
    g_object_set(v3->dpi_sink, "sync", 0, "async");
    gst_bin_add_many(bin, v3->dpi_queue, v3->dpi_sink);
    if ( gst_element_link_many(v3->dpi_queue, v3->dpi_sink, 0) != 0 )
      return 1;
  }"""),
]
