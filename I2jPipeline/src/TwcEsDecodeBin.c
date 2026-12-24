/* TwcEsDecodeBin.c
 * ============================================================================
 * TwcEsDecodeBin GObject helper (TwcGstLib).
 *
 * Purpose in the pipeline: builds one self-contained decode branch (video +
 * optional AC-3 audio) inside a GstBin for the broadcast/PRC/mosaic inputs --
 * see include/TwcEsDecodeBin.h for the full chain diagram and field
 * inventory.  TwcDecodeBin.c (the "use" dispatcher) creates one of these per
 * decoded stream pair and splices its ghost pads (vid_sink/vid_src/
 * aud_sink/aud_src) into the larger pipeline.  Caption/VITC extraction
 * (TwcMpegUserData for MPEG-2, TwcH264Sei for H.264) and A52 metadata
 * capture (TwcA52MdCapture) are attached to the parser elements.
 *
 * Per-`use` options come from four inlined helpers with function-static
 * tables indexed by self->use (DWARF :81-:125, tables at .rdata
 * 0x4a3a44/54/64/74): _IsMaster (TwcCcQueueSrc/TwcA52MetaQueueSrc master
 * flag), _DelayDecoding (deep queues with a 2 s / 1.9 s fill threshold),
 * _VideoQueueMaxMs (queue time limit otherwise) and _Leak ("leaky").
 *
 * The vararg g_object_set lists of the two elementary-stream queues were
 * read from the disassembly (0x45c0c6..0x45c67a video, 0x45c7aa..0x45cce6
 * audio): the max-size-time / min-threshold-time values are 64-bit.
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/TwcEsDecodeBin.c,
 * 10 functions at 0x0045ba5c..0x0045cefe.  Original header:
 * TwcEsDecodeBin.h (DWARF decl lines 29..135).  The G_DEFINE_TYPE once-init
 * boilerplate inlined at every type-cast site is elided below (see
 * twc_es_decode_bin_get_type for the registration values).
 * ============================================================================
 */

#include <string.h>
#include <glib.h>
#include <gst/gst.h>
#include "TwcSys.h"   /* TwcSys_RemoveDeadThreads (TwcSys.h:35) */
#include "TwcEsDecodeBin.h"
#include "TwcDecodeBin.h"
#include "TwcCcQueue.h"
#include "TwcA52MetaQueue.h"
#include "TwcMpegUserData.h"
#include "TwcH264Sei.h"
#include "TwcA52MdCapture.h"

static gpointer twc_es_decode_bin_parent_class = NULL;
static volatile gsize g_define_type_id__volatile = 0;

/* per-use option tables (see file header) */
/* Per-use option helpers (DWARF :81/:95/:109/:123, inlined everywhere).
 * Each has a function-static table r[] indexed by self->use; contents read
 * from .rdata (HD addresses). */
static gboolean _IsMaster(TwcEsDecodeBin *self)
{
  static const gboolean r[] = { 1, 1, 0, 0 };          /* :83   0x4a3a44 */
  return r[self->use];
}

static gboolean _DelayDecoding(TwcEsDecodeBin *self)
{
  static const gboolean r[] = { 1, 1, 0, 0 };          /* :97   0x4a3a54 */
  return r[self->use];
}

static int _VideoQueueMaxMs(TwcEsDecodeBin *self)
{
  static const int r[] = { 0, 0, 2000, 1500 };         /* :111  0x4a3a64 */
  return r[self->use];
}

static gboolean _Leak(TwcEsDecodeBin *self)
{
  static const gboolean r[] = { 1, 0, 0, 1 };          /* :125  0x4a3a74 */
  return r[self->use];
}

/* dummy stats slot returned by get_stats_ptr (TwcEsDecodeBinStatsIx_ = 0) */
static guint32 dummy0_46145;

/* vfunc `open` (DWARF name _open; note it shadows the CRT's _open spelling) */
static gboolean _open(TwcEsDecodeBin *self);

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_es_decode_bin_init           (GObject instance init)
 * ADDRESS  : 0x0045ba5c .. 0x0045ba6f   (IDA ea 0x45ba5c)
 * SOURCE   : TwcEsDecodeBin.c:745
 * SUMMARY  : Default name "Unnamed", empty element-name suffix.
 * ------------------------------------------------------------------------- */
