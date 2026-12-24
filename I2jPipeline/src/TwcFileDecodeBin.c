/* ===========================================================================
 * TwcFileDecodeBin.c -- TS-file playback decode bin (filesrc -> tsdemux ->
 *                       TwcEsDecodeBin).
 *
 * Purpose in the pipeline
 * -----------------------
 * Plays a recorded MPEG transport stream through the same ES decode chain the
 * broadcast path uses (TwcEsDecodeBin: parser/decoder/film-mode/convert +
 * A/52 decode, caption and A/52-metadata capture).  The demux's dynamic pads
 * ("video<hexpid>", "audio<hexpid>") are parsed with
 * TwcDecodeBinPadTypeAndPidFromName and linked to the decode chain's
 * vid_in_pad/aud_in_pad, honoring the configured PIDs; the client callback
 * (TwcDecodeBinCb) reports video/audio linked (reason 0/1 with the PID) and
 * unlinked (reason 3) events.
 *
 * Key data structures
 * -------------------
 * TwcFileDecodeBin / TwcFileDecodeBinClass (include/TwcFileDecodeBin.h);
 * TwcEsDecodeBin (../I2jGstLib/TwcEsDecodeBin.h).
 *
 * GStreamer hooks
 * ---------------
 * Elements built: filesrc ("ts_file_src<sfx>": "location", "do-timestamp",
 * "blocksize" 1316 == 7 TS packets, "num-buffers"), queue
 * ("ts_file_queue<sfx>"), tsdemux ("ts_demux<sfx>", "program-number").
 * Signals consumed: tsdemux "pad-added"/"pad-removed".  Ghost pads out:
 * "vid_src", "aud_src" (from the ES chain's vid_out_pad/aud_out_pad).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcFileDecodeBin.c (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcFileDecodeBin.c (Hex-Rays 9.4 export)
 * Statics per DWARF (CU-only decls): decode_bin_cb, demux_new_pad_cb,
 * demux_remove_pad_cb, _open, and the class initializer
 * (twc_file_decode_bin_class_init, .c:419) which was inlined into
 * twc_file_decode_bin_class_intern_init (restored, INFER).  _TimestampTs
 * (decl ../I2jGstLib/TwcFileDecodeBin.c:254) was fully inlined and its body
 * is NOT recoverable from this export (declared below, unfilled).
 * VARIADIC g_object_set() tails and the second arguments of gst_pad_link()
 * were lost in the decompilation; reconstructions are marked INFER at each
 * site (the pad-link targets are the TwcEsDecodeBin input pads).  GObject
 * offset artifacts (object[15].qdata etc.) map to the named fields at the
 * same offsets.  Functions are __cdecl (dropped).
 * =========================================================================== */

#include <glib.h>
#include <gst/gst.h>
#include "TwcSys.h"   /* TwcSys_RemoveDeadThreads (TwcSys.h:35) */
#include "TwcFileDecodeBin.h"

/* Parent class + registered GType (G_DEFINE_TYPE; parent is G_TYPE_OBJECT,
 * type id 80 in the raw export). */
static gpointer twc_file_decode_bin_parent_class;
static volatile gsize g_define_type_id__volatile;  /* IDA: ..._46191 */

/* Dummy stats counter returned by twc_file_decode_bin_get_stats_ptr
 * (IDA data label dummy0_46209; the stats enum has no real slots). */
static guint32 dummy0;    /* IDA: dummy0_46209 */

/* CU-local declarations (DWARF decl lines). */
static void twc_file_decode_bin_class_intern_init(gpointer klass); /* .c:12 */
static void decode_bin_cb(unsigned char *client_ptr, int reason,
                          int p1);                                  /* .c:65 */
static void demux_new_pad_cb(GstElement *element, GstPad *pad,
                             gpointer data);                        /* .c:73 */
static void demux_remove_pad_cb(GstElement *element, GstPad *pad,
                                gpointer data);                     /* .c:177 */
