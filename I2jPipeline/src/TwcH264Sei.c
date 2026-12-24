/* TwcH264Sei.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jGstLib/TwcH264Sei.c
 *
 * PURPOSE: H.264 SEI user-data path for closed captions + VITC (the H.264
 * counterpart of ../I2jGstLib/TwcMpegUserData.c).  A TWC-patched h264parse
 * element calls TwcH264Sei_parse_hook_func per SEI user-data block with the
 * buffer PTS, the VITC carried in the SEI and the raw A/53 cc payload.  The
 * manager accumulates VBI per frame (two fields per frame at 29.97) and pushes
 * each complete frame to the TwcCcQueue, while keeping the newest {PTS,VITC}
 * pair queryable for the I2jTimeKeeper (TwcH264Sei_GetPtsAndVitc).
 *
 * KEY STRUCTURES: TwcH264Sei (include/TwcH264Sei.h -- starts with the embedded
 * VBIData_t the parser writes into), TwcH264SeiHookRec ("twc-hook" property
 * payload).
 *
 * GStreamer hook-in: g_object_set(videoParser, "twc-hook", &hookRec) -- see the
 * property contract in include/TwcH264Sei.h.  No class_init/element_register
 * here (h264parse is the stock element name; the hook property is TWC-added).
 *
 * TRACEABILITY: raw output decomp_raw/hd/TwcH264Sei.c; address comments per
 * function.  Local offset casts in the hook (client_data[1], +128 etc.) are
 * mapped to TwcH264Sei fields via the DWARF layout (offsets noted inline).
 */

#include <string.h>
#include <glib.h>
#include <gst/gst.h>
#include "TwcH264Sei.h"

#include "TwcVitc.h"        /* vitcToSerialTc (external) */

/* Packed-VITC byte extracts (0xHHMMSSTT); IDA names, see TwcMpeg.h.  The MinGW
 * HIBYTE (windef.h) is a 16-bit variant, so redefine locally. */
#undef  HIBYTE
#define HIBYTE(x) ((unsigned)(((x) >> 24) & 0xFF))
#define BYTE2(x)  ((unsigned)(((x) >> 16) & 0xFF))
#define BYTE1(x)  ((unsigned)(((x) >>  8) & 0xFF))

/* ===========================================================================
 * FUNCTION : TwcH264Sei_parse_hook_func
 * ADDRESS  : 0x0042c664 .. 0x0042c9a7   (IDA ea 0x42c664)
 * SOURCE   : ../I2jGstLib/TwcH264Sei.c:103
 * SUMMARY  : h264parse "twc-hook" callback.  client_data is the TwcH264Sei*
 *            (its vbi member sits at offset 0, so it doubles as VBIData_t*).
 *            Per block: update curPtsAndVitc (skip for bottom field /
 *            vitc==0), parse cc into self->vbi, flush to the cc queue once the
 *            frame's fields are complete (or >19 cc triplets are pending).
 * ========================================================================= */
void TwcH264Sei_parse_hook_func(guint8 *client_data, gint64 pts, gint32 vitc,
                                guint8 *cc_data, int pict_struct)
{
    TwcH264Sei *self = (TwcH264Sei *)client_data;
    int fields;
    int v7;                      /* trace_level snapshot for the tail print */
    gint64 errNs;

    if (vitc >= 0) {
        if (pict_struct == GST_H264_SEI_PIC_STRUCT_BOTTOM_FIELD)
            goto lbl_fields;     /* bottom field: no PTS/VITC update */

        /* PTS-vs-VITC sanity error (ns): PTS delta since last frame plus the
         * VITC delta converted at 29.97 (100100000/3 ns per frame, negated). */
        errNs = pts - (gint64)self->pts_last_frame
              + 100100000LL * (int)(vitcToSerialTc((guint32)vitc, 1)
                                   - vitcToSerialTc(self->curPtsAndVitc.vitc, 1)) / -3;
        ++self->num_vitc;
        if ((self->trace_level & 1) != 0) {
            g_printerr("H264Sei: vitc: %02d:%02d:%02d.%02d,pts=%d, err=%d ms.\n",
                       (int)HIBYTE(vitc), (int)BYTE2(vitc), (int)BYTE1(vitc),
                       (int)(guint8)vitc,
                       (int)(pts / 1000000), (int)(errNs / 1000000));
            if (vitc == 0)
                goto lbl_have_pts;
        } else if (vitc == 0) {
            g_printerr("H264Sei: vitc: %02d:%02d:%02d.%02d,pts=%d, err=%d ms.\n",
                       0, 0, 0, 0,
                       (int)(pts / 1000000), (int)(errNs / 1000000));
            goto lbl_have_pts;
        }
        g_mutex_lock(self->lock);
        self->curPtsAndVitc.pts  = pts;
        self->curPtsAndVitc.vitc = (VITCData_t)vitc;
        g_mutex_unlock(self->lock);
lbl_have_pts:
        self->pts_last_frame = pts;
    }

    if (pict_struct == -1) {
        /* no picture structure: reset accumulation */
        self->fields = 0;
        self->vbi.cc_count = 0;
        v7 = self->trace_level;
        goto lbl_trace;
    }
    if ((unsigned int)(pict_struct - 1) > 1) {
        fields = 2;              /* frame / interlaced pair in one block */
        if (cc_data != NULL)
            goto lbl_cc;
lbl_no_cc:
        v7 = self->trace_level;
        goto lbl_trace;
    }
lbl_fields:
    fields = 1;                  /* one field per block */
    if (cc_data == NULL)
        goto lbl_no_cc;

lbl_cc:
    self->vbi.vitc[0] = (VITCData_t)vitc;   /* VBIData_t.vitc[0] at +4 */
    if ((TwcMpegParseUserData(&self->vbi, cc_data, 1)
         & TwcMpegParseUserDataFlags_Cc) != 0) {
        self->fields += fields;
        /* hold until both fields of the frame have been seen (unless the
         * triplet buffer is nearly full: cc_count > 19) */
        if (self->fields <= 1 && self->vbi.cc_count <= 0x13)
            goto lbl_no_cc;
        TwcCcQueueSrc_AddVbi(self->ccQueueSrc, pts, &self->vbi);
        v7 = self->trace_level;
        if ((v7 & 0x8000) != 0) {
            TwcCcDebug_TraceRaw(&self->vbi, pts);
            v7 = self->trace_level;
        }
        self->vbi.cc_count = 0;
        self->fields = 0;
    } else {
        self->vbi.cc_count = 0;
        v7 = self->trace_level;
    }

lbl_trace:
    if ((v7 & 0x4000) != 0)
        g_printerr("vitc: %02d:%02d:%02d.%02d, cc=%d, ps=%d\n",
                   (int)HIBYTE(vitc), (int)BYTE2(vitc), (int)BYTE1(vitc),
                   (int)(guint8)vitc,
                   cc_data != NULL, pict_struct);
}

