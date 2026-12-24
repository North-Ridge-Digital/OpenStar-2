/* ===========================================================================
 * mpegtsmux_ttxt.c -- DVB teletext PES preparation for the TWC MPEG-TS mux.
 *
 * Purpose in the pipeline
 * -----------------------
 * One-fragment ("ess") helper of the TWC mpegtsmux element (TwcMpegTsMux):
 * turns a raw teletext data-unit buffer from a teletext ES pad into a PES
 * payload that satisfies ETSI EN 300 472 ("ITU-R System B Teletext in DVB"):
 *
 *   - PES header is fixed at 45 bytes (done by the mux's PES writer), so the
 *     PES payload starts at byte offset 45 of a 184-byte TS payload;
 *   - the PES packet must completely fill an integral number of 184-byte TS
 *     payloads (payload-only stuffing, no adaptation-field stuffing);
 *   - payload = data_identifier (0x10..0x1F, prepended if the input does not
 *     already start with one) + data units + a stuffing data_unit whose
 *     data_unit_id is 0xFF and whose length byte records the stuffing size.
 *
 *   This matches the upstream GStreamer mpegtsmux_ttxt.c (today
 *   gstbasetsmuxttxt.c, gst-plugins-bad), whose file comment states the same
 *   EN 300 472 rule ("PES header must be fixed at 45 bytes ... PES packet must
 *   completely fill an integral number of TS packets using (184 bytes) payload
 *   data only"); the 139 constant below is 184 - 45.
 *
 * KEY BEHAVIOUR NOTE (preserved as decompiled, not "fixed")
 * --------------------------------------------------------
 * The 2015 binary prepends the 0x10 data_identifier UNCONDITIONALLY and copies
 * payload_size-1 source bytes; when the input buffer already began with
 * 0x10..0x1F this overwrites the identifier slot and silently drops the last
 * source byte.  (Today's upstream gstbasetsmuxttxt.c instead branches on an
 * "add_id" flag and skips the prepend in that case.)  Reconstruction follows
 * the binary (marked INFER where the decompiler lost information).
 *
 * Key data structures
 * -------------------
 * MpegTsPadData, TwcMpegTsMux (../I2jGstLib/mpegtsmux/mpegtsmux.h -- mux pad
 * and element objects; only passed through / used as the debug object here).
 *
 * GStreamer hooks
 * ---------------
 * Called from mpegtsmux.c's PES assembly path for teletext streams (the mux's
 * "prepare" hook per ES type).  Debug output goes through the mux-wide
 * category mpegtsmux_debug (GST_CAT_DEFAULT).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/mpegtsmux/mpegtsmux_ttxt.c  (1 function, Hex-Rays export)
 * Raw    : decomp_raw/hd/mpegtsmux_ttxt.c (Hex-Rays 9.4 export)
 * No mpegtsmux_ttxt.h exists in DWARF (the prototype is declared in
 * ../I2jGstLib/mpegtsmux/mpegtsmux.c among the ES prepare hooks), so no
 * include/mpegtsmux_ttxt.h was generated; types come from mpegtsmux.h.
 * =========================================================================== */

#include <string.h>        /* memcpy */
#include <glib.h>
#include <gst/gst.h>

/* --- cross-module declarations (owner: ../I2jGstLib/mpegtsmux/mpegtsmux.h) */
typedef struct _MpegTsPadData MpegTsPadData;   /* mux per-pad state */
typedef struct _TwcMpegTsMux TwcMpegTsMux;     /* TWC mpegtsmux element */
/* Shared GStreamer debug category, defined in mpegtsmux.c */
extern GstDebugCategory *mpegtsmux_debug;
#define GST_CAT_DEFAULT mpegtsmux_debug

GstBuffer *mpegtsmux_prepare_teletext(GstBuffer *buf, MpegTsPadData *pad_data,
                                      TwcMpegTsMux *mux);

