/* ===========================================================================
 * TwcGfxSrc.c -- twcgfxsrc: GStreamer push source producing Viz graphics frames from the TwcVizGst shared memory
 * GStreamer element "twcgfxsrc" (GstPushSrc subclass, plugin metadata
 * "Source Element for Viz Graphics" / long name "Source/TwcVizGfx", element
 * rank from gfxsrc_init/plugin registration: twc_gfx_src_install()).
 * Classification "Source", author "Michael Rubinstein <mrubinstein@weather.com>",
 * origin http://weather.com/, licence LGPL, version 0.0.1.
 *
 * It pulls composited graphics frames out of the Viz host side-channel
 * (TwcVizGstClient shared memory, attached with TwcGfxSrc_SetVizGstClient) and
 * emits one GstBuffer per frame (twc_gfx_src_create): buffers are wrapped around
 * the shm frame slot with a destroy-notify that returns the slot
 * (twc_gfx_src_buffer_destroy_notify). Timing follows the shm timestamps
 * ("framesAhead=%d"); stale frames are dropped ("TwcGfxSrc: drop buf, now=%d,
 * age=%d ms.") and blank frames are announced ("Blank frame ts=%d ms.");
 * a resync prints "GfxSrc: Resync".
 *
 * Properties (get/set_property, IDs via file-local enum in the original .c):
 *     vidWidth / vidHeight   -- output frame dimensions
 *     vidOffset / audOffset  -- A/V offsets applied to buffer timestamps
 *     (property names as shipped; see twc_gfx_src_get/set_property)
 *
 * Caps: fixed to the shm frame format (twc_gfx_src_get_caps); unlock/unlock_stop
 * implement the GstBaseSrc unblocking protocol so create() can be interrupted
 * between frames; start/stop arm/disarm the frame pump.
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/TwcGfxSrc.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcGfxSrc.c
 * ========================================================================= */

#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstpushsrc.h>
#include <TwcVizGst.h>
#include "TwcVitc.h"   /* serialTcToVitc (CU line table lists TwcShm/TwcVitc.h) */
#include "TwcGfxSrc.h"

/* ---- file-scope objects (DWARF DW_TAG_variable) ---- */

static volatile gsize g_define_type_id__volatile;  /* DWARF None:34  */
static const int audioSamplesPerVideo[5] = { 1602, 1601, 1602, 1602, 1601 };  /* DWARF :306, .rdata 0x4931a0 */
static GstDebugCategory * twcgfxsrc_debug;  /* DWARF None:13  */
/* srctemplate (TwcGfxSrc.c:16, .data 0x48d2a0) */
static GstStaticPadTemplate srctemplate = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("twcgfxframe/libtsii, vidWidth=[16,4096], vidHeight=[16,4096], vidOffset =[0,4096], audOffset =[0,67112960]"));
static gpointer parent_class;  /* DWARF None:34  */

/* ---- file-static functions (forward declarations) ---- */

static gboolean gfxsrc_init(GstPlugin * plugin);  /* ../I2jGstLib/TwcGfxSrc.c:464 */
static void twc_gfx_src_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcGfxSrc.c:34 */
static GstFlowReturn twc_gfx_src_create(GstPushSrc * psrc, GstBuffer * * outbuf);  /* ../I2jGstLib/TwcGfxSrc.c:130 */
static void twc_gfx_src_finalize(GObject * gobject);  /* ../I2jGstLib/TwcGfxSrc.c:103 */
static GstCaps * twc_gfx_src_get_caps(GstBaseSrc * src, GstCaps * filter);  /* ../I2jGstLib/TwcGfxSrc.c:424 */
static void twc_gfx_src_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcGfxSrc.c:365 */
static void twc_gfx_src_init(TwcGfxSrc * self);  /* ../I2jGstLib/TwcGfxSrc.c:93 */
static void twc_gfx_src_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcGfxSrc.c:349 */
static gboolean twc_gfx_src_start(GstBaseSrc * bsrc);  /* ../I2jGstLib/TwcGfxSrc.c:381 */
static gboolean twc_gfx_src_stop(GstBaseSrc * bsrc);  /* ../I2jGstLib/TwcGfxSrc.c:392 */
static gboolean twc_gfx_src_unlock(GstBaseSrc * bsrc);  /* ../I2jGstLib/TwcGfxSrc.c:403 */
static gboolean twc_gfx_src_unlock_stop(GstBaseSrc * bsrc);  /* ../I2jGstLib/TwcGfxSrc.c:414 */