static gboolean _TimestampTs(TwcFileDecodeBin *self);               /* .c:254 */
static gboolean _open(TwcFileDecodeBin *self);                      /* .c:270 */
static void twc_file_decode_bin_init(TwcFileDecodeBin *self);       /* .c:433 */
static void twc_file_decode_bin_class_init(TwcFileDecodeBinClass *klass); /* .c:419 */
static void twc_file_decode_bin_dispose(GObject *object);           /* .c:380 */
static void twc_file_decode_bin_finalize(GObject *object);          /* .c:405 */

#define TWC_FILE_DECODE_BIN(o) \
  (G_TYPE_CHECK_INSTANCE_CAST((o), twc_file_decode_bin_get_type(), \
                              TwcFileDecodeBin))
#define TWC_FILE_DECODE_BIN_GET_CLASS(o) \
  (G_TYPE_INSTANCE_GET_CLASS((o), twc_file_decode_bin_get_type(), \
                             TwcFileDecodeBinClass))

/* ---------------------------------------------------------------------------
 * decode_bin_cb  @ 0x45dd00 .. 0x45dd01
 * (src ../I2jGstLib/TwcFileDecodeBin.c:65)
 * Default client callback: empty.  (DWARF name; IDA label decode_bin_cb_0.)
 * Reason codes used by the callers below: 0 = video linked (p1 = PID),
 * 1 = audio linked (p1 = 0), 3 = ES unlinked (p1 = 0).
 * --------------------------------------------------------------------------- */
static void decode_bin_cb(unsigned char *client_ptr, int reason, int p1)
{
  ;
}

/* ---------------------------------------------------------------------------
 * twc_file_decode_bin_init  @ 0x45dd04 .. 0x45dd25
 * (src ../I2jGstLib/TwcFileDecodeBin.c:433)
 * Instance defaults: name "Unnamed", empty suffix (string recovered from the
 * binary at 0x4A3D8C), no-op client callback, traceFlags 1.
 * --------------------------------------------------------------------------- */
static void twc_file_decode_bin_init(TwcFileDecodeBin *self)
{
  self->name = "Unnamed";
  self->sfx = "";
  self->client_cb = decode_bin_cb;
  self->traceFlags = 1;
}

/* ---------------------------------------------------------------------------
 * twc_file_decode_bin_class_intern_init  @ 0x45dd28 .. 0x45dd67
 * (src ../I2jGstLib/TwcFileDecodeBin.c:12)
 * G_DEFINE_TYPE class-intern hook; runs the class initializer (inlined in the
 * binary, restored below).
 * --------------------------------------------------------------------------- */
static void twc_file_decode_bin_class_intern_init(gpointer klass)
{
  twc_file_decode_bin_parent_class = g_type_class_peek_parent(klass);
  twc_file_decode_bin_class_init((TwcFileDecodeBinClass *)klass);
}

/* ---------------------------------------------------------------------------
 * twc_file_decode_bin_class_init  (src ../I2jGstLib/TwcFileDecodeBin.c:419)
 * INFER: static class initializer, inlined into
 * twc_file_decode_bin_class_intern_init in the binary; body re-expanded from
 * that site: the "open" vfunc slot (+68) plus GObject dispose (+20) and
 * finalize (+24).
 * --------------------------------------------------------------------------- */
static void twc_file_decode_bin_class_init(TwcFileDecodeBinClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS(klass);

  klass->open = _open;                                   /* +68 */
  gobject_class->dispose = twc_file_decode_bin_dispose;  /* +20 */
  gobject_class->finalize = twc_file_decode_bin_finalize;/* +24 */
}

/* ---------------------------------------------------------------------------
 * twc_file_decode_bin_finalize  @ 0x45dd68 .. 0x45dd94
 * (src ../I2jGstLib/TwcFileDecodeBin.c:405)
 * Chain up the parent finalize and reap dead pipeline threads.
 * --------------------------------------------------------------------------- */
