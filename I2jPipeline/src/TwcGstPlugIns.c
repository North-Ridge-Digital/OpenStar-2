/* ===========================================================================
 * TwcGstPlugIns.c -- TWC in-house GStreamer element registration table.
 *
 * Purpose in the pipeline
 * -----------------------
 * Central switchboard that registers the static TWC plugin elements ("TwcGst"
 * in-house elements shipped in I2jGstLib / TwcGstSdk) with the GStreamer
 * element registry.  The caller (I2JPipeline.c) passes a guint64 bitmask of
 * feature groups; each set bit triggers the corresponding twc_*_install()
 * function (each defined in its element's own CU and calling
 * gst_element_register()/GST_ELEMENT_DEFINE there).
 *
 * ELEMENT / INSTALLER INVENTORY  (bit -> installer -> element(s))
 * ------------------------------------------------------------------
 * bit 0x000001  twc_film_mode_install()         film-mode / detail processor
 * bit 0x000002  (unused in this build)
 * bit 0x000004  twc_frame_mux_install()         frame mux (AV frame combiner)
 * bit 0x000008  twc_cirrus_sink_install()       Cirrus head-end sink
 * bit 0x000010  twc_gfx_src_install()           graphics source ("gvedit" input)
 *               twc_gfx_demux_install()         graphics demux
 * bit 0x000020  twc_udp_sink_install()          TWC UDP sink (ts-offset prop)
 * bit 0x000040  twc_audio_mixer_install()       live audio mixer
 * bit 0x000080  twc_mpegtsmux_install()         TWC MPEG-TS mux ("enc_mux":
 *               props prog-map, pat-interval, pmt-interval, alignment,
 *               dpi-pids, bitrate, debug-str, latency, launch-delay,
 *               flush-behind, dpi-immediate, dpi-duration, do-dual-dpi --
 *               property enum at ../I2jGstLib/mpegtsmux/mpegtsmux.c, matches
 *               the "element enc_mux" block of resources/props.cfg)
 * bit 0x000100  twc_input_selector_install()    sync input selector
 * bit 0x000200  twc_dby_enc_install()           Dolby (AC-3) encoder element
 * bit 0x000400  twc_ts_src_install()            TS source (UDP/file TS input)
 * bit 0x000800  twc_dby_dec_install()           Dolby decoder (GstDbyDec:
 *               DRC modes, stereo downmix)
 * bit 0x001000  twc_byte_swap_install()         byte-swap filter
 * bit 0x002000  twc_video_convert_install()     video convert ("gfx_vid_frame
 *               _convert" instance; prop chroma-type hd|sd -- see
 *               resources/props.cfg)
 * bit 0x004000  twc_nielsen_encoder_install()   Nielsen watermark encoder
 *               ("aud_nielsen_encoder"; prop watermark-type)
 * bit 0x008000  twc_msdkenc_install()          Intel Media SDK H.264 encoder
 *               ("TwcMSDKEnc"; Jr build only, I2J_HAVE_MSDK)
 * bit 0x010000  twc_video_ayuvtonv12_install()  AYUV -> NV12 converter
 * bit 0x020000  twc_video_mixer_install()       video mixer
 * bit 0x040000  twc_queue_install()             TWC queue element ("enc_mpeg
 *               _queue"/"enc_ts_queue"/... instances; props max-size-* leaky)
 * bit 0x080000  twc_audio_level_install()       audio level meter element
 * bit 0x100000  twc_video_scaler_install()     MSDK VPP scaler ("twcvideoscaler";
 *               Jr build only, I2J_HAVE_MSDK)
 * bit 0x200000  twc_mpegtsdemux_install()       TWC MPEG-TS demux
 *
 * (Element/property names marked "INFER" cross-reference the instance names in
 * resources/props.cfg and sibling CUs; the registration strings live in each
 * element's own CU and are not visible in this one.)
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 *          Jr: E:/Program Files (x86)/TWC/I2JrPipeline/I2jPipeline.exe,
 *          TwcGstPlugIns_Install @ 0x453714 .. 0x4538aa (decomp_raw/jr) -- the HD
 *          code plus the two I2J_HAVE_MSDK bits; the gaps in the HD DWARF decl
 *          lines (127 -> 145, 169 -> 187) are where the Jr declarations sit
 *          (136, 178).
 * CU     : ../I2jGstLib/TwcGstPlugIns.c  (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcGstPlugIns.c (Hex-Rays 9.4 export)
 * Function is __cdecl per DWARF (keyword dropped).  The installer prototypes
 * are DWARF declarations from ../I2jGstLib/TwcGstPlugIns.c (K&R-ish "..." in
 * the type dump = unprototyped in this CU).
 * =========================================================================== */

#include <glib.h>
#include "I2jBuildConfig.h"
#include "TwcGstPlugIns.h"