static void twc_es_decode_bin_init(TwcEsDecodeBin *self)
{
  self->name = "Unnamed";
  self->sfx = "";                 /* .rdata 0x4A35F0 == "" */
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_es_decode_bin_class_intern_init   (GObject class init)
 * ADDRESS  : 0x0045ba70 .. 0x0045baaf   (IDA ea 0x45ba70)
 * SOURCE   : TwcEsDecodeBin.c:12
 * SUMMARY  : Cache parent; install the `open` virtual (class slot +68) and
 *            chain dispose/finalize (GObject slots +20/+24).
 * ------------------------------------------------------------------------- */
static void twc_es_decode_bin_finalize(GObject *object);  /* TwcEsDecodeBin.c:717 */
static void twc_es_decode_bin_dispose(GObject *object);   /* TwcEsDecodeBin.c:681 */

static void twc_es_decode_bin_class_intern_init(gpointer klass)
{
  GObjectClass *gobject_class;

  twc_es_decode_bin_parent_class = g_type_class_peek_parent(klass);
  gobject_class = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)klass, G_TYPE_OBJECT);
  ((TwcEsDecodeBinClass *)klass)->open = _open;   /* +68 */
  gobject_class->dispose   = twc_es_decode_bin_dispose;   /* +20 */
  gobject_class->finalize  = twc_es_decode_bin_finalize;  /* +24 */
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_es_decode_bin_finalize
 * ADDRESS  : 0x0045bab0 .. 0x0045badc   (IDA ea 0x45bab0)
 * SOURCE   : TwcEsDecodeBin.c:717
 * SUMMARY  : Chain up to the GObject finalize, then reap any dead worker
 *            threads (TwcSys_RemoveDeadThreads).
 * ------------------------------------------------------------------------- */
static void twc_es_decode_bin_finalize(GObject *object)
{
  GObjectClass *parent = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)twc_es_decode_bin_parent_class,
                              G_TYPE_OBJECT);
  parent->finalize(object);
  TwcSys_RemoveDeadThreads();
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_es_decode_bin_dispose
 * ADDRESS  : 0x0045badc .. 0x0045bb58   (IDA ea 0x45badc)
 * SOURCE   : TwcEsDecodeBin.c:681
 * SUMMARY  : Tear down the built branch once: unref self->bin and destroy
 *            whichever caption/VITC extractor was armed (TwcH264Sei for
 *            H.264 at +512, TwcMpegUserData for MPEG-2 at +296) plus the A52
 *            metadata capture (at +696).  Chains to the GObject dispose.
 * NOTES    : The raw output addresses the embedded structs through GObject
 *            offset puns (&object[42].qdata etc.); the DWARF struct fields
 *            are used here instead (identical addresses).
 * ------------------------------------------------------------------------- */
static void twc_es_decode_bin_dispose(GObject *object)
{
  TwcEsDecodeBin *self = (TwcEsDecodeBin *)object;
  GObjectClass *parent;

  if ( self->bin != NULL )
  {
    g_object_unref(self->bin);
    if ( self->h264 != 0 )
      TwcH264Sei_Destroy(&self->seiMgr);
    else
      TwcMpegUserData_Destroy(&self->mpegUserData);
    if ( self->a52MdQueue != NULL )
      TwcA52MdCapture_Destroy(&self->a52MdCapture);
    self->bin = NULL;
  }
  parent = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)twc_es_decode_bin_parent_class,
                              G_TYPE_OBJECT);
  parent->dispose(object);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : _open                    (vfunc `open`, DWARF name _open)
 * ADDRESS  : 0x0045bb58 .. 0x0045cdcc   (IDA ea 0x45bb58)
 * SOURCE   : TwcEsDecodeBin.c:139
 * SUMMARY  : Build and link the decode chains (see the diagram in
 *            include/TwcEsDecodeBin.h) and expose the four ghost pads.
 *            TRUE on success; on any failure prints a
 *            "TwcEsDecodeBin %s Error: %s" diagnostic and returns FALSE.
 * NOTES    : element instance names are "<name><sfx>"; queue sizing differs
 *            for the TwcDecodeBinInOpt_FillGaps ("twcqueue") case (frame
 *            queue 5 buffers vs 8, frame_queue_fc 5 vs 2).  useVideoBox < 0
 *            inserts a videobox cropping `useVideoBox` pixels from BOTH
 *            sides (recovered "left"/"right" values).
 * ------------------------------------------------------------------------- */