/* ---------------------------------------------------------------------------
 * mpegtsmux_prepare_teletext  @ 0x4289bc .. 0x428b3c
 * (src ../I2jGstLib/mpegtsmux/mpegtsmux_ttxt.c:101)
 * Wrap one teletext buffer into an EN 300 472-conformant PES payload: optional
 * data_identifier prepend, then pad with a stuffing data_unit so that
 * 45 (PES header) + payload is a multiple of 184.  Returns a newly allocated
 * buffer carrying the input's metadata/timestamps (INFER: the
 * gst_buffer_copy_into() argument list was lost by the decompiler -- matches
 * upstream "GST_BUFFER_COPY_METADATA | GST_BUFFER_COPY_TIMESTAMPS, 0, 0").
 * --------------------------------------------------------------------------- */
GstBuffer *mpegtsmux_prepare_teletext(GstBuffer *buf, MpegTsPadData *pad_data,
                                      TwcMpegTsMux *mux)
{
  GstMapInfo map, omap;
  const guint8 *data;        /* raw v3: mapped source payload */
  guint8 *odata;             /* raw v7/v15: mapped destination payload */
  int size;                  /* raw v4: payload len incl. data_identifier */
  int stuff;                 /* raw v5: stuffing length (bytes after payload) */
  guint8 stuff_byte;         /* raw v10: stuffing data_unit length byte */
  GstBuffer *out_buf;

  gst_buffer_map(buf, &map, GST_MAP_READ);
  data = map.data;
  /* If the buffer does not already start with a DVB data_identifier
   * (0x10..0x1F) the identifier byte must be added: grows the payload by 1.
   * raw: size = map.size - (((unsigned)(data[0] - 16) < 0x10) - 1); */
  size = map.size - (((unsigned)(guint8)(data[0] - 16) < 0x10u) - 1);

  if ( size > 139 )          /* 139 == 184 - 45 (TS payload minus PES header) */
  {
    stuff = 184 - (size - 139) % 184;
    if ( stuff != 1 )
      goto stuff_ready;
  }
  else
  {
    stuff = 139 - size;
    if ( size != 138 )       /* size == 138 <=> stuff == 1 */
      goto stuff_ready;
  }
  /* stuff == 1 would leave a 1-byte stuffing data_unit that cannot hold its
   * own 2-byte header; roll over into the next TS payload instead. */
  stuff_byte = (guint8)(-71); /* (guint8)(1 + 184) == 0xB9 == 185 */
  stuff = 185;
  goto stuff_done;

stuff_ready:
  stuff_byte = (guint8)stuff;
stuff_done:
  /* Original source line 130 of the CU.  The decompiled expansion is
   *   if ( __gst_debug_min >= 4u && ... )
   *     gst_debug_log (mpegtsmux_debug, 5 /* GST_LEVEL_DEBUG *\/, file, fn,
   *                    130, mux, "Preparing teletext buffer for output");
   * i.e. the GST_DEBUG_OBJECT macro; reconstructed in macro form. */
  GST_DEBUG_OBJECT(mux, "Preparing teletext buffer for output");

  out_buf = gst_buffer_new_allocate(NULL, size + stuff, NULL);
  /* INFER (argument list lost in decompilation): carry over metadata and
   * timestamps only -- as the upstream teletext prepare does. */
  gst_buffer_copy_into(out_buf, buf, GST_BUFFER_COPY_METADATA, 0, 0);

  gst_buffer_map(out_buf, &omap, GST_MAP_WRITE);
  odata = omap.data;
  *odata = 16;                      /* 0x10 DVB data_identifier (see NOTE) */
  memcpy(odata + 1, data, size - 1);
  odata += size;
  *odata++ = 0xFF;                  /* stuffing data_unit id */
  *odata = stuff_byte;              /* stuffing data_unit length byte */

  gst_buffer_unmap(buf, &map);
  gst_buffer_unmap(out_buf, &omap);
  return out_buf;
}
