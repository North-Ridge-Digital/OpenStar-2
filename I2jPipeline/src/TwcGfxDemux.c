/* TwcGfxDemux.c
 * ============================================================================
 * "twcgfxdemux" GStreamer element -- Viz/Gfx frame-stream splitter.
 *
 * Purpose in the pipeline: consumes the TwcVizGst shared-memory frame
 * stream delivered as one GstBuffer per TwcVizGstFrameHeader (RGBA video at
 * vidOffset, interleaved PCM + per-sample metadata at audOffset) and splits
 * it into "video" (RGBA), "audio" (S16LE/S32LE interleaved, any
 * TwcVizGstAudFmt layout, 2 or 6 channels) and "audio-em" (emergency audio
 * channel).  See include/TwcGfxDemux.h for the full element contract
 * (metadata, pad templates, 6 properties) and the field inventory.
 *
 * Structure of this file:
 *   twc_gfx_demux_init / class_intern_init / gfxdemux_init / get_type /
 *   install   -- GObject + plugin plumbing
 *   twc_gfx_demux_sink_event   -- CAPS negotiation (derives vidWidth/
 *                                 vidHeight/vidOffset/audOffset from the
 *                                 incoming "twcgfx"-style caps and pushes
 *                                 fixed RGBA + audio caps downstream)
 *   twc_gfx_demux_chain        -- the workhorse: video copy + debug holes/
 *                                 crosshair, audio endian/layout conversion
 *                                 (byte-shuffle kernels), optional WAV
 *                                 capture, TwcAuxioMixMeta attach, and copy
 *                                 timing statistics
 *   twc_gfx_demux_{get,set}_property
 *
 * RECONSTRUCTION NOTES:
 * - the __ROL2__/__ROL4__ chains are the original 32-bit byte-shuffle idiom
 *   (16-bit word swaps), wrapped in the SWAP16_LOW/ROL32 macros.
 * - the copy loops are the original compiler-vectorized fills/copies
 *   (SSE _mm_and/_mm_or byte-mask passes with scalar prologue/epilogue);
 *   the mask constants are recovered from .rdata (0x4938E0 = 0x00FFFFFF,
 *   0x4938F0 = 0xFF000000).
 * - g_object_set / gst_caps_new_simple vararg lists are carried as the raw
 *   decompiler rendered them (truncations marked).
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/TwcGfxDemux.c,
 * 9 functions at 0x0041344c..0x00416093.  Original header: TwcGfxDemux.h.
 * The source contains several named helper bodies inlined into
 * twc_gfx_demux_chain by the compiler (log sites name them:
 * twc_gfx_demux_push_video c:857, twc_gfx_demux_format_audio c:909,
 * twc_gfx_demux_push_audio c:1232/1273/1310).
 * ============================================================================
 */

#include <string.h>
#include <stdio.h>
#include <glib.h>
#include <gst/gst.h>
#include "TwcGfxDemux.h"
#include "TwcAudioMixMeta.h"   /* gst_buffer_add_twc_audio_mix_meta */
#include "TwcVizGst.h"         /* TwcVizGstFrameHeader, TwcVizGstAudFmt */

static gpointer parent_class_4 = NULL;   /* IDA name of the parent cache */
static GstDebugCategory *twc_gfx_demux_debug = NULL;
static volatile gsize g_define_type_id__volatile = 0;
static GstClock *sysClock_0 = NULL;      /* cached gst_system_clock_obtain */

/* audio-capture state (file-scope; contents of buf_46587 are a scratch WAV
 * buffer, 38448 bytes = 0x2C header + one frame of 6ch records) */
static int i_46583 = 0;               /* 30-frame PCM trace cadence */
static void *buf_46587 = NULL;

/* file-scope pad templates (DWARF data symbols; caps strings in .rdata NOT
 * recovered).  The sink template caps carry the twcgfx frame-stream format
 * (vidWidth/vidHeight/vidOffset/audOffset fields -- see sink_event). */
/* sink_factory (TwcGfxDemux.c:70, .data 0x48d2e0) */
static GstStaticPadTemplate sink_factory_1 = GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("twcgfxframe/libtsii"));
/* vid_src_factory (TwcGfxDemux.c:77, .data 0x48d320) */
static GstStaticPadTemplate vid_src_factory = GST_STATIC_PAD_TEMPLATE("video", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-raw,format=RGBA,framerate=30000/1001,interlace-mode={interleaved,mixed}"));
/* aud_src_factory (TwcGfxDemux.c:93, .data 0x48d360) */
static GstStaticPadTemplate aud_src_factory = GST_STATIC_PAD_TEMPLATE("audio", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("audio/x-raw,format={ S16LE, S32LE }"));

/* vfuncs installed by class_init / init (defined below) */
static void twc_gfx_demux_set_property(GObject *object, guint prop_id,
                                       const GValue *value,
                                       GParamSpec *pspec);
static void twc_gfx_demux_get_property(GObject *object, guint prop_id,
                                       GValue *value, GParamSpec *pspec);
static GstFlowReturn twc_gfx_demux_chain(GstPad *pad, GstObject *parent,
                                         GstBuffer *buf);
static gboolean twc_gfx_demux_sink_event(GstPad *pad, GstObject *parent,
                                         GstEvent *event);

/* byte-shuffle helpers (original __ROL2__/__ROL4__ idiom; see SimViz.c) */
#define ROL16(x, n) ((unsigned short)((((unsigned short)(x)) << (n)) \
                    | (((unsigned short)(x)) >> (16 - (n)))))
#define ROL32(x, n) ((unsigned int)((((unsigned int)(x)) << (n)) \
                    | (((unsigned int)(x)) >> (32 - (n)))))
#define SWAP16_LOW(x) ((unsigned int)((x) & 0xFFFF0000u) | ROL16((x), 8))
/* full 32-bit byte swap as built from the ROL chain: swap16low, rol32 16,
 * swap16low */
