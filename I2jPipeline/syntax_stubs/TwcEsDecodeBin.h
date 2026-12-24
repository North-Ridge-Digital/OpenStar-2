/* SYNTAX-GATE STUB -- PROVISIONAL.  Owner: the refine group of
 * ../I2jGstLib/TwcEsDecodeBin.c.  DWARF-derived declarations for syntax
 * checking only; canonical file: include/TwcEsDecodeBin.h (wins once
 * present).  The member list below is the DWARF struct (TwcEsDecodeBin.h:35,
 * size 752) with its tail types stubbed to opaque blobs. */
#ifndef STUB_TWCESDECODEBIN_H
#define STUB_TWCESDECODEBIN_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcDecodeBin.h"
#include "TwcCcQueue.h"
#include "TwcA52MetaQueue.h"
#include "TwcA52MdCapture.h"

typedef struct _TwcEsDecodeBin TwcEsDecodeBin;
typedef struct { unsigned char opaque[216]; } TwcMpegUserData;  /* TwcMpegUserData.h */
typedef struct { unsigned char opaque[184]; } TwcH264Sei;       /* TwcH264Sei.h */

struct _TwcEsDecodeBin {
    GObject base;                /* +0 */
    char * name;                 /* +12 */
    char * sfx;                  /* +16 */
    int client_ix;               /* +20 */
    int frame_width;             /* +24 */
    int frame_height;            /* +28 */
    int aspectNum;               /* +32 */
    int aspectDen;               /* +36 */
    int use;                     /* +40 */
    TwcDecodeBinInOpt opts;      /* +44 */
    int useFilmMode;             /* +48 */
    int videoScaleOpt;           /* +52 */
    int useVideoBox;             /* +56 */
    int bcstAudio;               /* +60 */
    int downMixOpt;              /* +64 */
    int h264;                    /* +68 */
    GstCaps * vid_out_caps;      /* +72 */
    GstCaps * aud_out_caps;      /* +76 */
    double dropVid;              /* +80 */
    double dropAud;              /* +88 */
    TwcCcQueue * ccQueue;        /* +96 */
    TwcA52MetaQueue * a52MdQueue;/* +100 */
    int useOverlay;              /* +104 */
    guint64 out_queue_min_delay; /* +112 */
    int postScaleOpt;            /* +120 */
    GstElement * bin;            /* +124 */
    GstPad * vid_in_pad;         /* +128 */
    GstPad * aud_in_pad;         /* +132 */
    GstPad * vid_out_pad;        /* +136 */
    GstPad * aud_out_pad;        /* +140 */
    /* +144.. : ccQueueSrc, a52MdQueueSrc, decode-chain elements, twc
     * parser/decoder/film-mode/convert/scaler chain, A/52 + VBI capture
     * (TwcMpegUserData +296, TwcH264Sei +512, TwcA52MdCapture +696) --
     * owned by include/TwcEsDecodeBin.h. */
};

TwcEsDecodeBin *twc_es_decode_bin_new(void);
void twc_es_decode_bin_open(TwcEsDecodeBin *self);
void twc_es_decode_bin_destroy(TwcEsDecodeBin *self);

#endif
