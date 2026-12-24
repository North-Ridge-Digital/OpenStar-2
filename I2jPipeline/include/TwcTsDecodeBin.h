/* TwcTsDecodeBin.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/TwcTsDecodeBin.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * Transport-stream decode bin: a GObject helper that stacks a TwcTsEsSrc
 * (UDP/TS source + program/PID selection + Star-Data MPE filters) and a
 * TwcEsDecodeBin (ES decoders/mixers) into one GstBin and re-exposes their pads
 * as ghost pads.  This is one "broadcast input" leg of I2JPipeline (the TS
 * flavor; cf. TwcBarAvBin for bars, TwcFileDecodeBin for files).
 *
 * BIN/PAD CONTRACT (built in twc_ts_decode_bin_open, the class `open` vfunc):
 *   bin name             : self->name (+ self->sfx on children)
 *   ghost pad "vid_src"  : from EsDecodeBin->vid_out_pad
 *   ghost pad "aud_src"  : from EsDecodeBin->aud_out_pad (only if bcstAudio)
 *   ghost pad "dpi_src"  : from TsEsSrc->dpi_out_pad (only if dpiInPids)
 *   child bins           : TwcTsEsSrc named "TsEsSrc", TwcEsDecodeBin named
 *                          "EsDecodeBin" (built by their own *_open)
 *
 * CLIENT CALLBACK CONTRACT (self->client_cb(self->client_ptr, reason, prms)):
 *   reason 0: video pad linked            (prms = pid)
 *   reason 1: audio pad linked            (prms = pid)
 *   reason 3: linked pad removed/lost     (prms = 0)
 * PadAdded handling only accepts PIDs matching bcstInVidPid / bcstInAudPid
 * (when nonzero) on program bcstPgm.
 *
 * KEY STRUCTURES: TwcTsDecodeBin (DWARF _TwcTsDecodeBin, TwcTsDecodeBin.h:26/42,
 * size 200), TwcTsDecodeBinClass (vfunc open at +68), TwcTsEsSrcCbp union.
 *
 * GObject type "TwcTsDecodeBin", static subclass of GstBin (GType 80 in this
 * build).  NOTE: twc_ts_decode_bin_get_stats_ptr is a STUB in the binary --
 * every call returns the same dummy counter (DWARF static dummy0_46396).
 */
#ifndef TWC_TS_DECODE_BIN_H
#define TWC_TS_DECODE_BIN_H

#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "TwcDecodeBin.h"     /* TwcDecodeBinPt/InOpt/Cb (external) */
#include "TwcTsEsSrc.h"        /* TwcTsEsSrc + TwcTsEsSrcCbp (external) */
#include "TwcEsDecodeBin.h"    /* TwcEsDecodeBin (external) */
#include "TwcTsMpe.h"          /* TwcTsMpeFilter (external) */
#include "TwcCcQueue.h"        /* TwcCcQueue (external) */
#include "TwcA52MetaQueue.h"   /* TwcA52MetaQueue (external) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */


/* Reason codes for TwcTsEsSrc->client_cb (from TwcTsEsSrc.c semantics). */
enum {
    TWC_TS_ES_SRC_CB_PAD_ADDED   = 0,
    TWC_TS_ES_SRC_CB_PAD_GONE    = 1,
};

/* TwcTsDecodeBin -- ../I2jGstLib/TwcTsDecodeBin.h:26/42 (size 200). */

/* TwcTsDecodeBinClass -- ../I2jGstLib/TwcTsDecodeBin.h:106/107 (size 72). */

/* Stats index enum -- ../I2jGstLib/TwcTsDecodeBin.h:132 (stub: single value). */

#define TWC_TYPE_TS_DECODE_BIN          (twc_ts_decode_bin_get_type())
#define TWC_TS_DECODE_BIN_GET_CLASS(o)  ((TwcTsDecodeBinClass *)G_OBJECT_GET_CLASS(o))

GType            twc_ts_decode_bin_get_type(void);
TwcTsDecodeBin * twc_ts_decode_bin_new(void);
void             twc_ts_decode_bin_destroy(TwcTsDecodeBin *self);
void             twc_ts_decode_bin_install_star_pid(TwcTsDecodeBin *self, int pid,
                                                    TwcTsMpeFilter *filters, int numFilters);
gboolean         twc_ts_decode_bin_open(TwcTsDecodeBin *self);
guint32 *        twc_ts_decode_bin_get_stats_ptr(TwcTsDecodeBin *self,
                                                 TwcTsDecodeBinStatsIx ix); /* STUB */

#ifdef __cplusplus
}
#endif
#endif /* TWC_TS_DECODE_BIN_H */
