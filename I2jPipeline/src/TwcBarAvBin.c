/* TwcBarAvBin.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jGstLib/TwcBarAvBin.c
 *
 * PURPOSE: build the "bars + tone" fallback A/V bin (see include/TwcBarAvBin.h
 * for the full element/pad inventory).  Instantiated by I2JPipeline as
 * bcst_bar_bin when the broadcast transport input cannot be used.
 *
 * KEY STRUCTURES: TwcBarAvBin / TwcBarAvBinClass (include/TwcBarAvBin.h).
 *
 * GStreamer hook-in: lazily registers the GObject type "TwcBarAvBin" as a
 * static GstBin subclass (G_DEFINE_TYPE-style once-init; class vfunc `open`
 * does the element graph construction).  No plugin element_register (this is
 * an in-process helper class, not a registry element).
 *
 * TRACEABILITY: raw output decomp_raw/hd/TwcBarAvBin.c; address comments per
 * function.  CAVEATS kept visible in the code:
 *  - g_object_set / gst_caps_new_simple varargs the decompiler truncated or
 *    garbled are recovered from the disassembly (addresses at each call).
 */

#include <string.h>
#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>
#include "TwcBarAvBin.h"

/* G_DEFINE_TYPE-style lazy type id (DWARF static g_define_type_id__volatile_46247). */
static gsize g_define_type_id__volatile_46247;

/* Parent class pointer stashed by class_intern_init (IDA twc_bar_av_bin_parent_class). */
static gpointer twc_bar_av_bin_parent_class;

/* vfunc prototypes (the binary suffixes statics colliding with GStreamer's own
 * `open`: IDA names open_10 / _open). */
static gboolean open_10(TwcBarAvBin *self);                 /* = _open */
static void     twc_bar_av_bin_class_intern_init(gpointer klass);
static void     twc_bar_av_bin_init(TwcBarAvBin *self);
static void     twc_bar_av_bin_dispose(GObject *object);
static void     twc_bar_av_bin_finalize(GObject *object);

/* ===========================================================================
 * FUNCTION : twc_bar_av_bin_init
 * ADDRESS  : 0x0045d4b8 .. 0x0045d4cb   (IDA ea 0x45d4b8)
 * SOURCE   : ../I2jGstLib/TwcBarAvBin.c:318
 * SUMMARY  : instance_init: default name "Unnamed", empty name suffix.
 * ========================================================================= */
static void twc_bar_av_bin_init(TwcBarAvBin *self)
{
    self->name = "Unnamed";
    self->sfx = "";             /* raw: (char *)&unk_4A3AF8 (empty string) */
}

/* ===========================================================================
 * FUNCTION : twc_bar_av_bin_class_intern_init
 * ADDRESS  : 0x0045d4cc .. 0x0045d50b   (IDA ea 0x405d4cc)
 * SOURCE   : ../I2jGstLib/TwcBarAvBin.c:14
 * SUMMARY  : class_init: stash parent class, install dispose/finalize and the
 *            class vfunc `open` (TwcBarAvBinClass.open at klass+68).
 * ========================================================================= */
static void twc_bar_av_bin_class_intern_init(gpointer klass)
{
    GObjectClass *gobject_class;

    twc_bar_av_bin_parent_class = g_type_class_peek_parent(klass);
    gobject_class = G_OBJECT_CLASS(klass) /* GType 80 = G_TYPE_OBJECT */;
    ((TwcBarAvBinClass *)klass)->open = open_10;
    gobject_class->dispose  = twc_bar_av_bin_dispose;
    gobject_class->finalize = twc_bar_av_bin_finalize;
}

/* ===========================================================================
 * FUNCTION : twc_bar_av_bin_finalize
 * ADDRESS  : 0x0045d50c .. 0x0045d536   (IDA ea 0x45d50c)
 * SOURCE   : ../I2jGstLib/TwcBarAvBin.c:293
 * SUMMARY  : chain up finalize.
 * ========================================================================= */
static void twc_bar_av_bin_finalize(GObject *object)
{
    GObjectClass *parent = G_OBJECT_CLASS(twc_bar_av_bin_parent_class) /* GType 80 = G_TYPE_OBJECT */;

    parent->finalize(object);
}

/* ===========================================================================
 * FUNCTION : twc_bar_av_bin_dispose
 * ADDRESS  : 0x0045d538 .. 0x0045d578   (IDA ea 0x405d538)
 * SOURCE   : ../I2jGstLib/TwcBarAvBin.c:275
 * SUMMARY  : release self->bin (raw: object[5].ref_count == offset +64) and
 *            chain up dispose.
 * ========================================================================= */
static void twc_bar_av_bin_dispose(GObject *object)
{
    TwcBarAvBin *self = (TwcBarAvBin *)object;
    GObjectClass *parent;

    if (self->bin != NULL) {
        g_object_unref(self->bin);
        self->bin = NULL;
    }
    parent = G_OBJECT_CLASS(twc_bar_av_bin_parent_class) /* GType 80 = G_TYPE_OBJECT */;
    parent->dispose(object);
}

