/* ===========================================================================
 * TwcFilmMode.c - "twcfilmmode" / "FilmMode": 24 fps -> 30 fps telecine filter
 *              (TWC IntelliStar 2 HD I2 Pipeline, I2jGstLib).  Author string:
 *              "Michael Rubinstein <mrubinstein@weather.com>".
 *
 * ELEMENT INVENTORY (from twc_film_mode_class_intern_init / install)
 *   Element name : "twcfilmmode" (gst_element_register, rank 0; also
 *                  gst_plugin_register_static "twcfilmmode" v0.0.1, LGPL,
 *                  "Twc", http://weather.com/)
 *   GType name   : "TwcFilmMode" (parent gst_element_get_type(); class 248 B,
 *                  instance 1232 B)
 *   Klass        : "Filter/Effect/Video/FilmMode"
 *   Description  : "Converts 24 fps to 30 fps using tff and rff"
 *   Properties   : "silent"       boolean, default TRUE,  G_PARAM_READWRITE
 *                  "in-frames"    int [0..G_MAXINT], default 0, READABLE
 *                                 (input frame count, trc_in.frames)
 *                  "out-frames"   int [0..G_MAXINT], default 0, READABLE
 *                                 (output frame count, trc_out.frames)
 *   Pads         : static sink "sink" (sink_factory) / static src "src"
 *                  (src_factory)   [templates live in .rdata]
 *   Debug class  : "twcfilmmode" ("Converts Video with 24 fps content into
 *                  30 fps")
 *
 * How it works (from twc_film_mode_chain / _copy_field / _push_buf)
 *   Each input buffer carries GST_VIDEO_BUFFER_FLAG_TFF (0x200000) / _RFF
 *   (0x400000) in mini_object.flags.  The chain() function tracks an rff
 *   cadence ("film_mode" hold counters) and duplicates or drops whole frames
 *   from the two-frame scratch set (vf1 = input, vf2 = work buffer from the
 *   "FilmModePool" buffer pool) to turn 24 fps cadence into 30 fps output.
 *   twc_film_mode_copy_field() copies one interlace field of every plane
 *   (2*stride stepping); copy/CPU wall time is accumulated and logged every
 *   30 output frames as "CPU: %d (%d in copies) us/frame, last copy %d".
 *
 * Key data structures (DWARF, include_raw/hd/types_twc.h:1647)
 *   TwcFilmMode (1232 B): GstElement + sinkpad/srcpad + GstVideoInfo vinfo +
 *     frames vf1/vf2 (in_frame/wk_frame) + bufferPool + timestamps +
 *     TwcFilmModeTraceData trc_in/trc_out (tff, rff, pts, dur, last_pts,
 *     frames, name) + film-mode state + perf counters.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcFilmMode.c / TwcFilmMode.h
 * Refined from: decomp_raw/hd/TwcFilmMode.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <string.h>  /* memcpy/memset */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include <gst/video/video.h> /* GstVideoInfo/GstVideoFrame */
#include "TwcFilmMode.h"     /* reconstructed companion header (types) */

static gpointer twc_film_mode_parent_class;   /* raw: parent_class */
static GType twc_film_mode_type_id;           /* raw: g_define_type_id__volatile_16526 */
static GstDebugCategory *twc_film_mode_debug;
static GstClock *sysClock;                    /* cached system clock */
/* src_factory (TwcFilmMode.c:58, .data 0x48d120) */
static GstStaticPadTemplate src_factory = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-raw, format = (string) I420, width = (int) [ 16, 4096 ], height = (int) [ 16, 4096 ]"));
/* sink_factory (TwcFilmMode.c:48, .data 0x48d0e0) */
static GstStaticPadTemplate sink_factory = GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-raw, format = (string) I420, width = (int) [ 16, 4096 ], height = (int) [ 16, 4096 ]"));

void twc_film_mode_init(TwcFilmMode *self);
void trc(TwcFilmMode *self, TwcFilmModeTraceData *td, GstBuffer *buf); /* DWARF name _trc */
void twc_film_mode_setup_buffer_pool(TwcFilmMode *self, gsize buf_size);
void twc_film_mode_class_intern_init(gpointer klass);
void twc_film_mode_copy_field(TwcFilmMode *self, GstVideoFrame *d_frame, GstVideoFrame *s_frame, int field);
int twc_film_mode_push_buf(TwcFilmMode *self, GstBuffer *buf);
gboolean filmmode_init(GstPlugin *filmmode);
gboolean twc_film_mode_sink_event(GstPad *pad, GstObject *parent, GstEvent *event);
GstStateChangeReturn twc_film_mode_change_state(GstElement *element, GstStateChange transition);
void twc_film_mode_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec);
void twc_film_mode_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec);
GstFlowReturn twc_film_mode_chain(GstPad *pad, GstObject *parent, GstBuffer *buf);
GType twc_film_mode_get_type(void);
void twc_film_mode_install(void);



/* ===========================================================================
 * FUNCTION : twc_film_mode_init
 * ADDRESS  : 0x004085f0 .. 0x00408726   (IDA ea 0x4085f0)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:131   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x29eee
 * STATUS   : ok (hexrays)
 * SUMMARY  : Instance init: build sink/src pads from the static templates (event + chain funcs on sinkpad), set vf1/vf2 frame slots, trace names "in"/"out", silent = FALSE.
 * ========================================================================= */