static void twc_file_decode_bin_finalize(GObject *object)
{
  G_OBJECT_CLASS(twc_file_decode_bin_parent_class)->finalize(object);
  TwcSys_RemoveDeadThreads();     /* ../I2jGstLib/TwcSys.c */
}

/* ---------------------------------------------------------------------------
 * twc_file_decode_bin_dispose  @ 0x45dd94 .. 0x45ddf6
 * (src ../I2jGstLib/TwcFileDecodeBin.c:380)
 * Release the decode chain (twc_es_decode_bin_destroy) and unref the bin,
 * then chain up.  (Raw field accesses are GObject-array artifacts; they map
 * to esDecodeBin at +188 and bin at +156.)
 * --------------------------------------------------------------------------- */
static void twc_file_decode_bin_dispose(GObject *object)
{
  TwcFileDecodeBin *self = (TwcFileDecodeBin *)object;

  if ( self->esDecodeBin != NULL )
  {
    twc_es_decode_bin_destroy(self->esDecodeBin);
    self->esDecodeBin = NULL;
  }
  if ( self->bin != NULL )
  {
    g_object_unref(self->bin);
    self->bin = NULL;
  }
  G_OBJECT_CLASS(twc_file_decode_bin_parent_class)->dispose(object);
}

/* ---------------------------------------------------------------------------
 * demux_remove_pad_cb  @ 0x45ddf8 .. 0x45df05
 * (src ../I2jGstLib/TwcFileDecodeBin.c:177)
 * tsdemux "pad-removed" handler: if the removed pad is the currently linked
 * video/audio ES, clear its PID and notify the client (reason 3).  (IDA
 * label demux_remove_pad_cb_0.)
 * --------------------------------------------------------------------------- */
static void demux_remove_pad_cb(GstElement *element, GstPad *pad, gpointer data)
{
  TwcFileDecodeBin *self = (TwcFileDecodeBin *)data;
  TwcDecodeBinPt padType = TwcDecodeBinPt_;
  int pid = -1;
  gchar *name = gst_object_get_name(pad);

  TwcDecodeBinPadTypeAndPidFromName(name, &padType, &pid);
  if ( (self->traceFlags & 1) != 0 )
    g_printerr("%s:  A pad %s was removed\n", self->name, name);
  if ( padType == TwcDecodeBinPt_Video )
  {
    if ( self->vidLinked != pid )
      goto out;
    if ( (self->traceFlags & 1) != 0 )
      g_printerr("%s:  Video unlinked\n", self->name);
    self->vidLinked = 0;
  }
  else if ( padType == TwcDecodeBinPt_Audio && self->audLinked == pid )
  {
    if ( (self->traceFlags & 1) != 0 )
      g_printerr("%s:  Audio unlinked\n", self->name);
    self->audLinked = 0;
  }
  else
    goto out;

  self->client_cb(self->client_ptr, 3, 0);
out:
  g_free(name);
}

/* ---------------------------------------------------------------------------
 * demux_new_pad_cb  @ 0x45df08 .. 0x45e160
 * (src ../I2jGstLib/TwcFileDecodeBin.c:73)
 * tsdemux "pad-added" handler: classify the pad by name; the first video and
 * (if bcstAudio) audio ES is linked into the decode chain's vid_in_pad /
 * aud_in_pad unless its PID conflicts with the configured one.  On success
 * the client is notified (reason 0 with the video PID / reason 1).
 * INFER: the second gst_pad_link() arguments were lost in the decompilation;
 * they are the TwcEsDecodeBin input pads ("Couldn't link ... to decoder
 * chain").  (IDA label demux_new_pad_cb_0.)
 * --------------------------------------------------------------------------- */