static inline unsigned int bswap32_idiom(unsigned int x)
{
  x = SWAP16_LOW(x);
  x = ROL32(x, 16);
  return SWAP16_LOW(x);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_gfx_demux_init               (GObject instance init)
 * ADDRESS  : 0x0041344c .. 0x004135d5   (IDA ea 0x41344c)
 * SOURCE   : TwcGfxDemux.c:173
 * SUMMARY  : Create the four pads (sink from `sink_factory_1`; "video" from
 *            `vid_src_factory`; "audio" and "audio-em" from
 *            `aud_src_factory`), hook chain/event on the sink pad, and set
 *            the defaults par 1:1, aud_chans 2, crosshair off (-1/-1).
 * ------------------------------------------------------------------------- */
static void twc_gfx_demux_init(TwcGfxDemux *self)
{
  self->par_n = 1;
  self->par_d = 1;
  self->aud_chans = 2;
  self->ch_c = -1;
  self->ch_r = -1;

  self->sinkpad = gst_pad_new_from_static_template(&sink_factory_1, "sink");
  GST_DEBUG_REGISTER_FUNCPTR(twc_gfx_demux_chain);
  gst_pad_set_chain_function_full(self->sinkpad, twc_gfx_demux_chain,
                                  NULL, NULL);
  gst_pad_set_event_function_full(self->sinkpad, twc_gfx_demux_sink_event,
                                  NULL, NULL);
  gst_element_add_pad((GstElement *)self, self->sinkpad);

  self->vid_srcpad = gst_pad_new_from_static_template(&vid_src_factory,
                                                      "video");
  gst_element_add_pad((GstElement *)self, self->vid_srcpad);
  self->aud_srcpad = gst_pad_new_from_static_template(&aud_src_factory,
                                                      "audio");
  gst_element_add_pad((GstElement *)self, self->aud_srcpad);
  self->aud_em_srcpad = gst_pad_new_from_static_template(&aud_src_factory,
                                                         "audio-em");
  gst_element_add_pad((GstElement *)self, self->aud_em_srcpad);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_gfx_demux_class_intern_init  (GObject class init)
 * ADDRESS  : 0x004135d8 .. 0x00413848   (IDA ea 0x4135d8)
 * SOURCE   : TwcGfxDemux.c:102
 * SUMMARY  : Install the 6 properties (see the header inventory; note
 *            property 1 "in-frames" is READABLE-only, flag 1) and the
 *            element metadata + three pad templates.
 * ------------------------------------------------------------------------- */
static void twc_gfx_demux_class_intern_init(gpointer klass)
{
  GObjectClass *gobject_class = (GObjectClass *)klass;
  GParamSpec *pspec;

  parent_class_4 = g_type_class_peek_parent(klass);
  gobject_class->set_property = twc_gfx_demux_set_property;
  gobject_class->get_property = twc_gfx_demux_get_property;

  pspec = g_param_spec_int("in-frames", "in-frames", "N of input frames",
                           0, 0x7FFFFFFF, 0, 1);
  g_object_class_install_property(gobject_class, 1, pspec);
  pspec = gst_param_spec_fraction("pixel-aspect-ratio", "pixel-aspect-ratio",
                                  "Pixel aspect ratio",
                                  1, 100, 100, 1, 1, 1, 227);
  g_object_class_install_property(gobject_class, 2, pspec);
  pspec = g_param_spec_int("mix-opt", "mixing option",
                           "0-as is, else TwcVizGstAudFmt + 1",
                           0, 0x7FFFFFFF, 0, 227);
  g_object_class_install_property(gobject_class, 3, pspec);
  pspec = g_param_spec_string("aud-samp-fmt", "audio sample format",
                              "audio sample format", "S16LE", 227);
  g_object_class_install_property(gobject_class, 4, pspec);
  pspec = g_param_spec_int("aud-num-chans", "audio channels",
                           "number of audio channels", 2, 6, 2, 227);
  g_object_class_install_property(gobject_class, 5, pspec);
  pspec = g_param_spec_string("debug-str", "debug-str", "debug command",
                              "", 2);
  g_object_class_install_property(gobject_class, 6, pspec);

  gst_element_class_set_static_metadata((GstElementClass *)klass,
      "TwcGfxDemux", "Demux/twcgfx", "Demuxes video/audio from Viz/Gfx",
      "Michael Rubinstein <mrubinstein@weather.com>");
  gst_element_class_add_pad_template((GstElementClass *)klass,
      gst_static_pad_template_get(&sink_factory_1));
  gst_element_class_add_pad_template((GstElementClass *)klass,
      gst_static_pad_template_get(&vid_src_factory));
  gst_element_class_add_pad_template((GstElementClass *)klass,
      gst_static_pad_template_get(&aud_src_factory));
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gfxdemux_init                    (GstPlugin plugin init)
 * ADDRESS  : 0x00413848 .. 0x00413920   (IDA ea 0x413848)
 * SOURCE   : TwcGfxDemux.c:1350
 * SUMMARY  : Create the "twcgfxdemux" debug category and register the
 *            element under GstElement (class 248 / instance 352).  NOTE the
 *            category description string in the binary is the copy-paste
 *            leftover "Converts Video with 24 fps content into 30 fps" and
 *            is preserved verbatim.
 * ------------------------------------------------------------------------- */
static gboolean gfxdemux_init(GstPlugin *plugin)
{
  if ( twc_gfx_demux_debug == NULL )
    twc_gfx_demux_debug = (GstDebugCategory *)
        _gst_debug_category_new("twcgfxdemux", 0,
                                "Converts Video with 24 fps content into 30 fps");
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType v = g_type_register_static_simple(
        gst_element_get_type(), g_intern_static_string("TwcGfxDemux"),
        248, twc_gfx_demux_class_intern_init,
        352, (GInstanceInitFunc)twc_gfx_demux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v);
  }
  return gst_element_register(plugin, "twcgfxdemux", 0,
                              (GType)g_define_type_id__volatile);
}

/* helper: current time from the lazily-obtained system clock */
static inline gint64 gfx_now(void)
{
  if ( sysClock_0 == NULL )
    sysClock_0 = (GstClock *)gst_system_clock_obtain();
  return (gint64)gst_clock_get_time(sysClock_0);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_gfx_demux_chain              (sink pad chain function)
 * ADDRESS  : 0x00413920 .. 0x00415392   (IDA ea 0x413920)
 * SOURCE   : TwcGfxDemux.c:670
 * SUMMARY  : Split one TwcVizGst frame into video + audio + emergency-audio
 *            buffers.  Video: copy (or zero for fillFrame) the RGBA plane
 *            into a pooled buffer and optionally punch the VITC/Viz
 *            transparency holes (opts & TwcGfxDemuxOpt_VitcHole / VizHole)
 *            and draw the debug crosshair; push on "video" with the frame
 *            PTS/duration.  Audio: 1602/1601-sample cadence at 48 kHz,
 *            byte-swap + layout conversion per TwcVizGstAudFmt (mix_opt can
 *            override the frame's audFmt), optional "Audio.wav" capture and
 *            30-frame PCM trace, TwcAuxioMixMeta mix levels, push on
 *            "audio".  Emergency audio: channel-3 extraction, push on
 *            "audio-em".  Every 30 frames logs "CPU: %4d, audio: %4d,
 *            video: %4d us/frame".
 * NOTES    : carried over from the decompiler with renamed labels/fields;
 *            the byte-shuffle conversion kernels keep the original loops.
 * ------------------------------------------------------------------------- */
static GstFlowReturn twc_gfx_demux_chain(GstPad *pad, GstObject *parent,
                                         GstBuffer *buf)
{
  TwcGfxDemux *self = (TwcGfxDemux *)
      g_type_check_instance_cast(parent, twc_gfx_demux_get_type());
  gint64 t_start = gfx_now();
  GstMapInfo in_map;
  TwcVizGstFrameHeader *frameHdr;
  GstBuffer *vid_buf;
  gint64 vid_copy_start;
  gint64 aud_pts_next, aud_dur;
  int elem_count;
  gint aud_chans = self->aud_chans;
  int samp_bytes = 2 * (self->aud_samp_fmt == 1) + 2;   /* 4 = S32, 2 = S16 */
  int em_bytes = 3460;                                  /* 6664 for S32 */
  GstMapInfo out_map;
  guint8 *out;
  TwcAuxioMixMeta *mix_meta;

  if ( self->aud_samp_fmt == 1 )
    em_bytes = 6664;

  gst_buffer_map(buf, &in_map, GST_MAP_READ);
  frameHdr = (TwcVizGstFrameHeader *)in_map.data;

  /* ================= video path ======================================== */
  {
    int vidBytes = self->vidBytes;
    GstBufferPool *pool = self->vid_bufferPool;
    if ( pool == NULL )
    {
      /* lazily create the video pool (54 buffers, 15-aligned allocator) */
      GstStructure *config;
      GstCaps *caps;
      GstAllocationParams params;
      self->vid_bufferPool = gst_buffer_pool_new();
      gst_object_set_name((GstObject *)self->vid_bufferPool,
                          "TwcGfxDemuxVidPool");
      config = gst_buffer_pool_get_config(self->vid_bufferPool);
      caps = gst_pad_get_current_caps(self->vid_srcpad);
      gst_buffer_pool_config_set_params(config, (gpointer)caps, vidBytes,
                                        54, 54);
      gst_mini_object_unref((GstMiniObject *)caps);
      gst_allocation_params_init(&params);
      params.flags = 15;
      gst_buffer_pool_config_set_allocator(config, NULL, &params);
      gst_buffer_pool_set_config(self->vid_bufferPool, config);
      gst_buffer_pool_set_active(self->vid_bufferPool, TRUE);
      pool = self->vid_bufferPool;
    }
    gst_buffer_pool_acquire_buffer(pool, &vid_buf, NULL);
    vid_copy_start = gfx_now();
    gst_buffer_map(vid_buf, &out_map, GST_MAP_WRITE);
    out = out_map.data;

    if ( frameHdr->fillFrame != 0 )
    {
      memset(out, 0, self->vidBytes);
    }
    else
    {
      int row;
      memcpy(out, (char *)frameHdr + self->vidOffset, self->vidBytes);

      /* --- opt & VizHole: clear the top byte in the VITC column band ---- */
      if ( (self->opts & TwcGfxDemuxOpt_VitcHole) != 0 )
      {
        int vidWidth = self->vidWidth;
        int row_bytes = 4 * vidWidth;
        int band = 28 * vidWidth / 100;          /* right-edge column band */
        int rows = 8 * self->vidHeight / 100;    /* top rows               */
        guint8 *row_ptr = &out[4 * (vidWidth - band)];
        for ( row = 0; row < rows; ++row,
              row_ptr += row_bytes )
        {
          /* vectorized AND with 0x00FFFFFF (mask at 0x4938E0) + tails */
          int i = 0;
          if ( band > 0 )
          {
            unsigned int align = -((unsigned int)((unsigned char)row_ptr & 0xF)
                                   >> 2) & 3;
            if ( align > (unsigned int)band )
              align = band;
            if ( (unsigned int)band <= 4 )
              align = band;
            for ( i = 0; i < (int)align; ++i )
              *(guint32 *)&row_ptr[4 * i] &= 0xFFFFFFu;
            {
              int vec_dwords = (band - (int)align) & ~3;
              __m128i mask = _mm_set1_epi32((int)0x00FFFFFF);
              __m128i *v = (__m128i *)&row_ptr[4 * align];
              int k;
              for ( k = 0; k < vec_dwords / 4; ++k )
                v[k] = _mm_and_si128(_mm_load_si128(&v[k]), mask);
              i += vec_dwords;
              for ( ; i < band; ++i )
                *(guint32 *)&row_ptr[4 * i] &= 0xFFFFFFu;
            }
          }
        }
      }
      /* --- opt & VizHole: alpha-stamp the bottom 80 rows ---------------- */
      if ( (self->opts & TwcGfxDemuxOpt_VizHole) != 0 )
      {
        int vidWidth = self->vidWidth;
        int row_bytes = 4 * vidWidth;
        guint8 *row_ptr = &out[4 * vidWidth * (self->vidHeight - 80)];
        for ( row = 0; row < 80; ++row, row_ptr += row_bytes )
        {
          /* (x & 0x00FFFFFF) | 0xFF000000 over 180 pixels (masks 0x4938E0/
           * 0x4938F0) with scalar tails */
          int i = 0;
          for ( i = 0; i < 180; ++i )
            *(guint32 *)&row_ptr[4 * i] |= 0xFF000000u;
        }
      }
      /* --- debug crosshair (debug-str "ch x y color") ------------------- */
      if ( self->ch_c >= 0 && self->ch_r >= 0 )
      {
        int vidWidth = self->vidWidth;
        int vidHeight = self->vidHeight;
        int row_bytes = 4 * vidWidth;
        guint32 ch_color = self->ch_color;
        guint8 *hrow = &out[4 * vidWidth * self->ch_r];
        int i;
        /* remember the pixel we overwrite, then draw the horizontal bar
         * (8-on/8-off pattern of ch_color) */
        self->ch_vcolor = *(guint32 *)&hrow[4 * self->ch_c];
        for ( i = 0; i < vidWidth; ++i )
          *(guint32 *)&hrow[4 * i] = ((i & 8) != 0) ? ch_color : 0;
        {
          guint8 *vcol = &out[4 * self->ch_c];
          for ( i = 0; i < vidHeight; ++i )
          {
            *(guint32 *)vcol = ((i & 8) == 0) ? 0 : ch_color;
            vcol += row_bytes;
          }
        }
      }
    }
    gst_buffer_unmap(vid_buf, &out_map);

    vid_buf->pts = frameHdr->timeStamp.pts;
    vid_buf->duration = frameHdr->timeDur;
    /* vid_pts gap sanity (log site twc_gfx_demux_push_video c:857) */
    {
      gint64 gap_ms = ((gint64)frameHdr->timeStamp.pts - self->vid_pts)
                    / 1000000;
      if ( (unsigned int)(gap_ms - 30) > 5 && self->vid_pts != 0
        && GST_LEVEL_WARNING <= _gst_debug_min )
        gst_debug_log(twc_gfx_demux_debug, 2, "TwcGfxDemux.c",
                      "twc_gfx_demux_push_video", 857, 0,
                      "vid_pts diff=%d ms.", (int)gap_ms);
    }
    self->vid_pts = frameHdr->timeStamp.pts;
    self->vid_copy_ticks += gfx_now() - vid_copy_start;
    gst_pad_push(self->vid_srcpad, vid_buf);
  }

  /* ================= audio path ======================================== */
  {
    gint64 t_aud = gfx_now();
    elem_count = frameHdr->audSamples;

    /* 1602-sample nominal cadence: 1602 twice then resync (n_1602) */
    if ( elem_count <= 1602 )
    {
      if ( elem_count != 1602 )
      {
        self->n_1602 = 0;
        aud_dur = 1000000000LL * elem_count / 48000;
        goto cadence_done;
      }
    }
    else if ( GST_LEVEL_ERROR <= _gst_debug_min )
    {
      gst_debug_log(twc_gfx_demux_debug, 1, "TwcGfxDemux.c",
                    "twc_gfx_demux_push_audio", 1232, 0,
                    "**** Number of audio samples=%d ****",
                    frameHdr->audSamples);
    }
    if ( self->n_1602 + 1 > 1 )
    {
      self->n_1602 = 0;
      aud_pts_next = frameHdr->timeStamp.pts;
      self->aud_pts_next = frameHdr->timeStamp.pts + 33375000;
      aud_dur = 33375000;
      elem_count = 1602;
      goto pts_ready;
    }
    self->n_1602 = self->n_1602 + 1;
    aud_dur = 33375000;
    elem_count = 1602;
cadence_done:
    aud_pts_next = self->aud_pts_next;
    self->aud_pts_next = aud_dur + aud_pts_next;
pts_ready:
    (void)0;
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(twc_gfx_demux_debug, 5, "TwcGfxDemux.c",
                    "twc_gfx_demux_push_audio", 1273, 0,
                    "pts %u:%02u:%02u.%09u dur %u:%02u:%02u.%09u",
                    (unsigned)(aud_pts_next / 3600000000000LL),
                    (unsigned)(aud_pts_next / 60000000000LL % 60),
                    (unsigned)(aud_pts_next / 1000000000LL % 60),
                    (unsigned)(aud_pts_next % 1000000000LL),
                    (unsigned)(aud_dur / 3600000000000LL),
                    (unsigned)(aud_dur / 60000000000LL % 60),
                    (unsigned)(aud_dur / 1000000000LL % 60),
                    (unsigned)(aud_dur % 1000000000LL));

    if ( self->aud_negotiated != 0 )
    {
      GstBuffer *aud_buf;
      GstBufferPool *pool = self->aud_bufferPool;
      TwcVizGstFrameHeader *aud =
          (TwcVizGstFrameHeader *)((char *)frameHdr + self->audOffset);

      if ( pool == NULL )
      {
        GstStructure *config;
        GstCaps *caps;
        GstAllocationParams params;
        self->aud_bufferPool = gst_buffer_pool_new();
        gst_object_set_name((GstObject *)self->aud_bufferPool,
                            "TwcGfxDemuxAudPool");
        config = gst_buffer_pool_get_config(self->aud_bufferPool);
        caps = gst_pad_get_current_caps(self->aud_srcpad);
        gst_buffer_pool_config_set_params(config, (gpointer)caps,
                                          samp_bytes * 1602 * aud_chans + 256,
                                          0, 0);
        gst_mini_object_unref((GstMiniObject *)caps);
        gst_allocation_params_init(&params);
        params.flags = 15;
        params.prefix = 16;
        gst_buffer_pool_config_set_allocator(config, NULL, &params);
        gst_buffer_pool_set_config(self->aud_bufferPool, config);
        gst_buffer_pool_set_active(self->aud_bufferPool, TRUE);
        pool = self->aud_bufferPool;
      }
      gst_buffer_pool_acquire_buffer(pool, &aud_buf, NULL);
      aud_buf->pts = aud_pts_next;
      aud_buf->duration = aud_dur;
      gst_buffer_map(aud_buf, &out_map, GST_MAP_WRITE);
      out = out_map.data;

      if ( frameHdr->fillFrame != 0 )
      {
        memset(out, 0, self->aud_chans * elem_count * samp_bytes);
      }
      else
      {
        /* 30-frame PCM trace (log site twc_gfx_demux_format_audio c:909) */
        if ( ++i_46583 == 30 )
        {
          i_46583 = 0;
          if ( GST_LEVEL_INFO <= _gst_debug_min )
            gst_debug_log(twc_gfx_demux_debug, 4, "TwcGfxDemux.c",
                          "twc_gfx_demux_format_audio", 909, 0,
                          "PCM: %08X %08X %08X %08X %08X %08X",
                          bswap32_idiom((unsigned)aud->timeStamp.pts),
                          bswap32_idiom((unsigned)((guint32)(((guint64)(aud->timeStamp.pts)) >> 32))),
                          bswap32_idiom((unsigned)aud->timeStamp.vitc),
                          bswap32_idiom((unsigned)aud->timeStamp.vitcSn),
                          bswap32_idiom((unsigned)aud->timeDur),
                          bswap32_idiom((unsigned)((guint32)(((guint64)(aud->timeDur)) >> 32))));
        }
        /* optional "Audio.wav" capture (44-byte header + per-sample
         * big-endian 24-byte records) */
        if ( self->audFile != NULL )
        {
          if ( buf_46587 == NULL )
            buf_46587 = g_malloc(38448);
          if ( self->audHdrNeeded != 0 )
          {
            guint32 *hdr = (guint32 *)buf_46587;
            self->audHdrNeeded = 0;
            hdr[0] = 1179011410;               /* "RIFF"          */
            hdr[1] = 0;
            hdr[2] = 1163280727;               /* "WAVE"          */
            hdr[3] = 544501094;                /* "fmt "          */
            hdr[4] = 16;
            ((guint16 *)hdr)[10] = 1;
            ((guint16 *)hdr)[11] = 6;
            hdr[6] = 48000;
            hdr[7] = 1152000;
            ((guint16 *)hdr)[16] = 24;
            ((guint16 *)hdr)[17] = 32;
            hdr[9] = 1635017060;               /* "data"          */
            hdr[10] = 0xFFFFFFFF;
            fwrite(hdr, 1u, 0x2Cu, self->audFile);
          }
          {
            /* per-record byte-shuffled 24-byte metadata records */
            guint32 *rec = (guint32 *)buf_46587;
            int i;
            for ( i = 0; i < elem_count; ++i )
            {
              TwcVizGstFrameHeader *r =
                  (TwcVizGstFrameHeader *)((char *)aud + 24 * i);
              rec[0] = bswap32_idiom((unsigned)r->timeStamp.pts);
              rec[1] = bswap32_idiom((unsigned)((guint32)(((guint64)(r->timeStamp.pts)) >> 32)));
              rec[2] = bswap32_idiom((unsigned)r->timeStamp.vitc);
              rec[3] = bswap32_idiom((unsigned)r->timeStamp.vitcSn);
              rec[4] = bswap32_idiom((unsigned)r->timeDur);
              rec[5] = bswap32_idiom((unsigned)((guint32)(((guint64)(r->timeDur)) >> 32)));
              rec += 6;
            }
          }
          fwrite(buf_46587, 0x18u, elem_count, self->audFile);
        }

        /* ---- the conversion kernels --------------------------------- */
        {
          int mix = self->mix_opt;
          unsigned int audFmt = (mix != 0) ? (unsigned)(mix - 1)
                                           : (unsigned)frameHdr->audFmt;
          self->last_mix_opt = audFmt;

          if ( self->aud_chans == 6 && audFmt <= 2 )
          {
            /* 6-channel formats with per-sample metadata expansion */
            if ( audFmt == 0 )
            {
              if ( self->aud_samp_fmt != 0 )
              {
                /* S32: 8-byte records -> 6 x 32-bit with zeros after the
                 * byte-shuffled PTS pair */
                int i;
                guint32 *o = (guint32 *)out;
                for ( i = 0; i < elem_count; ++i, o += 6 )
                {
                  o[0] = bswap32_idiom((unsigned)aud->timeStamp.pts);
                  o[1] = bswap32_idiom((unsigned)((guint32)(((guint64)(aud->timeStamp.pts)) >> 32)));
                  o[2] = o[3] = o[4] = o[5] = 0;
                  aud = (TwcVizGstFrameHeader *)((char *)aud + 8);
                }
              }
              else
              {
                int i;
                guint16 *o = (guint16 *)out;
                for ( i = 0; i < elem_count; ++i, o += 6 )
                {
                  o[0] = ROL16(aud->timeStamp.pts, 8);
                  o[1] = ROL16(((guint32)(((guint64)(aud->timeStamp.pts)) >> 32)), 8);
                  o[2] = o[3] = o[4] = o[5] = 0;
                  aud = (TwcVizGstFrameHeader *)((char *)aud + 8);
                }
              }
            }
            else if ( self->aud_samp_fmt != 0 )
            {
              /* S32 6.2-LR / 6.2-dmx: full 24-byte record expansion */
              int i;
              guint32 *o = (guint32 *)out;
              for ( i = 0; i < elem_count; ++i, o += 6 )
              {
                o[0] = bswap32_idiom((unsigned)aud->timeStamp.pts);
                o[1] = bswap32_idiom((unsigned)((guint32)(((guint64)(aud->timeStamp.pts)) >> 32)));
                o[2] = bswap32_idiom((unsigned)aud->timeStamp.vitc);
                o[3] = 0;
                o[4] = bswap32_idiom((unsigned)aud->timeDur);
                o[5] = bswap32_idiom((unsigned)((guint32)(((guint64)(aud->timeDur)) >> 32)));
                aud = (TwcVizGstFrameHeader *)((char *)aud + 24);
              }
            }
            else
            {
              int i;
              guint16 *o = (guint16 *)out;
              for ( i = 0; i < elem_count; ++i, o += 6 )
              {
                o[0] = ROL16(aud->timeStamp.pts, 8);
                o[1] = ROL16(((guint32)(((guint64)(aud->timeStamp.pts)) >> 32)), 8);
                o[2] = ROL16(aud->timeStamp.vitc, 8);
                o[3] = 0;
                o[4] = ROL16(aud->timeDur, 8);
                o[5] = ROL16(((guint32)(((guint64)(aud->timeDur)) >> 32)), 8);
                aud = (TwcVizGstFrameHeader *)((char *)aud + 24);
              }
            }
          }
          else if ( self->aud_samp_fmt != 0 )
          {
            switch ( audFmt )
            {
              case 0:   /* 2.2: 8-byte records -> stereo S32 */
              {
                int i;
                guint32 *o = (guint32 *)out;
                for ( i = 0; i < elem_count; ++i, o += 2 )
                {
                  o[0] = bswap32_idiom((unsigned)aud->timeStamp.pts);
                  o[1] = bswap32_idiom((unsigned)((guint32)(((guint64)(aud->timeStamp.pts)) >> 32)));
                  aud = (TwcVizGstFrameHeader *)((char *)aud + 8);
                }
                break;
              }
              case 1:   /* 6.2-LR: take L/R out of the 24-byte record */
              {
                int i;
                guint32 *o = (guint32 *)out;
                for ( i = 0; i < elem_count; ++i, o += 2 )
                {
                  o[0] = bswap32_idiom(*(guint32 *)aud);
                  o[1] = bswap32_idiom(*((guint32 *)aud + 1));
                  aud = (TwcVizGstFrameHeader *)((char *)aud + 24);
                }
                break;
              }
              case 2:   /* 6.2-dmx: L' = .75L + .53C, R' = .75R + .53C */
              {
                int i;
                guint32 *o = (guint32 *)out;
                for ( i = 0; i < elem_count; ++i, o += 2 )
                {
                  int l = (int)bswap32_idiom(*(guint32 *)aud);
                  int r = (int)bswap32_idiom(*((guint32 *)aud + 1));
                  int c = (int)bswap32_idiom(*((guint32 *)aud + 2));
                  int c53 = 53 * (c / 128);
                  o[0] = (guint32)(c53 + 75 * (l / 128));
                  o[1] = (guint32)(75 * (r / 128) + c53);
                  aud = (TwcVizGstFrameHeader *)((char *)aud + 24);
                }
                break;
              }
              case 3:   /* 6.6 -> S32 6ch expansion */
                goto s32_6ch_expand;
              case 4:   /* 2.6 -> S32 zero-padded pairs */
                goto s32_zero_pairs;
              default:
                goto audio_done;
            }
          }
          else
          {
            switch ( audFmt )
            {
              case 0:   /* 2.2 -> stereo S16 */
              {
                int i;
                guint16 *o = (guint16 *)out;
                for ( i = 0; i < elem_count; ++i, o += 2 )
                {
                  o[0] = ROL16(aud->timeStamp.pts, 8);
                  o[1] = ROL16(((guint32)(((guint64)(aud->timeStamp.pts)) >> 32)), 8);
                  aud = (TwcVizGstFrameHeader *)((char *)aud + 8);
                }
                break;
              }
              case 1:   /* 6.2-LR -> stereo S16 */
              {
                int i;
                guint16 *o = (guint16 *)out;
                for ( i = 0; i < elem_count; ++i, o += 2 )
                {
                  o[0] = ROL16(*(guint32 *)aud, 8);
                  o[1] = ROL16(*((guint32 *)aud + 1), 8);
                  aud = (TwcVizGstFrameHeader *)((char *)aud + 24);
                }
                break;
              }
              case 2:   /* 6.2-dmx -> stereo S16 (scaled as above >> 16) */
              {
                int i;
                guint16 *o = (guint16 *)out;
                for ( i = 0; i < elem_count; ++i, o += 2 )
                {
                  int l = (int)bswap32_idiom(*(guint32 *)aud);
                  int r = (int)bswap32_idiom(*((guint32 *)aud + 1));
                  int c = (int)bswap32_idiom(*((guint32 *)aud + 2));
                  int c53 = 53 * (c / 128);
                  o[0] = (guint16)(((unsigned)(c53 + 75 * (l / 128))) >> 16);
                  o[1] = (guint16)(((unsigned)(75 * (r / 128) + c53)) >> 16);
                  aud = (TwcVizGstFrameHeader *)((char *)aud + 24);
                }
                break;
              }
              case 3:
                goto s16_6ch_expand;
              case 4:
                goto s16_zero_pairs;
              default:
                goto audio_done;
            }
          }
          goto audio_done;

          /* 6.6 / 2.6 expansions shared with the 6-channel path above */
s32_6ch_expand:
          {
            int i;
            guint32 *o = (guint32 *)out;
            for ( i = 0; i < elem_count; ++i, o += 6 )
            {
              o[0] = bswap32_idiom((unsigned)aud->timeStamp.pts);
              o[1] = bswap32_idiom((unsigned)((guint32)(((guint64)(aud->timeStamp.pts)) >> 32)));
              o[2] = bswap32_idiom((unsigned)aud->timeStamp.vitc);
              o[3] = 0;
              o[4] = bswap32_idiom((unsigned)aud->timeDur);
              o[5] = bswap32_idiom((unsigned)((guint32)(((guint64)(aud->timeDur)) >> 32)));
              aud = (TwcVizGstFrameHeader *)((char *)aud + 24);
            }
          }
          goto audio_done;
s32_zero_pairs:
          {
            int i;
            guint32 *o = (guint32 *)out;
            for ( i = 0; i < elem_count; ++i, o += 6 )
            {
              o[0] = bswap32_idiom((unsigned)aud->timeStamp.pts);
              o[1] = bswap32_idiom((unsigned)((guint32)(((guint64)(aud->timeStamp.pts)) >> 32)));
              o[2] = o[3] = o[4] = o[5] = 0;
              aud = (TwcVizGstFrameHeader *)((char *)aud + 8);
            }
          }
          goto audio_done;
s16_6ch_expand:
          {
            int i;
            guint16 *o = (guint16 *)out;
            for ( i = 0; i < elem_count; ++i, o += 6 )
            {
              o[0] = ROL16(aud->timeStamp.pts, 8);
              o[1] = ROL16(((guint32)(((guint64)(aud->timeStamp.pts)) >> 32)), 8);
              o[2] = ROL16(aud->timeStamp.vitc, 8);
              o[3] = 0;
              o[4] = ROL16(aud->timeDur, 8);
              o[5] = ROL16(((guint32)(((guint64)(aud->timeDur)) >> 32)), 8);
              aud = (TwcVizGstFrameHeader *)((char *)aud + 24);
            }
          }
          goto audio_done;
s16_zero_pairs:
          {
            int i;
            guint16 *o = (guint16 *)out;
            for ( i = 0; i < elem_count; ++i, o += 6 )
            {
              o[0] = ROL16(aud->timeStamp.pts, 8);
              o[1] = ROL16(((guint32)(((guint64)(aud->timeStamp.pts)) >> 32)), 8);
              o[2] = o[3] = o[4] = o[5] = 0;
              aud = (TwcVizGstFrameHeader *)((char *)aud + 8);
            }
          }
          /* fall through */
audio_done:
          (void)0;
        }
      }

      gst_buffer_unmap(aud_buf, &out_map);
      gst_buffer_resize(aud_buf, 0, samp_bytes * elem_count * aud_chans);
      mix_meta = gst_buffer_add_twc_audio_mix_meta(aud_buf);
      if ( mix_meta != NULL )
      {
        /* per-channel mix levels from the frame header (2 x 4 bytes) */
        *(guint32 *)mix_meta->data.alpha = *(guint32 *)frameHdr->audLevel;
        *(guint32 *)&mix_meta->data.alpha[4] =
            *(guint32 *)&frameHdr->audLevel[4];
      }
      if ( self->cpu_frames == 29 && GST_LEVEL_INFO <= _gst_debug_min )
        gst_debug_log(twc_gfx_demux_debug, 4, "TwcGfxDemux.c",
                      "twc_gfx_demux_push_audio", 1310, 0,
                      "Mix levels=%d %d %d %d %d %d",
                      frameHdr->audLevel[0], frameHdr->audLevel[1],
                      frameHdr->audLevel[2], frameHdr->audLevel[3],
                      frameHdr->audLevel[4], frameHdr->audLevel[5]);
      self->aud_copy_ticks += gfx_now() - t_aud;
      gst_pad_push(self->aud_srcpad, aud_buf);
    }

    /* ================= emergency audio path ============================ */
    if ( self->aud_em_negotiated != 0 )
    {
      GstBuffer *em_buf;
      GstBufferPool *pool = self->aud_em_bufferPool;
      TwcVizGstFrameHeader *aud =
          (TwcVizGstFrameHeader *)((char *)frameHdr + self->audOffset);
      if ( pool == NULL )
      {
        GstStructure *config;
        GstCaps *caps;
        GstAllocationParams params;
        self->aud_em_bufferPool = gst_buffer_pool_new();
        gst_object_set_name((GstObject *)self->aud_em_bufferPool,
                            "TwcGfxDemuxAudEmPool");
        config = gst_buffer_pool_get_config(self->aud_em_bufferPool);
        caps = gst_pad_get_current_caps(self->aud_em_srcpad);
        gst_buffer_pool_config_set_params(config, (gpointer)caps, em_bytes,
                                          0, 0);
        gst_mini_object_unref((GstMiniObject *)caps);
        gst_allocation_params_init(&params);
        params.flags = 15;
        params.prefix = 16;
        gst_buffer_pool_config_set_allocator(config, NULL, &params);
        gst_buffer_pool_set_config(self->aud_em_bufferPool, config);
        gst_buffer_pool_set_active(self->aud_em_bufferPool, TRUE);
        pool = self->aud_em_bufferPool;
      }
      gst_buffer_pool_acquire_buffer(pool, &em_buf, NULL);
      em_buf->pts = aud_pts_next;
      em_buf->duration = aud_dur;
      gst_buffer_map(em_buf, &out_map, GST_MAP_WRITE);
      out = out_map.data;
      if ( frameHdr->fillFrame != 0 )
      {
        memset(out, 0, elem_count * samp_bytes);
      }
      else
      {
        /* emergency channel = sample slot 3 of every 6-word record */
        int i;
        if ( self->aud_samp_fmt != 0 )
        {
          guint32 *o = (guint32 *)out;
          for ( i = 0; i < elem_count; ++i, ++o )
          {
            *o = bswap32_idiom(*((guint32 *)aud + 3));
            aud = (TwcVizGstFrameHeader *)((char *)aud + 24);
          }
        }
        else
        {
          guint16 *o = (guint16 *)out;
          for ( i = 0; i < elem_count; ++i, ++o )
          {
            *o = ROL16(*((guint32 *)aud + 3), 8);
            aud = (TwcVizGstFrameHeader *)((char *)aud + 24);
          }
        }
      }
      gst_buffer_unmap(em_buf, &out_map);
      gst_buffer_resize(em_buf, 0, elem_count * samp_bytes);
      gst_pad_push(self->aud_em_srcpad, em_buf);
    }
  }

  /* ================= bookkeeping ======================================= */
  gst_buffer_unmap(buf, &in_map);
  gst_mini_object_unref((GstMiniObject *)buf);
  ++self->in_frames;
  self->cpu_time += gfx_now() - t_start;
  if ( self->cpu_frames + 1 > 29 )
  {
    if ( GST_LEVEL_INFO <= _gst_debug_min )
      gst_debug_log(twc_gfx_demux_debug, 4, "TwcGfxDemux.c",
                    "twc_gfx_demux_chain", 709, 0,
                    "CPU: %4d, audio: %4d, video: %4d us/frame",
                    (int)(self->cpu_time / (self->cpu_frames + 1) / 1000),
                    (int)(self->aud_copy_ticks / (self->cpu_frames + 1) / 1000),
                    (int)(self->vid_copy_ticks / (self->cpu_frames + 1) / 1000));
    self->cpu_time = 0;
    self->vid_copy_ticks = 0;
    self->aud_copy_ticks = 0;
    self->cpu_frames = 0;
  }
  else
  {
    ++self->cpu_frames;
  }
  return GST_FLOW_OK;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_gfx_demux_get_property
 * ADDRESS  : 0x00415394 .. 0x0041552e   (IDA ea 0x415394)
 * SOURCE   : TwcGfxDemux.c:331
 * SUMMARY  : Property reads (in-frames, pixel-aspect-ratio, mix-opt,
 *            aud-samp-fmt -> "S32LE"/"S16LE", aud-num-chans); invalid-id
 *            warning c:359.
 * ------------------------------------------------------------------------- */
static void twc_gfx_demux_get_property(GObject *object, guint prop_id,
                                      GValue *value, GParamSpec *pspec)
{
  TwcGfxDemux *self = (TwcGfxDemux *)object;

  switch ( prop_id )
  {
    case 1:
      g_value_set_int(value, self->in_frames);
      break;
    case 2:
      gst_value_set_fraction(value, self->par_n, self->par_d);
      return;
    case 3:
      g_value_set_int(value, self->mix_opt);
      break;
    case 4:
      g_value_set_string(value,
          (self->aud_samp_fmt == 1) ? "S32LE" : "S16LE");
      return;
    case 5:
      g_value_set_int(value, self->aud_chans);
      break;
    default:
      g_log(0, 16,
            "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
            "../I2jGstLib/TwcGfxDemux.c:359",
            "property", prop_id, pspec->name,
            g_type_name(G_TYPE_FROM_INSTANCE(pspec)),
            g_type_name(G_TYPE_FROM_INSTANCE(object)));
      break;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_gfx_demux_set_property
 * ADDRESS  : 0x00415530 .. 0x00415947   (IDA ea 0x415530)
 * SOURCE   : TwcGfxDemux.c:289
 * SUMMARY  : Property writes; "debug-str" console:
 *              dump           print last_mix_opt
 *              audfile        toggle "Audio.wav" capture (sets
 *                             audHdrNeeded so the WAV header is written)
 *              ch <x> <y> <hexcolor>   arm the debug crosshair (coordinates
 *                             clamped to the frame; negative disables)
 *              chc            print the crosshair state
 *            (the raw also splits the command at spaces into NULs before
 *            dispatch).  Invalid-id warning c:322.
 * ------------------------------------------------------------------------- */
static void twc_gfx_demux_set_property(GObject *object, guint prop_id,
                                      const GValue *value, GParamSpec *pspec)
{
  TwcGfxDemux *self = (TwcGfxDemux *)object;

  switch ( prop_id )
  {
    case 2:
      self->par_n = gst_value_get_fraction_numerator(value);
      self->par_d = gst_value_get_fraction_denominator(value);
      break;
    case 3:
      self->mix_opt = g_value_get_int(value);
      break;
    case 4:
      self->aud_samp_fmt =
          (strcmp(g_value_get_string(value), "S32LE") == 0);
      break;
    case 5:
      self->aud_chans = g_value_get_int(value);
      break;
    case 6:
    {
      /* debug console: split the command at the first space (as raw) */
      const gchar *cmd0 = g_value_get_string(value);
      gchar *cmd = g_strdup(cmd0);
      gchar *arg = cmd;
      while ( *arg != 0 && *arg != ' ' )
        ++arg;
      *arg++ = 0;
      if ( g_str_has_prefix(cmd, "dump") != 0 )
      {
        g_printerr("last_mix_opt:  %d\n", self->last_mix_opt);
      }
      else if ( g_str_has_prefix(cmd, "audfile") != 0 )
      {
        FILE *stream = self->audFile;
        if ( stream != NULL )
        {
          self->audFile = NULL;
          fclose(stream);
          g_printerr("Closed\n");
        }
        else
        {
          self->audHdrNeeded = 1;
          self->audFile = fopen("Audio.wav", "wb");
          if ( self->audFile != NULL )
            g_printerr("Opened Audio.wav\n");
        }
      }
      else if ( strcmp(cmd, "ch") == 0 )
      {
        int x = -1, y = -1, color = -1;
        sscanf(arg, "%d %d %x", &x, &y, &color);
        if ( x < 0 || y < 0 )
        {
          self->ch_c = -1;
          self->ch_r = -1;
        }
        else
        {
          int h = self->vidHeight;
          int w = self->vidWidth;
          if ( y >= h )
            y = h / 2;
          self->ch_r = y;
          if ( x >= w )
            x = w / 2;
          self->ch_c = x;
        }
        self->ch_color = color;
      }
      else if ( strcmp(cmd, "chc") == 0 )
      {
        g_printerr("x=%d, y=%d, color=%08X, rgba(%d,%d,%d, %d)\n",
                   self->ch_c, self->ch_r, self->ch_vcolor,
                   (int)(self->ch_vcolor & 0xFF),
                   (int)((self->ch_vcolor >> 8) & 0xFF),
                   (int)((self->ch_vcolor >> 16) & 0xFF),
                   (int)(self->ch_vcolor >> 24));
      }
      else
      {
        g_printerr("Unknown cmd\n");
      }
      g_free(cmd);
      break;
    }
    default:
      g_log(0, 16,
            "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
            "../I2jGstLib/TwcGfxDemux.c:322",
            "property", prop_id, pspec->name,
            g_type_name(G_TYPE_FROM_INSTANCE(pspec)),
            g_type_name(G_TYPE_FROM_INSTANCE(object)));
      break;
  }
}

/* helper: push a fixed caps event down a pad (the raw inlines the
 * gst_pad_set_caps compatibility path) */
static gboolean push_caps(GstPad *pad, GstCaps *caps)
{
  if ( pad == NULL || !GST_IS_PAD(pad) )
  {
    g_return_if_fail_warning(0, "gst_pad_set_caps", "GST_IS_PAD (pad)");
    return 0;
  }
  if ( caps == NULL || gst_caps_is_fixed(caps) == 0 )
  {
    g_return_if_fail_warning(0, "gst_pad_set_caps",
                             "caps != NULL && gst_caps_is_fixed (caps)");
    return 0;
  }
  {
    GstEvent *ev = gst_event_new_caps(caps);
    gboolean ok;
    if ( gst_pad_get_direction(pad) == GST_PAD_SRC )
      ok = gst_pad_push_event(pad, ev);
    else
      ok = gst_pad_send_event(pad, ev);
    return ok != 0;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_gfx_demux_sink_event         (sink pad event function)
 * ADDRESS  : 0x00415948 .. 0x00415f9c   (IDA ea 0x415948)
 * SOURCE   : TwcGfxDemux.c:368
 * SUMMARY  : On GST_EVENT_CAPS, read vidWidth/vidHeight/vidOffset/audOffset
 *            from the incoming structure, derive vidBytes = 4*W*H, and
 *            negotiate the downstream caps:
 *              video : video/x-raw, format=RGBA, W x H, framerate=30000/1001,
 *                      pixel-aspect-ratio=par_n/par_d          (415a2c..415acf)
 *              audio : audio/x-raw, format=S16LE|S32LE, layout=interleaved,
 *                      rate=48000, channels=aud_chans,
 *                      channel-mask=CSWTCH[aud_chans-2] (0 if out of range)
 *                                                               (415bb4..415c6e)
 *              audio-em: same, but channels=1, channel-mask=0x2 (415cd7..415d77)
 *            Sets vid_negotiated / aud_negotiated / aud_em_negotiated and
 *            logs "Video/Audio/EM Audio caps negotiation falied" [sic] on
 *            errors.  Non-CAPS events use gst_pad_event_default.
 * ------------------------------------------------------------------------- */
/* switch table for the audio channel-mask, .rdata @ 0x493840 (5 x guint64,
 * indexed by aud_chans - 2; outside 2..6 the asm uses 0 -- 415e28). */
static const guint64 CSWTCH_aud_chan_mask[5] = { 0x3, 0x0, 0x0, 0x0, 0xc0f };

static gboolean twc_gfx_demux_sink_event(GstPad *pad, GstObject *parent,
                                         GstEvent *event)
{
  TwcGfxDemux *self = (TwcGfxDemux *)parent;
  GstCaps *sink_caps;
  GstStructure *structure;
  GstCaps *caps;
  const gchar *fmt;

  if ( event->type != GST_EVENT_CAPS )
    return gst_pad_event_default(pad, parent, event);

  gst_event_parse_caps(event, &sink_caps);
  structure = gst_caps_get_structure(sink_caps, 0);
  gst_structure_get_int(structure, "vidWidth", &self->vidWidth);
  gst_structure_get_int(structure, "vidHeight", &self->vidHeight);
  gst_structure_get_int(structure, "vidOffset", &self->vidOffset);
  gst_structure_get_int(structure, "audOffset", &self->audOffset);
  self->vidBytes = 4 * self->vidHeight * self->vidWidth;

  /* video caps: 415a2c..415acf */
  caps = gst_caps_new_simple(
      "video/x-raw",
      "format", G_TYPE_STRING, "RGBA",
      "width",  G_TYPE_INT, self->vidWidth,
      "height", G_TYPE_INT, self->vidHeight,
      "framerate", GST_TYPE_FRACTION, 30000, 1001,
      "pixel-aspect-ratio", GST_TYPE_FRACTION, self->par_n, self->par_d,
      NULL);
  if ( push_caps(self->vid_srcpad, caps) )
    self->vid_negotiated = 1;
  else
  {
    if ( GST_LEVEL_ERROR <= _gst_debug_min )
      gst_debug_log(twc_gfx_demux_debug, 1, "TwcGfxDemux.c",
                    "twc_gfx_demux_sink_event", 403, 0,
                    "Video caps negotiation falied");
    return 0;
  }

  /* audio caps: 415bb4..415c6e */
  fmt = (self->aud_samp_fmt == 1) ? "S32LE" : "S16LE";
  caps = gst_caps_new_simple(
      "audio/x-raw",
      "format", G_TYPE_STRING, fmt,
      "layout", G_TYPE_STRING, "interleaved",
      "rate",   G_TYPE_INT, 48000,
      "channels", G_TYPE_INT, self->aud_chans,
      "channel-mask", GST_TYPE_BITMASK,
        ((guint)(self->aud_chans - 2) <= 4 ? CSWTCH_aud_chan_mask[self->aud_chans - 2] : (guint64)0),
      NULL);
  if ( push_caps(self->aud_srcpad, caps) )
  {
    self->aud_negotiated = 1;
  }
  else
  {
    if ( GST_LEVEL_ERROR <= _gst_debug_min )
      gst_debug_log(twc_gfx_demux_debug, 1, "TwcGfxDemux.c",
                    "twc_gfx_demux_sink_event", 436, 0,
                    "Audio caps negotiation falied");
    self->aud_negotiated = 0;
  }

  /* EM audio caps: 415cd7..415d77 (mono, mask 0x2) */
  fmt = (self->aud_samp_fmt == 1) ? "S32LE" : "S16LE";
  caps = gst_caps_new_simple(
      "audio/x-raw",
      "format", G_TYPE_STRING, fmt,
      "layout", G_TYPE_STRING, "interleaved",
      "rate",   G_TYPE_INT, 48000,
      "channels", G_TYPE_INT, 1,
      "channel-mask", GST_TYPE_BITMASK, (guint64)0x2,
      NULL);
  if ( push_caps(self->aud_em_srcpad, caps) )
  {
    self->aud_em_negotiated = 1;
  }
  else
  {
    if ( GST_LEVEL_ERROR <= _gst_debug_min )
      gst_debug_log(twc_gfx_demux_debug, 1, "TwcGfxDemux.c",
                    "twc_gfx_demux_sink_event", 459, 0,
                    "EM Audio caps negotiation falied");
    self->aud_em_negotiated = 0;
  }
  return 1;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_gfx_demux_get_type
 * ADDRESS  : 0x00415f9c .. 0x00416025   (IDA ea 0x415f9c)
 * SOURCE   : TwcGfxDemux.c:102
 * SUMMARY  : G_DEFINE_TYPE accessor: "TwcGfxDemux" under GstElement, class
 *            size 248, instance size 352.
 * ------------------------------------------------------------------------- */
GType twc_gfx_demux_get_type(void)
{
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType v = g_type_register_static_simple(
        gst_element_get_type(), g_intern_static_string("TwcGfxDemux"),
        248, twc_gfx_demux_class_intern_init,
        352, (GInstanceInitFunc)twc_gfx_demux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v);
  }
  return (GType)g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_gfx_demux_install
 * ADDRESS  : 0x00416028 .. 0x00416093   (IDA ea 0x416028)
 * SOURCE   : TwcGfxDemux.c:1375
 * SUMMARY  : gst_plugin_register_static() wrapper for plugin "twcgfxdemux".
 * ------------------------------------------------------------------------- */
void twc_gfx_demux_install(void)
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twcgfxdemux",
         "Demuxes video/audio from Viz/Gfx",
         gfxdemux_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install GfxDemux\n");
}