void __cdecl twc_film_mode_init(TwcFilmMode *self)
{
  GstPad *sinkpad; // esi
  int type; // eax
  int v3; // eax
  GstPad *v4; // esi
  int v5; // eax
  int v6; // eax

  self->sinkpad = (GstPad *)gst_pad_new_from_static_template(&sink_factory, "sink");
  GST_DEBUG_REGISTER_FUNCPTR(twc_film_mode_sink_event);
  gst_pad_set_event_function_full(self->sinkpad, twc_film_mode_sink_event, 0, 0);
  GST_DEBUG_REGISTER_FUNCPTR(twc_film_mode_chain);
  gst_pad_set_chain_function_full(self->sinkpad, twc_film_mode_chain, 0, 0);
  sinkpad = self->sinkpad;
  type = gst_element_get_type();
  v3 = g_type_check_instance_cast(self, type);
  gst_element_add_pad(v3, sinkpad);
  v4 = (GstPad *)gst_pad_new_from_static_template(&src_factory, "src");
  self->srcpad = v4;
  v4->object.flags |= 0x1000u;
  v5 = gst_element_get_type();
  v6 = g_type_check_instance_cast(self, v5);
  gst_element_add_pad(v6, v4);
  self->in_frame = &self->vf1;
  self->wk_frame = &self->vf2;
  self->trc_in.name = "in";
  self->trc_out.name = "out                           ";
  self->silent = 0;
}

/* ===========================================================================
 * FUNCTION : _trc
 * ADDRESS  : 0x00408728 .. 0x0040890a   (IDA ea 0x408728)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:419   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2a057
 * STATUS   : ok (hexrays)
 * SUMMARY  : Trace one buffer into a TwcFilmModeTraceData (tff/rff from buffer flags, pts/dur, frame count); log "Delta=%d" when output pts gaps fall outside 15..45 ms and a per-frame ff/rff/dur/ptsd line at GST_LOG level.
 * ========================================================================= */
/* pts gap check (raw): (pts - td->last_pts)/1e6 - 15 outside 0..30 ms =>
 * warn "Delta=%d" (only for the OUT trace).  v13/v11/v12 are Hex-Rays
 * remnants of the 64-bit subtract; kept. */