static void demux_new_pad_cb(GstElement *element, GstPad *pad, gpointer data)
{
  TwcFileDecodeBin *self = (TwcFileDecodeBin *)data;
  TwcDecodeBinPt padType = TwcDecodeBinPt_;
  int pid = -1;
  gchar *name = gst_object_get_name(pad);
  int plr;

  TwcDecodeBinPadTypeAndPidFromName(name, &padType, &pid);
  if ( (self->traceFlags & 1) != 0 )
  {
    GstCaps *caps = gst_pad_get_current_caps(pad);
    g_printerr("%s:  A new pad %s was created\n", self->name, name);
    if ( caps != NULL )
    {
      gchar *caps_str = gst_caps_to_string(caps);
      g_printerr("    Caps:  %s\n", caps_str);
      g_free(caps_str);
      gst_caps_unref(caps);          /* raw: gst_mini_object_unref */
    }
  }
  if ( padType == TwcDecodeBinPt_Video )
  {
    if ( self->vidLinked != 0 )
      goto out;
    if ( self->bcstInVidPid != 0 && self->bcstInVidPid != pid )
    {
      g_printerr("%s:  Ignoring video PID=%d, configured PID=%d\n",
                 self->name, pid, self->bcstInVidPid);
      goto out;
    }
    self->vidLinked = pid;
    plr = gst_pad_link(pad, self->esDecodeBin->vid_in_pad); /* INFER: 2nd arg */
    if ( plr != 0 )
      g_printerr("%s:  Couldn't link video to decoder chain, plr=%d\n",
                 self->name, plr);
    else
    {
      if ( (self->traceFlags & 1) != 0 )
        g_printerr("%s:  Video linked.  PID=%d\n", self->name, self->vidLinked);
      self->client_cb(self->client_ptr, 0, pid);
    }
  }
  else if ( padType == TwcDecodeBinPt_Audio
         && self->bcstAudio != 0
         && self->audLinked == 0 )
  {
    if ( self->bcstInAudPid != 0 && self->bcstInAudPid != pid )
    {
      g_printerr("%s:  Ignoring Audio PID=%d, configured PID=%d\n",
                 self->name, pid, self->bcstInAudPid);
      goto out;
    }
    plr = gst_pad_link(pad, self->esDecodeBin->aud_in_pad); /* INFER: 2nd arg */
    if ( plr != 0 )
      g_printerr("%s:  Couldn't link audio to decoder chain, plr=%d\n",
                 self->name, plr);
    else
    {
      self->audLinked = pid;
      if ( (self->traceFlags & 1) != 0 )
        g_printerr("%s:  Audio linked.  PID=%d\n", self->name, pid);
      self->client_cb(self->client_ptr, 1, 0);
    }
  }
out:
  g_free(name);
}

/* ---------------------------------------------------------------------------
 * _TimestampTs  (src ../I2jGstLib/TwcFileDecodeBin.c:254)
 * Static helper declared in DWARF but fully inlined in the binary; its body
 * cannot be recovered from this export (no standalone code).  Left unfilled.
 * INFER: from its name and position (just before _open) it decided/enabled
 * the "do-timestamp" mode of the filesrc.
 * --------------------------------------------------------------------------- */
static gboolean _TimestampTs(TwcFileDecodeBin *self);

/* ---------------------------------------------------------------------------
 * _open  @ 0x45e160 .. 0x45e5e0
 * (src ../I2jGstLib/TwcFileDecodeBin.c:270)
 * Class "open" vfunc: build filesrc -> queue -> tsdemux inside a new bin,
 * wire the pad-added/-removed handlers and configure + open the TwcEsDecodeBin
 * chain (22 config fields forwarded), then expose "vid_src" and (when
 * bcstAudio) "aud_src" ghost pads over the chain outputs.
 * INFER: variadic g_object_set() tails and the gst_bin_add_many() element
 * list were lost in the decompilation and are reconstructed (marked).
 * --------------------------------------------------------------------------- */