/* ===========================================================================
 * FUNCTION : twc_gfx_src_buffer_destroy_notify
 * ADDRESS  : 0x00412524 .. 0x0041256a   (IDA ea 0x412524)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:113   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5764c
 * STATUS   : ok (hexrays)
 * SUMMARY  : GDestroyNotify: return the shm frame slot once downstream is done with the buffer
 * ========================================================================= */
void twc_gfx_src_buffer_destroy_notify(gpointer data)
{
  int v1;

  v1 = *((guint32 *)data + 116);
  TwcShmMutex_Lock((TwcShmMutex *)(v1 + 20), -1);
  TwcShmQueue_Free((TwcShmQueueCcb *)(v1 + 68));
  TwcShmMutex_Unlock((TwcShmMutex *)(v1 + 20));
  TwcShmEvent_Wake((TwcShmEvent *)(v1 + 44));
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_init
 * ADDRESS  : 0x0041256c .. 0x00412599   (IDA ea 0x41256c)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:93   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5770d
 * STATUS   : ok (hexrays)
 * SUMMARY  : instance init: defaults for the frame-pump state
 * ========================================================================= */
static void twc_gfx_src_init(TwcGfxSrc * self)
{
  gst_base_src_set_format(self, 3);
  gst_base_src_set_live(self, 1);
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_class_intern_init
 * ADDRESS  : 0x0041259c .. 0x00412647   (IDA ea 0x41259c)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:34   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5781e
 * STATUS   : ok (hexrays)
 * SUMMARY  : GClassInitFunc: install the GstBaseSrc/GstPushSrc vfuncs (create/get_caps/start/stop/unlock/unlock_stop) + get/set_property
 * ========================================================================= */
static void twc_gfx_src_class_intern_init(gpointer klass)
{
  int v1;

  parent_class = (gpointer)g_type_class_peek_parent(klass);
  *((guint32 *)klass + 3) = twc_gfx_src_set_property;
  *((guint32 *)klass + 4) = twc_gfx_src_get_property;
  *((guint32 *)klass + 6) = twc_gfx_src_finalize;
  v1 = gst_static_pad_template_get(&srctemplate);
  gst_element_class_add_pad_template(klass, v1);
  gst_element_class_set_static_metadata(
    klass,
    "Viz/Gfx source",
    "Source/TwcVizGfx",
    "Source Element for Viz Graphics",
    "Michael Rubinstein");
  *((guint32 *)klass + 67) = twc_gfx_src_start;
  *((guint32 *)klass + 68) = twc_gfx_src_stop;
  *((guint32 *)klass + 74) = twc_gfx_src_unlock;
  *((guint32 *)klass + 75) = twc_gfx_src_unlock_stop;
  *((guint32 *)klass + 62) = twc_gfx_src_get_caps;
  *((guint32 *)klass + 101) = twc_gfx_src_create;
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_get_caps
 * ADDRESS  : 0x00412648 .. 0x004126cc   (IDA ea 0x412648)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:424   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x57924
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstBaseSrc get_caps vfunc: the shm frame caps (optionally filtered)
 * ========================================================================= */
static GstCaps * twc_gfx_src_get_caps(GstBaseSrc * src, GstCaps * filter)
{
  /* 412648..4126c3: hdr = *(src+0x1d0)->+4; fields at hdr+8/+12/+16/+20.
   * Hex-Rays dropped the audOffset value and the NULL. */
  guint32 hdr = *(guint32 *)(*(guint32 *)((char *)src + 0x1d0) + 4);
  return (GstCaps *)gst_caps_new_simple(
                      "twcgfxframe/libtsii",
                      "vidWidth",  G_TYPE_INT, *(guint32 *)(hdr + 8),
                      "vidHeight", G_TYPE_INT, *(guint32 *)(hdr + 12),
                      "vidOffset", G_TYPE_INT, *(guint32 *)(hdr + 16),
                      "audOffset", G_TYPE_INT, *(guint32 *)(hdr + 20),
                      NULL);
}

/* ===========================================================================
 * FUNCTION : gfxsrc_init
 * ADDRESS  : 0x004126cc .. 0x004127a4   (IDA ea 0x4126cc)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:464   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x57a94
 * STATUS   : ok (hexrays)
 * SUMMARY  : plugin init: register the twcgfxsrc element with GStreamer (prints 'Failed to install GfxSrc' on error)
 * ========================================================================= */
static gboolean gfxsrc_init(GstPlugin * plugin)
{
  int v2;
  int type;
  int v4;

  if ( twcgfxsrc_debug == NULL )
    twcgfxsrc_debug = (GstDebugCategory *)_gst_debug_category_new("twcgfxsrc", 0, "Source Element for Viz Graphics");
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v2 = g_intern_static_string("TwcGfxSrc");
    type = gst_push_src_get_type();
    v4 = g_type_register_static_simple(type, v2, 432, twc_gfx_src_class_intern_init, 512, twc_gfx_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v4);
  }
  return gst_element_register(plugin, "twcgfxsrc", 0, g_define_type_id__volatile);
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_create
 * ADDRESS  : 0x004127a4 .. 0x00412dfe   (IDA ea 0x4127a4)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:130   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x57c04
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstPushSrc create vfunc: wait for the next Viz frame in shm, wrap it in a buffer (with drop/resync/blank handling)
 * ========================================================================= */
static GstFlowReturn twc_gfx_src_create(GstPushSrc * psrc, GstBuffer * * outbuf)
{
  guint32 *v2;
  struct _TwcVizGstClient *v3;
  TwcVizGstShm *shm;
  int pts_high;
  guint64 time; // kr00_8
  TwcVizGstShm *v7;
  int v8;
  TwcVizGstShm *v9;
  int vitcSn;
  signed int v11;
  signed int v12;
  TwcVizGstShm *v13;
  gint64 v14; // kr08_8
  gint64 *v15;
  int v16;
  int v17;
  GstBuffer *v19;
  int pts;
  int v21;
  int timeDur_high;
  int v23;
  int type;
  int v25;
  TwcVizGstFrameHeader *frameHdr; // [esp+24h] [ebp-88h]
  GstBuffer *v27; // [esp+28h] [ebp-84h]
  TwcShmMutex *m; // [esp+2Ch] [ebp-80h]
  struct _TwcVizGstClient *dur; // [esp+30h] [ebp-7Ch]
  int dura; // [esp+30h] [ebp-7Ch]
  gint64 age; // [esp+38h] [ebp-74h]
  gint64 agea; // [esp+38h] [ebp-74h]
  TwcShmQueueCcb *vitc; // [esp+40h] [ebp-6Ch]
  unsigned int vitca; // [esp+40h] [ebp-6Ch]
  TwcShmEvent *p_lclEvent; // [esp+44h] [ebp-68h]
  TwcShmEvent *p_rmtEvent; // [esp+48h] [ebp-64h]
  GstMapInfo map; // [esp+5Ch] [ebp-50h]; Hex-Rays split map.data (+0x64) into 'v38'

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v23 = g_intern_static_string("TwcGfxSrc");
    type = gst_push_src_get_type();
    v25 = g_type_register_static_simple(type, v23, 432, twc_gfx_src_class_intern_init, 512, twc_gfx_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v25);
  }
  v2 = (guint32 *)g_type_check_instance_cast(psrc, g_define_type_id__volatile);
  v3 = (struct _TwcVizGstClient *)v2[116];
  dur = v3;
  if ( v3 == NULL )
    return GST_FLOW_ERROR;
  while ( *((guint64 *)v2 + 61) == 0 )
  {
    shm = v3->shm;
    pts_high = ((guint32)(((guint64)(shm->timestamp[0].pts)) >> 32));
    v2[122] = shm->timestamp[0].pts;
    v2[123] = pts_high;
LABEL_5:
    Sleep(0xAu);
  }
  if ( v3->shm->timestamp[0].pts == *((guint64 *)v2 + 61) )
    goto LABEL_5;
  if ( v2[117] != 0 )
    return GST_FLOW_ERROR;
  m = &v3->shmMutex;
  vitc = &v3->frameQCcb;
  p_rmtEvent = &v3->rmtEvent;
  p_lclEvent = &v3->lclEvent;
  while ( 2 )
  {
    TwcShmMutex_Lock(m, -1);
    frameHdr = (TwcVizGstFrameHeader *)TwcShmQueue_Get(vitc);
    TwcShmMutex_Unlock(m);
    if ( frameHdr != NULL )
    {
      time = gst_clock_get_time(v2[29]);
      age = frameHdr->timeStamp.pts - time;
      if ( age <= 3000000000LL && frameHdr->timeStamp.pts >= *((guint64 *)v2 + 60) )
      {
        v19 = (GstBuffer *)gst_buffer_new_wrapped_full(
                             16,
                             frameHdr,
                             dur->shm->frameSize,
                             0,
                             dur->shm->frameSize,
                             v2,
                             twc_gfx_src_buffer_destroy_notify);
        pts = frameHdr->timeStamp.pts;
        v21 = ((guint32)(((guint64)(frameHdr->timeStamp.pts)) >> 32));
        v19->pts = ((guint64)(guint32)(v21) << 32) | (guint32)(frameHdr->timeStamp.pts);
        v2[120] = pts;
        v2[121] = v21;
        timeDur_high = ((guint32)(((guint64)(frameHdr->timeDur)) >> 32));
        v19->duration = ((guint64)(guint32)(timeDur_high) << 32) | (guint32)(frameHdr->timeDur);
        frameHdr->fillFrame = 0;
        *outbuf = v19;
        ++v2[126];
        return GST_FLOW_OK;
      }
      TwcShmMutex_Lock(m, -1);
      TwcShmQueue_Free(vitc);
      TwcShmMutex_Unlock(m);
      TwcShmEvent_Wake(p_rmtEvent);
      if ( time > 0x2540BE3FFLL )
        g_printerr(
          "TwcGfxSrc: drop buf, now=%d, age=%d ms.\n",
          (unsigned int)(time / 0xF4240),
          (unsigned int)(age / 1000000));
    }
    TwcShmMutex_Lock(m, -1);
    v7 = dur->shm;
    v8 = v7->timestamp[1].vitcSn - v7->timestamp[0].vitcSn;
    if ( v8 <= 1294704 )
    {
      if ( v8 <= -1294705 )
        v8 += 2589408;
      if ( (unsigned int)(v8 + 10) > 0x136 )
        goto LABEL_33;
    }
    else
    {
      v8 -= 2589408;
      if ( (unsigned int)(v8 + 10) <= 0x136 )
        goto LABEL_16;
LABEL_33:
      v7->timestamp[1] = v7->timestamp[0];
      v2[118] = 0;
      g_printerr("GfxSrc: Resync\n");
      v8 = -1;
    }
LABEL_16:
    TwcShmMutex_Unlock(m);
    if ( GST_LEVEL_INFO <= _gst_debug_min )
      /* frame pacing debug print (frames ahead of the shm clock) */
      gst_debug_log(twcgfxsrc_debug, 4, "../I2jGstLib/TwcGfxSrc.c", "twc_gfx_src_create", 271, 0, "framesAhead=%d", v8);
    if ( v8 >= 0 )
    {
      TwcShmEvent_Wait(p_lclEvent, 200);
      if ( v2[117] != 0 )
        return GST_FLOW_ERROR;
      continue;
    }
    break;
  }
  TwcShmMutex_Lock(m, -1);
  v9 = dur->shm;
  vitcSn = v9->timestamp[1].vitcSn;
  v11 = vitcSn + 1;
  v12 = vitcSn - 2589407;
  if ( v11 >= 2589408 )
    v11 = v12;
  v9->timestamp[1].vitcSn = v11;
  vitca = serialTcToVitc(v11, 1);
  v13 = dur->shm;
  v13->timestamp[1].vitc = vitca;
  if ( v2[118] % 3 != 0 )
  {
    agea = 33366667;
    dura = 33366667;
  }
  else
  {
    agea = 33366666;
    dura = 33366666;
  }
  v14 = v13->timestamp[1].pts + (unsigned int)dura;
  v13->timestamp[1].pts = v14;
  TwcShmMutex_Unlock(m);
  ++v2[118];
  ++v2[125];
  v27 = (GstBuffer *)gst_buffer_new_allocate(0, 48, 0);
  gst_buffer_map(v27, &map, GST_MAP_WRITE);
  v15 = (gint64 *)map.data;
  *v15 = v14;
  *((guint32 *)v15 + 2) = vitca;
  *((guint32 *)v15 + 3) = v11;
  *((guint32 *)v15 + 4) = dura;
  *((guint32 *)v15 + 5) = 0;
  *((guint32 *)v15 + 6) = 0;
  *((guint32 *)v15 + 7) = audioSamplesPerVideo[v2[119]];
  *((guint32 *)v15 + 8) = 0;
  *((guint32 *)v15 + 9) = 0;
  v16 = v2[119];
  if ( v16 == 4 )
    v17 = 0;
  else
    v17 = v16 + 1;
  v2[119] = v17;
  *((guint32 *)v15 + 10) = 1;
  gst_buffer_unmap(v27, &map);
  v27->pts = v14;
  *((guint64 *)v2 + 60) = v14;
  v27->duration = agea;
  *outbuf = v27;
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      twcgfxsrc_debug,
      5,
      "../I2jGstLib/TwcGfxSrc.c",
      "twc_gfx_src_create",
      334,
      0,
      "Blank frame ts=%d ms.",
      (unsigned int)(v14 / 1000000));
  return GST_FLOW_OK;
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_unlock_stop
 * ADDRESS  : 0x00412e00 .. 0x00412ea0   (IDA ea 0x412e00)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:414   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x58221
 * STATUS   : ok (hexrays)
 * SUMMARY  : re-arm the wait after an unlock
 * ========================================================================= */
static gboolean twc_gfx_src_unlock_stop(GstBaseSrc * bsrc)
{
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v2 = g_intern_static_string("TwcGfxSrc");
    type = gst_push_src_get_type();
    v4 = g_type_register_static_simple(type, v2, 432, twc_gfx_src_class_intern_init, 512, twc_gfx_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v4);
  }
  g_type_check_instance_cast(bsrc, g_define_type_id__volatile);
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_unlock
 * ADDRESS  : 0x00412ea0 .. 0x00412f40   (IDA ea 0x412ea0)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:403   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5836f
 * STATUS   : ok (hexrays)
 * SUMMARY  : unblock create() (shutdown of the wait)
 * ========================================================================= */
static gboolean twc_gfx_src_unlock(GstBaseSrc * bsrc)
{
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v2 = g_intern_static_string("TwcGfxSrc");
    type = gst_push_src_get_type();
    v4 = g_type_register_static_simple(type, v2, 432, twc_gfx_src_class_intern_init, 512, twc_gfx_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v4);
  }
  g_type_check_instance_cast(bsrc, g_define_type_id__volatile);
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_stop
 * ADDRESS  : 0x00412f40 .. 0x00412fe0   (IDA ea 0x412f40)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:392   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x584b8
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstBaseSrc stop vfunc: disarm and flush
 * ========================================================================= */
static gboolean twc_gfx_src_stop(GstBaseSrc * bsrc)
{
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v2 = g_intern_static_string("TwcGfxSrc");
    type = gst_push_src_get_type();
    v4 = g_type_register_static_simple(type, v2, 432, twc_gfx_src_class_intern_init, 512, twc_gfx_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v4);
  }
  g_type_check_instance_cast(bsrc, g_define_type_id__volatile);
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_start
 * ADDRESS  : 0x00412fe0 .. 0x00413080   (IDA ea 0x412fe0)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:381   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x585ff
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstBaseSrc start vfunc: arm the frame pump
 * ========================================================================= */
static gboolean twc_gfx_src_start(GstBaseSrc * bsrc)
{
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v2 = g_intern_static_string("TwcGfxSrc");
    type = gst_push_src_get_type();
    v4 = g_type_register_static_simple(type, v2, 432, twc_gfx_src_class_intern_init, 512, twc_gfx_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v4);
  }
  g_type_check_instance_cast(bsrc, g_define_type_id__volatile);
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_finalize
 * ADDRESS  : 0x00413080 .. 0x0041313c   (IDA ea 0x413080)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:103   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x58747
 * STATUS   : ok (hexrays)
 * SUMMARY  : free the instance state on object destruction
 * ========================================================================= */
static void twc_gfx_src_finalize(GObject * gobject)
{
  int v1;
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v2 = g_intern_static_string("TwcGfxSrc");
    type = gst_push_src_get_type();
    v4 = g_type_register_static_simple(type, v2, 432, twc_gfx_src_class_intern_init, 512, twc_gfx_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v4);
  }
  g_type_check_instance_cast(gobject, g_define_type_id__volatile);
  v1 = g_type_check_class_cast(parent_class, 80);
  (*(void (__cdecl **)(GObject *))(v1 + 24))(gobject);
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_get_property
 * ADDRESS  : 0x0041313c .. 0x00413240   (IDA ea 0x41313c)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:365   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x588a0
 * STATUS   : ok (hexrays)
 * SUMMARY  : GObject property getter (vidWidth/Height/vidOffset/audOffset)
 * ========================================================================= */
static void twc_gfx_src_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec)
{
  const char *v4;
  int v5;
  int type;
  int v7;
  const char *v8; // [esp+1Ch] [ebp-20h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v5 = g_intern_static_string("TwcGfxSrc");
    type = gst_push_src_get_type();
    v7 = g_type_register_static_simple(type, v5, 432, twc_gfx_src_class_intern_init, 512, twc_gfx_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v7);
  }
  g_type_check_instance_cast(object, g_define_type_id__volatile);
  v4 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
  v8 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
  g_log(
    0,
    16,
    "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
    "../I2jGstLib/TwcGfxSrc.c:372",
    "property",
    prop_id,
    pspec->name,
    v8,
    v4);
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_set_property
 * ADDRESS  : 0x00413240 .. 0x00413344   (IDA ea 0x413240)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:349   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x58ab8
 * STATUS   : ok (hexrays)
 * SUMMARY  : GObject property setter
 * ========================================================================= */
static void twc_gfx_src_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec)
{
  const char *v4;
  int v5;
  int type;
  int v7;
  const char *v8; // [esp+1Ch] [ebp-20h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v5 = g_intern_static_string("TwcGfxSrc");
    type = gst_push_src_get_type();
    v7 = g_type_register_static_simple(type, v5, 432, twc_gfx_src_class_intern_init, 512, twc_gfx_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v7);
  }
  g_type_check_instance_cast(object, g_define_type_id__volatile);
  v4 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
  v8 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
  g_log(
    0,
    16,
    "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
    "../I2jGstLib/TwcGfxSrc.c:356",
    "property",
    prop_id,
    pspec->name,
    v8,
    v4);
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_get_type
 * ADDRESS  : 0x00413344 .. 0x004133cd   (IDA ea 0x413344)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:34   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x58cd0
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE-style lazy GType registration of "TwcGfxSrc"
 * ========================================================================= */