/* ===========================================================================
 * FUNCTION : _open   (IDA open_10, TwcBarAvBinClass.open)
 * ADDRESS  : 0x0045d578 .. 0x0045dbd4   (IDA ea 0x45d578)
 * SOURCE   : ../I2jGstLib/TwcBarAvBin.c:71
 * SUMMARY  : Construct the element graph inside self->bin (full inventory in
 *            the header).  TRUE on success; FALSE + g_printerr("TwcBarAvBin %s
 *            Error: %s\n", name, <what failed>) on any creation/link failure.
 * ========================================================================= */
static gboolean open_10(TwcBarAvBin *self)
{
    GstElement *bin, *tail;
    GstPad *static_pad;
    gchar *nm;
    gboolean ok;

    bin = (GstElement *)gst_bin_new(self->name);
    self->bin = bin;
    g_object_ref_sink(bin);

    /* ---- video leg: videotestsrc -> queue [-> capsfilter] -> "vid_src" ---- */
    nm = g_strdup_printf("%s%s", "bcst_vid_frame_queue", self->sfx);
    self->bcst_vid_frame_queue = gst_element_factory_make("queue", nm);
    g_free(nm);
    /* 45d5d5..45d618 */
    g_object_set(self->bcst_vid_frame_queue,
                 "max-size-buffers", 8, "max-size-bytes", (guint)0,
                 "max-size-time", (guint64)0, NULL);
    gst_bin_add(GST_BIN(bin), self->bcst_vid_frame_queue);

    tail = self->bcst_vid_frame_queue;
    if (self->vid_out_caps != NULL) {
        self->vid_out_capsfilter = gst_element_factory_make("capsfilter", NULL);
        g_object_set(self->vid_out_capsfilter, "caps", self->vid_out_caps, NULL);
        gst_bin_add(GST_BIN(bin), self->vid_out_capsfilter);
        if (!gst_element_link(tail, self->vid_out_capsfilter))
            goto lbl_link_capsfilter_err;
        tail = self->vid_out_capsfilter;
    }
    static_pad = gst_element_get_static_pad(tail, "src");
    self->vid_out_pad = gst_ghost_pad_new("vid_src", static_pad);
    gst_element_add_pad(bin, self->vid_out_pad);
    gst_object_unref(static_pad);

    nm = g_strdup_printf("%s%s", "bcst_vid_testsrc", self->sfx);
    self->bcst_vid_testsrc = gst_element_factory_make("videotestsrc", nm);
    g_free(nm);
    if (self->bcst_vid_testsrc == NULL) {
        g_printerr("TwcBarAvBin %s Error: %s\n", self->name,
                   "Not all elements could be created.\n");
        return FALSE;
    }
    g_object_set(self->bcst_vid_testsrc, "pattern", self->videoTestPattern, NULL);
    gst_bin_add_many(GST_BIN(bin), self->bcst_vid_testsrc, NULL);
    if (self->vid_out_caps != NULL) {
        ok = gst_element_link(self->bcst_vid_testsrc, self->bcst_vid_frame_queue);
    } else {
        /* default raster caps (string built then parsed -- raw kept both calls) */
        gchar *caps_str = g_strdup_printf(
                "video/x-raw,format=I420,width=%d,height=%d,"
                "framerate=30000/1001,pixel-aspect-ratio=%d/%d",
                self->frame_width, self->frame_height,
                self->aspectNum, self->aspectDen);
        GstCaps *caps = gst_caps_from_string(caps_str);
        ok = gst_element_link_filtered(self->bcst_vid_testsrc,
                                       self->bcst_vid_frame_queue, caps);
    }
    if (!ok) {
        g_printerr("TwcBarAvBin %s Error: %s\n", self->name, "Elements could not be linked ().");
        return FALSE;
    }

    if (self->bcstAudio == 0)
        return TRUE;

    /* ---- audio leg: audiotestsrc -> queue -> convert [-> capsfilter]
     *      [-> capssetter] -> "aud_src" ------------------------------------ */
    nm = g_strdup_printf("%s%s", "bcst_aud_tone", self->sfx);
    self->bcst_aud_testsrc = gst_element_factory_make("audiotestsrc", nm);
    g_free(nm);
    /* 45d7fa..45d855: freq 1000.0 (0x408F4000:00000000), volume 0.1
     * (0x3FB99999:9999999A), 1536 samples per buffer, live. */
    g_object_set(self->bcst_aud_testsrc, "freq", 1000.0, "volume", 0.1,
                 "samplesperbuffer", 1536, "is-live", 1, NULL);
    gst_bin_add(GST_BIN(bin), self->bcst_aud_testsrc);

    nm = g_strdup_printf("%s%s", "bcst_aud_pcm_queue", self->sfx);
    self->bcst_aud_pcm_queue = gst_element_factory_make("queue", nm);
    g_free(nm);
    /* 45d8bb..45d8fe */
    g_object_set(self->bcst_aud_pcm_queue,
                 "max-size-buffers", 8, "max-size-bytes", (guint)0,
                 "max-size-time", (guint64)0, NULL);
    gst_bin_add(GST_BIN(bin), self->bcst_aud_pcm_queue);
    if (!gst_element_link(self->bcst_aud_testsrc, self->bcst_aud_pcm_queue)) {
        g_printerr("TwcBarAvBin %s Error: %s\n", self->name, "Elements could not be linked queue");
        return FALSE;
    }

    self->bcst_aud_convert = gst_element_factory_make("audioconvert", NULL);
    gst_bin_add(GST_BIN(bin), self->bcst_aud_convert);
    if (!gst_element_link(self->bcst_aud_pcm_queue, self->bcst_aud_convert)) {
        g_printerr("TwcBarAvBin %s Error: %s\n", self->name, "Elements could not be linked audioconvert");
        return FALSE;
    }

    tail = self->bcst_aud_convert;
    if (self->aud_out_caps != NULL) {
        self->aud_out_capsfilter = gst_element_factory_make("capsfilter", NULL);
        g_object_set(self->aud_out_capsfilter, "caps", self->aud_out_caps, NULL);
        gst_bin_add_many(GST_BIN(bin), self->aud_out_capsfilter, NULL);
        if (!gst_element_link(self->bcst_aud_convert, self->aud_out_capsfilter)) {
lbl_link_capsfilter_err:
            g_printerr("TwcBarAvBin %s Error: %s\n", self->name, "Elements could not be linked capsfilter.");
            return FALSE;
        }
        tail = self->aud_out_capsfilter;
    }

    if (self->numAudChans == 6) {
        /* 6-channel force leg: capssetter with a channel-mask bitmask.
         * 45db1c..45db4c: only "channel-mask" = (guint64)0xC0F then NULL
         * (the "is-live" Hex-Rays showed was the next call's stack slot). */
        GstCaps *caps = gst_caps_new_simple(
                "audio/x-raw",
                "channel-mask", GST_TYPE_BITMASK, (guint64)0xC0F,
                NULL);
        GstElement *capssetter = gst_element_factory_make("capssetter", NULL);
        g_object_set(capssetter, "caps", caps, NULL);
        gst_bin_add_many(GST_BIN(bin), capssetter, NULL);
        if (!gst_element_link(tail, capssetter)) {
            g_printerr("TwcBarAvBin %s Error: %s\n", self->name, "Elements could not be linked capssetter.");
            return FALSE;
        }
        tail = capssetter;
    }

    static_pad = gst_element_get_static_pad(tail, "src");
    self->aud_out_pad = gst_ghost_pad_new("aud_src", static_pad);
    gst_element_add_pad(bin, self->aud_out_pad);
    gst_object_unref(static_pad);
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : twc_bar_av_bin_get_type
 * ADDRESS  : 0x0045dbd4 .. 0x0045dc56   (IDA ea 0x45dbd4)
 * SOURCE   : ../I2jGstLib/TwcBarAvBin.c:14
 * SUMMARY  : Lazy GType registration ("TwcBarAvBin", GstBin subclass,
 *            class 72 B, instance 104 B).
 * ========================================================================= */
GType twc_bar_av_bin_get_type(void)
{
    if (g_atomic_pointer_get(&g_define_type_id__volatile_46247) == 0
        && g_once_init_enter(&g_define_type_id__volatile_46247) != 0) {
        GType t = g_type_register_static_simple(
                80 /* GST_TYPE_BIN */, g_intern_static_string("TwcBarAvBin"),
                sizeof(TwcBarAvBinClass), twc_bar_av_bin_class_intern_init,
                sizeof(TwcBarAvBin), twc_bar_av_bin_init,
                0);
        g_once_init_leave(&g_define_type_id__volatile_46247, t);
    }
    return g_define_type_id__volatile_46247;
}

/* ===========================================================================
 * FUNCTION : twc_bar_av_bin_new
 * ADDRESS  : 0x0045dc58 .. 0x0045dcea   (IDA ea 0x45dc58)
 * SOURCE   : ../I2jGstLib/TwcBarAvBin.c:21
 * SUMMARY  : g_object_new of the registered type.
 * ========================================================================= */
TwcBarAvBin *twc_bar_av_bin_new(void)
{
    return g_object_new(twc_bar_av_bin_get_type(), NULL);
}

/* ===========================================================================
 * FUNCTION : twc_bar_av_bin_destroy
 * ADDRESS  : 0x0045dcec .. 0x0045dcf1   (IDA ea 0x45dcec)
 * SOURCE   : ../I2jGstLib/TwcBarAvBin.c:31
 * SUMMARY  : g_object_unref wrapper (thunk in the binary).
 * ========================================================================= */
void twc_bar_av_bin_destroy(TwcBarAvBin *self)
{
    g_object_unref(self);
}

/* ===========================================================================
 * FUNCTION : twc_bar_av_bin_open
 * ADDRESS  : 0x0045dcf4 .. 0x0045dcff   (IDA ea 0x45dcf4)
 * SOURCE   : ../I2jGstLib/TwcBarAvBin.c:39
 * SUMMARY  : dispatch to the class `open` vfunc.
 * ========================================================================= */
gboolean twc_bar_av_bin_open(TwcBarAvBin *self)
{
    return TWC_BAR_AV_BIN_GET_CLASS(self)->open(self);
}