static gboolean _open(TwcFileDecodeBin *self)
{
  GstElement *bin;
  gchar *s;
  TwcEsDecodeBin *esdb;

  bin = gst_bin_new(self->name);
  self->bin = bin;
  g_object_ref_sink(bin);

  s = g_strdup_printf("%s%s", "ts_file_src", self->sfx);
  self->ts_file_src = gst_element_factory_make("filesrc", s);
  g_free(s);
  s = g_strdup_printf("%s%s", "ts_file_queue", self->sfx);
  self->ts_file_queue = gst_element_factory_make("queue", s);
  g_free(s);

  g_assert(self->ts_file_src != NULL);           /* raw line 284 */
  {
    /* do-timestamp = table at .rdata 0x4ad254 indexed by `use` ({0,1,0,0}:
     * only use == 1 timestamps), 0x45fb52 (jr615) */
    static const gboolean do_ts_by_use[4] = { 0, 1, 0, 0 };
    g_object_set(self->ts_file_src,
                 "location", self->filePath,
                 "do-timestamp", do_ts_by_use[self->use],
                 NULL);
  }
  if ( self->fileEosSecs != 0 )
    g_object_set(self->ts_file_src,
                 "blocksize", 1316,              /* 7 * 188-byte TS packets */
                 /* secs at 6.75 MB/s in 1316-byte buffers: imul 6750000,
                  * ___divdi3 by 1316 (0x45fe58, jr615) */
                 "num-buffers",
                 (gint)(((gint64)self->fileEosSecs * 6750000) / 1316),
                 NULL);

  gst_bin_add_many(GST_BIN(bin), self->ts_file_src, self->ts_file_queue,
                   NULL);                        /* INFER: tail restored */
  if ( gst_element_link(self->ts_file_src, self->ts_file_queue) == 0 )
  {
    g_printerr("TwcFileDecodeBin %s Error: %s\n", self->name,
               "Elements could not be linked(file..queue).");
    return 0;
  }

  s = g_strdup_printf("%s%s", "ts_demux", self->sfx);
  self->ts_demux = gst_element_factory_make("tsdemux", s);
  g_free(s);
  g_assert(self->ts_demux != NULL);              /* raw line 312 */
  g_object_set(self->ts_demux, "program-number", self->bcstPgm, NULL);
  self->ts_demux_pad_added_cb_id =
      g_signal_connect_data(self->ts_demux, "pad-added",
                            (GCallback)demux_new_pad_cb, self, NULL,
                            (GConnectFlags)0);
  self->ts_demux_pad_removed_cb_id =
      g_signal_connect_data(self->ts_demux, "pad-removed",
                            (GCallback)demux_remove_pad_cb, self, NULL,
                            (GConnectFlags)0);
  gst_bin_add(GST_BIN(bin), self->ts_demux);
  if ( gst_element_link(self->ts_file_queue, self->ts_demux) == 0 )
  {
    g_printerr("TwcFileDecodeBin %s Error: %s\n", self->name,
               "Elements could not be linked(queue..demux).");
    return 0;
  }

  /* configure and open the ES decode chain */
  esdb = self->esDecodeBin;
  esdb->name = "EsDecodeBin";
  esdb->sfx = self->sfx;
  esdb->client_ix = self->client_ix;
  esdb->frame_width = self->frame_width;
  esdb->frame_height = self->frame_height;
  esdb->aspectNum = self->aspectNum;
  esdb->aspectDen = self->aspectDen;
  esdb->opts = self->opts;
  esdb->use = self->use;
  esdb->useFilmMode = self->useFilmMode;
  esdb->videoScaleOpt = self->videoScaleOpt;
  esdb->useVideoBox = self->useVideoBox;
  esdb->bcstAudio = self->bcstAudio;
  esdb->downMixOpt = self->downMixOpt;
  esdb->h264 = self->h264;
  esdb->vid_out_caps = self->vid_out_caps;
  esdb->aud_out_caps = self->aud_out_caps;
  esdb->dropVid = self->dropVid;
  esdb->dropAud = self->dropAud;
  esdb->ccQueue = self->ccQueue;
  esdb->a52MdQueue = self->a52MdQueue;
  esdb->useOverlay = self->useOverlay;
  esdb->out_queue_min_delay = self->out_queue_min_delay;
  esdb->postScaleOpt = self->postScaleOpt;
  twc_es_decode_bin_open(esdb);
  gst_bin_add(bin, esdb->bin);

  self->vid_out_pad = gst_ghost_pad_new("vid_src", esdb->vid_out_pad);
  gst_element_add_pad(bin, self->vid_out_pad);
  if ( esdb->bcstAudio != 0 )
  {
    self->aud_out_pad = gst_ghost_pad_new("aud_src", esdb->aud_out_pad);
    gst_element_add_pad(bin, self->aud_out_pad);
  }
  return 1;
}