GType twc_gfx_src_get_type(void)
{
  int v1;
  int type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v1 = g_intern_static_string("TwcGfxSrc");
    type = gst_push_src_get_type();
    v3 = g_type_register_static_simple(type, v1, 432, twc_gfx_src_class_intern_init, 512, twc_gfx_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v3);
  }
  return g_define_type_id__volatile;
}

/* ===========================================================================
 * FUNCTION : TwcGfxSrc_SetVizGstClient
 * ADDRESS  : 0x004133d0 .. 0x004133df   (IDA ea 0x4133d0)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:453   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x58db9
 * STATUS   : ok (hexrays)
 * SUMMARY  : attach the TwcVizGstClient (shared-memory frame source)
 * ========================================================================= */
void TwcGfxSrc_SetVizGstClient(TwcGfxSrc * self, struct _TwcVizGstClient * vizGstClient)
{
  self->vizGstClient = vizGstClient;
}

/* ===========================================================================
 * FUNCTION : twc_gfx_src_install
 * ADDRESS  : 0x004133e0 .. 0x0041344b   (IDA ea 0x4133e0)
 * SOURCE   : ../I2jGstLib/TwcGfxSrc.c:477   (CU ../I2jGstLib/TwcGfxSrc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x58e08
 * STATUS   : ok (hexrays)
 * SUMMARY  : one-time element registration helper
 * ========================================================================= */
void twc_gfx_src_install(void)
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twcgfxsrc",
         "Source Element for Viz Graphics",
         gfxsrc_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install GfxSrc\n");
}