void trc(TwcFilmMode *self, TwcFilmModeTraceData *td, GstBuffer *buf)
{
  guint64 pts;
  gint64 delta_ms;

  td->tff = GST_BUFFER_FLAG_IS_SET (buf, GST_VIDEO_BUFFER_FLAG_TFF);   /* flags & 0x200000 */
  td->rff = GST_BUFFER_FLAG_IS_SET (buf, GST_VIDEO_BUFFER_FLAG_RFF);   /* flags & 0x400000 */
  pts = buf->pts;
  td->pts = pts;
  td->dur = buf->duration;
  td->frames++;
  if ( td->frames > 1 && td == &self->trc_out )
  {
    /* 0x408789: unsigned (delta_ms - 15) > 30, i.e. delta outside 15..45 ms */
    delta_ms = (gint64)((pts - self->trc_out.last_pts) / 1000000);
    if ( (unsigned int)((guint32)delta_ms - 15) > 30 && GST_LEVEL_INFO <= _gst_debug_min )
      gst_debug_log(twc_film_mode_debug, GST_LEVEL_INFO, "TwcFilmMode.c", "_trc", 433, NULL,
                    "Delta=%d", (guint32)delta_ms);
  }
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    /* "Y"/"N" and "T"/"B": merged literals at .rdata 0x4904E7/0x4904E9 and
     * 0x4904EB/0x4904ED (off_4904E7, off_4904EB in the raw export) */
    gst_debug_log(twc_film_mode_debug, GST_LEVEL_DEBUG, "TwcFilmMode.c", "_trc", 442, NULL,
                  "%s  ff=%s, rff=%s, dur=%d, ptsd=%d",
                  td->name,
                  td->tff ? "T" : "B",
                  td->rff ? "Y" : "N",
                  (unsigned int)(td->dur / 1000000),
                  (unsigned int)((pts - td->last_pts) / 1000000));
  td->last_pts = pts;
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_setup_buffer_pool
 * ADDRESS  : 0x0040890c .. 0x004089ea   (IDA ea 0x40890c)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:248   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2a215
 * STATUS   : ok (hexrays)
 * SUMMARY  : Create and configure the "FilmModePool" output buffer pool (pool params = current srcpad caps + buf_size, default allocator).
 * ========================================================================= */
void twc_film_mode_setup_buffer_pool(TwcFilmMode *self, gsize buf_size)
{
  GstBufferPool *v4; // eax
  int config; // esi
  int current_caps; // edi
  guint32 aprms[15]; // [esp+20h] [ebp-3Ch] BYREF

  v4 = (GstBufferPool *)gst_buffer_pool_new();
  self->bufferPool = v4;
  gst_object_set_name(v4, "FilmModePool");
  config = gst_buffer_pool_get_config(self->bufferPool);
  current_caps = gst_pad_get_current_caps(self->srcpad);
  gst_buffer_pool_config_set_params(config, current_caps, buf_size, 1, 0);
  gst_mini_object_unref(current_caps);
  gst_allocation_params_init(aprms);
  aprms[1] = 15;
  aprms[2] = 0;
  aprms[3] = 0;
  aprms[0] = 0;
  gst_buffer_pool_config_set_allocator(config, 0, aprms);
  gst_buffer_pool_set_config(self->bufferPool, config);
  gst_buffer_pool_set_active(self->bufferPool, TRUE);   /* 0x4089cc */
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_class_intern_init
 * ADDRESS  : 0x004089ec .. 0x00408b6a   (IDA ea 0x4089ec)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:72   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2a3b9
 * STATUS   : ok (hexrays)
 * SUMMARY  : Class init: set_property/get_property, install "silent"/"in-frames"/"out-frames", change_state vfunc, element metadata + pad templates, ref the pad GType.
 * ========================================================================= */
void __cdecl twc_film_mode_class_intern_init(gpointer klass)
{
  int v1; // eax
  int v2; // eax
  int v3; // eax
  int v4; // eax
  int v5; // eax

  twc_film_mode_parent_class = (gpointer)g_type_class_peek_parent(klass);
  *((guint32 *)klass + 3) = twc_film_mode_set_property;
  *((guint32 *)klass + 4) = twc_film_mode_get_property;
  v1 = g_param_spec_boolean("silent", "Silent", "Produce verbose output ?", 1, 3);
  g_object_class_install_property(klass, 1, v1);
  v2 = g_param_spec_int("in-frames", "in-frames", "N of input frames", 0, 0x7FFFFFFF, 0, 1);
  g_object_class_install_property(klass, 2, v2);
  v3 = g_param_spec_int("out-frames", "out-frames", "N of output frames", 0, 0x7FFFFFFF, 0, 1);
  g_object_class_install_property(klass, 3, v3);
  GST_DEBUG_REGISTER_FUNCPTR(twc_film_mode_change_state);
  *((guint32 *)klass + 35) = twc_film_mode_change_state;
  gst_element_class_set_static_metadata(
    klass,
    "FilmMode",
    "Filter/Effect/Video/FilmMode",
    "Converts 24 fps to 30 fps using tff and rff",
    "Michael Rubinstein <mrubinstein@weather.com>");
  v4 = gst_static_pad_template_get(&src_factory);
  gst_element_class_add_pad_template(klass, v4);
  v5 = gst_static_pad_template_get(&sink_factory);
  gst_element_class_add_pad_template(klass, v5);
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_copy_field
 * ADDRESS  : 0x00408b6c .. 0x00408d15   (IDA ea 0x408b6c)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:450   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2a62a
 * STATUS   : ok (hexrays)
 * SUMMARY  : Copy one interlace field (field 0/1) of every plane from s_frame into d_frame (2*stride row stepping; U/V subsampled widths), timing the copy into last_copy_ticks/copy_ticks.
 * ========================================================================= */
void twc_film_mode_copy_field(
        TwcFilmMode *self,
        GstVideoFrame *d_frame,
        GstVideoFrame *s_frame,
        int field)
{
  GstClock *v4; // eax
  gint height; // ebp
  gint v6; // ecx
  gint v7; // ebx
  char *v8; // edx
  char *v9; // eax
  gint v10; // ebx
  gint v11; // ebx
  gint v12; // esi
  char *v13; // edx
  char *v14; // eax
  gint i; // ebx
  gint v16; // ebx
  gint v17; // ecx
  char *v18; // edx
  char *v19; // eax
  gint j; // ebx
  GstClock *v21; // eax
  GstClockTimeDiff v22; // rax
  gint width; // [esp+10h] [ebp-3Ch]
  unsigned int v24; // [esp+10h] [ebp-3Ch]
  int s_stride; // [esp+14h] [ebp-38h]
  int d_stride; // [esp+18h] [ebp-34h]
  int d_stridea; // [esp+18h] [ebp-34h]
  long long time; // [esp+28h] [ebp-24h]

  v4 = sysClock;
  if ( sysClock == NULL )
  {
    v4 = (GstClock *)gst_system_clock_obtain();
    sysClock = v4;
  }
  time = gst_clock_get_time(v4);
  height = s_frame->info.height;
  width = s_frame->info.width;
  v6 = s_frame->info.stride[0];
  v7 = d_frame->info.stride[0];
  v8 = (char *)s_frame->data[0] + v6 * field;
  v9 = (char *)d_frame->data[0] + v7 * field;
  d_stride = 2 * v7;
  v10 = 0;
  if ( height > 0 )
  {
    do
    {
      memcpy(v9, v8, width);
      v8 += 2 * v6;
      v9 += d_stride;
      v10 += 2;
    }
    while ( height > v10 );
    v11 = s_frame->info.stride[1];
    v12 = d_frame->info.stride[1];
    v13 = (char *)s_frame->data[1] + v11 * field;
    v14 = (char *)d_frame->data[1] + v12 * field;
    v24 = width / 2;
    d_stridea = 2 * v11;
    for ( i = 0; i < height; i += 4 )
    {
      memcpy(v14, v13, v24);
      v13 += d_stridea;
      v14 += 2 * v12;
    }
    v16 = s_frame->info.stride[2];
    v17 = d_frame->info.stride[2];
    v18 = (char *)s_frame->data[2] + v16 * field;
    v19 = (char *)d_frame->data[2] + v17 * field;
    s_stride = 2 * v16;
    for ( j = 0; j < height; j += 4 )
    {
      memcpy(v19, v18, v24);
      v18 += s_stride;
      v19 += 2 * v17;
    }
  }
  v21 = sysClock;
  if ( sysClock == NULL )
  {
    v21 = (GstClock *)gst_system_clock_obtain();
    sysClock = v21;
  }
  v22 = gst_clock_get_time(v21) - time;
  self->last_copy_ticks = v22;
  self->copy_ticks += v22;
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_push_buf
 * ADDRESS  : 0x00408d18 .. 0x00408df8   (IDA ea 0x408d18)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:533   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2a77d
 * STATUS   : ok (hexrays)
 * SUMMARY  : Stamp an output buffer (flags = in_buf_flags with TFF|RFF forced on, pts/duration from self), account CPU ticks, trace it on trc_out and gst_pad_push it downstream; returns the flow result.
 * ========================================================================= */
int twc_film_mode_push_buf(TwcFilmMode *self, GstBuffer *buf)
{
  int pts_high; // edi
  int dur_high; // edi
  unsigned int cpu_ticks; // esi
  unsigned int cpu_ticks_high; // edi
  GstClock *v8; // eax
  int v9; // ebx
  GstClock *v10; // eax

  buf->mini_object.flags = self->in_buf_flags & 0xFF0FFFFF | 0x300000;
  pts_high = ((guint32)(((guint64)(self->pts)) >> 32));
  buf->pts = ((guint64)(guint32)(pts_high) << 32) | (guint32)(self->pts);
  dur_high = ((guint32)(((guint64)(self->dur)) >> 32));
  buf->duration = ((guint64)(guint32)(dur_high) << 32) | (guint32)(self->dur);
  cpu_ticks = self->cpu_ticks;
  cpu_ticks_high = ((guint32)(((guint64)(self->cpu_ticks)) >> 32));
  v8 = sysClock;
  if ( sysClock == NULL )
  {
    v8 = (GstClock *)gst_system_clock_obtain();
    sysClock = v8;
  }
  self->cpu_ticks = gst_clock_get_time(v8) + (((guint64)(cpu_ticks_high) << 32) | (guint32)(cpu_ticks)) - self->cpu_stamp;
  trc(self, &self->trc_out, buf);
  v9 = gst_pad_push(self->srcpad, buf);
  v10 = sysClock;
  if ( sysClock == NULL )
  {
    v10 = (GstClock *)gst_system_clock_obtain();
    sysClock = v10;
  }
  self->cpu_stamp = gst_clock_get_time(v10);
  return v9;
}

/* ===========================================================================
 * FUNCTION : filmmode_init
 * ADDRESS  : 0x00408df8 .. 0x00408ed0   (IDA ea 0x408df8)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:749   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2a8d7
 * STATUS   : ok (hexrays)
 * SUMMARY  : Plugin init: create the "twcfilmmode" debug category and register the "twcfilmmode" element (rank NONE).
 * ========================================================================= */
gboolean __cdecl filmmode_init(GstPlugin *filmmode)
{
  int v2; // ebx
  int type; // eax
  int v4; // eax

  if ( twc_film_mode_debug == NULL )
    twc_film_mode_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                "twcfilmmode",
                                                0,
                                                "Converts Video with 24 fps content into 30 fps");
  if ( g_atomic_pointer_get(&twc_film_mode_type_id) == 0
    && g_once_init_enter(&twc_film_mode_type_id) != 0 )
  {
    v2 = g_intern_static_string("TwcFilmMode");
    type = gst_element_get_type();
    v4 = g_type_register_static_simple(type, v2, 248, twc_film_mode_class_intern_init, 1232, twc_film_mode_init, 0);
    g_once_init_leave(&twc_film_mode_type_id, v4);
  }
  return gst_element_register(filmmode, "twcfilmmode", 0, twc_film_mode_type_id);
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_sink_event
 * ADDRESS  : 0x00408ed0 .. 0x00409148   (IDA ea 0x408ed0)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:369   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2ab6c
 * STATUS   : ok (hexrays)
 * SUMMARY  : Sink event handler: CAPS -> GstVideoInfo from caps, normalize to 1 view (and format 10 -> 8/9 fixup), forward fixed caps to srcpad (gst_pad_set_caps idiom); EOS -> set eos flag and forward; anything else defaults.
 * ========================================================================= */
gboolean __cdecl twc_film_mode_sink_event(GstPad *pad, GstObject *parent, GstEvent *event)
{
  guint32 *v3; // ebp
  GstEventType v4; // eax
  int v6; // esi
  guint32 *v7; // edi
  int v8; // eax
  int v9; // eax
  gboolean v10; // eax
  int v11; // eax
  int v12; // edi
  int type; // eax
  int v14; // eax
  int v15; // [esp+2Ch] [ebp-A0h]
  gboolean v16; // [esp+2Ch] [ebp-A0h]
  GstCaps *caps; // [esp+3Ch] [ebp-90h] BYREF
  guint32 v18[35]; // [esp+40h] [ebp-8Ch] BYREF

  if ( g_atomic_pointer_get(&twc_film_mode_type_id) == 0
    && g_once_init_enter(&twc_film_mode_type_id) != 0 )
  {
    v12 = g_intern_static_string("TwcFilmMode");
    type = gst_element_get_type();
    v14 = g_type_register_static_simple(type, v12, 248, twc_film_mode_class_intern_init, 1232, twc_film_mode_init, 0);
    g_once_init_leave(&twc_film_mode_type_id, v14);
  }
  v3 = (guint32 *)g_type_check_instance_cast(parent, twc_film_mode_type_id);
  v4 = event->type;
  if ( v4 == GST_EVENT_CAPS )
  {
    gst_event_parse_caps(event, &caps);
    if ( gst_video_info_from_caps(v3 + 48, caps) != 0 )
    {
      memcpy(v18, v3 + 48, 0x70u);
      v18[1] = 1;
      if ( v18[12] == 10 )
      {
        v18[12] = 8;
        v18[13] = 9;
      }
      v6 = gst_video_info_to_caps(v18);
      v7 = (guint32 *)v3[47];
      v8 = gst_pad_get_type();
      if ( v7 != NULL && (*v7 != 0 && v8 == *(guint32 *)*v7 || g_type_check_instance_is_a(v7, v8) != 0) )
      {
        if ( v6 != 0 && gst_caps_is_fixed(v6) != 0 )
        {
          v11 = gst_event_new_caps(v6);
          if ( v7[18] == 1 )
            v9 = gst_pad_push_event(v7, v11);
          else
            v9 = gst_pad_send_event(v7, v11);
        }
        else
        {
          g_return_if_fail_warning(0, "gst_pad_set_caps", "caps != NULL && gst_caps_is_fixed (caps)");
          v9 = 0;
        }
      }
      else
      {
        g_return_if_fail_warning(0, "gst_pad_set_caps", "GST_IS_PAD (pad)");
        v9 = 0;
      }
      v15 = v9;
      gst_mini_object_unref(v6);
      v10 = v15;
    }
    else
    {
      g_printerr("failed to get vinfo\n");
      v10 = 0;
    }
    v16 = v10;
    gst_mini_object_unref(event);
    return v16;
  }
  else if ( v4 == GST_EVENT_EOS )
  {
    v3[76] = 1;
    return gst_pad_push_event(v3[47], event);
  }
  else
  {
    return gst_pad_event_default(pad, parent, event);
  }
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_change_state
 * ADDRESS  : 0x00409148 .. 0x00409260   (IDA ea 0x409148)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:155   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2af8c
 * STATUS   : ok (hexrays)
 * SUMMARY  : State change: chain up; on READY->NULL deactivate and unref the buffer pool.
 * ========================================================================= */
GstStateChangeReturn __cdecl twc_film_mode_change_state(GstElement *element, GstStateChange transition)
{
  int v2; // edi
  int v3; // eax
  int v4; // eax
  GstStateChangeReturn v5; // ebx
  int v7; // eax
  int v8; // edi
  int type; // eax
  int v10; // eax

  if ( g_atomic_pointer_get(&twc_film_mode_type_id) == 0
    && g_once_init_enter(&twc_film_mode_type_id) != 0 )
  {
    v8 = g_intern_static_string("TwcFilmMode");
    type = gst_element_get_type();
    v10 = g_type_register_static_simple(type, v8, 248, twc_film_mode_class_intern_init, 1232, twc_film_mode_init, 0);
    g_once_init_leave(&twc_film_mode_type_id, v10);
  }
  v2 = g_type_check_instance_cast(element, twc_film_mode_type_id);
  v3 = gst_element_get_type();
  v4 = g_type_check_class_cast(twc_film_mode_parent_class, v3);
  v5 = (*(int (__cdecl **)(GstElement *, GstStateChange))(v4 + 140))(element, transition);
  if ( v5 == GST_STATE_CHANGE_FAILURE )
    return v5;
  if ( transition != GST_STATE_CHANGE_READY_TO_NULL )
    return v5;
  v7 = *(guint32 *)(v2 + 312);
  if ( v7 == 0 )
    return v5;
  gst_buffer_pool_set_active((GstBufferPool *)v7, FALSE);   /* 0x4091be */
  gst_object_unref(*(GstBufferPool **)(v2 + 312));
  *(guint32 *)(v2 + 312) = 0;
  return v5;
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_get_property
 * ADDRESS  : 0x00409260 .. 0x004093ce   (IDA ea 0x409260)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:220   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2b150
 * STATUS   : ok (hexrays)
 * SUMMARY  : Get "in-frames" (trc_in.frames), "out-frames" (trc_out.frames), "silent"; G_TYPE_CHECK fallthrough warning otherwise.
 * ========================================================================= */
void __cdecl twc_film_mode_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
  guint32 *v4; // eax
  const char *v5; // esi
  const char *v6; // eax
  guint v7; // eax
  int type; // eax
  int v9; // eax
  int v10; // [esp+3Ch] [ebp-20h]

  if ( g_atomic_pointer_get(&twc_film_mode_type_id) == 0
    && g_once_init_enter(&twc_film_mode_type_id) != 0 )
  {
    v10 = g_intern_static_string("TwcFilmMode");
    type = gst_element_get_type();
    v9 = g_type_register_static_simple(type, v10, 248, twc_film_mode_class_intern_init, 1232, twc_film_mode_init, 0);
    g_once_init_leave(&twc_film_mode_type_id, v9);
  }
  v4 = (guint32 *)g_type_check_instance_cast(object, twc_film_mode_type_id);
  switch ( prop_id )
  {
    case 2u:
      v7 = v4[278];
      goto LABEL_8;
    case 3u:
      v7 = v4[288];
LABEL_8:
      g_value_set_int(value, v7);   /* tail call 0x409334.. */
      return;
    case 1u:
      g_value_set_boolean(value, v4[290]);   /* tail call 0x40932d */
      break;
    default:
      v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
        "../I2jGstLib/TwcFilmMode.c:236",
        "property",
        prop_id,
        pspec->name,
        v6,
        v5);
      break;
  }
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_set_property
 * ADDRESS  : 0x004093d0 .. 0x004094fc   (IDA ea 0x4093d0)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:201   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2b359
 * STATUS   : ok (hexrays)
 * SUMMARY  : Set "silent" (the only writable property); G_TYPE_CHECK fallthrough warning otherwise.
 * ========================================================================= */
void __cdecl twc_film_mode_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
  int v4; // ebp
  const char *v5; // ebx
  const char *v6; // eax
  int v7; // ebp
  int type; // eax
  int v9; // eax

  if ( g_atomic_pointer_get(&twc_film_mode_type_id) == 0
    && g_once_init_enter(&twc_film_mode_type_id) != 0 )
  {
    v7 = g_intern_static_string("TwcFilmMode");
    type = gst_element_get_type();
    v9 = g_type_register_static_simple(type, v7, 248, twc_film_mode_class_intern_init, 1232, twc_film_mode_init, 0);
    g_once_init_leave(&twc_film_mode_type_id, v9);
  }
  v4 = g_type_check_instance_cast(object, twc_film_mode_type_id);
  if ( prop_id == 1 )
  {
    *(guint32 *)(v4 + 1160) = g_value_get_boolean(value);
  }
  else
  {
    v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
    v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
    g_log(
      0,
      16,
      "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
      "../I2jGstLib/TwcFilmMode.c:211",
      "property",
      prop_id,
      pspec->name,
      v6,
      v5);
  }
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_chain
 * ADDRESS  : 0x004094fc .. 0x00409eb5   (IDA ea 0x4094fc)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:575   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2b5b3
 * STATUS   : ok (hexrays)
 * SUMMARY  : The telecine engine: rff-cadence film-mode detection (log-mode holdoff), field copy/dupe into the work buffer, split/shifted PTS for interlace fields, paced pushes via twc_film_mode_push_buf, 30-frame CPU/copies accounting.
 * ========================================================================= */
/* NOTE: film_mode (+1168) is an rff-cadence hold counter: an RFF buffer
 * sets it to 5, each non-RFF decrements; film mode is "Entered"/"Exited"
 * when (film_mode > 0) toggles with 15 frames of holdoff (log_mode_holdoff). */
GstFlowReturn __cdecl twc_film_mode_chain(GstPad *pad, GstObject *parent, GstBuffer *buf)
{
  int v3; // ebp
  GstClock *v4; // eax
  int v5; // eax
  int v6; // edx
  unsigned int pts; // esi
  unsigned int pts_high; // edi
  unsigned int v9; // esi
  unsigned int v10; // edi
  GstClock *v11; // eax
  unsigned long long v12; // kr00_8
  signed long long v13; // kr08_8
  long long v14; // rcx
  int v15; // eax
  int v17; // eax
  const char *v18; // edx
  gsize v19; // edx
  int v20; // eax
  int v21; // eax
  int v22; // esi
  int type; // eax
  int v24; // eax
  int v25; // edx
  int v26; // eax
  int v27; // eax
  gsize v28; // edx
  int v29; // eax
  int v30; // eax
  gsize v31; // edx
  int v32; // eax
  int v33; // eax
  int v34; // eax
  int v35; // [esp+8h] [ebp-A4h]
  int v36; // [esp+3Ch] [ebp-70h]
  int current_caps; // [esp+3Ch] [ebp-70h]
  gboolean dur_0; // [esp+40h] [ebp-6Ch]
  GstFlowReturn dur_0a; // [esp+40h] [ebp-6Ch]
  unsigned long long dur_0b; // [esp+40h] [ebp-6Ch]
  unsigned long long dur_0c; // [esp+40h] [ebp-6Ch]
  gboolean tff; // [esp+48h] [ebp-64h]
  gboolean tffa; // [esp+48h] [ebp-64h]
  GstClockTime dur; // [esp+50h] [ebp-5Ch]
  int dura; // [esp+50h] [ebp-5Ch]
  guint32 v46[4]; // [esp+60h] [ebp-4Ch] BYREF
  guint32 v47[15]; // [esp+70h] [ebp-3Ch] BYREF

  if ( g_atomic_pointer_get(&twc_film_mode_type_id) == 0
    && g_once_init_enter(&twc_film_mode_type_id) != 0 )
  {
    v22 = g_intern_static_string("TwcFilmMode");
    type = gst_element_get_type();
    v24 = g_type_register_static_simple(type, v22, 248, twc_film_mode_class_intern_init, 1232, twc_film_mode_init, 0);
    g_once_init_leave(&twc_film_mode_type_id, v24);
  }
  v3 = g_type_check_instance_cast(parent, twc_film_mode_type_id);
  tff = (buf->mini_object.flags & 0x200000) != 0;
  dur_0 = (buf->mini_object.flags & 0x400000) != 0;
  trc((TwcFilmMode *)v3, (TwcFilmModeTraceData *)(v3 + 1080), buf);
  *(guint32 *)(v3 + 1060) = buf->mini_object.flags;
  if ( *(guint32 *)(v3 + 304) != 0 )
  {
    gst_mini_object_unref(buf);
    return GST_FLOW_EOS;
  }
  v4 = sysClock;
  if ( sysClock == NULL )
  {
    v4 = (GstClock *)gst_system_clock_obtain();
    sysClock = v4;
  }
  *(guint64 *)(v3 + 1176) = gst_clock_get_time(v4);
  *(guint32 *)(v3 + 1184) = 0;
  *(guint32 *)(v3 + 1188) = 0;
  *(guint32 *)(v3 + 1192) = 0;
  *(guint32 *)(v3 + 1196) = 0;
  if ( dur_0 != 0 )
  {
    *(guint32 *)(v3 + 1168) = 5;
    v5 = 5;
    v6 = *(guint32 *)(v3 + 1164);
    if ( v6 != 0 )
    {
LABEL_9:
      *(guint32 *)(v3 + 1164) = v6 - 1;
      goto LABEL_10;
    }
  }
  else
  {
    v5 = *(guint32 *)(v3 + 1168);
    if ( v5 > 0 )
      *(guint32 *)(v3 + 1168) = --v5;
    v6 = *(guint32 *)(v3 + 1164);
    if ( v6 != 0 )
      goto LABEL_9;
  }
  v17 = v5 > 0;
  if ( *(guint32 *)(v3 + 1172) != v17 )
  {
    *(guint32 *)(v3 + 1164) = 15;
    *(guint32 *)(v3 + 1172) = v17;
    if ( GST_LEVEL_INFO <= _gst_debug_min )
    {
      v18 = "Entered";
      if ( v17 == 0 )
        v18 = "Exited";
      gst_debug_log(twc_film_mode_debug, 4, "TwcFilmMode.c", "twc_film_mode_chain", 618, 0, "%s Film Mode", v18);
    }
  }
LABEL_10:
  pts = buf->pts;
  pts_high = ((guint32)(((guint64)(buf->pts)) >> 32));
  *(guint32 *)(v3 + 1064) = pts;
  *(guint32 *)(v3 + 1068) = pts_high;
  dur = buf->duration;
  if ( dur_0 != 0 )
  {
    dur_0b = gst_util_uint64_scale(buf->duration, 2, 3)   /* 0x4097d8: num 2, denom 3 */;
    *(guint64 *)(v3 + 1072) = dur_0b;
    if ( tff == 0 )
    {
      gst_video_frame_map(*(guint32 *)(v3 + 308), v3 + 192, buf, 1);
      if ( *(guint32 *)(v3 + 316) == 0 )
      {
        v25 = *(guint32 *)(*(guint32 *)(v3 + 308) + 20);
        v46[0] = 0;
        v26 = *(guint32 *)(v3 + 312);
        if ( v26 == 0 )
        {
          v36 = v25;
          v34 = gst_buffer_pool_new();
          *(guint32 *)(v3 + 312) = v34;
          gst_object_set_name(v34, "FilmModePool");
          dura = gst_buffer_pool_get_config(*(guint32 *)(v3 + 312));
          v35 = v36;
          current_caps = gst_pad_get_current_caps(*(guint32 *)(v3 + 188));
          gst_buffer_pool_config_set_params(dura, current_caps, v35, 1, 0);
          gst_mini_object_unref(current_caps);
          gst_allocation_params_init(v47);
          v47[1] = 15;
          v47[2] = 0;
          v47[3] = 0;
          v47[0] = 0;
          gst_buffer_pool_config_set_allocator(dura, 0, v47);
          gst_buffer_pool_set_config(*(guint32 *)(v3 + 312), dura);
          gst_buffer_pool_set_active(*(GstBufferPool **)(v3 + 312), TRUE);   /* 0x409e5e */
          v26 = *(guint32 *)(v3 + 312);
        }
        gst_buffer_pool_acquire_buffer(v26, v46, 0);
        v27 = v46[0];
        *(guint32 *)(v3 + 316) = v46[0];
        if ( v27 == 0 )
          goto LABEL_30;
        gst_video_frame_map(*(guint32 *)(v3 + 320), v3 + 192, v27, 2);
      }
      twc_film_mode_copy_field((TwcFilmMode *)v3, *(GstVideoFrame **)(v3 + 320), *(GstVideoFrame **)(v3 + 308), 1);
      gst_video_frame_unmap(*(guint32 *)(v3 + 320));
      dur_0c = dur_0b >> 1;
      *(guint64 *)(v3 + 1064) = (((guint64)(pts_high) << 32) | (guint32)(pts)) - dur_0c;
      twc_film_mode_push_buf((TwcFilmMode *)v3, *(GstBuffer **)(v3 + 316));
      *(guint32 *)(v3 + 316) = 0;
      gst_video_frame_unmap(*(guint32 *)(v3 + 308));
      *(guint64 *)(v3 + 1064) = dur_0c + (((guint64)(pts_high) << 32) | (guint32)(pts));
      goto LABEL_12;
    }
    gst_video_frame_map(*(guint32 *)(v3 + 308), v3 + 192, buf, 1);
    if ( *(guint32 *)(v3 + 316) == 0 )
    {
      v31 = *(guint32 *)(*(guint32 *)(v3 + 308) + 20);
      v46[0] = 0;
      v32 = *(guint32 *)(v3 + 312);
      if ( v32 == 0 )
      {
        twc_film_mode_setup_buffer_pool((TwcFilmMode *)v3, v31);
        v32 = *(guint32 *)(v3 + 312);
      }
      gst_buffer_pool_acquire_buffer(v32, v46, 0);
      v33 = v46[0];
      *(guint32 *)(v3 + 316) = v46[0];
      if ( v33 == 0 )
        goto LABEL_30;
      gst_video_frame_map(*(guint32 *)(v3 + 320), v3 + 192, v33, 2);
    }
    twc_film_mode_copy_field((TwcFilmMode *)v3, *(GstVideoFrame **)(v3 + 320), *(GstVideoFrame **)(v3 + 308), 0);
    goto LABEL_30;
  }
  *(guint64 *)(v3 + 1072) = dur;
  if ( tff != 0 )
  {
LABEL_12:
    dur_0a = twc_film_mode_push_buf((TwcFilmMode *)v3, buf);
    goto LABEL_13;
  }
  tffa = v3 + 192;
  gst_video_frame_map(*(guint32 *)(v3 + 308), v3 + 192, buf, 1);
  if ( *(guint32 *)(v3 + 316) == 0 )
  {
    v28 = *(guint32 *)(*(guint32 *)(v3 + 308) + 20);
    v46[0] = 0;
    v29 = *(guint32 *)(v3 + 312);
    if ( v29 == 0 )
    {
      twc_film_mode_setup_buffer_pool((TwcFilmMode *)v3, v28);
      v29 = *(guint32 *)(v3 + 312);
    }
    gst_buffer_pool_acquire_buffer(v29, v46, 0);
    v30 = v46[0];
    *(guint32 *)(v3 + 316) = v46[0];
    if ( v30 == 0 )
      goto LABEL_30;
    gst_video_frame_map(*(guint32 *)(v3 + 320), tffa, v30, 2);
  }
  twc_film_mode_copy_field((TwcFilmMode *)v3, *(GstVideoFrame **)(v3 + 320), *(GstVideoFrame **)(v3 + 308), 1);
  gst_video_frame_unmap(*(guint32 *)(v3 + 320));
  *(guint64 *)(v3 + 1064) = (((guint64)(pts_high) << 32) | (guint32)(pts)) - (dur >> 1);
  dur_0a = twc_film_mode_push_buf((TwcFilmMode *)v3, *(GstBuffer **)(v3 + 316));
  *(guint32 *)(v3 + 316) = 0;
  v19 = *(guint32 *)(*(guint32 *)(v3 + 308) + 20);
  v46[0] = 0;
  v20 = *(guint32 *)(v3 + 312);
  if ( v20 == 0 )
  {
    twc_film_mode_setup_buffer_pool((TwcFilmMode *)v3, v19);
    v20 = *(guint32 *)(v3 + 312);
  }
  gst_buffer_pool_acquire_buffer(v20, v46, 0);
  v21 = v46[0];
  *(guint32 *)(v3 + 316) = v46[0];
  if ( v21 == 0 )
  {
LABEL_30:
    gst_video_frame_unmap(*(guint32 *)(v3 + 308));
    dur_0a = twc_film_mode_push_buf((TwcFilmMode *)v3, buf);
    goto LABEL_13;
  }
  gst_video_frame_map(*(guint32 *)(v3 + 320), tffa, v21, 2);
  twc_film_mode_copy_field((TwcFilmMode *)v3, *(GstVideoFrame **)(v3 + 320), *(GstVideoFrame **)(v3 + 308), 0);
  gst_video_frame_unmap(*(guint32 *)(v3 + 308));
  gst_mini_object_unref(buf);
LABEL_13:
  if ( *(int *)(v3 + 1168) > 0 )
  {
    v9 = *(guint32 *)(v3 + 1184);
    v10 = *(guint32 *)(v3 + 1188);
    v11 = sysClock;
    if ( sysClock == NULL )
    {
      v11 = (GstClock *)gst_system_clock_obtain();
      sysClock = v11;
    }
    v12 = gst_clock_get_time(v11) + (((guint64)(v10) << 32) | (guint32)(v9)) - *(guint64 *)(v3 + 1176);
    *(guint64 *)(v3 + 1184) = v12;
    v13 = *(guint64 *)(v3 + 1208) + v12;
    *(guint64 *)(v3 + 1208) = v13;
    v14 = *(guint64 *)(v3 + 1192) + *(guint64 *)(v3 + 1216);
    *(guint64 *)(v3 + 1216) = v14;
    v15 = *(guint32 *)(v3 + 1224) + 1;
    *(guint32 *)(v3 + 1224) = v15;
    if ( v15 > 29 )
    {
      if ( GST_LEVEL_INFO <= _gst_debug_min )
        gst_debug_log(
          twc_film_mode_debug,
          4,
          "TwcFilmMode.c",
          "twc_film_mode_chain",
          732,
          0,
          "CPU: %d (%d in copies) us/frame, last copy %d",
          (unsigned int)(v13 / v15 / 1000),
          (unsigned int)(v14 / v15 / 1000),
          (unsigned int)(*(guint64 *)(v3 + 1200) / 1000LL));
      *(guint32 *)(v3 + 1208) = 0;
      *(guint32 *)(v3 + 1212) = 0;
      *(guint32 *)(v3 + 1216) = 0;
      *(guint32 *)(v3 + 1220) = 0;
      *(guint32 *)(v3 + 1224) = 0;
    }
  }
  return dur_0a;
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_get_type
 * ADDRESS  : 0x00409eb8 .. 0x00409f41   (IDA ea 0x409eb8)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:72   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2be61
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE getter: register "TwcFilmMode" (class 248 B / instance 1232 B) once.
 * ========================================================================= */
gsize twc_film_mode_get_type()
{
  int v1; // ebx
  int type; // eax
  int v3; // eax

  if ( g_atomic_pointer_get(&twc_film_mode_type_id) == 0
    && g_once_init_enter(&twc_film_mode_type_id) != 0 )
  {
    v1 = g_intern_static_string("TwcFilmMode");
    type = gst_element_get_type();
    v3 = g_type_register_static_simple(type, v1, 248, twc_film_mode_class_intern_init, 1232, twc_film_mode_init, 0);
    g_once_init_leave(&twc_film_mode_type_id, v3);
  }
  return twc_film_mode_type_id;
}

/* ===========================================================================
 * FUNCTION : twc_film_mode_install
 * ADDRESS  : 0x00409f44 .. 0x00409faf   (IDA ea 0x409f44)
 * SOURCE   : ../I2jGstLib/TwcFilmMode.c:774   (CU ../I2jGstLib/TwcFilmMode.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2bf49
 * STATUS   : ok (hexrays)
 * SUMMARY  : gst_plugin_register_static("twcfilmmode", 0.0.1, LGPL, Twc, weather.com); "Failed to install FilmMode\n" on failure.
 * ========================================================================= */
void twc_film_mode_install()
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twcfilmmode",
         "Converts Video with 24 fps content into 30 fps",
         filmmode_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install FilmMode\n");
}

