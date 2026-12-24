/* TwcTsEsSrc.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/TwcTsEsSrc.h, decl lines 25..159).
 *
 * Purpose: GObject helper "TwcTsEsSrc" -- builds a receive branch
 *
 *   twctssrc (TwcTsSrc: UDP-in TS source, "twctssrc", with per-PID star-data
 *   UDP extraction)  ->  [queue]  ->  twctsdemux (TWC TS demux)
 *
 * inside a GstBin and forwards demuxed elementary streams to the caller as
 * ghost pads ("EsSrcPid_<pid>") plus a DPI ghost pad ("dpi_src").  Demux
 * "pad-added"/"pad-removed" signals are converted to the TwcTsEsSrcCbp
 * callback so the owning decode bin can link/unlink pads (video, audio, DPI).
 *
 * Class vtable (original :127): one virtual `open(TwcTsEsSrc *)` at class
 * offset +68 (slot 17), implemented by `_open` (0x0045b3ec) in the .c.
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/TwcTsEsSrc.c
 * (15 functions at 0x0045afe0..0x0045ba5a).  Instance "struct _TwcTsEsSrc"
 * (size 208) below is DWARF-exact.
 */
#ifndef TWC_TS_ES_SRC_H
#define TWC_TS_ES_SRC_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcDecodeBin.h"   /* TwcDecodeBinPt, TwcDecodeBinInOpt,
                             * TwcDecodeBinPadTypeAndPidFromName() */
#include "TwcTsMpe.h"       /* TwcTsMpeFilter */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif


/* Callback event ids (original TwcTsEsSrc.h:32).  Body canonicalized to the
 * umbrella's tag _twcanon_15ba24; typedef split out (F1 dedupe). */
#ifndef TWCTAG__twcanon_15ba24_DEFINED
#define TWCTAG__twcanon_15ba24_DEFINED
enum _twcanon_15ba24 {
    TwcTsEsSrcCbe_PadAdded   = 0,
    TwcTsEsSrcCbe_PadRemoved = 1,
    TwcTsEsSrcCbe_           = 2
};
#endif /* TWCTAG__twcanon_15ba24_DEFINED */
#ifndef TWCTYPE_TwcTsEsSrcCbe_DEFINED
#define TWCTYPE_TwcTsEsSrcCbe_DEFINED
typedef enum _twcanon_15ba24 TwcTsEsSrcCbe;
#endif /* TWCTYPE_TwcTsEsSrcCbe_DEFINED */

/* Callback parameter blocks (original :44 / :52); union at :42 */
#ifndef TWCTAG_TwcTsEsSrcCbp_PadAdded_DEFINED
#define TWCTAG_TwcTsEsSrcCbp_PadAdded_DEFINED
struct TwcTsEsSrcCbp_PadAdded {
    TwcDecodeBinPt padType;   /* +0  */
    int  pgm;                 /* +4  */
    int  pid;                 /* +8  */
    GstPad * pad;             /* +12 */
};
#endif /* TWCTAG_TwcTsEsSrcCbp_PadAdded_DEFINED */
#ifndef TWCTYPE_TwcTsEsSrcCbp_PadAdded_DEFINED
#define TWCTYPE_TwcTsEsSrcCbp_PadAdded_DEFINED
typedef struct TwcTsEsSrcCbp_PadAdded TwcTsEsSrcCbp_PadAdded;
#endif /* TWCTYPE_TwcTsEsSrcCbp_PadAdded_DEFINED */

#ifndef TWCTAG_TwcTsEsSrcCbp_PadRemoved_DEFINED
#define TWCTAG_TwcTsEsSrcCbp_PadRemoved_DEFINED
struct TwcTsEsSrcCbp_PadRemoved {
    TwcDecodeBinPt padType;   /* +0  */
    int  pgm;                 /* +4  */
    int  pid;                 /* +8  */
    GstPad * pad;             /* +12 */
};
#endif /* TWCTAG_TwcTsEsSrcCbp_PadRemoved_DEFINED */
#ifndef TWCTYPE_TwcTsEsSrcCbp_PadRemoved_DEFINED
#define TWCTYPE_TwcTsEsSrcCbp_PadRemoved_DEFINED
typedef struct TwcTsEsSrcCbp_PadRemoved TwcTsEsSrcCbp_PadRemoved;
#endif /* TWCTYPE_TwcTsEsSrcCbp_PadRemoved_DEFINED */

#ifndef TWCTYPE_TwcTsEsSrcCbp_DEFINED
#define TWCTYPE_TwcTsEsSrcCbp_DEFINED
typedef union _TwcTsEsSrcCbp {             /* original :60, size 16 */
    TwcTsEsSrcCbp_PadAdded   PadAdded;
    TwcTsEsSrcCbp_PadRemoved PadRemoved;
} TwcTsEsSrcCbp;
#endif /* TWCTYPE_TwcTsEsSrcCbp_DEFINED */

/* Star-data (MPE/Udp) PID extraction record (original :65, size 12) */

/* Stats indices (original :156) -- single dummy member in this build. */



/* --- API (prototype locations = original header decl lines) -------------- */
GType        twc_ts_es_src_get_type(void);
TwcTsEsSrc * twc_ts_es_src_new(void);
void         twc_ts_es_src_destroy(TwcTsEsSrc *self);
gboolean     twc_ts_es_src_open(TwcTsEsSrc *self);            /* vfunc call */
GstPad *     twc_ts_es_src_get_pad(TwcTsEsSrc *self, GstPad *pad, int pid);
void         twc_ts_es_src_install_star_pid(TwcTsEsSrc *self, int pid,
                                            TwcTsMpeFilter *filters,
                                            int numFilters);
guint32 *    twc_ts_es_src_get_stats_ptr(TwcTsEsSrc *self,
                                         TwcTsEsSrcStatsIx ix);

#ifdef __cplusplus
}
#endif
#endif /* TWC_TS_ES_SRC_H */