/* Installer entry points of the individual plugin CUs (each calls
 * gst_element_register for its element(s)).  DWARF lists these as
 * unprototyped declarations in ../I2jGstLib/TwcGstPlugIns.c (lines 22..187);
 * spelled "void fn(void)" here. */
extern void twc_film_mode_install(void);        /* .../TwcGstPlugIns.c:22  */
extern void twc_frame_mux_install(void);        /* .../TwcGstPlugIns.c:30  */
extern void twc_cirrus_sink_install(void);      /* .../TwcGstPlugIns.c:38  */
extern void twc_gfx_src_install(void);          /* .../TwcGstPlugIns.c:46  */
extern void twc_gfx_demux_install(void);        /* .../TwcGstPlugIns.c:47  */
extern void twc_udp_sink_install(void);         /* .../TwcGstPlugIns.c:56  */
extern void twc_audio_mixer_install(void);      /* .../TwcGstPlugIns.c:63  */
extern void twc_mpegtsmux_install(void);        /* .../TwcGstPlugIns.c:71  */
extern void twc_input_selector_install(void);   /* .../TwcGstPlugIns.c:79  */
extern void twc_dby_enc_install(void);          /* .../TwcGstPlugIns.c:87  */
extern void twc_ts_src_install(void);           /* .../TwcGstPlugIns.c:95  */
extern void twc_dby_dec_install(void);          /* .../TwcGstPlugIns.c:103 */
extern void twc_byte_swap_install(void);        /* .../TwcGstPlugIns.c:111 */
extern void twc_video_convert_install(void);    /* .../TwcGstPlugIns.c:119 */
extern void twc_nielsen_encoder_install(void);  /* .../TwcGstPlugIns.c:127 */
#ifdef I2J_HAVE_MSDK
extern void twc_msdkenc_install(void);          /* .../TwcGstPlugIns.c:136 (jr) */
#endif
extern void twc_video_ayuvtonv12_install(void); /* .../TwcGstPlugIns.c:145 */
extern void twc_video_mixer_install(void);      /* .../TwcGstPlugIns.c:153 */
extern void twc_queue_install(void);            /* .../TwcGstPlugIns.c:161 */
extern void twc_audio_level_install(void);      /* .../TwcGstPlugIns.c:169 */
#ifdef I2J_HAVE_MSDK
extern void twc_video_scaler_install(void);     /* .../TwcGstPlugIns.c:178 (jr) */
#endif
extern void twc_mpegtsdemux_install(void);      /* .../TwcGstPlugIns.c:187 */

/* ---------------------------------------------------------------------------
 * TwcGstPlugIns_Install  @ 0x4536a4 .. 0x45380e
 * (src ../I2jGstLib/TwcGstPlugIns.c:17)
 * Register every plugin group whose bit is set in 'flags' (inventory above).
 * Returns 0 unconditionally (install failures are not reported here).
 * --------------------------------------------------------------------------- */
int TwcGstPlugIns_Install(guint64 flags)
{
  if ( (flags & 1) != 0 )
    twc_film_mode_install();
  if ( (flags & 4) != 0 )
    twc_frame_mux_install();
  if ( (flags & 8) != 0 )
    twc_cirrus_sink_install();
  if ( (flags & 0x10) != 0 )
  {
    twc_gfx_src_install();
    twc_gfx_demux_install();
  }
  if ( (flags & 0x20) != 0 )
    twc_udp_sink_install();
  if ( (flags & 0x40) != 0 )
    twc_audio_mixer_install();
  if ( (flags & 0x80u) != 0LL )      /* 0x80: guint64 bit, zero-extends */
    twc_mpegtsmux_install();
  if ( (flags & 0x100) != 0 )
    twc_input_selector_install();
  if ( (flags & 0x200) != 0 )
    twc_dby_enc_install();
  if ( (flags & 0x400) != 0 )
    twc_ts_src_install();
  if ( (flags & 0x800) != 0 )
    twc_dby_dec_install();
  if ( (flags & 0x1000) != 0 )
    twc_byte_swap_install();
  if ( (flags & 0x2000) != 0 )
    twc_video_convert_install();
  if ( (flags & 0x4000) != 0 )
    twc_nielsen_encoder_install();
#ifdef I2J_HAVE_MSDK
  if ( (flags & 0x8000) != 0 )
    twc_msdkenc_install();
#endif
  if ( (flags & 0x10000) != 0 )
    twc_video_ayuvtonv12_install();
  if ( (flags & 0x20000) != 0 )
    twc_video_mixer_install();
  if ( (flags & 0x40000) != 0 )
    twc_queue_install();
  if ( (flags & 0x80000) != 0 )
    twc_audio_level_install();
#ifdef I2J_HAVE_MSDK
  if ( (flags & 0x100000) != 0 )
    twc_video_scaler_install();
#endif
  if ( (flags & 0x200000) != 0 )
    twc_mpegtsdemux_install();
  return 0;
}
