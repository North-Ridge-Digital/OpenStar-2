/* ===========================================================================
 * TwcA52MdCapture.c -- A/52 (AC-3) bitstream-metadata capture pad probe.
 *
 * Purpose in the pipeline
 * -----------------------
 * Attaches a GST_PAD_PROBE_TYPE_BUFFER probe to the src pad ("src") of the
 * audio parser element (a52parse) of a broadcast/emergency-audio leg.  Every
 * AC-3 access unit seen by the parser is parsed for its BSI (bsid, acmod,
 * langcode, ...) via TwcA52b_ParseBsi and queued, keyed by PTS, into a
 * TwcA52MetaQueueSrc so downstream mux/encoder managers can pick audio
 * metadata in stream order (see TwcA52MetaQueue.c, TwcEncoderOutMgr.c).
 *
 * Key data structures
 * -------------------
 * TwcA52MdCapture (include/TwcA52MdCapture.h): audioParser, mdQueueSrc,
 * metaData (last BSI), next_pts (PTS cursor: buffers without a PTS reuse the
 * cursor; the cursor advances by the buffer duration), trace_level, num_meta.
 *
 * GStreamer hooks
 * ---------------
 * gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER (16), TwcA52MdCapture_probe,
 * self, NULL) on the audio parser's static "src" pad (TwcA52MdCapture_Start).
 * No elements, properties or signals are defined in this CU.
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcA52MdCapture.c  (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcA52MdCapture.c (Hex-Rays 9.4 export)
 * Functions are __cdecl per DWARF (keyword dropped).  Raw-offset field
 * accesses were mapped to the DWARF struct member names at the same offsets
 * (see include/TwcA52MdCapture.h); points where the decompiler lost aliasing
 * are marked INFER.
 * =========================================================================== */

#include <string.h>             /* memset */
#include <glib.h>
#include <gst/gst.h>
#include "TwcA52MdCapture.h"

/* ---------------------------------------------------------------------------
 * TwcA52MdCapture_probe  @ 0x43b74c .. 0x43b842
 * (src ../I2jGstLib/TwcA52MdCapture.c:59)
 * GstPadProbeType BUFFER callback: resolve the unit's PTS (falling back to the
 * running next_pts cursor when the buffer carries none), advance the cursor by
 * the buffer duration, parse the A/52 BSI and enqueue it.  Always returns
 * GST_PAD_PROBE_OK (pure observer).
 * --------------------------------------------------------------------------- */
GstPadProbeReturn TwcA52MdCapture_probe(GstPad *pad, GstPadProbeInfo *info,
                                        gpointer user_data)
{
  TwcA52MdCapture *self = (TwcA52MdCapture *)user_data;
  GstBuffer *buf;
  GstMapInfo map;               /* raw decomp: 8-byte BYREF slot + alias "p" */
  guint8 *p;
  gint64 pts;                   /* DWARF locals v4/v5 = PTS lo/hi */
  gint64 dur;
  int ok;

  if ( (info->type & 0x10) == 0 )        /* 0x10 = GST_PAD_PROBE_TYPE_BUFFER */
    return GST_PAD_PROBE_OK;
  buf = (GstBuffer *)info->data;
  if ( buf == NULL )
    return GST_PAD_PROBE_OK;

  /* DWARF field layout of the 2015-era 32-bit GstBuffer (see
   * include_raw/hd/types_external.h: struct _GstBuffer size 80:
   * mini_object, pool, pts(+40), dts(+48), duration(+56), offset, offset_end):
   * dword[10]/dword[11] are the buffer PTS, qword at +56 the duration. */
  pts = GST_BUFFER_PTS(buf);
  if ( pts < 0 )                         /* GST_CLOCK_TIME_NONE (-1) */
    pts = self->next_pts;                /* no PTS: continue the cursor */
  dur = GST_BUFFER_DURATION(buf);
  self->next_pts = pts + dur;            /* INFER: advance cursor by duration */

  gst_buffer_map(buf, &map, GST_MAP_READ);
  p = map.data;                          /* INFER: Hex-Rays lost the aliasing
                                            of map.data through the map call */
  ok = TwcA52b_ParseBsi(p, &self->metaData, 0);
  gst_buffer_unmap(buf, &map);
  if ( ok != 0 )                         /* not a parseable A/52 frame */
    return GST_PAD_PROBE_OK;

  TwcA52MetaQueueSrc_AddMd(self->mdQueueSrc, pts, &self->metaData);
  ++self->num_meta;
  return GST_PAD_PROBE_OK;
}

/* ---------------------------------------------------------------------------
 * TwcA52MdCapture_Init  @ 0x43b844 .. 0x43b85d
 * (src ../I2jGstLib/TwcA52MdCapture.c:18)
 * Zero the capture object and remember the metadata-queue source.
 * --------------------------------------------------------------------------- */
void TwcA52MdCapture_Init(TwcA52MdCapture *self, TwcA52MetaQueueSrc *mdQueueSrc)
{
  memset(self, 0, sizeof(TwcA52MdCapture));
  self->mdQueueSrc = mdQueueSrc;
}

/* ---------------------------------------------------------------------------
 * TwcA52MdCapture_Destroy  @ 0x43b860 .. 0x43b861
 * (src ../I2jGstLib/TwcA52MdCapture.c:27)
 * Empty in the binary (nothing owned; probe teardown happens in _Stop).
 * --------------------------------------------------------------------------- */
void TwcA52MdCapture_Destroy(TwcA52MdCapture *self)
{
  ;
}

/* ---------------------------------------------------------------------------
 * TwcA52MdCapture_Start  @ 0x43b864 .. 0x43b8b7
 * (src ../I2jGstLib/TwcA52MdCapture.c:34)
 * Remember the parser element and install the buffer probe on its "src" pad.
 * --------------------------------------------------------------------------- */
void TwcA52MdCapture_Start(TwcA52MdCapture *self, GstElement *audioParser)
{
  GstPad *src_pad;

  self->audioParser = audioParser;
  /* raw: gst_element_get_static_pad(audioParser, &unk_49CF9C)
   * INFER: the string at 0x49CF9C is the pad name "src" (GStreamer
   * convention for a parser's source pad; string not in the DWARF export). */
  src_pad = gst_element_get_static_pad(audioParser, "src");
  gst_pad_add_probe(src_pad, 16 /* GST_PAD_PROBE_TYPE_BUFFER */,
                    TwcA52MdCapture_probe, self, NULL);
  gst_object_unref(src_pad);
}

/* ---------------------------------------------------------------------------
 * TwcA52MdCapture_Stop  @ 0x43b8b8 .. 0x43b8b9
 * (src ../I2jGstLib/TwcA52MdCapture.c:52)
 * Empty in the binary (the probe is not explicitly removed; it dies with the
 * pad/element).
 * --------------------------------------------------------------------------- */
void TwcA52MdCapture_Stop(TwcA52MdCapture *self)
{
  ;
}