/* ===========================================================================
 * FUNCTION : TwcH264Sei_Init
 * ADDRESS  : 0x0042c9a8 .. 0x0042c9e1   (IDA ea 0x42c9a8)
 * SOURCE   : ../I2jGstLib/TwcH264Sei.c:45
 * SUMMARY  : Zero the manager, create the curPtsAndVitc mutex, remember the
 *            caption queue source, init the cc debug tracer.
 * ========================================================================= */
void TwcH264Sei_Init(TwcH264Sei *self, TwcCcQueueSrc *ccQueueSrc)
{
    memset(self, 0, sizeof(TwcH264Sei));
    self->lock = g_mutex_new();
    self->ccQueueSrc = ccQueueSrc;
    TwcCcDebug_Init(&self->ccDebug);
}

/* ===========================================================================
 * FUNCTION : TwcH264Sei_Destroy
 * ADDRESS  : 0x0042c9e4 .. 0x0042ca0d   (IDA ea 0x42c9e4)
 * SOURCE   : ../I2jGstLib/TwcH264Sei.c:58
 * SUMMARY  : Free the mutex.
 * ========================================================================= */
void TwcH264Sei_Destroy(TwcH264Sei *self)
{
    if (self->lock != NULL) {
        g_mutex_free(self->lock);
        self->lock = NULL;
    }
}

/* ===========================================================================
 * FUNCTION : TwcH264Sei_Start
 * ADDRESS  : 0x0042ca10 .. 0x0042ca51   (IDA ea 0x42ca10)
 * SOURCE   : ../I2jGstLib/TwcH264Sei.c:70
 * SUMMARY  : Install the parse hook on the h264parse element ("twc-hook"
 *            property -> {TwcH264Sei_parse_hook_func, self}).
 * NOTE     : the hook record is built on the stack here exactly as in the
 *            binary (the parser copies what it needs at set time).
 * ========================================================================= */
void TwcH264Sei_Start(TwcH264Sei *self, GstElement *videoParser)
{
    TwcH264SeiHookRec hp;        /* raw: _DWORD hp[5] at [ebp-14h] */

    self->videoParser = videoParser;
    hp.func = TwcH264Sei_parse_hook_func;
    hp.client_data = (guint8 *)self;
    g_object_set(videoParser, "twc-hook", &hp, NULL);
}

/* ===========================================================================
 * FUNCTION : TwcH264Sei_Stop
 * ADDRESS  : 0x0042ca54 .. 0x0042ca95   (IDA ea 0x42ca54)
 * SOURCE   : ../I2jGstLib/TwcH264Sei.c:89
 * SUMMARY  : Remove the hook ("twc-hook" -> NULL) and forget the parser.
 * ========================================================================= */
void TwcH264Sei_Stop(TwcH264Sei *self)
{
    GstElement *videoParser = self->videoParser;

    if (videoParser != NULL) {
        g_object_set(videoParser, "twc-hook", NULL, NULL);
        self->videoParser = NULL;
    }
}

/* ===========================================================================
 * FUNCTION : TwcH264Sei_GetPtsAndVitc
 * ADDRESS  : 0x0042ca98 .. 0x0042caed   (IDA ea 0x42ca98)
 * SOURCE   : ../I2jGstLib/TwcH264Sei.c:238
 * SUMMARY  : Copy out the latest {PTS,VITC}; returns TRUE only once more than
 *            2 VITCs have been seen (i.e. the value is trustworthy).
 * ========================================================================= */
gboolean TwcH264Sei_GetPtsAndVitc(TwcH264Sei *self, TwcPtsAndVitc *curPtsAndVitc)
{
    if (self->lock == NULL)
        return FALSE;
    g_mutex_lock(self->lock);
    *curPtsAndVitc = self->curPtsAndVitc;
    g_mutex_unlock(self->lock);
    return self->num_vitc > 2;
}
