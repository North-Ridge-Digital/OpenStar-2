/* TwcEncoderOutMgr.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/TwcEncoderOutMgr.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * Encoder output manager: builds an encode leg -- video encoder (Intel
 * QuickSync TwcMSDKEnc or avenc_mpeg2video) + audio encoder (TWC Dolby
 * twc_dby_enc or avenc_ac3) with a Dolby-metadata sidechain and optional
 * Nielsen watermarking -- and links its ES outputs into a TwcEss (elementary
 * stream mux -> UDP/RTP/file, see TwcEncoderOutMgrDest).  Up to 3 instances
 * live in I2JPipeline.encoder_out_mgrs[] (HD/SD/extra), each named with its
 * inst_no suffix "_%d".
 *
 * ELEMENT CONTRACT (twc_encoder_out_mgr_open; names carry the inst_no suffix):
 *   video (do_video):
 *     queue "enc_vid_frame_queue_%d"
 *       -> (opt&TwcAyuvToNv12 ? twcvideoayuvtonv12 "enc_vid_cvt_%d"
 *            ("pad-bottom"=pad_bottom, "trim-left"=<decomp tail>)
 *          : videoconvert "enc_vid_cvt_%d")
 *       -> queue "enc_vid_frame_queue_fc_%d" (max-size-buffers 4)
 *       -> (opt&QuickSync ? TwcMSDKEnc "enc_vid_enc_%d"
 *            ("use-software"=1 when opt&QuickSyncSw,
 *             "target-bitrate"=vid_bitrate, "dar"=<decomp tail>)
 *          : avenc_mpeg2video "enc_vid_enc_%d" ("bitrate"=vid_bitrate))
 *       -> queue "enc_mpeg_queue_%d"   (vid_mpeg_queue; "src" -> TwcEss video)
 *   audio (do_audio & 3):
 *     queue "enc_aud_frame_queue_%d" (max-size-buffers 0)
 *       [-> twcaudiolevel "enc_aud_level_%d" ("gain"; when aud_gain >= 0)]
 *       [-> TwcNielsenEncoder "aud_niel_enc_%d" ("sid", "watermark-type";
 *            when nielsenOpt; deferred SID switches via a52_probe)]
 *       -> audioconvert "enc_aud_cvt_%d"
 *       -> ((do_audio&2) ? twc_dby_enc : avenc_ac3) "enc_aud_enc_%d"
 *            ("bitrate"=aud_bitrate, "coding-mode"=<decomp tail>,
 *             "bitstream-mode"=aud_bsmod when >= 0)
 *       -> tee "enc_ac3_tee_%d" ("pull-mode"=0)
 *       -> queue "enc_ac3_queue_%d"      ("src" -> TwcEss audio)
 *       -> queue "enc_ac3_queue_dupe_%d" (when num_audio_em > 1;
 *            "src" -> TwcEss TWC_ESS_PAD_ID_AUD_EM_DUPE)
 *   TwcOutMgr pads (get_pad): VID = vid_frame_queue sink,
 *     AUD = aud_frame_queue sink (only when enabled and num_audio_em == 0),
 *     AUD_EM = same sink (only when num_audio_em > 0),
 *     DPI = cached TwcEss DPI pad (twc_ess_get_pad).
 *
 * AUDIO OPTION BITS (do_audio, enum TwcEncoderOutMgr_AudOpt):
 *   1 Old  : legacy encoder path,  2 New : twc_dby_enc (Dolby),
 *   4 NoMd : ignore Dolby metadata sidechain,  8 LogMd : log metadata updates.
 * VIDEO OPTION BITS (opt, enum TwcEncoderOutMgr_Opt):
 *   1 QuickSync (TwcMSDKEnc), 2 QuickSyncSw ("use-software"),
 *   4 TwcUdpSink, 8 TwcAyuvToNv12 (twcvideoayuvtonv12 converter).
 *
 * KEY STRUCTURES: TwcEncoderOutMgr (DWARF _TwcEncoderOutMgr,
 * TwcEncoderOutMgr.h:24/75, size 200), TwcOutMgr/TwcOutMgrClass base
 * (../I2jGstLib/TwcOutMgr.h:43/52), TwcA52MetaQueueConsumer at +176.
 *
 * GObject type "TwcEncoderOutMgr", static TwcOutMgr subclass (class 100 B,
 * instance 200 B).
 */
#ifndef TWC_ENCODER_OUT_MGR_H
#define TWC_ENCODER_OUT_MGR_H

#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- TwcOutMgr base (real reconstructed header) ------------------------ */
#include "TwcOutMgr.h"
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */
#ifndef TWC_OUT_MGR_BASE_DEFINED
#define TWC_OUT_MGR_BASE_DEFINED
#if 0  /* superseded by include/TwcOutMgr.h (kept for provenance reference) */

/* ../I2jGstLib/TwcOutMgr.h:32 (enum _twcanon_12c86). */

/* _TwcOutMgr -- ../I2jGstLib/TwcOutMgr.h:43 (size 16). */

/* _TwcOutMgrClass -- ../I2jGstLib/TwcOutMgr.h:52 (size 100). */
#endif /* provenance copy */
#endif /* TWC_OUT_MGR_BASE_DEFINED */

#include "TwcEss.h"            /* TwcEss + TwcEssPadId */
#include "TwcA52MetaQueue.h"   /* TwcA52MetaQueueConsumer (embedded at +176) */


/* Output destination -- ../I2jGstLib/TwcEncoderOutMgr.h:33 (enum _twcanon_1b84fa). */

/* Video options -- ../I2jGstLib/TwcEncoderOutMgr.h:45 (enum _twcanon_21753). */
#ifndef TWCTYPE_TwcEncoderOutMgrOpt_DEFINED
#define TWCTYPE_TwcEncoderOutMgrOpt_DEFINED
typedef enum _twcanon_21753 TwcEncoderOutMgrOpt;
#endif /* TWCTYPE_TwcEncoderOutMgrOpt_DEFINED */

/* Audio options -- ../I2jGstLib/TwcEncoderOutMgr.h:56 (enum _twcanon_217ff). */
#ifndef TWCTYPE_TwcEncoderOutMgrAudOpt_DEFINED
#define TWCTYPE_TwcEncoderOutMgrAudOpt_DEFINED
typedef enum _twcanon_217ff TwcEncoderOutMgrAudOpt;
#endif /* TWCTYPE_TwcEncoderOutMgrAudOpt_DEFINED */

/* TwcEncoderOutMgr -- ../I2jGstLib/TwcEncoderOutMgr.h:24/75 (size 200). */

/* TwcEncoderOutMgrClass -- ../I2jGstLib/TwcEncoderOutMgr.h:129 (size 100). */

#define TWC_TYPE_ENCODER_OUT_MGR (twc_encoder_out_mgr_get_type())

GType                 twc_encoder_out_mgr_get_type(void);
TwcEncoderOutMgr    * twc_encoder_out_mgr_new(void);
gboolean              twc_encoder_out_mgr_link_pad_to_ess(TwcEncoderOutMgr *self,
                                                          TwcEss *ess, TwcEssPadId padId,
                                                          int pgm, int pid);

#ifdef __cplusplus
}
#endif
#endif /* TWC_ENCODER_OUT_MGR_H */