static gboolean _open(TwcEsDecodeBin *self)
{
  GstElement *bin;
  GstElement *prev;                 /* current tail of the video chain */
  const char *queue_factory;
  int frame_q_buffers, frame_fc_buffers;

  bin = gst_bin_new(self->name);
  self->bin = bin;
  g_object_ref_sink(bin);

  TwcCcQueueSrc_Init(&self->ccQueueSrc, self->ccQueue, _IsMaster(self));
  if ( self->a52MdQueue != NULL )
    TwcA52MetaQueueSrc_Init(&self->a52MdQueueSrc, self->a52MdQueue,
                            _IsMaster(self));

  /* FillGaps mode uses the TWC queue with repeat/hold behavior */
  queue_factory = ((self->opts & TwcDecodeBinInOpt_FillGaps) != 0)
                ? "twcqueue" : "queue";
  frame_fc_buffers = ((self->opts & TwcDecodeBinInOpt_FillGaps) != 0) ? 5 : 2;
  frame_q_buffers  = ((self->opts & TwcDecodeBinInOpt_FillGaps) != 0) ? 5 : 8;

  /* ---- video pre-decode chain (parser -> queue -> decoder) ------------- */
  {
    char *n;

    n = g_strdup_printf("%s%s", "bcst_vid_frame_queue", self->sfx);
    self->bcst_vid_frame_queue = gst_element_factory_make("queue", n);
    g_free(n);
    n = g_strdup_printf("%s%s", "bcst_vid_frame_convert", self->sfx);
    self->bcst_vid_frame_convert = gst_element_factory_make("videoconvert", n);
    g_free(n);
    n = g_strdup_printf("%s%s", "bcst_vid_frame_queue_fc", self->sfx);
    self->bcst_vid_frame_queue_fc = gst_element_factory_make(queue_factory, n);
    g_free(n);

    if ( self->bcst_vid_frame_queue == NULL
      || self->bcst_vid_frame_convert == NULL
      || self->bcst_vid_frame_queue_fc == NULL )
      goto missing_elements;

    g_object_set(self->bcst_vid_frame_queue,
                 "max-size-buffers", frame_q_buffers,
                 "max-size-bytes", 0,
                 "max-size-time", (guint64)0,
                 NULL);
    g_object_set(self->bcst_vid_frame_queue_fc,
                 "max-size-buffers", frame_fc_buffers,
                 "max-size-bytes", 0,
                 "max-size-time", (guint64)0,
                 NULL);
    if ( (self->opts & TwcDecodeBinInOpt_FillGaps) != 0 )
      g_object_set(self->bcst_vid_frame_queue_fc,
                   "repeat-last-buffer", 1,
                   "min-delay-time", (guint64)self->out_queue_min_delay,
                   NULL);

    gst_bin_add_many((GstBin *)bin, self->bcst_vid_frame_queue, NULL);
  }

  /* ---- post-decode video chain ---------------------------------------- */
  prev = self->bcst_vid_frame_queue;
  if ( self->useFilmMode != 0 )
  {
    char *n = g_strdup_printf("%s%s", "bcst_vid_film_mode", self->sfx);
    self->bcst_vid_film_mode = gst_element_factory_make("twcfilmmode", n);
    g_free(n);
    gst_bin_add_many((GstBin *)bin, self->bcst_vid_film_mode, NULL);
    if ( gst_element_link(prev, self->bcst_vid_film_mode) == 0 )
      goto link_error;
    prev = self->bcst_vid_film_mode;
  }
  gst_bin_add_many((GstBin *)bin, self->bcst_vid_frame_convert, NULL);
  if ( gst_element_link(prev, self->bcst_vid_frame_convert) == 0 )
    goto link_error;
  gst_bin_add_many((GstBin *)bin, self->bcst_vid_frame_queue_fc, NULL);
  if ( gst_element_link(self->bcst_vid_frame_convert,
                        self->bcst_vid_frame_queue_fc) == 0 )
    goto link_error;
  prev = self->bcst_vid_frame_queue_fc;

  if ( self->videoScaleOpt != 0 )
  {
    char *n = g_strdup_printf("%s%s", "bcst_vid_videoscale", self->sfx);
    self->bcst_vid_videoscale = gst_element_factory_make("videoscale", n);
    g_free(n);
    if ( self->bcst_vid_videoscale == NULL )
      goto missing_elements;
    g_object_set(self->bcst_vid_videoscale,
                 "add-borders", 1,
                 "interlace-opt", 2,
                 NULL);
    gst_bin_add_many((GstBin *)bin, self->bcst_vid_videoscale, NULL);
    if ( gst_element_link(prev, self->bcst_vid_videoscale) == 0 )
    {
      g_printerr("TwcEsDecodeBin %s Error: %s\n", self->name,
                 "Elements could not be linked (vid dec..mixer).");
      return 0;
    }
    prev = self->bcst_vid_videoscale;
  }

  if ( self->useOverlay != 0 )
  {
    char *n = g_strdup_printf("%s%s", "bcst_vid_vitc_overlay", self->sfx);
    self->bcst_vid_vitc_overlay = gst_element_factory_make("textoverlay", n);
    g_free(n);
    if ( self->bcst_vid_vitc_overlay == NULL )
      goto missing_elements;
    g_object_set(self->bcst_vid_vitc_overlay,
                 "text", "hh:mm:ss.ff",
                 "font-desc", "arial 20",
                 "valignment", 3,
                 "halignment", 4,
                 "xpos", 0.85,
                 "ypos", 0.05,
                 NULL);          /* full list: 0x45dd92 (jr615) */
    gst_bin_add_many((GstBin *)bin, self->bcst_vid_vitc_overlay, NULL);
    if ( gst_element_link(prev, self->bcst_vid_vitc_overlay) == 0 )
      goto link_error;
    prev = self->bcst_vid_vitc_overlay;
  }

  if ( self->useVideoBox < 0 )
  {
    char *n = g_strdup_printf("%s%s", "bcst_vid_videobox", self->sfx);
    self->bcst_vid_videobox = gst_element_factory_make("videobox", n);
    g_free(n);
    if ( self->bcst_vid_videobox == NULL )
      goto missing_elements;
    /* crop useVideoBox pixels off both sides (values recovered at 0x45cbe6) */
    g_object_set(self->bcst_vid_videobox,
                 "left", self->useVideoBox,
                 "right", self->useVideoBox,
                 NULL);
    gst_bin_add_many((GstBin *)bin, self->bcst_vid_videobox, NULL);
    if ( gst_element_link(prev, self->bcst_vid_videobox) == 0 )
    {
      g_printerr("TwcEsDecodeBin %s Error: %s\n", self->name,
                 "Elements could not be linked (vid dec..mixer).");
      return 0;
    }
    prev = self->bcst_vid_videobox;
  }

  if ( self->vid_out_caps != NULL )
  {
    self->vid_out_capsfilter = gst_element_factory_make("capsfilter", NULL);
    g_object_set(self->vid_out_capsfilter, "caps", self->vid_out_caps, NULL);
    gst_bin_add_many((GstBin *)bin, self->vid_out_capsfilter, NULL);
    if ( gst_element_link(prev, self->vid_out_capsfilter) == 0 )
      goto capsfilter_error;
    prev = self->vid_out_capsfilter;
  }

  if ( self->dropVid != 0.0 )
  {
    char *n = g_strdup_printf("%s%s", "bcst_vid_identity", self->sfx);
    GstElement *identity = gst_element_factory_make("identity", n);
    g_free(n);
    g_object_set(identity, "drop-probability", self->dropVid, NULL);
    gst_bin_add_many((GstBin *)bin, identity, NULL);
    if ( gst_element_link_many(prev, identity, NULL) != 0 )
    {
      prev = identity;
    }
    else
    {
link_error:
      g_printerr("TwcEsDecodeBin %s Error: %s\n", self->name,
                 "Elements could not be linked.");
      return 0;
    }
  }

  /* ---- caption / VITC extractor on the parser ------------------------- */
  if ( self->h264 != 0 )
    TwcH264Sei_Init(&self->seiMgr, &self->ccQueueSrc);
  else
    TwcMpegUserData_Init(&self->mpegUserData, &self->ccQueueSrc);

  /* ---- decode chain (parser -> queue -> decoder) ---------------------- */
  {
    char *n;
    GstElement *mpeg_queue, *parser, *decoder;
    const char *parser_factory  = (self->h264 != 0) ? "h264parse"
                                                    : "mpegvideoparse";
    const char *decoder_factory = (self->h264 != 0) ? "avdec_h264"
                                                    : "avdec_mpeg2video";

    n = g_strdup_printf("%s%s", "bcst_vid_mpeg_queue", self->sfx);
    mpeg_queue = gst_element_factory_make("queue", n);
    g_free(n);
    self->bcst_vid_mpeg_queue = mpeg_queue;
    n = g_strdup_printf("%s%s", "bcst_vid_mpeg_parser", self->sfx);
    parser = gst_element_factory_make(parser_factory, n);
    g_free(n);
    self->bcst_vid_mpeg_parser = parser;
    n = g_strdup_printf("%s%s", "bcst_vid_mpeg_decoder", self->sfx);
    decoder = gst_element_factory_make(decoder_factory, n);
    g_free(n);
    self->bcst_vid_mpeg_decoder = decoder;

    if ( mpeg_queue == NULL || parser == NULL || decoder == NULL )
      goto missing_elements;

    /* 0x45c0c6 / 0x45c61c */
    if ( _DelayDecoding(self) )
      g_object_set(mpeg_queue,
                   "max-size-buffers", 0,
                   "max-size-bytes", 0,
                   "max-size-time", (guint64)4000000000LL,
                   "min-threshold-time", (guint64)2000000000LL,
                   NULL);
    else
      g_object_set(mpeg_queue,
                   "max-size-buffers", 0,
                   "max-size-bytes", 0,
                   "max-size-time", (guint64)(1000000LL * _VideoQueueMaxMs(self)),
                   "min-threshold-time", (guint64)0,
                   NULL);
    if ( _Leak(self) )
      g_object_set(mpeg_queue, "leaky", 1, NULL);

    gst_bin_add_many((GstBin *)bin, parser, mpeg_queue, decoder, NULL);
    /* raw 0x45c261 passes four elements: parser, queue, decoder and
     * bcst_vid_frame_queue (+0xec) -- the decoder's only downstream link
     * (Hex-Rays dropped the fourth vararg; without it every decoded TS
     * input frame hit an unlinked pad). */
    if ( gst_element_link_many(parser, mpeg_queue, decoder,
                               self->bcst_vid_frame_queue, NULL) == 0 )
    {
      g_printerr("TwcEsDecodeBin %s Error: %s\n", self->name,
                 "Elements could not be linked (vid decoder).");
      return 0;
    }
    if ( self->h264 != 0 )
      TwcH264Sei_Start(&self->seiMgr, parser);
    else
      TwcMpegUserData_Start(&self->mpegUserData, parser);
  }

  /* ---- video ghost pads ----------------------------------------------- */
  {
    GstPad *static_pad = gst_element_get_static_pad(self->bcst_vid_mpeg_parser,
                                                    "sink");
    self->vid_in_pad = (GstPad *)gst_ghost_pad_new("vid_sink", static_pad);
    gst_element_add_pad((GstElement *)bin, self->vid_in_pad);
    gst_object_unref((GstObject *)static_pad);

    static_pad = gst_element_get_static_pad(prev, "src");
    self->vid_out_pad = (GstPad *)gst_ghost_pad_new("vid_src", static_pad);
    gst_element_add_pad((GstElement *)bin, self->vid_out_pad);
    gst_object_unref((GstObject *)static_pad);
  }

  if ( self->bcstAudio == 0 )
    return 1;

  /* ---- audio chain (ac3parse -> queue -> decoder -> [downmix]) --------- */
  {
    char *n;
    GstElement *a52_queue, *a52_parse, *a52_dec, *aud_tail;

    n = g_strdup_printf("%s%s", "bcst_aud_a52_queue", self->sfx);
    a52_queue = gst_element_factory_make("queue", n);
    g_free(n);
    self->bcst_aud_a52_queue = a52_queue;
    n = g_strdup_printf("%s%s", "bcst_aud_a52_parse", self->sfx);
    a52_parse = gst_element_factory_make("ac3parse", n);
    g_free(n);
    self->bcst_aud_a52_parse = a52_parse;

    if ( (self->opts & TwcDecodeBinInOpt_UseDolbyAc3) != 0 )
    {
      /* TWC Dolby decoder with DRC off */
      n = g_strdup_printf("%s%s", "bcst_aud_a52_dec", self->sfx);
      a52_dec = gst_element_factory_make("twc_dby_dec", n);
      g_free(n);
      self->bcst_aud_a52_dec = a52_dec;
      g_object_set(a52_dec, "drc-mode", 0, NULL);
    }
    else
    {
      n = g_strdup_printf("%s%s", "bcst_aud_a52_dec", self->sfx);
      a52_dec = gst_element_factory_make("avdec_ac3", n);
      g_free(n);
      self->bcst_aud_a52_dec = a52_dec;
    }

    if ( a52_queue == NULL || a52_parse == NULL || a52_dec == NULL )
      goto missing_elements;

    /* 0x45c7aa / 0x45cc88 */
    if ( _DelayDecoding(self) )
      g_object_set(a52_queue,
                   "max-size-buffers", 0,
                   "max-size-bytes", 0,
                   "max-size-time", (guint64)4000000000LL,
                   "min-threshold-time", (guint64)1900000000LL,
                   NULL);
    else
      g_object_set(a52_queue,
                   "max-size-buffers", 0,
                   "max-size-bytes", 0,
                   "max-size-time", (guint64)(1000000LL * _VideoQueueMaxMs(self)),
                   "min-threshold-time", (guint64)0,
                   NULL);
    if ( _Leak(self) )
      g_object_set(a52_queue, "leaky", 1, NULL);

    gst_bin_add_many((GstBin *)bin, a52_parse, a52_queue, a52_dec, NULL);  /* raw :499 adds all three (Hex-Rays elided the varargs); without the decoder the link below failed for every TS input */
    if ( gst_element_link_many(a52_parse, a52_queue, a52_dec, NULL) == 0 )
    {
      g_printerr("TwcEsDecodeBin %s Error: %s\n", self->name,
                 "Elements could not be linked (vid out).");
      return 0;
    }
    aud_tail = a52_dec;

    if ( self->a52MdQueue != NULL )
    {
      TwcA52MdCapture_Init(&self->a52MdCapture, &self->a52MdQueueSrc);
      TwcA52MdCapture_Start(&self->a52MdCapture, self->bcst_aud_a52_parse);
    }

    if ( self->downMixOpt != 0 )
    {
      GstElement *cvt, *cf;
      GstCaps *caps;
      n = g_strdup_printf("%s%s", "bcst_aud_cvt", self->sfx);
      cvt = gst_element_factory_make("audioconvert", n);
      g_free(n);
      self->bcst_aud_cvt = cvt;
      gst_bin_add_many((GstBin *)bin, cvt, NULL);
      if ( gst_element_link_many(aud_tail, cvt, NULL) == 0 )
      {
        g_printerr("TwcEsDecodeBin %s Error: %s\n", self->name,
                   "Elements could not be linked (vid out).");
        return 0;
      }
      caps = gst_caps_from_string("audio/x-raw,channels=2");
      cf = gst_element_factory_make("capsfilter", NULL);
      g_object_set(cf, "caps", caps, NULL);
      gst_mini_object_unref((GstMiniObject *)caps);
      gst_bin_add_many((GstBin *)bin, cf, NULL);
      if ( gst_element_link(cvt, cf) == 0 )
        goto capsfilter_error;
      aud_tail = cf;
    }

    if ( self->dropAud != 0.0 )
    {
      n = g_strdup_printf("%s%s", "bcst_aud_identity", self->sfx);
      {
        GstElement *identity = gst_element_factory_make("identity", n);
        g_free(n);
        g_object_set(identity, "drop-probability", self->dropAud, NULL);
        gst_bin_add_many((GstBin *)bin, identity, NULL);
        if ( gst_element_link_many(aud_tail, identity, NULL) == 0 )
          goto link_error;
        aud_tail = identity;
      }
    }

    if ( self->aud_out_caps != NULL )
    {
      GstElement *cf = gst_element_factory_make("capsfilter", NULL);
      self->aud_out_capsfilter = cf;
      g_object_set(cf, "caps", self->aud_out_caps, NULL);
      gst_bin_add_many((GstBin *)bin, cf, NULL);
      if ( gst_element_link(aud_tail, cf) != 0 )
        aud_tail = cf;
      else
        goto capsfilter_error;
    }

    /* ---- audio ghost pads --------------------------------------------- */
    {
      GstPad *static_pad = gst_element_get_static_pad(self->bcst_aud_a52_parse,
                                                      "sink");
      self->aud_in_pad = (GstPad *)gst_ghost_pad_new("aud_sink", static_pad);
      gst_element_add_pad((GstElement *)bin, self->aud_in_pad);
      gst_object_unref((GstObject *)static_pad);

      static_pad = gst_element_get_static_pad(aud_tail, "src");
      self->aud_out_pad = (GstPad *)gst_ghost_pad_new("aud_src", static_pad);
      gst_element_add_pad((GstElement *)bin, self->aud_out_pad);
      gst_object_unref((GstObject *)static_pad);
    }
    return 1;
  }

missing_elements:
  g_printerr("TwcEsDecodeBin %s Error: %s\n", self->name,
             "Not all elements could be created.\n");
  return 0;

capsfilter_error:
  g_printerr("TwcEsDecodeBin %s Error: %s\n", self->name,
             "Elements could not be linked capsfilter.");
  return 0;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_es_decode_bin_get_type
 * ADDRESS  : 0x0045cdcc .. 0x0045ce4e   (IDA ea 0x45cdcc)
 * SOURCE   : TwcEsDecodeBin.c:12
 * SUMMARY  : G_DEFINE_TYPE accessor: register "TwcEsDecodeBin" under
 *            GObject (GType 80), class size 72, instance size 752.
 * ------------------------------------------------------------------------- */
GType twc_es_decode_bin_get_type(void)
{
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType v = g_type_register_static_simple(
        80, g_intern_static_string("TwcEsDecodeBin"),
        72, twc_es_decode_bin_class_intern_init,
        752, (GInstanceInitFunc)twc_es_decode_bin_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v);
  }
  return (GType)g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_es_decode_bin_new
 * ADDRESS  : 0x0045ce50 .. 0x0045cee2   (IDA ea 0x45ce50)
 * SOURCE   : TwcEsDecodeBin.c:19
 * SUMMARY  : g_object_new() of the type.  (DWARF return type is
 *            TwcBarAvBin* -- stale prototype; the object is a TwcEsDecodeBin.)
 * ------------------------------------------------------------------------- */
TwcEsDecodeBin *twc_es_decode_bin_new(void)
{
  return (TwcEsDecodeBin *)g_object_new(twc_es_decode_bin_get_type(), NULL);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_es_decode_bin_destroy
 * ADDRESS  : 0x0045cee4 .. 0x0045cee9   (IDA ea 0x45cee4)
 * SOURCE   : TwcEsDecodeBin.c:29
 * SUMMARY  : Unref the object (thunk to g_object_unref).
 * ------------------------------------------------------------------------- */
void twc_es_decode_bin_destroy(TwcEsDecodeBin *self)
{
  g_object_unref(self);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_es_decode_bin_open
 * ADDRESS  : 0x0045ceec .. 0x0045cef7   (IDA ea 0x45ceec)
 * SOURCE   : TwcEsDecodeBin.c:37
 * SUMMARY  : Dispatch the `open` virtual (class slot +68).
 * ------------------------------------------------------------------------- */
gboolean twc_es_decode_bin_open(TwcEsDecodeBin *self)
{
  return ((TwcEsDecodeBinClass *)G_OBJECT_GET_CLASS(self))->open(self);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_es_decode_bin_get_stats_ptr
 * ADDRESS  : 0x0045cef8 .. 0x0045cefe   (IDA ea 0x45cef8)
 * SOURCE   : TwcEsDecodeBin.c:45
 * SUMMARY  : Stats accessor; this build always returns a shared dummy slot
 *            (the TwcEsDecodeBinStatsIx enum has a single member).
 * ------------------------------------------------------------------------- */
guint32 *twc_es_decode_bin_get_stats_ptr(TwcEsDecodeBin *self,
                                         TwcEsDecodeBinStatsIx ix)
{
  return &dummy0_46145;
}