/* ---------------------------------------------------------------------------
 * twc_file_decode_bin_get_type  @ 0x45e5e0 .. 0x45e662
 * (src ../I2jGstLib/TwcFileDecodeBin.c:12)
 * G_DEFINE_TYPE expansion: TwcFileDecodeBin derives from G_TYPE_OBJECT
 * (class size 72, instance size 200).
 * --------------------------------------------------------------------------- */
GType twc_file_decode_bin_get_type(void)
{
  if ( g_once_init_enter(&g_define_type_id__volatile) )
  {
    GType id;
    id = g_type_register_static_simple(
        80 /* G_TYPE_OBJECT */,
        g_intern_static_string("TwcFileDecodeBin"),
        sizeof(TwcFileDecodeBinClass), twc_file_decode_bin_class_intern_init,
        sizeof(TwcFileDecodeBin), twc_file_decode_bin_init,
        0 /* GTypeFlags */);
    g_once_init_leave(&g_define_type_id__volatile, id);
  }
  return g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * twc_file_decode_bin_new  @ 0x45e664 .. 0x45e70d
 * (src ../I2jGstLib/TwcFileDecodeBin.c:19)
 * Create the object and its (still closed) TwcEsDecodeBin chain.  (Raw
 * prototype says TwcBarAvBin * -- decompiler type artifact.)
 * --------------------------------------------------------------------------- */
TwcFileDecodeBin *twc_file_decode_bin_new(void)
{
  TwcFileDecodeBin *self;

  self = g_object_new(twc_file_decode_bin_get_type(), NULL);
  self->esDecodeBin = twc_es_decode_bin_new();
  return self;
}

/* ---------------------------------------------------------------------------
 * twc_file_decode_bin_destroy  @ 0x45e710 .. 0x45e715
 * (src ../I2jGstLib/TwcFileDecodeBin.c:30)
 * Thin unref wrapper ("attributes: thunk" in the raw export).
 * --------------------------------------------------------------------------- */
void twc_file_decode_bin_destroy(TwcFileDecodeBin *self)
{
  g_object_unref(self);
}

/* ---------------------------------------------------------------------------
 * twc_file_decode_bin_open  @ 0x45e718 .. 0x45e723
 * (src ../I2jGstLib/TwcFileDecodeBin.c:38)
 * Invoke the class's "open" vfunc (slot +68).
 * --------------------------------------------------------------------------- */
gboolean twc_file_decode_bin_open(TwcFileDecodeBin *self)
{
  return TWC_FILE_DECODE_BIN_GET_CLASS(self)->open(self);
}

/* ---------------------------------------------------------------------------
 * twc_file_decode_bin_get_stats_ptr  @ 0x45e724 .. 0x45e72a
 * (src ../I2jGstLib/TwcFileDecodeBin.c:46)
 * Stats accessor: returns a shared dummy counter (the stats enum has no real
 * slots in DWARF).
 * --------------------------------------------------------------------------- */
guint32 *twc_file_decode_bin_get_stats_ptr(TwcFileDecodeBin *self,
                                           TwcFileDecodeBinStatsIx ix)
{
  return &dummy0;
}
