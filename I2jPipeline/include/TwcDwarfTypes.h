/* TwcDwarfTypes.h -- GENERATED umbrella of the shared DWARF type universe.
 * Source: include_raw/hd/types_twc.h + types_enums.h + types_external.h (DWARF
 * .debug_info of I2JPipeline.exe); regenerate with
 *   python -I scripts/gen_dwarf_types.py
 * Every definition is wrapped in its TWCTYPE_<Name>_DEFINED /
 * TWCTAG_<tag>_DEFINED guard -- the same guards the per-CU headers and
 * syntax_stubs/dwarf_prelude.h use -- so whichever definition is seen first
 * wins and later copies are skipped.  Include this before any per-CU type
 * copy to keep the headers consistent as a set (defect class F1).
 *
 * Scope: TWC-owned and vendor-SDK types only.  GLib/GStreamer/MinGW system
 * types are deliberately NOT redefined here (include_raw/hd/types_external.h
 * lists them; the real SDK headers own them).  Anonymous DWARF tags are
 * spelled _twcanon_<hex> (the tree's canonical form of the dumps' _anon_<hex>).
 * Each declaration keeps its DWARF decl_file:decl_line provenance.
 */
#pragma once

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601   /* PIP_ADAPTER_ADDRESSES & friends */
#endif
#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>
/* GStreamer 1.0.7 has no gst/base/base.h: the base-library headers the
 * original CUs used (DWARF decl_file C:/MinGW/include/gstreamer-1.0/gst/base/) */
#include <gst/base/gstadapter.h>
#include <gst/base/gstbasesink.h>
#include <gst/base/gstbasesrc.h>
#include <gst/base/gstbasetransform.h>
#include <gst/base/gstbytereader.h>
#include <gst/base/gstcollectpads.h>
#include <gst/base/gstpushsrc.h>
#include <gst/audio/audio.h>
#include <gst/video/video.h>
#include <gst/audio/gstaudioencoder.h>   /* not pulled in by audio.h/video.h in 1.0.7 */
#include <gst/audio/gstaudiodecoder.h>
#include <gst/video/gstvideofilter.h>
#include <gst/video/gstvideoencoder.h>
#include <stdio.h>
#include <winsock2.h>   /* iptypes.h guards its structs on _WINSOCK2API_ */
#include <windows.h>
#include <iptypes.h>
#include <iphlpapi.h>

/* ---- enumeration bodies (DW_TAG_enumeration_type)
 *      identical CU duplicates merged to one body; file-local enums with
 *      colliding enumerator names (PROP_ , ARG_ , SIGNAL_ property ordinals)
 *      deliberately NOT defined here -- they stay .c-local (C gives
 *      enumerators TU scope) ---- */

#ifndef TWCTAG_TsMuxStreamState_DEFINED
#define TWCTAG_TsMuxStreamState_DEFINED
enum TsMuxStreamState {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:90 */
    TSMUX_STREAM_STATE_HEADER = 0,
    TSMUX_STREAM_STATE_PACKET = 1,
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:90 */
#endif /* TWCTAG_TsMuxStreamState_DEFINED */

#ifndef TWCTAG_TsMuxStreamType_DEFINED
#define TWCTAG_TsMuxStreamType_DEFINED
enum TsMuxStreamType {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:89 */
    TSMUX_ST_RESERVED = 0,
    TSMUX_ST_VIDEO_MPEG1 = 1,
    TSMUX_ST_VIDEO_MPEG2 = 2,
    TSMUX_ST_AUDIO_MPEG1 = 3,
    TSMUX_ST_AUDIO_MPEG2 = 4,
    TSMUX_ST_PRIVATE_SECTIONS = 5,
    TSMUX_ST_PRIVATE_DATA = 6,
    TSMUX_ST_MHEG = 7,
    TSMUX_ST_DSMCC = 8,
    TSMUX_ST_H222_1 = 9,
    TSMUX_ST_AUDIO_AAC = 15,
    TSMUX_ST_VIDEO_MPEG4 = 16,
    TSMUX_ST_VIDEO_H264 = 27,
    TSMUX_ST_PS_AUDIO_AC3 = 129,
    TSMUX_ST_PS_AUDIO_DTS = 138,
    TSMUX_ST_PS_AUDIO_LPCM = 139,
    TSMUX_ST_PS_DVB_SUBPICTURE = 140,
    TSMUX_ST_PS_TELETEXT = 141,
    TSMUX_ST_PS_DVD_SUBPICTURE = 255,
    TSMUX_ST_VIDEO_DIRAC = 209,
    TSMUX_ST_TWC_DPI = 210,
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:89 */
#endif /* TWCTAG_TsMuxStreamType_DEFINED */

#ifndef TWCTAG__GstQueueLeaky_DEFINED
#define TWCTAG__GstQueueLeaky_DEFINED
enum _GstQueueLeaky {  /* ../I2jGstLib/TwcQueue.h:53 */
    GST_QUEUE_NO_LEAK = 0,
    GST_QUEUE_LEAK_UPSTREAM = 1,
    GST_QUEUE_LEAK_DOWNSTREAM = 2,
};  /* ../I2jGstLib/TwcQueue.h:53 */
#endif /* TWCTAG__GstQueueLeaky_DEFINED */

#ifndef TWCTAG__twcanon_4e6d_DEFINED
#define TWCTAG__twcanon_4e6d_DEFINED
enum _twcanon_4e6d {  /* ../I2jGstLib/TwcPadMonitor.h:12 */
    TwcPadMonitorFlags_LogTimes = 1,
    TwcPadMonitorFlags_NoLogJump = 2,
    TwcPadMonitorFlags_PtsAdj = 4,
    TwcPadMonitorFlags_ = 5,
};  /* ../I2jGstLib/TwcPadMonitor.h:12 */
#endif /* TWCTAG__twcanon_4e6d_DEFINED */

#ifndef TWCTAG__twcanon_82c8_DEFINED
#define TWCTAG__twcanon_82c8_DEFINED
enum _twcanon_82c8 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:106 */
    TwcVizGstClientRole_Pipeline = 0,
    TwcVizGstClientRole_Viz = 1,
    TwcVizGstClientRole_Observer = 2,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:106 */
#endif /* TWCTAG__twcanon_82c8_DEFINED */

#ifndef TWCTAG__twcanon_da4f_DEFINED
#define TWCTAG__twcanon_da4f_DEFINED
enum _twcanon_da4f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:82 */
    TwcShmRpcFilePlayerFmt_Default = 0,
    TwcShmRpcFilePlayerFmt_Sd704 = 1,
    TwcShmRpcFilePlayerFmt_Sd720 = 2,
    TwcShmRpcFilePlayerFmt_Hd = 3,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:82 */
#endif /* TWCTAG__twcanon_da4f_DEFINED */

#ifndef TWCTAG__twcanon_daf1_DEFINED
#define TWCTAG__twcanon_daf1_DEFINED
enum _twcanon_daf1 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:90 */
    TwcShmRpcFilePlayerEnc_Default = 0,
    TwcShmRpcFilePlayerEnc_Mpeg2 = 1,
    TwcShmRpcFilePlayerEnc_H264 = 2,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:90 */
#endif /* TWCTAG__twcanon_daf1_DEFINED */

#ifndef TWCTAG__twcanon_db76_DEFINED
#define TWCTAG__twcanon_db76_DEFINED
enum _twcanon_db76 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:97 */
    TwcShmRpcFilePlayerFlags_UseId = 1,
    TwcShmRpcFilePlayerFlags_Load = 2,
    TwcShmRpcFilePlayerFlags_Play = 4,
    TwcShmRpcFilePlayerFlags_ = 5,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:97 */
#endif /* TWCTAG__twcanon_db76_DEFINED */

#ifndef TWCTAG__twcanon_dced_DEFINED
#define TWCTAG__twcanon_dced_DEFINED
enum _twcanon_dced {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:129 */
    TwcShmRpcSwitchProgramFlag_None = 0,
    TwcShmRpcSwitchProgramFlag_Nielsen = 1,
    TwcShmRpcSwitchProgramFlag_Broadcast = 2,
    TwcShmRpcSwitchProgramFlag_Immediate = 4,
    TwcShmRpcSwitchProgramFlag_ = 8,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:129 */
#endif /* TWCTAG__twcanon_dced_DEFINED */

#ifndef TWCTAG__twcanon_ddcc_DEFINED
#define TWCTAG__twcanon_ddcc_DEFINED
enum _twcanon_ddcc {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:138 */
    TwcShmRpcSwitchProgramRc_OK = 0,
    TwcShmRpcSwitchProgramRc_NotNeeded = -1,
    TwcShmRpcSwitchProgramRc_BadPgm = 1,
    TwcShmRpcSwitchProgramRc_Timeout = 2,
    TwcShmRpcSwitchProgramRc_Error = 3,
    TwcShmRpcSwitchProgramRc_ = 4,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:138 */
#endif /* TWCTAG__twcanon_ddcc_DEFINED */

#ifndef TWCTAG__twcanon_12c86_DEFINED
#define TWCTAG__twcanon_12c86_DEFINED
enum _twcanon_12c86 {  /* ../I2jGstLib/TwcOutMgr.h:32 */
    TWC_OUT_MGR_PAD_ID_VID = 0,
    TWC_OUT_MGR_PAD_ID_AUD = 1,
    TWC_OUT_MGR_PAD_ID_DPI = 2,
    TWC_OUT_MGR_PAD_ID_AUD_EM = 3,
    TWC_OUT_MGR_PAD_ID_N = 4,
};  /* ../I2jGstLib/TwcOutMgr.h:32 */
#endif /* TWCTAG__twcanon_12c86_DEFINED */

#ifndef TWCTAG__twcanon_17477_DEFINED
#define TWCTAG__twcanon_17477_DEFINED
enum _twcanon_17477 {  /* ../I2jGstLib/TwcLocalOutMgr.h:29 */
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_AUTO = 0,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_FILE = 1,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_FAKE = 2,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_D3D = 3,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_N = 4,
};  /* ../I2jGstLib/TwcLocalOutMgr.h:29 */
#endif /* TWCTAG__twcanon_17477_DEFINED */

#ifndef TWCTAG__twcanon_1755a_DEFINED
#define TWCTAG__twcanon_1755a_DEFINED
enum _twcanon_1755a {  /* ../I2jGstLib/TwcLocalOutMgr.h:40 */
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_NONE = 0,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_WAVEFORM = 1,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_AUTO = 2,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_FAKE = 3,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_N = 4,
};  /* ../I2jGstLib/TwcLocalOutMgr.h:40 */
#endif /* TWCTAG__twcanon_1755a_DEFINED */

#ifndef TWCTAG__twcanon_21317_DEFINED
#define TWCTAG__twcanon_21317_DEFINED
enum _twcanon_21317 {  /* ../I2jGstLib/TwcEss.h:32 */
    TWC_ESS_PAD_ID_VID = 0,
    TWC_ESS_PAD_ID_AUD = 1,
    TWC_ESS_PAD_ID_DPI = 2,
    TWC_ESS_PAD_ID_AUD_EM = 3,
    TWC_ESS_PAD_ID_AUD_EM_DUPE = 4,
    TWC_ESS_PAD_ID_N = 5,
};  /* ../I2jGstLib/TwcEss.h:32 */
#endif /* TWCTAG__twcanon_21317_DEFINED */

#ifndef TWCTAG__twcanon_21753_DEFINED
#define TWCTAG__twcanon_21753_DEFINED
enum _twcanon_21753 {  /* ../I2jGstLib/TwcEncoderOutMgr.h:45 */
    TwcEncoderOutMgr_Opt_QuickSync = 1,
    TwcEncoderOutMgr_Opt_QuickSyncSw = 2,
    TwcEncoderOutMgr_Opt_TwcUdpSink = 4,
    TwcEncoderOutMgr_Opt_TwcAyuvToNv12 = 8,
    TwcEncoderOutMgr_Opt_ = 9,
};  /* ../I2jGstLib/TwcEncoderOutMgr.h:45 */
#endif /* TWCTAG__twcanon_21753_DEFINED */

#ifndef TWCTAG__twcanon_217ff_DEFINED
#define TWCTAG__twcanon_217ff_DEFINED
enum _twcanon_217ff {  /* ../I2jGstLib/TwcEncoderOutMgr.h:56 */
    TwcEncoderOutMgr_AudOpt_Old = 1,
    TwcEncoderOutMgr_AudOpt_New = 2,
    TwcEncoderOutMgr_AudOpt_NoMd = 4,
    TwcEncoderOutMgr_AudOpt_LogMd = 8,
    TwcEncoderOutMgr_AudOpt_Enabled = 3,
    TwcEncoderOutMgr_AudOpt_ = 4,
};  /* ../I2jGstLib/TwcEncoderOutMgr.h:56 */
#endif /* TWCTAG__twcanon_217ff_DEFINED */

#ifndef TWCTAG__twcanon_2cf93_DEFINED
#define TWCTAG__twcanon_2cf93_DEFINED
enum _twcanon_2cf93 {  /* ../I2jGstLib/TwcMpeg.h:49 */
    TwcMpegParseUserDataFlags_AtscId = 1,
    TwcMpegParseUserDataFlags_Cc = 2,
    TwcMpegParseUserDataFlags_Vitc = 4,
    TwcMpegParseUserDataFlags_VitcBad = 8,
    TwcMpegParseUserDataFlags_VitcTooMany = 16,
    TwcMpegParseUserDataFlags_ = 17,
};  /* ../I2jGstLib/TwcMpeg.h:49 */
#endif /* TWCTAG__twcanon_2cf93_DEFINED */

#ifndef TWCTAG__twcanon_361d9_DEFINED
#define TWCTAG__twcanon_361d9_DEFINED
enum _twcanon_361d9 {  /* ../I2jGstLib/TwcDpiScte35.h:21 */
    TwcDpiScte35SpliceCmd_splice_null = 0,
    TwcDpiScte35SpliceCmd_splice_schedule = 4,
    TwcDpiScte35SpliceCmd_splice_insert = 5,
    TwcDpiScte35SpliceCmd_time_signal = 6,
    TwcDpiScte35SpliceCmd_bandwidth_resv = 7,
    TwcDpiScte35SpliceCmd_private_cmd = 255,
};  /* ../I2jGstLib/TwcDpiScte35.h:21 */
#endif /* TWCTAG__twcanon_361d9_DEFINED */

#ifndef TWCTAG__twcanon_368ab_DEFINED
#define TWCTAG__twcanon_368ab_DEFINED
enum _twcanon_368ab {  /* ../I2jGstLib/TwcFrameTestData.h:22 */
    TwcFrameTestDataGen_Cc = 1,
    TwcFrameTestDataGen_Vitc = 2,
    TwcFrameTestDataGen_Gpi = 4,
    TwcFrameTestDataGen_All = 255,
    TwcFrameTestDataGen_ = 256,
};  /* ../I2jGstLib/TwcFrameTestData.h:22 */
#endif /* TWCTAG__twcanon_368ab_DEFINED */

#ifndef TWCTAG__twcanon_37156_DEFINED
#define TWCTAG__twcanon_37156_DEFINED
enum _twcanon_37156 {  /* ../I2jGstLib/TwcFrameMux.h:49 */
    TwcFrameMuxAudio_Primary = 0,
    TwcFrameMuxAudio_EM = 1,
    TwcFrameMuxAudio_N = 2,
};  /* ../I2jGstLib/TwcFrameMux.h:49 */
#endif /* TWCTAG__twcanon_37156_DEFINED */

#ifndef TWCTAG__twcanon_371a5_DEFINED
#define TWCTAG__twcanon_371a5_DEFINED
enum _twcanon_371a5 {  /* ../I2jGstLib/TwcFrameMux.h:57 */
    TwcFrameMuxSampFmt_Unknown = 0,
    TwcFrameMuxSampFmt_Mono16 = 1,
    TwcFrameMuxSampFmt_Mono32 = 2,
    TwcFrameMuxSampFmt_Stereo16 = 3,
    TwcFrameMuxSampFmt_Stereo32 = 4,
    TwcFrameMuxSampFmt_N = 5,
};  /* ../I2jGstLib/TwcFrameMux.h:57 */
#endif /* TWCTAG__twcanon_371a5_DEFINED */

#ifndef TWCTAG__twcanon_37256_DEFINED
#define TWCTAG__twcanon_37256_DEFINED
enum _twcanon_37256 {  /* ../I2jGstLib/TwcFrameMux.h:70 */
    TwcFrameMuxSt_Initial = 0,
    TwcFrameMuxSt_Collected = 1,
    TwcFrameMuxSt_WaitAudio = 2,
    TwcFrameMuxSt_NewSeg = 3,
    TwcFrameMuxSt_Push = 4,
    TwcFrameMuxSt_Wait = 5,
};  /* ../I2jGstLib/TwcFrameMux.h:70 */
#endif /* TWCTAG__twcanon_37256_DEFINED */

#ifndef TWCTAG__twcanon_3732d_DEFINED
#define TWCTAG__twcanon_3732d_DEFINED
enum _twcanon_3732d {  /* ../I2jGstLib/TwcFrameMux.h:145 */
    TwcFrameMuxPadType_Video = 0,
    TwcFrameMuxPadType_Audio = 1,
    TwcFrameMuxPadType_EmAudio = 2,
    TwcFrameMuxPadType_Dpi = 3,
    TwcFrameMuxPadType_ = 4,
};  /* ../I2jGstLib/TwcFrameMux.h:145 */
#endif /* TWCTAG__twcanon_3732d_DEFINED */

#ifndef TWCTAG__twcanon_477e8_DEFINED
#define TWCTAG__twcanon_477e8_DEFINED
enum _twcanon_477e8 {  /* ../I2jGstLib/TwcCirrusOutMgr.h:38 */
    TwcCirrusOutMgrAudio_Primary = 0,
    TwcCirrusOutMgrAudio_EM = 1,
    TwcCirrusOutMgrAudio_N = 2,
};  /* ../I2jGstLib/TwcCirrusOutMgr.h:38 */
#endif /* TWCTAG__twcanon_477e8_DEFINED */

#ifndef TWCTAG__twcanon_5730f_DEFINED
#define TWCTAG__twcanon_5730f_DEFINED
enum _twcanon_5730f {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:24 */
    TwcVizGstAudFmt_22 = 0,
    TwcVizGstAudFmt_62_lr = 1,
    TwcVizGstAudFmt_62_dmx = 2,
    TwcVizGstAudFmt_66 = 3,
    TwcVizGstAudFmt_26 = 4,
    TwcVizGstAudFmt_ = 5,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:24 */
#endif /* TWCTAG__twcanon_5730f_DEFINED */

#ifndef TWCTAG__twcanon_5e88e_DEFINED
#define TWCTAG__twcanon_5e88e_DEFINED
enum _twcanon_5e88e {  /* ../I2jGstLib/TwcGfxDemux.h:28 */
    TwcGfxDemuxOpt_VitcHole = 1,
    TwcGfxDemuxOpt_VizHole = 2,
    TwcGfxDemuxOpt_ = 3,
};  /* ../I2jGstLib/TwcGfxDemux.h:28 */
#endif /* TWCTAG__twcanon_5e88e_DEFINED */

#ifndef TWCTAG__twcanon_65774_DEFINED
#define TWCTAG__twcanon_65774_DEFINED
enum _twcanon_65774 {  /* ../I2jGstLib/TwcLog.h:32 */
    TwcLogOpt_Gst = 1,
    TwcLogOpt_Stderr = 2,
    TwcLogOpt_Stdout = 4,
    TwcLogOpt_TodTime = 16,
    TwcLogOpt_GstTime = 32,
    TwcLogOpt_Detail = 64,
    TwcLogOpt_Object = 128,
    TwcLogOpt_Flush = 256,
    TwcLogDest_Console = 4095,
    TwcLogDest_File = 16773120,
    TwcLogOpt_Rotate = 16777216,
    TwcLogOpt_GstDefault = 33554432,
    TwcLogOpt_ = 33554433,
};  /* ../I2jGstLib/TwcLog.h:32 */
#endif /* TWCTAG__twcanon_65774_DEFINED */

#ifndef TWCTAG__twcanon_a2583_DEFINED
#define TWCTAG__twcanon_a2583_DEFINED
enum _twcanon_a2583 {  /* ../I2jGstLib/TwcH264Sei.c:10 */
    GST_H264_SEI_PIC_STRUCT_FRAME = 0,
    GST_H264_SEI_PIC_STRUCT_TOP_FIELD = 1,
    GST_H264_SEI_PIC_STRUCT_BOTTOM_FIELD = 2,
    GST_H264_SEI_PIC_STRUCT_TOP_BOTTOM = 3,
    GST_H264_SEI_PIC_STRUCT_BOTTOM_TOP = 4,
    GST_H264_SEI_PIC_STRUCT_TOP_BOTTOM_TOP = 5,
    GST_H264_SEI_PIC_STRUCT_BOTTOM_TOP_BOTTOM = 6,
    GST_H264_SEI_PIC_STRUCT_FRAME_DOUBLING = 7,
    GST_H264_SEI_PIC_STRUCT_FRAME_TRIPLING = 8,
};  /* ../I2jGstLib/TwcH264Sei.c:10 */
#endif /* TWCTAG__twcanon_a2583_DEFINED */

#ifndef TWCTAG__twcanon_a301b_DEFINED
#define TWCTAG__twcanon_a301b_DEFINED
enum _twcanon_a301b {  /* ../I2jGstLib/TwcDecodeBin.h:57 */
    TwcDecodeBinPt_Video = 0,
    TwcDecodeBinPt_Audio = 1,
    TwcDecodeBinPt_Dpi = 2,
    TwcDecodeBinPt_ = 3,
};  /* ../I2jGstLib/TwcDecodeBin.h:57 */
#endif /* TWCTAG__twcanon_a301b_DEFINED */

#ifndef TWCTAG__twcanon_a79fd_DEFINED
#define TWCTAG__twcanon_a79fd_DEFINED
enum _twcanon_a79fd {  /* ../I2jGstLib/TwcInputSelector.h:63 */
    GST_INPUT_SELECTOR_SYNC_MODE_ACTIVE_SEGMENT = 0,
    GST_INPUT_SELECTOR_SYNC_MODE_CLOCK = 1,
};  /* ../I2jGstLib/TwcInputSelector.h:63 */
#endif /* TWCTAG__twcanon_a79fd_DEFINED */

#ifndef TWCTAG__twcanon_a7db4_DEFINED
#define TWCTAG__twcanon_a7db4_DEFINED
enum _twcanon_a7db4 {  /* ../I2jGstLib/TwcInputSelector.c:229 */
    TwcEvtFwd_Never = 0,
    TwcEvtFwd_Always = 1,
    TwcEvtFwd_MasterFirst = 2,
    TwcEvtFwd_EOS = 3,
};  /* ../I2jGstLib/TwcInputSelector.c:229 */
#endif /* TWCTAG__twcanon_a7db4_DEFINED */

#ifndef TWCTAG__twcanon_b2a5b_DEFINED
#define TWCTAG__twcanon_b2a5b_DEFINED
enum _twcanon_b2a5b {  /* ../I2jGstLib/TwcDecodeBin.h:36 */
    TwcDecodeBinInOpt_UseTsSrc = 1,
    TwcDecodeBinInOpt_UseDolbyAc3 = 2,
    TwcDecodeBinInOpt_FillGaps = 4,
    TwcDecodeBinInOpt_ = 5,
};  /* ../I2jGstLib/TwcDecodeBin.h:36 */
#endif /* TWCTAG__twcanon_b2a5b_DEFINED */

#ifndef TWCTAG__twcanon_b41ba_DEFINED
#define TWCTAG__twcanon_b41ba_DEFINED
enum _twcanon_b41ba {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:58 */
    TwcPrcPlayer_State_Idle = 0,
    TwcPrcPlayer_State_PreRoll1 = 1,
    TwcPrcPlayer_State_PreRoll2 = 2,
    TwcPrcPlayer_State_Playing = 3,
    TwcPrcPlayer_State_Stopping = 4,
    TwcPrcPlayer_State_Done = 5,
};  /* ../I2jGstLib/prc/TwcPrcPlayer.h:58 */
#endif /* TWCTAG__twcanon_b41ba_DEFINED */

#ifndef TWCTAG__twcanon_b46b1_DEFINED
#define TWCTAG__twcanon_b46b1_DEFINED
enum _twcanon_b46b1 {  /* ../I2jGstLib/prc/TwcPrcMgr.h:21 */
    TwcPrcSchedItem_State_Load = 1,
    TwcPrcSchedItem_State_Play = 2,
    TwcPrcSchedItem_State_WaitStart = 4,
    TwcPrcSchedItem_State_Started = 8,
    TwcPrcSchedItem_State_Stopping = 16,
    TwcPrcSchedItem_State_LoadPlay = 3,
    TwcPrcSchedItem_State_ = 4,
};  /* ../I2jGstLib/prc/TwcPrcMgr.h:21 */
#endif /* TWCTAG__twcanon_b46b1_DEFINED */

#ifndef TWCTAG__twcanon_b4791_DEFINED
#define TWCTAG__twcanon_b4791_DEFINED
enum _twcanon_b4791 {  /* ../I2jGstLib/prc/TwcPrcMgr.h:58 */
    TwcPrcMgrState_Idle = 0,
    TwcPrcMgrState_Playing = 1,
    TwcPrcMgrState_Stopping = 2,
    TwcPrcMgrState_BtoBSwitching = 3,
};  /* ../I2jGstLib/prc/TwcPrcMgr.h:58 */
#endif /* TWCTAG__twcanon_b4791_DEFINED */

#ifndef TWCTAG__twcanon_b4818_DEFINED
#define TWCTAG__twcanon_b4818_DEFINED
enum _twcanon_b4818 {  /* ../I2jGstLib/prc/TwcPrcMgr.h:67 */
    TwcPrcMgrTraceFlag_Gen = 1,
    TwcPrcMgrTraceFlag_Player = 256,
    TwcPrcMgrTraceFlag_ = 257,
};  /* ../I2jGstLib/prc/TwcPrcMgr.h:67 */
#endif /* TWCTAG__twcanon_b4818_DEFINED */

#ifndef TWCTAG__twcanon_b9400_DEFINED
#define TWCTAG__twcanon_b9400_DEFINED
enum _twcanon_b9400 {  /* ../I2jGstLib/TwcDecodeBin.h:26 */
    TwcDecodeBinUse_BcstUdp = 0,
    TwcDecodeBinUse_BcstFile = 1,
    TwcDecodeBinUse_Prc = 2,
    TwcDecodeBinUse_Mosaic = 3,
    TwcDecodeBinUse_ = 4,
};  /* ../I2jGstLib/TwcDecodeBin.h:26 */
#endif /* TWCTAG__twcanon_b9400_DEFINED */

#ifndef TWCTAG__twcanon_bad47_DEFINED
#define TWCTAG__twcanon_bad47_DEFINED
enum _twcanon_bad47 {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:98 */
    TwcPrcPlayerTraceFlag_Gen = 1,
    TwcPrcPlayerTraceFlag_LowLevel = 2,
    TwcPrcPlayerTraceFlag_Pts = 4,
    TwcPrcPlayerTraceFlag_ = 5,
};  /* ../I2jGstLib/prc/TwcPrcPlayer.h:98 */
#endif /* TWCTAG__twcanon_bad47_DEFINED */

#ifndef TWCTAG__twcanon_bd27e_DEFINED
#define TWCTAG__twcanon_bd27e_DEFINED
enum _twcanon_bd27e {  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:109 */
    FS48 = 0,
    FS441 = 1,
    FS32 = 2,
    FSRESERVE = 3,
};  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:109 */
#endif /* TWCTAG__twcanon_bd27e_DEFINED */

#ifndef TWCTAG__twcanon_c5f3f_DEFINED
#define TWCTAG__twcanon_c5f3f_DEFINED
enum _twcanon_c5f3f {  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:46 */
    ACMOD_DUAL_MONO = 0,
    ACMOD_1_0 = 1,
    ACMOD_2_0 = 2,
    ACMOD_3_0 = 3,
    ACMOD_2_1 = 4,
    ACMOD_3_1 = 5,
    ACMOD_2_2 = 6,
    ACMOD_3_2 = 7,
};  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:46 */
#endif /* TWCTAG__twcanon_c5f3f_DEFINED */

#ifndef TWCTAG__twcanon_dafae_DEFINED
#define TWCTAG__twcanon_dafae_DEFINED
enum _twcanon_dafae {  /* ../I2jGstLib/TwcTsSrc.h:136 */
    TwcTsSrcPidUse_Discard = 0,
    TwcTsSrcPidUse_Demux = 1,
};  /* ../I2jGstLib/TwcTsSrc.h:136 */
#endif /* TWCTAG__twcanon_dafae_DEFINED */

#ifndef TWCTAG__twcanon_dafe7_DEFINED
#define TWCTAG__twcanon_dafe7_DEFINED
enum _twcanon_dafe7 {  /* ../I2jGstLib/TwcTsSrc.h:154 */
    TwcTsSrcStatsIx_TsInBits = 0,
    TwcTsSrcStatsIx_TsInBuffs = 1,
    TwcTsSrcStatsIx_TsInCcErrors = 2,
    TwcTsSrcStatsIx_TsdCcErrors = 3,
    TwcTsSrcStatsIx_TsdBitsGoodTx = 4,
    TwcTsSrcStatsIx_TsdNumGoodTx = 5,
    TwcTsSrcStatsIx_ = 6,
};  /* ../I2jGstLib/TwcTsSrc.h:154 */
#endif /* TWCTAG__twcanon_dafe7_DEFINED */

#ifndef TWCTAG__twcanon_e911b_DEFINED
#define TWCTAG__twcanon_e911b_DEFINED
enum _twcanon_e911b {  /* ../I2jGstLib/TwcStarDataBin.h:30 */
    TwcStarDataBinInOpt_ = 0,
};  /* ../I2jGstLib/TwcStarDataBin.h:30 */
#endif /* TWCTAG__twcanon_e911b_DEFINED */

#ifndef TWCTAG__twcanon_e91d6_DEFINED
#define TWCTAG__twcanon_e91d6_DEFINED
enum _twcanon_e91d6 {  /* ../I2jGstLib/TwcStarDataBin.h:114 */
    TwcStarDataBinStatsIx_TsInBits = 0,
    TwcStarDataBinStatsIx_TsInBuffs = 1,
    TwcStarDataBinStatsIx_TsInCcErrors = 2,
    TwcStarDataBinStatsIx_TsdCcErrors = 3,
    TwcStarDataBinStatsIx_TsdBitsGoodTx = 4,
    TwcStarDataBinStatsIx_TsdNumGoodTx = 5,
    TwcStarDataBinStatsIx_ = 6,
};  /* ../I2jGstLib/TwcStarDataBin.h:114 */
#endif /* TWCTAG__twcanon_e91d6_DEFINED */

#ifndef TWCTAG__twcanon_ef254_DEFINED
#define TWCTAG__twcanon_ef254_DEFINED
enum _twcanon_ef254 {  /* ../TwcNielsenApi/TwcNielsenApi.h:33 */
    TwcNielsenEnc_SampFmt_16 = 2,
    TwcNielsenEnc_SampFmt_32 = 4,
    TwcNielsenEnc_SampFmt_ = 5,
};  /* ../TwcNielsenApi/TwcNielsenApi.h:33 */
#endif /* TWCTAG__twcanon_ef254_DEFINED */

#ifndef TWCTAG__twcanon_102e5c_DEFINED
#define TWCTAG__twcanon_102e5c_DEFINED
enum _twcanon_102e5c {  /* ../I2jGstLib/TwcByteSwap.h:22 */
    TwcByteSwapOpt_none = 0,
    TwcByteSwapOpt_man2 = 1,
    TwcByteSwapOpt_man4 = 2,
    TwcByteSwapOpt_auto2 = 3,
    TwcByteSwapOpt_auto4 = 4,
};  /* ../I2jGstLib/TwcByteSwap.h:22 */
#endif /* TWCTAG__twcanon_102e5c_DEFINED */

#ifndef TWCTAG__twcanon_10a59c_DEFINED
#define TWCTAG__twcanon_10a59c_DEFINED
enum _twcanon_10a59c {  /* ../I2jGstLib/TwcVideoConvert.h:25 */
    TwcVideoFilterChromaType_SD = 0,
    TwcVideoFilterChromaType_HD = 1,
    TwcVideoFilterChromaType_ = 2,
};  /* ../I2jGstLib/TwcVideoConvert.h:25 */
#endif /* TWCTAG__twcanon_10a59c_DEFINED */

#ifndef TWCTAG__twcanon_11fd31_DEFINED
#define TWCTAG__twcanon_11fd31_DEFINED
enum _twcanon_11fd31 {  /* ../I2jGstLib/TwcHdSdOutMgr.h:27 */
    TwcHdSdOutMgrChan_Hd = 0,
    TwcHdSdOutMgrChan_Sd = 1,
    TwcHdSdOutMgrChan_ = 2,
};  /* ../I2jGstLib/TwcHdSdOutMgr.h:27 */
#endif /* TWCTAG__twcanon_11fd31_DEFINED */

#ifndef TWCTAG__twcanon_11fd96_DEFINED
#define TWCTAG__twcanon_11fd96_DEFINED
enum _twcanon_11fd96 {  /* ../I2jGstLib/TwcHdSdOutMgr.h:35 */
    TwcHdSdOutMgrOpt_Cc = 1,
    TwcHdSdOutMgrOpt_QsScale = 2,
    TwcHdSdOutMgrOpt_QsSw = 4,
    TwcHdSdOutMgrOpt_None = 0,
};  /* ../I2jGstLib/TwcHdSdOutMgr.h:35 */
#endif /* TWCTAG__twcanon_11fd96_DEFINED */

#ifndef TWCTAG__twcanon_11fe19_DEFINED
#define TWCTAG__twcanon_11fe19_DEFINED
enum _twcanon_11fe19 {  /* ../I2jGstLib/TwcHdSdOutMgr.h:44 */
    TwcHdSdOutMgrZoomState_Idle = 0,
    TwcHdSdOutMgrZoomState_WaitStart = 1,
    TwcHdSdOutMgrZoomState_Active = 2,
    TwcHdSdOutMgrZoomState_ = 3,
};  /* ../I2jGstLib/TwcHdSdOutMgr.h:44 */
#endif /* TWCTAG__twcanon_11fe19_DEFINED */

#ifndef TWCTAG__twcanon_12a846_DEFINED
#define TWCTAG__twcanon_12a846_DEFINED
enum _twcanon_12a846 {  /* ../I2jGstLib/TwcTsMuxEss.h:32 */
    TwcTsMuxEssDest_Udp = 0,
    TwcTsMuxEssDest_Rtp = 1,
    TwcTsMuxEssDest_File = 2,
    TwcTsMuxEssDest_EsFile = 3,
    TwcTsMuxEssDest_ = 4,
};  /* ../I2jGstLib/TwcTsMuxEss.h:32 */
#endif /* TWCTAG__twcanon_12a846_DEFINED */

#ifndef TWCTAG__twcanon_12a8d5_DEFINED
#define TWCTAG__twcanon_12a8d5_DEFINED
enum _twcanon_12a8d5 {  /* ../I2jGstLib/TwcTsMuxEss.h:43 */
    TwcTsMuxEss_Opt_TwcUdpSink = 4,
    TwcTsMuxEss_Opt_ = 5,
};  /* ../I2jGstLib/TwcTsMuxEss.h:43 */
#endif /* TWCTAG__twcanon_12a8d5_DEFINED */

#ifndef TWCTAG__twcanon_12a90e_DEFINED
#define TWCTAG__twcanon_12a90e_DEFINED
enum _twcanon_12a90e {  /* ../I2jGstLib/TwcTsMuxEss.h:51 */
    TwcTsMuxEss_AudOpt_Old = 1,
    TwcTsMuxEss_AudOpt_New = 2,
    TwcTsMuxEss_AudOpt_NoMd = 4,
    TwcTsMuxEss_AudOpt_LogMd = 8,
    TwcTsMuxEss_AudOpt_Enabled = 3,
    TwcTsMuxEss_AudOpt_ = 4,
};  /* ../I2jGstLib/TwcTsMuxEss.h:51 */
#endif /* TWCTAG__twcanon_12a90e_DEFINED */

#ifndef TWCTAG__twcanon_12a9b1_DEFINED
#define TWCTAG__twcanon_12a9b1_DEFINED
enum _twcanon_12a9b1 {  /* ../I2jGstLib/TwcTsMuxEss.h:63 */
    TwcTsMuxEss_DpiOpt_Immed = 1,
    TwcTsMuxEss_DpiOpt_ = 2,
};  /* ../I2jGstLib/TwcTsMuxEss.h:63 */
#endif /* TWCTAG__twcanon_12a9b1_DEFINED */

#ifndef TWCTAG__twcanon_1343fd_DEFINED
#define TWCTAG__twcanon_1343fd_DEFINED
enum _twcanon_1343fd {  /* ../I2jGstLib/TwcVideoMixer.h:61 */
    VIDEO_MIXER2_BACKGROUND_CHECKER = 0,
    VIDEO_MIXER2_BACKGROUND_BLACK = 1,
    VIDEO_MIXER2_BACKGROUND_WHITE = 2,
    VIDEO_MIXER2_BACKGROUND_TRANSPARENT = 3,
};  /* ../I2jGstLib/TwcVideoMixer.h:61 */
#endif /* TWCTAG__twcanon_1343fd_DEFINED */

#ifndef TWCTAG__twcanon_14455d_DEFINED
#define TWCTAG__twcanon_14455d_DEFINED
enum _twcanon_14455d {  /* ../I2jGstLib/TwcGstPlugIns.h:10 */
    TwcGstPlugIn_FilmMode = 1,
    TwcGstPlugIn_FrameMux = 4,
    TwcGstPlugIn_CirrusSink = 8,
    TwcGstPlugIn_Gfx = 16,
    TwcGstPlugIn_UdpSink = 32,
    TwcGstPlugIn_AudioMixer = 64,
    TwcGstPlugIn_TsMux = 128,
    TwcGstPlugIn_InputSelector = 256,
    TwcGstPlugIn_DolbyEncoder = 512,
    TwcGstPlugIn_TsSrc = 1024,
    TwcGstPlugIn_DolbyDecoder = 2048,
    TwcGstPlugIn_ByteSwapper = 4096,
    TwcGstPlugIn_VideoConverter = 8192,
    TwcGstPlugIn_NielsenEncoder = 16384,
    TwcGstPlugIn_QsEncoder = 32768,
    TwcGstPlugIn_AyuvToNv12 = 65536,
    TwcGstPlugIn_VideoMixer = 131072,
    TwcGstPlugIn_Queue = 262144,
    TwcGstPlugIn_AudioLevel = 524288,
    TwcGstPlugIn_VideoScale = 1048576,
    TwcGstPlugIn_TsDemux = 2097152,
    TwcGstPlugIn_All = 4294967295,
};  /* ../I2jGstLib/TwcGstPlugIns.h:10 */
#endif /* TWCTAG__twcanon_14455d_DEFINED */

#ifndef TWCTAG__twcanon_15b461_DEFINED
#define TWCTAG__twcanon_15b461_DEFINED
enum _twcanon_15b461 {  /* ../I2jGstLib/TwcDecodeBin.h:70 */
    TwcDecodeBinTrace_LinkPads = 1,
    TwcDecodeBinTrace_ = 2,
};  /* ../I2jGstLib/TwcDecodeBin.h:70 */
#endif /* TWCTAG__twcanon_15b461_DEFINED */

#ifndef TWCTAG__twcanon_15ba24_DEFINED
#define TWCTAG__twcanon_15ba24_DEFINED
enum _twcanon_15ba24 {  /* ../I2jGstLib/TwcTsEsSrc.h:32 */
    TwcTsEsSrcCbe_PadAdded = 0,
    TwcTsEsSrcCbe_PadRemoved = 1,
    TwcTsEsSrcCbe_ = 2,
};  /* ../I2jGstLib/TwcTsEsSrc.h:32 */
#endif /* TWCTAG__twcanon_15ba24_DEFINED */

#ifndef TWCTAG__twcanon_15bc0f_DEFINED
#define TWCTAG__twcanon_15bc0f_DEFINED
enum _twcanon_15bc0f {  /* ../I2jGstLib/TwcTsEsSrc.h:156 */
    TwcTsEsSrcStatsIx_ = 0,
};  /* ../I2jGstLib/TwcTsEsSrc.h:156 */
#endif /* TWCTAG__twcanon_15bc0f_DEFINED */

#ifndef TWCTAG__twcanon_162125_DEFINED
#define TWCTAG__twcanon_162125_DEFINED
enum _twcanon_162125 {  /* ../I2jGstLib/TwcEsDecodeBin.h:133 */
    TwcEsDecodeBinStatsIx_ = 0,
};  /* ../I2jGstLib/TwcEsDecodeBin.h:133 */
#endif /* TWCTAG__twcanon_162125_DEFINED */

#ifndef TWCTAG__twcanon_167d1d_DEFINED
#define TWCTAG__twcanon_167d1d_DEFINED
enum _twcanon_167d1d {  /* ../I2jGstLib/TwcDecodeBin.h:46 */
    TwcDecodeBinCbe_VideoPadLinked = 0,
    TwcDecodeBinCbe_AudioPadLinked = 1,
    TwcDecodeBinCbe_DpiPadLinked = 2,
    TwcDecodeBinCbe_PadUnlinked = 3,
    TwcDecodeBinCbe_ = 4,
};  /* ../I2jGstLib/TwcDecodeBin.h:46 */
#endif /* TWCTAG__twcanon_167d1d_DEFINED */

#ifndef TWCTAG__twcanon_16967b_DEFINED
#define TWCTAG__twcanon_16967b_DEFINED
enum _twcanon_16967b {  /* ../I2jGstLib/TwcTsDecodeBin.h:132 */
    TwcTsDecodeBinStatsIx_ = 0,
};  /* ../I2jGstLib/TwcTsDecodeBin.h:132 */
#endif /* TWCTAG__twcanon_16967b_DEFINED */

#ifndef TWCTAG__twcanon_17388f_DEFINED
#define TWCTAG__twcanon_17388f_DEFINED
enum _twcanon_17388f {  /* ../I2jGstLib/TwcFileDecodeBin.h:115 */
    TwcFileDecodeBinStatsIx_ = 0,
};  /* ../I2jGstLib/TwcFileDecodeBin.h:115 */
#endif /* TWCTAG__twcanon_17388f_DEFINED */

#ifndef TWCTAG__twcanon_17a773_DEFINED
#define TWCTAG__twcanon_17a773_DEFINED
enum _twcanon_17a773 {  /* ../I2jGstLib/TwcTsPgmMgr.h:93 */
    TwcTsPgmMgrSs_Idle = 0,
    TwcTsPgmMgrSs_WaitTime = 1,
    TwcTsPgmMgrSs_WaitKey = 2,
    TwcTsPgmMgrSs_ = 3,
};  /* ../I2jGstLib/TwcTsPgmMgr.h:93 */
#endif /* TWCTAG__twcanon_17a773_DEFINED */

#ifndef TWCTAG__twcanon_17a804_DEFINED
#define TWCTAG__twcanon_17a804_DEFINED
enum _twcanon_17a804 {  /* ../I2jGstLib/TwcTsPgmMgr.h:168 */
    TwcTsPgmMgrRc_OK = 0,
    TwcTsPgmMgrRc_NotNeeded = 1,
    TwcTsPgmMgrRc_ = 2,
};  /* ../I2jGstLib/TwcTsPgmMgr.h:168 */
#endif /* TWCTAG__twcanon_17a804_DEFINED */

#ifndef TWCTAG__twcanon_17a860_DEFINED
#define TWCTAG__twcanon_17a860_DEFINED
enum _twcanon_17a860 {  /* ../I2jGstLib/TwcTsPgmMgr.h:182 */
    TwcTsPgmMgrStatsIx_ = 0,
};  /* ../I2jGstLib/TwcTsPgmMgr.h:182 */
#endif /* TWCTAG__twcanon_17a860_DEFINED */

#ifndef TWCTAG__twcanon_182920_DEFINED
#define TWCTAG__twcanon_182920_DEFINED
enum _twcanon_182920 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:172 */
    PACKET_BAD = 0,
    PACKET_OK = 1,
    PACKET_NEED_MORE = 2,
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:172 */
#endif /* TWCTAG__twcanon_182920_DEFINED */

#ifndef TWCTAG__twcanon_182e53_DEFINED
#define TWCTAG__twcanon_182e53_DEFINED
enum _twcanon_182e53 {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:94 */
    BASE_MODE_SCANNING = 0,
    BASE_MODE_SEEKING = 1,
    BASE_MODE_STREAMING = 2,
    BASE_MODE_PUSHING = 3,
};  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:94 */
#endif /* TWCTAG__twcanon_182e53_DEFINED */

#ifndef TWCTAG__twcanon_18d91e_DEFINED
#define TWCTAG__twcanon_18d91e_DEFINED
enum _twcanon_18d91e {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:115 */
    _ICONV_UNKNOWN = -1,
    _ICONV_ISO8859_1 = 0,
    _ICONV_ISO8859_2 = 1,
    _ICONV_ISO8859_3 = 2,
    _ICONV_ISO8859_4 = 3,
    _ICONV_ISO8859_5 = 4,
    _ICONV_ISO8859_6 = 5,
    _ICONV_ISO8859_7 = 6,
    _ICONV_ISO8859_8 = 7,
    _ICONV_ISO8859_9 = 8,
    _ICONV_ISO8859_10 = 9,
    _ICONV_ISO8859_11 = 10,
    _ICONV_ISO8859_12 = 11,
    _ICONV_ISO8859_13 = 12,
    _ICONV_ISO8859_14 = 13,
    _ICONV_ISO8859_15 = 14,
    _ICONV_ISO10646_UC2 = 15,
    _ICONV_EUC_KR = 16,
    _ICONV_GB2312 = 17,
    _ICONV_UTF_16BE = 18,
    _ICONV_ISO10646_UTF8 = 19,
    _ICONV_ISO6937 = 20,
    _ICONV_MAX = 21,
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:115 */
#endif /* TWCTAG__twcanon_18d91e_DEFINED */

#ifndef TWCTAG__twcanon_19f2a7_DEFINED
#define TWCTAG__twcanon_19f2a7_DEFINED
enum _twcanon_19f2a7 {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:29 */
    PES_FLAG_PRIORITY = 8,
    PES_FLAG_DATA_ALIGNMENT = 4,
    PES_FLAG_COPYRIGHT = 2,
    PES_FLAG_ORIGINAL_OR_COPY = 1,
};  /* ../I2jGstLib/mpegtsdemux/pesparse.h:29 */
#endif /* TWCTAG__twcanon_19f2a7_DEFINED */

#ifndef TWCTAG__twcanon_19f325_DEFINED
#define TWCTAG__twcanon_19f325_DEFINED
enum _twcanon_19f325 {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:36 */
    PES_TRICK_MODE_FAST_FORWARD = 0,
    PES_TRICK_MODE_SLOW_MOTION = 1,
    PES_TRICK_MODE_FREEZE_FRAME = 16,
    PES_TRICK_MODE_FAST_REVERSE = 17,
    PES_TRICK_MODE_SLOW_REVERSE = 256,
    PES_TRICK_MODE_INVALID = 4095,
};  /* ../I2jGstLib/mpegtsdemux/pesparse.h:36 */
#endif /* TWCTAG__twcanon_19f325_DEFINED */

#ifndef TWCTAG__twcanon_19f3f9_DEFINED
#define TWCTAG__twcanon_19f3f9_DEFINED
enum _twcanon_19f3f9 {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:46 */
    PES_FIELD_ID_TOP_ONLY = 0,
    PES_FIELD_ID_BOTTOM_ONLY = 1,
    PES_FIELD_ID_COMPLETE_FRAME = 16,
    PES_FIELD_ID_INVALID = 17,
};  /* ../I2jGstLib/mpegtsdemux/pesparse.h:46 */
#endif /* TWCTAG__twcanon_19f3f9_DEFINED */

#ifndef TWCTAG__twcanon_19f47c_DEFINED
#define TWCTAG__twcanon_19f47c_DEFINED
enum _twcanon_19f47c {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:53 */
    PES_PARSING_OK = 0,
    PES_PARSING_BAD = 1,
    PES_PARSING_NEED_MORE = 2,
};  /* ../I2jGstLib/mpegtsdemux/pesparse.h:53 */
#endif /* TWCTAG__twcanon_19f47c_DEFINED */

#ifndef TWCTAG__twcanon_1a64a9_DEFINED
#define TWCTAG__twcanon_1a64a9_DEFINED
enum _twcanon_1a64a9 {  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:101 */
    PENDING_PACKET_EMPTY = 0,
    PENDING_PACKET_HEADER = 1,
    PENDING_PACKET_BUFFER = 2,
    PENDING_PACKET_DISCONT = 3,
};  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:101 */
#endif /* TWCTAG__twcanon_1a64a9_DEFINED */

#ifndef TWCTAG__twcanon_1b2307_DEFINED
#define TWCTAG__twcanon_1b2307_DEFINED
enum _twcanon_1b2307 {  /* ../I2jGstLib/TwcEmAudioMgr.h:13 */
    TwcEmAudioMgrSrc_DownMix = 0,
    TwcEmAudioMgrSrc_EM = 1,
    TwcEmAudioMgrSrc_Tone = 2,
    TwcEmAudioMgrSrc_Auto = 3,
    TwcEmAudioMgrSrc_ = 4,
};  /* ../I2jGstLib/TwcEmAudioMgr.h:13 */
#endif /* TWCTAG__twcanon_1b2307_DEFINED */

#ifndef TWCTAG__twcanon_1b75b1_DEFINED
#define TWCTAG__twcanon_1b75b1_DEFINED
enum _twcanon_1b75b1 {  /* ../I2jPipeline/I2jStats.h:20 */
    I2jStatsIx_TsInBits = 0,
    I2jStatsIx_TsInBuffs = 1,
    I2jStatsIx_TsInCcErrors = 2,
    I2jStatsIx_TsdCcErrors = 3,
    I2jStatsIx_TsdBitsGoodTx = 4,
    I2jStatsIx_TsdNumGoodTx = 5,
    I2jStatsIx_VitcNumRx = 6,
    I2jStatsIx_VitcNumSims = 7,
    I2jStatsIx_VitcNumJumps = 8,
    I2jStatsIx_VitcAbsLastError = 9,
    I2jStatsIx_TsOutBuffs = 10,
    I2jStatsIx_ = 11,
};  /* ../I2jPipeline/I2jStats.h:20 */
#endif /* TWCTAG__twcanon_1b75b1_DEFINED */

#ifndef TWCTAG__twcanon_1b84fa_DEFINED
#define TWCTAG__twcanon_1b84fa_DEFINED
enum _twcanon_1b84fa {  /* ../I2jGstLib/TwcEncoderOutMgr.h:33 */
    TwcEncoderOutMgrDest_Udp = 0,
    TwcEncoderOutMgrDest_Rtp = 1,
    TwcEncoderOutMgrDest_File = 2,
    TwcEncoderOutMgrDest_EsFile = 3,
    TwcEncoderOutMgrDest_Ess = 4,
    TwcEncoderOutMgrDest_ = 5,
};  /* ../I2jGstLib/TwcEncoderOutMgr.h:33 */
#endif /* TWCTAG__twcanon_1b84fa_DEFINED */

#ifndef TWCTAG__twcanon_1b8f79_DEFINED
#define TWCTAG__twcanon_1b8f79_DEFINED
enum _twcanon_1b8f79 {  /* ../I2jGstLib/TwcDecodeBin.h:12 */
    TwcDecodeBinIn_Decode = 16,
    TwcDecodeBinIn_File = 16,
    TwcDecodeBinIn_Udp = 17,
    TwcDecodeBinIn_Bars = 2,
    TwcDecodeBinIn_Yuv = 3,
    TwcDecodeBinIn_None = 4,
    TwcDecodeBinIn_ = 5,
};  /* ../I2jGstLib/TwcDecodeBin.h:12 */
#endif /* TWCTAG__twcanon_1b8f79_DEFINED */

#ifndef TWCTAG__twcanon_1bd103_DEFINED
#define TWCTAG__twcanon_1bd103_DEFINED
enum _twcanon_1bd103 {  /* ../I2jPipeline/I2jHealthMon.h:79 */
    I2jHealthEvent_tsInCcErrs = 0,
    I2jHealthEvent_tsInBufs = 1,
    I2jHealthEvent_vitcMuds = 2,
    I2jHealthEvent_vitcJumps = 3,
    I2jHealthEvent_audDecFrms = 4,
    I2jHealthEvent_vidDecFrms = 5,
    I2jHealthEvent_vizFrms = 6,
    I2jHealthEvent_cirFrms = 7,
    I2jHealthEvent_cirFrmsOk = 8,
    I2jHealthEvent_cirSkips = 9,
    I2jHealthEvent_cirWaits = 10,
    I2jHealthEvent_cirLates = 11,
    I2jHealthEvent_cirTooLates = 12,
    I2jHealthEvent_audEncFrms = 13,
    I2jHealthEvent_vidEncFrms = 14,
    I2jHealthEvent_tsOutBufs = 15,
    I2jHealthEvent_ts = 16,
    I2jHealthEvent_udpLates = 17,
    I2jHealthEvent_cirPcrOk = 18,
    I2jHealthEvent_audEncFrmsHd = 19,
    I2jHealthEvent_vidEncFrmsHd = 20,
    I2jHealthEvent_n = 21,
};  /* ../I2jPipeline/I2jHealthMon.h:79 */
#endif /* TWCTAG__twcanon_1bd103_DEFINED */

#ifndef TWCTAG__twcanon_1bf78e_DEFINED
#define TWCTAG__twcanon_1bf78e_DEFINED
enum _twcanon_1bf78e {  /* ../I2jPipeline/I2JPipeline.h:72 */
    I2jPipeTraceF_GstMessages = 1,
    I2jPipeTraceF_Fps = 2,
    I2jPipeTraceF_LogVizAhead = 4,
    I2jPipeTraceF_LogPcr = 8,
    I2jPipeTraceF_LogClock = 16,
    I2jPipeTraceF_PcVitcErr = 256,
    I2jPipeTraceF_LogVitcErr = 512,
    I2jPipeTraceF_ = 513,
};  /* ../I2jPipeline/I2JPipeline.h:72 */
#endif /* TWCTAG__twcanon_1bf78e_DEFINED */

#ifndef TWCTAG__twcanon_1bf85c_DEFINED
#define TWCTAG__twcanon_1bf85c_DEFINED
enum _twcanon_1bf85c {  /* ../I2jPipeline/I2JPipeline.h:87 */
    I2jUseGfxOpt_None = 0,
    I2jUseGfxOpt_GfxSrc = 1,
    I2jUseGfxOpt_ = 2,
};  /* ../I2jPipeline/I2JPipeline.h:87 */
#endif /* TWCTAG__twcanon_1bf85c_DEFINED */

#ifndef TWCTAG__twcanon_1c7565_DEFINED
#define TWCTAG__twcanon_1c7565_DEFINED
enum _twcanon_1c7565 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:19 */
    TwcShmRpcFc_Null = 0,
    TwcShmRpcFc_Echo = 1,
    TwcShmRpcFc_Timer = 2,
    TwcShmRpcFc_PlayFile = 3,
    TwcShmRpcFc_SwitchProgram = 4,
    TwcShmRpcFc_ = 5,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:19 */
#endif /* TWCTAG__twcanon_1c7565_DEFINED */

#ifndef TWCTAG__twcanon_1c75ea_DEFINED
#define TWCTAG__twcanon_1c75ea_DEFINED
enum _twcanon_1c75ea {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:31 */
    TwcShmRpcMsgType_Rqst = 0,
    TwcShmRpcMsgType_Resp = 1,
    TwcShmRpcMsgType_Notify = 2,
    TwcShmRpcMsgType_ = 3,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:31 */
#endif /* TWCTAG__twcanon_1c75ea_DEFINED */

#ifndef TWCTAG__twcanon_1c76b1_DEFINED
#define TWCTAG__twcanon_1c76b1_DEFINED
enum _twcanon_1c76b1 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:53 */
    TwcShmRpcTimerOp_SignalAtTimeCode = 0,
    TwcShmRpcTimerOp_SignalInFrames = 1,
    TwcShmRpcTimerOp_CancelTimeCode = 2,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:53 */
#endif /* TWCTAG__twcanon_1c76b1_DEFINED */

#ifndef TWCTAG__twcanon_1e54e7_DEFINED
#define TWCTAG__twcanon_1e54e7_DEFINED
enum _twcanon_1e54e7 {  /* ../I2jPipeline/I2JPipeline.h:142 */
    I2j_PadProbeId_DontRegister = -1,
    I2j_PadProbeId_TsUdpSrc = 0,
    I2j_PadProbeId_VidDecSrc = 1,
    I2j_PadProbeId_AudDecSrc = 2,
    I2j_PadProbeId_VideoMixerGfxIn = 3,
    I2j_PadProbeId_VideoMixerBcstIn = 4,
    I2j_PadProbeId_VideoMixerOut = 5,
    I2j_PadProbeId_VidEncSrc = 6,
    I2j_PadProbeId_AudEncSrc = 7,
    I2j_PadProbeId_VidEncSrcHd = 8,
    I2j_PadProbeId_AudEncSrcHd = 9,
    I2j_PadProbeId_TsUdpOut = 10,
    I2j_PadProbeId_CirrusOut = 11,
    I2j_PadProbeId_N = 12,
};  /* ../I2jPipeline/I2JPipeline.h:142 */
#endif /* TWCTAG__twcanon_1e54e7_DEFINED */

#ifndef TWCTAG__twcanon_203976_DEFINED
#define TWCTAG__twcanon_203976_DEFINED
enum _twcanon_203976 {  /* ../I2jPipeline/I2JPipeline.h:96 */
    I2jVidFmt_Sd = 1,
    I2jVidFmt_Hd = 2,
    I2jVidFmt_HdAndSd = 4,
    I2jVidFmt_HdToSd = 8,
    I2jVidFmt_SdWide = 16,
    I2jVidFmt_Sd704 = 32,
    I2jVidFmt_ = 33,
};  /* ../I2jPipeline/I2JPipeline.h:96 */
#endif /* TWCTAG__twcanon_203976_DEFINED */

#ifndef TWCTAG__twcanon_203a07_DEFINED
#define TWCTAG__twcanon_203a07_DEFINED
enum _twcanon_203a07 {  /* ../I2jPipeline/I2JPipeline.h:109 */
    I2jAudOpt_Enable = 1,
    I2jAudOpt_32Bit = 2,
    I2jAudOpt_SixChan = 4,
    I2jAudOpt_TwoChan = 8,
    I2jAudOpt_ = 9,
};  /* ../I2jPipeline/I2JPipeline.h:109 */
#endif /* TWCTAG__twcanon_203a07_DEFINED */

#ifndef TWCTAG__twcanon_203a6a_DEFINED
#define TWCTAG__twcanon_203a6a_DEFINED
enum _twcanon_203a6a {  /* ../I2jPipeline/I2JPipeline.h:120 */
    I2jEmAudOpt_Encode = 1,
    I2jEmAudOpt_Cirrus = 2,
    I2jEmAudOpt_Any = 3,
    I2jEmAudOpt_ = 4,
};  /* ../I2jPipeline/I2JPipeline.h:120 */
#endif /* TWCTAG__twcanon_203a6a_DEFINED */

#ifndef TWCTAG__twcanon_203abe_DEFINED
#define TWCTAG__twcanon_203abe_DEFINED
enum _twcanon_203abe {  /* ../I2jPipeline/I2JPipeline.h:130 */
    I2jUniquePidOpt_dpi = 1,
    I2jUniquePidOpt_sap = 2,
    I2jUniquePidOpt_all = 3,
    I2jUniquePidOpt_ = 4,
};  /* ../I2jPipeline/I2JPipeline.h:130 */
#endif /* TWCTAG__twcanon_203abe_DEFINED */

#ifndef TWCTAG__twcanon_bdef7_DEFINED
#define TWCTAG__twcanon_bdef7_DEFINED
enum _twcanon_bdef7 {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:197 */
    DDPI_ENC_MODE_DDP = 0,
    DDPI_ENC_MODE_DD = 1,
    DDPI_ENC_MODE_RESERVED_1 = 2,
    DDPI_ENC_MODE_BLURAY_PRIMARY = 3,
    DDPI_ENC_MODE_BLURAY_SECONDARY = 4,
    DDPI_ENC_MODE_DDP_CONSUMER = 5,
    DDPI_ENC_MODE_DD_CONSUMER = 6,
    DDPI_ENC_MODE_DD_LEGACY = 7,
    DDPI_ENC_MODE_DDP_LC = 8,
    DDPI_ENC_MODE_DD_LC = 9,
    DDPI_ENC_MODE_COUNT = 10,
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:197 */
#endif /* TWCTAG__twcanon_bdef7_DEFINED */

#ifndef TWCTAG__twcanon_be018_DEFINED
#define TWCTAG__twcanon_be018_DEFINED
enum _twcanon_be018 {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:255 */
    DDPI_ENC_DRCPROF_NONE = 0,
    DDPI_ENC_DRCPROF_FILMSTD = 1,
    DDPI_ENC_DRCPROF_FILMLIGHT = 2,
    DDPI_ENC_DRCPROF_MUSICSTD = 3,
    DDPI_ENC_DRCPROF_MUSICLIGHT = 4,
    DDPI_ENC_DRCPROF_SPEECH = 5,
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:255 */
#endif /* TWCTAG__twcanon_be018_DEFINED */

#ifndef TWCTAG__twcanon_be0c5_DEFINED
#define TWCTAG__twcanon_be0c5_DEFINED
enum _twcanon_be0c5 {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:266 */
    DDPI_ENC_DMIXMOD_NI = 0,
    DDPI_ENC_DMIXMOD_PL = 1,
    DDPI_ENC_DMIXMOD_ST = 2,
    DDPI_ENC_DMIXMOD_PLII = 3,
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:266 */
#endif /* TWCTAG__twcanon_be0c5_DEFINED */

#ifndef TWCTAG__twcanon_be129_DEFINED
#define TWCTAG__twcanon_be129_DEFINED
enum _twcanon_be129 {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:395 */
    DDPI_ENC_DSURMOD_NI = 0,
    DDPI_ENC_DSURMOD_DISABL = 1,
    DDPI_ENC_DSURMOD_ENABLE = 2,
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:395 */
#endif /* TWCTAG__twcanon_be129_DEFINED */

#ifndef TWCTAG__twcanon_be17d_DEFINED
#define TWCTAG__twcanon_be17d_DEFINED
enum _twcanon_be17d {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:479 */
    DDPI_ENC_TC_FRMRATECODE_2398 = 1,
    DDPI_ENC_TC_FRMRATECODE_24 = 2,
    DDPI_ENC_TC_FRMRATECODE_25 = 3,
    DDPI_ENC_TC_FRMRATECODE_2997 = 4,
    DDPI_ENC_TC_FRMRATECODE_30 = 5,
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:479 */
#endif /* TWCTAG__twcanon_be17d_DEFINED */

#ifndef TWCTAG__twcanon_c49dc_DEFINED
#define TWCTAG__twcanon_c49dc_DEFINED
enum _twcanon_c49dc {  /* ./../DolbyEncSdk/include/enc_api_params.h:33 */
    DDPI_ENC_CHAN_L = 0,
    DDPI_ENC_CHAN_R = 1,
    DDPI_ENC_CHAN_C = 2,
    DDPI_ENC_CHAN_LFE = 3,
    DDPI_ENC_CHAN_LS = 4,
    DDPI_ENC_CHAN_RS = 5,
    DDPI_ENC_CHAN_EXT1 = 6,
    DDPI_ENC_CHAN_EXT2 = 7,
    DDPI_ENC_CHAN_DMIX1 = 8,
    DDPI_ENC_CHAN_DMIX2 = 9,
    DDPI_ENC_CHAN_DMIX3 = 10,
    DDPI_ENC_MAXCHANS = 11,
};  /* ./../DolbyEncSdk/include/enc_api_params.h:33 */
#endif /* TWCTAG__twcanon_c49dc_DEFINED */

#ifndef TWCTAG__twcanon_f8975_DEFINED
#define TWCTAG__twcanon_f8975_DEFINED
enum _twcanon_f8975 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:206 */
    DDPI_UDC_DECODE_ONLY = 0,
    DDPI_UDC_CONVERT_ONLY = 1,
    DDPI_UDC_DECODE_CONVERT = 2,
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:206 */
#endif /* TWCTAG__twcanon_f8975_DEFINED */

#ifndef TWCTAG__twcanon_f89c7_DEFINED
#define TWCTAG__twcanon_f89c7_DEFINED
enum _twcanon_f89c7 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:214 */
    DDPI_UDC_DEC_STATUS_NOERR = 0,
    DDPI_UDC_DEC_STATUS_IND_PARTIALERR_DEP_NOERROR = 1,
    DDPI_UDC_DEC_STATUS_IND_FULLERR_DEP_NOERROR = 2,
    DDPI_UDC_DEC_STATUS_IND_NOERR_DEP_FULLERROR = 3,
    DDPI_UDC_DEC_STATUS_IND_PARTIALERR_DEP_FULLERROR = 4,
    DDPI_UDC_DEC_STATUS_IND_FULLERR_DEP_FULLERROR = 5,
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:214 */
#endif /* TWCTAG__twcanon_f89c7_DEFINED */

#ifndef TWCTAG__twcanon_f8af7_DEFINED
#define TWCTAG__twcanon_f8af7_DEFINED
enum _twcanon_f8af7 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:236 */
    DDPI_UDC_CNV_STATUS_NO_DATA = 0,
    DDPI_UDC_CNV_STATUS_FRMSET_OK = 1,
    DDPI_UDC_CNV_STATUS_FRMSET_ERR = 2,
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:236 */
#endif /* TWCTAG__twcanon_f8af7_DEFINED */

#ifndef TWCTAG__twcanon_f8b7a_DEFINED
#define TWCTAG__twcanon_f8b7a_DEFINED
enum _twcanon_f8b7a {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:245 */
    DDPI_UDC_CNV_SYNC_STATUS_NOCHANGE_NOSYNC = 0,
    DDPI_UDC_CNV_SYNC_STATUS_NOCHANGE_INSYNC = 1,
    DDPI_UDC_CNV_SYNC_STATUS_FOUND = 2,
    DDPI_UDC_CNV_SYNC_STATUS_FOUNDEARLY = 3,
    DDPI_UDC_CNV_SYNC_STATUS_LOST = 4,
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:245 */
#endif /* TWCTAG__twcanon_f8b7a_DEFINED */

#ifndef TWCTAG__twcanon_f8c60_DEFINED
#define TWCTAG__twcanon_f8c60_DEFINED
enum _twcanon_f8c60 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:308 */
    DDPI_UDC_PCMOUT_MAIN = 0,
    DDPI_UDC_PCMOUT_ASSOC = 1,
    DDPI_UDC_PCMOUT_COUNT = 8,
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:308 */
#endif /* TWCTAG__twcanon_f8c60_DEFINED */

#ifndef TWCTAG__twcanon_f8cb1_DEFINED
#define TWCTAG__twcanon_f8cb1_DEFINED
enum _twcanon_f8cb1 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:316 */
    DDPI_UDC_PROG_MAIN = 0,
    DDPI_UDC_PROG_ASSOC = 1,
    DDPI_UDC_PROG_COUNT = 2,
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:316 */
#endif /* TWCTAG__twcanon_f8cb1_DEFINED */

#ifndef TWCTAG__twcanon_f8cfc_DEFINED
#define TWCTAG__twcanon_f8cfc_DEFINED
enum _twcanon_f8cfc {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:334 */
    DDPI_UDC_INPUTMODE_SINGLEINPUT = 0,
    DDPI_UDC_INPUTMODE_DUALINPUT = 1,
    DDPI_UDC_INPUTMODE_COUNT = 2,
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:334 */
#endif /* TWCTAG__twcanon_f8cfc_DEFINED */

/* ---- typedefs (DW_TAG_typedef) ---- */

#ifndef TWCTYPE_CCData_t_DEFINED
#define TWCTYPE_CCData_t_DEFINED
typedef struct CCData_s CCData_t;  /* ../I2jGstLib/TwcMpeg.h:20 */
#endif /* TWCTYPE_CCData_t_DEFINED */

#ifndef TWCTYPE_CcTestRec_DEFINED
#define TWCTYPE_CcTestRec_DEFINED
typedef struct _twcanon_36869 CcTestRec;  /* ../I2jGstLib/TwcFrameTestData.h:14 */
#endif /* TWCTYPE_CcTestRec_DEFINED */

#ifndef TWCTYPE_DYNAMIC_TIME_ZONE_INFORMATION_DEFINED
#define TWCTYPE_DYNAMIC_TIME_ZONE_INFORMATION_DEFINED
typedef struct _TIME_DYNAMIC_ZONE_INFORMATION DYNAMIC_TIME_ZONE_INFORMATION;  /* ../I2jGstLib/TwcLog.c:35 */
#endif /* TWCTYPE_DYNAMIC_TIME_ZONE_INFORMATION_DEFINED */

#ifndef TWCTYPE_DbyChanMapEnt_DEFINED
#define TWCTYPE_DbyChanMapEnt_DEFINED
typedef struct _twcanon_c5ecb DbyChanMapEnt;  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:40 */
#endif /* TWCTYPE_DbyChanMapEnt_DEFINED */

#ifndef TWCTYPE_GstDbyEnc_DEFINED
#define TWCTYPE_GstDbyEnc_DEFINED
typedef struct _GstDbyEnc GstDbyEnc;  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.h:21 */
#endif /* TWCTYPE_GstDbyEnc_DEFINED */

#ifndef TWCTYPE_GstDbyEncClass_DEFINED
#define TWCTYPE_GstDbyEncClass_DEFINED
typedef struct _GstDbyEncClass GstDbyEncClass;  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.h:22 */
#endif /* TWCTYPE_GstDbyEncClass_DEFINED */

#ifndef TWCTYPE_GstInputSelectorSyncMode_DEFINED
#define TWCTYPE_GstInputSelectorSyncMode_DEFINED
typedef enum _twcanon_a79fd GstInputSelectorSyncMode;  /* ../I2jGstLib/TwcInputSelector.h:66 */
#endif /* TWCTYPE_GstInputSelectorSyncMode_DEFINED */

#ifndef TWCTYPE_GstLiveAdderPadPrivate_DEFINED
#define TWCTYPE_GstLiveAdderPadPrivate_DEFINED
typedef struct _GstLiveAdderPadPrivate GstLiveAdderPadPrivate;  /* ../I2jGstLib/TwcAudioMixer.c:105 */
#endif /* TWCTYPE_GstLiveAdderPadPrivate_DEFINED */

#ifndef TWCTYPE_GstMPEGDescriptor_DEFINED
#define TWCTYPE_GstMPEGDescriptor_DEFINED
typedef struct _twcanon_17d198 GstMPEGDescriptor;  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.h:349 */
#endif /* TWCTYPE_GstMPEGDescriptor_DEFINED */

#ifndef TWCTYPE_GstMpegTSBaseCallbacks_DEFINED
#define TWCTYPE_GstMpegTSBaseCallbacks_DEFINED
typedef struct _twcanon_4a739 GstMpegTSBaseCallbacks;  /* ../I2jGstLib/TwcPcr.c:41 */
#endif /* TWCTYPE_GstMpegTSBaseCallbacks_DEFINED */

#ifndef TWCTYPE_GstMpegvParseCallbacks_DEFINED
#define TWCTYPE_GstMpegvParseCallbacks_DEFINED
typedef struct _twcanon_2f060 GstMpegvParseCallbacks;  /* ../I2jGstLib/TwcMpegUserData.c:14 */
#endif /* TWCTYPE_GstMpegvParseCallbacks_DEFINED */

#ifndef TWCTYPE_GstQueueArray_DEFINED
#define TWCTYPE_GstQueueArray_DEFINED
typedef struct _GstQueueArray GstQueueArray;  /* ../I2jGstLib/TwcQueueArray.h:27 */
#endif /* TWCTYPE_GstQueueArray_DEFINED */

#ifndef TWCTYPE_GstQueueSize_DEFINED
#define TWCTYPE_GstQueueSize_DEFINED
typedef struct _GstQueueSize GstQueueSize;  /* ../I2jGstLib/TwcQueue.h:52 */
#endif /* TWCTYPE_GstQueueSize_DEFINED */

#ifndef TWCTYPE_GstSelectorPadCachedBuffer_DEFINED
#define TWCTYPE_GstSelectorPadCachedBuffer_DEFINED
typedef struct _GstSelectorPadCachedBuffer GstSelectorPadCachedBuffer;  /* ../I2jGstLib/TwcInputSelector.c:168 */
#endif /* TWCTYPE_GstSelectorPadCachedBuffer_DEFINED */

#ifndef TWCTYPE_GstToNielFmtEnt_DEFINED
#define TWCTYPE_GstToNielFmtEnt_DEFINED
typedef struct _twcanon_ef4d8 GstToNielFmtEnt;  /* ../I2jGstLib/TwcNielsenEncoder.c:75 */
#endif /* TWCTYPE_GstToNielFmtEnt_DEFINED */

#ifndef TWCTYPE_GstVideoMixer2Background_DEFINED
#define TWCTYPE_GstVideoMixer2Background_DEFINED
typedef enum _twcanon_1343fd GstVideoMixer2Background;  /* ../I2jGstLib/TwcVideoMixer.h:67 */
#endif /* TWCTYPE_GstVideoMixer2Background_DEFINED */

#ifndef TWCTYPE_GstVideoMixer2Collect_DEFINED
#define TWCTYPE_GstVideoMixer2Collect_DEFINED
typedef struct _GstVideoMixer2Collect GstVideoMixer2Collect;  /* ../I2jGstLib/TwcVideoMixerPad.h:48 */
#endif /* TWCTYPE_GstVideoMixer2Collect_DEFINED */

#ifndef TWCTYPE_I2JPipeline_DEFINED
#define TWCTYPE_I2JPipeline_DEFINED
typedef struct I2JPipeline_s I2JPipeline;  /* ../I2jPipeline/I2JPipeline.h:33 */
#endif /* TWCTYPE_I2JPipeline_DEFINED */

#ifndef TWCTYPE_I2JPipelineDataPid_DEFINED
#define TWCTYPE_I2JPipelineDataPid_DEFINED
typedef struct I2JPipelineDataPid_s I2JPipelineDataPid;  /* ../I2jPipeline/I2JPipeline.h:55 */
#endif /* TWCTYPE_I2JPipelineDataPid_DEFINED */

#ifndef TWCTYPE_I2VfEnt_DEFINED
#define TWCTYPE_I2VfEnt_DEFINED
typedef struct _twcanon_2045bc I2VfEnt;  /* ../I2jPipeline/I2JPipeline.c:656 */
#endif /* TWCTYPE_I2VfEnt_DEFINED */

#ifndef TWCTYPE_I2jHealthMon_DEFINED
#define TWCTYPE_I2jHealthMon_DEFINED
typedef struct _twcanon_1bd351 I2jHealthMon;  /* ../I2jPipeline/I2jHealthMon.h:131 */
#endif /* TWCTYPE_I2jHealthMon_DEFINED */

#ifndef TWCTYPE_I2jHealthMonSample_DEFINED
#define TWCTYPE_I2jHealthMonSample_DEFINED
typedef struct _twcanon_1bce5b I2jHealthMonSample;  /* ../I2jPipeline/I2jHealthMon.h:50 */
#endif /* TWCTYPE_I2jHealthMonSample_DEFINED */

#ifndef TWCTYPE_I2jHealthMonSampler_DEFINED
#define TWCTYPE_I2jHealthMonSampler_DEFINED
typedef struct _twcanon_1bd0a6 I2jHealthMonSampler;  /* ../I2jPipeline/I2jHealthMon.h:64 */
#endif /* TWCTYPE_I2jHealthMonSampler_DEFINED */

#ifndef TWCTYPE_I2jPcMgr_DEFINED
#define TWCTYPE_I2jPcMgr_DEFINED
typedef struct _twcanon_1f2c01 I2jPcMgr;  /* ../I2jPipeline/PerfCounters/I2jPcMgr.c:86 */
#endif /* TWCTYPE_I2jPcMgr_DEFINED */

#ifndef TWCTYPE_I2jRpcSvr_DEFINED
#define TWCTYPE_I2jRpcSvr_DEFINED
typedef struct _twcanon_1bcb29 I2jRpcSvr;  /* ../I2jPipeline/I2jRpcSvr.h:35 */
#endif /* TWCTYPE_I2jRpcSvr_DEFINED */

#ifndef TWCTYPE_I2jStats_DEFINED
#define TWCTYPE_I2jStats_DEFINED
typedef struct _twcanon_1b76dd I2jStats;  /* ../I2jPipeline/I2jStats.h:48 */
#endif /* TWCTYPE_I2jStats_DEFINED */

#ifndef TWCTYPE_I2jTimeKeeper_DEFINED
#define TWCTYPE_I2jTimeKeeper_DEFINED
typedef struct _twcanon_1bcc1e I2jTimeKeeper;  /* ../I2jPipeline/I2jTimeKeeper.h:33 */
#endif /* TWCTYPE_I2jTimeKeeper_DEFINED */

#ifndef TWCTYPE_I2jUseGfxOpt_DEFINED
#define TWCTYPE_I2jUseGfxOpt_DEFINED
typedef enum _twcanon_1bf85c I2jUseGfxOpt;  /* ../I2jPipeline/I2JPipeline.h:92 */
#endif /* TWCTYPE_I2jUseGfxOpt_DEFINED */

#ifndef TWCTYPE_I2jVidFmt_DEFINED
#define TWCTYPE_I2jVidFmt_DEFINED
typedef enum _twcanon_203976 I2jVidFmt;  /* ../I2jPipeline/I2JPipeline.h:105 */
#endif /* TWCTYPE_I2jVidFmt_DEFINED */

#ifndef TWCTYPE_IntVarDesc_DEFINED
#define TWCTYPE_IntVarDesc_DEFINED
typedef struct _twcanon_2045f9 IntVarDesc;  /* ../I2jPipeline/I2JPipeline.c:732 */
#endif /* TWCTYPE_IntVarDesc_DEFINED */

#ifndef TWCTYPE_LocalIconvCode_DEFINED
#define TWCTYPE_LocalIconvCode_DEFINED
typedef enum _twcanon_18d91e LocalIconvCode;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:140 */
#endif /* TWCTYPE_LocalIconvCode_DEFINED */

#ifndef TWCTYPE_MpegTSBaseMode_DEFINED
#define TWCTYPE_MpegTSBaseMode_DEFINED
typedef enum _twcanon_182e53 MpegTSBaseMode;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:102 */
#endif /* TWCTYPE_MpegTSBaseMode_DEFINED */

#ifndef TWCTYPE_MpegTSPCR_DEFINED
#define TWCTYPE_MpegTSPCR_DEFINED
typedef struct _MpegTSPCR MpegTSPCR;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:209 */
#endif /* TWCTYPE_MpegTSPCR_DEFINED */

#ifndef TWCTYPE_MpegTSPacketizerPacket_DEFINED
#define TWCTYPE_MpegTSPacketizerPacket_DEFINED
typedef struct _twcanon_182715 MpegTSPacketizerPacket;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:141 */
#endif /* TWCTYPE_MpegTSPacketizerPacket_DEFINED */

#ifndef TWCTYPE_MpegTSPacketizerPacketReturn_DEFINED
#define TWCTYPE_MpegTSPacketizerPacketReturn_DEFINED
typedef enum _twcanon_182920 MpegTSPacketizerPacketReturn;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:176 */
#endif /* TWCTYPE_MpegTSPacketizerPacketReturn_DEFINED */

#ifndef TWCTYPE_MpegTSPacketizerSection_DEFINED
#define TWCTYPE_MpegTSPacketizerSection_DEFINED
typedef struct _twcanon_18283a MpegTSPacketizerSection;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:158 */
#endif /* TWCTYPE_MpegTSPacketizerSection_DEFINED */

#ifndef TWCTYPE_MpegTSPacketizerStream_DEFINED
#define TWCTYPE_MpegTSPacketizerStream_DEFINED
typedef struct _twcanon_182610 MpegTSPacketizerStream;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:85 */
#endif /* TWCTYPE_MpegTSPacketizerStream_DEFINED */

#ifndef TWCTYPE_MpegTSPacketizerStreamSubtable_DEFINED
#define TWCTYPE_MpegTSPacketizerStreamSubtable_DEFINED
typedef struct _twcanon_18d802 MpegTSPacketizerStreamSubtable;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:169 */
#endif /* TWCTYPE_MpegTSPacketizerStreamSubtable_DEFINED */

#ifndef TWCTYPE_MpegTSParsePad_DEFINED
#define TWCTYPE_MpegTSParsePad_DEFINED
typedef struct _MpegTSParsePad MpegTSParsePad;  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:49 */
#endif /* TWCTYPE_MpegTSParsePad_DEFINED */

#ifndef TWCTYPE_MpegTSParseProgram_DEFINED
#define TWCTYPE_MpegTSParseProgram_DEFINED
typedef struct _twcanon_19c067 MpegTSParseProgram;  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:55 */
#endif /* TWCTYPE_MpegTSParseProgram_DEFINED */

#ifndef TWCTYPE_MpegTsPadData_DEFINED
#define TWCTYPE_MpegTsPadData_DEFINED
typedef struct MpegTsPadData MpegTsPadData;  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:130 */
#endif /* TWCTYPE_MpegTsPadData_DEFINED */

#ifndef TWCTYPE_MpegTsPesHist_DEFINED
#define TWCTYPE_MpegTsPesHist_DEFINED
typedef struct _twcanon_86164 MpegTsPesHist;  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:275 */
#endif /* TWCTYPE_MpegTsPesHist_DEFINED */

#ifndef TWCTYPE_PERF_COUNTERSET_INSTANCE_DEFINED
#define TWCTYPE_PERF_COUNTERSET_INSTANCE_DEFINED
typedef struct _PERF_COUNTERSET_INSTANCE PERF_COUNTERSET_INSTANCE;  /* ../I2jPipeline/PerfCounters/perflib.h:98 */
#endif /* TWCTYPE_PERF_COUNTERSET_INSTANCE_DEFINED */

#ifndef TWCTYPE_PESFieldID_DEFINED
#define TWCTYPE_PESFieldID_DEFINED
typedef enum _twcanon_19f3f9 PESFieldID;  /* ../I2jGstLib/mpegtsdemux/pesparse.h:51 */
#endif /* TWCTYPE_PESFieldID_DEFINED */

#ifndef TWCTYPE_PESHeader_DEFINED
#define TWCTYPE_PESHeader_DEFINED
typedef struct _twcanon_19f4d8 PESHeader;  /* ../I2jGstLib/mpegtsdemux/pesparse.h:106 */
#endif /* TWCTYPE_PESHeader_DEFINED */

#ifndef TWCTYPE_PESHeaderFlags_DEFINED
#define TWCTYPE_PESHeaderFlags_DEFINED
typedef enum _twcanon_19f2a7 PESHeaderFlags;  /* ../I2jGstLib/mpegtsdemux/pesparse.h:34 */
#endif /* TWCTYPE_PESHeaderFlags_DEFINED */

#ifndef TWCTYPE_PESParsingResult_DEFINED
#define TWCTYPE_PESParsingResult_DEFINED
typedef enum _twcanon_19f47c PESParsingResult;  /* ../I2jGstLib/mpegtsdemux/pesparse.h:57 */
#endif /* TWCTYPE_PESParsingResult_DEFINED */

#ifndef TWCTYPE_PESTrickModeControl_DEFINED
#define TWCTYPE_PESTrickModeControl_DEFINED
typedef enum _twcanon_19f325 PESTrickModeControl;  /* ../I2jGstLib/mpegtsdemux/pesparse.h:44 */
#endif /* TWCTYPE_PESTrickModeControl_DEFINED */

#ifndef TWCTYPE_PIDLookup_DEFINED
#define TWCTYPE_PIDLookup_DEFINED
typedef struct _twcanon_1830a6 PIDLookup;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:417 */
#endif /* TWCTYPE_PIDLookup_DEFINED */

#ifndef TWCTYPE_PendingPacketState_DEFINED
#define TWCTYPE_PendingPacketState_DEFINED
typedef enum _twcanon_1a64a9 PendingPacketState;  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:110 */
#endif /* TWCTYPE_PendingPacketState_DEFINED */

#ifndef TWCTYPE_QueryPerformanceParams_DEFINED
#define TWCTYPE_QueryPerformanceParams_DEFINED
typedef struct QueryPerformanceParamsStruct QueryPerformanceParams;  /* ../../../../../../pc/src/common/tsii_ioctl.h:232 */
#endif /* TWCTYPE_QueryPerformanceParams_DEFINED */

#ifndef TWCTYPE_StreamData_DEFINED
#define TWCTYPE_StreamData_DEFINED
typedef struct _twcanon_869b0 StreamData;  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:175 */
#endif /* TWCTYPE_StreamData_DEFINED */

#ifndef TWCTYPE_TSDemuxStream_DEFINED
#define TWCTYPE_TSDemuxStream_DEFINED
typedef struct _TSDemuxStream TSDemuxStream;  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:56 */
#endif /* TWCTYPE_TSDemuxStream_DEFINED */

#ifndef TWCTYPE_TSII_VITC_DEFINED
#define TWCTYPE_TSII_VITC_DEFINED
typedef struct TSII_VITC_STRUCT TSII_VITC;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:38 */
#endif /* TWCTYPE_TSII_VITC_DEFINED */

#ifndef TWCTYPE_TsDemuxProgIter_DEFINED
#define TWCTYPE_TsDemuxProgIter_DEFINED
typedef struct _twcanon_1a652c TsDemuxProgIter;  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:191 */
#endif /* TWCTYPE_TsDemuxProgIter_DEFINED */

#ifndef TWCTYPE_TsMux_DEFINED
#define TWCTYPE_TsMux_DEFINED
typedef struct TsMux TsMux;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:107 */
#endif /* TWCTYPE_TsMux_DEFINED */

#ifndef TWCTYPE_TsMuxDpiPids_DEFINED
#define TWCTYPE_TsMuxDpiPids_DEFINED
typedef struct _twcanon_852c8 TsMuxDpiPids;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:135 */
#endif /* TWCTYPE_TsMuxDpiPids_DEFINED */

#ifndef TWCTYPE_TsMuxOutBuf_DEFINED
#define TWCTYPE_TsMuxOutBuf_DEFINED
typedef struct _twcanon_85203 TsMuxOutBuf;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:115 */
#endif /* TWCTYPE_TsMuxOutBuf_DEFINED */

#ifndef TWCTYPE_TsMuxPacketInfo_DEFINED
#define TWCTYPE_TsMuxPacketInfo_DEFINED
typedef struct TsMuxPacketInfo TsMuxPacketInfo;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:123 */
#endif /* TWCTYPE_TsMuxPacketInfo_DEFINED */

#ifndef TWCTYPE_TsMuxProgram_DEFINED
#define TWCTYPE_TsMuxProgram_DEFINED
typedef struct TsMuxProgram TsMuxProgram;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:124 */
#endif /* TWCTYPE_TsMuxProgram_DEFINED */

#ifndef TWCTYPE_TsMuxSection_DEFINED
#define TWCTYPE_TsMuxSection_DEFINED
typedef struct TsMuxSection TsMuxSection;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:106 */
#endif /* TWCTYPE_TsMuxSection_DEFINED */

#ifndef TWCTYPE_TsMuxStream_DEFINED
#define TWCTYPE_TsMuxStream_DEFINED
typedef struct TsMuxStream TsMuxStream;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:125 */
#endif /* TWCTYPE_TsMuxStream_DEFINED */

#ifndef TWCTYPE_TsMuxStreamBuffer_DEFINED
#define TWCTYPE_TsMuxStreamBuffer_DEFINED
typedef struct TsMuxStreamBuffer TsMuxStreamBuffer;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:91 */
#endif /* TWCTYPE_TsMuxStreamBuffer_DEFINED */

#ifndef TWCTYPE_TsMuxStreamState_DEFINED
#define TWCTYPE_TsMuxStreamState_DEFINED
typedef enum TsMuxStreamState TsMuxStreamState;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:90 */
#endif /* TWCTYPE_TsMuxStreamState_DEFINED */

#ifndef TWCTYPE_TsMuxStreamType_DEFINED
#define TWCTYPE_TsMuxStreamType_DEFINED
typedef enum TsMuxStreamType TsMuxStreamType;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:89 */
#endif /* TWCTYPE_TsMuxStreamType_DEFINED */

#ifndef TWCTYPE_TsiiUserFrame_DEFINED
#define TWCTYPE_TsiiUserFrame_DEFINED
typedef struct TsiiUserFrameStruct TsiiUserFrame;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:86 */
#endif /* TWCTYPE_TsiiUserFrame_DEFINED */

#ifndef TWCTYPE_TsiiUserFrameCc_DEFINED
#define TWCTYPE_TsiiUserFrameCc_DEFINED
typedef struct _twcanon_35ef3 TsiiUserFrameCc;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:46 */
#endif /* TWCTYPE_TsiiUserFrameCc_DEFINED */

#ifndef TWCTYPE_TsiiUserFrameGpi_DEFINED
#define TWCTYPE_TsiiUserFrameGpi_DEFINED
typedef struct _twcanon_35f54 TsiiUserFrameGpi;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:54 */
#endif /* TWCTYPE_TsiiUserFrameGpi_DEFINED */

#ifndef TWCTYPE_TsiiUserFrameHeader_DEFINED
#define TWCTYPE_TsiiUserFrameHeader_DEFINED
typedef struct TsiiUserFrameHeaderStruct TsiiUserFrameHeader;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:72 */
#endif /* TWCTYPE_TsiiUserFrameHeader_DEFINED */

#ifndef TWCTYPE_TwcA52MdCapture_DEFINED
#define TWCTYPE_TwcA52MdCapture_DEFINED
typedef struct _twcanon_b362d TwcA52MdCapture;  /* ../I2jGstLib/TwcA52MdCapture.h:27 */
#endif /* TWCTYPE_TwcA52MdCapture_DEFINED */

#ifndef TWCTYPE_TwcA52MetaQueue_DEFINED
#define TWCTYPE_TwcA52MetaQueue_DEFINED
typedef struct TwcA52MetaQueue_s TwcA52MetaQueue;  /* ../I2jGstLib/TwcA52MetaQueue.h:10 */
#endif /* TWCTYPE_TwcA52MetaQueue_DEFINED */

#ifndef TWCTYPE_TwcA52MetaQueueConsumer_DEFINED
#define TWCTYPE_TwcA52MetaQueueConsumer_DEFINED
typedef struct _twcanon_20fdd TwcA52MetaQueueConsumer;  /* ../I2jGstLib/TwcA52MetaQueue.h:94 */
#endif /* TWCTYPE_TwcA52MetaQueueConsumer_DEFINED */

#ifndef TWCTYPE_TwcA52MetaQueueEntry_DEFINED
#define TWCTYPE_TwcA52MetaQueueEntry_DEFINED
typedef struct _twcanon_12b0a TwcA52MetaQueueEntry;  /* ../I2jGstLib/TwcA52MetaQueue.h:21 */
#endif /* TWCTYPE_TwcA52MetaQueueEntry_DEFINED */

#ifndef TWCTYPE_TwcA52MetaQueueSrc_DEFINED
#define TWCTYPE_TwcA52MetaQueueSrc_DEFINED
typedef struct TwcA52MetaQueueSrc_s TwcA52MetaQueueSrc;  /* ../I2jGstLib/TwcA52MetaQueue.h:11 */
#endif /* TWCTYPE_TwcA52MetaQueueSrc_DEFINED */

#ifndef TWCTYPE_TwcA52b_bsi_t_DEFINED
#define TWCTYPE_TwcA52b_bsi_t_DEFINED
typedef struct TwcA52b_ebsi_s TwcA52b_bsi_t;  /* ../I2jGstLib/TwcA52b.h:85 */
#endif /* TWCTYPE_TwcA52b_bsi_t_DEFINED */

#ifndef TWCTYPE_TwcAc3Enc_DEFINED
#define TWCTYPE_TwcAc3Enc_DEFINED
typedef struct _twcanon_be945 TwcAc3Enc;  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.h:45 */
#endif /* TWCTYPE_TwcAc3Enc_DEFINED */

#ifndef TWCTYPE_TwcAc3EncConfig_DEFINED
#define TWCTYPE_TwcAc3EncConfig_DEFINED
typedef struct _twcanon_bcdfc TwcAc3EncConfig;  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:74 */
#endif /* TWCTYPE_TwcAc3EncConfig_DEFINED */

#ifndef TWCTYPE_TwcAc3EncConfigAcmod_DEFINED
#define TWCTYPE_TwcAc3EncConfigAcmod_DEFINED
typedef struct _twcanon_bd2a9 TwcAc3EncConfigAcmod;  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:204 */
#endif /* TWCTYPE_TwcAc3EncConfigAcmod_DEFINED */

#ifndef TWCTYPE_TwcAudioLevel_DEFINED
#define TWCTYPE_TwcAudioLevel_DEFINED
typedef struct _TwcAudioLevel TwcAudioLevel;  /* ../I2jGstLib/TwcAudioLevel.h:19 */
#endif /* TWCTYPE_TwcAudioLevel_DEFINED */

#ifndef TWCTYPE_TwcAudioLevelClass_DEFINED
#define TWCTYPE_TwcAudioLevelClass_DEFINED
typedef struct _TwcAudioLevelClass TwcAudioLevelClass;  /* ../I2jGstLib/TwcAudioLevel.h:20 */
#endif /* TWCTYPE_TwcAudioLevelClass_DEFINED */

#ifndef TWCTYPE_TwcAudioMixer_DEFINED
#define TWCTYPE_TwcAudioMixer_DEFINED
typedef struct _GstLiveAdder TwcAudioMixer;  /* ../I2jGstLib/TwcAudioMixer.h:46 */
#endif /* TWCTYPE_TwcAudioMixer_DEFINED */

#ifndef TWCTYPE_TwcAudioMixerClass_DEFINED
#define TWCTYPE_TwcAudioMixerClass_DEFINED
typedef struct _GstLiveAdderClass TwcAudioMixerClass;  /* ../I2jGstLib/TwcAudioMixer.h:47 */
#endif /* TWCTYPE_TwcAudioMixerClass_DEFINED */

#ifndef TWCTYPE_TwcAuxioMixMeta_DEFINED
#define TWCTYPE_TwcAuxioMixMeta_DEFINED
typedef struct _TwcAuxioMixMeta TwcAuxioMixMeta;  /* ../I2jGstLib/TwcAudioMixMeta.h:8 */
#endif /* TWCTYPE_TwcAuxioMixMeta_DEFINED */

#ifndef TWCTYPE_TwcAuxioMixMetaData_DEFINED
#define TWCTYPE_TwcAuxioMixMetaData_DEFINED
typedef struct _twcanon_5e930 TwcAuxioMixMetaData;  /* ../I2jGstLib/TwcAudioMixMeta.h:16 */
#endif /* TWCTYPE_TwcAuxioMixMetaData_DEFINED */

#ifndef TWCTYPE_TwcBarAvBin_DEFINED
#define TWCTYPE_TwcBarAvBin_DEFINED
typedef struct _TwcBarAvBin TwcBarAvBin;  /* ../I2jGstLib/TwcBarAvBin.h:22 */
#endif /* TWCTYPE_TwcBarAvBin_DEFINED */

#ifndef TWCTYPE_TwcBarAvBinClass_DEFINED
#define TWCTYPE_TwcBarAvBinClass_DEFINED
typedef struct _TwcBarAvBinClass TwcBarAvBinClass;  /* ../I2jGstLib/TwcBarAvBin.h:23 */
#endif /* TWCTYPE_TwcBarAvBinClass_DEFINED */

#ifndef TWCTYPE_TwcByteSwap_DEFINED
#define TWCTYPE_TwcByteSwap_DEFINED
typedef struct _TwcByteSwap TwcByteSwap;  /* ../I2jGstLib/TwcByteSwap.h:36 */
#endif /* TWCTYPE_TwcByteSwap_DEFINED */

#ifndef TWCTYPE_TwcByteSwapClass_DEFINED
#define TWCTYPE_TwcByteSwapClass_DEFINED
typedef struct _TwcByteSwapClass TwcByteSwapClass;  /* ../I2jGstLib/TwcByteSwap.h:41 */
#endif /* TWCTYPE_TwcByteSwapClass_DEFINED */

#ifndef TWCTYPE_TwcCcDebug_DEFINED
#define TWCTYPE_TwcCcDebug_DEFINED
typedef struct _twcanon_2eec1 TwcCcDebug;  /* ../I2jGstLib/TwcCcDebug.h:14 */
#endif /* TWCTYPE_TwcCcDebug_DEFINED */

#ifndef TWCTYPE_TwcCcQueue_DEFINED
#define TWCTYPE_TwcCcQueue_DEFINED
typedef struct TwcCcQueue_s TwcCcQueue;  /* ../I2jGstLib/TwcCcQueue.h:10 */
#endif /* TWCTYPE_TwcCcQueue_DEFINED */

#ifndef TWCTYPE_TwcCcQueueConsumer_DEFINED
#define TWCTYPE_TwcCcQueueConsumer_DEFINED
typedef struct _twcanon_36c93 TwcCcQueueConsumer;  /* ../I2jGstLib/TwcCcQueue.h:89 */
#endif /* TWCTYPE_TwcCcQueueConsumer_DEFINED */

#ifndef TWCTYPE_TwcCcQueueEntry_DEFINED
#define TWCTYPE_TwcCcQueueEntry_DEFINED
typedef struct _twcanon_12530 TwcCcQueueEntry;  /* ../I2jGstLib/TwcCcQueue.h:21 */
#endif /* TWCTYPE_TwcCcQueueEntry_DEFINED */

#ifndef TWCTYPE_TwcCcQueueSrc_DEFINED
#define TWCTYPE_TwcCcQueueSrc_DEFINED
typedef struct TwcCcQueueSrc_s TwcCcQueueSrc;  /* ../I2jGstLib/TwcCcQueue.h:11 */
#endif /* TWCTYPE_TwcCcQueueSrc_DEFINED */

#ifndef TWCTYPE_TwcCirrusExerciser_DEFINED
#define TWCTYPE_TwcCirrusExerciser_DEFINED
typedef struct _twcanon_e53ca TwcCirrusExerciser;  /* ../I2jGstLib/TwcCirrusExerciser.h:18 */
#endif /* TWCTYPE_TwcCirrusExerciser_DEFINED */

#ifndef TWCTYPE_TwcCirrusMon_DEFINED
#define TWCTYPE_TwcCirrusMon_DEFINED
typedef struct _twcanon_cdb19 TwcCirrusMon;  /* ../I2jGstLib/TwcCirrusMon.h:51 */
#endif /* TWCTYPE_TwcCirrusMon_DEFINED */

#ifndef TWCTYPE_TwcCirrusMonParam_DEFINED
#define TWCTYPE_TwcCirrusMonParam_DEFINED
typedef struct _twcanon_cdde6 TwcCirrusMonParam;  /* ../I2jGstLib/TwcCirrusMon.c:50 */
#endif /* TWCTYPE_TwcCirrusMonParam_DEFINED */

#ifndef TWCTYPE_TwcCirrusMonStats_DEFINED
#define TWCTYPE_TwcCirrusMonStats_DEFINED
typedef struct _twcanon_cd992 TwcCirrusMonStats;  /* ../I2jGstLib/TwcCirrusMon.h:28 */
#endif /* TWCTYPE_TwcCirrusMonStats_DEFINED */

#ifndef TWCTYPE_TwcCirrusOutMgr_DEFINED
#define TWCTYPE_TwcCirrusOutMgr_DEFINED
typedef struct _TwcCirrusOutMgr TwcCirrusOutMgr;  /* ../I2jGstLib/TwcCirrusOutMgr.h:23 */
#endif /* TWCTYPE_TwcCirrusOutMgr_DEFINED */

#ifndef TWCTYPE_TwcCirrusOutMgrAudio_DEFINED
#define TWCTYPE_TwcCirrusOutMgrAudio_DEFINED
typedef struct _twcanon_47787 TwcCirrusOutMgrAudio;  /* ../I2jGstLib/TwcCirrusOutMgr.h:35 */
#endif /* TWCTYPE_TwcCirrusOutMgrAudio_DEFINED */

#ifndef TWCTYPE_TwcCirrusOutMgrClass_DEFINED
#define TWCTYPE_TwcCirrusOutMgrClass_DEFINED
typedef struct _TwcCirrusOutMgrClass TwcCirrusOutMgrClass;  /* ../I2jGstLib/TwcCirrusOutMgr.h:24 */
#endif /* TWCTYPE_TwcCirrusOutMgrClass_DEFINED */

#ifndef TWCTYPE_TwcCirrusSink_DEFINED
#define TWCTYPE_TwcCirrusSink_DEFINED
typedef struct _TwcCirrusSink TwcCirrusSink;  /* ../I2jGstLib/TwcCirrusSink.h:35 */
#endif /* TWCTYPE_TwcCirrusSink_DEFINED */

#ifndef TWCTYPE_TwcCirrusSinkClass_DEFINED
#define TWCTYPE_TwcCirrusSinkClass_DEFINED
typedef struct _TwcCirrusSinkClass TwcCirrusSinkClass;  /* ../I2jGstLib/TwcCirrusSink.h:36 */
#endif /* TWCTYPE_TwcCirrusSinkClass_DEFINED */

#ifndef TWCTYPE_TwcDbyDec_DEFINED
#define TWCTYPE_TwcDbyDec_DEFINED
typedef struct _TwcDbyDec TwcDbyDec;  /* ../I2jGstLib/TwcDbyDec.h:22 */
#endif /* TWCTYPE_TwcDbyDec_DEFINED */

#ifndef TWCTYPE_TwcDbyDecClass_DEFINED
#define TWCTYPE_TwcDbyDecClass_DEFINED
typedef struct _TwcDbyDecClass TwcDbyDecClass;  /* ../I2jGstLib/TwcDbyDec.h:23 */
#endif /* TWCTYPE_TwcDbyDecClass_DEFINED */

#ifndef TWCTYPE_TwcDbyDecPriv_DEFINED
#define TWCTYPE_TwcDbyDecPriv_DEFINED
typedef struct _TwcDbyDecPriv TwcDbyDecPriv;  /* ../I2jGstLib/TwcDbyDec.h:25 */
#endif /* TWCTYPE_TwcDbyDecPriv_DEFINED */

#ifndef TWCTYPE_TwcDecodeBinIn_DEFINED
#define TWCTYPE_TwcDecodeBinIn_DEFINED
typedef enum _twcanon_1b8f79 TwcDecodeBinIn;  /* ../I2jGstLib/TwcDecodeBin.h:22 */
#endif /* TWCTYPE_TwcDecodeBinIn_DEFINED */

#ifndef TWCTYPE_TwcDecodeBinInOpt_DEFINED
#define TWCTYPE_TwcDecodeBinInOpt_DEFINED
typedef enum _twcanon_b2a5b TwcDecodeBinInOpt;  /* ../I2jGstLib/TwcDecodeBin.h:42 */
#endif /* TWCTYPE_TwcDecodeBinInOpt_DEFINED */

#ifndef TWCTYPE_TwcDecodeBinPt_DEFINED
#define TWCTYPE_TwcDecodeBinPt_DEFINED
typedef enum _twcanon_a301b TwcDecodeBinPt;  /* ../I2jGstLib/TwcDecodeBin.h:63 */
#endif /* TWCTYPE_TwcDecodeBinPt_DEFINED */

#ifndef TWCTYPE_TwcDpiHeader_DEFINED
#define TWCTYPE_TwcDpiHeader_DEFINED
typedef struct _twcanon_3618e TwcDpiHeader;  /* ../I2jGstLib/TwcDpiScte35.h:14 */
#endif /* TWCTYPE_TwcDpiHeader_DEFINED */

#ifndef TWCTYPE_TwcDpiScte35SpliceInfo_DEFINED
#define TWCTYPE_TwcDpiScte35SpliceInfo_DEFINED
typedef struct _twcanon_36517 TwcDpiScte35SpliceInfo;  /* ../I2jGstLib/TwcDpiScte35.h:90 */
#endif /* TWCTYPE_TwcDpiScte35SpliceInfo_DEFINED */

#ifndef TWCTYPE_TwcEmAudioMgr_DEFINED
#define TWCTYPE_TwcEmAudioMgr_DEFINED
typedef struct TwcEmAudioMgr_s TwcEmAudioMgr;  /* ../I2jGstLib/TwcEmAudioMgr.h:7 */
#endif /* TWCTYPE_TwcEmAudioMgr_DEFINED */

#ifndef TWCTYPE_TwcEmAudioMgrSrc_DEFINED
#define TWCTYPE_TwcEmAudioMgrSrc_DEFINED
typedef enum _twcanon_1b2307 TwcEmAudioMgrSrc;  /* ../I2jGstLib/TwcEmAudioMgr.h:20 */
#endif /* TWCTYPE_TwcEmAudioMgrSrc_DEFINED */

#ifndef TWCTYPE_TwcEncoderOutMgr_DEFINED
#define TWCTYPE_TwcEncoderOutMgr_DEFINED
typedef struct _TwcEncoderOutMgr TwcEncoderOutMgr;  /* ../I2jGstLib/TwcEncoderOutMgr.h:24 */
#endif /* TWCTYPE_TwcEncoderOutMgr_DEFINED */

#ifndef TWCTYPE_TwcEncoderOutMgrClass_DEFINED
#define TWCTYPE_TwcEncoderOutMgrClass_DEFINED
typedef struct _TwcEncoderOutMgrClass TwcEncoderOutMgrClass;  /* ../I2jGstLib/TwcEncoderOutMgr.h:25 */
#endif /* TWCTYPE_TwcEncoderOutMgrClass_DEFINED */

#ifndef TWCTYPE_TwcEncoderOutMgrDest_DEFINED
#define TWCTYPE_TwcEncoderOutMgrDest_DEFINED
typedef enum _twcanon_1b84fa TwcEncoderOutMgrDest;  /* ../I2jGstLib/TwcEncoderOutMgr.h:41 */
#endif /* TWCTYPE_TwcEncoderOutMgrDest_DEFINED */

#ifndef TWCTYPE_TwcEsDecodeBin_DEFINED
#define TWCTYPE_TwcEsDecodeBin_DEFINED
typedef struct _TwcEsDecodeBin TwcEsDecodeBin;  /* ../I2jGstLib/TwcEsDecodeBin.h:29 */
#endif /* TWCTYPE_TwcEsDecodeBin_DEFINED */

#ifndef TWCTYPE_TwcEsDecodeBinClass_DEFINED
#define TWCTYPE_TwcEsDecodeBinClass_DEFINED
typedef struct _TwcEsDecodeBinClass TwcEsDecodeBinClass;  /* ../I2jGstLib/TwcEsDecodeBin.h:30 */
#endif /* TWCTYPE_TwcEsDecodeBinClass_DEFINED */

#ifndef TWCTYPE_TwcEsDecodeBinStatsIx_DEFINED
#define TWCTYPE_TwcEsDecodeBinStatsIx_DEFINED
typedef enum _twcanon_162125 TwcEsDecodeBinStatsIx;  /* ../I2jGstLib/TwcEsDecodeBin.h:135 */
#endif /* TWCTYPE_TwcEsDecodeBinStatsIx_DEFINED */

#ifndef TWCTYPE_TwcEss_DEFINED
#define TWCTYPE_TwcEss_DEFINED
typedef struct _TwcEss TwcEss;  /* ../I2jGstLib/TwcEss.h:26 */
#endif /* TWCTYPE_TwcEss_DEFINED */

#ifndef TWCTYPE_TwcEssClass_DEFINED
#define TWCTYPE_TwcEssClass_DEFINED
typedef struct _TwcEssClass TwcEssClass;  /* ../I2jGstLib/TwcEss.h:27 */
#endif /* TWCTYPE_TwcEssClass_DEFINED */

#ifndef TWCTYPE_TwcEssPadId_DEFINED
#define TWCTYPE_TwcEssPadId_DEFINED
typedef enum _twcanon_21317 TwcEssPadId;  /* ../I2jGstLib/TwcEss.h:39 */
#endif /* TWCTYPE_TwcEssPadId_DEFINED */

#ifndef TWCTYPE_TwcEvtFwd_DEFINED
#define TWCTYPE_TwcEvtFwd_DEFINED
typedef enum _twcanon_a7db4 TwcEvtFwd;  /* ../I2jGstLib/TwcInputSelector.c:235 */
#endif /* TWCTYPE_TwcEvtFwd_DEFINED */

#ifndef TWCTYPE_TwcFileDecodeBin_DEFINED
#define TWCTYPE_TwcFileDecodeBin_DEFINED
typedef struct _TwcFileDecodeBin TwcFileDecodeBin;  /* ../I2jGstLib/TwcFileDecodeBin.h:25 */
#endif /* TWCTYPE_TwcFileDecodeBin_DEFINED */

#ifndef TWCTYPE_TwcFileDecodeBinClass_DEFINED
#define TWCTYPE_TwcFileDecodeBinClass_DEFINED
typedef struct _TwcFileDecodeBinClass TwcFileDecodeBinClass;  /* ../I2jGstLib/TwcFileDecodeBin.h:26 */
#endif /* TWCTYPE_TwcFileDecodeBinClass_DEFINED */

#ifndef TWCTYPE_TwcFileDecodeBinStatsIx_DEFINED
#define TWCTYPE_TwcFileDecodeBinStatsIx_DEFINED
typedef enum _twcanon_17388f TwcFileDecodeBinStatsIx;  /* ../I2jGstLib/TwcFileDecodeBin.h:118 */
#endif /* TWCTYPE_TwcFileDecodeBinStatsIx_DEFINED */

#ifndef TWCTYPE_TwcFilmMode_DEFINED
#define TWCTYPE_TwcFilmMode_DEFINED
typedef struct _TwcFilmMode TwcFilmMode;  /* ../I2jGstLib/TwcFilmMode.h:23 */
#endif /* TWCTYPE_TwcFilmMode_DEFINED */

#ifndef TWCTYPE_TwcFilmModeClass_DEFINED
#define TWCTYPE_TwcFilmModeClass_DEFINED
typedef struct _TwcFilmModeClass TwcFilmModeClass;  /* ../I2jGstLib/TwcFilmMode.h:24 */
#endif /* TWCTYPE_TwcFilmModeClass_DEFINED */

#ifndef TWCTYPE_TwcFilmModeTraceData_DEFINED
#define TWCTYPE_TwcFilmModeTraceData_DEFINED
typedef struct _twcanon_29c4b TwcFilmModeTraceData;  /* ../I2jGstLib/TwcFilmMode.h:38 */
#endif /* TWCTYPE_TwcFilmModeTraceData_DEFINED */

#ifndef TWCTYPE_TwcFrameMux_DEFINED
#define TWCTYPE_TwcFrameMux_DEFINED
typedef struct _TwcFrameMux TwcFrameMux;  /* ../I2jGstLib/TwcFrameMux.h:26 */
#endif /* TWCTYPE_TwcFrameMux_DEFINED */

#ifndef TWCTYPE_TwcFrameMuxAudioSection_DEFINED
#define TWCTYPE_TwcFrameMuxAudioSection_DEFINED
typedef struct _twcanon_3707a TwcFrameMuxAudioSection;  /* ../I2jGstLib/TwcFrameMux.h:45 */
#endif /* TWCTYPE_TwcFrameMuxAudioSection_DEFINED */

#ifndef TWCTYPE_TwcFrameMuxClass_DEFINED
#define TWCTYPE_TwcFrameMuxClass_DEFINED
typedef struct _TwcFrameMuxClass TwcFrameMuxClass;  /* ../I2jGstLib/TwcFrameMux.h:27 */
#endif /* TWCTYPE_TwcFrameMuxClass_DEFINED */

#ifndef TWCTYPE_TwcFrameMuxPadData_DEFINED
#define TWCTYPE_TwcFrameMuxPadData_DEFINED
typedef struct _TwcFrameMuxPadData TwcFrameMuxPadData;  /* ../I2jGstLib/TwcFrameMux.h:28 */
#endif /* TWCTYPE_TwcFrameMuxPadData_DEFINED */

#ifndef TWCTYPE_TwcFrameMuxSt_DEFINED
#define TWCTYPE_TwcFrameMuxSt_DEFINED
typedef enum _twcanon_37256 TwcFrameMuxSt;  /* ../I2jGstLib/TwcFrameMux.h:78 */
#endif /* TWCTYPE_TwcFrameMuxSt_DEFINED */

#ifndef TWCTYPE_TwcFrameTestData_DEFINED
#define TWCTYPE_TwcFrameTestData_DEFINED
typedef struct _twcanon_36950 TwcFrameTestData;  /* ../I2jGstLib/TwcFrameTestData.h:40 */
#endif /* TWCTYPE_TwcFrameTestData_DEFINED */

#ifndef TWCTYPE_TwcFrameTestDataGen_DEFINED
#define TWCTYPE_TwcFrameTestDataGen_DEFINED
typedef enum _twcanon_368ab TwcFrameTestDataGen;  /* ../I2jGstLib/TwcFrameTestData.h:29 */
#endif /* TWCTYPE_TwcFrameTestDataGen_DEFINED */

#ifndef TWCTYPE_TwcGfxDemux_DEFINED
#define TWCTYPE_TwcGfxDemux_DEFINED
typedef struct _TwcGfxDemux TwcGfxDemux;  /* ../I2jGstLib/TwcGfxDemux.h:23 */
#endif /* TWCTYPE_TwcGfxDemux_DEFINED */

#ifndef TWCTYPE_TwcGfxDemuxClass_DEFINED
#define TWCTYPE_TwcGfxDemuxClass_DEFINED
typedef struct _TwcGfxDemuxClass TwcGfxDemuxClass;  /* ../I2jGstLib/TwcGfxDemux.h:24 */
#endif /* TWCTYPE_TwcGfxDemuxClass_DEFINED */

#ifndef TWCTYPE_TwcGfxSrc_DEFINED
#define TWCTYPE_TwcGfxSrc_DEFINED
typedef struct _TwcGfxSrc TwcGfxSrc;  /* ../I2jGstLib/TwcGfxSrc.h:21 */
#endif /* TWCTYPE_TwcGfxSrc_DEFINED */

#ifndef TWCTYPE_TwcGfxSrcClass_DEFINED
#define TWCTYPE_TwcGfxSrcClass_DEFINED
typedef struct _TwcGfxSrcClass TwcGfxSrcClass;  /* ../I2jGstLib/TwcGfxSrc.h:22 */
#endif /* TWCTYPE_TwcGfxSrcClass_DEFINED */

#ifndef TWCTYPE_TwcGstDbyCopyEnt_DEFINED
#define TWCTYPE_TwcGstDbyCopyEnt_DEFINED
typedef struct _twcanon_f9627 TwcGstDbyCopyEnt;  /* ../I2jGstLib/TwcDbyDec.c:1148 */
#endif /* TWCTYPE_TwcGstDbyCopyEnt_DEFINED */

#ifndef TWCTYPE_TwcGstTSDemux_DEFINED
#define TWCTYPE_TwcGstTSDemux_DEFINED
typedef struct _GstTSDemux TwcGstTSDemux;  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:53 */
#endif /* TWCTYPE_TwcGstTSDemux_DEFINED */

#ifndef TWCTYPE_TwcGstTSDemuxClass_DEFINED
#define TWCTYPE_TwcGstTSDemuxClass_DEFINED
typedef struct _GstTSDemuxClass TwcGstTSDemuxClass;  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:54 */
#endif /* TWCTYPE_TwcGstTSDemuxClass_DEFINED */

#ifndef TWCTYPE_TwcGstThreadInfo_DEFINED
#define TWCTYPE_TwcGstThreadInfo_DEFINED
typedef struct _twcanon_5db TwcGstThreadInfo;  /* ../I2jGstLib/TwcGstThreadInfo.h:26 */
#endif /* TWCTYPE_TwcGstThreadInfo_DEFINED */

#ifndef TWCTYPE_TwcGstThreadMgr_DEFINED
#define TWCTYPE_TwcGstThreadMgr_DEFINED
typedef struct _twcanon_6da TwcGstThreadMgr;  /* ../I2jGstLib/TwcGstThreadInfo.h:60 */
#endif /* TWCTYPE_TwcGstThreadMgr_DEFINED */

#ifndef TWCTYPE_TwcGstThreadPriOverride_DEFINED
#define TWCTYPE_TwcGstThreadPriOverride_DEFINED
typedef struct _twcanon_695 TwcGstThreadPriOverride;  /* ../I2jGstLib/TwcGstThreadInfo.h:52 */
#endif /* TWCTYPE_TwcGstThreadPriOverride_DEFINED */

#ifndef TWCTYPE_TwcGstUtilPropFileReader_DEFINED
#define TWCTYPE_TwcGstUtilPropFileReader_DEFINED
typedef struct _twcanon_e2e78 TwcGstUtilPropFileReader;  /* ../I2jGstLib/TwcGstUtil.h:31 */
#endif /* TWCTYPE_TwcGstUtilPropFileReader_DEFINED */

#ifndef TWCTYPE_TwcH264Sei_DEFINED
#define TWCTYPE_TwcH264Sei_DEFINED
typedef struct _twcanon_a24a2 TwcH264Sei;  /* ../I2jGstLib/TwcH264Sei.h:47 */
#endif /* TWCTYPE_TwcH264Sei_DEFINED */

#ifndef TWCTYPE_TwcHdSdOutMgr_DEFINED
#define TWCTYPE_TwcHdSdOutMgr_DEFINED
typedef struct _TwcHdSdOutMgr TwcHdSdOutMgr;  /* ../I2jGstLib/TwcHdSdOutMgr.h:23 */
#endif /* TWCTYPE_TwcHdSdOutMgr_DEFINED */

#ifndef TWCTYPE_TwcHdSdOutMgrChan_DEFINED
#define TWCTYPE_TwcHdSdOutMgrChan_DEFINED
typedef enum _twcanon_11fd31 TwcHdSdOutMgrChan;  /* ../I2jGstLib/TwcHdSdOutMgr.h:32 */
#endif /* TWCTYPE_TwcHdSdOutMgrChan_DEFINED */

#ifndef TWCTYPE_TwcHdSdOutMgrClass_DEFINED
#define TWCTYPE_TwcHdSdOutMgrClass_DEFINED
typedef struct _TwcHdSdOutMgrClass TwcHdSdOutMgrClass;  /* ../I2jGstLib/TwcHdSdOutMgr.h:24 */
#endif /* TWCTYPE_TwcHdSdOutMgrClass_DEFINED */

#ifndef TWCTYPE_TwcHdSdOutMgrOpts_DEFINED
#define TWCTYPE_TwcHdSdOutMgrOpts_DEFINED
typedef enum _twcanon_11fd96 TwcHdSdOutMgrOpts;  /* ../I2jGstLib/TwcHdSdOutMgr.h:41 */
#endif /* TWCTYPE_TwcHdSdOutMgrOpts_DEFINED */

#ifndef TWCTYPE_TwcHdSdOutMgrZoomState_DEFINED
#define TWCTYPE_TwcHdSdOutMgrZoomState_DEFINED
typedef enum _twcanon_11fe19 TwcHdSdOutMgrZoomState;  /* ../I2jGstLib/TwcHdSdOutMgr.h:50 */
#endif /* TWCTYPE_TwcHdSdOutMgrZoomState_DEFINED */

#ifndef TWCTYPE_TwcInputSelector_DEFINED
#define TWCTYPE_TwcInputSelector_DEFINED
typedef struct _GstInputSelector TwcInputSelector;  /* ../I2jGstLib/TwcInputSelector.h:45 */
#endif /* TWCTYPE_TwcInputSelector_DEFINED */

#ifndef TWCTYPE_TwcInputSelectorClass_DEFINED
#define TWCTYPE_TwcInputSelectorClass_DEFINED
typedef struct _GstInputSelectorClass TwcInputSelectorClass;  /* ../I2jGstLib/TwcInputSelector.h:46 */
#endif /* TWCTYPE_TwcInputSelectorClass_DEFINED */

#ifndef TWCTYPE_TwcLeakCheck_DEFINED
#define TWCTYPE_TwcLeakCheck_DEFINED
typedef struct _twcanon_5012a TwcLeakCheck;  /* ../I2jGstLib/TwcLeakCheck.h:38 */
#endif /* TWCTYPE_TwcLeakCheck_DEFINED */

#ifndef TWCTYPE_TwcLeakCheckEntry_DEFINED
#define TWCTYPE_TwcLeakCheckEntry_DEFINED
typedef struct _twcanon_500c9 TwcLeakCheckEntry;  /* ../I2jGstLib/TwcLeakCheck.h:16 */
#endif /* TWCTYPE_TwcLeakCheckEntry_DEFINED */

#ifndef TWCTYPE_TwcLocalMutex_DEFINED
#define TWCTYPE_TwcLocalMutex_DEFINED
typedef struct _twcanon_9a08 TwcLocalMutex;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:100 */
#endif /* TWCTYPE_TwcLocalMutex_DEFINED */

#ifndef TWCTYPE_TwcLocalOutMgr_DEFINED
#define TWCTYPE_TwcLocalOutMgr_DEFINED
typedef struct _TwcLocalOutMgr TwcLocalOutMgr;  /* ../I2jGstLib/TwcLocalOutMgr.h:23 */
#endif /* TWCTYPE_TwcLocalOutMgr_DEFINED */

#ifndef TWCTYPE_TwcLocalOutMgrAudOutType_DEFINED
#define TWCTYPE_TwcLocalOutMgrAudOutType_DEFINED
typedef enum _twcanon_1755a TwcLocalOutMgrAudOutType;  /* ../I2jGstLib/TwcLocalOutMgr.h:46 */
#endif /* TWCTYPE_TwcLocalOutMgrAudOutType_DEFINED */

#ifndef TWCTYPE_TwcLocalOutMgrClass_DEFINED
#define TWCTYPE_TwcLocalOutMgrClass_DEFINED
typedef struct _TwcLocalOutMgrClass TwcLocalOutMgrClass;  /* ../I2jGstLib/TwcLocalOutMgr.h:24 */
#endif /* TWCTYPE_TwcLocalOutMgrClass_DEFINED */

#ifndef TWCTYPE_TwcLocalOutMgrVidOutType_DEFINED
#define TWCTYPE_TwcLocalOutMgrVidOutType_DEFINED
typedef enum _twcanon_17477 TwcLocalOutMgrVidOutType;  /* ../I2jGstLib/TwcLocalOutMgr.h:35 */
#endif /* TWCTYPE_TwcLocalOutMgrVidOutType_DEFINED */

#ifndef TWCTYPE_TwcLog_DEFINED
#define TWCTYPE_TwcLog_DEFINED
typedef struct TwcLog_s TwcLog;  /* ../I2jGstLib/TwcLog.h:8 */
#endif /* TWCTYPE_TwcLog_DEFINED */

#ifndef TWCTYPE_TwcLogStdIo_DEFINED
#define TWCTYPE_TwcLogStdIo_DEFINED
typedef struct _twcanon_656bd TwcLogStdIo;  /* ../I2jGstLib/TwcLog.h:24 */
#endif /* TWCTYPE_TwcLogStdIo_DEFINED */

#ifndef TWCTYPE_TwcMpegTSDemuxBase_DEFINED
#define TWCTYPE_TwcMpegTSDemuxBase_DEFINED
typedef struct _MpegTSBase TwcMpegTSDemuxBase;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:58 */
#endif /* TWCTYPE_TwcMpegTSDemuxBase_DEFINED */

#ifndef TWCTYPE_TwcMpegTSDemuxBaseClass_DEFINED
#define TWCTYPE_TwcMpegTSDemuxBaseClass_DEFINED
typedef struct _MpegTSBaseClass TwcMpegTSDemuxBaseClass;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:59 */
#endif /* TWCTYPE_TwcMpegTSDemuxBaseClass_DEFINED */

#ifndef TWCTYPE_TwcMpegTSDemuxBaseProgram_DEFINED
#define TWCTYPE_TwcMpegTSDemuxBaseProgram_DEFINED
typedef struct _MpegTSBaseProgram TwcMpegTSDemuxBaseProgram;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:61 */
#endif /* TWCTYPE_TwcMpegTSDemuxBaseProgram_DEFINED */

#ifndef TWCTYPE_TwcMpegTSDemuxBaseStream_DEFINED
#define TWCTYPE_TwcMpegTSDemuxBaseStream_DEFINED
typedef struct _MpegTSBaseStream TwcMpegTSDemuxBaseStream;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:60 */
#endif /* TWCTYPE_TwcMpegTSDemuxBaseStream_DEFINED */

#ifndef TWCTYPE_TwcMpegTSDemuxPacketizer2_DEFINED
#define TWCTYPE_TwcMpegTSDemuxPacketizer2_DEFINED
typedef struct _MpegTSPacketizer2 TwcMpegTSDemuxPacketizer2;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:62 */
#endif /* TWCTYPE_TwcMpegTSDemuxPacketizer2_DEFINED */

#ifndef TWCTYPE_TwcMpegTSDemuxPacketizer2Class_DEFINED
#define TWCTYPE_TwcMpegTSDemuxPacketizer2Class_DEFINED
typedef struct _MpegTSPacketizer2Class TwcMpegTSDemuxPacketizer2Class;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:63 */
#endif /* TWCTYPE_TwcMpegTSDemuxPacketizer2Class_DEFINED */

#ifndef TWCTYPE_TwcMpegTSDemuxPacketizerPrivate_DEFINED
#define TWCTYPE_TwcMpegTSDemuxPacketizerPrivate_DEFINED
typedef struct _MpegTSPacketizerPrivate TwcMpegTSDemuxPacketizerPrivate;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:64 */
#endif /* TWCTYPE_TwcMpegTSDemuxPacketizerPrivate_DEFINED */

#ifndef TWCTYPE_TwcMpegTSDemuxParse2_DEFINED
#define TWCTYPE_TwcMpegTSDemuxParse2_DEFINED
typedef struct _MpegTSParse2 TwcMpegTSDemuxParse2;  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.h:48 */
#endif /* TWCTYPE_TwcMpegTSDemuxParse2_DEFINED */

#ifndef TWCTYPE_TwcMpegTSDemuxParse2Class_DEFINED
#define TWCTYPE_TwcMpegTSDemuxParse2Class_DEFINED
typedef struct _MpegTSParse2Class TwcMpegTSDemuxParse2Class;  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.h:49 */
#endif /* TWCTYPE_TwcMpegTSDemuxParse2Class_DEFINED */

#ifndef TWCTYPE_TwcMpegTsMux_DEFINED
#define TWCTYPE_TwcMpegTsMux_DEFINED
typedef struct TwcMpegTsMux TwcMpegTsMux;  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:128 */
#endif /* TWCTYPE_TwcMpegTsMux_DEFINED */

#ifndef TWCTYPE_TwcMpegTsMuxClass_DEFINED
#define TWCTYPE_TwcMpegTsMuxClass_DEFINED
typedef struct TwcMpegTsMuxClass TwcMpegTsMuxClass;  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:129 */
#endif /* TWCTYPE_TwcMpegTsMuxClass_DEFINED */

#ifndef TWCTYPE_TwcMpegUserData_DEFINED
#define TWCTYPE_TwcMpegUserData_DEFINED
typedef struct _twcanon_2eefb TwcMpegUserData;  /* ../I2jGstLib/TwcMpegUserData.h:44 */
#endif /* TWCTYPE_TwcMpegUserData_DEFINED */

#ifndef TWCTYPE_TwcMultiOutMgr_DEFINED
#define TWCTYPE_TwcMultiOutMgr_DEFINED
typedef struct _TwcMultiOutMgr TwcMultiOutMgr;  /* ../I2jGstLib/TwcMultiOutMgr.h:23 */
#endif /* TWCTYPE_TwcMultiOutMgr_DEFINED */

#ifndef TWCTYPE_TwcMultiOutMgrClass_DEFINED
#define TWCTYPE_TwcMultiOutMgrClass_DEFINED
typedef struct _TwcMultiOutMgrClass TwcMultiOutMgrClass;  /* ../I2jGstLib/TwcMultiOutMgr.h:24 */
#endif /* TWCTYPE_TwcMultiOutMgrClass_DEFINED */

#ifndef TWCTYPE_TwcNetIf_DEFINED
#define TWCTYPE_TwcNetIf_DEFINED
typedef struct TwcNetIf_s TwcNetIf;  /* ../I2jGstLib/TwcNetIf.h:14 */
#endif /* TWCTYPE_TwcNetIf_DEFINED */

#ifndef TWCTYPE_TwcNetIfs_DEFINED
#define TWCTYPE_TwcNetIfs_DEFINED
typedef struct TwcNetIfs_s TwcNetIfs;  /* ../I2jGstLib/TwcNetIf.h:11 */
#endif /* TWCTYPE_TwcNetIfs_DEFINED */

#ifndef TWCTYPE_TwcNielsenEnc_SampFmt_DEFINED
#define TWCTYPE_TwcNielsenEnc_SampFmt_DEFINED
typedef enum _twcanon_ef254 TwcNielsenEnc_SampFmt;  /* ../TwcNielsenApi/TwcNielsenApi.h:37 */
#endif /* TWCTYPE_TwcNielsenEnc_SampFmt_DEFINED */

#ifndef TWCTYPE_TwcNielsenEncoder_DEFINED
#define TWCTYPE_TwcNielsenEncoder_DEFINED
typedef struct _TwcNielsenEncoder TwcNielsenEncoder;  /* ../I2jGstLib/TwcNielsenEncoder.h:23 */
#endif /* TWCTYPE_TwcNielsenEncoder_DEFINED */

#ifndef TWCTYPE_TwcNielsenEncoderClass_DEFINED
#define TWCTYPE_TwcNielsenEncoderClass_DEFINED
typedef struct _TwcNielsenEncoderClass TwcNielsenEncoderClass;  /* ../I2jGstLib/TwcNielsenEncoder.h:24 */
#endif /* TWCTYPE_TwcNielsenEncoderClass_DEFINED */

#ifndef TWCTYPE_TwcNullOutMgr_DEFINED
#define TWCTYPE_TwcNullOutMgr_DEFINED
typedef struct _TwcNullOutMgr TwcNullOutMgr;  /* ../I2jGstLib/TwcNullOutMgr.h:23 */
#endif /* TWCTYPE_TwcNullOutMgr_DEFINED */

#ifndef TWCTYPE_TwcNullOutMgrClass_DEFINED
#define TWCTYPE_TwcNullOutMgrClass_DEFINED
typedef struct _TwcNullOutMgrClass TwcNullOutMgrClass;  /* ../I2jGstLib/TwcNullOutMgr.h:24 */
#endif /* TWCTYPE_TwcNullOutMgrClass_DEFINED */

#ifndef TWCTYPE_TwcOutMgr_DEFINED
#define TWCTYPE_TwcOutMgr_DEFINED
typedef struct _TwcOutMgr TwcOutMgr;  /* ../I2jGstLib/TwcOutMgr.h:26 */
#endif /* TWCTYPE_TwcOutMgr_DEFINED */

#ifndef TWCTYPE_TwcOutMgrClass_DEFINED
#define TWCTYPE_TwcOutMgrClass_DEFINED
typedef struct _TwcOutMgrClass TwcOutMgrClass;  /* ../I2jGstLib/TwcOutMgr.h:27 */
#endif /* TWCTYPE_TwcOutMgrClass_DEFINED */

#ifndef TWCTYPE_TwcOutMgrPadId_DEFINED
#define TWCTYPE_TwcOutMgrPadId_DEFINED
typedef enum _twcanon_12c86 TwcOutMgrPadId;  /* ../I2jGstLib/TwcOutMgr.h:38 */
#endif /* TWCTYPE_TwcOutMgrPadId_DEFINED */

#ifndef TWCTYPE_TwcPadMonitor_DEFINED
#define TWCTYPE_TwcPadMonitor_DEFINED
typedef struct _twcanon_4ee5 TwcPadMonitor;  /* ../I2jGstLib/TwcPadMonitor.h:35 */
#endif /* TWCTYPE_TwcPadMonitor_DEFINED */

#ifndef TWCTYPE_TwcPadMonitorMgr_DEFINED
#define TWCTYPE_TwcPadMonitorMgr_DEFINED
typedef struct _twcanon_4fc1 TwcPadMonitorMgr;  /* ../I2jGstLib/TwcPadMonitor.h:58 */
#endif /* TWCTYPE_TwcPadMonitorMgr_DEFINED */

#ifndef TWCTYPE_TwcPcr_DEFINED
#define TWCTYPE_TwcPcr_DEFINED
typedef struct _twcanon_4a627 TwcPcr;  /* ../I2jGstLib/TwcPcr.h:33 */
#endif /* TWCTYPE_TwcPcr_DEFINED */

#ifndef TWCTYPE_TwcPrcMgr_DEFINED
#define TWCTYPE_TwcPrcMgr_DEFINED
typedef struct _twcanon_b486e TwcPrcMgr;  /* ../I2jGstLib/prc/TwcPrcMgr.h:108 */
#endif /* TWCTYPE_TwcPrcMgr_DEFINED */

#ifndef TWCTYPE_TwcPrcMgrState_DEFINED
#define TWCTYPE_TwcPrcMgrState_DEFINED
typedef enum _twcanon_b4791 TwcPrcMgrState;  /* ../I2jGstLib/prc/TwcPrcMgr.h:64 */
#endif /* TWCTYPE_TwcPrcMgrState_DEFINED */

#ifndef TWCTYPE_TwcPrcPlPort_DEFINED
#define TWCTYPE_TwcPrcPlPort_DEFINED
typedef struct _twcanon_b4060 TwcPrcPlPort;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:28 */
#endif /* TWCTYPE_TwcPrcPlPort_DEFINED */

#ifndef TWCTYPE_TwcPrcPlayer_DEFINED
#define TWCTYPE_TwcPrcPlayer_DEFINED
typedef struct TwcPrcPlayer_s TwcPrcPlayer;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:15 */
#endif /* TWCTYPE_TwcPrcPlayer_DEFINED */

#ifndef TWCTYPE_TwcPrcPlayerStream_DEFINED
#define TWCTYPE_TwcPrcPlayerStream_DEFINED
typedef struct _twcanon_b4288 TwcPrcPlayerStream;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:91 */
#endif /* TWCTYPE_TwcPrcPlayerStream_DEFINED */

#ifndef TWCTYPE_TwcPrcPlayer_State_DEFINED
#define TWCTYPE_TwcPrcPlayer_State_DEFINED
typedef enum _twcanon_b41ba TwcPrcPlayer_State;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:68 */
#endif /* TWCTYPE_TwcPrcPlayer_State_DEFINED */

#ifndef TWCTYPE_TwcPrcSchedItem_DEFINED
#define TWCTYPE_TwcPrcSchedItem_DEFINED
typedef struct TwcPrcSchedItem_ TwcPrcSchedItem;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:16 */
#endif /* TWCTYPE_TwcPrcSchedItem_DEFINED */

#ifndef TWCTYPE_TwcPrcSettings_DEFINED
#define TWCTYPE_TwcPrcSettings_DEFINED
typedef struct _twcanon_b40cd TwcPrcSettings;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:50 */
#endif /* TWCTYPE_TwcPrcSettings_DEFINED */

#ifndef TWCTYPE_TwcPtsAndVitc_DEFINED
#define TWCTYPE_TwcPtsAndVitc_DEFINED
typedef struct _twcanon_2ec16 TwcPtsAndVitc;  /* ../I2jGstLib/TwcMpeg.h:43 */
#endif /* TWCTYPE_TwcPtsAndVitc_DEFINED */

#ifndef TWCTYPE_TwcQueue_DEFINED
#define TWCTYPE_TwcQueue_DEFINED
typedef struct _GstQueue TwcQueue;  /* ../I2jGstLib/TwcQueue.h:51 */
#endif /* TWCTYPE_TwcQueue_DEFINED */

#ifndef TWCTYPE_TwcQueueClass_DEFINED
#define TWCTYPE_TwcQueueClass_DEFINED
typedef struct _GstQueueClass TwcQueueClass;  /* ../I2jGstLib/TwcQueue.h:54 */
#endif /* TWCTYPE_TwcQueueClass_DEFINED */

#ifndef TWCTYPE_TwcSelectorPad_DEFINED
#define TWCTYPE_TwcSelectorPad_DEFINED
typedef struct _GstSelectorPad TwcSelectorPad;  /* ../I2jGstLib/TwcInputSelector.c:166 */
#endif /* TWCTYPE_TwcSelectorPad_DEFINED */

#ifndef TWCTYPE_TwcSelectorPadClass_DEFINED
#define TWCTYPE_TwcSelectorPadClass_DEFINED
typedef struct _GstSelectorPadClass TwcSelectorPadClass;  /* ../I2jGstLib/TwcInputSelector.c:167 */
#endif /* TWCTYPE_TwcSelectorPadClass_DEFINED */

#ifndef TWCTYPE_TwcShmEvent_DEFINED
#define TWCTYPE_TwcShmEvent_DEFINED
typedef struct _twcanon_80c2 TwcShmEvent;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:119 */
#endif /* TWCTYPE_TwcShmEvent_DEFINED */

#ifndef TWCTYPE_TwcShmMemory_DEFINED
#define TWCTYPE_TwcShmMemory_DEFINED
typedef struct _twcanon_80fe TwcShmMemory;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:148 */
#endif /* TWCTYPE_TwcShmMemory_DEFINED */

#ifndef TWCTYPE_TwcShmMutex_DEFINED
#define TWCTYPE_TwcShmMutex_DEFINED
typedef struct _twcanon_8062 TwcShmMutex;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:77 */
#endif /* TWCTYPE_TwcShmMutex_DEFINED */

#ifndef TWCTYPE_TwcShmPipeClient_DEFINED
#define TWCTYPE_TwcShmPipeClient_DEFINED
typedef struct TwcShmPipeClient_s TwcShmPipeClient;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:273 */
#endif /* TWCTYPE_TwcShmPipeClient_DEFINED */

#ifndef TWCTYPE_TwcShmPipeServer_DEFINED
#define TWCTYPE_TwcShmPipeServer_DEFINED
typedef struct TwcShmPipeServer_s TwcShmPipeServer;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:185 */
#endif /* TWCTYPE_TwcShmPipeServer_DEFINED */

#ifndef TWCTYPE_TwcShmPipeServerRemote_DEFINED
#define TWCTYPE_TwcShmPipeServerRemote_DEFINED
typedef struct TwcShmPipeServerRemote_s TwcShmPipeServerRemote;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:184 */
#endif /* TWCTYPE_TwcShmPipeServerRemote_DEFINED */

#ifndef TWCTYPE_TwcShmQueueCcb_DEFINED
#define TWCTYPE_TwcShmQueueCcb_DEFINED
typedef struct _twcanon_800b TwcShmQueueCcb;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:39 */
#endif /* TWCTYPE_TwcShmQueueCcb_DEFINED */

#ifndef TWCTYPE_TwcShmQueueMcb_DEFINED
#define TWCTYPE_TwcShmQueueMcb_DEFINED
typedef struct _twcanon_7f41 TwcShmQueueMcb;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:31 */
#endif /* TWCTYPE_TwcShmQueueMcb_DEFINED */

#ifndef TWCTYPE_TwcShmRpcActiveRqMgr_DEFINED
#define TWCTYPE_TwcShmRpcActiveRqMgr_DEFINED
typedef struct _twcanon_e0a2 TwcShmRpcActiveRqMgr;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:233 */
#endif /* TWCTYPE_TwcShmRpcActiveRqMgr_DEFINED */

#ifndef TWCTYPE_TwcShmRpcFilePlayerEnc_DEFINED
#define TWCTYPE_TwcShmRpcFilePlayerEnc_DEFINED
typedef enum _twcanon_daf1 TwcShmRpcFilePlayerEnc;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:94 */
#endif /* TWCTYPE_TwcShmRpcFilePlayerEnc_DEFINED */

#ifndef TWCTYPE_TwcShmRpcFilePlayerFlags_DEFINED
#define TWCTYPE_TwcShmRpcFilePlayerFlags_DEFINED
typedef enum _twcanon_db76 TwcShmRpcFilePlayerFlags;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:102 */
#endif /* TWCTYPE_TwcShmRpcFilePlayerFlags_DEFINED */

#ifndef TWCTYPE_TwcShmRpcFilePlayerFmt_DEFINED
#define TWCTYPE_TwcShmRpcFilePlayerFmt_DEFINED
typedef enum _twcanon_da4f TwcShmRpcFilePlayerFmt;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:87 */
#endif /* TWCTYPE_TwcShmRpcFilePlayerFmt_DEFINED */

#ifndef TWCTYPE_TwcShmRpcLe_DEFINED
#define TWCTYPE_TwcShmRpcLe_DEFINED
typedef struct TwcShmRpcLe_s TwcShmRpcLe;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:174 */
#endif /* TWCTYPE_TwcShmRpcLe_DEFINED */

#ifndef TWCTYPE_TwcShmRpcPlayFileRqInfo_DEFINED
#define TWCTYPE_TwcShmRpcPlayFileRqInfo_DEFINED
typedef struct _twcanon_dc1c TwcShmRpcPlayFileRqInfo;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:120 */
#endif /* TWCTYPE_TwcShmRpcPlayFileRqInfo_DEFINED */

#ifndef TWCTYPE_TwcShmRpcRq_DEFINED
#define TWCTYPE_TwcShmRpcRq_DEFINED
typedef union _twcanon_df4a TwcShmRpcRq;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:169 */
#endif /* TWCTYPE_TwcShmRpcRq_DEFINED */

#ifndef TWCTYPE_TwcShmRpcRqBase_DEFINED
#define TWCTYPE_TwcShmRpcRqBase_DEFINED
typedef struct _twcanon_d90f TwcShmRpcRqBase;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:46 */
#endif /* TWCTYPE_TwcShmRpcRqBase_DEFINED */

#ifndef TWCTYPE_TwcShmRpcRqLe_DEFINED
#define TWCTYPE_TwcShmRpcRqLe_DEFINED
typedef struct TwcShmRpcRqLe_s TwcShmRpcRqLe;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:188 */
#endif /* TWCTYPE_TwcShmRpcRqLe_DEFINED */

#ifndef TWCTYPE_TwcShmRpcSwitchProgramFlags_DEFINED
#define TWCTYPE_TwcShmRpcSwitchProgramFlags_DEFINED
typedef enum _twcanon_dced TwcShmRpcSwitchProgramFlags;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:135 */
#endif /* TWCTYPE_TwcShmRpcSwitchProgramFlags_DEFINED */

#ifndef TWCTYPE_TwcShmRpcSwitchProgramRc_DEFINED
#define TWCTYPE_TwcShmRpcSwitchProgramRc_DEFINED
typedef enum _twcanon_ddcc TwcShmRpcSwitchProgramRc;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:145 */
#endif /* TWCTYPE_TwcShmRpcSwitchProgramRc_DEFINED */

#ifndef TWCTYPE_TwcShmRpcSwitchProgramRqInfo_DEFINED
#define TWCTYPE_TwcShmRpcSwitchProgramRqInfo_DEFINED
typedef struct _twcanon_deba TwcShmRpcSwitchProgramRqInfo;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:157 */
#endif /* TWCTYPE_TwcShmRpcSwitchProgramRqInfo_DEFINED */

#ifndef TWCTYPE_TwcShmRpcTimerRqInfo_DEFINED
#define TWCTYPE_TwcShmRpcTimerRqInfo_DEFINED
typedef struct _twcanon_d96a TwcShmRpcTimerRqInfo;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:67 */
#endif /* TWCTYPE_TwcShmRpcTimerRqInfo_DEFINED */

#ifndef TWCTYPE_TwcShmRpcTimerRqInfoExt_DEFINED
#define TWCTYPE_TwcShmRpcTimerRqInfoExt_DEFINED
typedef struct _twcanon_da03 TwcShmRpcTimerRqInfoExt;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:74 */
#endif /* TWCTYPE_TwcShmRpcTimerRqInfoExt_DEFINED */

#ifndef TWCTYPE_TwcShmRqPool_DEFINED
#define TWCTYPE_TwcShmRqPool_DEFINED
typedef struct _twcanon_e04f TwcShmRqPool;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:206 */
#endif /* TWCTYPE_TwcShmRqPool_DEFINED */

#ifndef TWCTYPE_TwcStarDataBin_DEFINED
#define TWCTYPE_TwcStarDataBin_DEFINED
typedef struct _TwcStarDataBin TwcStarDataBin;  /* ../I2jGstLib/TwcStarDataBin.h:24 */
#endif /* TWCTYPE_TwcStarDataBin_DEFINED */

#ifndef TWCTYPE_TwcStarDataBinClass_DEFINED
#define TWCTYPE_TwcStarDataBinClass_DEFINED
typedef struct _TwcStarDataBinClass TwcStarDataBinClass;  /* ../I2jGstLib/TwcStarDataBin.h:25 */
#endif /* TWCTYPE_TwcStarDataBinClass_DEFINED */

#ifndef TWCTYPE_TwcStarDataBinInOpt_DEFINED
#define TWCTYPE_TwcStarDataBinInOpt_DEFINED
typedef enum _twcanon_e911b TwcStarDataBinInOpt;  /* ../I2jGstLib/TwcStarDataBin.h:33 */
#endif /* TWCTYPE_TwcStarDataBinInOpt_DEFINED */

#ifndef TWCTYPE_TwcStarDataBinStarDataPid_DEFINED
#define TWCTYPE_TwcStarDataBinStarDataPid_DEFINED
typedef struct _twcanon_e9156 TwcStarDataBinStarDataPid;  /* ../I2jGstLib/TwcStarDataBin.h:50 */
#endif /* TWCTYPE_TwcStarDataBinStarDataPid_DEFINED */

#ifndef TWCTYPE_TwcStarDataBinStatsIx_DEFINED
#define TWCTYPE_TwcStarDataBinStatsIx_DEFINED
typedef enum _twcanon_e91d6 TwcStarDataBinStatsIx;  /* ../I2jGstLib/TwcStarDataBin.h:126 */
#endif /* TWCTYPE_TwcStarDataBinStatsIx_DEFINED */

#ifndef TWCTYPE_TwcStreamClock_DEFINED
#define TWCTYPE_TwcStreamClock_DEFINED
typedef struct _TwcStreamClock TwcStreamClock;  /* ../I2jGstLib/TwcStreamClock.h:22 */
#endif /* TWCTYPE_TwcStreamClock_DEFINED */

#ifndef TWCTYPE_TwcStreamClockClass_DEFINED
#define TWCTYPE_TwcStreamClockClass_DEFINED
typedef struct _TwcStreamClockClass TwcStreamClockClass;  /* ../I2jGstLib/TwcStreamClock.h:23 */
#endif /* TWCTYPE_TwcStreamClockClass_DEFINED */

#ifndef TWCTYPE_TwcStreamClockPrivate_DEFINED
#define TWCTYPE_TwcStreamClockPrivate_DEFINED
typedef struct _TwcStreamClockPrivate TwcStreamClockPrivate;  /* ../I2jGstLib/TwcStreamClock.h:24 */
#endif /* TWCTYPE_TwcStreamClockPrivate_DEFINED */

#ifndef TWCTYPE_TwcTelnet_DEFINED
#define TWCTYPE_TwcTelnet_DEFINED
typedef struct _twcanon_4e5b3 TwcTelnet;  /* ../I2jGstLib/TwcTelnet.h:29 */
#endif /* TWCTYPE_TwcTelnet_DEFINED */

#ifndef TWCTYPE_TwcTsCcChecker_DEFINED
#define TWCTYPE_TwcTsCcChecker_DEFINED
typedef struct _twcanon_daafc TwcTsCcChecker;  /* ../I2jGstLib/TwcTsCcChecker.h:16 */
#endif /* TWCTYPE_TwcTsCcChecker_DEFINED */

#ifndef TWCTYPE_TwcTsDecodeBin_DEFINED
#define TWCTYPE_TwcTsDecodeBin_DEFINED
typedef struct _TwcTsDecodeBin TwcTsDecodeBin;  /* ../I2jGstLib/TwcTsDecodeBin.h:26 */
#endif /* TWCTYPE_TwcTsDecodeBin_DEFINED */

#ifndef TWCTYPE_TwcTsDecodeBinClass_DEFINED
#define TWCTYPE_TwcTsDecodeBinClass_DEFINED
typedef struct _TwcTsDecodeBinClass TwcTsDecodeBinClass;  /* ../I2jGstLib/TwcTsDecodeBin.h:27 */
#endif /* TWCTYPE_TwcTsDecodeBinClass_DEFINED */

#ifndef TWCTYPE_TwcTsDecodeBinStatsIx_DEFINED
#define TWCTYPE_TwcTsDecodeBinStatsIx_DEFINED
typedef enum _twcanon_16967b TwcTsDecodeBinStatsIx;  /* ../I2jGstLib/TwcTsDecodeBin.h:135 */
#endif /* TWCTYPE_TwcTsDecodeBinStatsIx_DEFINED */

#ifndef TWCTYPE_TwcTsEsSrc_DEFINED
#define TWCTYPE_TwcTsEsSrc_DEFINED
typedef struct _TwcTsEsSrc TwcTsEsSrc;  /* ../I2jGstLib/TwcTsEsSrc.h:25 */
#endif /* TWCTYPE_TwcTsEsSrc_DEFINED */

#ifndef TWCTYPE_TwcTsEsSrcCbp_DEFINED
#define TWCTYPE_TwcTsEsSrcCbp_DEFINED
typedef union _twcanon_15bb2c TwcTsEsSrcCbp;  /* ../I2jGstLib/TwcTsEsSrc.h:60 */
#endif /* TWCTYPE_TwcTsEsSrcCbp_DEFINED */

#ifndef TWCTYPE_TwcTsEsSrcClass_DEFINED
#define TWCTYPE_TwcTsEsSrcClass_DEFINED
typedef struct _TwcTsEsSrcClass TwcTsEsSrcClass;  /* ../I2jGstLib/TwcTsEsSrc.h:26 */
#endif /* TWCTYPE_TwcTsEsSrcClass_DEFINED */

#ifndef TWCTYPE_TwcTsEsSrcStarDataPid_DEFINED
#define TWCTYPE_TwcTsEsSrcStarDataPid_DEFINED
typedef struct _twcanon_15bb6c TwcTsEsSrcStarDataPid;  /* ../I2jGstLib/TwcTsEsSrc.h:70 */
#endif /* TWCTYPE_TwcTsEsSrcStarDataPid_DEFINED */

#ifndef TWCTYPE_TwcTsEsSrcStatsIx_DEFINED
#define TWCTYPE_TwcTsEsSrcStatsIx_DEFINED
typedef enum _twcanon_15bc0f TwcTsEsSrcStatsIx;  /* ../I2jGstLib/TwcTsEsSrc.h:159 */
#endif /* TWCTYPE_TwcTsEsSrcStatsIx_DEFINED */

#ifndef TWCTYPE_TwcTsMpeFilter_DEFINED
#define TWCTYPE_TwcTsMpeFilter_DEFINED
typedef struct _twcanon_da81d TwcTsMpeFilter;  /* ../I2jGstLib/TwcTsMpe.h:18 */
#endif /* TWCTYPE_TwcTsMpeFilter_DEFINED */

#ifndef TWCTYPE_TwcTsMpePcapTx_DEFINED
#define TWCTYPE_TwcTsMpePcapTx_DEFINED
typedef struct _twcanon_daaa3 TwcTsMpePcapTx;  /* ../I2jGstLib/TwcTsMpe.h:134 */
#endif /* TWCTYPE_TwcTsMpePcapTx_DEFINED */

#ifndef TWCTYPE_TwcTsMpeTx_DEFINED
#define TWCTYPE_TwcTsMpeTx_DEFINED
typedef struct _twcanon_daa17 TwcTsMpeTx;  /* ../I2jGstLib/TwcTsMpe.h:93 */
#endif /* TWCTYPE_TwcTsMpeTx_DEFINED */

#ifndef TWCTYPE_TwcTsMpeTxDestStats_DEFINED
#define TWCTYPE_TwcTsMpeTxDestStats_DEFINED
typedef struct _twcanon_e01df TwcTsMpeTxDestStats;  /* ../I2jGstLib/TwcTsMpe.h:123 */
#endif /* TWCTYPE_TwcTsMpeTxDestStats_DEFINED */

#ifndef TWCTYPE_TwcTsMpeTx_Se_DEFINED
#define TWCTYPE_TwcTsMpeTx_Se_DEFINED
typedef struct _twcanon_e044f TwcTsMpeTx_Se;  /* ../I2jGstLib/TwcTsMpe.c:524 */
#endif /* TWCTYPE_TwcTsMpeTx_Se_DEFINED */

#ifndef TWCTYPE_TwcTsMpeUdp_DEFINED
#define TWCTYPE_TwcTsMpeUdp_DEFINED
typedef struct _twcanon_da884 TwcTsMpeUdp;  /* ../I2jGstLib/TwcTsMpe.h:55 */
#endif /* TWCTYPE_TwcTsMpeUdp_DEFINED */

#ifndef TWCTYPE_TwcTsMpe_Hdrs_DEFINED
#define TWCTYPE_TwcTsMpe_Hdrs_DEFINED
typedef struct _twcanon_e03c0 TwcTsMpe_Hdrs;  /* ../I2jGstLib/TwcTsMpe.c:109 */
#endif /* TWCTYPE_TwcTsMpe_Hdrs_DEFINED */

#ifndef TWCTYPE_TwcTsMpe_IpHdr_DEFINED
#define TWCTYPE_TwcTsMpe_IpHdr_DEFINED
typedef struct _twcanon_e027c TwcTsMpe_IpHdr;  /* ../I2jGstLib/TwcTsMpe.c:85 */
#endif /* TWCTYPE_TwcTsMpe_IpHdr_DEFINED */

#ifndef TWCTYPE_TwcTsMpe_PcapHdr_DEFINED
#define TWCTYPE_TwcTsMpe_PcapHdr_DEFINED
typedef struct _twcanon_e05cb TwcTsMpe_PcapHdr;  /* ../I2jGstLib/TwcTsMpe.c:685 */
#endif /* TWCTYPE_TwcTsMpe_PcapHdr_DEFINED */

#ifndef TWCTYPE_TwcTsMpe_UdpHdr_DEFINED
#define TWCTYPE_TwcTsMpe_UdpHdr_DEFINED
typedef struct _twcanon_e035b TwcTsMpe_UdpHdr;  /* ../I2jGstLib/TwcTsMpe.c:96 */
#endif /* TWCTYPE_TwcTsMpe_UdpHdr_DEFINED */

#ifndef TWCTYPE_TwcTsMuxEss_DEFINED
#define TWCTYPE_TwcTsMuxEss_DEFINED
typedef struct _TwcTsMuxEss TwcTsMuxEss;  /* ../I2jGstLib/TwcTsMuxEss.h:23 */
#endif /* TWCTYPE_TwcTsMuxEss_DEFINED */

#ifndef TWCTYPE_TwcTsMuxEssClass_DEFINED
#define TWCTYPE_TwcTsMuxEssClass_DEFINED
typedef struct _TwcTsMuxEssClass TwcTsMuxEssClass;  /* ../I2jGstLib/TwcTsMuxEss.h:24 */
#endif /* TWCTYPE_TwcTsMuxEssClass_DEFINED */

#ifndef TWCTYPE_TwcTsMuxEssDest_DEFINED
#define TWCTYPE_TwcTsMuxEssDest_DEFINED
typedef enum _twcanon_12a846 TwcTsMuxEssDest;  /* ../I2jGstLib/TwcTsMuxEss.h:39 */
#endif /* TWCTYPE_TwcTsMuxEssDest_DEFINED */

#ifndef TWCTYPE_TwcTsPgmMgr_DEFINED
#define TWCTYPE_TwcTsPgmMgr_DEFINED
typedef struct _TwcTsPgmMgr TwcTsPgmMgr;  /* ../I2jGstLib/TwcTsPgmMgr.h:26 */
#endif /* TWCTYPE_TwcTsPgmMgr_DEFINED */

#ifndef TWCTYPE_TwcTsPgmMgrClass_DEFINED
#define TWCTYPE_TwcTsPgmMgrClass_DEFINED
typedef struct _TwcTsPgmMgrClass TwcTsPgmMgrClass;  /* ../I2jGstLib/TwcTsPgmMgr.h:27 */
#endif /* TWCTYPE_TwcTsPgmMgrClass_DEFINED */

#ifndef TWCTYPE_TwcTsPgmMgrPgm_DEFINED
#define TWCTYPE_TwcTsPgmMgrPgm_DEFINED
typedef struct _twcanon_17a5d0 TwcTsPgmMgrPgm;  /* ../I2jGstLib/TwcTsPgmMgr.h:68 */
#endif /* TWCTYPE_TwcTsPgmMgrPgm_DEFINED */

#ifndef TWCTYPE_TwcTsPgmMgrPgmPrms_DEFINED
#define TWCTYPE_TwcTsPgmMgrPgmPrms_DEFINED
typedef struct _twcanon_17a55b TwcTsPgmMgrPgmPrms;  /* ../I2jGstLib/TwcTsPgmMgr.h:41 */
#endif /* TWCTYPE_TwcTsPgmMgrPgmPrms_DEFINED */

#ifndef TWCTYPE_TwcTsPgmMgrRc_DEFINED
#define TWCTYPE_TwcTsPgmMgrRc_DEFINED
typedef enum _twcanon_17a804 TwcTsPgmMgrRc;  /* ../I2jGstLib/TwcTsPgmMgr.h:172 */
#endif /* TWCTYPE_TwcTsPgmMgrRc_DEFINED */

#ifndef TWCTYPE_TwcTsPgmMgrSs_DEFINED
#define TWCTYPE_TwcTsPgmMgrSs_DEFINED
typedef enum _twcanon_17a773 TwcTsPgmMgrSs;  /* ../I2jGstLib/TwcTsPgmMgr.h:100 */
#endif /* TWCTYPE_TwcTsPgmMgrSs_DEFINED */

#ifndef TWCTYPE_TwcTsPgmMgrStatsIx_DEFINED
#define TWCTYPE_TwcTsPgmMgrStatsIx_DEFINED
typedef enum _twcanon_17a860 TwcTsPgmMgrStatsIx;  /* ../I2jGstLib/TwcTsPgmMgr.h:185 */
#endif /* TWCTYPE_TwcTsPgmMgrStatsIx_DEFINED */

#ifndef TWCTYPE_TwcTsPgmMgrTs_DEFINED
#define TWCTYPE_TwcTsPgmMgrTs_DEFINED
typedef struct TwcTsPgmMgrTs_s TwcTsPgmMgrTs;  /* ../I2jGstLib/TwcTsPgmMgr.h:29 */
#endif /* TWCTYPE_TwcTsPgmMgrTs_DEFINED */

#ifndef TWCTYPE_TwcTsPgmMgrTsPrms_DEFINED
#define TWCTYPE_TwcTsPgmMgrTsPrms_DEFINED
typedef struct _twcanon_17a739 TwcTsPgmMgrTsPrms;  /* ../I2jGstLib/TwcTsPgmMgr.h:76 */
#endif /* TWCTYPE_TwcTsPgmMgrTsPrms_DEFINED */

#ifndef TWCTYPE_TwcTsPhDemux_DEFINED
#define TWCTYPE_TwcTsPhDemux_DEFINED
typedef struct _twcanon_dae88 TwcTsPhDemux;  /* ../I2jGstLib/TwcTsSrc.h:56 */
#endif /* TWCTYPE_TwcTsPhDemux_DEFINED */

#ifndef TWCTYPE_TwcTsPhMpeUdp_DEFINED
#define TWCTYPE_TwcTsPhMpeUdp_DEFINED
typedef struct TwcTsPhMpeUdp_s TwcTsPhMpeUdp;  /* ../I2jGstLib/TwcTsSrc.h:59 */
#endif /* TWCTYPE_TwcTsPhMpeUdp_DEFINED */

#ifndef TWCTYPE_TwcTsSrc_DEFINED
#define TWCTYPE_TwcTsSrc_DEFINED
typedef struct _TwcTsSrc TwcTsSrc;  /* ../I2jGstLib/TwcTsSrc.h:25 */
#endif /* TWCTYPE_TwcTsSrc_DEFINED */

#ifndef TWCTYPE_TwcTsSrcClass_DEFINED
#define TWCTYPE_TwcTsSrcClass_DEFINED
typedef struct _TwcTsSrcClass TwcTsSrcClass;  /* ../I2jGstLib/TwcTsSrc.h:26 */
#endif /* TWCTYPE_TwcTsSrcClass_DEFINED */

#ifndef TWCTYPE_TwcTsSrcStatsIx_DEFINED
#define TWCTYPE_TwcTsSrcStatsIx_DEFINED
typedef enum _twcanon_dafe7 TwcTsSrcStatsIx;  /* ../I2jGstLib/TwcTsSrc.h:166 */
#endif /* TWCTYPE_TwcTsSrcStatsIx_DEFINED */

#ifndef TWCTYPE_TwcTsToUdp_DEFINED
#define TWCTYPE_TwcTsToUdp_DEFINED
typedef struct _twcanon_6ea6 TwcTsToUdp;  /* ../I2jGstLib/TwcTsToUdp.h:45 */
#endif /* TWCTYPE_TwcTsToUdp_DEFINED */

#ifndef TWCTYPE_TwcTsToUdp_Hdrs_DEFINED
#define TWCTYPE_TwcTsToUdp_Hdrs_DEFINED
typedef struct _twcanon_71fa TwcTsToUdp_Hdrs;  /* ../I2jGstLib/TwcTsToUdp.c:108 */
#endif /* TWCTYPE_TwcTsToUdp_Hdrs_DEFINED */

#ifndef TWCTYPE_TwcTsToUdp_IpHdr_DEFINED
#define TWCTYPE_TwcTsToUdp_IpHdr_DEFINED
typedef struct _twcanon_70b2 TwcTsToUdp_IpHdr;  /* ../I2jGstLib/TwcTsToUdp.c:84 */
#endif /* TWCTYPE_TwcTsToUdp_IpHdr_DEFINED */

#ifndef TWCTYPE_TwcTsToUdp_UdpHdr_DEFINED
#define TWCTYPE_TwcTsToUdp_UdpHdr_DEFINED
typedef struct _twcanon_7193 TwcTsToUdp_UdpHdr;  /* ../I2jGstLib/TwcTsToUdp.c:95 */
#endif /* TWCTYPE_TwcTsToUdp_UdpHdr_DEFINED */

#ifndef TWCTYPE_TwcUDPSink_DEFINED
#define TWCTYPE_TwcUDPSink_DEFINED
typedef struct _TwcUDPSink TwcUDPSink;  /* ../I2jGstLib/TwcUDPSink.h:25 */
#endif /* TWCTYPE_TwcUDPSink_DEFINED */

#ifndef TWCTYPE_TwcUDPSinkClass_DEFINED
#define TWCTYPE_TwcUDPSinkClass_DEFINED
typedef struct _TwcUDPSinkClass TwcUDPSinkClass;  /* ../I2jGstLib/TwcUDPSink.h:26 */
#endif /* TWCTYPE_TwcUDPSinkClass_DEFINED */

#ifndef TWCTYPE_TwcVideoAyuvToNv12_DEFINED
#define TWCTYPE_TwcVideoAyuvToNv12_DEFINED
typedef struct _TwcVideoAyuvToNv12 TwcVideoAyuvToNv12;  /* ../I2jGstLib/TwcVideoAyuvToNv12.h:18 */
#endif /* TWCTYPE_TwcVideoAyuvToNv12_DEFINED */

#ifndef TWCTYPE_TwcVideoAyuvToNv12Class_DEFINED
#define TWCTYPE_TwcVideoAyuvToNv12Class_DEFINED
typedef struct _TwcVideoAyuvToNv12Class TwcVideoAyuvToNv12Class;  /* ../I2jGstLib/TwcVideoAyuvToNv12.h:19 */
#endif /* TWCTYPE_TwcVideoAyuvToNv12Class_DEFINED */

#ifndef TWCTYPE_TwcVideoConvert_DEFINED
#define TWCTYPE_TwcVideoConvert_DEFINED
typedef struct _TwcVideoConvert TwcVideoConvert;  /* ../I2jGstLib/TwcVideoConvert.h:18 */
#endif /* TWCTYPE_TwcVideoConvert_DEFINED */

#ifndef TWCTYPE_TwcVideoConvertClass_DEFINED
#define TWCTYPE_TwcVideoConvertClass_DEFINED
typedef struct _TwcVideoConvertClass TwcVideoConvertClass;  /* ../I2jGstLib/TwcVideoConvert.h:19 */
#endif /* TWCTYPE_TwcVideoConvertClass_DEFINED */

#ifndef TWCTYPE_TwcVideoMixer_DEFINED
#define TWCTYPE_TwcVideoMixer_DEFINED
typedef struct _GstVideoMixer2 TwcVideoMixer;  /* ../I2jGstLib/TwcVideoMixer.h:48 */
#endif /* TWCTYPE_TwcVideoMixer_DEFINED */

#ifndef TWCTYPE_TwcVideoMixerClass_DEFINED
#define TWCTYPE_TwcVideoMixerClass_DEFINED
typedef struct _GstVideoMixer2Class TwcVideoMixerClass;  /* ../I2jGstLib/TwcVideoMixer.h:49 */
#endif /* TWCTYPE_TwcVideoMixerClass_DEFINED */

#ifndef TWCTYPE_TwcVideoMixerPad_DEFINED
#define TWCTYPE_TwcVideoMixerPad_DEFINED
typedef struct _GstVideoMixer2Pad TwcVideoMixerPad;  /* ../I2jGstLib/TwcVideoMixerPad.h:46 */
#endif /* TWCTYPE_TwcVideoMixerPad_DEFINED */

#ifndef TWCTYPE_TwcVideoMixerPadClass_DEFINED
#define TWCTYPE_TwcVideoMixerPadClass_DEFINED
typedef struct _GstVideoMixer2PadClass TwcVideoMixerPadClass;  /* ../I2jGstLib/TwcVideoMixerPad.h:47 */
#endif /* TWCTYPE_TwcVideoMixerPadClass_DEFINED */

#ifndef TWCTYPE_TwcVizGstAudFmt_DEFINED
#define TWCTYPE_TwcVizGstAudFmt_DEFINED
typedef enum _twcanon_5730f TwcVizGstAudFmt;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:32 */
#endif /* TWCTYPE_TwcVizGstAudFmt_DEFINED */

#ifndef TWCTYPE_TwcVizGstClient_DEFINED
#define TWCTYPE_TwcVizGstClient_DEFINED
typedef struct _TwcVizGstClient TwcVizGstClient;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:125 */
#endif /* TWCTYPE_TwcVizGstClient_DEFINED */

#ifndef TWCTYPE_TwcVizGstClientRole_DEFINED
#define TWCTYPE_TwcVizGstClientRole_DEFINED
typedef enum _twcanon_82c8 TwcVizGstClientRole;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:110 */
#endif /* TWCTYPE_TwcVizGstClientRole_DEFINED */

#ifndef TWCTYPE_TwcVizGstFrameHeader_DEFINED
#define TWCTYPE_TwcVizGstFrameHeader_DEFINED
typedef struct _twcanon_573b2 TwcVizGstFrameHeader;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:50 */
#endif /* TWCTYPE_TwcVizGstFrameHeader_DEFINED */

#ifndef TWCTYPE_TwcVizGstShm_DEFINED
#define TWCTYPE_TwcVizGstShm_DEFINED
typedef struct _twcanon_819a TwcVizGstShm;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:99 */
#endif /* TWCTYPE_TwcVizGstShm_DEFINED */

#ifndef TWCTYPE_TwcVizGstTimestamp_DEFINED
#define TWCTYPE_TwcVizGstTimestamp_DEFINED
typedef struct _twcanon_8149 TwcVizGstTimestamp;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:18 */
#endif /* TWCTYPE_TwcVizGstTimestamp_DEFINED */

#ifndef TWCTYPE_UpdatePcrParams_DEFINED
#define TWCTYPE_UpdatePcrParams_DEFINED
typedef struct UpdatePcrParamsStruct UpdatePcrParams;  /* ../../../../../../pc/src/common/tsii_ioctl.h:287 */
#endif /* TWCTYPE_UpdatePcrParams_DEFINED */

#ifndef TWCTYPE_VBIData_t_DEFINED
#define TWCTYPE_VBIData_t_DEFINED
typedef struct _twcanon_1233f VBIData_t;  /* ../I2jGstLib/TwcMpeg.h:33 */
#endif /* TWCTYPE_VBIData_t_DEFINED */

#ifndef TWCTYPE_VideoGetParams_DEFINED
#define TWCTYPE_VideoGetParams_DEFINED
typedef struct VideoGetParamsStruct VideoGetParams;  /* ../../../../../../pc/src/common/tsii_ioctl.h:113 */
#endif /* TWCTYPE_VideoGetParams_DEFINED */

#ifndef TWCTYPE__bitstate_t_DEFINED
#define TWCTYPE__bitstate_t_DEFINED
typedef struct _bitstate_s _bitstate_t;  /* ../I2jGstLib/TwcA52b.c:61 */
#endif /* TWCTYPE__bitstate_t_DEFINED */

#ifndef TWCTYPE_a53_TWCVITC_t_DEFINED
#define TWCTYPE_a53_TWCVITC_t_DEFINED
typedef struct a53_TWCVITC_s a53_TWCVITC_t;  /* ../I2jGstLib/TwcMpeg.c:152 */
#endif /* TWCTYPE_a53_TWCVITC_t_DEFINED */

#ifndef TWCTYPE_gst_h264_parse_hook_prms_DEFINED
#define TWCTYPE_gst_h264_parse_hook_prms_DEFINED
typedef struct _twcanon_a272e gst_h264_parse_hook_prms;  /* ../I2jGstLib/TwcH264Sei.c:34 */
#endif /* TWCTYPE_gst_h264_parse_hook_prms_DEFINED */

#ifndef TWCTYPE_pcap_hdr_t_DEFINED
#define TWCTYPE_pcap_hdr_t_DEFINED
typedef struct pcap_hdr_s pcap_hdr_t;  /* ../I2jGstLib/TwcTsMpe.c:627 */
#endif /* TWCTYPE_pcap_hdr_t_DEFINED */

#ifndef TWCTYPE_pcaprec_hdr_t_DEFINED
#define TWCTYPE_pcaprec_hdr_t_DEFINED
typedef struct pcaprec_hdr_s pcaprec_hdr_t;  /* ../I2jGstLib/TwcTsMpe.c:635 */
#endif /* TWCTYPE_pcaprec_hdr_t_DEFINED */

#ifndef TWCTYPE_scte35_break_duration_DEFINED
#define TWCTYPE_scte35_break_duration_DEFINED
typedef struct _twcanon_6a904 scte35_break_duration;  /* ../I2jGstLib/TwcDpiScte35.c:211 */
#endif /* TWCTYPE_scte35_break_duration_DEFINED */

#ifndef TWCTYPE_scte35_splice_info_section_hdr_DEFINED
#define TWCTYPE_scte35_splice_info_section_hdr_DEFINED
typedef struct _twcanon_6a4b7 scte35_splice_info_section_hdr;  /* ../I2jGstLib/TwcDpiScte35.c:74 */
#endif /* TWCTYPE_scte35_splice_info_section_hdr_DEFINED */

#ifndef TWCTYPE_scte35_splice_info_section_trailer_DEFINED
#define TWCTYPE_scte35_splice_info_section_trailer_DEFINED
typedef struct _twcanon_6a6f8 scte35_splice_info_section_trailer;  /* ../I2jGstLib/TwcDpiScte35.c:81 */
#endif /* TWCTYPE_scte35_splice_info_section_trailer_DEFINED */

#ifndef TWCTYPE_scte35_splice_insert_hdr_DEFINED
#define TWCTYPE_scte35_splice_insert_hdr_DEFINED
typedef struct _twcanon_6a77d scte35_splice_insert_hdr;  /* ../I2jGstLib/TwcDpiScte35.c:164 */
#endif /* TWCTYPE_scte35_splice_insert_hdr_DEFINED */

#ifndef TWCTYPE_scte35_splice_insert_trailer_DEFINED
#define TWCTYPE_scte35_splice_insert_trailer_DEFINED
typedef struct _twcanon_6a837 scte35_splice_insert_trailer;  /* ../I2jGstLib/TwcDpiScte35.c:171 */
#endif /* TWCTYPE_scte35_splice_insert_trailer_DEFINED */

#ifndef TWCTYPE_scte35_splice_time_DEFINED
#define TWCTYPE_scte35_splice_time_DEFINED
typedef struct _twcanon_6a88e scte35_splice_time;  /* ../I2jGstLib/TwcDpiScte35.c:193 */
#endif /* TWCTYPE_scte35_splice_time_DEFINED */

#ifndef TWCTYPE_DDPI_UDC_CNV_STATUS_DEFINED
#define TWCTYPE_DDPI_UDC_CNV_STATUS_DEFINED
typedef enum _twcanon_f8af7 DDPI_UDC_CNV_STATUS;  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:241 */
#endif /* TWCTYPE_DDPI_UDC_CNV_STATUS_DEFINED */

#ifndef TWCTYPE_DDPI_UDC_CNV_SYNC_STATUS_DEFINED
#define TWCTYPE_DDPI_UDC_CNV_SYNC_STATUS_DEFINED
typedef enum _twcanon_f8b7a DDPI_UDC_CNV_SYNC_STATUS;  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:251 */
#endif /* TWCTYPE_DDPI_UDC_CNV_SYNC_STATUS_DEFINED */

#ifndef TWCTYPE_DDPI_UDC_DEC_STATUS_DEFINED
#define TWCTYPE_DDPI_UDC_DEC_STATUS_DEFINED
typedef enum _twcanon_f89c7 DDPI_UDC_DEC_STATUS;  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:232 */
#endif /* TWCTYPE_DDPI_UDC_DEC_STATUS_DEFINED */

#ifndef TWCTYPE_ddpi_enc_delay_DEFINED
#define TWCTYPE_ddpi_enc_delay_DEFINED
typedef struct ddpi_enc_delay_s ddpi_enc_delay;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:268 */
#endif /* TWCTYPE_ddpi_enc_delay_DEFINED */

#ifndef TWCTYPE_ddpi_enc_memory_pool_DEFINED
#define TWCTYPE_ddpi_enc_memory_pool_DEFINED
typedef struct ddpi_enc_memory_pool_s ddpi_enc_memory_pool;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:275 */
#endif /* TWCTYPE_ddpi_enc_memory_pool_DEFINED */

#ifndef TWCTYPE_ddpi_enc_param_DEFINED
#define TWCTYPE_ddpi_enc_param_DEFINED
typedef struct ddpi_enc_param_s ddpi_enc_param;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:223 */
#endif /* TWCTYPE_ddpi_enc_param_DEFINED */

#ifndef TWCTYPE_ddpi_enc_param_desc_DEFINED
#define TWCTYPE_ddpi_enc_param_desc_DEFINED
typedef struct ddpi_enc_param_desc_s ddpi_enc_param_desc;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:236 */
#endif /* TWCTYPE_ddpi_enc_param_desc_DEFINED */

#ifndef TWCTYPE_ddpi_enc_param_desc_tab_entry_DEFINED
#define TWCTYPE_ddpi_enc_param_desc_tab_entry_DEFINED
typedef struct ddpi_enc_param_desc_tab_entry_s ddpi_enc_param_desc_tab_entry;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:243 */
#endif /* TWCTYPE_ddpi_enc_param_desc_tab_entry_DEFINED */

#ifndef TWCTYPE_ddpi_enc_pgm_cfg_DEFINED
#define TWCTYPE_ddpi_enc_pgm_cfg_DEFINED
typedef struct ddpi_enc_pgm_cfg_s ddpi_enc_pgm_cfg;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:291 */
#endif /* TWCTYPE_ddpi_enc_pgm_cfg_DEFINED */

#ifndef TWCTYPE_ddpi_enc_pgm_status_DEFINED
#define TWCTYPE_ddpi_enc_pgm_status_DEFINED
typedef struct ddpi_enc_pgm_status_s ddpi_enc_pgm_status;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:324 */
#endif /* TWCTYPE_ddpi_enc_pgm_status_DEFINED */

#ifndef TWCTYPE_ddpi_enc_process_ip_DEFINED
#define TWCTYPE_ddpi_enc_process_ip_DEFINED
typedef struct ddpi_enc_process_ip_s ddpi_enc_process_ip;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:307 */
#endif /* TWCTYPE_ddpi_enc_process_ip_DEFINED */

#ifndef TWCTYPE_ddpi_enc_process_op_DEFINED
#define TWCTYPE_ddpi_enc_process_op_DEFINED
typedef struct ddpi_enc_process_op_s ddpi_enc_process_op;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:332 */
#endif /* TWCTYPE_ddpi_enc_process_op_DEFINED */

#ifndef TWCTYPE_ddpi_enc_query_op_DEFINED
#define TWCTYPE_ddpi_enc_query_op_DEFINED
typedef struct ddpi_enc_query_op_s ddpi_enc_query_op;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:261 */
#endif /* TWCTYPE_ddpi_enc_query_op_DEFINED */

#ifndef TWCTYPE_ddpi_enc_querymem_op_DEFINED
#define TWCTYPE_ddpi_enc_querymem_op_DEFINED
typedef struct ddpi_enc_querymem_op_s ddpi_enc_querymem_op;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:283 */
#endif /* TWCTYPE_ddpi_enc_querymem_op_DEFINED */

#ifndef TWCTYPE_ddpi_enc_static_params_DEFINED
#define TWCTYPE_ddpi_enc_static_params_DEFINED
typedef struct ddpi_enc_static_params_s ddpi_enc_static_params;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:299 */
#endif /* TWCTYPE_ddpi_enc_static_params_DEFINED */

#ifndef TWCTYPE_ddpi_udc_mix_mdat_DEFINED
#define TWCTYPE_ddpi_udc_mix_mdat_DEFINED
typedef struct _twcanon_f8d71 ddpi_udc_mix_mdat;  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:549 */
#endif /* TWCTYPE_ddpi_udc_mix_mdat_DEFINED */

#ifndef TWCTYPE_ddpi_udc_output_DEFINED
#define TWCTYPE_ddpi_udc_output_DEFINED
typedef struct _twcanon_f926d ddpi_udc_output;  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:600 */
#endif /* TWCTYPE_ddpi_udc_output_DEFINED */

#ifndef TWCTYPE_ddpi_udc_pt_op_DEFINED
#define TWCTYPE_ddpi_udc_pt_op_DEFINED
typedef struct _twcanon_f9011 ddpi_udc_pt_op;  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:595 */
#endif /* TWCTYPE_ddpi_udc_pt_op_DEFINED */

#ifndef TWCTYPE_ddpi_udc_query_ip_DEFINED
#define TWCTYPE_ddpi_udc_query_ip_DEFINED
typedef struct _twcanon_f92a9 ddpi_udc_query_ip;  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:612 */
#endif /* TWCTYPE_ddpi_udc_query_ip_DEFINED */

#ifndef TWCTYPE_ddpi_udc_query_mem_op_DEFINED
#define TWCTYPE_ddpi_udc_query_mem_op_DEFINED
typedef struct _twcanon_f94de ddpi_udc_query_mem_op;  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:636 */
#endif /* TWCTYPE_ddpi_udc_query_mem_op_DEFINED */

#ifndef TWCTYPE_ddpi_udc_query_op_DEFINED
#define TWCTYPE_ddpi_udc_query_op_DEFINED
typedef struct _twcanon_f9371 ddpi_udc_query_op;  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:629 */
#endif /* TWCTYPE_ddpi_udc_query_op_DEFINED */

#ifndef TWCTYPE_ddpi_udc_reenc_mdat_DEFINED
#define TWCTYPE_ddpi_udc_reenc_mdat_DEFINED
typedef struct _twcanon_f8f80 ddpi_udc_reenc_mdat;  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:560 */
#endif /* TWCTYPE_ddpi_udc_reenc_mdat_DEFINED */

#ifndef TWCTYPE_dlb_buffer_DEFINED
#define TWCTYPE_dlb_buffer_DEFINED
typedef struct dlb_buffer_s dlb_buffer;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/dlb_buffer.h:34 */
#endif /* TWCTYPE_dlb_buffer_DEFINED */

#ifndef TWCTYPE_enc_instance_DEFINED
#define TWCTYPE_enc_instance_DEFINED
typedef struct enc_instance_s enc_instance;  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:216 */
#endif /* TWCTYPE_enc_instance_DEFINED */

#ifndef TWCTYPE_BlendFunction_DEFINED
#define TWCTYPE_BlendFunction_DEFINED
typedef void (*BlendFunction)(GstVideoFrame * , gint , gint , gdouble , GstVideoFrame * );  /* ../I2jGstLib/TwcVideoMixerBlend.h:26 */
#endif /* TWCTYPE_BlendFunction_DEFINED */

#ifndef TWCTYPE_FillCheckerFunction_DEFINED
#define TWCTYPE_FillCheckerFunction_DEFINED
typedef void (*FillCheckerFunction)(GstVideoFrame * );  /* ../I2jGstLib/TwcVideoMixerBlend.h:27 */
#endif /* TWCTYPE_FillCheckerFunction_DEFINED */

#ifndef TWCTYPE_FillColorFunction_DEFINED
#define TWCTYPE_FillColorFunction_DEFINED
typedef void (*FillColorFunction)(GstVideoFrame * , gint , gint , gint );  /* ../I2jGstLib/TwcVideoMixerBlend.h:28 */
#endif /* TWCTYPE_FillColorFunction_DEFINED */

#ifndef TWCTYPE_GstLiveAdderFunction_DEFINED
#define TWCTYPE_GstLiveAdderFunction_DEFINED
typedef void (*GstLiveAdderFunction)(gpointer , gpointer , gint , gint , guint8 * , guint8 * );  /* ../I2jGstLib/TwcAudioMixer.h:51 */
#endif /* TWCTYPE_GstLiveAdderFunction_DEFINED */

#ifndef TWCTYPE_MpegTsPadDataFreePrepareDataFunction_DEFINED
#define TWCTYPE_MpegTsPadDataFreePrepareDataFunction_DEFINED
typedef void (*MpegTsPadDataFreePrepareDataFunction)(gpointer );  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:135 */
#endif /* TWCTYPE_MpegTsPadDataFreePrepareDataFunction_DEFINED */

#ifndef TWCTYPE_MpegTsPadDataPrepareFunction_DEFINED
#define TWCTYPE_MpegTsPadDataPrepareFunction_DEFINED
typedef GstBuffer * (*MpegTsPadDataPrepareFunction)(GstBuffer * , MpegTsPadData * , TwcMpegTsMux * );  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:132 */
#endif /* TWCTYPE_MpegTsPadDataPrepareFunction_DEFINED */

#ifndef TWCTYPE_PTsiiUserFrame_DEFINED
#define TWCTYPE_PTsiiUserFrame_DEFINED
typedef struct TsiiUserFrameStruct * PTsiiUserFrame;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:86 */
#endif /* TWCTYPE_PTsiiUserFrame_DEFINED */

#ifndef TWCTYPE_TsMuxAllocFunc_DEFINED
#define TWCTYPE_TsMuxAllocFunc_DEFINED
typedef void (*TsMuxAllocFunc)(TsMuxOutBuf * * , void * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:119 */
#endif /* TWCTYPE_TsMuxAllocFunc_DEFINED */

#ifndef TWCTYPE_TsMuxStreamBufferReleaseFunc_DEFINED
#define TWCTYPE_TsMuxStreamBufferReleaseFunc_DEFINED
typedef void (*TsMuxStreamBufferReleaseFunc)(guint8 * , void * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:93 */
#endif /* TWCTYPE_TsMuxStreamBufferReleaseFunc_DEFINED */

#ifndef TWCTYPE_TsMuxWriteFunc_DEFINED
#define TWCTYPE_TsMuxWriteFunc_DEFINED
typedef gboolean (*TsMuxWriteFunc)(TsMuxOutBuf * , void * , gint64 );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:118 */
#endif /* TWCTYPE_TsMuxWriteFunc_DEFINED */

#ifndef TWCTYPE_TwcDecodeBinCb_DEFINED
#define TWCTYPE_TwcDecodeBinCb_DEFINED
typedef void (*TwcDecodeBinCb)(unsigned char * , int , int );  /* ../I2jGstLib/TwcDecodeBin.h:80 */
#endif /* TWCTYPE_TwcDecodeBinCb_DEFINED */

#ifndef TWCTYPE_VITCData_t_DEFINED
#define TWCTYPE_VITCData_t_DEFINED
typedef unsigned int VITCData_t;  /* ../I2jGstLib/TwcMpeg.h:9 */
#endif /* TWCTYPE_VITCData_t_DEFINED */

#ifndef TWCTYPE_gst_h264_parse_hook_func_DEFINED
#define TWCTYPE_gst_h264_parse_hook_func_DEFINED
typedef void (*gst_h264_parse_hook_func)(guint8 * , gint64 , gint32 , guint8 * , int );  /* ../I2jGstLib/TwcH264Sei.c:26 */
#endif /* TWCTYPE_gst_h264_parse_hook_func_DEFINED */

#ifndef TWCTYPE_int64_t_DEFINED
#define TWCTYPE_int64_t_DEFINED
typedef long long int int64_t;  /* ../../../../I2JR_libtsii/TwcShm/inttypes.h:12 */
#endif /* TWCTYPE_int64_t_DEFINED */

#ifndef TWCTYPE_uint32_t_DEFINED
#define TWCTYPE_uint32_t_DEFINED
typedef unsigned int uint32_t;  /* ../../../../I2JR_libtsii/TwcShm/inttypes.h:6 */
#endif /* TWCTYPE_uint32_t_DEFINED */

#ifndef TWCTYPE_uint8_t_DEFINED
#define TWCTYPE_uint8_t_DEFINED
typedef unsigned char uint8_t;  /* ../../../../I2JR_libtsii/TwcShm/inttypes.h:4 */
#endif /* TWCTYPE_uint8_t_DEFINED */

/* ---- struct/union bodies (DW_TAG_structure_type / union_type),
 *      topologically ordered on by-value member dependencies ---- */

#ifndef TWCTAG_CCData_s_DEFINED
#define TWCTAG_CCData_s_DEFINED
struct CCData_s {  /* ../I2jGstLib/TwcMpeg.h:14 */  /* size 3 */
    unsigned char type : 2;  /* +0, bitfield */
    unsigned char valid : 1;  /* +0, bitfield */
    unsigned char rsvd : 5;  /* +0, bitfield */
    unsigned char payload[2];  /* +1 */
};  /* ../I2jGstLib/TwcMpeg.h:14 */
#endif /* TWCTAG_CCData_s_DEFINED */

#ifndef TWCTAG_I2JPipelineDataPid_s_DEFINED
#define TWCTAG_I2JPipelineDataPid_s_DEFINED
struct I2JPipelineDataPid_s {  /* ../I2jPipeline/I2JPipeline.h:57 */  /* size 16 */
    I2JPipelineDataPid * next;  /* +0 */
    short unsigned int pid;  /* +4 */
    int numFilters;  /* +8 */
    TwcTsMpeFilter * filters;  /* +12 */
};  /* ../I2jPipeline/I2JPipeline.h:57 */
#endif /* TWCTAG_I2JPipelineDataPid_s_DEFINED */

#ifndef TWCTAG_SetCapsIterCtx_DEFINED
#define TWCTAG_SetCapsIterCtx_DEFINED
struct SetCapsIterCtx {  /* ../I2jGstLib/TwcAudioMixer.c:435 */  /* size 12 */
    GstPad * pad;  /* +0 */
    GstCaps * caps;  /* +4 */
    gboolean all_valid;  /* +8 */
};  /* ../I2jGstLib/TwcAudioMixer.c:435 */
#endif /* TWCTAG_SetCapsIterCtx_DEFINED */

#ifndef TWCTAG_TSII_VITC_STRUCT_DEFINED
#define TWCTAG_TSII_VITC_STRUCT_DEFINED
struct TSII_VITC_STRUCT {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:32 */  /* size 4 */
    uint8_t hour;  /* +0 */
    uint8_t minute;  /* +1 */
    uint8_t second;  /* +2 */
    uint8_t frame;  /* +3 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:32 */
#endif /* TWCTAG_TSII_VITC_STRUCT_DEFINED */

#ifndef TWCTAG_TsMuxPacketInfo_DEFINED
#define TWCTAG_TsMuxPacketInfo_DEFINED
struct TsMuxPacketInfo {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:127 */  /* size 304 */
    guint16 pid;  /* +0 */
    guint32 flags;  /* +4 */
    guint32 pes_header_length;  /* +8 */
    gboolean packet_start_unit_indicator;  /* +12 */
    guint8 packet_count;  /* +16 */
    guint stream_avail;  /* +20 */
    guint64 pcr;  /* +24 */
    guint64 opcr;  /* +32 */
    guint8 splice_countdown;  /* +40 */
    guint8 private_data_len;  /* +41 */
    guint8 private_data[256];  /* +42 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:127 */
#endif /* TWCTAG_TsMuxPacketInfo_DEFINED */

#ifndef TWCTAG_TsMuxSection_DEFINED
#define TWCTAG_TsMuxSection_DEFINED
struct TsMuxSection {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:121 */  /* size 4400 */
    TsMuxPacketInfo pi;  /* +0 */
    guint8 data[4096];  /* +304 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:121 */
#endif /* TWCTAG_TsMuxSection_DEFINED */

#ifndef TWCTAG_TwcA52MetaQueueSrc_s_DEFINED
#define TWCTAG_TwcA52MetaQueueSrc_s_DEFINED
struct TwcA52MetaQueueSrc_s {  /* ../I2jGstLib/TwcA52MetaQueue.h:26 */  /* size 40 */
    TwcA52MetaQueueSrc * next;  /* +0 */
    TwcA52MetaQueue * mdq;  /* +4 */
    gboolean is_master;  /* +8 */
    gboolean base_set;  /* +12 */
    gint64 start_ts;  /* +16 */
    gint64 stop_ts;  /* +24 */
    gint64 base_ts;  /* +32 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:26 */
#endif /* TWCTAG_TwcA52MetaQueueSrc_s_DEFINED */

#ifndef TWCTAG_TwcA52b_ebsi_s_DEFINED
#define TWCTAG_TwcA52b_ebsi_s_DEFINED
struct TwcA52b_ebsi_s {  /* ../I2jGstLib/TwcA52b.h:23 */  /* size 30 */
    short unsigned int syncword;  /* +0 */
    short unsigned int crc1;  /* +2 */
    unsigned char fscod : 2;  /* +4, bitfield */
    unsigned char frmsizecod : 6;  /* +4, bitfield */
    unsigned char bsid : 5;  /* +5, bitfield */
    unsigned char bsmod : 3;  /* +5, bitfield */
    unsigned char acmod : 3;  /* +6, bitfield */
    unsigned char cmixlev : 2;  /* +6, bitfield */
    unsigned char surmixlev : 2;  /* +6, bitfield */
    unsigned char dsurmod : 2;  /* +7, bitfield */
    unsigned char lfeon : 2;  /* +7, bitfield */
    unsigned char dialnorm : 5;  /* +8, bitfield */
    unsigned char compre : 1;  /* +8, bitfield */
    unsigned char compr;  /* +9 */
    unsigned char langcode : 1;  /* +10, bitfield */
    unsigned char langcod;  /* +11 */
    unsigned char audprodie : 1;  /* +12, bitfield */
    unsigned char mixlevel : 5;  /* +12, bitfield */
    unsigned char roomtyp : 2;  /* +12, bitfield */
    unsigned char dialnorm2 : 5;  /* +13, bitfield */
    unsigned char compr2e : 1;  /* +13, bitfield */
    unsigned char compr2;  /* +14 */
    unsigned char langcod2e : 1;  /* +15, bitfield */
    unsigned char langcod2;  /* +16 */
    unsigned char audprodi2e : 1;  /* +17, bitfield */
    unsigned char mixlevel2 : 5;  /* +17, bitfield */
    unsigned char roomtyp2 : 2;  /* +17, bitfield */
    unsigned char copyrightb : 1;  /* +18, bitfield */
    unsigned char origbs : 1;  /* +18, bitfield */
    unsigned char xbsi1e : 1;  /* +18, bitfield */
    unsigned char dmixmod : 2;  /* +18, bitfield */
    unsigned char lrtcmixlev : 3;  /* +18, bitfield */
    unsigned char lrtsurmixlev : 3;  /* +19, bitfield */
    unsigned char lorocmixlev : 3;  /* +19, bitfield */
    unsigned char lorosurmixlev : 3;  /* +20, bitfield */
    unsigned char xbsi2e : 1;  /* +20, bitfield */
    unsigned char dsurexmod : 2;  /* +20, bitfield */
    unsigned char dheadphonmod : 2;  /* +20, bitfield */
    unsigned char adconvtyp : 1;  /* +21, bitfield */
    unsigned char xbsi2;  /* +22 */
    unsigned char encinfo : 1;  /* +23, bitfield */
    unsigned char timecod1e : 1;  /* +23, bitfield */
    short unsigned int timecod1 : 14;  /* +24, bitfield */
    short unsigned int timecod2e : 1;  /* +24, bitfield */
    short unsigned int timecod2 : 14;  /* +26, bitfield */
    unsigned char addbsie : 1;  /* +28, bitfield */
    unsigned char addbsil : 6;  /* +28, bitfield */
};  /* ../I2jGstLib/TwcA52b.h:23 */
#endif /* TWCTAG_TwcA52b_ebsi_s_DEFINED */

#ifndef TWCTAG_TwcCcQueueSrc_s_DEFINED
#define TWCTAG_TwcCcQueueSrc_s_DEFINED
struct TwcCcQueueSrc_s {  /* ../I2jGstLib/TwcCcQueue.h:26 */  /* size 40 */
    TwcCcQueueSrc * next;  /* +0 */
    TwcCcQueue * ccq;  /* +4 */
    gboolean is_master;  /* +8 */
    gboolean base_set;  /* +12 */
    gint64 start_ts;  /* +16 */
    gint64 stop_ts;  /* +24 */
    gint64 base_ts;  /* +32 */
};  /* ../I2jGstLib/TwcCcQueue.h:26 */
#endif /* TWCTAG_TwcCcQueueSrc_s_DEFINED */

#ifndef TWCTAG_TwcCcQueue_s_DEFINED
#define TWCTAG_TwcCcQueue_s_DEFINED
struct TwcCcQueue_s {  /* ../I2jGstLib/TwcCcQueue.h:56 */  /* size 40 */
    int numEnts;  /* +0 */
    TwcCcQueueEntry * ents;  /* +4 */
    int nextAdd;  /* +8 */
    long long int nextPts;  /* +16 */
    GMutex * lock;  /* +24 */
    TwcCcQueueSrc * mainSrc;  /* +28 */
    TwcCcQueueSrc * winSrcs;  /* +32 */
};  /* ../I2jGstLib/TwcCcQueue.h:56 */
#endif /* TWCTAG_TwcCcQueue_s_DEFINED */

#ifndef TWCTAG_TwcMpegTsMuxClass_DEFINED
#define TWCTAG_TwcMpegTsMuxClass_DEFINED
struct TwcMpegTsMuxClass {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:262 */  /* size 248 */
    GstElementClass parent_class;  /* +0 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:262 */
#endif /* TWCTAG_TwcMpegTsMuxClass_DEFINED */

#ifndef TWCTAG_TwcNetIfs_s_DEFINED
#define TWCTAG_TwcNetIfs_s_DEFINED
struct TwcNetIfs_s {  /* ../I2jGstLib/TwcNetIf.c:24 */  /* size 4 */
    PIP_ADAPTER_ADDRESSES addresses;  /* +0 */
};  /* ../I2jGstLib/TwcNetIf.c:24 */
#endif /* TWCTAG_TwcNetIfs_s_DEFINED */

#ifndef TWCTAG_TwcShmPipeClient_s_DEFINED
#define TWCTAG_TwcShmPipeClient_s_DEFINED
struct TwcShmPipeClient_s {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:276 */  /* size 64 */
    char * name;  /* +0 */
    int rxMax;  /* +4 */
    int txMax;  /* +8 */
    unsigned char * client_data;  /* +12 */
    void (*Connect)(unsigned char * , TwcShmPipeClient * );  /* +16 */
    void (*Disconnect)(unsigned char * , TwcShmPipeClient * );  /* +20 */
    void (*Rx)(unsigned char * , TwcShmPipeClient * , unsigned char * , int );  /* +24 */
    HANDLE clientThreadHandle;  /* +28 */
    DWORD clientThreadID;  /* +32 */
    unsigned char * rxBuf;  /* +36 */
    HANDLE hPipe;  /* +40 */
    OVERLAPPED oRead;  /* +44 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:276 */
#endif /* TWCTAG_TwcShmPipeClient_s_DEFINED */

#ifndef TWCTAG_TwcShmPipeServerRemote_s_DEFINED
#define TWCTAG_TwcShmPipeServerRemote_s_DEFINED
struct TwcShmPipeServerRemote_s {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:246 */  /* size 44 */
    TwcShmPipeServerRemote * next;  /* +0 */
    TwcShmPipeServer * owner;  /* +4 */
    int refCount;  /* +8 */
    unsigned char * rxBuf;  /* +12 */
    HANDLE hPipe;  /* +16 */
    OVERLAPPED oRead;  /* +20 */
    long unsigned int processId;  /* +40 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:246 */
#endif /* TWCTAG_TwcShmPipeServerRemote_s_DEFINED */

#ifndef TWCTAG_TwcShmRpcLe_s_DEFINED
#define TWCTAG_TwcShmRpcLe_s_DEFINED
struct TwcShmRpcLe_s {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:176 */  /* size 8 */
    TwcShmRpcLe * next;  /* +0 */
    TwcShmRpcLe * prev;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:176 */
#endif /* TWCTAG_TwcShmRpcLe_s_DEFINED */

#ifndef TWCTAG_TwcTsPgmMgrTs_s_DEFINED
#define TWCTAG_TwcTsPgmMgrTs_s_DEFINED
struct TwcTsPgmMgrTs_s {  /* ../I2jGstLib/TwcTsPgmMgr.h:81 */  /* size 16 */
    TwcTsPgmMgr * pgmMgr;  /* +0 */
    TwcTsEsSrc * tsEsSrc;  /* +4 */
    TwcTsPgmMgrPgm * pgmsx;  /* +8 */
    int numPgms;  /* +12 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:81 */
#endif /* TWCTAG_TwcTsPgmMgrTs_s_DEFINED */

#ifndef TWCTAG_TwcTsPktHandler_s_DEFINED
#define TWCTAG_TwcTsPktHandler_s_DEFINED
struct TwcTsPktHandler_s {  /* ../I2jGstLib/TwcTsSrc.h:34 */  /* size 8 */
    int (*handle_pkt)(struct TwcTsPktHandler_s * , unsigned char * );  /* +0 */
    void (*destroy)(struct TwcTsPktHandler_s * );  /* +4 */
};  /* ../I2jGstLib/TwcTsSrc.h:34 */
#endif /* TWCTAG_TwcTsPktHandler_s_DEFINED */

#ifndef TWCTAG_UpdatePcrParamsStruct_DEFINED
#define TWCTAG_UpdatePcrParamsStruct_DEFINED
struct UpdatePcrParamsStruct {  /* ../../../../../../pc/src/common/tsii_ioctl.h:284 */  /* size 8 */
    UINT64 pcr;  /* +0 */
};  /* ../../../../../../pc/src/common/tsii_ioctl.h:284 */
#endif /* TWCTAG_UpdatePcrParamsStruct_DEFINED */

#ifndef TWCTAG_VideoGetParamsStruct_DEFINED
#define TWCTAG_VideoGetParamsStruct_DEFINED
struct VideoGetParamsStruct {  /* ../../../../../../pc/src/common/tsii_ioctl.h:109 */  /* size 8 */
    UCHAR handle;  /* +0 */
    PTsiiUserFrame uFrame;  /* +4 */
};  /* ../../../../../../pc/src/common/tsii_ioctl.h:109 */
#endif /* TWCTAG_VideoGetParamsStruct_DEFINED */

#ifndef TWCTAG__GstDbyEncClass_DEFINED
#define TWCTAG__GstDbyEncClass_DEFINED
struct _GstDbyEncClass {  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.h:54 */  /* size 384 */
    GstAudioEncoderClass parent_class;  /* +0 */
};  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.h:54 */
#endif /* TWCTAG__GstDbyEncClass_DEFINED */

#ifndef TWCTAG__GstInputSelectorClass_DEFINED
#define TWCTAG__GstInputSelectorClass_DEFINED
struct _GstInputSelectorClass {  /* ../I2jGstLib/TwcInputSelector.h:97 */  /* size 252 */
    GstElementClass parent_class;  /* +0 */
    gint64 (*block)(TwcInputSelector * );  /* +248 */
};  /* ../I2jGstLib/TwcInputSelector.h:97 */
#endif /* TWCTAG__GstInputSelectorClass_DEFINED */

#ifndef TWCTAG__GstLiveAdder_DEFINED
#define TWCTAG__GstLiveAdder_DEFINED
struct _GstLiveAdder {  /* ../I2jGstLib/TwcAudioMixer.h:58 */  /* size 576 */
    GstElement element;  /* +0 */
    GstPad * srcpad;  /* +184 */
    gint padcount;  /* +188 */
    GList * sinkpads;  /* +192 */
    GstFlowReturn srcresult;  /* +196 */
    GstClockID clock_id;  /* +200 */
    GQueue * buffers;  /* +204 */
    GCond * not_empty_cond;  /* +208 */
    GstClockTime next_timestamp;  /* +216 */
    GstAudioInfo info;  /* +224 */
    GstLiveAdderFunction func;  /* +520 */
    GstClockTime latency_ms;  /* +528 */
    GstClockTime peer_latency;  /* +536 */
    gboolean segment_pending;  /* +544 */
    gboolean playing;  /* +548 */
    GstClockTime tsOld;  /* +552 */
    GstClockTime tsNew;  /* +560 */
    FILE * audFile;  /* +568 */
    int trace_flags;  /* +572 */
};  /* ../I2jGstLib/TwcAudioMixer.h:58 */
#endif /* TWCTAG__GstLiveAdder_DEFINED */

#ifndef TWCTAG__GstLiveAdderClass_DEFINED
#define TWCTAG__GstLiveAdderClass_DEFINED
struct _GstLiveAdderClass {  /* ../I2jGstLib/TwcAudioMixer.h:100 */  /* size 248 */
    GstElementClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcAudioMixer.h:100 */
#endif /* TWCTAG__GstLiveAdderClass_DEFINED */

#ifndef TWCTAG__GstLiveAdderPadPrivate_DEFINED
#define TWCTAG__GstLiveAdderPadPrivate_DEFINED
struct _GstLiveAdderPadPrivate {  /* ../I2jGstLib/TwcAudioMixer.c:98 */  /* size 120 */
    GstSegment segment;  /* +0 */
    gboolean eos;  /* +104 */
    GstClockTime expected_timestamp;  /* +112 */
};  /* ../I2jGstLib/TwcAudioMixer.c:98 */
#endif /* TWCTAG__GstLiveAdderPadPrivate_DEFINED */

#ifndef TWCTAG__GstQueueArray_DEFINED
#define TWCTAG__GstQueueArray_DEFINED
struct _GstQueueArray {  /* ../I2jGstLib/TwcQueueArray.h:29 */  /* size 20 */
    gpointer * array;  /* +0 */
    guint size;  /* +4 */
    guint head;  /* +8 */
    guint tail;  /* +12 */
    guint length;  /* +16 */
};  /* ../I2jGstLib/TwcQueueArray.h:29 */
#endif /* TWCTAG__GstQueueArray_DEFINED */

#ifndef TWCTAG__GstQueueClass_DEFINED
#define TWCTAG__GstQueueClass_DEFINED
struct _GstQueueClass {  /* ../I2jGstLib/TwcQueue.h:158 */  /* size 264 */
    GstElementClass parent_class;  /* +0 */
    void (*underrun)(TwcQueue * );  /* +248 */
    void (*running)(TwcQueue * );  /* +252 */
    void (*overrun)(TwcQueue * );  /* +256 */
    void (*pushing)(TwcQueue * );  /* +260 */
};  /* ../I2jGstLib/TwcQueue.h:158 */
#endif /* TWCTAG__GstQueueClass_DEFINED */

#ifndef TWCTAG__GstQueueSize_DEFINED
#define TWCTAG__GstQueueSize_DEFINED
struct _GstQueueSize {  /* ../I2jGstLib/TwcQueue.h:78 */  /* size 16 */
    guint buffers;  /* +0 */
    guint bytes;  /* +4 */
    guint64 time;  /* +8 */
};  /* ../I2jGstLib/TwcQueue.h:78 */
#endif /* TWCTAG__GstQueueSize_DEFINED */

#ifndef TWCTAG__GstSelectorPad_DEFINED
#define TWCTAG__GstSelectorPad_DEFINED
struct _GstSelectorPad {  /* ../I2jGstLib/TwcInputSelector.c:170 */  /* size 464 */
    GstPad parent;  /* +0 */
    gboolean active;  /* +304 */
    gboolean pushed;  /* +308 */
    gboolean eos;  /* +312 */
    gboolean eos_sent;  /* +316 */
    gboolean discont;  /* +320 */
    gboolean flushing;  /* +324 */
    gboolean always_ok;  /* +328 */
    GstTagList * tags;  /* +332 */
    GstClockTime position;  /* +336 */
    GstSegment segment;  /* +344 */
    guint32 segment_seqnum;  /* +448 */
    gboolean events_pending;  /* +452 */
    gboolean sending_cached_buffers;  /* +456 */
    GQueue * cached_buffers;  /* +460 */
};  /* ../I2jGstLib/TwcInputSelector.c:170 */
#endif /* TWCTAG__GstSelectorPad_DEFINED */

#ifndef TWCTAG__GstSelectorPadCachedBuffer_DEFINED
#define TWCTAG__GstSelectorPadCachedBuffer_DEFINED
struct _GstSelectorPadCachedBuffer {  /* ../I2jGstLib/TwcInputSelector.c:193 */  /* size 112 */
    GstBuffer * buffer;  /* +0 */
    GstSegment segment;  /* +8 */
};  /* ../I2jGstLib/TwcInputSelector.c:193 */
#endif /* TWCTAG__GstSelectorPadCachedBuffer_DEFINED */

#ifndef TWCTAG__GstSelectorPadClass_DEFINED
#define TWCTAG__GstSelectorPadClass_DEFINED
struct _GstSelectorPadClass {  /* ../I2jGstLib/TwcInputSelector.c:199 */  /* size 116 */
    GstPadClass parent;  /* +0 */
};  /* ../I2jGstLib/TwcInputSelector.c:199 */
#endif /* TWCTAG__GstSelectorPadClass_DEFINED */

#ifndef TWCTAG__GstVideoMixer2Class_DEFINED
#define TWCTAG__GstVideoMixer2Class_DEFINED
struct _GstVideoMixer2Class {  /* ../I2jGstLib/TwcVideoMixer.h:137 */  /* size 248 */
    GstElementClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcVideoMixer.h:137 */
#endif /* TWCTAG__GstVideoMixer2Class_DEFINED */

#ifndef TWCTAG__GstVideoMixer2Collect_DEFINED
#define TWCTAG__GstVideoMixer2Collect_DEFINED
struct _GstVideoMixer2Collect {  /* ../I2jGstLib/TwcVideoMixer.c:144 */  /* size 176 */
    GstCollectData collect;  /* +0 */
    TwcVideoMixerPad * mixpad;  /* +144 */
    GstBuffer * queued;  /* +148 */
    GstBuffer * buffer;  /* +152 */
    GstClockTime start_time;  /* +160 */
    GstClockTime end_time;  /* +168 */
};  /* ../I2jGstLib/TwcVideoMixer.c:144 */
#endif /* TWCTAG__GstVideoMixer2Collect_DEFINED */

#ifndef TWCTAG__GstVideoMixer2Pad_DEFINED
#define TWCTAG__GstVideoMixer2Pad_DEFINED
struct _GstVideoMixer2Pad {  /* ../I2jGstLib/TwcVideoMixerPad.h:55 */  /* size 448 */
    GstPad parent;  /* +0 */
    GstVideoInfo info;  /* +304 */
    gint xpos;  /* +416 */
    gint ypos;  /* +420 */
    guint zorder;  /* +424 */
    gdouble alpha;  /* +432 */
    GstVideoMixer2Collect * mixcol;  /* +440 */
};  /* ../I2jGstLib/TwcVideoMixerPad.h:55 */
#endif /* TWCTAG__GstVideoMixer2Pad_DEFINED */

#ifndef TWCTAG__GstVideoMixer2PadClass_DEFINED
#define TWCTAG__GstVideoMixer2PadClass_DEFINED
struct _GstVideoMixer2PadClass {  /* ../I2jGstLib/TwcVideoMixerPad.h:72 */  /* size 116 */
    GstPadClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcVideoMixerPad.h:72 */
#endif /* TWCTAG__GstVideoMixer2PadClass_DEFINED */

#ifndef TWCTAG__MpegTSBaseClass_DEFINED
#define TWCTAG__MpegTSBaseClass_DEFINED
struct _MpegTSBaseClass {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:169 */  /* size 316 */
    GstElementClass parent_class;  /* +0 */
    void (*reset)(TwcMpegTSDemuxBase * );  /* +248 */
    GstFlowReturn (*push)(TwcMpegTSDemuxBase * , MpegTSPacketizerPacket * , MpegTSPacketizerSection * );  /* +252 */
    gboolean (*push_event)(TwcMpegTSDemuxBase * , GstEvent * );  /* +256 */
    void (*program_started)(TwcMpegTSDemuxBase * , TwcMpegTSDemuxBaseProgram * );  /* +260 */
    void (*program_stopped)(TwcMpegTSDemuxBase * , TwcMpegTSDemuxBaseProgram * );  /* +264 */
    void (*stream_added)(TwcMpegTSDemuxBase * , TwcMpegTSDemuxBaseStream * , TwcMpegTSDemuxBaseProgram * );  /* +268 */
    void (*stream_removed)(TwcMpegTSDemuxBase * , TwcMpegTSDemuxBaseStream * );  /* +272 */
    GstFlowReturn (*find_timestamps)(TwcMpegTSDemuxBase * , guint64 , guint64 * );  /* +276 */
    GstFlowReturn (*seek)(TwcMpegTSDemuxBase * , GstEvent * );  /* +280 */
    void (*flush)(TwcMpegTSDemuxBase * );  /* +284 */
    GstFlowReturn (*input_done)(TwcMpegTSDemuxBase * , GstBuffer * );  /* +288 */
    void (*pat_info)(GstStructure * );  /* +292 */
    void (*pmt_info)(GstStructure * );  /* +296 */
    void (*nit_info)(GstStructure * );  /* +300 */
    void (*sdt_info)(GstStructure * );  /* +304 */
    void (*eit_info)(GstStructure * );  /* +308 */
    void (*set_callback)(TwcMpegTSDemuxBase * , GstMpegTSBaseCallbacks * , gpointer );  /* +312 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:169 */
#endif /* TWCTAG__MpegTSBaseClass_DEFINED */

#ifndef TWCTAG__MpegTSBaseProgram_DEFINED
#define TWCTAG__MpegTSBaseProgram_DEFINED
struct _MpegTSBaseProgram {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:73 */  /* size 40 */
    gint program_number;  /* +0 */
    guint16 pmt_pid;  /* +4 */
    guint16 pcr_pid;  /* +6 */
    GstStructure * pmt_info;  /* +8 */
    TwcMpegTSDemuxBaseStream * * streams;  /* +12 */
    GList * stream_list;  /* +16 */
    gint patcount;  /* +20 */
    GstTagList * tags;  /* +24 */
    guint event_id;  /* +28 */
    gboolean active;  /* +32 */
    gboolean initial_program;  /* +36 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:73 */
#endif /* TWCTAG__MpegTSBaseProgram_DEFINED */

#ifndef TWCTAG__MpegTSBaseStream_DEFINED
#define TWCTAG__MpegTSBaseStream_DEFINED
struct _MpegTSBaseStream {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:63 */  /* size 12 */
    guint16 pid;  /* +0 */
    guint8 stream_type;  /* +2 */
    GstStructure * stream_info;  /* +4 */
    TwcMpegTSDemuxBaseProgram * base_pgm;  /* +8 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:63 */
#endif /* TWCTAG__MpegTSBaseStream_DEFINED */

#ifndef TWCTAG__MpegTSPCR_DEFINED
#define TWCTAG__MpegTSPCR_DEFINED
struct _MpegTSPCR {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:178 */  /* size 4240 */
    guint16 pid;  /* +0 */
    GstClockTime base_time;  /* +8 */
    GstClockTime base_pcrtime;  /* +16 */
    GstClockTime prev_out_time;  /* +24 */
    GstClockTime prev_in_time;  /* +32 */
    GstClockTime last_pcrtime;  /* +40 */
    gint64 window[512];  /* +48 */
    guint window_pos;  /* +4144 */
    guint window_size;  /* +4148 */
    gboolean window_filling;  /* +4152 */
    gint64 window_min;  /* +4160 */
    gint64 skew;  /* +4168 */
    gint64 prev_send_diff;  /* +4176 */
    guint64 pcroffset;  /* +4184 */
    guint64 first_offset;  /* +4192 */
    guint64 first_pcr;  /* +4200 */
    GstClockTime first_pcr_ts;  /* +4208 */
    guint64 last_offset;  /* +4216 */
    guint64 last_pcr;  /* +4224 */
    GstClockTime last_pcr_ts;  /* +4232 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:178 */
#endif /* TWCTAG__MpegTSPCR_DEFINED */

#ifndef TWCTAG__MpegTSPacketizer2_DEFINED
#define TWCTAG__MpegTSPacketizer2_DEFINED
struct _MpegTSPacketizer2 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:87 */  /* size 80 */
    GObject parent;  /* +0 */
    GstAdapter * adapter;  /* +12 */
    MpegTSPacketizerStream * * streams;  /* +16 */
    gboolean disposed;  /* +20 */
    gboolean know_packet_size;  /* +24 */
    guint16 packet_size;  /* +28 */
    GstCaps * caps;  /* +32 */
    guint64 offset;  /* +40 */
    gboolean empty;  /* +48 */
    gboolean calculate_skew;  /* +52 */
    gboolean calculate_offset;  /* +56 */
    void (*pcr_received)(gpointer , gint , gint64 , gint64 );  /* +60 */
    gpointer callback_data;  /* +64 */
    gboolean adj_pts_by_skew;  /* +68 */
    TwcMpegTSDemuxPacketizerPrivate * priv;  /* +72 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:87 */
#endif /* TWCTAG__MpegTSPacketizer2_DEFINED */

#ifndef TWCTAG__MpegTSPacketizer2Class_DEFINED
#define TWCTAG__MpegTSPacketizer2Class_DEFINED
struct _MpegTSPacketizer2Class {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:119 */  /* size 68 */
    GObjectClass object_class;  /* +0 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:119 */
#endif /* TWCTAG__MpegTSPacketizer2Class_DEFINED */

#ifndef TWCTAG__MpegTSParse2Class_DEFINED
#define TWCTAG__MpegTSParse2Class_DEFINED
struct _MpegTSParse2Class {  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.h:60 */  /* size 316 */
    TwcMpegTSDemuxBaseClass parent_class;  /* +0 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.h:60 */
#endif /* TWCTAG__MpegTSParse2Class_DEFINED */

#ifndef TWCTAG__MpegTSParsePad_DEFINED
#define TWCTAG__MpegTSParsePad_DEFINED
struct _MpegTSParsePad {  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:57 */  /* size 20 */
    GstPad * pad;  /* +0 */
    gint program_number;  /* +4 */
    MpegTSParseProgram * program;  /* +8 */
    gboolean pushed;  /* +12 */
    GstFlowReturn flow_return;  /* +16 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:57 */
#endif /* TWCTAG__MpegTSParsePad_DEFINED */

#ifndef TWCTAG__PERF_COUNTERSET_INSTANCE_DEFINED
#define TWCTAG__PERF_COUNTERSET_INSTANCE_DEFINED
struct _PERF_COUNTERSET_INSTANCE {  /* ../I2jPipeline/PerfCounters/perflib.h:92 */  /* size 32 */
    GUID CounterSetGuid;  /* +0 */
    ULONG dwSize;  /* +16 */
    ULONG InstanceId;  /* +20 */
    ULONG InstanceNameOffset;  /* +24 */
    ULONG InstanceNameSize;  /* +28 */
};  /* ../I2jPipeline/PerfCounters/perflib.h:92 */
#endif /* TWCTAG__PERF_COUNTERSET_INSTANCE_DEFINED */

#ifndef TWCTAG__TwcAudioLevel_DEFINED
#define TWCTAG__TwcAudioLevel_DEFINED
struct _TwcAudioLevel {  /* ../I2jGstLib/TwcAudioLevel.h:25 */  /* size 696 */
    GstBaseTransform element;  /* +0 */
    gfloat gain;  /* +392 */
    GstAudioInfo info;  /* +396 */
    void (*transform)(TwcAudioLevel * , guint8 * , guint );  /* +692 */
};  /* ../I2jGstLib/TwcAudioLevel.h:25 */
#endif /* TWCTAG__TwcAudioLevel_DEFINED */

#ifndef TWCTAG__TwcAudioLevelClass_DEFINED
#define TWCTAG__TwcAudioLevelClass_DEFINED
struct _TwcAudioLevelClass {  /* ../I2jGstLib/TwcAudioLevel.h:41 */  /* size 416 */
    GstBaseTransformClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcAudioLevel.h:41 */
#endif /* TWCTAG__TwcAudioLevelClass_DEFINED */

#ifndef TWCTAG__TwcBarAvBin_DEFINED
#define TWCTAG__TwcBarAvBin_DEFINED
struct _TwcBarAvBin {  /* ../I2jGstLib/TwcBarAvBin.h:29 */  /* size 104 */
    GObject base;  /* +0 */
    char * name;  /* +12 */
    char * sfx;  /* +16 */
    int client_ix;  /* +20 */
    int videoTestPattern;  /* +24 */
    int frame_width;  /* +28 */
    int frame_height;  /* +32 */
    int aspectNum;  /* +36 */
    int aspectDen;  /* +40 */
    int bcstAudio;  /* +44 */
    int numAudChans;  /* +48 */
    gboolean preRecorded;  /* +52 */
    GstCaps * vid_out_caps;  /* +56 */
    GstCaps * aud_out_caps;  /* +60 */
    GstElement * bin;  /* +64 */
    GstPad * vid_out_pad;  /* +68 */
    GstPad * aud_out_pad;  /* +72 */
    GstElement * bcst_vid_testsrc;  /* +76 */
    GstElement * bcst_vid_frame_queue;  /* +80 */
    GstElement * vid_out_capsfilter;  /* +84 */
    GstElement * bcst_aud_testsrc;  /* +88 */
    GstElement * bcst_aud_convert;  /* +92 */
    GstElement * bcst_aud_pcm_queue;  /* +96 */
    GstElement * aud_out_capsfilter;  /* +100 */
};  /* ../I2jGstLib/TwcBarAvBin.h:29 */
#endif /* TWCTAG__TwcBarAvBin_DEFINED */

#ifndef TWCTAG__TwcBarAvBinClass_DEFINED
#define TWCTAG__TwcBarAvBinClass_DEFINED
struct _TwcBarAvBinClass {  /* ../I2jGstLib/TwcBarAvBin.h:71 */  /* size 72 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcBarAvBin * );  /* +68 */
};  /* ../I2jGstLib/TwcBarAvBin.h:71 */
#endif /* TWCTAG__TwcBarAvBinClass_DEFINED */

#ifndef TWCTAG__TwcByteSwap_DEFINED
#define TWCTAG__TwcByteSwap_DEFINED
struct _TwcByteSwap {  /* ../I2jGstLib/TwcByteSwap.h:30 */  /* size 400 */
    GstBaseTransform parent;  /* +0 */
    gint swap_opt;  /* +392 */
    gint32 auto_pattern;  /* +396 */
};  /* ../I2jGstLib/TwcByteSwap.h:30 */
#endif /* TWCTAG__TwcByteSwap_DEFINED */

#ifndef TWCTAG__TwcByteSwapClass_DEFINED
#define TWCTAG__TwcByteSwapClass_DEFINED
struct _TwcByteSwapClass {  /* ../I2jGstLib/TwcByteSwap.h:38 */  /* size 416 */
    GstBaseTransformClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcByteSwap.h:38 */
#endif /* TWCTAG__TwcByteSwapClass_DEFINED */

#ifndef TWCTAG__TwcCirrusSink_DEFINED
#define TWCTAG__TwcCirrusSink_DEFINED
struct _TwcCirrusSink {  /* ../I2jGstLib/TwcCirrusSink.h:41 */  /* size 552 */
    GstBaseSink element;  /* +0 */
    gboolean discard;  /* +464 */
    gboolean flashPopMode;  /* +468 */
    gboolean flashPopFrame;  /* +472 */
    HANDLE blender_handle;  /* +476 */
    VideoGetParams blender_frame_prms;  /* +480 */
    TsiiUserFrame * blender_frame;  /* +488 */
    long long int last_pts27;  /* +496 */
    long long int last_launch_margin;  /* +504 */
    int n_frames;  /* +512 */
    int n_skips;  /* +516 */
    int n_out_waits;  /* +520 */
    int n_lates;  /* +524 */
    int n_too_lates;  /* +528 */
    int n_earlies;  /* +532 */
    volatile int in_driver;  /* +536 */
    int drop_frames;  /* +540 */
    gboolean too_late;  /* +544 */
    FILE * audFile;  /* +548 */
};  /* ../I2jGstLib/TwcCirrusSink.h:41 */
#endif /* TWCTAG__TwcCirrusSink_DEFINED */

#ifndef TWCTAG__TwcCirrusSinkClass_DEFINED
#define TWCTAG__TwcCirrusSinkClass_DEFINED
struct _TwcCirrusSinkClass {  /* ../I2jGstLib/TwcCirrusSink.h:76 */  /* size 408 */
    GstBaseSinkClass parent_class;  /* +0 */
    void (*handoff)(GstElement * , GstBuffer * , GstPad * );  /* +400 */
    void (*preroll_handoff)(GstElement * , GstBuffer * , GstPad * );  /* +404 */
};  /* ../I2jGstLib/TwcCirrusSink.h:76 */
#endif /* TWCTAG__TwcCirrusSinkClass_DEFINED */

#ifndef TWCTAG__TwcDbyDec_DEFINED
#define TWCTAG__TwcDbyDec_DEFINED
struct _TwcDbyDec {  /* ../I2jGstLib/TwcDbyDec.h:27 */  /* size 760 */
    GstAudioDecoder element;  /* +0 */
    gint drc_mode;  /* +504 */
    gint stereo_downmix;  /* +508 */
    gint drc_high;  /* +512 */
    gint drc_low;  /* +516 */
    gint pcm_scale;  /* +520 */
    gboolean ec_enable;  /* +524 */
    guint ec_max_repeats;  /* +528 */
    gboolean fixed_stereo_enc;  /* +532 */
    gboolean neg_done;  /* +536 */
    gint in_acmod;  /* +540 */
    gint in_lfe;  /* +544 */
    gint in_chans;  /* +548 */
    gint in_rate;  /* +552 */
    gint delay_samples;  /* +556 */
    gint64 delay_ticks;  /* +560 */
    gint out_acmod;  /* +568 */
    gint out_lfe;  /* +572 */
    gint out_chans;  /* +576 */
    GstAudioFormat out_fmt;  /* +580 */
    gint out_bytes_per_sample;  /* +584 */
    gint out_ix[8];  /* +588 */
    GstBufferPool * bufferPool;  /* +620 */
    GstMapInfo in_map;  /* +624 */
    gint64 last_out_pts;  /* +680 */
    TwcDbyDecPriv * priv;  /* +688 */
    gint64 cpu_uspf;  /* +696 */
    gint64 cpu_last;  /* +704 */
    gint cpu_log_cnt;  /* +712 */
    gint cpu_last_frame;  /* +716 */
    TwcA52b_bsi_t header_info;  /* +720 */
    void (*pcm_copy)(TwcDbyDec * , unsigned char * );  /* +752 */
};  /* ../I2jGstLib/TwcDbyDec.h:27 */
#endif /* TWCTAG__TwcDbyDec_DEFINED */

#ifndef TWCTAG__TwcDbyDecClass_DEFINED
#define TWCTAG__TwcDbyDecClass_DEFINED
struct _TwcDbyDecClass {  /* ../I2jGstLib/TwcDbyDec.h:74 */  /* size 384 */
    GstAudioDecoderClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcDbyDec.h:74 */
#endif /* TWCTAG__TwcDbyDecClass_DEFINED */

#ifndef TWCTAG__TwcEsDecodeBinClass_DEFINED
#define TWCTAG__TwcEsDecodeBinClass_DEFINED
struct _TwcEsDecodeBinClass {  /* ../I2jGstLib/TwcEsDecodeBin.h:114 */  /* size 72 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcEsDecodeBin * );  /* +68 */
};  /* ../I2jGstLib/TwcEsDecodeBin.h:114 */
#endif /* TWCTAG__TwcEsDecodeBinClass_DEFINED */

#ifndef TWCTAG__TwcEss_DEFINED
#define TWCTAG__TwcEss_DEFINED
struct _TwcEss {  /* ../I2jGstLib/TwcEss.h:44 */  /* size 16 */
    GObject base;  /* +0 */
    GstBin * bin;  /* +12 */
};  /* ../I2jGstLib/TwcEss.h:44 */
#endif /* TWCTAG__TwcEss_DEFINED */

#ifndef TWCTAG__TwcEssClass_DEFINED
#define TWCTAG__TwcEssClass_DEFINED
struct _TwcEssClass {  /* ../I2jGstLib/TwcEss.h:53 */  /* size 92 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*link_pad)(TwcEss * , TwcEssPadId , GstPad * , int , int );  /* +68 */
    gboolean (*set_bps)(TwcEss * , int , int );  /* +72 */
    GstPad * (*get_pad)(TwcEss * , TwcEssPadId , int , int );  /* +76 */
    void (*set_ccq)(TwcEss * , TwcCcQueue * );  /* +80 */
    gboolean (*open)(TwcEss * , GstBin * );  /* +84 */
    void (*discard)(TwcEss * , gboolean );  /* +88 */
};  /* ../I2jGstLib/TwcEss.h:53 */
#endif /* TWCTAG__TwcEssClass_DEFINED */

#ifndef TWCTAG__TwcFileDecodeBinClass_DEFINED
#define TWCTAG__TwcFileDecodeBinClass_DEFINED
struct _TwcFileDecodeBinClass {  /* ../I2jGstLib/TwcFileDecodeBin.h:96 */  /* size 72 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcFileDecodeBin * );  /* +68 */
};  /* ../I2jGstLib/TwcFileDecodeBin.h:96 */
#endif /* TWCTAG__TwcFileDecodeBinClass_DEFINED */

#ifndef TWCTAG__TwcFilmModeClass_DEFINED
#define TWCTAG__TwcFilmModeClass_DEFINED
struct _TwcFilmModeClass {  /* ../I2jGstLib/TwcFilmMode.h:85 */  /* size 248 */
    GstElementClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcFilmMode.h:85 */
#endif /* TWCTAG__TwcFilmModeClass_DEFINED */

#ifndef TWCTAG__TwcFrameMuxClass_DEFINED
#define TWCTAG__TwcFrameMuxClass_DEFINED
struct _TwcFrameMuxClass {  /* ../I2jGstLib/TwcFrameMux.h:136 */  /* size 248 */
    GstElementClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcFrameMux.h:136 */
#endif /* TWCTAG__TwcFrameMuxClass_DEFINED */

#ifndef TWCTAG__TwcFrameMuxPadData_DEFINED
#define TWCTAG__TwcFrameMuxPadData_DEFINED
struct _TwcFrameMuxPadData {  /* ../I2jGstLib/TwcFrameMux.h:157 */  /* size 160 */
    GstCollectData collect;  /* +0 */
    gint pad_type;  /* +144 */
    GstClockTime pts;  /* +152 */
};  /* ../I2jGstLib/TwcFrameMux.h:157 */
#endif /* TWCTAG__TwcFrameMuxPadData_DEFINED */

#ifndef TWCTAG__TwcGfxDemux_DEFINED
#define TWCTAG__TwcGfxDemux_DEFINED
struct _TwcGfxDemux {  /* ../I2jGstLib/TwcGfxDemux.h:37 */  /* size 352 */
    GstElement element;  /* +0 */
    gint opts;  /* +184 */
    GstPad * sinkpad;  /* +188 */
    GstPad * vid_srcpad;  /* +192 */
    GstPad * aud_srcpad;  /* +196 */
    GstPad * aud_em_srcpad;  /* +200 */
    GstBufferPool * vid_bufferPool;  /* +204 */
    GstBufferPool * aud_bufferPool;  /* +208 */
    GstBufferPool * aud_em_bufferPool;  /* +212 */
    gboolean vid_negotiated;  /* +216 */
    gboolean aud_negotiated;  /* +220 */
    gboolean aud_em_negotiated;  /* +224 */
    int vidWidth;  /* +228 */
    int vidHeight;  /* +232 */
    int vidBytes;  /* +236 */
    int vidOffset;  /* +240 */
    int audOffset;  /* +244 */
    gint par_n;  /* +248 */
    gint par_d;  /* +252 */
    gint mix_opt;  /* +256 */
    gint aud_chans;  /* +260 */
    gint aud_samp_fmt;  /* +264 */
    gint in_frames;  /* +268 */
    long long int vid_pts;  /* +272 */
    gint n_1602;  /* +280 */
    long long int aud_pts_next;  /* +288 */
    int ch_c;  /* +296 */
    int ch_r;  /* +300 */
    guint32 ch_color;  /* +304 */
    guint32 ch_vcolor;  /* +308 */
    GstClockTimeDiff vid_copy_ticks;  /* +312 */
    GstClockTimeDiff aud_copy_ticks;  /* +320 */
    GstClockTimeDiff cpu_time;  /* +328 */
    int cpu_frames;  /* +336 */
    int last_mix_opt;  /* +340 */
    FILE * audFile;  /* +344 */
    gboolean audHdrNeeded;  /* +348 */
};  /* ../I2jGstLib/TwcGfxDemux.h:37 */
#endif /* TWCTAG__TwcGfxDemux_DEFINED */

#ifndef TWCTAG__TwcGfxDemuxClass_DEFINED
#define TWCTAG__TwcGfxDemuxClass_DEFINED
struct _TwcGfxDemuxClass {  /* ../I2jGstLib/TwcGfxDemux.h:94 */  /* size 248 */
    GstElementClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcGfxDemux.h:94 */
#endif /* TWCTAG__TwcGfxDemuxClass_DEFINED */

#ifndef TWCTAG__TwcGfxSrc_DEFINED
#define TWCTAG__TwcGfxSrc_DEFINED
struct _TwcGfxSrc {  /* ../I2jGstLib/TwcGfxSrc.h:29 */  /* size 512 */
    GstPushSrc element;  /* +0 */
    TwcVizGstClient * vizGstClient;  /* +464 */
    gboolean stop;  /* +468 */
    int fss;  /* +472 */
    int audio_size_ix;  /* +476 */
    long long int tsLastSent;  /* +480 */
    long long int firstPts;  /* +488 */
    int msg_cntr;  /* +496 */
    int blankFrames;  /* +500 */
    int gfxFrames;  /* +504 */
};  /* ../I2jGstLib/TwcGfxSrc.h:29 */
#endif /* TWCTAG__TwcGfxSrc_DEFINED */

#ifndef TWCTAG__TwcGfxSrcClass_DEFINED
#define TWCTAG__TwcGfxSrcClass_DEFINED
struct _TwcGfxSrcClass {  /* ../I2jGstLib/TwcGfxSrc.h:49 */  /* size 432 */
    GstPushSrcClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcGfxSrc.h:49 */
#endif /* TWCTAG__TwcGfxSrcClass_DEFINED */

#ifndef TWCTAG__TwcNielsenEncoder_DEFINED
#define TWCTAG__TwcNielsenEncoder_DEFINED
struct _TwcNielsenEncoder {  /* ../I2jGstLib/TwcNielsenEncoder.h:31 */  /* size 320 */
    GstElement element;  /* +0 */
    GstPad * sinkpad;  /* +184 */
    GstPad * srcpad;  /* +188 */
    gboolean eos;  /* +192 */
    gboolean started;  /* +196 */
    struct TwcNeilsenEnc_s * nielsenEnc;  /* +200 */
    GstBufferPool * bufferPool;  /* +204 */
    GstBuffer * wk_buf;  /* +208 */
    GstMapInfo wk_buf_map;  /* +212 */
    unsigned char * wk_buf_next;  /* +264 */
    int wk_buf_avail;  /* +268 */
    int bytes_per_sample;  /* +272 */
    GstClockTime pts_ref;  /* +280 */
    int sample_ref;  /* +288 */
    int sample_in;  /* +292 */
    int sample_out;  /* +296 */
    long long int ticks_last_frame;  /* +304 */
    int samples_last_frame;  /* +312 */
};  /* ../I2jGstLib/TwcNielsenEncoder.h:31 */
#endif /* TWCTAG__TwcNielsenEncoder_DEFINED */

#ifndef TWCTAG__TwcNielsenEncoderClass_DEFINED
#define TWCTAG__TwcNielsenEncoderClass_DEFINED
struct _TwcNielsenEncoderClass {  /* ../I2jGstLib/TwcNielsenEncoder.h:62 */  /* size 248 */
    GstElementClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcNielsenEncoder.h:62 */
#endif /* TWCTAG__TwcNielsenEncoderClass_DEFINED */

#ifndef TWCTAG__TwcOutMgr_DEFINED
#define TWCTAG__TwcOutMgr_DEFINED
struct _TwcOutMgr {  /* ../I2jGstLib/TwcOutMgr.h:43 */  /* size 16 */
    GObject base;  /* +0 */
    GstBin * bin;  /* +12 */
};  /* ../I2jGstLib/TwcOutMgr.h:43 */
#endif /* TWCTAG__TwcOutMgr_DEFINED */

#ifndef TWCTAG__TwcOutMgrClass_DEFINED
#define TWCTAG__TwcOutMgrClass_DEFINED
struct _TwcOutMgrClass {  /* ../I2jGstLib/TwcOutMgr.h:52 */  /* size 100 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*uses_pad_id)(TwcOutMgr * , TwcOutMgrPadId );  /* +68 */
    GstPad * (*get_pad)(TwcOutMgr * , TwcOutMgrPadId );  /* +72 */
    gboolean (*open)(TwcOutMgr * , GstBin * );  /* +76 */
    void (*set_ccq)(TwcOutMgr * , TwcCcQueue * );  /* +80 */
    void (*set_a52q)(TwcOutMgr * , TwcA52MetaQueue * );  /* +84 */
    void (*nielsen_config)(TwcOutMgr * , int , const gchar * );  /* +88 */
    void (*nielsen_switch)(TwcOutMgr * , const gchar * , long long int );  /* +92 */
    void (*discard)(TwcOutMgr * , gboolean );  /* +96 */
};  /* ../I2jGstLib/TwcOutMgr.h:52 */
#endif /* TWCTAG__TwcOutMgrClass_DEFINED */

#ifndef TWCTAG__TwcStarDataBinClass_DEFINED
#define TWCTAG__TwcStarDataBinClass_DEFINED
struct _TwcStarDataBinClass {  /* ../I2jGstLib/TwcStarDataBin.h:88 */  /* size 72 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcStarDataBin * );  /* +68 */
};  /* ../I2jGstLib/TwcStarDataBin.h:88 */
#endif /* TWCTAG__TwcStarDataBinClass_DEFINED */

#ifndef TWCTAG__TwcStreamClock_DEFINED
#define TWCTAG__TwcStreamClock_DEFINED
struct _TwcStreamClock {  /* ../I2jGstLib/TwcStreamClock.h:29 */  /* size 136 */
    GstSystemClock clock;  /* +0 */
    TwcStreamClockPrivate * priv;  /* +112 */
    gpointer _gst_reserved[4];  /* +116 */
};  /* ../I2jGstLib/TwcStreamClock.h:29 */
#endif /* TWCTAG__TwcStreamClock_DEFINED */

#ifndef TWCTAG__TwcStreamClockClass_DEFINED
#define TWCTAG__TwcStreamClockClass_DEFINED
struct _TwcStreamClockClass {  /* ../I2jGstLib/TwcStreamClock.h:41 */  /* size 164 */
    GstSystemClockClass parent_class;  /* +0 */
    gpointer _gst_reserved[4];  /* +148 */
};  /* ../I2jGstLib/TwcStreamClock.h:41 */
#endif /* TWCTAG__TwcStreamClockClass_DEFINED */

#ifndef TWCTAG__TwcTsDecodeBinClass_DEFINED
#define TWCTAG__TwcTsDecodeBinClass_DEFINED
struct _TwcTsDecodeBinClass {  /* ../I2jGstLib/TwcTsDecodeBin.h:106 */  /* size 72 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcTsDecodeBin * );  /* +68 */
};  /* ../I2jGstLib/TwcTsDecodeBin.h:106 */
#endif /* TWCTAG__TwcTsDecodeBinClass_DEFINED */

#ifndef TWCTAG__TwcTsEsSrcClass_DEFINED
#define TWCTAG__TwcTsEsSrcClass_DEFINED
struct _TwcTsEsSrcClass {  /* ../I2jGstLib/TwcTsEsSrc.h:127 */  /* size 72 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcTsEsSrc * );  /* +68 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:127 */
#endif /* TWCTAG__TwcTsEsSrcClass_DEFINED */

#ifndef TWCTAG__TwcTsMuxEssClass_DEFINED
#define TWCTAG__TwcTsMuxEssClass_DEFINED
struct _TwcTsMuxEssClass {  /* ../I2jGstLib/TwcTsMuxEss.h:111 */  /* size 92 */
    TwcEssClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcTsMuxEss.h:111 */
#endif /* TWCTAG__TwcTsMuxEssClass_DEFINED */

#ifndef TWCTAG__TwcTsPgmMgrClass_DEFINED
#define TWCTAG__TwcTsPgmMgrClass_DEFINED
struct _TwcTsPgmMgrClass {  /* ../I2jGstLib/TwcTsPgmMgr.h:155 */  /* size 72 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcTsPgmMgr * );  /* +68 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:155 */
#endif /* TWCTAG__TwcTsPgmMgrClass_DEFINED */

#ifndef TWCTAG__TwcTsSrcClass_DEFINED
#define TWCTAG__TwcTsSrcClass_DEFINED
struct _TwcTsSrcClass {  /* ../I2jGstLib/TwcTsSrc.h:124 */  /* size 432 */
    GstPushSrcClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcTsSrc.h:124 */
#endif /* TWCTAG__TwcTsSrcClass_DEFINED */

#ifndef TWCTAG__TwcUDPSink_DEFINED
#define TWCTAG__TwcUDPSink_DEFINED
struct _TwcUDPSink {  /* ../I2jGstLib/TwcUDPSink.h:33 */  /* size 560 */
    GstBaseSink element;  /* +0 */
    int port;  /* +464 */
    gchar * host;  /* +468 */
    int buffersize;  /* +472 */
    int mcTtl;  /* +476 */
    gchar * mcIface;  /* +480 */
    gboolean discard;  /* +484 */
    SOCKET sock;  /* +488 */
    struct sockaddr_in saddr;  /* +492 */
    GstClockID clock_id;  /* +508 */
    gboolean starting;  /* +512 */
    gboolean if_not_ready;  /* +516 */
    long long int last_log;  /* +520 */
    int lates1;  /* +528 */
    int lates2;  /* +532 */
    int lates3;  /* +536 */
    long long int most_late;  /* +544 */
    guint num_sent;  /* +552 */
    guint num_err;  /* +556 */
};  /* ../I2jGstLib/TwcUDPSink.h:33 */
#endif /* TWCTAG__TwcUDPSink_DEFINED */

#ifndef TWCTAG__TwcUDPSinkClass_DEFINED
#define TWCTAG__TwcUDPSinkClass_DEFINED
struct _TwcUDPSinkClass {  /* ../I2jGstLib/TwcUDPSink.h:62 */  /* size 400 */
    GstBaseSinkClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcUDPSink.h:62 */
#endif /* TWCTAG__TwcUDPSinkClass_DEFINED */

#ifndef TWCTAG__TwcVideoAyuvToNv12_DEFINED
#define TWCTAG__TwcVideoAyuvToNv12_DEFINED
struct _TwcVideoAyuvToNv12 {  /* ../I2jGstLib/TwcVideoAyuvToNv12.h:24 */  /* size 680 */
    GstVideoFilter element;  /* +0 */
    gint trim_left;  /* +640 */
    gint trim_right;  /* +644 */
    gint pad_bottom;  /* +648 */
    gint chroma_alg;  /* +652 */
    gint64 cpu_uspf;  /* +656 */
    gint64 cpu_last;  /* +664 */
    gint cpu_log_cnt;  /* +672 */
    gint cpu_last_frame;  /* +676 */
};  /* ../I2jGstLib/TwcVideoAyuvToNv12.h:24 */
#endif /* TWCTAG__TwcVideoAyuvToNv12_DEFINED */

#ifndef TWCTAG__TwcVideoAyuvToNv12Class_DEFINED
#define TWCTAG__TwcVideoAyuvToNv12Class_DEFINED
struct _TwcVideoAyuvToNv12Class {  /* ../I2jGstLib/TwcVideoAyuvToNv12.h:40 */  /* size 444 */
    GstVideoFilterClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcVideoAyuvToNv12.h:40 */
#endif /* TWCTAG__TwcVideoAyuvToNv12Class_DEFINED */

#ifndef TWCTAG__TwcVideoConvert_DEFINED
#define TWCTAG__TwcVideoConvert_DEFINED
struct _TwcVideoConvert {  /* ../I2jGstLib/TwcVideoConvert.h:34 */  /* size 688 */
    GstVideoFilter element;  /* +0 */
    gint chroma_type;  /* +640 */
    gint num_pixels;  /* +644 */
    gint dp_x;  /* +648 */
    gint dp_y;  /* +652 */
    gboolean dp_queued;  /* +656 */
    guint32 dp_in;  /* +660 */
    gint64 cpu_uspf;  /* +664 */
    gint64 cpu_last;  /* +672 */
    gint cpu_log_cnt;  /* +680 */
    gint cpu_last_frame;  /* +684 */
};  /* ../I2jGstLib/TwcVideoConvert.h:34 */
#endif /* TWCTAG__TwcVideoConvert_DEFINED */

#ifndef TWCTAG__TwcVideoConvertClass_DEFINED
#define TWCTAG__TwcVideoConvertClass_DEFINED
struct _TwcVideoConvertClass {  /* ../I2jGstLib/TwcVideoConvert.h:54 */  /* size 444 */
    GstVideoFilterClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcVideoConvert.h:54 */
#endif /* TWCTAG__TwcVideoConvertClass_DEFINED */

#ifndef TWCTAG__bitstate_s_DEFINED
#define TWCTAG__bitstate_s_DEFINED
struct _bitstate_s {  /* ../I2jGstLib/TwcA52b.c:56 */  /* size 12 */
    unsigned char * nb;  /* +0 */
    unsigned int be;  /* +4 */
    unsigned char bcnt;  /* +8 */
};  /* ../I2jGstLib/TwcA52b.c:56 */
#endif /* TWCTAG__bitstate_s_DEFINED */

#ifndef TWCTAG_a53_TWCVITC_s_DEFINED
#define TWCTAG_a53_TWCVITC_s_DEFINED
struct a53_TWCVITC_s {  /* ../I2jGstLib/TwcMpeg.c:111 */  /* size 12 */
    unsigned char tv_frame_units : 4;  /* +0, bitfield */
    unsigned char marker_bit0 : 4;  /* +0, bitfield */
    unsigned char tv_frame_tens : 2;  /* +1, bitfield */
    unsigned char marker_bit1 : 6;  /* +1, bitfield */
    unsigned char marker_bit2 : 6;  /* +2, bitfield */
    unsigned char drop_frame_flag : 1;  /* +2, bitfield */
    unsigned char color_frame_flag : 1;  /* +2, bitfield */
    unsigned char marker_bit4 : 2;  /* +3, bitfield */
    unsigned char tv_seconds_units : 4;  /* +3, bitfield */
    unsigned char marker_bit3 : 2;  /* +3, bitfield */
    unsigned char field_phase_flag : 1;  /* +4, bitfield */
    unsigned char tv_seconds_tens : 3;  /* +4, bitfield */
    unsigned char marker_bit5 : 4;  /* +4, bitfield */
    unsigned char tv_minutes_units_hi : 2;  /* +5, bitfield */
    unsigned char marker_bit6 : 6;  /* +5, bitfield */
    unsigned char marker_bit8 : 4;  /* +6, bitfield */
    unsigned char tv_minutes_units_lo : 2;  /* +6, bitfield */
    unsigned char marker_bit7 : 2;  /* +6, bitfield */
    unsigned char marker_bit10 : 3;  /* +7, bitfield */
    unsigned char tv_minutes_ten : 3;  /* +7, bitfield */
    unsigned char marker_bits9 : 2;  /* +7, bitfield */
    unsigned char tv_hours_units : 4;  /* +8, bitfield */
    unsigned char marker_bit11 : 4;  /* +8, bitfield */
    unsigned char marker_bit12;  /* +9 */
    unsigned char markerbit13 : 6;  /* +10, bitfield */
    unsigned char tv_hours_tens : 2;  /* +10, bitfield */
    unsigned char crc : 6;  /* +11, bitfield */
    unsigned char markerbit14 : 2;  /* +11, bitfield */
};  /* ../I2jGstLib/TwcMpeg.c:111 */
#endif /* TWCTAG_a53_TWCVITC_s_DEFINED */

#ifndef TWCTAG_pcap_hdr_s_DEFINED
#define TWCTAG_pcap_hdr_s_DEFINED
struct pcap_hdr_s {  /* ../I2jGstLib/TwcTsMpe.c:619 */  /* size 24 */
    guint32 magic_number;  /* +0 */
    guint16 version_major;  /* +4 */
    guint16 version_minor;  /* +6 */
    gint32 thiszone;  /* +8 */
    guint32 sigfigs;  /* +12 */
    guint32 snaplen;  /* +16 */
    guint32 network;  /* +20 */
};  /* ../I2jGstLib/TwcTsMpe.c:619 */
#endif /* TWCTAG_pcap_hdr_s_DEFINED */

#ifndef TWCTAG_pcaprec_hdr_s_DEFINED
#define TWCTAG_pcaprec_hdr_s_DEFINED
struct pcaprec_hdr_s {  /* ../I2jGstLib/TwcTsMpe.c:630 */  /* size 16 */
    guint32 ts_sec;  /* +0 */
    guint32 ts_usec;  /* +4 */
    guint32 incl_len;  /* +8 */
    guint32 orig_len;  /* +12 */
};  /* ../I2jGstLib/TwcTsMpe.c:630 */
#endif /* TWCTAG_pcaprec_hdr_s_DEFINED */

#ifndef TWCTAG__twcanon_5db_DEFINED
#define TWCTAG__twcanon_5db_DEFINED
struct _twcanon_5db {  /* ../I2jGstLib/TwcGstThreadInfo.h:13 */  /* size 56 */
    char * name;  /* +0 */
    int id;  /* +4 */
    HANDLE handle;  /* +8 */
    char * stack;  /* +12 */
    FILETIME creation_time;  /* +16 */
    FILETIME exit_time;  /* +24 */
    FILETIME kernel_time;  /* +32 */
    FILETIME user_time;  /* +40 */
    FILETIME last_time;  /* +48 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:13 */
#endif /* TWCTAG__twcanon_5db_DEFINED */

#ifndef TWCTAG__twcanon_695_DEFINED
#define TWCTAG__twcanon_695_DEFINED
struct _twcanon_695 {  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */  /* size 8 */
    char * name;  /* +0 */
    int lvl;  /* +4 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */
#endif /* TWCTAG__twcanon_695_DEFINED */

#ifndef TWCTAG__twcanon_6da_DEFINED
#define TWCTAG__twcanon_6da_DEFINED
struct _twcanon_6da {  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */  /* size 12 */
    GMutex * lock;  /* +0 */
    GSList * thread_infos;  /* +4 */
    TwcGstThreadPriOverride * pri_tab;  /* +8 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */
#endif /* TWCTAG__twcanon_6da_DEFINED */

#ifndef TWCTAG__twcanon_4ee5_DEFINED
#define TWCTAG__twcanon_4ee5_DEFINED
struct _twcanon_4ee5 {  /* ../I2jGstLib/TwcPadMonitor.h:21 */  /* size 64 */
    const char * name;  /* +0 */
    int flags;  /* +4 */
    long long int pts_adj;  /* +8 */
    int buffers;  /* +16 */
    int pooled;  /* +20 */
    GstClockTime last_timestamp;  /* +24 */
    GstClockTime latency;  /* +32 */
    int last_buffers;  /* +40 */
    long long int last_refTime;  /* +48 */
    GstBufferPool * last_pool;  /* +56 */
};  /* ../I2jGstLib/TwcPadMonitor.h:21 */
#endif /* TWCTAG__twcanon_4ee5_DEFINED */

#ifndef TWCTAG__twcanon_4fc1_DEFINED
#define TWCTAG__twcanon_4fc1_DEFINED
struct _twcanon_4fc1 {  /* ../I2jGstLib/TwcPadMonitor.h:51 */  /* size 16 */
    GstBin * bin;  /* +0 */
    int max_mons;  /* +4 */
    GSList * stats_probes;  /* +8 */
    TwcPadMonitor * * padMonitors;  /* +12 */
};  /* ../I2jGstLib/TwcPadMonitor.h:51 */
#endif /* TWCTAG__twcanon_4fc1_DEFINED */

#ifndef TWCTAG__twcanon_6ea6_DEFINED
#define TWCTAG__twcanon_6ea6_DEFINED
struct _twcanon_6ea6 {  /* ../I2jGstLib/TwcTsToUdp.h:10 */  /* size 280 */
    short unsigned int pid;  /* +0 */
    int maxUdpLen;  /* +4 */
    int sockTxBufLen;  /* +8 */
    int ttl;  /* +12 */
    int simDpi;  /* +16 */
    int killPkts;  /* +20 */
    int expCc;  /* +24 */
    int tpPktRem;  /* +28 */
    unsigned int dstIp;  /* +32 */
    short unsigned int dstPort;  /* +36 */
    short int udpLen;  /* +38 */
    int udpRem;  /* +40 */
    unsigned char * udpBuf;  /* +44 */
    unsigned char tpPkt[188];  /* +48 */
    int sock;  /* +236 */
    int numTpPkts;  /* +240 */
    int numTpCcErrors;  /* +244 */
    int numGoodUdpPkts;  /* +248 */
    int numGoodTx;  /* +252 */
    int bitsGoodTx;  /* +256 */
    int numLostSynch;  /* +260 */
    int numCcErrors;  /* +264 */
    int numIncomplete;  /* +268 */
    int numBadLen;  /* +272 */
    int num7777;  /* +276 */
};  /* ../I2jGstLib/TwcTsToUdp.h:10 */
#endif /* TWCTAG__twcanon_6ea6_DEFINED */

#ifndef TWCTAG__twcanon_70b2_DEFINED
#define TWCTAG__twcanon_70b2_DEFINED
struct _twcanon_70b2 {  /* ../I2jGstLib/TwcTsToUdp.c:69 */  /* size 20 */
    unsigned char verLen;  /* +0 */
    unsigned char dscp;  /* +1 */
    unsigned char len[2];  /* +2 */
    unsigned char id[2];  /* +4 */
    unsigned char flagsFo[2];  /* +6 */
    unsigned char ttl;  /* +8 */
    unsigned char proto;  /* +9 */
    unsigned char hCheck[2];  /* +10 */
    unsigned char srcAddr[4];  /* +12 */
    unsigned char dstAddr[4];  /* +16 */
};  /* ../I2jGstLib/TwcTsToUdp.c:69 */
#endif /* TWCTAG__twcanon_70b2_DEFINED */

#ifndef TWCTAG__twcanon_7193_DEFINED
#define TWCTAG__twcanon_7193_DEFINED
struct _twcanon_7193 {  /* ../I2jGstLib/TwcTsToUdp.c:89 */  /* size 8 */
    unsigned char srcPort[2];  /* +0 */
    unsigned char dstPort[2];  /* +2 */
    unsigned char len[2];  /* +4 */
    unsigned char checkSum[2];  /* +6 */
};  /* ../I2jGstLib/TwcTsToUdp.c:89 */
#endif /* TWCTAG__twcanon_7193_DEFINED */

#ifndef TWCTAG__twcanon_71fa_DEFINED
#define TWCTAG__twcanon_71fa_DEFINED
struct _twcanon_71fa {  /* ../I2jGstLib/TwcTsToUdp.c:100 */  /* size 45 */
    unsigned char tpHdr[4];  /* +0 */
    unsigned char sof;  /* +4 */
    unsigned char ethDst[6];  /* +5 */
    unsigned char ethSrc[6];  /* +11 */
    TwcTsToUdp_IpHdr ipHdr;  /* +17 */
    TwcTsToUdp_UdpHdr udpHdr;  /* +37 */
};  /* ../I2jGstLib/TwcTsToUdp.c:100 */
#endif /* TWCTAG__twcanon_71fa_DEFINED */

#ifndef TWCTAG__twcanon_7f41_DEFINED
#define TWCTAG__twcanon_7f41_DEFINED
struct _twcanon_7f41 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */  /* size 36 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
#endif /* TWCTAG__twcanon_7f41_DEFINED */

#ifndef TWCTAG__twcanon_800b_DEFINED
#define TWCTAG__twcanon_800b_DEFINED
struct _twcanon_800b {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */  /* size 12 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
#endif /* TWCTAG__twcanon_800b_DEFINED */

#ifndef TWCTAG__twcanon_8062_DEFINED
#define TWCTAG__twcanon_8062_DEFINED
struct _twcanon_8062 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */  /* size 16 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
#endif /* TWCTAG__twcanon_8062_DEFINED */

#ifndef TWCTAG__twcanon_80c2_DEFINED
#define TWCTAG__twcanon_80c2_DEFINED
struct _twcanon_80c2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */  /* size 8 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
#endif /* TWCTAG__twcanon_80c2_DEFINED */

#ifndef TWCTAG__twcanon_80fe_DEFINED
#define TWCTAG__twcanon_80fe_DEFINED
struct _twcanon_80fe {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */  /* size 12 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
#endif /* TWCTAG__twcanon_80fe_DEFINED */

#ifndef TWCTAG__twcanon_8149_DEFINED
#define TWCTAG__twcanon_8149_DEFINED
struct _twcanon_8149 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_8149_DEFINED */

#ifndef TWCTAG__twcanon_819a_DEFINED
#define TWCTAG__twcanon_819a_DEFINED
struct _twcanon_819a {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */  /* size 128 */
    int numFrames;  /* +0 */
    int frameSize;  /* +4 */
    int vidWidth;  /* +8 */
    int vidHeight;  /* +12 */
    int vidOffset;  /* +16 */
    int audOffset;  /* +20 */
    int audChans;  /* +24 */
    volatile int ready[2];  /* +28 */
    TwcVizGstTimestamp timestamp[2];  /* +40 */
    TwcShmQueueMcb frameQMcb;  /* +72 */
    int fastMode;  /* +108 */
    int totVizFrames;  /* +112 */
    int vizConnects;  /* +116 */
    int vizDups;  /* +120 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */
#endif /* TWCTAG__twcanon_819a_DEFINED */

#ifndef TWCTAG__twcanon_9894_DEFINED
#define TWCTAG__twcanon_9894_DEFINED
struct _twcanon_9894 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */  /* size 36 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
#endif /* TWCTAG__twcanon_9894_DEFINED */

#ifndef TWCTAG__twcanon_9959_DEFINED
#define TWCTAG__twcanon_9959_DEFINED
struct _twcanon_9959 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */  /* size 12 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
#endif /* TWCTAG__twcanon_9959_DEFINED */

#ifndef TWCTAG__twcanon_99b0_DEFINED
#define TWCTAG__twcanon_99b0_DEFINED
struct _twcanon_99b0 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */  /* size 16 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
#endif /* TWCTAG__twcanon_99b0_DEFINED */

#ifndef TWCTAG__twcanon_9a08_DEFINED
#define TWCTAG__twcanon_9a08_DEFINED
struct _twcanon_9a08 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */  /* size 32 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
#endif /* TWCTAG__twcanon_9a08_DEFINED */

#ifndef TWCTAG__twcanon_9a55_DEFINED
#define TWCTAG__twcanon_9a55_DEFINED
struct _twcanon_9a55 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */  /* size 8 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
#endif /* TWCTAG__twcanon_9a55_DEFINED */

#ifndef TWCTAG__twcanon_9a90_DEFINED
#define TWCTAG__twcanon_9a90_DEFINED
struct _twcanon_9a90 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */  /* size 12 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
#endif /* TWCTAG__twcanon_9a90_DEFINED */

#ifndef TWCTAG__twcanon_d90f_DEFINED
#define TWCTAG__twcanon_d90f_DEFINED
struct _twcanon_d90f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */  /* size 16 */
    int fc;  /* +0 */
    int rqType;  /* +4 */
    int rqId;  /* +8 */
    unsigned char * clientId;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */
#endif /* TWCTAG__twcanon_d90f_DEFINED */

#ifndef TWCTAG__twcanon_d96a_DEFINED
#define TWCTAG__twcanon_d96a_DEFINED
struct _twcanon_d96a {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */  /* size 28 */
    TwcShmRpcRqBase base;  /* +0 */
    unsigned char timeSource;  /* +16 */
    unsigned char timerOp;  /* +17 */
    unsigned char nu1[2];  /* +18 */
    unsigned int time;  /* +20 */
    unsigned int handle;  /* +24 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */
#endif /* TWCTAG__twcanon_d96a_DEFINED */

#ifndef TWCTAG__twcanon_da03_DEFINED
#define TWCTAG__twcanon_da03_DEFINED
struct _twcanon_da03 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */  /* size 32 */
    TwcShmRpcTimerRqInfo tmrBase;  /* +0 */
    unsigned int expTime;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */
#endif /* TWCTAG__twcanon_da03_DEFINED */

#ifndef TWCTAG__twcanon_e04f_DEFINED
#define TWCTAG__twcanon_e04f_DEFINED
struct _twcanon_e04f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */  /* size 12 */
    TwcShmRpcRqLe * free;  /* +0 */
    int rqId;  /* +4 */
    int mallocs;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */
#endif /* TWCTAG__twcanon_e04f_DEFINED */

#ifndef TWCTAG__twcanon_e0a2_DEFINED
#define TWCTAG__twcanon_e0a2_DEFINED
struct _twcanon_e0a2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */  /* size 8 */
    TwcShmRpcLe head;  /* +0 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */
#endif /* TWCTAG__twcanon_e0a2_DEFINED */

#ifndef TWCTAG__twcanon_1233f_DEFINED
#define TWCTAG__twcanon_1233f_DEFINED
struct _twcanon_1233f {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_1233f_DEFINED */

#ifndef TWCTAG__twcanon_12530_DEFINED
#define TWCTAG__twcanon_12530_DEFINED
struct _twcanon_12530 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_12530_DEFINED */

#ifndef TWCTAG__twcanon_12b0a_DEFINED
#define TWCTAG__twcanon_12b0a_DEFINED
struct _twcanon_12b0a {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_12b0a_DEFINED */

#ifndef TWCTAG__twcanon_167cf_DEFINED
#define TWCTAG__twcanon_167cf_DEFINED
struct _twcanon_167cf {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_167cf_DEFINED */

#ifndef TWCTAG__twcanon_169c0_DEFINED
#define TWCTAG__twcanon_169c0_DEFINED
struct _twcanon_169c0 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_169c0_DEFINED */

#ifndef TWCTAG__twcanon_16f9a_DEFINED
#define TWCTAG__twcanon_16f9a_DEFINED
struct _twcanon_16f9a {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_16f9a_DEFINED */

#ifndef TWCTAG__twcanon_1b576_DEFINED
#define TWCTAG__twcanon_1b576_DEFINED
struct _twcanon_1b576 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_1b576_DEFINED */

#ifndef TWCTAG__twcanon_1b767_DEFINED
#define TWCTAG__twcanon_1b767_DEFINED
struct _twcanon_1b767 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_1b767_DEFINED */

#ifndef TWCTAG__twcanon_1bd41_DEFINED
#define TWCTAG__twcanon_1bd41_DEFINED
struct _twcanon_1bd41 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_1bd41_DEFINED */

#ifndef TWCTAG__twcanon_207ba_DEFINED
#define TWCTAG__twcanon_207ba_DEFINED
struct _twcanon_207ba {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_207ba_DEFINED */

#ifndef TWCTAG__twcanon_209ab_DEFINED
#define TWCTAG__twcanon_209ab_DEFINED
struct _twcanon_209ab {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_209ab_DEFINED */

#ifndef TWCTAG__twcanon_20f85_DEFINED
#define TWCTAG__twcanon_20f85_DEFINED
struct _twcanon_20f85 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_20f85_DEFINED */

#ifndef TWCTAG__twcanon_20fdd_DEFINED
#define TWCTAG__twcanon_20fdd_DEFINED
struct _twcanon_20fdd {  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */  /* size 24 */
    TwcA52MetaQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    long long int delayNs;  /* +16 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */
#endif /* TWCTAG__twcanon_20fdd_DEFINED */

#ifndef TWCTAG__twcanon_29c4b_DEFINED
#define TWCTAG__twcanon_29c4b_DEFINED
struct _twcanon_29c4b {  /* ../I2jGstLib/TwcFilmMode.h:29 */  /* size 40 */
    gboolean tff;  /* +0 */
    gboolean rff;  /* +4 */
    GstClockTime pts;  /* +8 */
    GstClockTime dur;  /* +16 */
    GstClockTime last_pts;  /* +24 */
    unsigned int frames;  /* +32 */
    const char * name;  /* +36 */
};  /* ../I2jGstLib/TwcFilmMode.h:29 */
#endif /* TWCTAG__twcanon_29c4b_DEFINED */

#ifndef TWCTAG__twcanon_2cedf_DEFINED
#define TWCTAG__twcanon_2cedf_DEFINED
struct _twcanon_2cedf {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_2cedf_DEFINED */

#ifndef TWCTAG__twcanon_2eb78_DEFINED
#define TWCTAG__twcanon_2eb78_DEFINED
struct _twcanon_2eb78 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_2eb78_DEFINED */

#ifndef TWCTAG__twcanon_2ec16_DEFINED
#define TWCTAG__twcanon_2ec16_DEFINED
struct _twcanon_2ec16 {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_2ec16_DEFINED */

#ifndef TWCTAG__twcanon_2ee6f_DEFINED
#define TWCTAG__twcanon_2ee6f_DEFINED
struct _twcanon_2ee6f {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_2ee6f_DEFINED */

#ifndef TWCTAG__twcanon_2eec1_DEFINED
#define TWCTAG__twcanon_2eec1_DEFINED
struct _twcanon_2eec1 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_2eec1_DEFINED */

#ifndef TWCTAG__twcanon_2eefb_DEFINED
#define TWCTAG__twcanon_2eefb_DEFINED
struct _twcanon_2eefb {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_2eefb_DEFINED */

#ifndef TWCTAG__twcanon_2f060_DEFINED
#define TWCTAG__twcanon_2f060_DEFINED
struct _twcanon_2f060 {  /* ../I2jGstLib/TwcMpegUserData.c:11 */  /* size 4 */
    void (*user_data)(gpointer , gpointer , GstBuffer * , guint8 , guint8 );  /* +0 */
};  /* ../I2jGstLib/TwcMpegUserData.c:11 */
#endif /* TWCTAG__twcanon_2f060_DEFINED */

#ifndef TWCTAG__twcanon_35ef3_DEFINED
#define TWCTAG__twcanon_35ef3_DEFINED
struct _twcanon_35ef3 {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:41 */  /* size 4 */
    unsigned char isValid;  /* +0 */
    unsigned char nu1;  /* +1 */
    unsigned char ccData[2];  /* +2 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:41 */
#endif /* TWCTAG__twcanon_35ef3_DEFINED */

#ifndef TWCTAG__twcanon_35f54_DEFINED
#define TWCTAG__twcanon_35f54_DEFINED
struct _twcanon_35f54 {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:49 */  /* size 4 */
    unsigned char isValid;  /* +0 */
    unsigned char gpiBits;  /* +1 */
    unsigned char nu1[2];  /* +2 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:49 */
#endif /* TWCTAG__twcanon_35f54_DEFINED */

#ifndef TWCTAG__twcanon_3618e_DEFINED
#define TWCTAG__twcanon_3618e_DEFINED
struct _twcanon_3618e {  /* ../I2jGstLib/TwcDpiScte35.h:9 */  /* size 16 */
    int nu1;  /* +0 */
    int pid;  /* +4 */
    long long int pts_adj;  /* +8 */
};  /* ../I2jGstLib/TwcDpiScte35.h:9 */
#endif /* TWCTAG__twcanon_3618e_DEFINED */

#ifndef TWCTAG__twcanon_362c4_DEFINED
#define TWCTAG__twcanon_362c4_DEFINED
struct _twcanon_362c4 {  /* ../I2jGstLib/TwcDpiScte35.h:41 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:41 */
#endif /* TWCTAG__twcanon_362c4_DEFINED */

#ifndef TWCTAG__twcanon_362db_DEFINED
#define TWCTAG__twcanon_362db_DEFINED
struct _twcanon_362db {  /* ../I2jGstLib/TwcDpiScte35.h:47 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:47 */
#endif /* TWCTAG__twcanon_362db_DEFINED */

#ifndef TWCTAG__twcanon_362f2_DEFINED
#define TWCTAG__twcanon_362f2_DEFINED
struct _twcanon_362f2 {  /* ../I2jGstLib/TwcDpiScte35.h:53 */  /* size 56 */
    guint32 splice_event_id;  /* +0 */
    gboolean splice_event_cancel_indicator;  /* +4 */
    gboolean out_of_network_indicator;  /* +8 */
    gboolean program_splice_flag;  /* +12 */
    gboolean duration_flag;  /* +16 */
    gboolean splice_immediate_flag;  /* +20 */
    guint64 pts;  /* +24 */
    gboolean auto_return;  /* +32 */
    gint64 duration;  /* +40 */
    guint16 unique_program_id;  /* +48 */
    guint8 avail_num;  /* +50 */
    guint8 avails_expected;  /* +51 */
};  /* ../I2jGstLib/TwcDpiScte35.h:53 */
#endif /* TWCTAG__twcanon_362f2_DEFINED */

#ifndef TWCTAG__twcanon_36432_DEFINED
#define TWCTAG__twcanon_36432_DEFINED
struct _twcanon_36432 {  /* ../I2jGstLib/TwcDpiScte35.h:71 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:71 */
#endif /* TWCTAG__twcanon_36432_DEFINED */

#ifndef TWCTAG__twcanon_36449_DEFINED
#define TWCTAG__twcanon_36449_DEFINED
struct _twcanon_36449 {  /* ../I2jGstLib/TwcDpiScte35.h:77 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:77 */
#endif /* TWCTAG__twcanon_36449_DEFINED */

#ifndef TWCTAG__twcanon_36460_DEFINED
#define TWCTAG__twcanon_36460_DEFINED
struct _twcanon_36460 {  /* ../I2jGstLib/TwcDpiScte35.h:83 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:83 */
#endif /* TWCTAG__twcanon_36460_DEFINED */

#ifndef TWCTAG__twcanon_36477_DEFINED
#define TWCTAG__twcanon_36477_DEFINED
union _twcanon_36477 {  /* ../I2jGstLib/TwcDpiScte35.h:38 */  /* size 56 */
    struct _twcanon_362c4 cmd_null;  /* +None */
    struct _twcanon_362db cmd_splice_schedule;  /* +None */
    struct _twcanon_362f2 cmd_splice_insert;  /* +None */
    struct _twcanon_36432 cmd_time_signal;  /* +None */
    struct _twcanon_36449 cmd_bandwidth_reservation;  /* +None */
    struct _twcanon_36460 cmd_private_command;  /* +None */
};  /* ../I2jGstLib/TwcDpiScte35.h:38 */
#endif /* TWCTAG__twcanon_36477_DEFINED */

#ifndef TWCTAG__twcanon_36517_DEFINED
#define TWCTAG__twcanon_36517_DEFINED
struct _twcanon_36517 {  /* ../I2jGstLib/TwcDpiScte35.h:33 */  /* size 72 */
    gint64 pts_adjustment;  /* +0 */
    guint8 splice_command_type;  /* +8 */
    union _twcanon_36477;  /* +16 unnamed union member -- anonymous (DWARF has
                            * no member name); raw access flattens, e.g.
                            * self->cmd_splice_insert */
};  /* ../I2jGstLib/TwcDpiScte35.h:33 */
#endif /* TWCTAG__twcanon_36517_DEFINED */

#ifndef TWCTAG__twcanon_36869_DEFINED
#define TWCTAG__twcanon_36869_DEFINED
struct _twcanon_36869 {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_36869_DEFINED */

#ifndef TWCTAG__twcanon_36a3f_DEFINED
#define TWCTAG__twcanon_36a3f_DEFINED
struct _twcanon_36a3f {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_36a3f_DEFINED */

#ifndef TWCTAG__twcanon_36c41_DEFINED
#define TWCTAG__twcanon_36c41_DEFINED
struct _twcanon_36c41 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_36c41_DEFINED */

#ifndef TWCTAG__twcanon_36c93_DEFINED
#define TWCTAG__twcanon_36c93_DEFINED
struct _twcanon_36c93 {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_36c93_DEFINED */

#ifndef TWCTAG__twcanon_36d1c_DEFINED
#define TWCTAG__twcanon_36d1c_DEFINED
struct _twcanon_36d1c {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_36d1c_DEFINED */

#ifndef TWCTAG__twcanon_3707a_DEFINED
#define TWCTAG__twcanon_3707a_DEFINED
struct _twcanon_3707a {  /* ../I2jGstLib/TwcFrameMux.h:33 */  /* size 324 */
    gboolean ready;  /* +0 */
    TwcFrameMuxPadData * audio_pad;  /* +4 */
    GstAudioInfo ainfo;  /* +8 */
    gint audio_samp_fmt;  /* +304 */
    gint audio_next_out;  /* +308 */
    gint audio_next_in;  /* +312 */
    guint audio_offset;  /* +316 */
    int num_bufs;  /* +320 */
};  /* ../I2jGstLib/TwcFrameMux.h:33 */
#endif /* TWCTAG__twcanon_3707a_DEFINED */

#ifndef TWCTAG__twcanon_3c46c_DEFINED
#define TWCTAG__twcanon_3c46c_DEFINED
struct _twcanon_3c46c {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:41 */  /* size 4 */
    unsigned char isValid;  /* +0 */
    unsigned char nu1;  /* +1 */
    unsigned char ccData[2];  /* +2 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:41 */
#endif /* TWCTAG__twcanon_3c46c_DEFINED */

#ifndef TWCTAG__twcanon_3c4cd_DEFINED
#define TWCTAG__twcanon_3c4cd_DEFINED
struct _twcanon_3c4cd {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:49 */  /* size 4 */
    unsigned char isValid;  /* +0 */
    unsigned char gpiBits;  /* +1 */
    unsigned char nu1[2];  /* +2 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:49 */
#endif /* TWCTAG__twcanon_3c4cd_DEFINED */

#ifndef TWCTAG__twcanon_46a43_DEFINED
#define TWCTAG__twcanon_46a43_DEFINED
struct _twcanon_46a43 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_46a43_DEFINED */

#ifndef TWCTAG__twcanon_46c34_DEFINED
#define TWCTAG__twcanon_46c34_DEFINED
struct _twcanon_46c34 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_46c34_DEFINED */

#ifndef TWCTAG__twcanon_46c86_DEFINED
#define TWCTAG__twcanon_46c86_DEFINED
struct _twcanon_46c86 {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_46c86_DEFINED */

#ifndef TWCTAG__twcanon_47297_DEFINED
#define TWCTAG__twcanon_47297_DEFINED
struct _twcanon_47297 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_47297_DEFINED */

#ifndef TWCTAG__twcanon_47787_DEFINED
#define TWCTAG__twcanon_47787_DEFINED
struct _twcanon_47787 {  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */  /* size 12 */
    GstElement * aud_frame_queue;  /* +0 */
    GstElement * aud_level;  /* +4 */
    GstElement * aud_niel_enc;  /* +8 */
};  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */
#endif /* TWCTAG__twcanon_47787_DEFINED */

#ifndef TWCTAG__twcanon_4a627_DEFINED
#define TWCTAG__twcanon_4a627_DEFINED
struct _twcanon_4a627 {  /* ../I2jGstLib/TwcPcr.h:15 */  /* size 64 */
    int trace_level;  /* +0 */
    int pcrPid;  /* +4 */
    GstElement * demux;  /* +8 */
    gboolean sendToDriver;  /* +12 */
    TwcStreamClock * twcStreamClock;  /* +16 */
    HANDLE driver_handle;  /* +20 */
    gint64 skewAccum;  /* +24 */
    gint logCount;  /* +32 */
    gint64 lastPcr;  /* +40 */
    guint32 nCallbacks;  /* +48 */
    guint32 nGoodDriver;  /* +52 */
    gint32 nBadDriver;  /* +56 */
    gint32 skewUs;  /* +60 */
};  /* ../I2jGstLib/TwcPcr.h:15 */
#endif /* TWCTAG__twcanon_4a627_DEFINED */

#ifndef TWCTAG__twcanon_4a739_DEFINED
#define TWCTAG__twcanon_4a739_DEFINED
struct _twcanon_4a739 {  /* ../I2jGstLib/TwcPcr.c:34 */  /* size 8 */
    void (*pcr_received)(gpointer , gint , gint64 , gint64 );  /* +0 */
    gboolean adj_pts_by_skew;  /* +4 */
};  /* ../I2jGstLib/TwcPcr.c:34 */
#endif /* TWCTAG__twcanon_4a739_DEFINED */

#ifndef TWCTAG__twcanon_4e5b3_DEFINED
#define TWCTAG__twcanon_4e5b3_DEFINED
struct _twcanon_4e5b3 {  /* ../I2jGstLib/TwcTelnet.h:9 */  /* size 44 */
    short int port;  /* +0 */
    int doEcho;  /* +4 */
    void (*HandleCommand)(unsigned char * , char * );  /* +8 */
    void (*ConnectStatus)(unsigned char * , gboolean );  /* +12 */
    unsigned char * clientPtr;  /* +16 */
    SOCKET listenSocket;  /* +20 */
    SOCKET ioSocket;  /* +24 */
    char * lineBuf;  /* +28 */
    int lineIndex;  /* +32 */
    HANDLE telnetThreadHandle;  /* +36 */
    DWORD telnetThreadID;  /* +40 */
};  /* ../I2jGstLib/TwcTelnet.h:9 */
#endif /* TWCTAG__twcanon_4e5b3_DEFINED */

#ifndef TWCTAG__twcanon_50075_DEFINED
#define TWCTAG__twcanon_50075_DEFINED
struct _twcanon_50075 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */  /* size 32 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
#endif /* TWCTAG__twcanon_50075_DEFINED */

#ifndef TWCTAG__twcanon_500c9_DEFINED
#define TWCTAG__twcanon_500c9_DEFINED
struct _twcanon_500c9 {  /* ../I2jGstLib/TwcLeakCheck.h:10 */  /* size 16 */
    gpointer mem;  /* +0 */
    gint size;  /* +4 */
    gint time_stamp;  /* +8 */
    gpointer stack_ptr;  /* +12 */
};  /* ../I2jGstLib/TwcLeakCheck.h:10 */
#endif /* TWCTAG__twcanon_500c9_DEFINED */

#ifndef TWCTAG__twcanon_5012a_DEFINED
#define TWCTAG__twcanon_5012a_DEFINED
struct _twcanon_5012a {  /* ../I2jGstLib/TwcLeakCheck.h:21 */  /* size 80 */
    int delay_secs;  /* +0 */
    TwcLocalMutex lock;  /* +4 */
    gint time_stamp;  /* +36 */
    gboolean run;  /* +40 */
    gpointer trap;  /* +44 */
    gpointer trap_mask;  /* +48 */
    gint trap_size;  /* +52 */
    TwcLeakCheckEntry * ents;  /* +56 */
    gint max_ents;  /* +60 */
    gint cur_ents;  /* +64 */
    gint mallocs;  /* +68 */
    gint reallocs;  /* +72 */
    gint frees;  /* +76 */
};  /* ../I2jGstLib/TwcLeakCheck.h:21 */
#endif /* TWCTAG__twcanon_5012a_DEFINED */

#ifndef TWCTAG__twcanon_51203_DEFINED
#define TWCTAG__twcanon_51203_DEFINED
struct _twcanon_51203 {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:41 */  /* size 4 */
    unsigned char isValid;  /* +0 */
    unsigned char nu1;  /* +1 */
    unsigned char ccData[2];  /* +2 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:41 */
#endif /* TWCTAG__twcanon_51203_DEFINED */

#ifndef TWCTAG__twcanon_51270_DEFINED
#define TWCTAG__twcanon_51270_DEFINED
struct _twcanon_51270 {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:49 */  /* size 4 */
    unsigned char isValid;  /* +0 */
    unsigned char gpiBits;  /* +1 */
    unsigned char nu1[2];  /* +2 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:49 */
#endif /* TWCTAG__twcanon_51270_DEFINED */

#ifndef TWCTAG__twcanon_513aa_DEFINED
#define TWCTAG__twcanon_513aa_DEFINED
struct _twcanon_513aa {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_513aa_DEFINED */

#ifndef TWCTAG__twcanon_51b01_DEFINED
#define TWCTAG__twcanon_51b01_DEFINED
struct _twcanon_51b01 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_51b01_DEFINED */

#ifndef TWCTAG__twcanon_51cfd_DEFINED
#define TWCTAG__twcanon_51cfd_DEFINED
struct _twcanon_51cfd {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_51cfd_DEFINED */

#ifndef TWCTAG__twcanon_51d4b_DEFINED
#define TWCTAG__twcanon_51d4b_DEFINED
struct _twcanon_51d4b {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_51d4b_DEFINED */

#ifndef TWCTAG__twcanon_570b9_DEFINED
#define TWCTAG__twcanon_570b9_DEFINED
struct _twcanon_570b9 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */  /* size 36 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
#endif /* TWCTAG__twcanon_570b9_DEFINED */

#ifndef TWCTAG__twcanon_57183_DEFINED
#define TWCTAG__twcanon_57183_DEFINED
struct _twcanon_57183 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */  /* size 12 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
#endif /* TWCTAG__twcanon_57183_DEFINED */

#ifndef TWCTAG__twcanon_571da_DEFINED
#define TWCTAG__twcanon_571da_DEFINED
struct _twcanon_571da {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */  /* size 16 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
#endif /* TWCTAG__twcanon_571da_DEFINED */

#ifndef TWCTAG__twcanon_57239_DEFINED
#define TWCTAG__twcanon_57239_DEFINED
struct _twcanon_57239 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */  /* size 8 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
#endif /* TWCTAG__twcanon_57239_DEFINED */

#ifndef TWCTAG__twcanon_57274_DEFINED
#define TWCTAG__twcanon_57274_DEFINED
struct _twcanon_57274 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */  /* size 12 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
#endif /* TWCTAG__twcanon_57274_DEFINED */

#ifndef TWCTAG__twcanon_572be_DEFINED
#define TWCTAG__twcanon_572be_DEFINED
struct _twcanon_572be {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_572be_DEFINED */

#ifndef TWCTAG__twcanon_5745a_DEFINED
#define TWCTAG__twcanon_5745a_DEFINED
struct _twcanon_5745a {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */  /* size 128 */
    int numFrames;  /* +0 */
    int frameSize;  /* +4 */
    int vidWidth;  /* +8 */
    int vidHeight;  /* +12 */
    int vidOffset;  /* +16 */
    int audOffset;  /* +20 */
    int audChans;  /* +24 */
    volatile int ready[2];  /* +28 */
    TwcVizGstTimestamp timestamp[2];  /* +40 */
    TwcShmQueueMcb frameQMcb;  /* +72 */
    int fastMode;  /* +108 */
    int totVizFrames;  /* +112 */
    int vizConnects;  /* +116 */
    int vizDups;  /* +120 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */
#endif /* TWCTAG__twcanon_5745a_DEFINED */

#ifndef TWCTAG__twcanon_5e2c3_DEFINED
#define TWCTAG__twcanon_5e2c3_DEFINED
struct _twcanon_5e2c3 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_5e2c3_DEFINED */

#ifndef TWCTAG__twcanon_5e930_DEFINED
#define TWCTAG__twcanon_5e930_DEFINED
struct _twcanon_5e930 {  /* ../I2jGstLib/TwcAudioMixMeta.h:13 */  /* size 8 */
    guint8 alpha[8];  /* +0 */
};  /* ../I2jGstLib/TwcAudioMixMeta.h:13 */
#endif /* TWCTAG__twcanon_5e930_DEFINED */

#ifndef TWCTAG__twcanon_63022_DEFINED
#define TWCTAG__twcanon_63022_DEFINED
struct _twcanon_63022 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_63022_DEFINED */

#ifndef TWCTAG__twcanon_630db_DEFINED
#define TWCTAG__twcanon_630db_DEFINED
struct _twcanon_630db {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_630db_DEFINED */

#ifndef TWCTAG__twcanon_654d4_DEFINED
#define TWCTAG__twcanon_654d4_DEFINED
struct _twcanon_654d4 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */  /* size 32 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
#endif /* TWCTAG__twcanon_654d4_DEFINED */

#ifndef TWCTAG__twcanon_656bd_DEFINED
#define TWCTAG__twcanon_656bd_DEFINED
struct _twcanon_656bd {  /* ../I2jGstLib/TwcLog.h:13 */  /* size 32 */
    TwcLog * log;  /* +0 */
    GPrintFunc print_func;  /* +4 */
    int pipe_fds[2];  /* +8 */
    int orig_fd;  /* +16 */
    FILE * orig_file;  /* +20 */
    HANDLE threadHandle;  /* +24 */
    DWORD threadID;  /* +28 */
};  /* ../I2jGstLib/TwcLog.h:13 */
#endif /* TWCTAG__twcanon_656bd_DEFINED */

#ifndef TWCTAG__twcanon_691b8_DEFINED
#define TWCTAG__twcanon_691b8_DEFINED
struct _twcanon_691b8 {  /* ../I2jGstLib/TwcAudioMixMeta.h:13 */  /* size 8 */
    guint8 alpha[8];  /* +0 */
};  /* ../I2jGstLib/TwcAudioMixMeta.h:13 */
#endif /* TWCTAG__twcanon_691b8_DEFINED */

#ifndef TWCTAG__twcanon_6a298_DEFINED
#define TWCTAG__twcanon_6a298_DEFINED
struct _twcanon_6a298 {  /* ../I2jGstLib/TwcDpiScte35.h:41 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:41 */
#endif /* TWCTAG__twcanon_6a298_DEFINED */

#ifndef TWCTAG__twcanon_6a2af_DEFINED
#define TWCTAG__twcanon_6a2af_DEFINED
struct _twcanon_6a2af {  /* ../I2jGstLib/TwcDpiScte35.h:47 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:47 */
#endif /* TWCTAG__twcanon_6a2af_DEFINED */

#ifndef TWCTAG__twcanon_6a2c6_DEFINED
#define TWCTAG__twcanon_6a2c6_DEFINED
struct _twcanon_6a2c6 {  /* ../I2jGstLib/TwcDpiScte35.h:53 */  /* size 56 */
    guint32 splice_event_id;  /* +0 */
    gboolean splice_event_cancel_indicator;  /* +4 */
    gboolean out_of_network_indicator;  /* +8 */
    gboolean program_splice_flag;  /* +12 */
    gboolean duration_flag;  /* +16 */
    gboolean splice_immediate_flag;  /* +20 */
    guint64 pts;  /* +24 */
    gboolean auto_return;  /* +32 */
    gint64 duration;  /* +40 */
    guint16 unique_program_id;  /* +48 */
    guint8 avail_num;  /* +50 */
    guint8 avails_expected;  /* +51 */
};  /* ../I2jGstLib/TwcDpiScte35.h:53 */
#endif /* TWCTAG__twcanon_6a2c6_DEFINED */

#ifndef TWCTAG__twcanon_6a37c_DEFINED
#define TWCTAG__twcanon_6a37c_DEFINED
struct _twcanon_6a37c {  /* ../I2jGstLib/TwcDpiScte35.h:71 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:71 */
#endif /* TWCTAG__twcanon_6a37c_DEFINED */

#ifndef TWCTAG__twcanon_6a393_DEFINED
#define TWCTAG__twcanon_6a393_DEFINED
struct _twcanon_6a393 {  /* ../I2jGstLib/TwcDpiScte35.h:77 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:77 */
#endif /* TWCTAG__twcanon_6a393_DEFINED */

#ifndef TWCTAG__twcanon_6a3aa_DEFINED
#define TWCTAG__twcanon_6a3aa_DEFINED
struct _twcanon_6a3aa {  /* ../I2jGstLib/TwcDpiScte35.h:83 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:83 */
#endif /* TWCTAG__twcanon_6a3aa_DEFINED */

#ifndef TWCTAG__twcanon_6a3c1_DEFINED
#define TWCTAG__twcanon_6a3c1_DEFINED
union _twcanon_6a3c1 {  /* ../I2jGstLib/TwcDpiScte35.h:38 */  /* size 56 */
    struct _twcanon_6a298 cmd_null;  /* +None */
    struct _twcanon_6a2af cmd_splice_schedule;  /* +None */
    struct _twcanon_6a2c6 cmd_splice_insert;  /* +None */
    struct _twcanon_6a37c cmd_time_signal;  /* +None */
    struct _twcanon_6a393 cmd_bandwidth_reservation;  /* +None */
    struct _twcanon_6a3aa cmd_private_command;  /* +None */
};  /* ../I2jGstLib/TwcDpiScte35.h:38 */
#endif /* TWCTAG__twcanon_6a3c1_DEFINED */

#ifndef TWCTAG__twcanon_6a461_DEFINED
#define TWCTAG__twcanon_6a461_DEFINED
struct _twcanon_6a461 {  /* ../I2jGstLib/TwcDpiScte35.h:33 */  /* size 72 */
    gint64 pts_adjustment;  /* +0 */
    guint8 splice_command_type;  /* +8 */
    union _twcanon_6a3c1;  /* +16 unnamed union member -- anonymous (F1 flatten) */
};  /* ../I2jGstLib/TwcDpiScte35.h:33 */
#endif /* TWCTAG__twcanon_6a461_DEFINED */

#ifndef TWCTAG__twcanon_6a4b7_DEFINED
#define TWCTAG__twcanon_6a4b7_DEFINED
struct _twcanon_6a4b7 {  /* ../I2jGstLib/TwcDpiScte35.c:52 */  /* size 14 */
    unsigned char table_id;  /* +0 */
    unsigned char section_length_1 : 4;  /* +1, bitfield */
    unsigned char rsvd1 : 2;  /* +1, bitfield */
    unsigned char private_indicator : 1;  /* +1, bitfield */
    unsigned char section_syntax_indicator : 1;  /* +1, bitfield */
    unsigned char section_length_0;  /* +2 */
    unsigned char protocol_version;  /* +3 */
    unsigned char pts_adjustment_4 : 1;  /* +4, bitfield */
    unsigned char encryption_algorithm : 6;  /* +4, bitfield */
    unsigned char encrypted_packet : 1;  /* +4, bitfield */
    unsigned char pts_adjustment_3;  /* +5 */
    unsigned char pts_adjustment_2;  /* +6 */
    unsigned char pts_adjustment_1;  /* +7 */
    unsigned char pts_adjustment_0;  /* +8 */
    unsigned char cw_index;  /* +9 */
    unsigned char rsvd3;  /* +10 */
    unsigned char splice_command_length1 : 4;  /* +11, bitfield */
    unsigned char rsvd2 : 4;  /* +11, bitfield */
    unsigned char splice_command_length0;  /* +12 */
    unsigned char splice_command_type;  /* +13 */
};  /* ../I2jGstLib/TwcDpiScte35.c:52 */
#endif /* TWCTAG__twcanon_6a4b7_DEFINED */

#ifndef TWCTAG__twcanon_6a6f8_DEFINED
#define TWCTAG__twcanon_6a6f8_DEFINED
struct _twcanon_6a6f8 {  /* ../I2jGstLib/TwcDpiScte35.c:76 */  /* size 6 */
    unsigned char descriptor_loop_length[2];  /* +0 */
    unsigned char CRC_32[4];  /* +2 */
};  /* ../I2jGstLib/TwcDpiScte35.c:76 */
#endif /* TWCTAG__twcanon_6a6f8_DEFINED */

#ifndef TWCTAG__twcanon_6a77d_DEFINED
#define TWCTAG__twcanon_6a77d_DEFINED
struct _twcanon_6a77d {  /* ../I2jGstLib/TwcDpiScte35.c:153 */  /* size 6 */
    unsigned char splice_event_id[4];  /* +0 */
    unsigned char reserved1 : 7;  /* +4, bitfield */
    unsigned char splice_event_cancel_indicator : 1;  /* +4, bitfield */
    unsigned char reserved2 : 4;  /* +5, bitfield */
    unsigned char splice_immediate_flag : 1;  /* +5, bitfield */
    unsigned char duration_flag : 1;  /* +5, bitfield */
    unsigned char program_splice_flag : 1;  /* +5, bitfield */
    unsigned char out_of_network_indicator : 1;  /* +5, bitfield */
};  /* ../I2jGstLib/TwcDpiScte35.c:153 */
#endif /* TWCTAG__twcanon_6a77d_DEFINED */

#ifndef TWCTAG__twcanon_6a837_DEFINED
#define TWCTAG__twcanon_6a837_DEFINED
struct _twcanon_6a837 {  /* ../I2jGstLib/TwcDpiScte35.c:166 */  /* size 4 */
    unsigned char unique_program_id[2];  /* +0 */
    unsigned char avail_num;  /* +2 */
    unsigned char avails_expected;  /* +3 */
};  /* ../I2jGstLib/TwcDpiScte35.c:166 */
#endif /* TWCTAG__twcanon_6a837_DEFINED */

#ifndef TWCTAG__twcanon_6a88e_DEFINED
#define TWCTAG__twcanon_6a88e_DEFINED
struct _twcanon_6a88e {  /* ../I2jGstLib/TwcDpiScte35.c:187 */  /* size 5 */
    unsigned char pts1 : 1;  /* +0, bitfield */
    unsigned char nu1 : 6;  /* +0, bitfield */
    unsigned char time_specified_flag : 1;  /* +0, bitfield */
    unsigned char pts0[4];  /* +1 */
};  /* ../I2jGstLib/TwcDpiScte35.c:187 */
#endif /* TWCTAG__twcanon_6a88e_DEFINED */

#ifndef TWCTAG__twcanon_6a904_DEFINED
#define TWCTAG__twcanon_6a904_DEFINED
struct _twcanon_6a904 {  /* ../I2jGstLib/TwcDpiScte35.c:205 */  /* size 5 */
    unsigned char duration1 : 1;  /* +0, bitfield */
    unsigned char reserved : 6;  /* +0, bitfield */
    unsigned char auto_return : 1;  /* +0, bitfield */
    unsigned char duration0[4];  /* +1 */
};  /* ../I2jGstLib/TwcDpiScte35.c:205 */
#endif /* TWCTAG__twcanon_6a904_DEFINED */

#ifndef TWCTAG__twcanon_706f6_DEFINED
#define TWCTAG__twcanon_706f6_DEFINED
struct _twcanon_706f6 {  /* ../I2jGstLib/TwcAudioMixMeta.h:13 */  /* size 8 */
    guint8 alpha[8];  /* +0 */
};  /* ../I2jGstLib/TwcAudioMixMeta.h:13 */
#endif /* TWCTAG__twcanon_706f6_DEFINED */

#ifndef TWCTAG__twcanon_85203_DEFINED
#define TWCTAG__twcanon_85203_DEFINED
struct _twcanon_85203 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_85203_DEFINED */

#ifndef TWCTAG__twcanon_852c8_DEFINED
#define TWCTAG__twcanon_852c8_DEFINED
struct _twcanon_852c8 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_852c8_DEFINED */

#ifndef TWCTAG__twcanon_853e3_DEFINED
#define TWCTAG__twcanon_853e3_DEFINED
struct _twcanon_853e3 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_853e3_DEFINED */

#ifndef TWCTAG__twcanon_855e5_DEFINED
#define TWCTAG__twcanon_855e5_DEFINED
struct _twcanon_855e5 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_855e5_DEFINED */

#ifndef TWCTAG__twcanon_85637_DEFINED
#define TWCTAG__twcanon_85637_DEFINED
struct _twcanon_85637 {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_85637_DEFINED */

#ifndef TWCTAG__twcanon_856c0_DEFINED
#define TWCTAG__twcanon_856c0_DEFINED
struct _twcanon_856c0 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_856c0_DEFINED */

#ifndef TWCTAG__twcanon_856fa_DEFINED
#define TWCTAG__twcanon_856fa_DEFINED
struct _twcanon_856fa {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_856fa_DEFINED */

#ifndef TWCTAG__twcanon_86164_DEFINED
#define TWCTAG__twcanon_86164_DEFINED
struct _twcanon_86164 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */  /* size 32 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
#endif /* TWCTAG__twcanon_86164_DEFINED */

#ifndef TWCTAG__twcanon_861f7_DEFINED
#define TWCTAG__twcanon_861f7_DEFINED
struct _twcanon_861f7 {  /* ../I2jGstLib/TwcDpiScte35.h:9 */  /* size 16 */
    int nu1;  /* +0 */
    int pid;  /* +4 */
    long long int pts_adj;  /* +8 */
};  /* ../I2jGstLib/TwcDpiScte35.h:9 */
#endif /* TWCTAG__twcanon_861f7_DEFINED */

#ifndef TWCTAG__twcanon_8632d_DEFINED
#define TWCTAG__twcanon_8632d_DEFINED
struct _twcanon_8632d {  /* ../I2jGstLib/TwcDpiScte35.h:41 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:41 */
#endif /* TWCTAG__twcanon_8632d_DEFINED */

#ifndef TWCTAG__twcanon_86344_DEFINED
#define TWCTAG__twcanon_86344_DEFINED
struct _twcanon_86344 {  /* ../I2jGstLib/TwcDpiScte35.h:47 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:47 */
#endif /* TWCTAG__twcanon_86344_DEFINED */

#ifndef TWCTAG__twcanon_8635b_DEFINED
#define TWCTAG__twcanon_8635b_DEFINED
struct _twcanon_8635b {  /* ../I2jGstLib/TwcDpiScte35.h:53 */  /* size 56 */
    guint32 splice_event_id;  /* +0 */
    gboolean splice_event_cancel_indicator;  /* +4 */
    gboolean out_of_network_indicator;  /* +8 */
    gboolean program_splice_flag;  /* +12 */
    gboolean duration_flag;  /* +16 */
    gboolean splice_immediate_flag;  /* +20 */
    guint64 pts;  /* +24 */
    gboolean auto_return;  /* +32 */
    gint64 duration;  /* +40 */
    guint16 unique_program_id;  /* +48 */
    guint8 avail_num;  /* +50 */
    guint8 avails_expected;  /* +51 */
};  /* ../I2jGstLib/TwcDpiScte35.h:53 */
#endif /* TWCTAG__twcanon_8635b_DEFINED */

#ifndef TWCTAG__twcanon_8649b_DEFINED
#define TWCTAG__twcanon_8649b_DEFINED
struct _twcanon_8649b {  /* ../I2jGstLib/TwcDpiScte35.h:71 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:71 */
#endif /* TWCTAG__twcanon_8649b_DEFINED */

#ifndef TWCTAG__twcanon_864b2_DEFINED
#define TWCTAG__twcanon_864b2_DEFINED
struct _twcanon_864b2 {  /* ../I2jGstLib/TwcDpiScte35.h:77 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:77 */
#endif /* TWCTAG__twcanon_864b2_DEFINED */

#ifndef TWCTAG__twcanon_864c9_DEFINED
#define TWCTAG__twcanon_864c9_DEFINED
struct _twcanon_864c9 {  /* ../I2jGstLib/TwcDpiScte35.h:83 */  /* size 1 */
    guint8 nu1;  /* +0 */
};  /* ../I2jGstLib/TwcDpiScte35.h:83 */
#endif /* TWCTAG__twcanon_864c9_DEFINED */

#ifndef TWCTAG__twcanon_864e0_DEFINED
#define TWCTAG__twcanon_864e0_DEFINED
union _twcanon_864e0 {  /* ../I2jGstLib/TwcDpiScte35.h:38 */  /* size 56 */
    struct _twcanon_8632d cmd_null;  /* +None */
    struct _twcanon_86344 cmd_splice_schedule;  /* +None */
    struct _twcanon_8635b cmd_splice_insert;  /* +None */
    struct _twcanon_8649b cmd_time_signal;  /* +None */
    struct _twcanon_864b2 cmd_bandwidth_reservation;  /* +None */
    struct _twcanon_864c9 cmd_private_command;  /* +None */
};  /* ../I2jGstLib/TwcDpiScte35.h:38 */
#endif /* TWCTAG__twcanon_864e0_DEFINED */

#ifndef TWCTAG__twcanon_86580_DEFINED
#define TWCTAG__twcanon_86580_DEFINED
struct _twcanon_86580 {  /* ../I2jGstLib/TwcDpiScte35.h:33 */  /* size 72 */
    gint64 pts_adjustment;  /* +0 */
    guint8 splice_command_type;  /* +8 */
    union _twcanon_864e0;  /* +16 unnamed union member -- anonymous (F1 flatten) */
};  /* ../I2jGstLib/TwcDpiScte35.h:33 */
#endif /* TWCTAG__twcanon_86580_DEFINED */

#ifndef TWCTAG__twcanon_86868_DEFINED
#define TWCTAG__twcanon_86868_DEFINED
struct _twcanon_86868 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_86868_DEFINED */

#ifndef TWCTAG__twcanon_869b0_DEFINED
#define TWCTAG__twcanon_869b0_DEFINED
struct _twcanon_869b0 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:169 */  /* size 64 */
    GstMapInfo map_info;  /* +0 */
    GstBuffer * buffer;  /* +52 */
    TwcMpegTsMux * mux;  /* +56 */
    MpegTsPadData * pad_data;  /* +60 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:169 */
#endif /* TWCTAG__twcanon_869b0_DEFINED */

#ifndef TWCTAG__twcanon_938d9_DEFINED
#define TWCTAG__twcanon_938d9_DEFINED
struct _twcanon_938d9 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_938d9_DEFINED */

#ifndef TWCTAG__twcanon_9399e_DEFINED
#define TWCTAG__twcanon_9399e_DEFINED
struct _twcanon_9399e {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_9399e_DEFINED */

#ifndef TWCTAG__twcanon_93ab9_DEFINED
#define TWCTAG__twcanon_93ab9_DEFINED
struct _twcanon_93ab9 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_93ab9_DEFINED */

#ifndef TWCTAG__twcanon_93cbb_DEFINED
#define TWCTAG__twcanon_93cbb_DEFINED
struct _twcanon_93cbb {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_93cbb_DEFINED */

#ifndef TWCTAG__twcanon_93d0d_DEFINED
#define TWCTAG__twcanon_93d0d_DEFINED
struct _twcanon_93d0d {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_93d0d_DEFINED */

#ifndef TWCTAG__twcanon_93d96_DEFINED
#define TWCTAG__twcanon_93d96_DEFINED
struct _twcanon_93d96 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_93d96_DEFINED */

#ifndef TWCTAG__twcanon_93dd0_DEFINED
#define TWCTAG__twcanon_93dd0_DEFINED
struct _twcanon_93dd0 {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_93dd0_DEFINED */

#ifndef TWCTAG__twcanon_94840_DEFINED
#define TWCTAG__twcanon_94840_DEFINED
struct _twcanon_94840 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */  /* size 32 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
#endif /* TWCTAG__twcanon_94840_DEFINED */

#ifndef TWCTAG__twcanon_98789_DEFINED
#define TWCTAG__twcanon_98789_DEFINED
struct _twcanon_98789 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_98789_DEFINED */

#ifndef TWCTAG__twcanon_9884e_DEFINED
#define TWCTAG__twcanon_9884e_DEFINED
struct _twcanon_9884e {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_9884e_DEFINED */

#ifndef TWCTAG__twcanon_98969_DEFINED
#define TWCTAG__twcanon_98969_DEFINED
struct _twcanon_98969 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_98969_DEFINED */

#ifndef TWCTAG__twcanon_98b6b_DEFINED
#define TWCTAG__twcanon_98b6b_DEFINED
struct _twcanon_98b6b {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_98b6b_DEFINED */

#ifndef TWCTAG__twcanon_98bbd_DEFINED
#define TWCTAG__twcanon_98bbd_DEFINED
struct _twcanon_98bbd {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_98bbd_DEFINED */

#ifndef TWCTAG__twcanon_98c46_DEFINED
#define TWCTAG__twcanon_98c46_DEFINED
struct _twcanon_98c46 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_98c46_DEFINED */

#ifndef TWCTAG__twcanon_996f0_DEFINED
#define TWCTAG__twcanon_996f0_DEFINED
struct _twcanon_996f0 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */  /* size 32 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
#endif /* TWCTAG__twcanon_996f0_DEFINED */

#ifndef TWCTAG__twcanon_9ae32_DEFINED
#define TWCTAG__twcanon_9ae32_DEFINED
struct _twcanon_9ae32 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_9ae32_DEFINED */

#ifndef TWCTAG__twcanon_9aef8_DEFINED
#define TWCTAG__twcanon_9aef8_DEFINED
struct _twcanon_9aef8 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_9aef8_DEFINED */

#ifndef TWCTAG__twcanon_a2104_DEFINED
#define TWCTAG__twcanon_a2104_DEFINED
struct _twcanon_a2104 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_a2104_DEFINED */

#ifndef TWCTAG__twcanon_a21bd_DEFINED
#define TWCTAG__twcanon_a21bd_DEFINED
struct _twcanon_a21bd {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_a21bd_DEFINED */

#ifndef TWCTAG__twcanon_a2416_DEFINED
#define TWCTAG__twcanon_a2416_DEFINED
struct _twcanon_a2416 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_a2416_DEFINED */

#ifndef TWCTAG__twcanon_a2468_DEFINED
#define TWCTAG__twcanon_a2468_DEFINED
struct _twcanon_a2468 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_a2468_DEFINED */

#ifndef TWCTAG__twcanon_a24a2_DEFINED
#define TWCTAG__twcanon_a24a2_DEFINED
struct _twcanon_a24a2 {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_a24a2_DEFINED */

#ifndef TWCTAG__twcanon_a272e_DEFINED
#define TWCTAG__twcanon_a272e_DEFINED
struct _twcanon_a272e {  /* ../I2jGstLib/TwcH264Sei.c:30 */  /* size 8 */
    gst_h264_parse_hook_func func;  /* +0 */
    guint8 * client_data;  /* +4 */
};  /* ../I2jGstLib/TwcH264Sei.c:30 */
#endif /* TWCTAG__twcanon_a272e_DEFINED */

#ifndef TWCTAG__twcanon_b29b6_DEFINED
#define TWCTAG__twcanon_b29b6_DEFINED
struct _twcanon_b29b6 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */  /* size 32 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
#endif /* TWCTAG__twcanon_b29b6_DEFINED */

#ifndef TWCTAG__twcanon_b2a0a_DEFINED
#define TWCTAG__twcanon_b2a0a_DEFINED
struct _twcanon_b2a0a {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_b2a0a_DEFINED */

#ifndef TWCTAG__twcanon_b2bab_DEFINED
#define TWCTAG__twcanon_b2bab_DEFINED
struct _twcanon_b2bab {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_b2bab_DEFINED */

#ifndef TWCTAG__twcanon_b2c49_DEFINED
#define TWCTAG__twcanon_b2c49_DEFINED
struct _twcanon_b2c49 {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_b2c49_DEFINED */

#ifndef TWCTAG__twcanon_b2db7_DEFINED
#define TWCTAG__twcanon_b2db7_DEFINED
struct _twcanon_b2db7 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_b2db7_DEFINED */

#ifndef TWCTAG__twcanon_b2e09_DEFINED
#define TWCTAG__twcanon_b2e09_DEFINED
struct _twcanon_b2e09 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_b2e09_DEFINED */

#ifndef TWCTAG__twcanon_b2e43_DEFINED
#define TWCTAG__twcanon_b2e43_DEFINED
struct _twcanon_b2e43 {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_b2e43_DEFINED */

#ifndef TWCTAG__twcanon_b2f8f_DEFINED
#define TWCTAG__twcanon_b2f8f_DEFINED
struct _twcanon_b2f8f {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_b2f8f_DEFINED */

#ifndef TWCTAG__twcanon_b35da_DEFINED
#define TWCTAG__twcanon_b35da_DEFINED
struct _twcanon_b35da {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_b35da_DEFINED */

#ifndef TWCTAG__twcanon_b362d_DEFINED
#define TWCTAG__twcanon_b362d_DEFINED
struct _twcanon_b362d {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_b362d_DEFINED */

#ifndef TWCTAG__twcanon_b4060_DEFINED
#define TWCTAG__twcanon_b4060_DEFINED
struct _twcanon_b4060 {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:21 */  /* size 16 */
    GstElement * vid_inp_sel;  /* +0 */
    GstPad * vid_pad;  /* +4 */
    GstElement * aud_inp_sel;  /* +8 */
    GstPad * aud_pad;  /* +12 */
};  /* ../I2jGstLib/prc/TwcPrcPlayer.h:21 */
#endif /* TWCTAG__twcanon_b4060_DEFINED */

#ifndef TWCTAG__twcanon_b40cd_DEFINED
#define TWCTAG__twcanon_b40cd_DEFINED
struct _twcanon_b40cd {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:33 */  /* size 56 */
    int frame_width;  /* +0 */
    int frame_height;  /* +4 */
    int aspectNum;  /* +8 */
    int aspectDen;  /* +12 */
    int decOpts;  /* +16 */
    GstCaps * vid_out_caps;  /* +20 */
    GstCaps * aud_caps;  /* +24 */
    int bcstPgm;  /* +28 */
    int videoScaleOpt;  /* +32 */
    int useVideoBox;  /* +36 */
    int bcstAudio;  /* +40 */
    int downMixOpt;  /* +44 */
    int h264;  /* +48 */
    TwcCcQueue * ccQueue;  /* +52 */
};  /* ../I2jGstLib/prc/TwcPrcPlayer.h:33 */
#endif /* TWCTAG__twcanon_b40cd_DEFINED */

#ifndef TWCTAG__twcanon_b43be_DEFINED
#define TWCTAG__twcanon_b43be_DEFINED
struct _twcanon_b43be {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */  /* size 16 */
    int fc;  /* +0 */
    int rqType;  /* +4 */
    int rqId;  /* +8 */
    unsigned char * clientId;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */
#endif /* TWCTAG__twcanon_b43be_DEFINED */

#ifndef TWCTAG__twcanon_b95cf_DEFINED
#define TWCTAG__twcanon_b95cf_DEFINED
struct _twcanon_b95cf {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_b95cf_DEFINED */

#ifndef TWCTAG__twcanon_b966d_DEFINED
#define TWCTAG__twcanon_b966d_DEFINED
struct _twcanon_b966d {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_b966d_DEFINED */

#ifndef TWCTAG__twcanon_b97dc_DEFINED
#define TWCTAG__twcanon_b97dc_DEFINED
struct _twcanon_b97dc {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_b97dc_DEFINED */

#ifndef TWCTAG__twcanon_b982e_DEFINED
#define TWCTAG__twcanon_b982e_DEFINED
struct _twcanon_b982e {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_b982e_DEFINED */

#ifndef TWCTAG__twcanon_b9868_DEFINED
#define TWCTAG__twcanon_b9868_DEFINED
struct _twcanon_b9868 {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_b9868_DEFINED */

#ifndef TWCTAG__twcanon_b99b4_DEFINED
#define TWCTAG__twcanon_b99b4_DEFINED
struct _twcanon_b99b4 {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_b99b4_DEFINED */

#ifndef TWCTAG__twcanon_ba000_DEFINED
#define TWCTAG__twcanon_ba000_DEFINED
struct _twcanon_ba000 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_ba000_DEFINED */

#ifndef TWCTAG__twcanon_ba053_DEFINED
#define TWCTAG__twcanon_ba053_DEFINED
struct _twcanon_ba053 {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_ba053_DEFINED */

#ifndef TWCTAG__twcanon_ba9f8_DEFINED
#define TWCTAG__twcanon_ba9f8_DEFINED
struct _twcanon_ba9f8 {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:21 */  /* size 16 */
    GstElement * vid_inp_sel;  /* +0 */
    GstPad * vid_pad;  /* +4 */
    GstElement * aud_inp_sel;  /* +8 */
    GstPad * aud_pad;  /* +12 */
};  /* ../I2jGstLib/prc/TwcPrcPlayer.h:21 */
#endif /* TWCTAG__twcanon_ba9f8_DEFINED */

#ifndef TWCTAG__twcanon_baa65_DEFINED
#define TWCTAG__twcanon_baa65_DEFINED
struct _twcanon_baa65 {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:33 */  /* size 56 */
    int frame_width;  /* +0 */
    int frame_height;  /* +4 */
    int aspectNum;  /* +8 */
    int aspectDen;  /* +12 */
    int decOpts;  /* +16 */
    GstCaps * vid_out_caps;  /* +20 */
    GstCaps * aud_caps;  /* +24 */
    int bcstPgm;  /* +28 */
    int videoScaleOpt;  /* +32 */
    int useVideoBox;  /* +36 */
    int bcstAudio;  /* +40 */
    int downMixOpt;  /* +44 */
    int h264;  /* +48 */
    TwcCcQueue * ccQueue;  /* +52 */
};  /* ../I2jGstLib/prc/TwcPrcPlayer.h:33 */
#endif /* TWCTAG__twcanon_baa65_DEFINED */

#ifndef TWCTAG__twcanon_bcdfc_DEFINED
#define TWCTAG__twcanon_bcdfc_DEFINED
struct _twcanon_bcdfc {  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:8 */  /* size 212 */
    int usedeemph;  /* +0 */
    int usephase90;  /* +4 */
    int byteswapoutput;  /* +8 */
    int bsmode;  /* +12 */
    int suratton;  /* +16 */
    int dialnormInit;  /* +20 */
    int cmixlevel;  /* +24 */
    int surmixlevel;  /* +28 */
    int dsurmode;  /* +32 */
    int copyrightbit;  /* +36 */
    int originalbs;  /* +40 */
    int audprodinfoflag;  /* +44 */
    int roomtype;  /* +48 */
    int mixinglevel;  /* +52 */
    int xbsi1ex;  /* +56 */
    int lorocmixlevel;  /* +60 */
    int lorosurmixlevel;  /* +64 */
    int dmixmode;  /* +68 */
    int ltrtcmixlevel;  /* +72 */
    int ltrtsurmixlevel;  /* +76 */
    int xbsi2ex;  /* +80 */
    int dsurexmode;  /* +84 */
    int dheadphonemode;  /* +88 */
    int adconvtype;  /* +92 */
    int advDRCinuse;  /* +96 */
    int sampratecod;  /* +100 */
    int compchar;  /* +104 */
    int lofreqeffon;  /* +108 */
    int audcodmod;  /* +112 */
    int fsizecod;  /* +116 */
    int bwfiltinuse;  /* +120 */
    int lfefiltinuse;  /* +124 */
    int dcfiltinuse;  /* +128 */
    int audbwcode;  /* +132 */
    int cplinuse;  /* +136 */
    int cplbegfreqcode;  /* +140 */
    int dcomp;  /* +144 */
    int d2comp;  /* +148 */
    int ccomp;  /* +152 */
    int c2comp;  /* +156 */
    int auxlength;  /* +160 */
    int debug_arg;  /* +164 */
    int drcopt;  /* +168 */
    int samprateopt;  /* +172 */
    int codingmodeopt;  /* +176 */
    int couplingopt;  /* +180 */
    int chanmapovr;  /* +184 */
    unsigned char chanmap[6];  /* +188 */
    int dec_acmod;  /* +196 */
    int dec_lfeon;  /* +200 */
    int fixed_stereo_enc;  /* +204 */
    char * lang;  /* +208 */
};  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:8 */
#endif /* TWCTAG__twcanon_bcdfc_DEFINED */

#ifndef TWCTAG__twcanon_bd2a9_DEFINED
#define TWCTAG__twcanon_bd2a9_DEFINED
struct _twcanon_bd2a9 {  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:200 */  /* size 2 */
    guint8 min_fscod;  /* +0 */
    guint8 num_chans;  /* +1 */
};  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:200 */
#endif /* TWCTAG__twcanon_bd2a9_DEFINED */

#ifndef TWCTAG__twcanon_bd9f3_DEFINED
#define TWCTAG__twcanon_bd9f3_DEFINED
struct _twcanon_bd9f3 {  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:8 */  /* size 212 */
    int usedeemph;  /* +0 */
    int usephase90;  /* +4 */
    int byteswapoutput;  /* +8 */
    int bsmode;  /* +12 */
    int suratton;  /* +16 */
    int dialnormInit;  /* +20 */
    int cmixlevel;  /* +24 */
    int surmixlevel;  /* +28 */
    int dsurmode;  /* +32 */
    int copyrightbit;  /* +36 */
    int originalbs;  /* +40 */
    int audprodinfoflag;  /* +44 */
    int roomtype;  /* +48 */
    int mixinglevel;  /* +52 */
    int xbsi1ex;  /* +56 */
    int lorocmixlevel;  /* +60 */
    int lorosurmixlevel;  /* +64 */
    int dmixmode;  /* +68 */
    int ltrtcmixlevel;  /* +72 */
    int ltrtsurmixlevel;  /* +76 */
    int xbsi2ex;  /* +80 */
    int dsurexmode;  /* +84 */
    int dheadphonemode;  /* +88 */
    int adconvtype;  /* +92 */
    int advDRCinuse;  /* +96 */
    int sampratecod;  /* +100 */
    int compchar;  /* +104 */
    int lofreqeffon;  /* +108 */
    int audcodmod;  /* +112 */
    int fsizecod;  /* +116 */
    int bwfiltinuse;  /* +120 */
    int lfefiltinuse;  /* +124 */
    int dcfiltinuse;  /* +128 */
    int audbwcode;  /* +132 */
    int cplinuse;  /* +136 */
    int cplbegfreqcode;  /* +140 */
    int dcomp;  /* +144 */
    int d2comp;  /* +148 */
    int ccomp;  /* +152 */
    int c2comp;  /* +156 */
    int auxlength;  /* +160 */
    int debug_arg;  /* +164 */
    int drcopt;  /* +168 */
    int samprateopt;  /* +172 */
    int codingmodeopt;  /* +176 */
    int couplingopt;  /* +180 */
    int chanmapovr;  /* +184 */
    unsigned char chanmap[6];  /* +188 */
    int dec_acmod;  /* +196 */
    int dec_lfeon;  /* +200 */
    int fixed_stereo_enc;  /* +204 */
    char * lang;  /* +208 */
};  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:8 */
#endif /* TWCTAG__twcanon_bd9f3_DEFINED */

#ifndef TWCTAG__twcanon_c52e4_DEFINED
#define TWCTAG__twcanon_c52e4_DEFINED
struct _twcanon_c52e4 {  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:8 */  /* size 212 */
    int usedeemph;  /* +0 */
    int usephase90;  /* +4 */
    int byteswapoutput;  /* +8 */
    int bsmode;  /* +12 */
    int suratton;  /* +16 */
    int dialnormInit;  /* +20 */
    int cmixlevel;  /* +24 */
    int surmixlevel;  /* +28 */
    int dsurmode;  /* +32 */
    int copyrightbit;  /* +36 */
    int originalbs;  /* +40 */
    int audprodinfoflag;  /* +44 */
    int roomtype;  /* +48 */
    int mixinglevel;  /* +52 */
    int xbsi1ex;  /* +56 */
    int lorocmixlevel;  /* +60 */
    int lorosurmixlevel;  /* +64 */
    int dmixmode;  /* +68 */
    int ltrtcmixlevel;  /* +72 */
    int ltrtsurmixlevel;  /* +76 */
    int xbsi2ex;  /* +80 */
    int dsurexmode;  /* +84 */
    int dheadphonemode;  /* +88 */
    int adconvtype;  /* +92 */
    int advDRCinuse;  /* +96 */
    int sampratecod;  /* +100 */
    int compchar;  /* +104 */
    int lofreqeffon;  /* +108 */
    int audcodmod;  /* +112 */
    int fsizecod;  /* +116 */
    int bwfiltinuse;  /* +120 */
    int lfefiltinuse;  /* +124 */
    int dcfiltinuse;  /* +128 */
    int audbwcode;  /* +132 */
    int cplinuse;  /* +136 */
    int cplbegfreqcode;  /* +140 */
    int dcomp;  /* +144 */
    int d2comp;  /* +148 */
    int ccomp;  /* +152 */
    int c2comp;  /* +156 */
    int auxlength;  /* +160 */
    int debug_arg;  /* +164 */
    int drcopt;  /* +168 */
    int samprateopt;  /* +172 */
    int codingmodeopt;  /* +176 */
    int couplingopt;  /* +180 */
    int chanmapovr;  /* +184 */
    unsigned char chanmap[6];  /* +188 */
    int dec_acmod;  /* +196 */
    int dec_lfeon;  /* +200 */
    int fixed_stereo_enc;  /* +204 */
    char * lang;  /* +208 */
};  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:8 */
#endif /* TWCTAG__twcanon_c52e4_DEFINED */

#ifndef TWCTAG__twcanon_c5ecb_DEFINED
#define TWCTAG__twcanon_c5ecb_DEFINED
struct _twcanon_c5ecb {  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:34 */  /* size 16 */
    guint64 chan_mask;  /* +0 */
    gint8 dby_order[6];  /* +8 */
    gint8 acmod;  /* +14 */
    gint8 lfe;  /* +15 */
};  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:34 */
#endif /* TWCTAG__twcanon_c5ecb_DEFINED */

#ifndef TWCTAG__twcanon_cd992_DEFINED
#define TWCTAG__twcanon_cd992_DEFINED
struct _twcanon_cd992 {  /* ../I2jGstLib/TwcCirrusMon.h:10 */  /* size 60 */
    int samples;  /* +0 */
    int Bypassed;  /* +4 */
    int Frame_count;  /* +8 */
    int Frames_in;  /* +12 */
    int Frames_displayed;  /* +16 */
    int Frame_queue_depth;  /* +20 */
    int Frame_underruns;  /* +24 */
    int Overruns;  /* +28 */
    int Inbound_PCIE_message_count;  /* +32 */
    int Outbound_PCIE_message_count;  /* +36 */
    int PCR_message_count;  /* +40 */
    int DMA_passes;  /* +44 */
    int DMA_min;  /* +48 */
    int DMA_ave;  /* +52 */
    int DMA_max;  /* +56 */
};  /* ../I2jGstLib/TwcCirrusMon.h:10 */
#endif /* TWCTAG__twcanon_cd992_DEFINED */

#ifndef TWCTAG__twcanon_cdb19_DEFINED
#define TWCTAG__twcanon_cdb19_DEFINED
struct _twcanon_cdb19 {  /* ../I2jGstLib/TwcCirrusMon.h:30 */  /* size 4696 */
    gboolean simulate;  /* +0 */
    guint8 log;  /* +4 */
    TwcCirrusMonStats stats;  /* +8 */
    HANDLE driver_handle;  /* +68 */
    char hb[4096];  /* +72 */
    gboolean got_key;  /* +4168 */
    int val_len;  /* +4172 */
    char key[256];  /* +4176 */
    char val[256];  /* +4432 */
    HANDLE cirrusMonThreadHandle;  /* +4688 */
    DWORD cirrusMonThreadID;  /* +4692 */
};  /* ../I2jGstLib/TwcCirrusMon.h:30 */
#endif /* TWCTAG__twcanon_cdb19_DEFINED */

#ifndef TWCTAG__twcanon_cdde6_DEFINED
#define TWCTAG__twcanon_cdde6_DEFINED
struct _twcanon_cdde6 {  /* ../I2jGstLib/TwcCirrusMon.c:45 */  /* size 12 */
    const char * key;  /* +0 */
    int off;  /* +4 */
    int fmt;  /* +8 */
};  /* ../I2jGstLib/TwcCirrusMon.c:45 */
#endif /* TWCTAG__twcanon_cdde6_DEFINED */

#ifndef TWCTAG__twcanon_d15c2_DEFINED
#define TWCTAG__twcanon_d15c2_DEFINED
struct _twcanon_d15c2 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_d15c2_DEFINED */

#ifndef TWCTAG__twcanon_d1615_DEFINED
#define TWCTAG__twcanon_d1615_DEFINED
struct _twcanon_d1615 {  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */  /* size 24 */
    TwcA52MetaQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    long long int delayNs;  /* +16 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */
#endif /* TWCTAG__twcanon_d1615_DEFINED */

#ifndef TWCTAG__twcanon_d5011_DEFINED
#define TWCTAG__twcanon_d5011_DEFINED
struct _twcanon_d5011 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_d5011_DEFINED */

#ifndef TWCTAG__twcanon_d5064_DEFINED
#define TWCTAG__twcanon_d5064_DEFINED
struct _twcanon_d5064 {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_d5064_DEFINED */

#ifndef TWCTAG__twcanon_da81d_DEFINED
#define TWCTAG__twcanon_da81d_DEFINED
struct _twcanon_da81d {  /* ../I2jGstLib/TwcTsMpe.h:12 */  /* size 12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};  /* ../I2jGstLib/TwcTsMpe.h:12 */
#endif /* TWCTAG__twcanon_da81d_DEFINED */

#ifndef TWCTAG__twcanon_da884_DEFINED
#define TWCTAG__twcanon_da884_DEFINED
struct _twcanon_da884 {  /* ../I2jGstLib/TwcTsMpe.h:24 */  /* size 132 */
    short unsigned int pid;  /* +0 */
    int maxUdpLen;  /* +4 */
    TwcTsMpeFilter * filters;  /* +8 */
    int numFilters;  /* +12 */
    int expCc;  /* +16 */
    int tpPktRem;  /* +20 */
    unsigned int srcIp;  /* +24 */
    unsigned int dstIp;  /* +28 */
    short unsigned int dstPort;  /* +32 */
    short int udpLen;  /* +34 */
    int udpRem;  /* +36 */
    unsigned char * udpBuf;  /* +40 */
    unsigned char hdrs[64];  /* +44 */
    int numTpPkts;  /* +108 */
    int numTpCcErrors;  /* +112 */
    int numIncomplete;  /* +116 */
    int numBadLen;  /* +120 */
    int numCcErrors;  /* +124 */
    int numGoodUdpPkts;  /* +128 */
};  /* ../I2jGstLib/TwcTsMpe.h:24 */
#endif /* TWCTAG__twcanon_da884_DEFINED */

#ifndef TWCTAG__twcanon_daa17_DEFINED
#define TWCTAG__twcanon_daa17_DEFINED
struct _twcanon_daa17 {  /* ../I2jGstLib/TwcTsMpe.h:81 */  /* size 24 */
    int sockTxBufLen;  /* +0 */
    int ttl;  /* +4 */
    int sock;  /* +8 */
    int numGoodTx;  /* +12 */
    int bitsGoodTx;  /* +16 */
    GHashTable * destStats;  /* +20 */
};  /* ../I2jGstLib/TwcTsMpe.h:81 */
#endif /* TWCTAG__twcanon_daa17_DEFINED */

#ifndef TWCTAG__twcanon_daaa3_DEFINED
#define TWCTAG__twcanon_daaa3_DEFINED
struct _twcanon_daaa3 {  /* ../I2jGstLib/TwcTsMpe.h:128 */  /* size 12 */
    const char * fileName;  /* +0 */
    FILE * file;  /* +4 */
    int hdrSent;  /* +8 */
};  /* ../I2jGstLib/TwcTsMpe.h:128 */
#endif /* TWCTAG__twcanon_daaa3_DEFINED */

#ifndef TWCTAG__twcanon_daafc_DEFINED
#define TWCTAG__twcanon_daafc_DEFINED
struct _twcanon_daafc {  /* ../I2jGstLib/TwcTsCcChecker.h:9 */  /* size 73732 */
    unsigned int num_cc_errs;  /* +0 */
    char cc_last[8192];  /* +4 */
    int cc_errs[8192];  /* +8196 */
    int ts_pkts[8192];  /* +40964 */
};  /* ../I2jGstLib/TwcTsCcChecker.h:9 */
#endif /* TWCTAG__twcanon_daafc_DEFINED */

#ifndef TWCTAG__twcanon_dae88_DEFINED
#define TWCTAG__twcanon_dae88_DEFINED
struct _twcanon_dae88 {  /* ../I2jGstLib/TwcTsSrc.h:45 */  /* size 76 */
    struct TwcTsPktHandler_s base;  /* +0 */
    TwcTsSrc * src;  /* +8 */
    GstBuffer * dmx_buf;  /* +12 */
    GstMapInfo dmx_map;  /* +16 */
    guint8 * dmx_p;  /* +68 */
    int dmx_room;  /* +72 */
};  /* ../I2jGstLib/TwcTsSrc.h:45 */
#endif /* TWCTAG__twcanon_dae88_DEFINED */

#ifndef TWCTAG__twcanon_dff68_DEFINED
#define TWCTAG__twcanon_dff68_DEFINED
struct _twcanon_dff68 {  /* ../I2jGstLib/TwcTsMpe.h:12 */  /* size 12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};  /* ../I2jGstLib/TwcTsMpe.h:12 */
#endif /* TWCTAG__twcanon_dff68_DEFINED */

#ifndef TWCTAG__twcanon_dffcf_DEFINED
#define TWCTAG__twcanon_dffcf_DEFINED
struct _twcanon_dffcf {  /* ../I2jGstLib/TwcTsMpe.h:24 */  /* size 132 */
    short unsigned int pid;  /* +0 */
    int maxUdpLen;  /* +4 */
    TwcTsMpeFilter * filters;  /* +8 */
    int numFilters;  /* +12 */
    int expCc;  /* +16 */
    int tpPktRem;  /* +20 */
    unsigned int srcIp;  /* +24 */
    unsigned int dstIp;  /* +28 */
    short unsigned int dstPort;  /* +32 */
    short int udpLen;  /* +34 */
    int udpRem;  /* +36 */
    unsigned char * udpBuf;  /* +40 */
    unsigned char hdrs[64];  /* +44 */
    int numTpPkts;  /* +108 */
    int numTpCcErrors;  /* +112 */
    int numIncomplete;  /* +116 */
    int numBadLen;  /* +120 */
    int numCcErrors;  /* +124 */
    int numGoodUdpPkts;  /* +128 */
};  /* ../I2jGstLib/TwcTsMpe.h:24 */
#endif /* TWCTAG__twcanon_dffcf_DEFINED */

#ifndef TWCTAG__twcanon_e015c_DEFINED
#define TWCTAG__twcanon_e015c_DEFINED
struct _twcanon_e015c {  /* ../I2jGstLib/TwcTsMpe.h:81 */  /* size 24 */
    int sockTxBufLen;  /* +0 */
    int ttl;  /* +4 */
    int sock;  /* +8 */
    int numGoodTx;  /* +12 */
    int bitsGoodTx;  /* +16 */
    GHashTable * destStats;  /* +20 */
};  /* ../I2jGstLib/TwcTsMpe.h:81 */
#endif /* TWCTAG__twcanon_e015c_DEFINED */

#ifndef TWCTAG__twcanon_e01df_DEFINED
#define TWCTAG__twcanon_e01df_DEFINED
struct _twcanon_e01df {  /* ../I2jGstLib/TwcTsMpe.h:119 */  /* size 16 */
    int numPkts;  /* +0 */
    gint64 numBytes;  /* +8 */
};  /* ../I2jGstLib/TwcTsMpe.h:119 */
#endif /* TWCTAG__twcanon_e01df_DEFINED */

#ifndef TWCTAG__twcanon_e0228_DEFINED
#define TWCTAG__twcanon_e0228_DEFINED
struct _twcanon_e0228 {  /* ../I2jGstLib/TwcTsMpe.h:128 */  /* size 12 */
    const char * fileName;  /* +0 */
    FILE * file;  /* +4 */
    int hdrSent;  /* +8 */
};  /* ../I2jGstLib/TwcTsMpe.h:128 */
#endif /* TWCTAG__twcanon_e0228_DEFINED */

#ifndef TWCTAG__twcanon_e027c_DEFINED
#define TWCTAG__twcanon_e027c_DEFINED
struct _twcanon_e027c {  /* ../I2jGstLib/TwcTsMpe.c:70 */  /* size 20 */
    unsigned char verLen;  /* +0 */
    unsigned char dscp;  /* +1 */
    unsigned char len[2];  /* +2 */
    unsigned char id[2];  /* +4 */
    unsigned char flagsFo[2];  /* +6 */
    unsigned char ttl;  /* +8 */
    unsigned char proto;  /* +9 */
    unsigned char hCheck[2];  /* +10 */
    unsigned char srcAddr[4];  /* +12 */
    unsigned char dstAddr[4];  /* +16 */
};  /* ../I2jGstLib/TwcTsMpe.c:70 */
#endif /* TWCTAG__twcanon_e027c_DEFINED */

#ifndef TWCTAG__twcanon_e035b_DEFINED
#define TWCTAG__twcanon_e035b_DEFINED
struct _twcanon_e035b {  /* ../I2jGstLib/TwcTsMpe.c:90 */  /* size 8 */
    unsigned char srcPort[2];  /* +0 */
    unsigned char dstPort[2];  /* +2 */
    unsigned char len[2];  /* +4 */
    unsigned char checkSum[2];  /* +6 */
};  /* ../I2jGstLib/TwcTsMpe.c:90 */
#endif /* TWCTAG__twcanon_e035b_DEFINED */

#ifndef TWCTAG__twcanon_e03c0_DEFINED
#define TWCTAG__twcanon_e03c0_DEFINED
struct _twcanon_e03c0 {  /* ../I2jGstLib/TwcTsMpe.c:101 */  /* size 45 */
    unsigned char tpHdr[4];  /* +0 */
    unsigned char sof;  /* +4 */
    unsigned char ethDst[6];  /* +5 */
    unsigned char ethSrc[6];  /* +11 */
    TwcTsMpe_IpHdr ipHdr;  /* +17 */
    TwcTsMpe_UdpHdr udpHdr;  /* +37 */
};  /* ../I2jGstLib/TwcTsMpe.c:101 */
#endif /* TWCTAG__twcanon_e03c0_DEFINED */

#ifndef TWCTAG__twcanon_e044f_DEFINED
#define TWCTAG__twcanon_e044f_DEFINED
struct _twcanon_e044f {  /* ../I2jGstLib/TwcTsMpe.c:520 */  /* size 8 */
    char * key;  /* +0 */
    TwcTsMpeTxDestStats * s;  /* +4 */
};  /* ../I2jGstLib/TwcTsMpe.c:520 */
#endif /* TWCTAG__twcanon_e044f_DEFINED */

#ifndef TWCTAG__twcanon_e05cb_DEFINED
#define TWCTAG__twcanon_e05cb_DEFINED
struct _twcanon_e05cb {  /* ../I2jGstLib/TwcTsMpe.c:677 */  /* size 60 */
    pcaprec_hdr_t h1;  /* +0 */
    guint8 mac_dst[6];  /* +16 */
    guint8 mac_src[6];  /* +22 */
    guint8 eth_typ[2];  /* +28 */
    TwcTsMpe_IpHdr ip_hdr;  /* +30 */
    TwcTsMpe_UdpHdr udp_hdr;  /* +50 */
};  /* ../I2jGstLib/TwcTsMpe.c:677 */
#endif /* TWCTAG__twcanon_e05cb_DEFINED */

#ifndef TWCTAG__twcanon_e17f4_DEFINED
#define TWCTAG__twcanon_e17f4_DEFINED
struct _twcanon_e17f4 {  /* ../I2jGstLib/TwcTsCcChecker.h:9 */  /* size 73732 */
    unsigned int num_cc_errs;  /* +0 */
    char cc_last[8192];  /* +4 */
    int cc_errs[8192];  /* +8196 */
    int ts_pkts[8192];  /* +40964 */
};  /* ../I2jGstLib/TwcTsCcChecker.h:9 */
#endif /* TWCTAG__twcanon_e17f4_DEFINED */

#ifndef TWCTAG__twcanon_e2e78_DEFINED
#define TWCTAG__twcanon_e2e78_DEFINED
struct _twcanon_e2e78 {  /* ../I2jGstLib/TwcGstUtil.h:27 */  /* size 8 */
    GstBin * bin;  /* +0 */
    GData * subs_list;  /* +4 */
};  /* ../I2jGstLib/TwcGstUtil.h:27 */
#endif /* TWCTAG__twcanon_e2e78_DEFINED */

#ifndef TWCTAG__twcanon_e53ca_DEFINED
#define TWCTAG__twcanon_e53ca_DEFINED
struct _twcanon_e53ca {  /* ../I2jGstLib/TwcCirrusExerciser.h:11 */  /* size 28 */
    HANDLE hDevice;  /* +0 */
    HANDLE ThreadHandle;  /* +4 */
    DWORD ThreadID;  /* +8 */
    int Args[3];  /* +12 */
    int SleepMs;  /* +24 */
};  /* ../I2jGstLib/TwcCirrusExerciser.h:11 */
#endif /* TWCTAG__twcanon_e53ca_DEFINED */

#ifndef TWCTAG__twcanon_e8cbf_DEFINED
#define TWCTAG__twcanon_e8cbf_DEFINED
struct _twcanon_e8cbf {  /* ../I2jGstLib/TwcTsMpe.h:12 */  /* size 12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};  /* ../I2jGstLib/TwcTsMpe.h:12 */
#endif /* TWCTAG__twcanon_e8cbf_DEFINED */

#ifndef TWCTAG__twcanon_e8d26_DEFINED
#define TWCTAG__twcanon_e8d26_DEFINED
struct _twcanon_e8d26 {  /* ../I2jGstLib/TwcTsMpe.h:24 */  /* size 132 */
    short unsigned int pid;  /* +0 */
    int maxUdpLen;  /* +4 */
    TwcTsMpeFilter * filters;  /* +8 */
    int numFilters;  /* +12 */
    int expCc;  /* +16 */
    int tpPktRem;  /* +20 */
    unsigned int srcIp;  /* +24 */
    unsigned int dstIp;  /* +28 */
    short unsigned int dstPort;  /* +32 */
    short int udpLen;  /* +34 */
    int udpRem;  /* +36 */
    unsigned char * udpBuf;  /* +40 */
    unsigned char hdrs[64];  /* +44 */
    int numTpPkts;  /* +108 */
    int numTpCcErrors;  /* +112 */
    int numIncomplete;  /* +116 */
    int numBadLen;  /* +120 */
    int numCcErrors;  /* +124 */
    int numGoodUdpPkts;  /* +128 */
};  /* ../I2jGstLib/TwcTsMpe.h:24 */
#endif /* TWCTAG__twcanon_e8d26_DEFINED */

#ifndef TWCTAG__twcanon_e8ebb_DEFINED
#define TWCTAG__twcanon_e8ebb_DEFINED
struct _twcanon_e8ebb {  /* ../I2jGstLib/TwcTsMpe.h:81 */  /* size 24 */
    int sockTxBufLen;  /* +0 */
    int ttl;  /* +4 */
    int sock;  /* +8 */
    int numGoodTx;  /* +12 */
    int bitsGoodTx;  /* +16 */
    GHashTable * destStats;  /* +20 */
};  /* ../I2jGstLib/TwcTsMpe.h:81 */
#endif /* TWCTAG__twcanon_e8ebb_DEFINED */

#ifndef TWCTAG__twcanon_e8f47_DEFINED
#define TWCTAG__twcanon_e8f47_DEFINED
struct _twcanon_e8f47 {  /* ../I2jGstLib/TwcTsMpe.h:128 */  /* size 12 */
    const char * fileName;  /* +0 */
    FILE * file;  /* +4 */
    int hdrSent;  /* +8 */
};  /* ../I2jGstLib/TwcTsMpe.h:128 */
#endif /* TWCTAG__twcanon_e8f47_DEFINED */

#ifndef TWCTAG__twcanon_e9156_DEFINED
#define TWCTAG__twcanon_e9156_DEFINED
struct _twcanon_e9156 {  /* ../I2jGstLib/TwcStarDataBin.h:45 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcStarDataBin.h:45 */
#endif /* TWCTAG__twcanon_e9156_DEFINED */

#ifndef TWCTAG__twcanon_e952f_DEFINED
#define TWCTAG__twcanon_e952f_DEFINED
struct _twcanon_e952f {  /* ../I2jGstLib/TwcTsCcChecker.h:9 */  /* size 73732 */
    unsigned int num_cc_errs;  /* +0 */
    char cc_last[8192];  /* +4 */
    int cc_errs[8192];  /* +8196 */
    int ts_pkts[8192];  /* +40964 */
};  /* ../I2jGstLib/TwcTsCcChecker.h:9 */
#endif /* TWCTAG__twcanon_e952f_DEFINED */

#ifndef TWCTAG__twcanon_e987b_DEFINED
#define TWCTAG__twcanon_e987b_DEFINED
struct _twcanon_e987b {  /* ../I2jGstLib/TwcTsSrc.h:45 */  /* size 76 */
    struct TwcTsPktHandler_s base;  /* +0 */
    TwcTsSrc * src;  /* +8 */
    GstBuffer * dmx_buf;  /* +12 */
    GstMapInfo dmx_map;  /* +16 */
    guint8 * dmx_p;  /* +68 */
    int dmx_room;  /* +72 */
};  /* ../I2jGstLib/TwcTsSrc.h:45 */
#endif /* TWCTAG__twcanon_e987b_DEFINED */

#ifndef TWCTAG__twcanon_f9536_DEFINED
#define TWCTAG__twcanon_f9536_DEFINED
struct _twcanon_f9536 {  /* ../I2jGstLib/TwcDbyDec.c:25 */  /* size 16 */
    guint64 chan_mask;  /* +0 */
    gint8 dby_order[6];  /* +8 */
    gint8 acmod;  /* +14 */
    gint8 lfe;  /* +15 */
};  /* ../I2jGstLib/TwcDbyDec.c:25 */
#endif /* TWCTAG__twcanon_f9536_DEFINED */

#ifndef TWCTAG__twcanon_f9627_DEFINED
#define TWCTAG__twcanon_f9627_DEFINED
struct _twcanon_f9627 {  /* ../I2jGstLib/TwcDbyDec.c:1143 */  /* size 12 */
    GstAudioFormat fmt;  /* +0 */
    int chans;  /* +4 */
    void (*pcm_copy)(TwcDbyDec * , unsigned char * );  /* +8 */
};  /* ../I2jGstLib/TwcDbyDec.c:1143 */
#endif /* TWCTAG__twcanon_f9627_DEFINED */

#ifndef TWCTAG__twcanon_119e5f_DEFINED
#define TWCTAG__twcanon_119e5f_DEFINED
struct _twcanon_119e5f {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_119e5f_DEFINED */

#ifndef TWCTAG__twcanon_11a050_DEFINED
#define TWCTAG__twcanon_11a050_DEFINED
struct _twcanon_11a050 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_11a050_DEFINED */

#ifndef TWCTAG__twcanon_11a62a_DEFINED
#define TWCTAG__twcanon_11a62a_DEFINED
struct _twcanon_11a62a {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_11a62a_DEFINED */

#ifndef TWCTAG__twcanon_11efe5_DEFINED
#define TWCTAG__twcanon_11efe5_DEFINED
struct _twcanon_11efe5 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_11efe5_DEFINED */

#ifndef TWCTAG__twcanon_11f1d6_DEFINED
#define TWCTAG__twcanon_11f1d6_DEFINED
struct _twcanon_11f1d6 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_11f1d6_DEFINED */

#ifndef TWCTAG__twcanon_11f7b0_DEFINED
#define TWCTAG__twcanon_11f7b0_DEFINED
struct _twcanon_11f7b0 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_11f7b0_DEFINED */

#ifndef TWCTAG__twcanon_125381_DEFINED
#define TWCTAG__twcanon_125381_DEFINED
struct _twcanon_125381 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_125381_DEFINED */

#ifndef TWCTAG__twcanon_125583_DEFINED
#define TWCTAG__twcanon_125583_DEFINED
struct _twcanon_125583 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_125583_DEFINED */

#ifndef TWCTAG__twcanon_12a0c8_DEFINED
#define TWCTAG__twcanon_12a0c8_DEFINED
struct _twcanon_12a0c8 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_12a0c8_DEFINED */

#ifndef TWCTAG__twcanon_12a2ca_DEFINED
#define TWCTAG__twcanon_12a2ca_DEFINED
struct _twcanon_12a2ca {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_12a2ca_DEFINED */

#ifndef TWCTAG__twcanon_12a31c_DEFINED
#define TWCTAG__twcanon_12a31c_DEFINED
struct _twcanon_12a31c {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_12a31c_DEFINED */

#ifndef TWCTAG__twcanon_12b5d2_DEFINED
#define TWCTAG__twcanon_12b5d2_DEFINED
struct _twcanon_12b5d2 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_12b5d2_DEFINED */

#ifndef TWCTAG__twcanon_12b697_DEFINED
#define TWCTAG__twcanon_12b697_DEFINED
struct _twcanon_12b697 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_12b697_DEFINED */

#ifndef TWCTAG__twcanon_12b726_DEFINED
#define TWCTAG__twcanon_12b726_DEFINED
struct _twcanon_12b726 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_12b726_DEFINED */

#ifndef TWCTAG__twcanon_12b760_DEFINED
#define TWCTAG__twcanon_12b760_DEFINED
struct _twcanon_12b760 {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_12b760_DEFINED */

#ifndef TWCTAG__twcanon_12c1ca_DEFINED
#define TWCTAG__twcanon_12c1ca_DEFINED
struct _twcanon_12c1ca {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */  /* size 32 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
#endif /* TWCTAG__twcanon_12c1ca_DEFINED */

#ifndef TWCTAG__twcanon_15b4a2_DEFINED
#define TWCTAG__twcanon_15b4a2_DEFINED
struct _twcanon_15b4a2 {  /* ../I2jGstLib/TwcTsMpe.h:12 */  /* size 12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};  /* ../I2jGstLib/TwcTsMpe.h:12 */
#endif /* TWCTAG__twcanon_15b4a2_DEFINED */

#ifndef TWCTAG__twcanon_15b509_DEFINED
#define TWCTAG__twcanon_15b509_DEFINED
struct _twcanon_15b509 {  /* ../I2jGstLib/TwcTsMpe.h:24 */  /* size 132 */
    short unsigned int pid;  /* +0 */
    int maxUdpLen;  /* +4 */
    TwcTsMpeFilter * filters;  /* +8 */
    int numFilters;  /* +12 */
    int expCc;  /* +16 */
    int tpPktRem;  /* +20 */
    unsigned int srcIp;  /* +24 */
    unsigned int dstIp;  /* +28 */
    short unsigned int dstPort;  /* +32 */
    short int udpLen;  /* +34 */
    int udpRem;  /* +36 */
    unsigned char * udpBuf;  /* +40 */
    unsigned char hdrs[64];  /* +44 */
    int numTpPkts;  /* +108 */
    int numTpCcErrors;  /* +112 */
    int numIncomplete;  /* +116 */
    int numBadLen;  /* +120 */
    int numCcErrors;  /* +124 */
    int numGoodUdpPkts;  /* +128 */
};  /* ../I2jGstLib/TwcTsMpe.h:24 */
#endif /* TWCTAG__twcanon_15b509_DEFINED */

#ifndef TWCTAG__twcanon_15b698_DEFINED
#define TWCTAG__twcanon_15b698_DEFINED
struct _twcanon_15b698 {  /* ../I2jGstLib/TwcTsMpe.h:81 */  /* size 24 */
    int sockTxBufLen;  /* +0 */
    int ttl;  /* +4 */
    int sock;  /* +8 */
    int numGoodTx;  /* +12 */
    int bitsGoodTx;  /* +16 */
    GHashTable * destStats;  /* +20 */
};  /* ../I2jGstLib/TwcTsMpe.h:81 */
#endif /* TWCTAG__twcanon_15b698_DEFINED */

#ifndef TWCTAG__twcanon_15b724_DEFINED
#define TWCTAG__twcanon_15b724_DEFINED
struct _twcanon_15b724 {  /* ../I2jGstLib/TwcTsMpe.h:128 */  /* size 12 */
    const char * fileName;  /* +0 */
    FILE * file;  /* +4 */
    int hdrSent;  /* +8 */
};  /* ../I2jGstLib/TwcTsMpe.h:128 */
#endif /* TWCTAG__twcanon_15b724_DEFINED */

#ifndef TWCTAG__twcanon_15bb6c_DEFINED
#define TWCTAG__twcanon_15bb6c_DEFINED
struct _twcanon_15bb6c {  /* ../I2jGstLib/TwcTsEsSrc.h:65 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:65 */
#endif /* TWCTAG__twcanon_15bb6c_DEFINED */

#ifndef TWCTAG__twcanon_15c11b_DEFINED
#define TWCTAG__twcanon_15c11b_DEFINED
struct _twcanon_15c11b {  /* ../I2jGstLib/TwcTsCcChecker.h:9 */  /* size 73732 */
    unsigned int num_cc_errs;  /* +0 */
    char cc_last[8192];  /* +4 */
    int cc_errs[8192];  /* +8196 */
    int ts_pkts[8192];  /* +40964 */
};  /* ../I2jGstLib/TwcTsCcChecker.h:9 */
#endif /* TWCTAG__twcanon_15c11b_DEFINED */

#ifndef TWCTAG__twcanon_15c467_DEFINED
#define TWCTAG__twcanon_15c467_DEFINED
struct _twcanon_15c467 {  /* ../I2jGstLib/TwcTsSrc.h:45 */  /* size 76 */
    struct TwcTsPktHandler_s base;  /* +0 */
    TwcTsSrc * src;  /* +8 */
    GstBuffer * dmx_buf;  /* +12 */
    GstMapInfo dmx_map;  /* +16 */
    guint8 * dmx_p;  /* +68 */
    int dmx_room;  /* +72 */
};  /* ../I2jGstLib/TwcTsSrc.h:45 */
#endif /* TWCTAG__twcanon_15c467_DEFINED */

#ifndef TWCTAG__twcanon_161096_DEFINED
#define TWCTAG__twcanon_161096_DEFINED
struct _twcanon_161096 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_161096_DEFINED */

#ifndef TWCTAG__twcanon_161134_DEFINED
#define TWCTAG__twcanon_161134_DEFINED
struct _twcanon_161134 {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_161134_DEFINED */

#ifndef TWCTAG__twcanon_1612a6_DEFINED
#define TWCTAG__twcanon_1612a6_DEFINED
struct _twcanon_1612a6 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_1612a6_DEFINED */

#ifndef TWCTAG__twcanon_1612f8_DEFINED
#define TWCTAG__twcanon_1612f8_DEFINED
struct _twcanon_1612f8 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_1612f8_DEFINED */

#ifndef TWCTAG__twcanon_161332_DEFINED
#define TWCTAG__twcanon_161332_DEFINED
struct _twcanon_161332 {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_161332_DEFINED */

#ifndef TWCTAG__twcanon_16147e_DEFINED
#define TWCTAG__twcanon_16147e_DEFINED
struct _twcanon_16147e {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_16147e_DEFINED */

#ifndef TWCTAG__twcanon_161acd_DEFINED
#define TWCTAG__twcanon_161acd_DEFINED
struct _twcanon_161acd {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_161acd_DEFINED */

#ifndef TWCTAG__twcanon_161b20_DEFINED
#define TWCTAG__twcanon_161b20_DEFINED
struct _twcanon_161b20 {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_161b20_DEFINED */

#ifndef TWCTAG__twcanon_168273_DEFINED
#define TWCTAG__twcanon_168273_DEFINED
struct _twcanon_168273 {  /* ../I2jGstLib/TwcTsEsSrc.h:65 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:65 */
#endif /* TWCTAG__twcanon_168273_DEFINED */

#ifndef TWCTAG__twcanon_168391_DEFINED
#define TWCTAG__twcanon_168391_DEFINED
struct _twcanon_168391 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_168391_DEFINED */

#ifndef TWCTAG__twcanon_16842f_DEFINED
#define TWCTAG__twcanon_16842f_DEFINED
struct _twcanon_16842f {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_16842f_DEFINED */

#ifndef TWCTAG__twcanon_1685a1_DEFINED
#define TWCTAG__twcanon_1685a1_DEFINED
struct _twcanon_1685a1 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_1685a1_DEFINED */

#ifndef TWCTAG__twcanon_16862d_DEFINED
#define TWCTAG__twcanon_16862d_DEFINED
struct _twcanon_16862d {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_16862d_DEFINED */

#ifndef TWCTAG__twcanon_168779_DEFINED
#define TWCTAG__twcanon_168779_DEFINED
struct _twcanon_168779 {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_168779_DEFINED */

#ifndef TWCTAG__twcanon_168dc8_DEFINED
#define TWCTAG__twcanon_168dc8_DEFINED
struct _twcanon_168dc8 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_168dc8_DEFINED */

#ifndef TWCTAG__twcanon_168e1b_DEFINED
#define TWCTAG__twcanon_168e1b_DEFINED
struct _twcanon_168e1b {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_168e1b_DEFINED */

#ifndef TWCTAG__twcanon_172549_DEFINED
#define TWCTAG__twcanon_172549_DEFINED
struct _twcanon_172549 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_172549_DEFINED */

#ifndef TWCTAG__twcanon_1725e7_DEFINED
#define TWCTAG__twcanon_1725e7_DEFINED
struct _twcanon_1725e7 {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_1725e7_DEFINED */

#ifndef TWCTAG__twcanon_172759_DEFINED
#define TWCTAG__twcanon_172759_DEFINED
struct _twcanon_172759 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_172759_DEFINED */

#ifndef TWCTAG__twcanon_1727ab_DEFINED
#define TWCTAG__twcanon_1727ab_DEFINED
struct _twcanon_1727ab {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_1727ab_DEFINED */

#ifndef TWCTAG__twcanon_1727e5_DEFINED
#define TWCTAG__twcanon_1727e5_DEFINED
struct _twcanon_1727e5 {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_1727e5_DEFINED */

#ifndef TWCTAG__twcanon_172931_DEFINED
#define TWCTAG__twcanon_172931_DEFINED
struct _twcanon_172931 {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_172931_DEFINED */

#ifndef TWCTAG__twcanon_172f80_DEFINED
#define TWCTAG__twcanon_172f80_DEFINED
struct _twcanon_172f80 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_172f80_DEFINED */

#ifndef TWCTAG__twcanon_172fd3_DEFINED
#define TWCTAG__twcanon_172fd3_DEFINED
struct _twcanon_172fd3 {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_172fd3_DEFINED */

#ifndef TWCTAG__twcanon_178d04_DEFINED
#define TWCTAG__twcanon_178d04_DEFINED
struct _twcanon_178d04 {  /* ../I2jGstLib/TwcTsMpe.h:12 */  /* size 12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};  /* ../I2jGstLib/TwcTsMpe.h:12 */
#endif /* TWCTAG__twcanon_178d04_DEFINED */

#ifndef TWCTAG__twcanon_1790fd_DEFINED
#define TWCTAG__twcanon_1790fd_DEFINED
struct _twcanon_1790fd {  /* ../I2jGstLib/TwcTsEsSrc.h:65 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:65 */
#endif /* TWCTAG__twcanon_1790fd_DEFINED */

#ifndef TWCTAG__twcanon_179221_DEFINED
#define TWCTAG__twcanon_179221_DEFINED
struct _twcanon_179221 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_179221_DEFINED */

#ifndef TWCTAG__twcanon_1792bf_DEFINED
#define TWCTAG__twcanon_1792bf_DEFINED
struct _twcanon_1792bf {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_1792bf_DEFINED */

#ifndef TWCTAG__twcanon_179431_DEFINED
#define TWCTAG__twcanon_179431_DEFINED
struct _twcanon_179431 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_179431_DEFINED */

#ifndef TWCTAG__twcanon_179483_DEFINED
#define TWCTAG__twcanon_179483_DEFINED
struct _twcanon_179483 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_179483_DEFINED */

#ifndef TWCTAG__twcanon_1794bd_DEFINED
#define TWCTAG__twcanon_1794bd_DEFINED
struct _twcanon_1794bd {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_1794bd_DEFINED */

#ifndef TWCTAG__twcanon_179609_DEFINED
#define TWCTAG__twcanon_179609_DEFINED
struct _twcanon_179609 {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_179609_DEFINED */

#ifndef TWCTAG__twcanon_179c58_DEFINED
#define TWCTAG__twcanon_179c58_DEFINED
struct _twcanon_179c58 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_179c58_DEFINED */

#ifndef TWCTAG__twcanon_179cab_DEFINED
#define TWCTAG__twcanon_179cab_DEFINED
struct _twcanon_179cab {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_179cab_DEFINED */

#ifndef TWCTAG__twcanon_17a55b_DEFINED
#define TWCTAG__twcanon_17a55b_DEFINED
struct _twcanon_17a55b {  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */  /* size 20 */
    int tsIx;  /* +0 */
    int pgmKey;  /* +4 */
    int pgmNo;  /* +8 */
    int vidPid;  /* +12 */
    int audPid;  /* +16 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */
#endif /* TWCTAG__twcanon_17a55b_DEFINED */

#ifndef TWCTAG__twcanon_17a5d0_DEFINED
#define TWCTAG__twcanon_17a5d0_DEFINED
struct _twcanon_17a5d0 {  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */  /* size 64 */
    TwcTsPgmMgr * pgmMgr;  /* +0 */
    TwcTsPgmMgrPgmPrms * pgmPrms;  /* +4 */
    TwcTsPgmMgrTs * ts;  /* +8 */
    GstPad * vidIsPad;  /* +12 */
    GstPad * audIsPad;  /* +16 */
    gboolean isH264;  /* +20 */
    gulong vidProbe;  /* +24 */
    GstPad * vidInPad;  /* +28 */
    GstPad * audInPad;  /* +32 */
    GstElement * vidParser;  /* +36 */
    int vidLinkedPid;  /* +40 */
    int audLinkedPid;  /* +44 */
    int dpiLinkedPid;  /* +48 */
    int vidFrames;  /* +52 */
    int vidFramesLast;  /* +56 */
    int vidFrameRate;  /* +60 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */
#endif /* TWCTAG__twcanon_17a5d0_DEFINED */

#ifndef TWCTAG__twcanon_17a739_DEFINED
#define TWCTAG__twcanon_17a739_DEFINED
struct _twcanon_17a739 {  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */  /* size 4 */
    TwcTsEsSrc * tsEsSrc;  /* +0 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */
#endif /* TWCTAG__twcanon_17a739_DEFINED */

#ifndef TWCTAG__twcanon_17d198_DEFINED
#define TWCTAG__twcanon_17d198_DEFINED
struct _twcanon_17d198 {  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.h:344 */  /* size 12 */
    guint n_desc;  /* +0 */
    guint8 data_length;  /* +4 */
    guint8 * data;  /* +8 */
};  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.h:344 */
#endif /* TWCTAG__twcanon_17d198_DEFINED */

#ifndef TWCTAG__twcanon_182610_DEFINED
#define TWCTAG__twcanon_182610_DEFINED
struct _twcanon_182610 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:66 */  /* size 32 */
    guint continuity_counter;  /* +0 */
    guint8 * section_data;  /* +4 */
    guint section_length;  /* +8 */
    guint section_allocated;  /* +12 */
    guint16 section_offset;  /* +16 */
    guint8 section_table_id;  /* +18 */
    GSList * subtables;  /* +20 */
    guint64 offset;  /* +24 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:66 */
#endif /* TWCTAG__twcanon_182610_DEFINED */

#ifndef TWCTAG__twcanon_182715_DEFINED
#define TWCTAG__twcanon_182715_DEFINED
struct _twcanon_182715 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:124 */  /* size 64 */
    gint16 pid;  /* +0 */
    guint8 payload_unit_start_indicator;  /* +2 */
    guint8 adaptation_field_control;  /* +3 */
    guint8 continuity_counter;  /* +4 */
    guint8 * payload;  /* +8 */
    guint8 * data_start;  /* +12 */
    guint8 * data_end;  /* +16 */
    guint8 * data;  /* +20 */
    guint8 afc_flags;  /* +24 */
    guint64 pcr;  /* +32 */
    guint64 opcr;  /* +40 */
    guint64 offset;  /* +48 */
    GstClockTime origts;  /* +56 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:124 */
#endif /* TWCTAG__twcanon_182715_DEFINED */

#ifndef TWCTAG__twcanon_18283a_DEFINED
#define TWCTAG__twcanon_18283a_DEFINED
struct _twcanon_18283a {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:143 */  /* size 40 */
    gboolean complete;  /* +0 */
    guint8 * data;  /* +4 */
    guint section_length;  /* +8 */
    guint64 offset;  /* +16 */
    gint16 pid;  /* +24 */
    guint8 table_id;  /* +26 */
    guint16 subtable_extension;  /* +28 */
    guint8 version_number;  /* +30 */
    guint8 current_next_indicator;  /* +31 */
    guint32 crc;  /* +32 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:143 */
#endif /* TWCTAG__twcanon_18283a_DEFINED */

#ifndef TWCTAG__twcanon_182ec5_DEFINED
#define TWCTAG__twcanon_182ec5_DEFINED
struct _twcanon_182ec5 {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:106 */  /* size 8 */
    void (*pcr_received)(gpointer , gint , gint64 , gint64 );  /* +0 */
    gboolean adj_pts_by_skew;  /* +4 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:106 */
#endif /* TWCTAG__twcanon_182ec5_DEFINED */

#ifndef TWCTAG__twcanon_1830a6_DEFINED
#define TWCTAG__twcanon_1830a6_DEFINED
struct _twcanon_1830a6 {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:413 */  /* size 8 */
    gboolean res;  /* +0 */
    guint16 pid;  /* +4 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:413 */
#endif /* TWCTAG__twcanon_1830a6_DEFINED */

#ifndef TWCTAG__twcanon_18d513_DEFINED
#define TWCTAG__twcanon_18d513_DEFINED
struct _twcanon_18d513 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:66 */  /* size 32 */
    guint continuity_counter;  /* +0 */
    guint8 * section_data;  /* +4 */
    guint section_length;  /* +8 */
    guint section_allocated;  /* +12 */
    guint16 section_offset;  /* +16 */
    guint8 section_table_id;  /* +18 */
    GSList * subtables;  /* +20 */
    guint64 offset;  /* +24 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:66 */
#endif /* TWCTAG__twcanon_18d513_DEFINED */

#ifndef TWCTAG__twcanon_18d618_DEFINED
#define TWCTAG__twcanon_18d618_DEFINED
struct _twcanon_18d618 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:124 */  /* size 64 */
    gint16 pid;  /* +0 */
    guint8 payload_unit_start_indicator;  /* +2 */
    guint8 adaptation_field_control;  /* +3 */
    guint8 continuity_counter;  /* +4 */
    guint8 * payload;  /* +8 */
    guint8 * data_start;  /* +12 */
    guint8 * data_end;  /* +16 */
    guint8 * data;  /* +20 */
    guint8 afc_flags;  /* +24 */
    guint64 pcr;  /* +32 */
    guint64 opcr;  /* +40 */
    guint64 offset;  /* +48 */
    GstClockTime origts;  /* +56 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:124 */
#endif /* TWCTAG__twcanon_18d618_DEFINED */

#ifndef TWCTAG__twcanon_18d736_DEFINED
#define TWCTAG__twcanon_18d736_DEFINED
struct _twcanon_18d736 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:143 */  /* size 40 */
    gboolean complete;  /* +0 */
    guint8 * data;  /* +4 */
    guint section_length;  /* +8 */
    guint64 offset;  /* +16 */
    gint16 pid;  /* +24 */
    guint8 table_id;  /* +26 */
    guint16 subtable_extension;  /* +28 */
    guint8 version_number;  /* +30 */
    guint8 current_next_indicator;  /* +31 */
    guint32 crc;  /* +32 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:143 */
#endif /* TWCTAG__twcanon_18d736_DEFINED */

#ifndef TWCTAG__twcanon_18d802_DEFINED
#define TWCTAG__twcanon_18d802_DEFINED
struct _twcanon_18d802 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:160 */  /* size 12 */
    guint8 table_id;  /* +0 */
    guint16 subtable_extension;  /* +2 */
    guint8 version_number;  /* +4 */
    guint32 crc;  /* +8 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:160 */
#endif /* TWCTAG__twcanon_18d802_DEFINED */

#ifndef TWCTAG__twcanon_18d8c2_DEFINED
#define TWCTAG__twcanon_18d8c2_DEFINED
struct _twcanon_18d8c2 {  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.h:344 */  /* size 12 */
    guint n_desc;  /* +0 */
    guint8 data_length;  /* +4 */
    guint8 * data;  /* +8 */
};  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.h:344 */
#endif /* TWCTAG__twcanon_18d8c2_DEFINED */

#ifndef TWCTAG__twcanon_19b503_DEFINED
#define TWCTAG__twcanon_19b503_DEFINED
struct _twcanon_19b503 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:66 */  /* size 32 */
    guint continuity_counter;  /* +0 */
    guint8 * section_data;  /* +4 */
    guint section_length;  /* +8 */
    guint section_allocated;  /* +12 */
    guint16 section_offset;  /* +16 */
    guint8 section_table_id;  /* +18 */
    GSList * subtables;  /* +20 */
    guint64 offset;  /* +24 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:66 */
#endif /* TWCTAG__twcanon_19b503_DEFINED */

#ifndef TWCTAG__twcanon_19b608_DEFINED
#define TWCTAG__twcanon_19b608_DEFINED
struct _twcanon_19b608 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:124 */  /* size 64 */
    gint16 pid;  /* +0 */
    guint8 payload_unit_start_indicator;  /* +2 */
    guint8 adaptation_field_control;  /* +3 */
    guint8 continuity_counter;  /* +4 */
    guint8 * payload;  /* +8 */
    guint8 * data_start;  /* +12 */
    guint8 * data_end;  /* +16 */
    guint8 * data;  /* +20 */
    guint8 afc_flags;  /* +24 */
    guint64 pcr;  /* +32 */
    guint64 opcr;  /* +40 */
    guint64 offset;  /* +48 */
    GstClockTime origts;  /* +56 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:124 */
#endif /* TWCTAG__twcanon_19b608_DEFINED */

#ifndef TWCTAG__twcanon_19b72d_DEFINED
#define TWCTAG__twcanon_19b72d_DEFINED
struct _twcanon_19b72d {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:143 */  /* size 40 */
    gboolean complete;  /* +0 */
    guint8 * data;  /* +4 */
    guint section_length;  /* +8 */
    guint64 offset;  /* +16 */
    gint16 pid;  /* +24 */
    guint8 table_id;  /* +26 */
    guint16 subtable_extension;  /* +28 */
    guint8 version_number;  /* +30 */
    guint8 current_next_indicator;  /* +31 */
    guint32 crc;  /* +32 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:143 */
#endif /* TWCTAG__twcanon_19b72d_DEFINED */

#ifndef TWCTAG__twcanon_19bda6_DEFINED
#define TWCTAG__twcanon_19bda6_DEFINED
struct _twcanon_19bda6 {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:106 */  /* size 8 */
    void (*pcr_received)(gpointer , gint , gint64 , gint64 );  /* +0 */
    gboolean adj_pts_by_skew;  /* +4 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:106 */
#endif /* TWCTAG__twcanon_19bda6_DEFINED */

#ifndef TWCTAG__twcanon_19c067_DEFINED
#define TWCTAG__twcanon_19c067_DEFINED
struct _twcanon_19c067 {  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:51 */  /* size 44 */
    TwcMpegTSDemuxBaseProgram program;  /* +0 */
    MpegTSParsePad * tspad;  /* +40 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:51 */
#endif /* TWCTAG__twcanon_19c067_DEFINED */

#ifndef TWCTAG__twcanon_1a51e9_DEFINED
#define TWCTAG__twcanon_1a51e9_DEFINED
struct _twcanon_1a51e9 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:66 */  /* size 32 */
    guint continuity_counter;  /* +0 */
    guint8 * section_data;  /* +4 */
    guint section_length;  /* +8 */
    guint section_allocated;  /* +12 */
    guint16 section_offset;  /* +16 */
    guint8 section_table_id;  /* +18 */
    GSList * subtables;  /* +20 */
    guint64 offset;  /* +24 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:66 */
#endif /* TWCTAG__twcanon_1a51e9_DEFINED */

#ifndef TWCTAG__twcanon_1a52ee_DEFINED
#define TWCTAG__twcanon_1a52ee_DEFINED
struct _twcanon_1a52ee {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:124 */  /* size 64 */
    gint16 pid;  /* +0 */
    guint8 payload_unit_start_indicator;  /* +2 */
    guint8 adaptation_field_control;  /* +3 */
    guint8 continuity_counter;  /* +4 */
    guint8 * payload;  /* +8 */
    guint8 * data_start;  /* +12 */
    guint8 * data_end;  /* +16 */
    guint8 * data;  /* +20 */
    guint8 afc_flags;  /* +24 */
    guint64 pcr;  /* +32 */
    guint64 opcr;  /* +40 */
    guint64 offset;  /* +48 */
    GstClockTime origts;  /* +56 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:124 */
#endif /* TWCTAG__twcanon_1a52ee_DEFINED */

#ifndef TWCTAG__twcanon_1a5413_DEFINED
#define TWCTAG__twcanon_1a5413_DEFINED
struct _twcanon_1a5413 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:143 */  /* size 40 */
    gboolean complete;  /* +0 */
    guint8 * data;  /* +4 */
    guint section_length;  /* +8 */
    guint64 offset;  /* +16 */
    gint16 pid;  /* +24 */
    guint8 table_id;  /* +26 */
    guint16 subtable_extension;  /* +28 */
    guint8 version_number;  /* +30 */
    guint8 current_next_indicator;  /* +31 */
    guint32 crc;  /* +32 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:143 */
#endif /* TWCTAG__twcanon_1a5413_DEFINED */

#ifndef TWCTAG__twcanon_1a5a83_DEFINED
#define TWCTAG__twcanon_1a5a83_DEFINED
struct _twcanon_1a5a83 {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:106 */  /* size 8 */
    void (*pcr_received)(gpointer , gint , gint64 , gint64 );  /* +0 */
    gboolean adj_pts_by_skew;  /* +4 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:106 */
#endif /* TWCTAG__twcanon_1a5a83_DEFINED */

#ifndef TWCTAG__twcanon_1a652c_DEFINED
#define TWCTAG__twcanon_1a652c_DEFINED
struct _twcanon_1a652c {  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:183 */  /* size 36 */
    GHashTableIter program_iter;  /* +0 */
    GList * stream_list;  /* +24 */
    TwcMpegTSDemuxBaseProgram * program;  /* +28 */
    TSDemuxStream * stream;  /* +32 */
};  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:183 */
#endif /* TWCTAG__twcanon_1a652c_DEFINED */

#ifndef TWCTAG__twcanon_1a65de_DEFINED
#define TWCTAG__twcanon_1a65de_DEFINED
struct _twcanon_1a65de {  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:1936 */  /* size 16 */
    int nu1;  /* +0 */
    int pid;  /* +4 */
    long long int pts_adj;  /* +8 */
};  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:1936 */
#endif /* TWCTAG__twcanon_1a65de_DEFINED */

#ifndef TWCTAG__twcanon_1b6c84_DEFINED
#define TWCTAG__twcanon_1b6c84_DEFINED
struct _twcanon_1b6c84 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */  /* size 36 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
#endif /* TWCTAG__twcanon_1b6c84_DEFINED */

#ifndef TWCTAG__twcanon_1b6d4e_DEFINED
#define TWCTAG__twcanon_1b6d4e_DEFINED
struct _twcanon_1b6d4e {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */  /* size 12 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
#endif /* TWCTAG__twcanon_1b6d4e_DEFINED */

#ifndef TWCTAG__twcanon_1b6da5_DEFINED
#define TWCTAG__twcanon_1b6da5_DEFINED
struct _twcanon_1b6da5 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */  /* size 16 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
#endif /* TWCTAG__twcanon_1b6da5_DEFINED */

#ifndef TWCTAG__twcanon_1b6e04_DEFINED
#define TWCTAG__twcanon_1b6e04_DEFINED
struct _twcanon_1b6e04 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */  /* size 32 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
#endif /* TWCTAG__twcanon_1b6e04_DEFINED */

#ifndef TWCTAG__twcanon_1b6e58_DEFINED
#define TWCTAG__twcanon_1b6e58_DEFINED
struct _twcanon_1b6e58 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */  /* size 8 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
#endif /* TWCTAG__twcanon_1b6e58_DEFINED */

#ifndef TWCTAG__twcanon_1b6e90_DEFINED
#define TWCTAG__twcanon_1b6e90_DEFINED
struct _twcanon_1b6e90 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */  /* size 12 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
#endif /* TWCTAG__twcanon_1b6e90_DEFINED */

#ifndef TWCTAG__twcanon_1b717a_DEFINED
#define TWCTAG__twcanon_1b717a_DEFINED
struct _twcanon_1b717a {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_1b717a_DEFINED */

#ifndef TWCTAG__twcanon_1b7316_DEFINED
#define TWCTAG__twcanon_1b7316_DEFINED
struct _twcanon_1b7316 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */  /* size 128 */
    int numFrames;  /* +0 */
    int frameSize;  /* +4 */
    int vidWidth;  /* +8 */
    int vidHeight;  /* +12 */
    int vidOffset;  /* +16 */
    int audOffset;  /* +20 */
    int audChans;  /* +24 */
    volatile int ready[2];  /* +28 */
    TwcVizGstTimestamp timestamp[2];  /* +40 */
    TwcShmQueueMcb frameQMcb;  /* +72 */
    int fastMode;  /* +108 */
    int totVizFrames;  /* +112 */
    int vizConnects;  /* +116 */
    int vizDups;  /* +120 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */
#endif /* TWCTAG__twcanon_1b7316_DEFINED */

#ifndef TWCTAG__twcanon_1b76dd_DEFINED
#define TWCTAG__twcanon_1b76dd_DEFINED
struct _twcanon_1b76dd {  /* ../I2jPipeline/I2jStats.h:43 */  /* size 44 */
    guint32 * ptr[11];  /* +0 */
};  /* ../I2jPipeline/I2jStats.h:43 */
#endif /* TWCTAG__twcanon_1b76dd_DEFINED */

#ifndef TWCTAG__twcanon_1b77a0_DEFINED
#define TWCTAG__twcanon_1b77a0_DEFINED
struct _twcanon_1b77a0 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_1b77a0_DEFINED */

#ifndef TWCTAG__twcanon_1b783e_DEFINED
#define TWCTAG__twcanon_1b783e_DEFINED
struct _twcanon_1b783e {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_1b783e_DEFINED */

#ifndef TWCTAG__twcanon_1b79ac_DEFINED
#define TWCTAG__twcanon_1b79ac_DEFINED
struct _twcanon_1b79ac {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_1b79ac_DEFINED */

#ifndef TWCTAG__twcanon_1b79fe_DEFINED
#define TWCTAG__twcanon_1b79fe_DEFINED
struct _twcanon_1b79fe {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_1b79fe_DEFINED */

#ifndef TWCTAG__twcanon_1b800a_DEFINED
#define TWCTAG__twcanon_1b800a_DEFINED
struct _twcanon_1b800a {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_1b800a_DEFINED */

#ifndef TWCTAG__twcanon_1b805d_DEFINED
#define TWCTAG__twcanon_1b805d_DEFINED
struct _twcanon_1b805d {  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */  /* size 24 */
    TwcA52MetaQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    long long int delayNs;  /* +16 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */
#endif /* TWCTAG__twcanon_1b805d_DEFINED */

#ifndef TWCTAG__twcanon_1b873e_DEFINED
#define TWCTAG__twcanon_1b873e_DEFINED
struct _twcanon_1b873e {  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */  /* size 12 */
    GstElement * aud_frame_queue;  /* +0 */
    GstElement * aud_level;  /* +4 */
    GstElement * aud_niel_enc;  /* +8 */
};  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */
#endif /* TWCTAG__twcanon_1b873e_DEFINED */

#ifndef TWCTAG__twcanon_1b87f8_DEFINED
#define TWCTAG__twcanon_1b87f8_DEFINED
struct _twcanon_1b87f8 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_1b87f8_DEFINED */

#ifndef TWCTAG__twcanon_1b8832_DEFINED
#define TWCTAG__twcanon_1b8832_DEFINED
struct _twcanon_1b8832 {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_1b8832_DEFINED */

#ifndef TWCTAG__twcanon_1b897a_DEFINED
#define TWCTAG__twcanon_1b897a_DEFINED
struct _twcanon_1b897a {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_1b897a_DEFINED */

#ifndef TWCTAG__twcanon_1b8ad5_DEFINED
#define TWCTAG__twcanon_1b8ad5_DEFINED
struct _twcanon_1b8ad5 {  /* ../I2jGstLib/TwcPcr.h:15 */  /* size 64 */
    int trace_level;  /* +0 */
    int pcrPid;  /* +4 */
    GstElement * demux;  /* +8 */
    gboolean sendToDriver;  /* +12 */
    TwcStreamClock * twcStreamClock;  /* +16 */
    HANDLE driver_handle;  /* +20 */
    gint64 skewAccum;  /* +24 */
    gint logCount;  /* +32 */
    gint64 lastPcr;  /* +40 */
    guint32 nCallbacks;  /* +48 */
    guint32 nGoodDriver;  /* +52 */
    gint32 nBadDriver;  /* +56 */
    gint32 skewUs;  /* +60 */
};  /* ../I2jGstLib/TwcPcr.h:15 */
#endif /* TWCTAG__twcanon_1b8ad5_DEFINED */

#ifndef TWCTAG__twcanon_1b8bde_DEFINED
#define TWCTAG__twcanon_1b8bde_DEFINED
struct _twcanon_1b8bde {  /* ../I2jGstLib/TwcTelnet.h:9 */  /* size 44 */
    short int port;  /* +0 */
    int doEcho;  /* +4 */
    void (*HandleCommand)(unsigned char * , char * );  /* +8 */
    void (*ConnectStatus)(unsigned char * , gboolean );  /* +12 */
    unsigned char * clientPtr;  /* +16 */
    SOCKET listenSocket;  /* +20 */
    SOCKET ioSocket;  /* +24 */
    char * lineBuf;  /* +28 */
    int lineIndex;  /* +32 */
    HANDLE telnetThreadHandle;  /* +36 */
    DWORD telnetThreadID;  /* +40 */
};  /* ../I2jGstLib/TwcTelnet.h:9 */
#endif /* TWCTAG__twcanon_1b8bde_DEFINED */

#ifndef TWCTAG__twcanon_1b8eaf_DEFINED
#define TWCTAG__twcanon_1b8eaf_DEFINED
struct _twcanon_1b8eaf {  /* ../I2jGstLib/TwcLog.h:13 */  /* size 32 */
    TwcLog * log;  /* +0 */
    GPrintFunc print_func;  /* +4 */
    int pipe_fds[2];  /* +8 */
    int orig_fd;  /* +16 */
    FILE * orig_file;  /* +20 */
    HANDLE threadHandle;  /* +24 */
    DWORD threadID;  /* +28 */
};  /* ../I2jGstLib/TwcLog.h:13 */
#endif /* TWCTAG__twcanon_1b8eaf_DEFINED */

#ifndef TWCTAG__twcanon_1b9165_DEFINED
#define TWCTAG__twcanon_1b9165_DEFINED
struct _twcanon_1b9165 {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_1b9165_DEFINED */

#ifndef TWCTAG__twcanon_1b98fb_DEFINED
#define TWCTAG__twcanon_1b98fb_DEFINED
struct _twcanon_1b98fb {  /* ../I2jGstLib/TwcTsMpe.h:12 */  /* size 12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};  /* ../I2jGstLib/TwcTsMpe.h:12 */
#endif /* TWCTAG__twcanon_1b98fb_DEFINED */

#ifndef TWCTAG__twcanon_1b9c36_DEFINED
#define TWCTAG__twcanon_1b9c36_DEFINED
struct _twcanon_1b9c36 {  /* ../I2jGstLib/TwcTsEsSrc.h:65 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:65 */
#endif /* TWCTAG__twcanon_1b9c36_DEFINED */

#ifndef TWCTAG__twcanon_1ba14f_DEFINED
#define TWCTAG__twcanon_1ba14f_DEFINED
struct _twcanon_1ba14f {  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */  /* size 20 */
    int tsIx;  /* +0 */
    int pgmKey;  /* +4 */
    int pgmNo;  /* +8 */
    int vidPid;  /* +12 */
    int audPid;  /* +16 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */
#endif /* TWCTAG__twcanon_1ba14f_DEFINED */

#ifndef TWCTAG__twcanon_1ba1c4_DEFINED
#define TWCTAG__twcanon_1ba1c4_DEFINED
struct _twcanon_1ba1c4 {  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */  /* size 64 */
    TwcTsPgmMgr * pgmMgr;  /* +0 */
    TwcTsPgmMgrPgmPrms * pgmPrms;  /* +4 */
    TwcTsPgmMgrTs * ts;  /* +8 */
    GstPad * vidIsPad;  /* +12 */
    GstPad * audIsPad;  /* +16 */
    gboolean isH264;  /* +20 */
    gulong vidProbe;  /* +24 */
    GstPad * vidInPad;  /* +28 */
    GstPad * audInPad;  /* +32 */
    GstElement * vidParser;  /* +36 */
    int vidLinkedPid;  /* +40 */
    int audLinkedPid;  /* +44 */
    int dpiLinkedPid;  /* +48 */
    int vidFrames;  /* +52 */
    int vidFramesLast;  /* +56 */
    int vidFrameRate;  /* +60 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */
#endif /* TWCTAG__twcanon_1ba1c4_DEFINED */

#ifndef TWCTAG__twcanon_1ba331_DEFINED
#define TWCTAG__twcanon_1ba331_DEFINED
struct _twcanon_1ba331 {  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */  /* size 4 */
    TwcTsEsSrc * tsEsSrc;  /* +0 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */
#endif /* TWCTAG__twcanon_1ba331_DEFINED */

#ifndef TWCTAG__twcanon_1ba8b6_DEFINED
#define TWCTAG__twcanon_1ba8b6_DEFINED
struct _twcanon_1ba8b6 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */  /* size 16 */
    GstElement * vid_inp_sel;  /* +0 */
    GstPad * vid_pad;  /* +4 */
    GstElement * aud_inp_sel;  /* +8 */
    GstPad * aud_pad;  /* +12 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */
#endif /* TWCTAG__twcanon_1ba8b6_DEFINED */

#ifndef TWCTAG__twcanon_1ba923_DEFINED
#define TWCTAG__twcanon_1ba923_DEFINED
struct _twcanon_1ba923 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */  /* size 56 */
    int frame_width;  /* +0 */
    int frame_height;  /* +4 */
    int aspectNum;  /* +8 */
    int aspectDen;  /* +12 */
    int decOpts;  /* +16 */
    GstCaps * vid_out_caps;  /* +20 */
    GstCaps * aud_caps;  /* +24 */
    int bcstPgm;  /* +28 */
    int videoScaleOpt;  /* +32 */
    int useVideoBox;  /* +36 */
    int bcstAudio;  /* +40 */
    int downMixOpt;  /* +44 */
    int h264;  /* +48 */
    TwcCcQueue * ccQueue;  /* +52 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */
#endif /* TWCTAG__twcanon_1ba923_DEFINED */

#ifndef TWCTAG__twcanon_1bac0f_DEFINED
#define TWCTAG__twcanon_1bac0f_DEFINED
struct _twcanon_1bac0f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */  /* size 16 */
    int fc;  /* +0 */
    int rqType;  /* +4 */
    int rqId;  /* +8 */
    unsigned char * clientId;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */
#endif /* TWCTAG__twcanon_1bac0f_DEFINED */

#ifndef TWCTAG__twcanon_1bac6f_DEFINED
#define TWCTAG__twcanon_1bac6f_DEFINED
struct _twcanon_1bac6f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */  /* size 28 */
    TwcShmRpcRqBase base;  /* +0 */
    unsigned char timeSource;  /* +16 */
    unsigned char timerOp;  /* +17 */
    unsigned char nu1[2];  /* +18 */
    unsigned int time;  /* +20 */
    unsigned int handle;  /* +24 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */
#endif /* TWCTAG__twcanon_1bac6f_DEFINED */

#ifndef TWCTAG__twcanon_1bacf4_DEFINED
#define TWCTAG__twcanon_1bacf4_DEFINED
struct _twcanon_1bacf4 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */  /* size 32 */
    TwcShmRpcTimerRqInfo tmrBase;  /* +0 */
    unsigned int expTime;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */
#endif /* TWCTAG__twcanon_1bacf4_DEFINED */

#ifndef TWCTAG__twcanon_1bb32f_DEFINED
#define TWCTAG__twcanon_1bb32f_DEFINED
struct _twcanon_1bb32f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */  /* size 12 */
    TwcShmRpcRqLe * free;  /* +0 */
    int rqId;  /* +4 */
    int mallocs;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */
#endif /* TWCTAG__twcanon_1bb32f_DEFINED */

#ifndef TWCTAG__twcanon_1bb382_DEFINED
#define TWCTAG__twcanon_1bb382_DEFINED
struct _twcanon_1bb382 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */  /* size 8 */
    TwcShmRpcLe head;  /* +0 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */
#endif /* TWCTAG__twcanon_1bb382_DEFINED */

#ifndef TWCTAG__twcanon_1bca88_DEFINED
#define TWCTAG__twcanon_1bca88_DEFINED
struct _twcanon_1bca88 {  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */  /* size 8 */
    char * name;  /* +0 */
    int lvl;  /* +4 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */
#endif /* TWCTAG__twcanon_1bca88_DEFINED */

#ifndef TWCTAG__twcanon_1bcacc_DEFINED
#define TWCTAG__twcanon_1bcacc_DEFINED
struct _twcanon_1bcacc {  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */  /* size 12 */
    GMutex * lock;  /* +0 */
    GSList * thread_infos;  /* +4 */
    TwcGstThreadPriOverride * pri_tab;  /* +8 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */
#endif /* TWCTAG__twcanon_1bcacc_DEFINED */

#ifndef TWCTAG__twcanon_1bcc1e_DEFINED
#define TWCTAG__twcanon_1bcc1e_DEFINED
struct _twcanon_1bcc1e {  /* ../I2jPipeline/I2jTimeKeeper.h:15 */  /* size 56 */
    I2JPipeline * pipeline;  /* +0 */
    GstClockTimeDiff latency;  /* +8 */
    gint sim_vitc;  /* +16 */
    gint trace_flags;  /* +20 */
    HANDLE timerThreadHandle;  /* +24 */
    DWORD timerThreadID;  /* +28 */
    guint num_sims;  /* +32 */
    guint num_jumps;  /* +36 */
    gint last_error;  /* +40 */
    gint abs_last_error;  /* +44 */
    gint cur_vitc;  /* +48 */
    gint raw_vitc;  /* +52 */
};  /* ../I2jPipeline/I2jTimeKeeper.h:15 */
#endif /* TWCTAG__twcanon_1bcc1e_DEFINED */

#ifndef TWCTAG__twcanon_1bcd10_DEFINED
#define TWCTAG__twcanon_1bcd10_DEFINED
struct _twcanon_1bcd10 {  /* ../I2jGstLib/TwcPadMonitor.h:21 */  /* size 64 */
    const char * name;  /* +0 */
    int flags;  /* +4 */
    long long int pts_adj;  /* +8 */
    int buffers;  /* +16 */
    int pooled;  /* +20 */
    GstClockTime last_timestamp;  /* +24 */
    GstClockTime latency;  /* +32 */
    int last_buffers;  /* +40 */
    long long int last_refTime;  /* +48 */
    GstBufferPool * last_pool;  /* +56 */
};  /* ../I2jGstLib/TwcPadMonitor.h:21 */
#endif /* TWCTAG__twcanon_1bcd10_DEFINED */

#ifndef TWCTAG__twcanon_1bcde8_DEFINED
#define TWCTAG__twcanon_1bcde8_DEFINED
struct _twcanon_1bcde8 {  /* ../I2jGstLib/TwcPadMonitor.h:51 */  /* size 16 */
    GstBin * bin;  /* +0 */
    int max_mons;  /* +4 */
    GSList * stats_probes;  /* +8 */
    TwcPadMonitor * * padMonitors;  /* +12 */
};  /* ../I2jGstLib/TwcPadMonitor.h:51 */
#endif /* TWCTAG__twcanon_1bcde8_DEFINED */

#ifndef TWCTAG__twcanon_1bce5b_DEFINED
#define TWCTAG__twcanon_1bce5b_DEFINED
struct _twcanon_1bce5b {  /* ../I2jPipeline/I2jHealthMon.h:19 */  /* size 128 */
    long long int ts;  /* +0 */
    long long int tsOs;  /* +8 */
    double memMb;  /* +16 */
    double cpuSecs;  /* +24 */
    int tsInCcErrs;  /* +32 */
    int tsInBufs;  /* +36 */
    int twcDataBits;  /* +40 */
    int twcDataPkts;  /* +44 */
    int vitcMuds;  /* +48 */
    int vitcSims;  /* +52 */
    int vitcJumps;  /* +56 */
    int vidDecFrms;  /* +60 */
    int audDecFrms;  /* +64 */
    int vizFrms;  /* +68 */
    int vidMixerOut;  /* +72 */
    int cirFrms;  /* +76 */
    int cirFrmsOk;  /* +80 */
    int cirSkips;  /* +84 */
    int cirWaits;  /* +88 */
    int cirLates;  /* +92 */
    int cirTooLates;  /* +96 */
    int cirPcrOk;  /* +100 */
    int vidEncFrms;  /* +104 */
    int vidEncFrmsHd;  /* +108 */
    int audEncFrms;  /* +112 */
    int audEncFrmsHd;  /* +116 */
    int tsOutBufs;  /* +120 */
    int udpOutLates;  /* +124 */
};  /* ../I2jPipeline/I2jHealthMon.h:19 */
#endif /* TWCTAG__twcanon_1bce5b_DEFINED */

#ifndef TWCTAG__twcanon_1bd0a6_DEFINED
#define TWCTAG__twcanon_1bd0a6_DEFINED
struct _twcanon_1bd0a6 {  /* ../I2jPipeline/I2jHealthMon.h:59 */  /* size 264 */
    int latestIx;  /* +0 */
    int n;  /* +4 */
    I2jHealthMonSample samples[2];  /* +8 */
};  /* ../I2jPipeline/I2jHealthMon.h:59 */
#endif /* TWCTAG__twcanon_1bd0a6_DEFINED */

#ifndef TWCTAG__twcanon_1bd351_DEFINED
#define TWCTAG__twcanon_1bd351_DEFINED
struct _twcanon_1bd351 {  /* ../I2jPipeline/I2jHealthMon.h:110 */  /* size 760 */
    I2JPipeline * pipeline;  /* +0 */
    unsigned int eventEnableMask;  /* +4 */
    HANDLE timerThreadHandle;  /* +8 */
    DWORD timerThreadID;  /* +12 */
    int numSamples;  /* +16 */
    int latestIx;  /* +20 */
    I2jHealthMonSample samples[2];  /* +24 */
    I2jHealthMonSample data[2];  /* +280 */
    I2jHealthMonSample dataDelta;  /* +536 */
    int numHealthEvents;  /* +664 */
    int numEventsByType[21];  /* +668 */
    int numTsEvents;  /* +752 */
};  /* ../I2jPipeline/I2jHealthMon.h:110 */
#endif /* TWCTAG__twcanon_1bd351_DEFINED */

#ifndef TWCTAG__twcanon_1bd465_DEFINED
#define TWCTAG__twcanon_1bd465_DEFINED
struct _twcanon_1bd465 {  /* ../I2jGstLib/TwcCirrusMon.h:10 */  /* size 60 */
    int samples;  /* +0 */
    int Bypassed;  /* +4 */
    int Frame_count;  /* +8 */
    int Frames_in;  /* +12 */
    int Frames_displayed;  /* +16 */
    int Frame_queue_depth;  /* +20 */
    int Frame_underruns;  /* +24 */
    int Overruns;  /* +28 */
    int Inbound_PCIE_message_count;  /* +32 */
    int Outbound_PCIE_message_count;  /* +36 */
    int PCR_message_count;  /* +40 */
    int DMA_passes;  /* +44 */
    int DMA_min;  /* +48 */
    int DMA_ave;  /* +52 */
    int DMA_max;  /* +56 */
};  /* ../I2jGstLib/TwcCirrusMon.h:10 */
#endif /* TWCTAG__twcanon_1bd465_DEFINED */

#ifndef TWCTAG__twcanon_1bd5e8_DEFINED
#define TWCTAG__twcanon_1bd5e8_DEFINED
struct _twcanon_1bd5e8 {  /* ../I2jGstLib/TwcCirrusMon.h:30 */  /* size 4696 */
    gboolean simulate;  /* +0 */
    guint8 log;  /* +4 */
    TwcCirrusMonStats stats;  /* +8 */
    HANDLE driver_handle;  /* +68 */
    char hb[4096];  /* +72 */
    gboolean got_key;  /* +4168 */
    int val_len;  /* +4172 */
    char key[256];  /* +4176 */
    char val[256];  /* +4432 */
    HANDLE cirrusMonThreadHandle;  /* +4688 */
    DWORD cirrusMonThreadID;  /* +4692 */
};  /* ../I2jGstLib/TwcCirrusMon.h:30 */
#endif /* TWCTAG__twcanon_1bd5e8_DEFINED */

#ifndef TWCTAG__twcanon_1bd6e5_DEFINED
#define TWCTAG__twcanon_1bd6e5_DEFINED
struct _twcanon_1bd6e5 {  /* ../I2jGstLib/TwcGstUtil.h:27 */  /* size 8 */
    GstBin * bin;  /* +0 */
    GData * subs_list;  /* +4 */
};  /* ../I2jGstLib/TwcGstUtil.h:27 */
#endif /* TWCTAG__twcanon_1bd6e5_DEFINED */

#ifndef TWCTAG__twcanon_1bd851_DEFINED
#define TWCTAG__twcanon_1bd851_DEFINED
struct _twcanon_1bd851 {  /* ../I2jGstLib/TwcStarDataBin.h:45 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcStarDataBin.h:45 */
#endif /* TWCTAG__twcanon_1bd851_DEFINED */

#ifndef TWCTAG__twcanon_1bead9_DEFINED
#define TWCTAG__twcanon_1bead9_DEFINED
struct _twcanon_1bead9 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_1bead9_DEFINED */

#ifndef TWCTAG__twcanon_1beb9e_DEFINED
#define TWCTAG__twcanon_1beb9e_DEFINED
struct _twcanon_1beb9e {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_1beb9e_DEFINED */

#ifndef TWCTAG__twcanon_1bec2d_DEFINED
#define TWCTAG__twcanon_1bec2d_DEFINED
struct _twcanon_1bec2d {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_1bec2d_DEFINED */

#ifndef TWCTAG__twcanon_1bf685_DEFINED
#define TWCTAG__twcanon_1bf685_DEFINED
struct _twcanon_1bf685 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */  /* size 32 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
#endif /* TWCTAG__twcanon_1bf685_DEFINED */

#ifndef TWCTAG__twcanon_1c38e2_DEFINED
#define TWCTAG__twcanon_1c38e2_DEFINED
struct _twcanon_1c38e2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */  /* size 36 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
#endif /* TWCTAG__twcanon_1c38e2_DEFINED */

#ifndef TWCTAG__twcanon_1c39ac_DEFINED
#define TWCTAG__twcanon_1c39ac_DEFINED
struct _twcanon_1c39ac {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */  /* size 12 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
#endif /* TWCTAG__twcanon_1c39ac_DEFINED */

#ifndef TWCTAG__twcanon_1c3a03_DEFINED
#define TWCTAG__twcanon_1c3a03_DEFINED
struct _twcanon_1c3a03 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */  /* size 16 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
#endif /* TWCTAG__twcanon_1c3a03_DEFINED */

#ifndef TWCTAG__twcanon_1c3a62_DEFINED
#define TWCTAG__twcanon_1c3a62_DEFINED
struct _twcanon_1c3a62 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */  /* size 32 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
#endif /* TWCTAG__twcanon_1c3a62_DEFINED */

#ifndef TWCTAG__twcanon_1c3ab6_DEFINED
#define TWCTAG__twcanon_1c3ab6_DEFINED
struct _twcanon_1c3ab6 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */  /* size 8 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
#endif /* TWCTAG__twcanon_1c3ab6_DEFINED */

#ifndef TWCTAG__twcanon_1c3aee_DEFINED
#define TWCTAG__twcanon_1c3aee_DEFINED
struct _twcanon_1c3aee {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */  /* size 12 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
#endif /* TWCTAG__twcanon_1c3aee_DEFINED */

#ifndef TWCTAG__twcanon_1c3dd0_DEFINED
#define TWCTAG__twcanon_1c3dd0_DEFINED
struct _twcanon_1c3dd0 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_1c3dd0_DEFINED */

#ifndef TWCTAG__twcanon_1c3e1e_DEFINED
#define TWCTAG__twcanon_1c3e1e_DEFINED
struct _twcanon_1c3e1e {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */  /* size 128 */
    int numFrames;  /* +0 */
    int frameSize;  /* +4 */
    int vidWidth;  /* +8 */
    int vidHeight;  /* +12 */
    int vidOffset;  /* +16 */
    int audOffset;  /* +20 */
    int audChans;  /* +24 */
    volatile int ready[2];  /* +28 */
    TwcVizGstTimestamp timestamp[2];  /* +40 */
    TwcShmQueueMcb frameQMcb;  /* +72 */
    int fastMode;  /* +108 */
    int totVizFrames;  /* +112 */
    int vizConnects;  /* +116 */
    int vizDups;  /* +120 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */
#endif /* TWCTAG__twcanon_1c3e1e_DEFINED */

#ifndef TWCTAG__twcanon_1c40b9_DEFINED
#define TWCTAG__twcanon_1c40b9_DEFINED
struct _twcanon_1c40b9 {  /* ../I2jPipeline/I2jStats.h:43 */  /* size 44 */
    guint32 * ptr[11];  /* +0 */
};  /* ../I2jPipeline/I2jStats.h:43 */
#endif /* TWCTAG__twcanon_1c40b9_DEFINED */

#ifndef TWCTAG__twcanon_1c417c_DEFINED
#define TWCTAG__twcanon_1c417c_DEFINED
struct _twcanon_1c417c {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_1c417c_DEFINED */

#ifndef TWCTAG__twcanon_1c421a_DEFINED
#define TWCTAG__twcanon_1c421a_DEFINED
struct _twcanon_1c421a {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_1c421a_DEFINED */

#ifndef TWCTAG__twcanon_1c4388_DEFINED
#define TWCTAG__twcanon_1c4388_DEFINED
struct _twcanon_1c4388 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_1c4388_DEFINED */

#ifndef TWCTAG__twcanon_1c43da_DEFINED
#define TWCTAG__twcanon_1c43da_DEFINED
struct _twcanon_1c43da {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_1c43da_DEFINED */

#ifndef TWCTAG__twcanon_1c49e6_DEFINED
#define TWCTAG__twcanon_1c49e6_DEFINED
struct _twcanon_1c49e6 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_1c49e6_DEFINED */

#ifndef TWCTAG__twcanon_1c4a39_DEFINED
#define TWCTAG__twcanon_1c4a39_DEFINED
struct _twcanon_1c4a39 {  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */  /* size 24 */
    TwcA52MetaQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    long long int delayNs;  /* +16 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */
#endif /* TWCTAG__twcanon_1c4a39_DEFINED */

#ifndef TWCTAG__twcanon_1c5093_DEFINED
#define TWCTAG__twcanon_1c5093_DEFINED
struct _twcanon_1c5093 {  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */  /* size 12 */
    GstElement * aud_frame_queue;  /* +0 */
    GstElement * aud_level;  /* +4 */
    GstElement * aud_niel_enc;  /* +8 */
};  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */
#endif /* TWCTAG__twcanon_1c5093_DEFINED */

#ifndef TWCTAG__twcanon_1c512c_DEFINED
#define TWCTAG__twcanon_1c512c_DEFINED
struct _twcanon_1c512c {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_1c512c_DEFINED */

#ifndef TWCTAG__twcanon_1c5274_DEFINED
#define TWCTAG__twcanon_1c5274_DEFINED
struct _twcanon_1c5274 {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_1c5274_DEFINED */

#ifndef TWCTAG__twcanon_1c53cf_DEFINED
#define TWCTAG__twcanon_1c53cf_DEFINED
struct _twcanon_1c53cf {  /* ../I2jGstLib/TwcPcr.h:15 */  /* size 64 */
    int trace_level;  /* +0 */
    int pcrPid;  /* +4 */
    GstElement * demux;  /* +8 */
    gboolean sendToDriver;  /* +12 */
    TwcStreamClock * twcStreamClock;  /* +16 */
    HANDLE driver_handle;  /* +20 */
    gint64 skewAccum;  /* +24 */
    gint logCount;  /* +32 */
    gint64 lastPcr;  /* +40 */
    guint32 nCallbacks;  /* +48 */
    guint32 nGoodDriver;  /* +52 */
    gint32 nBadDriver;  /* +56 */
    gint32 skewUs;  /* +60 */
};  /* ../I2jGstLib/TwcPcr.h:15 */
#endif /* TWCTAG__twcanon_1c53cf_DEFINED */

#ifndef TWCTAG__twcanon_1c54d8_DEFINED
#define TWCTAG__twcanon_1c54d8_DEFINED
struct _twcanon_1c54d8 {  /* ../I2jGstLib/TwcTelnet.h:9 */  /* size 44 */
    short int port;  /* +0 */
    int doEcho;  /* +4 */
    void (*HandleCommand)(unsigned char * , char * );  /* +8 */
    void (*ConnectStatus)(unsigned char * , gboolean );  /* +12 */
    unsigned char * clientPtr;  /* +16 */
    SOCKET listenSocket;  /* +20 */
    SOCKET ioSocket;  /* +24 */
    char * lineBuf;  /* +28 */
    int lineIndex;  /* +32 */
    HANDLE telnetThreadHandle;  /* +36 */
    DWORD telnetThreadID;  /* +40 */
};  /* ../I2jGstLib/TwcTelnet.h:9 */
#endif /* TWCTAG__twcanon_1c54d8_DEFINED */

#ifndef TWCTAG__twcanon_1c57a9_DEFINED
#define TWCTAG__twcanon_1c57a9_DEFINED
struct _twcanon_1c57a9 {  /* ../I2jGstLib/TwcLog.h:13 */  /* size 32 */
    TwcLog * log;  /* +0 */
    GPrintFunc print_func;  /* +4 */
    int pipe_fds[2];  /* +8 */
    int orig_fd;  /* +16 */
    FILE * orig_file;  /* +20 */
    HANDLE threadHandle;  /* +24 */
    DWORD threadID;  /* +28 */
};  /* ../I2jGstLib/TwcLog.h:13 */
#endif /* TWCTAG__twcanon_1c57a9_DEFINED */

#ifndef TWCTAG__twcanon_1c5a5f_DEFINED
#define TWCTAG__twcanon_1c5a5f_DEFINED
struct _twcanon_1c5a5f {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_1c5a5f_DEFINED */

#ifndef TWCTAG__twcanon_1c61f5_DEFINED
#define TWCTAG__twcanon_1c61f5_DEFINED
struct _twcanon_1c61f5 {  /* ../I2jGstLib/TwcTsMpe.h:12 */  /* size 12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};  /* ../I2jGstLib/TwcTsMpe.h:12 */
#endif /* TWCTAG__twcanon_1c61f5_DEFINED */

#ifndef TWCTAG__twcanon_1c6530_DEFINED
#define TWCTAG__twcanon_1c6530_DEFINED
struct _twcanon_1c6530 {  /* ../I2jGstLib/TwcTsEsSrc.h:65 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:65 */
#endif /* TWCTAG__twcanon_1c6530_DEFINED */

#ifndef TWCTAG__twcanon_1c6a49_DEFINED
#define TWCTAG__twcanon_1c6a49_DEFINED
struct _twcanon_1c6a49 {  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */  /* size 20 */
    int tsIx;  /* +0 */
    int pgmKey;  /* +4 */
    int pgmNo;  /* +8 */
    int vidPid;  /* +12 */
    int audPid;  /* +16 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */
#endif /* TWCTAG__twcanon_1c6a49_DEFINED */

#ifndef TWCTAG__twcanon_1c6abe_DEFINED
#define TWCTAG__twcanon_1c6abe_DEFINED
struct _twcanon_1c6abe {  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */  /* size 64 */
    TwcTsPgmMgr * pgmMgr;  /* +0 */
    TwcTsPgmMgrPgmPrms * pgmPrms;  /* +4 */
    TwcTsPgmMgrTs * ts;  /* +8 */
    GstPad * vidIsPad;  /* +12 */
    GstPad * audIsPad;  /* +16 */
    gboolean isH264;  /* +20 */
    gulong vidProbe;  /* +24 */
    GstPad * vidInPad;  /* +28 */
    GstPad * audInPad;  /* +32 */
    GstElement * vidParser;  /* +36 */
    int vidLinkedPid;  /* +40 */
    int audLinkedPid;  /* +44 */
    int dpiLinkedPid;  /* +48 */
    int vidFrames;  /* +52 */
    int vidFramesLast;  /* +56 */
    int vidFrameRate;  /* +60 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */
#endif /* TWCTAG__twcanon_1c6abe_DEFINED */

#ifndef TWCTAG__twcanon_1c6c2b_DEFINED
#define TWCTAG__twcanon_1c6c2b_DEFINED
struct _twcanon_1c6c2b {  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */  /* size 4 */
    TwcTsEsSrc * tsEsSrc;  /* +0 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */
#endif /* TWCTAG__twcanon_1c6c2b_DEFINED */

#ifndef TWCTAG__twcanon_1c720c_DEFINED
#define TWCTAG__twcanon_1c720c_DEFINED
struct _twcanon_1c720c {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */  /* size 16 */
    GstElement * vid_inp_sel;  /* +0 */
    GstPad * vid_pad;  /* +4 */
    GstElement * aud_inp_sel;  /* +8 */
    GstPad * aud_pad;  /* +12 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */
#endif /* TWCTAG__twcanon_1c720c_DEFINED */

#ifndef TWCTAG__twcanon_1c7279_DEFINED
#define TWCTAG__twcanon_1c7279_DEFINED
struct _twcanon_1c7279 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */  /* size 56 */
    int frame_width;  /* +0 */
    int frame_height;  /* +4 */
    int aspectNum;  /* +8 */
    int aspectDen;  /* +12 */
    int decOpts;  /* +16 */
    GstCaps * vid_out_caps;  /* +20 */
    GstCaps * aud_caps;  /* +24 */
    int bcstPgm;  /* +28 */
    int videoScaleOpt;  /* +32 */
    int useVideoBox;  /* +36 */
    int bcstAudio;  /* +40 */
    int downMixOpt;  /* +44 */
    int h264;  /* +48 */
    TwcCcQueue * ccQueue;  /* +52 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */
#endif /* TWCTAG__twcanon_1c7279_DEFINED */

#ifndef TWCTAG__twcanon_1c7651_DEFINED
#define TWCTAG__twcanon_1c7651_DEFINED
struct _twcanon_1c7651 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */  /* size 16 */
    int fc;  /* +0 */
    int rqType;  /* +4 */
    int rqId;  /* +8 */
    unsigned char * clientId;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */
#endif /* TWCTAG__twcanon_1c7651_DEFINED */

#ifndef TWCTAG__twcanon_1c7722_DEFINED
#define TWCTAG__twcanon_1c7722_DEFINED
struct _twcanon_1c7722 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */  /* size 28 */
    TwcShmRpcRqBase base;  /* +0 */
    unsigned char timeSource;  /* +16 */
    unsigned char timerOp;  /* +17 */
    unsigned char nu1[2];  /* +18 */
    unsigned int time;  /* +20 */
    unsigned int handle;  /* +24 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */
#endif /* TWCTAG__twcanon_1c7722_DEFINED */

#ifndef TWCTAG__twcanon_1c77a7_DEFINED
#define TWCTAG__twcanon_1c77a7_DEFINED
struct _twcanon_1c77a7 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */  /* size 32 */
    TwcShmRpcTimerRqInfo tmrBase;  /* +0 */
    unsigned int expTime;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */
#endif /* TWCTAG__twcanon_1c77a7_DEFINED */

#ifndef TWCTAG__twcanon_1c7de2_DEFINED
#define TWCTAG__twcanon_1c7de2_DEFINED
struct _twcanon_1c7de2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */  /* size 12 */
    TwcShmRpcRqLe * free;  /* +0 */
    int rqId;  /* +4 */
    int mallocs;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */
#endif /* TWCTAG__twcanon_1c7de2_DEFINED */

#ifndef TWCTAG__twcanon_1c7e35_DEFINED
#define TWCTAG__twcanon_1c7e35_DEFINED
struct _twcanon_1c7e35 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */  /* size 8 */
    TwcShmRpcLe head;  /* +0 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */
#endif /* TWCTAG__twcanon_1c7e35_DEFINED */

#ifndef TWCTAG__twcanon_1c953b_DEFINED
#define TWCTAG__twcanon_1c953b_DEFINED
struct _twcanon_1c953b {  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */  /* size 8 */
    char * name;  /* +0 */
    int lvl;  /* +4 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */
#endif /* TWCTAG__twcanon_1c953b_DEFINED */

#ifndef TWCTAG__twcanon_1c957f_DEFINED
#define TWCTAG__twcanon_1c957f_DEFINED
struct _twcanon_1c957f {  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */  /* size 12 */
    GMutex * lock;  /* +0 */
    GSList * thread_infos;  /* +4 */
    TwcGstThreadPriOverride * pri_tab;  /* +8 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */
#endif /* TWCTAG__twcanon_1c957f_DEFINED */

#ifndef TWCTAG__twcanon_1c96d1_DEFINED
#define TWCTAG__twcanon_1c96d1_DEFINED
struct _twcanon_1c96d1 {  /* ../I2jPipeline/I2jTimeKeeper.h:15 */  /* size 56 */
    I2JPipeline * pipeline;  /* +0 */
    GstClockTimeDiff latency;  /* +8 */
    gint sim_vitc;  /* +16 */
    gint trace_flags;  /* +20 */
    HANDLE timerThreadHandle;  /* +24 */
    DWORD timerThreadID;  /* +28 */
    guint num_sims;  /* +32 */
    guint num_jumps;  /* +36 */
    gint last_error;  /* +40 */
    gint abs_last_error;  /* +44 */
    gint cur_vitc;  /* +48 */
    gint raw_vitc;  /* +52 */
};  /* ../I2jPipeline/I2jTimeKeeper.h:15 */
#endif /* TWCTAG__twcanon_1c96d1_DEFINED */

#ifndef TWCTAG__twcanon_1c97c3_DEFINED
#define TWCTAG__twcanon_1c97c3_DEFINED
struct _twcanon_1c97c3 {  /* ../I2jGstLib/TwcPadMonitor.h:21 */  /* size 64 */
    const char * name;  /* +0 */
    int flags;  /* +4 */
    long long int pts_adj;  /* +8 */
    int buffers;  /* +16 */
    int pooled;  /* +20 */
    GstClockTime last_timestamp;  /* +24 */
    GstClockTime latency;  /* +32 */
    int last_buffers;  /* +40 */
    long long int last_refTime;  /* +48 */
    GstBufferPool * last_pool;  /* +56 */
};  /* ../I2jGstLib/TwcPadMonitor.h:21 */
#endif /* TWCTAG__twcanon_1c97c3_DEFINED */

#ifndef TWCTAG__twcanon_1c989b_DEFINED
#define TWCTAG__twcanon_1c989b_DEFINED
struct _twcanon_1c989b {  /* ../I2jGstLib/TwcPadMonitor.h:51 */  /* size 16 */
    GstBin * bin;  /* +0 */
    int max_mons;  /* +4 */
    GSList * stats_probes;  /* +8 */
    TwcPadMonitor * * padMonitors;  /* +12 */
};  /* ../I2jGstLib/TwcPadMonitor.h:51 */
#endif /* TWCTAG__twcanon_1c989b_DEFINED */

#ifndef TWCTAG__twcanon_1c990e_DEFINED
#define TWCTAG__twcanon_1c990e_DEFINED
struct _twcanon_1c990e {  /* ../I2jPipeline/I2jHealthMon.h:19 */  /* size 128 */
    long long int ts;  /* +0 */
    long long int tsOs;  /* +8 */
    double memMb;  /* +16 */
    double cpuSecs;  /* +24 */
    int tsInCcErrs;  /* +32 */
    int tsInBufs;  /* +36 */
    int twcDataBits;  /* +40 */
    int twcDataPkts;  /* +44 */
    int vitcMuds;  /* +48 */
    int vitcSims;  /* +52 */
    int vitcJumps;  /* +56 */
    int vidDecFrms;  /* +60 */
    int audDecFrms;  /* +64 */
    int vizFrms;  /* +68 */
    int vidMixerOut;  /* +72 */
    int cirFrms;  /* +76 */
    int cirFrmsOk;  /* +80 */
    int cirSkips;  /* +84 */
    int cirWaits;  /* +88 */
    int cirLates;  /* +92 */
    int cirTooLates;  /* +96 */
    int cirPcrOk;  /* +100 */
    int vidEncFrms;  /* +104 */
    int vidEncFrmsHd;  /* +108 */
    int audEncFrms;  /* +112 */
    int audEncFrmsHd;  /* +116 */
    int tsOutBufs;  /* +120 */
    int udpOutLates;  /* +124 */
};  /* ../I2jPipeline/I2jHealthMon.h:19 */
#endif /* TWCTAG__twcanon_1c990e_DEFINED */

#ifndef TWCTAG__twcanon_1c9b59_DEFINED
#define TWCTAG__twcanon_1c9b59_DEFINED
struct _twcanon_1c9b59 {  /* ../I2jPipeline/I2jHealthMon.h:59 */  /* size 264 */
    int latestIx;  /* +0 */
    int n;  /* +4 */
    I2jHealthMonSample samples[2];  /* +8 */
};  /* ../I2jPipeline/I2jHealthMon.h:59 */
#endif /* TWCTAG__twcanon_1c9b59_DEFINED */

#ifndef TWCTAG__twcanon_1c9bb6_DEFINED
#define TWCTAG__twcanon_1c9bb6_DEFINED
struct _twcanon_1c9bb6 {  /* ../I2jPipeline/I2jHealthMon.h:110 */  /* size 760 */
    I2JPipeline * pipeline;  /* +0 */
    unsigned int eventEnableMask;  /* +4 */
    HANDLE timerThreadHandle;  /* +8 */
    DWORD timerThreadID;  /* +12 */
    int numSamples;  /* +16 */
    int latestIx;  /* +20 */
    I2jHealthMonSample samples[2];  /* +24 */
    I2jHealthMonSample data[2];  /* +280 */
    I2jHealthMonSample dataDelta;  /* +536 */
    int numHealthEvents;  /* +664 */
    int numEventsByType[21];  /* +668 */
    int numTsEvents;  /* +752 */
};  /* ../I2jPipeline/I2jHealthMon.h:110 */
#endif /* TWCTAG__twcanon_1c9bb6_DEFINED */

#ifndef TWCTAG__twcanon_1c9cca_DEFINED
#define TWCTAG__twcanon_1c9cca_DEFINED
struct _twcanon_1c9cca {  /* ../I2jGstLib/TwcCirrusMon.h:10 */  /* size 60 */
    int samples;  /* +0 */
    int Bypassed;  /* +4 */
    int Frame_count;  /* +8 */
    int Frames_in;  /* +12 */
    int Frames_displayed;  /* +16 */
    int Frame_queue_depth;  /* +20 */
    int Frame_underruns;  /* +24 */
    int Overruns;  /* +28 */
    int Inbound_PCIE_message_count;  /* +32 */
    int Outbound_PCIE_message_count;  /* +36 */
    int PCR_message_count;  /* +40 */
    int DMA_passes;  /* +44 */
    int DMA_min;  /* +48 */
    int DMA_ave;  /* +52 */
    int DMA_max;  /* +56 */
};  /* ../I2jGstLib/TwcCirrusMon.h:10 */
#endif /* TWCTAG__twcanon_1c9cca_DEFINED */

#ifndef TWCTAG__twcanon_1c9e4d_DEFINED
#define TWCTAG__twcanon_1c9e4d_DEFINED
struct _twcanon_1c9e4d {  /* ../I2jGstLib/TwcCirrusMon.h:30 */  /* size 4696 */
    gboolean simulate;  /* +0 */
    guint8 log;  /* +4 */
    TwcCirrusMonStats stats;  /* +8 */
    HANDLE driver_handle;  /* +68 */
    char hb[4096];  /* +72 */
    gboolean got_key;  /* +4168 */
    int val_len;  /* +4172 */
    char key[256];  /* +4176 */
    char val[256];  /* +4432 */
    HANDLE cirrusMonThreadHandle;  /* +4688 */
    DWORD cirrusMonThreadID;  /* +4692 */
};  /* ../I2jGstLib/TwcCirrusMon.h:30 */
#endif /* TWCTAG__twcanon_1c9e4d_DEFINED */

#ifndef TWCTAG__twcanon_1c9f4a_DEFINED
#define TWCTAG__twcanon_1c9f4a_DEFINED
struct _twcanon_1c9f4a {  /* ../I2jGstLib/TwcGstUtil.h:27 */  /* size 8 */
    GstBin * bin;  /* +0 */
    GData * subs_list;  /* +4 */
};  /* ../I2jGstLib/TwcGstUtil.h:27 */
#endif /* TWCTAG__twcanon_1c9f4a_DEFINED */

#ifndef TWCTAG__twcanon_1ca0b6_DEFINED
#define TWCTAG__twcanon_1ca0b6_DEFINED
struct _twcanon_1ca0b6 {  /* ../I2jGstLib/TwcStarDataBin.h:45 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcStarDataBin.h:45 */
#endif /* TWCTAG__twcanon_1ca0b6_DEFINED */

#ifndef TWCTAG__twcanon_1cb33e_DEFINED
#define TWCTAG__twcanon_1cb33e_DEFINED
struct _twcanon_1cb33e {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_1cb33e_DEFINED */

#ifndef TWCTAG__twcanon_1cb403_DEFINED
#define TWCTAG__twcanon_1cb403_DEFINED
struct _twcanon_1cb403 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_1cb403_DEFINED */

#ifndef TWCTAG__twcanon_1cb492_DEFINED
#define TWCTAG__twcanon_1cb492_DEFINED
struct _twcanon_1cb492 {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_1cb492_DEFINED */

#ifndef TWCTAG__twcanon_1cbeea_DEFINED
#define TWCTAG__twcanon_1cbeea_DEFINED
struct _twcanon_1cbeea {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */  /* size 32 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
#endif /* TWCTAG__twcanon_1cbeea_DEFINED */

#ifndef TWCTAG__twcanon_1d0733_DEFINED
#define TWCTAG__twcanon_1d0733_DEFINED
struct _twcanon_1d0733 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */  /* size 36 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
#endif /* TWCTAG__twcanon_1d0733_DEFINED */

#ifndef TWCTAG__twcanon_1d07fd_DEFINED
#define TWCTAG__twcanon_1d07fd_DEFINED
struct _twcanon_1d07fd {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */  /* size 12 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
#endif /* TWCTAG__twcanon_1d07fd_DEFINED */

#ifndef TWCTAG__twcanon_1d0854_DEFINED
#define TWCTAG__twcanon_1d0854_DEFINED
struct _twcanon_1d0854 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */  /* size 16 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
#endif /* TWCTAG__twcanon_1d0854_DEFINED */

#ifndef TWCTAG__twcanon_1d08b3_DEFINED
#define TWCTAG__twcanon_1d08b3_DEFINED
struct _twcanon_1d08b3 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */  /* size 32 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
#endif /* TWCTAG__twcanon_1d08b3_DEFINED */

#ifndef TWCTAG__twcanon_1d0907_DEFINED
#define TWCTAG__twcanon_1d0907_DEFINED
struct _twcanon_1d0907 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */  /* size 8 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
#endif /* TWCTAG__twcanon_1d0907_DEFINED */

#ifndef TWCTAG__twcanon_1d093f_DEFINED
#define TWCTAG__twcanon_1d093f_DEFINED
struct _twcanon_1d093f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */  /* size 12 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
#endif /* TWCTAG__twcanon_1d093f_DEFINED */

#ifndef TWCTAG__twcanon_1d0c29_DEFINED
#define TWCTAG__twcanon_1d0c29_DEFINED
struct _twcanon_1d0c29 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_1d0c29_DEFINED */

#ifndef TWCTAG__twcanon_1d0c77_DEFINED
#define TWCTAG__twcanon_1d0c77_DEFINED
struct _twcanon_1d0c77 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */  /* size 128 */
    int numFrames;  /* +0 */
    int frameSize;  /* +4 */
    int vidWidth;  /* +8 */
    int vidHeight;  /* +12 */
    int vidOffset;  /* +16 */
    int audOffset;  /* +20 */
    int audChans;  /* +24 */
    volatile int ready[2];  /* +28 */
    TwcVizGstTimestamp timestamp[2];  /* +40 */
    TwcShmQueueMcb frameQMcb;  /* +72 */
    int fastMode;  /* +108 */
    int totVizFrames;  /* +112 */
    int vizConnects;  /* +116 */
    int vizDups;  /* +120 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */
#endif /* TWCTAG__twcanon_1d0c77_DEFINED */

#ifndef TWCTAG__twcanon_1d0fd5_DEFINED
#define TWCTAG__twcanon_1d0fd5_DEFINED
struct _twcanon_1d0fd5 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_1d0fd5_DEFINED */

#ifndef TWCTAG__twcanon_1d1073_DEFINED
#define TWCTAG__twcanon_1d1073_DEFINED
struct _twcanon_1d1073 {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_1d1073_DEFINED */

#ifndef TWCTAG__twcanon_1d11e1_DEFINED
#define TWCTAG__twcanon_1d11e1_DEFINED
struct _twcanon_1d11e1 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_1d11e1_DEFINED */

#ifndef TWCTAG__twcanon_1d1233_DEFINED
#define TWCTAG__twcanon_1d1233_DEFINED
struct _twcanon_1d1233 {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_1d1233_DEFINED */

#ifndef TWCTAG__twcanon_1d183f_DEFINED
#define TWCTAG__twcanon_1d183f_DEFINED
struct _twcanon_1d183f {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_1d183f_DEFINED */

#ifndef TWCTAG__twcanon_1d1892_DEFINED
#define TWCTAG__twcanon_1d1892_DEFINED
struct _twcanon_1d1892 {  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */  /* size 24 */
    TwcA52MetaQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    long long int delayNs;  /* +16 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */
#endif /* TWCTAG__twcanon_1d1892_DEFINED */

#ifndef TWCTAG__twcanon_1d1eec_DEFINED
#define TWCTAG__twcanon_1d1eec_DEFINED
struct _twcanon_1d1eec {  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */  /* size 12 */
    GstElement * aud_frame_queue;  /* +0 */
    GstElement * aud_level;  /* +4 */
    GstElement * aud_niel_enc;  /* +8 */
};  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */
#endif /* TWCTAG__twcanon_1d1eec_DEFINED */

#ifndef TWCTAG__twcanon_1d1f4b_DEFINED
#define TWCTAG__twcanon_1d1f4b_DEFINED
struct _twcanon_1d1f4b {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_1d1f4b_DEFINED */

#ifndef TWCTAG__twcanon_1d1f85_DEFINED
#define TWCTAG__twcanon_1d1f85_DEFINED
struct _twcanon_1d1f85 {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_1d1f85_DEFINED */

#ifndef TWCTAG__twcanon_1d20cd_DEFINED
#define TWCTAG__twcanon_1d20cd_DEFINED
struct _twcanon_1d20cd {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_1d20cd_DEFINED */

#ifndef TWCTAG__twcanon_1d2228_DEFINED
#define TWCTAG__twcanon_1d2228_DEFINED
struct _twcanon_1d2228 {  /* ../I2jGstLib/TwcPcr.h:15 */  /* size 64 */
    int trace_level;  /* +0 */
    int pcrPid;  /* +4 */
    GstElement * demux;  /* +8 */
    gboolean sendToDriver;  /* +12 */
    TwcStreamClock * twcStreamClock;  /* +16 */
    HANDLE driver_handle;  /* +20 */
    gint64 skewAccum;  /* +24 */
    gint logCount;  /* +32 */
    gint64 lastPcr;  /* +40 */
    guint32 nCallbacks;  /* +48 */
    guint32 nGoodDriver;  /* +52 */
    gint32 nBadDriver;  /* +56 */
    gint32 skewUs;  /* +60 */
};  /* ../I2jGstLib/TwcPcr.h:15 */
#endif /* TWCTAG__twcanon_1d2228_DEFINED */

#ifndef TWCTAG__twcanon_1d2331_DEFINED
#define TWCTAG__twcanon_1d2331_DEFINED
struct _twcanon_1d2331 {  /* ../I2jGstLib/TwcTelnet.h:9 */  /* size 44 */
    short int port;  /* +0 */
    int doEcho;  /* +4 */
    void (*HandleCommand)(unsigned char * , char * );  /* +8 */
    void (*ConnectStatus)(unsigned char * , gboolean );  /* +12 */
    unsigned char * clientPtr;  /* +16 */
    SOCKET listenSocket;  /* +20 */
    SOCKET ioSocket;  /* +24 */
    char * lineBuf;  /* +28 */
    int lineIndex;  /* +32 */
    HANDLE telnetThreadHandle;  /* +36 */
    DWORD telnetThreadID;  /* +40 */
};  /* ../I2jGstLib/TwcTelnet.h:9 */
#endif /* TWCTAG__twcanon_1d2331_DEFINED */

#ifndef TWCTAG__twcanon_1d2602_DEFINED
#define TWCTAG__twcanon_1d2602_DEFINED
struct _twcanon_1d2602 {  /* ../I2jGstLib/TwcLog.h:13 */  /* size 32 */
    TwcLog * log;  /* +0 */
    GPrintFunc print_func;  /* +4 */
    int pipe_fds[2];  /* +8 */
    int orig_fd;  /* +16 */
    FILE * orig_file;  /* +20 */
    HANDLE threadHandle;  /* +24 */
    DWORD threadID;  /* +28 */
};  /* ../I2jGstLib/TwcLog.h:13 */
#endif /* TWCTAG__twcanon_1d2602_DEFINED */

#ifndef TWCTAG__twcanon_1d28b8_DEFINED
#define TWCTAG__twcanon_1d28b8_DEFINED
struct _twcanon_1d28b8 {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_1d28b8_DEFINED */

#ifndef TWCTAG__twcanon_1d304e_DEFINED
#define TWCTAG__twcanon_1d304e_DEFINED
struct _twcanon_1d304e {  /* ../I2jGstLib/TwcTsMpe.h:12 */  /* size 12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};  /* ../I2jGstLib/TwcTsMpe.h:12 */
#endif /* TWCTAG__twcanon_1d304e_DEFINED */

#ifndef TWCTAG__twcanon_1d3389_DEFINED
#define TWCTAG__twcanon_1d3389_DEFINED
struct _twcanon_1d3389 {  /* ../I2jGstLib/TwcTsEsSrc.h:65 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:65 */
#endif /* TWCTAG__twcanon_1d3389_DEFINED */

#ifndef TWCTAG__twcanon_1d38a2_DEFINED
#define TWCTAG__twcanon_1d38a2_DEFINED
struct _twcanon_1d38a2 {  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */  /* size 20 */
    int tsIx;  /* +0 */
    int pgmKey;  /* +4 */
    int pgmNo;  /* +8 */
    int vidPid;  /* +12 */
    int audPid;  /* +16 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */
#endif /* TWCTAG__twcanon_1d38a2_DEFINED */

#ifndef TWCTAG__twcanon_1d3917_DEFINED
#define TWCTAG__twcanon_1d3917_DEFINED
struct _twcanon_1d3917 {  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */  /* size 64 */
    TwcTsPgmMgr * pgmMgr;  /* +0 */
    TwcTsPgmMgrPgmPrms * pgmPrms;  /* +4 */
    TwcTsPgmMgrTs * ts;  /* +8 */
    GstPad * vidIsPad;  /* +12 */
    GstPad * audIsPad;  /* +16 */
    gboolean isH264;  /* +20 */
    gulong vidProbe;  /* +24 */
    GstPad * vidInPad;  /* +28 */
    GstPad * audInPad;  /* +32 */
    GstElement * vidParser;  /* +36 */
    int vidLinkedPid;  /* +40 */
    int audLinkedPid;  /* +44 */
    int dpiLinkedPid;  /* +48 */
    int vidFrames;  /* +52 */
    int vidFramesLast;  /* +56 */
    int vidFrameRate;  /* +60 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */
#endif /* TWCTAG__twcanon_1d3917_DEFINED */

#ifndef TWCTAG__twcanon_1d4009_DEFINED
#define TWCTAG__twcanon_1d4009_DEFINED
struct _twcanon_1d4009 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */  /* size 16 */
    GstElement * vid_inp_sel;  /* +0 */
    GstPad * vid_pad;  /* +4 */
    GstElement * aud_inp_sel;  /* +8 */
    GstPad * aud_pad;  /* +12 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */
#endif /* TWCTAG__twcanon_1d4009_DEFINED */

#ifndef TWCTAG__twcanon_1d4076_DEFINED
#define TWCTAG__twcanon_1d4076_DEFINED
struct _twcanon_1d4076 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */  /* size 56 */
    int frame_width;  /* +0 */
    int frame_height;  /* +4 */
    int aspectNum;  /* +8 */
    int aspectDen;  /* +12 */
    int decOpts;  /* +16 */
    GstCaps * vid_out_caps;  /* +20 */
    GstCaps * aud_caps;  /* +24 */
    int bcstPgm;  /* +28 */
    int videoScaleOpt;  /* +32 */
    int useVideoBox;  /* +36 */
    int bcstAudio;  /* +40 */
    int downMixOpt;  /* +44 */
    int h264;  /* +48 */
    TwcCcQueue * ccQueue;  /* +52 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */
#endif /* TWCTAG__twcanon_1d4076_DEFINED */

#ifndef TWCTAG__twcanon_1d4362_DEFINED
#define TWCTAG__twcanon_1d4362_DEFINED
struct _twcanon_1d4362 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */  /* size 16 */
    int fc;  /* +0 */
    int rqType;  /* +4 */
    int rqId;  /* +8 */
    unsigned char * clientId;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */
#endif /* TWCTAG__twcanon_1d4362_DEFINED */

#ifndef TWCTAG__twcanon_1d43c2_DEFINED
#define TWCTAG__twcanon_1d43c2_DEFINED
struct _twcanon_1d43c2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */  /* size 28 */
    TwcShmRpcRqBase base;  /* +0 */
    unsigned char timeSource;  /* +16 */
    unsigned char timerOp;  /* +17 */
    unsigned char nu1[2];  /* +18 */
    unsigned int time;  /* +20 */
    unsigned int handle;  /* +24 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */
#endif /* TWCTAG__twcanon_1d43c2_DEFINED */

#ifndef TWCTAG__twcanon_1d4447_DEFINED
#define TWCTAG__twcanon_1d4447_DEFINED
struct _twcanon_1d4447 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */  /* size 32 */
    TwcShmRpcTimerRqInfo tmrBase;  /* +0 */
    unsigned int expTime;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */
#endif /* TWCTAG__twcanon_1d4447_DEFINED */

#ifndef TWCTAG__twcanon_1d4a82_DEFINED
#define TWCTAG__twcanon_1d4a82_DEFINED
struct _twcanon_1d4a82 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */  /* size 12 */
    TwcShmRpcRqLe * free;  /* +0 */
    int rqId;  /* +4 */
    int mallocs;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */
#endif /* TWCTAG__twcanon_1d4a82_DEFINED */

#ifndef TWCTAG__twcanon_1d4ad5_DEFINED
#define TWCTAG__twcanon_1d4ad5_DEFINED
struct _twcanon_1d4ad5 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */  /* size 8 */
    TwcShmRpcLe head;  /* +0 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */
#endif /* TWCTAG__twcanon_1d4ad5_DEFINED */

#ifndef TWCTAG__twcanon_1d61d6_DEFINED
#define TWCTAG__twcanon_1d61d6_DEFINED
struct _twcanon_1d61d6 {  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */  /* size 8 */
    char * name;  /* +0 */
    int lvl;  /* +4 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */
#endif /* TWCTAG__twcanon_1d61d6_DEFINED */

#ifndef TWCTAG__twcanon_1d621a_DEFINED
#define TWCTAG__twcanon_1d621a_DEFINED
struct _twcanon_1d621a {  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */  /* size 12 */
    GMutex * lock;  /* +0 */
    GSList * thread_infos;  /* +4 */
    TwcGstThreadPriOverride * pri_tab;  /* +8 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */
#endif /* TWCTAG__twcanon_1d621a_DEFINED */

#ifndef TWCTAG__twcanon_1d636c_DEFINED
#define TWCTAG__twcanon_1d636c_DEFINED
struct _twcanon_1d636c {  /* ../I2jPipeline/I2jTimeKeeper.h:15 */  /* size 56 */
    I2JPipeline * pipeline;  /* +0 */
    GstClockTimeDiff latency;  /* +8 */
    gint sim_vitc;  /* +16 */
    gint trace_flags;  /* +20 */
    HANDLE timerThreadHandle;  /* +24 */
    DWORD timerThreadID;  /* +28 */
    guint num_sims;  /* +32 */
    guint num_jumps;  /* +36 */
    gint last_error;  /* +40 */
    gint abs_last_error;  /* +44 */
    gint cur_vitc;  /* +48 */
    gint raw_vitc;  /* +52 */
};  /* ../I2jPipeline/I2jTimeKeeper.h:15 */
#endif /* TWCTAG__twcanon_1d636c_DEFINED */

#ifndef TWCTAG__twcanon_1d645e_DEFINED
#define TWCTAG__twcanon_1d645e_DEFINED
struct _twcanon_1d645e {  /* ../I2jGstLib/TwcPadMonitor.h:21 */  /* size 64 */
    const char * name;  /* +0 */
    int flags;  /* +4 */
    long long int pts_adj;  /* +8 */
    int buffers;  /* +16 */
    int pooled;  /* +20 */
    GstClockTime last_timestamp;  /* +24 */
    GstClockTime latency;  /* +32 */
    int last_buffers;  /* +40 */
    long long int last_refTime;  /* +48 */
    GstBufferPool * last_pool;  /* +56 */
};  /* ../I2jGstLib/TwcPadMonitor.h:21 */
#endif /* TWCTAG__twcanon_1d645e_DEFINED */

#ifndef TWCTAG__twcanon_1d6536_DEFINED
#define TWCTAG__twcanon_1d6536_DEFINED
struct _twcanon_1d6536 {  /* ../I2jGstLib/TwcPadMonitor.h:51 */  /* size 16 */
    GstBin * bin;  /* +0 */
    int max_mons;  /* +4 */
    GSList * stats_probes;  /* +8 */
    TwcPadMonitor * * padMonitors;  /* +12 */
};  /* ../I2jGstLib/TwcPadMonitor.h:51 */
#endif /* TWCTAG__twcanon_1d6536_DEFINED */

#ifndef TWCTAG__twcanon_1d65a9_DEFINED
#define TWCTAG__twcanon_1d65a9_DEFINED
struct _twcanon_1d65a9 {  /* ../I2jPipeline/I2jHealthMon.h:19 */  /* size 128 */
    long long int ts;  /* +0 */
    long long int tsOs;  /* +8 */
    double memMb;  /* +16 */
    double cpuSecs;  /* +24 */
    int tsInCcErrs;  /* +32 */
    int tsInBufs;  /* +36 */
    int twcDataBits;  /* +40 */
    int twcDataPkts;  /* +44 */
    int vitcMuds;  /* +48 */
    int vitcSims;  /* +52 */
    int vitcJumps;  /* +56 */
    int vidDecFrms;  /* +60 */
    int audDecFrms;  /* +64 */
    int vizFrms;  /* +68 */
    int vidMixerOut;  /* +72 */
    int cirFrms;  /* +76 */
    int cirFrmsOk;  /* +80 */
    int cirSkips;  /* +84 */
    int cirWaits;  /* +88 */
    int cirLates;  /* +92 */
    int cirTooLates;  /* +96 */
    int cirPcrOk;  /* +100 */
    int vidEncFrms;  /* +104 */
    int vidEncFrmsHd;  /* +108 */
    int audEncFrms;  /* +112 */
    int audEncFrmsHd;  /* +116 */
    int tsOutBufs;  /* +120 */
    int udpOutLates;  /* +124 */
};  /* ../I2jPipeline/I2jHealthMon.h:19 */
#endif /* TWCTAG__twcanon_1d65a9_DEFINED */

#ifndef TWCTAG__twcanon_1d67f4_DEFINED
#define TWCTAG__twcanon_1d67f4_DEFINED
struct _twcanon_1d67f4 {  /* ../I2jPipeline/I2jHealthMon.h:59 */  /* size 264 */
    int latestIx;  /* +0 */
    int n;  /* +4 */
    I2jHealthMonSample samples[2];  /* +8 */
};  /* ../I2jPipeline/I2jHealthMon.h:59 */
#endif /* TWCTAG__twcanon_1d67f4_DEFINED */

#ifndef TWCTAG__twcanon_1d6851_DEFINED
#define TWCTAG__twcanon_1d6851_DEFINED
struct _twcanon_1d6851 {  /* ../I2jPipeline/I2jHealthMon.h:110 */  /* size 760 */
    I2JPipeline * pipeline;  /* +0 */
    unsigned int eventEnableMask;  /* +4 */
    HANDLE timerThreadHandle;  /* +8 */
    DWORD timerThreadID;  /* +12 */
    int numSamples;  /* +16 */
    int latestIx;  /* +20 */
    I2jHealthMonSample samples[2];  /* +24 */
    I2jHealthMonSample data[2];  /* +280 */
    I2jHealthMonSample dataDelta;  /* +536 */
    int numHealthEvents;  /* +664 */
    int numEventsByType[21];  /* +668 */
    int numTsEvents;  /* +752 */
};  /* ../I2jPipeline/I2jHealthMon.h:110 */
#endif /* TWCTAG__twcanon_1d6851_DEFINED */

#ifndef TWCTAG__twcanon_1d6965_DEFINED
#define TWCTAG__twcanon_1d6965_DEFINED
struct _twcanon_1d6965 {  /* ../I2jGstLib/TwcCirrusMon.h:10 */  /* size 60 */
    int samples;  /* +0 */
    int Bypassed;  /* +4 */
    int Frame_count;  /* +8 */
    int Frames_in;  /* +12 */
    int Frames_displayed;  /* +16 */
    int Frame_queue_depth;  /* +20 */
    int Frame_underruns;  /* +24 */
    int Overruns;  /* +28 */
    int Inbound_PCIE_message_count;  /* +32 */
    int Outbound_PCIE_message_count;  /* +36 */
    int PCR_message_count;  /* +40 */
    int DMA_passes;  /* +44 */
    int DMA_min;  /* +48 */
    int DMA_ave;  /* +52 */
    int DMA_max;  /* +56 */
};  /* ../I2jGstLib/TwcCirrusMon.h:10 */
#endif /* TWCTAG__twcanon_1d6965_DEFINED */

#ifndef TWCTAG__twcanon_1d6ae8_DEFINED
#define TWCTAG__twcanon_1d6ae8_DEFINED
struct _twcanon_1d6ae8 {  /* ../I2jGstLib/TwcCirrusMon.h:30 */  /* size 4696 */
    gboolean simulate;  /* +0 */
    guint8 log;  /* +4 */
    TwcCirrusMonStats stats;  /* +8 */
    HANDLE driver_handle;  /* +68 */
    char hb[4096];  /* +72 */
    gboolean got_key;  /* +4168 */
    int val_len;  /* +4172 */
    char key[256];  /* +4176 */
    char val[256];  /* +4432 */
    HANDLE cirrusMonThreadHandle;  /* +4688 */
    DWORD cirrusMonThreadID;  /* +4692 */
};  /* ../I2jGstLib/TwcCirrusMon.h:30 */
#endif /* TWCTAG__twcanon_1d6ae8_DEFINED */

#ifndef TWCTAG__twcanon_1d6be5_DEFINED
#define TWCTAG__twcanon_1d6be5_DEFINED
struct _twcanon_1d6be5 {  /* ../I2jGstLib/TwcGstUtil.h:27 */  /* size 8 */
    GstBin * bin;  /* +0 */
    GData * subs_list;  /* +4 */
};  /* ../I2jGstLib/TwcGstUtil.h:27 */
#endif /* TWCTAG__twcanon_1d6be5_DEFINED */

#ifndef TWCTAG__twcanon_1d6d51_DEFINED
#define TWCTAG__twcanon_1d6d51_DEFINED
struct _twcanon_1d6d51 {  /* ../I2jGstLib/TwcStarDataBin.h:45 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcStarDataBin.h:45 */
#endif /* TWCTAG__twcanon_1d6d51_DEFINED */

#ifndef TWCTAG__twcanon_1d7fd9_DEFINED
#define TWCTAG__twcanon_1d7fd9_DEFINED
struct _twcanon_1d7fd9 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_1d7fd9_DEFINED */

#ifndef TWCTAG__twcanon_1d809e_DEFINED
#define TWCTAG__twcanon_1d809e_DEFINED
struct _twcanon_1d809e {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_1d809e_DEFINED */

#ifndef TWCTAG__twcanon_1d812d_DEFINED
#define TWCTAG__twcanon_1d812d_DEFINED
struct _twcanon_1d812d {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_1d812d_DEFINED */

#ifndef TWCTAG__twcanon_1d8b85_DEFINED
#define TWCTAG__twcanon_1d8b85_DEFINED
struct _twcanon_1d8b85 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */  /* size 32 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
#endif /* TWCTAG__twcanon_1d8b85_DEFINED */

#ifndef TWCTAG__twcanon_1dca05_DEFINED
#define TWCTAG__twcanon_1dca05_DEFINED
struct _twcanon_1dca05 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */  /* size 36 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
#endif /* TWCTAG__twcanon_1dca05_DEFINED */

#ifndef TWCTAG__twcanon_1dcacf_DEFINED
#define TWCTAG__twcanon_1dcacf_DEFINED
struct _twcanon_1dcacf {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */  /* size 12 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
#endif /* TWCTAG__twcanon_1dcacf_DEFINED */

#ifndef TWCTAG__twcanon_1dcb26_DEFINED
#define TWCTAG__twcanon_1dcb26_DEFINED
struct _twcanon_1dcb26 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */  /* size 16 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
#endif /* TWCTAG__twcanon_1dcb26_DEFINED */

#ifndef TWCTAG__twcanon_1dcb85_DEFINED
#define TWCTAG__twcanon_1dcb85_DEFINED
struct _twcanon_1dcb85 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */  /* size 32 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
#endif /* TWCTAG__twcanon_1dcb85_DEFINED */

#ifndef TWCTAG__twcanon_1dcbd9_DEFINED
#define TWCTAG__twcanon_1dcbd9_DEFINED
struct _twcanon_1dcbd9 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */  /* size 8 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
#endif /* TWCTAG__twcanon_1dcbd9_DEFINED */

#ifndef TWCTAG__twcanon_1dcc11_DEFINED
#define TWCTAG__twcanon_1dcc11_DEFINED
struct _twcanon_1dcc11 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */  /* size 12 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
#endif /* TWCTAG__twcanon_1dcc11_DEFINED */

#ifndef TWCTAG__twcanon_1dcefb_DEFINED
#define TWCTAG__twcanon_1dcefb_DEFINED
struct _twcanon_1dcefb {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_1dcefb_DEFINED */

#ifndef TWCTAG__twcanon_1dcf4c_DEFINED
#define TWCTAG__twcanon_1dcf4c_DEFINED
struct _twcanon_1dcf4c {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */  /* size 128 */
    int numFrames;  /* +0 */
    int frameSize;  /* +4 */
    int vidWidth;  /* +8 */
    int vidHeight;  /* +12 */
    int vidOffset;  /* +16 */
    int audOffset;  /* +20 */
    int audChans;  /* +24 */
    volatile int ready[2];  /* +28 */
    TwcVizGstTimestamp timestamp[2];  /* +40 */
    TwcShmQueueMcb frameQMcb;  /* +72 */
    int fastMode;  /* +108 */
    int totVizFrames;  /* +112 */
    int vizConnects;  /* +116 */
    int vizDups;  /* +120 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */
#endif /* TWCTAG__twcanon_1dcf4c_DEFINED */

#ifndef TWCTAG__twcanon_1dd313_DEFINED
#define TWCTAG__twcanon_1dd313_DEFINED
struct _twcanon_1dd313 {  /* ../I2jPipeline/I2jStats.h:43 */  /* size 44 */
    guint32 * ptr[11];  /* +0 */
};  /* ../I2jPipeline/I2jStats.h:43 */
#endif /* TWCTAG__twcanon_1dd313_DEFINED */

#ifndef TWCTAG__twcanon_1dd3d6_DEFINED
#define TWCTAG__twcanon_1dd3d6_DEFINED
struct _twcanon_1dd3d6 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_1dd3d6_DEFINED */

#ifndef TWCTAG__twcanon_1dd474_DEFINED
#define TWCTAG__twcanon_1dd474_DEFINED
struct _twcanon_1dd474 {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_1dd474_DEFINED */

#ifndef TWCTAG__twcanon_1dd5e2_DEFINED
#define TWCTAG__twcanon_1dd5e2_DEFINED
struct _twcanon_1dd5e2 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_1dd5e2_DEFINED */

#ifndef TWCTAG__twcanon_1dd634_DEFINED
#define TWCTAG__twcanon_1dd634_DEFINED
struct _twcanon_1dd634 {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_1dd634_DEFINED */

#ifndef TWCTAG__twcanon_1ddc40_DEFINED
#define TWCTAG__twcanon_1ddc40_DEFINED
struct _twcanon_1ddc40 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_1ddc40_DEFINED */

#ifndef TWCTAG__twcanon_1ddc93_DEFINED
#define TWCTAG__twcanon_1ddc93_DEFINED
struct _twcanon_1ddc93 {  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */  /* size 24 */
    TwcA52MetaQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    long long int delayNs;  /* +16 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */
#endif /* TWCTAG__twcanon_1ddc93_DEFINED */

#ifndef TWCTAG__twcanon_1de374_DEFINED
#define TWCTAG__twcanon_1de374_DEFINED
struct _twcanon_1de374 {  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */  /* size 12 */
    GstElement * aud_frame_queue;  /* +0 */
    GstElement * aud_level;  /* +4 */
    GstElement * aud_niel_enc;  /* +8 */
};  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */
#endif /* TWCTAG__twcanon_1de374_DEFINED */

#ifndef TWCTAG__twcanon_1de468_DEFINED
#define TWCTAG__twcanon_1de468_DEFINED
struct _twcanon_1de468 {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_1de468_DEFINED */

#ifndef TWCTAG__twcanon_1de5b0_DEFINED
#define TWCTAG__twcanon_1de5b0_DEFINED
struct _twcanon_1de5b0 {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_1de5b0_DEFINED */

#ifndef TWCTAG__twcanon_1de70b_DEFINED
#define TWCTAG__twcanon_1de70b_DEFINED
struct _twcanon_1de70b {  /* ../I2jGstLib/TwcPcr.h:15 */  /* size 64 */
    int trace_level;  /* +0 */
    int pcrPid;  /* +4 */
    GstElement * demux;  /* +8 */
    gboolean sendToDriver;  /* +12 */
    TwcStreamClock * twcStreamClock;  /* +16 */
    HANDLE driver_handle;  /* +20 */
    gint64 skewAccum;  /* +24 */
    gint logCount;  /* +32 */
    gint64 lastPcr;  /* +40 */
    guint32 nCallbacks;  /* +48 */
    guint32 nGoodDriver;  /* +52 */
    gint32 nBadDriver;  /* +56 */
    gint32 skewUs;  /* +60 */
};  /* ../I2jGstLib/TwcPcr.h:15 */
#endif /* TWCTAG__twcanon_1de70b_DEFINED */

#ifndef TWCTAG__twcanon_1de814_DEFINED
#define TWCTAG__twcanon_1de814_DEFINED
struct _twcanon_1de814 {  /* ../I2jGstLib/TwcTelnet.h:9 */  /* size 44 */
    short int port;  /* +0 */
    int doEcho;  /* +4 */
    void (*HandleCommand)(unsigned char * , char * );  /* +8 */
    void (*ConnectStatus)(unsigned char * , gboolean );  /* +12 */
    unsigned char * clientPtr;  /* +16 */
    SOCKET listenSocket;  /* +20 */
    SOCKET ioSocket;  /* +24 */
    char * lineBuf;  /* +28 */
    int lineIndex;  /* +32 */
    HANDLE telnetThreadHandle;  /* +36 */
    DWORD telnetThreadID;  /* +40 */
};  /* ../I2jGstLib/TwcTelnet.h:9 */
#endif /* TWCTAG__twcanon_1de814_DEFINED */

#ifndef TWCTAG__twcanon_1deae5_DEFINED
#define TWCTAG__twcanon_1deae5_DEFINED
struct _twcanon_1deae5 {  /* ../I2jGstLib/TwcLog.h:13 */  /* size 32 */
    TwcLog * log;  /* +0 */
    GPrintFunc print_func;  /* +4 */
    int pipe_fds[2];  /* +8 */
    int orig_fd;  /* +16 */
    FILE * orig_file;  /* +20 */
    HANDLE threadHandle;  /* +24 */
    DWORD threadID;  /* +28 */
};  /* ../I2jGstLib/TwcLog.h:13 */
#endif /* TWCTAG__twcanon_1deae5_DEFINED */

#ifndef TWCTAG__twcanon_1ded9b_DEFINED
#define TWCTAG__twcanon_1ded9b_DEFINED
struct _twcanon_1ded9b {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_1ded9b_DEFINED */

#ifndef TWCTAG__twcanon_1df86c_DEFINED
#define TWCTAG__twcanon_1df86c_DEFINED
struct _twcanon_1df86c {  /* ../I2jGstLib/TwcTsEsSrc.h:65 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:65 */
#endif /* TWCTAG__twcanon_1df86c_DEFINED */

#ifndef TWCTAG__twcanon_1dfd85_DEFINED
#define TWCTAG__twcanon_1dfd85_DEFINED
struct _twcanon_1dfd85 {  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */  /* size 20 */
    int tsIx;  /* +0 */
    int pgmKey;  /* +4 */
    int pgmNo;  /* +8 */
    int vidPid;  /* +12 */
    int audPid;  /* +16 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */
#endif /* TWCTAG__twcanon_1dfd85_DEFINED */

#ifndef TWCTAG__twcanon_1dfdfa_DEFINED
#define TWCTAG__twcanon_1dfdfa_DEFINED
struct _twcanon_1dfdfa {  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */  /* size 64 */
    TwcTsPgmMgr * pgmMgr;  /* +0 */
    TwcTsPgmMgrPgmPrms * pgmPrms;  /* +4 */
    TwcTsPgmMgrTs * ts;  /* +8 */
    GstPad * vidIsPad;  /* +12 */
    GstPad * audIsPad;  /* +16 */
    gboolean isH264;  /* +20 */
    gulong vidProbe;  /* +24 */
    GstPad * vidInPad;  /* +28 */
    GstPad * audInPad;  /* +32 */
    GstElement * vidParser;  /* +36 */
    int vidLinkedPid;  /* +40 */
    int audLinkedPid;  /* +44 */
    int dpiLinkedPid;  /* +48 */
    int vidFrames;  /* +52 */
    int vidFramesLast;  /* +56 */
    int vidFrameRate;  /* +60 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */
#endif /* TWCTAG__twcanon_1dfdfa_DEFINED */

#ifndef TWCTAG__twcanon_1dff67_DEFINED
#define TWCTAG__twcanon_1dff67_DEFINED
struct _twcanon_1dff67 {  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */  /* size 4 */
    TwcTsEsSrc * tsEsSrc;  /* +0 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */
#endif /* TWCTAG__twcanon_1dff67_DEFINED */

#ifndef TWCTAG__twcanon_1e04ec_DEFINED
#define TWCTAG__twcanon_1e04ec_DEFINED
struct _twcanon_1e04ec {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */  /* size 16 */
    GstElement * vid_inp_sel;  /* +0 */
    GstPad * vid_pad;  /* +4 */
    GstElement * aud_inp_sel;  /* +8 */
    GstPad * aud_pad;  /* +12 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */
#endif /* TWCTAG__twcanon_1e04ec_DEFINED */

#ifndef TWCTAG__twcanon_1e0559_DEFINED
#define TWCTAG__twcanon_1e0559_DEFINED
struct _twcanon_1e0559 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */  /* size 56 */
    int frame_width;  /* +0 */
    int frame_height;  /* +4 */
    int aspectNum;  /* +8 */
    int aspectDen;  /* +12 */
    int decOpts;  /* +16 */
    GstCaps * vid_out_caps;  /* +20 */
    GstCaps * aud_caps;  /* +24 */
    int bcstPgm;  /* +28 */
    int videoScaleOpt;  /* +32 */
    int useVideoBox;  /* +36 */
    int bcstAudio;  /* +40 */
    int downMixOpt;  /* +44 */
    int h264;  /* +48 */
    TwcCcQueue * ccQueue;  /* +52 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */
#endif /* TWCTAG__twcanon_1e0559_DEFINED */

#ifndef TWCTAG__twcanon_1e0845_DEFINED
#define TWCTAG__twcanon_1e0845_DEFINED
struct _twcanon_1e0845 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */  /* size 16 */
    int fc;  /* +0 */
    int rqType;  /* +4 */
    int rqId;  /* +8 */
    unsigned char * clientId;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */
#endif /* TWCTAG__twcanon_1e0845_DEFINED */

#ifndef TWCTAG__twcanon_1e08a5_DEFINED
#define TWCTAG__twcanon_1e08a5_DEFINED
struct _twcanon_1e08a5 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */  /* size 28 */
    TwcShmRpcRqBase base;  /* +0 */
    unsigned char timeSource;  /* +16 */
    unsigned char timerOp;  /* +17 */
    unsigned char nu1[2];  /* +18 */
    unsigned int time;  /* +20 */
    unsigned int handle;  /* +24 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */
#endif /* TWCTAG__twcanon_1e08a5_DEFINED */

#ifndef TWCTAG__twcanon_1e092a_DEFINED
#define TWCTAG__twcanon_1e092a_DEFINED
struct _twcanon_1e092a {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */  /* size 32 */
    TwcShmRpcTimerRqInfo tmrBase;  /* +0 */
    unsigned int expTime;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */
#endif /* TWCTAG__twcanon_1e092a_DEFINED */

#ifndef TWCTAG__twcanon_1e0f65_DEFINED
#define TWCTAG__twcanon_1e0f65_DEFINED
struct _twcanon_1e0f65 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */  /* size 12 */
    TwcShmRpcRqLe * free;  /* +0 */
    int rqId;  /* +4 */
    int mallocs;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */
#endif /* TWCTAG__twcanon_1e0f65_DEFINED */

#ifndef TWCTAG__twcanon_1e0fb8_DEFINED
#define TWCTAG__twcanon_1e0fb8_DEFINED
struct _twcanon_1e0fb8 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */  /* size 8 */
    TwcShmRpcLe head;  /* +0 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */
#endif /* TWCTAG__twcanon_1e0fb8_DEFINED */

#ifndef TWCTAG__twcanon_1e26be_DEFINED
#define TWCTAG__twcanon_1e26be_DEFINED
struct _twcanon_1e26be {  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */  /* size 8 */
    char * name;  /* +0 */
    int lvl;  /* +4 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */
#endif /* TWCTAG__twcanon_1e26be_DEFINED */

#ifndef TWCTAG__twcanon_1e2702_DEFINED
#define TWCTAG__twcanon_1e2702_DEFINED
struct _twcanon_1e2702 {  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */  /* size 12 */
    GMutex * lock;  /* +0 */
    GSList * thread_infos;  /* +4 */
    TwcGstThreadPriOverride * pri_tab;  /* +8 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */
#endif /* TWCTAG__twcanon_1e2702_DEFINED */

#ifndef TWCTAG__twcanon_1e2854_DEFINED
#define TWCTAG__twcanon_1e2854_DEFINED
struct _twcanon_1e2854 {  /* ../I2jPipeline/I2jTimeKeeper.h:15 */  /* size 56 */
    I2JPipeline * pipeline;  /* +0 */
    GstClockTimeDiff latency;  /* +8 */
    gint sim_vitc;  /* +16 */
    gint trace_flags;  /* +20 */
    HANDLE timerThreadHandle;  /* +24 */
    DWORD timerThreadID;  /* +28 */
    guint num_sims;  /* +32 */
    guint num_jumps;  /* +36 */
    gint last_error;  /* +40 */
    gint abs_last_error;  /* +44 */
    gint cur_vitc;  /* +48 */
    gint raw_vitc;  /* +52 */
};  /* ../I2jPipeline/I2jTimeKeeper.h:15 */
#endif /* TWCTAG__twcanon_1e2854_DEFINED */

#ifndef TWCTAG__twcanon_1e2946_DEFINED
#define TWCTAG__twcanon_1e2946_DEFINED
struct _twcanon_1e2946 {  /* ../I2jGstLib/TwcPadMonitor.h:21 */  /* size 64 */
    const char * name;  /* +0 */
    int flags;  /* +4 */
    long long int pts_adj;  /* +8 */
    int buffers;  /* +16 */
    int pooled;  /* +20 */
    GstClockTime last_timestamp;  /* +24 */
    GstClockTime latency;  /* +32 */
    int last_buffers;  /* +40 */
    long long int last_refTime;  /* +48 */
    GstBufferPool * last_pool;  /* +56 */
};  /* ../I2jGstLib/TwcPadMonitor.h:21 */
#endif /* TWCTAG__twcanon_1e2946_DEFINED */

#ifndef TWCTAG__twcanon_1e2a1e_DEFINED
#define TWCTAG__twcanon_1e2a1e_DEFINED
struct _twcanon_1e2a1e {  /* ../I2jGstLib/TwcPadMonitor.h:51 */  /* size 16 */
    GstBin * bin;  /* +0 */
    int max_mons;  /* +4 */
    GSList * stats_probes;  /* +8 */
    TwcPadMonitor * * padMonitors;  /* +12 */
};  /* ../I2jGstLib/TwcPadMonitor.h:51 */
#endif /* TWCTAG__twcanon_1e2a1e_DEFINED */

#ifndef TWCTAG__twcanon_1e2a91_DEFINED
#define TWCTAG__twcanon_1e2a91_DEFINED
struct _twcanon_1e2a91 {  /* ../I2jPipeline/I2jHealthMon.h:19 */  /* size 128 */
    long long int ts;  /* +0 */
    long long int tsOs;  /* +8 */
    double memMb;  /* +16 */
    double cpuSecs;  /* +24 */
    int tsInCcErrs;  /* +32 */
    int tsInBufs;  /* +36 */
    int twcDataBits;  /* +40 */
    int twcDataPkts;  /* +44 */
    int vitcMuds;  /* +48 */
    int vitcSims;  /* +52 */
    int vitcJumps;  /* +56 */
    int vidDecFrms;  /* +60 */
    int audDecFrms;  /* +64 */
    int vizFrms;  /* +68 */
    int vidMixerOut;  /* +72 */
    int cirFrms;  /* +76 */
    int cirFrmsOk;  /* +80 */
    int cirSkips;  /* +84 */
    int cirWaits;  /* +88 */
    int cirLates;  /* +92 */
    int cirTooLates;  /* +96 */
    int cirPcrOk;  /* +100 */
    int vidEncFrms;  /* +104 */
    int vidEncFrmsHd;  /* +108 */
    int audEncFrms;  /* +112 */
    int audEncFrmsHd;  /* +116 */
    int tsOutBufs;  /* +120 */
    int udpOutLates;  /* +124 */
};  /* ../I2jPipeline/I2jHealthMon.h:19 */
#endif /* TWCTAG__twcanon_1e2a91_DEFINED */

#ifndef TWCTAG__twcanon_1e2cdc_DEFINED
#define TWCTAG__twcanon_1e2cdc_DEFINED
struct _twcanon_1e2cdc {  /* ../I2jPipeline/I2jHealthMon.h:59 */  /* size 264 */
    int latestIx;  /* +0 */
    int n;  /* +4 */
    I2jHealthMonSample samples[2];  /* +8 */
};  /* ../I2jPipeline/I2jHealthMon.h:59 */
#endif /* TWCTAG__twcanon_1e2cdc_DEFINED */

#ifndef TWCTAG__twcanon_1e2f87_DEFINED
#define TWCTAG__twcanon_1e2f87_DEFINED
struct _twcanon_1e2f87 {  /* ../I2jPipeline/I2jHealthMon.h:110 */  /* size 760 */
    I2JPipeline * pipeline;  /* +0 */
    unsigned int eventEnableMask;  /* +4 */
    HANDLE timerThreadHandle;  /* +8 */
    DWORD timerThreadID;  /* +12 */
    int numSamples;  /* +16 */
    int latestIx;  /* +20 */
    I2jHealthMonSample samples[2];  /* +24 */
    I2jHealthMonSample data[2];  /* +280 */
    I2jHealthMonSample dataDelta;  /* +536 */
    int numHealthEvents;  /* +664 */
    int numEventsByType[21];  /* +668 */
    int numTsEvents;  /* +752 */
};  /* ../I2jPipeline/I2jHealthMon.h:110 */
#endif /* TWCTAG__twcanon_1e2f87_DEFINED */

#ifndef TWCTAG__twcanon_1e309b_DEFINED
#define TWCTAG__twcanon_1e309b_DEFINED
struct _twcanon_1e309b {  /* ../I2jGstLib/TwcCirrusMon.h:10 */  /* size 60 */
    int samples;  /* +0 */
    int Bypassed;  /* +4 */
    int Frame_count;  /* +8 */
    int Frames_in;  /* +12 */
    int Frames_displayed;  /* +16 */
    int Frame_queue_depth;  /* +20 */
    int Frame_underruns;  /* +24 */
    int Overruns;  /* +28 */
    int Inbound_PCIE_message_count;  /* +32 */
    int Outbound_PCIE_message_count;  /* +36 */
    int PCR_message_count;  /* +40 */
    int DMA_passes;  /* +44 */
    int DMA_min;  /* +48 */
    int DMA_ave;  /* +52 */
    int DMA_max;  /* +56 */
};  /* ../I2jGstLib/TwcCirrusMon.h:10 */
#endif /* TWCTAG__twcanon_1e309b_DEFINED */

#ifndef TWCTAG__twcanon_1e321e_DEFINED
#define TWCTAG__twcanon_1e321e_DEFINED
struct _twcanon_1e321e {  /* ../I2jGstLib/TwcCirrusMon.h:30 */  /* size 4696 */
    gboolean simulate;  /* +0 */
    guint8 log;  /* +4 */
    TwcCirrusMonStats stats;  /* +8 */
    HANDLE driver_handle;  /* +68 */
    char hb[4096];  /* +72 */
    gboolean got_key;  /* +4168 */
    int val_len;  /* +4172 */
    char key[256];  /* +4176 */
    char val[256];  /* +4432 */
    HANDLE cirrusMonThreadHandle;  /* +4688 */
    DWORD cirrusMonThreadID;  /* +4692 */
};  /* ../I2jGstLib/TwcCirrusMon.h:30 */
#endif /* TWCTAG__twcanon_1e321e_DEFINED */

#ifndef TWCTAG__twcanon_1e331b_DEFINED
#define TWCTAG__twcanon_1e331b_DEFINED
struct _twcanon_1e331b {  /* ../I2jGstLib/TwcGstUtil.h:27 */  /* size 8 */
    GstBin * bin;  /* +0 */
    GData * subs_list;  /* +4 */
};  /* ../I2jGstLib/TwcGstUtil.h:27 */
#endif /* TWCTAG__twcanon_1e331b_DEFINED */

#ifndef TWCTAG__twcanon_1e3487_DEFINED
#define TWCTAG__twcanon_1e3487_DEFINED
struct _twcanon_1e3487 {  /* ../I2jGstLib/TwcStarDataBin.h:45 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcStarDataBin.h:45 */
#endif /* TWCTAG__twcanon_1e3487_DEFINED */

#ifndef TWCTAG__twcanon_1e470f_DEFINED
#define TWCTAG__twcanon_1e470f_DEFINED
struct _twcanon_1e470f {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_1e470f_DEFINED */

#ifndef TWCTAG__twcanon_1e47d4_DEFINED
#define TWCTAG__twcanon_1e47d4_DEFINED
struct _twcanon_1e47d4 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_1e47d4_DEFINED */

#ifndef TWCTAG__twcanon_1e492f_DEFINED
#define TWCTAG__twcanon_1e492f_DEFINED
struct _twcanon_1e492f {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_1e492f_DEFINED */

#ifndef TWCTAG__twcanon_1e5387_DEFINED
#define TWCTAG__twcanon_1e5387_DEFINED
struct _twcanon_1e5387 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */  /* size 32 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
#endif /* TWCTAG__twcanon_1e5387_DEFINED */

#ifndef TWCTAG__twcanon_1e57ac_DEFINED
#define TWCTAG__twcanon_1e57ac_DEFINED
struct _twcanon_1e57ac {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:41 */  /* size 4 */
    unsigned char isValid;  /* +0 */
    unsigned char nu1;  /* +1 */
    unsigned char ccData[2];  /* +2 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:41 */
#endif /* TWCTAG__twcanon_1e57ac_DEFINED */

#ifndef TWCTAG__twcanon_1e57fd_DEFINED
#define TWCTAG__twcanon_1e57fd_DEFINED
struct _twcanon_1e57fd {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:49 */  /* size 4 */
    unsigned char isValid;  /* +0 */
    unsigned char gpiBits;  /* +1 */
    unsigned char nu1[2];  /* +2 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:49 */
#endif /* TWCTAG__twcanon_1e57fd_DEFINED */

#ifndef TWCTAG__twcanon_1ea097_DEFINED
#define TWCTAG__twcanon_1ea097_DEFINED
struct _twcanon_1ea097 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */  /* size 36 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
#endif /* TWCTAG__twcanon_1ea097_DEFINED */

#ifndef TWCTAG__twcanon_1ea161_DEFINED
#define TWCTAG__twcanon_1ea161_DEFINED
struct _twcanon_1ea161 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */  /* size 12 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
#endif /* TWCTAG__twcanon_1ea161_DEFINED */

#ifndef TWCTAG__twcanon_1ea1b8_DEFINED
#define TWCTAG__twcanon_1ea1b8_DEFINED
struct _twcanon_1ea1b8 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */  /* size 16 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
#endif /* TWCTAG__twcanon_1ea1b8_DEFINED */

#ifndef TWCTAG__twcanon_1ea217_DEFINED
#define TWCTAG__twcanon_1ea217_DEFINED
struct _twcanon_1ea217 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */  /* size 32 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
#endif /* TWCTAG__twcanon_1ea217_DEFINED */

#ifndef TWCTAG__twcanon_1ea26b_DEFINED
#define TWCTAG__twcanon_1ea26b_DEFINED
struct _twcanon_1ea26b {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */  /* size 8 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
#endif /* TWCTAG__twcanon_1ea26b_DEFINED */

#ifndef TWCTAG__twcanon_1ea2a3_DEFINED
#define TWCTAG__twcanon_1ea2a3_DEFINED
struct _twcanon_1ea2a3 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */  /* size 12 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
#endif /* TWCTAG__twcanon_1ea2a3_DEFINED */

#ifndef TWCTAG__twcanon_1ea58d_DEFINED
#define TWCTAG__twcanon_1ea58d_DEFINED
struct _twcanon_1ea58d {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_1ea58d_DEFINED */

#ifndef TWCTAG__twcanon_1ea5de_DEFINED
#define TWCTAG__twcanon_1ea5de_DEFINED
struct _twcanon_1ea5de {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */  /* size 128 */
    int numFrames;  /* +0 */
    int frameSize;  /* +4 */
    int vidWidth;  /* +8 */
    int vidHeight;  /* +12 */
    int vidOffset;  /* +16 */
    int audOffset;  /* +20 */
    int audChans;  /* +24 */
    volatile int ready[2];  /* +28 */
    TwcVizGstTimestamp timestamp[2];  /* +40 */
    TwcShmQueueMcb frameQMcb;  /* +72 */
    int fastMode;  /* +108 */
    int totVizFrames;  /* +112 */
    int vizConnects;  /* +116 */
    int vizDups;  /* +120 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */
#endif /* TWCTAG__twcanon_1ea5de_DEFINED */

#ifndef TWCTAG__twcanon_1eaa5f_DEFINED
#define TWCTAG__twcanon_1eaa5f_DEFINED
struct _twcanon_1eaa5f {  /* ../I2jPipeline/PerfCounters/../I2jStats.h:43 */  /* size 44 */
    guint32 * ptr[11];  /* +0 */
};  /* ../I2jPipeline/PerfCounters/../I2jStats.h:43 */
#endif /* TWCTAG__twcanon_1eaa5f_DEFINED */

#ifndef TWCTAG__twcanon_1eab22_DEFINED
#define TWCTAG__twcanon_1eab22_DEFINED
struct _twcanon_1eab22 {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_1eab22_DEFINED */

#ifndef TWCTAG__twcanon_1eabc0_DEFINED
#define TWCTAG__twcanon_1eabc0_DEFINED
struct _twcanon_1eabc0 {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_1eabc0_DEFINED */

#ifndef TWCTAG__twcanon_1ead2e_DEFINED
#define TWCTAG__twcanon_1ead2e_DEFINED
struct _twcanon_1ead2e {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_1ead2e_DEFINED */

#ifndef TWCTAG__twcanon_1ead80_DEFINED
#define TWCTAG__twcanon_1ead80_DEFINED
struct _twcanon_1ead80 {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_1ead80_DEFINED */

#ifndef TWCTAG__twcanon_1eb38c_DEFINED
#define TWCTAG__twcanon_1eb38c_DEFINED
struct _twcanon_1eb38c {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_1eb38c_DEFINED */

#ifndef TWCTAG__twcanon_1eb3df_DEFINED
#define TWCTAG__twcanon_1eb3df_DEFINED
struct _twcanon_1eb3df {  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */  /* size 24 */
    TwcA52MetaQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    long long int delayNs;  /* +16 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */
#endif /* TWCTAG__twcanon_1eb3df_DEFINED */

#ifndef TWCTAG__twcanon_1ebac0_DEFINED
#define TWCTAG__twcanon_1ebac0_DEFINED
struct _twcanon_1ebac0 {  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */  /* size 12 */
    GstElement * aud_frame_queue;  /* +0 */
    GstElement * aud_level;  /* +4 */
    GstElement * aud_niel_enc;  /* +8 */
};  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */
#endif /* TWCTAG__twcanon_1ebac0_DEFINED */

#ifndef TWCTAG__twcanon_1ebb7a_DEFINED
#define TWCTAG__twcanon_1ebb7a_DEFINED
struct _twcanon_1ebb7a {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_1ebb7a_DEFINED */

#ifndef TWCTAG__twcanon_1ebbb4_DEFINED
#define TWCTAG__twcanon_1ebbb4_DEFINED
struct _twcanon_1ebbb4 {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_1ebbb4_DEFINED */

#ifndef TWCTAG__twcanon_1ebcfc_DEFINED
#define TWCTAG__twcanon_1ebcfc_DEFINED
struct _twcanon_1ebcfc {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_1ebcfc_DEFINED */

#ifndef TWCTAG__twcanon_1ebe57_DEFINED
#define TWCTAG__twcanon_1ebe57_DEFINED
struct _twcanon_1ebe57 {  /* ../I2jGstLib/TwcPcr.h:15 */  /* size 64 */
    int trace_level;  /* +0 */
    int pcrPid;  /* +4 */
    GstElement * demux;  /* +8 */
    gboolean sendToDriver;  /* +12 */
    TwcStreamClock * twcStreamClock;  /* +16 */
    HANDLE driver_handle;  /* +20 */
    gint64 skewAccum;  /* +24 */
    gint logCount;  /* +32 */
    gint64 lastPcr;  /* +40 */
    guint32 nCallbacks;  /* +48 */
    guint32 nGoodDriver;  /* +52 */
    gint32 nBadDriver;  /* +56 */
    gint32 skewUs;  /* +60 */
};  /* ../I2jGstLib/TwcPcr.h:15 */
#endif /* TWCTAG__twcanon_1ebe57_DEFINED */

#ifndef TWCTAG__twcanon_1ebf60_DEFINED
#define TWCTAG__twcanon_1ebf60_DEFINED
struct _twcanon_1ebf60 {  /* ../I2jGstLib/TwcTelnet.h:9 */  /* size 44 */
    short int port;  /* +0 */
    int doEcho;  /* +4 */
    void (*HandleCommand)(unsigned char * , char * );  /* +8 */
    void (*ConnectStatus)(unsigned char * , gboolean );  /* +12 */
    unsigned char * clientPtr;  /* +16 */
    SOCKET listenSocket;  /* +20 */
    SOCKET ioSocket;  /* +24 */
    char * lineBuf;  /* +28 */
    int lineIndex;  /* +32 */
    HANDLE telnetThreadHandle;  /* +36 */
    DWORD telnetThreadID;  /* +40 */
};  /* ../I2jGstLib/TwcTelnet.h:9 */
#endif /* TWCTAG__twcanon_1ebf60_DEFINED */

#ifndef TWCTAG__twcanon_1ec231_DEFINED
#define TWCTAG__twcanon_1ec231_DEFINED
struct _twcanon_1ec231 {  /* ../I2jGstLib/TwcLog.h:13 */  /* size 32 */
    TwcLog * log;  /* +0 */
    GPrintFunc print_func;  /* +4 */
    int pipe_fds[2];  /* +8 */
    int orig_fd;  /* +16 */
    FILE * orig_file;  /* +20 */
    HANDLE threadHandle;  /* +24 */
    DWORD threadID;  /* +28 */
};  /* ../I2jGstLib/TwcLog.h:13 */
#endif /* TWCTAG__twcanon_1ec231_DEFINED */

#ifndef TWCTAG__twcanon_1ec4e7_DEFINED
#define TWCTAG__twcanon_1ec4e7_DEFINED
struct _twcanon_1ec4e7 {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_1ec4e7_DEFINED */

#ifndef TWCTAG__twcanon_1ecc7d_DEFINED
#define TWCTAG__twcanon_1ecc7d_DEFINED
struct _twcanon_1ecc7d {  /* ../I2jGstLib/TwcTsMpe.h:12 */  /* size 12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};  /* ../I2jGstLib/TwcTsMpe.h:12 */
#endif /* TWCTAG__twcanon_1ecc7d_DEFINED */

#ifndef TWCTAG__twcanon_1ecfb8_DEFINED
#define TWCTAG__twcanon_1ecfb8_DEFINED
struct _twcanon_1ecfb8 {  /* ../I2jGstLib/TwcTsEsSrc.h:65 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:65 */
#endif /* TWCTAG__twcanon_1ecfb8_DEFINED */

#ifndef TWCTAG__twcanon_1ed4d1_DEFINED
#define TWCTAG__twcanon_1ed4d1_DEFINED
struct _twcanon_1ed4d1 {  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */  /* size 20 */
    int tsIx;  /* +0 */
    int pgmKey;  /* +4 */
    int pgmNo;  /* +8 */
    int vidPid;  /* +12 */
    int audPid;  /* +16 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */
#endif /* TWCTAG__twcanon_1ed4d1_DEFINED */

#ifndef TWCTAG__twcanon_1ed546_DEFINED
#define TWCTAG__twcanon_1ed546_DEFINED
struct _twcanon_1ed546 {  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */  /* size 64 */
    TwcTsPgmMgr * pgmMgr;  /* +0 */
    TwcTsPgmMgrPgmPrms * pgmPrms;  /* +4 */
    TwcTsPgmMgrTs * ts;  /* +8 */
    GstPad * vidIsPad;  /* +12 */
    GstPad * audIsPad;  /* +16 */
    gboolean isH264;  /* +20 */
    gulong vidProbe;  /* +24 */
    GstPad * vidInPad;  /* +28 */
    GstPad * audInPad;  /* +32 */
    GstElement * vidParser;  /* +36 */
    int vidLinkedPid;  /* +40 */
    int audLinkedPid;  /* +44 */
    int dpiLinkedPid;  /* +48 */
    int vidFrames;  /* +52 */
    int vidFramesLast;  /* +56 */
    int vidFrameRate;  /* +60 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */
#endif /* TWCTAG__twcanon_1ed546_DEFINED */

#ifndef TWCTAG__twcanon_1ed6b3_DEFINED
#define TWCTAG__twcanon_1ed6b3_DEFINED
struct _twcanon_1ed6b3 {  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */  /* size 4 */
    TwcTsEsSrc * tsEsSrc;  /* +0 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */
#endif /* TWCTAG__twcanon_1ed6b3_DEFINED */

#ifndef TWCTAG__twcanon_1edc38_DEFINED
#define TWCTAG__twcanon_1edc38_DEFINED
struct _twcanon_1edc38 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */  /* size 16 */
    GstElement * vid_inp_sel;  /* +0 */
    GstPad * vid_pad;  /* +4 */
    GstElement * aud_inp_sel;  /* +8 */
    GstPad * aud_pad;  /* +12 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */
#endif /* TWCTAG__twcanon_1edc38_DEFINED */

#ifndef TWCTAG__twcanon_1edca5_DEFINED
#define TWCTAG__twcanon_1edca5_DEFINED
struct _twcanon_1edca5 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */  /* size 56 */
    int frame_width;  /* +0 */
    int frame_height;  /* +4 */
    int aspectNum;  /* +8 */
    int aspectDen;  /* +12 */
    int decOpts;  /* +16 */
    GstCaps * vid_out_caps;  /* +20 */
    GstCaps * aud_caps;  /* +24 */
    int bcstPgm;  /* +28 */
    int videoScaleOpt;  /* +32 */
    int useVideoBox;  /* +36 */
    int bcstAudio;  /* +40 */
    int downMixOpt;  /* +44 */
    int h264;  /* +48 */
    TwcCcQueue * ccQueue;  /* +52 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */
#endif /* TWCTAG__twcanon_1edca5_DEFINED */

#ifndef TWCTAG__twcanon_1edf91_DEFINED
#define TWCTAG__twcanon_1edf91_DEFINED
struct _twcanon_1edf91 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */  /* size 16 */
    int fc;  /* +0 */
    int rqType;  /* +4 */
    int rqId;  /* +8 */
    unsigned char * clientId;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */
#endif /* TWCTAG__twcanon_1edf91_DEFINED */

#ifndef TWCTAG__twcanon_1edff1_DEFINED
#define TWCTAG__twcanon_1edff1_DEFINED
struct _twcanon_1edff1 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */  /* size 28 */
    TwcShmRpcRqBase base;  /* +0 */
    unsigned char timeSource;  /* +16 */
    unsigned char timerOp;  /* +17 */
    unsigned char nu1[2];  /* +18 */
    unsigned int time;  /* +20 */
    unsigned int handle;  /* +24 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */
#endif /* TWCTAG__twcanon_1edff1_DEFINED */

#ifndef TWCTAG__twcanon_1ee076_DEFINED
#define TWCTAG__twcanon_1ee076_DEFINED
struct _twcanon_1ee076 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */  /* size 32 */
    TwcShmRpcTimerRqInfo tmrBase;  /* +0 */
    unsigned int expTime;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */
#endif /* TWCTAG__twcanon_1ee076_DEFINED */

#ifndef TWCTAG__twcanon_1ee6b1_DEFINED
#define TWCTAG__twcanon_1ee6b1_DEFINED
struct _twcanon_1ee6b1 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */  /* size 12 */
    TwcShmRpcRqLe * free;  /* +0 */
    int rqId;  /* +4 */
    int mallocs;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */
#endif /* TWCTAG__twcanon_1ee6b1_DEFINED */

#ifndef TWCTAG__twcanon_1ee704_DEFINED
#define TWCTAG__twcanon_1ee704_DEFINED
struct _twcanon_1ee704 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */  /* size 8 */
    TwcShmRpcLe head;  /* +0 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */
#endif /* TWCTAG__twcanon_1ee704_DEFINED */

#ifndef TWCTAG__twcanon_1efe0a_DEFINED
#define TWCTAG__twcanon_1efe0a_DEFINED
struct _twcanon_1efe0a {  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */  /* size 8 */
    char * name;  /* +0 */
    int lvl;  /* +4 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */
#endif /* TWCTAG__twcanon_1efe0a_DEFINED */

#ifndef TWCTAG__twcanon_1efe4e_DEFINED
#define TWCTAG__twcanon_1efe4e_DEFINED
struct _twcanon_1efe4e {  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */  /* size 12 */
    GMutex * lock;  /* +0 */
    GSList * thread_infos;  /* +4 */
    TwcGstThreadPriOverride * pri_tab;  /* +8 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */
#endif /* TWCTAG__twcanon_1efe4e_DEFINED */

#ifndef TWCTAG__twcanon_1effa0_DEFINED
#define TWCTAG__twcanon_1effa0_DEFINED
struct _twcanon_1effa0 {  /* ../I2jPipeline/PerfCounters/../I2jTimeKeeper.h:15 */  /* size 56 */
    I2JPipeline * pipeline;  /* +0 */
    GstClockTimeDiff latency;  /* +8 */
    gint sim_vitc;  /* +16 */
    gint trace_flags;  /* +20 */
    HANDLE timerThreadHandle;  /* +24 */
    DWORD timerThreadID;  /* +28 */
    guint num_sims;  /* +32 */
    guint num_jumps;  /* +36 */
    gint last_error;  /* +40 */
    gint abs_last_error;  /* +44 */
    gint cur_vitc;  /* +48 */
    gint raw_vitc;  /* +52 */
};  /* ../I2jPipeline/PerfCounters/../I2jTimeKeeper.h:15 */
#endif /* TWCTAG__twcanon_1effa0_DEFINED */

#ifndef TWCTAG__twcanon_1f0092_DEFINED
#define TWCTAG__twcanon_1f0092_DEFINED
struct _twcanon_1f0092 {  /* ../I2jGstLib/TwcPadMonitor.h:21 */  /* size 64 */
    const char * name;  /* +0 */
    int flags;  /* +4 */
    long long int pts_adj;  /* +8 */
    int buffers;  /* +16 */
    int pooled;  /* +20 */
    GstClockTime last_timestamp;  /* +24 */
    GstClockTime latency;  /* +32 */
    int last_buffers;  /* +40 */
    long long int last_refTime;  /* +48 */
    GstBufferPool * last_pool;  /* +56 */
};  /* ../I2jGstLib/TwcPadMonitor.h:21 */
#endif /* TWCTAG__twcanon_1f0092_DEFINED */

#ifndef TWCTAG__twcanon_1f016a_DEFINED
#define TWCTAG__twcanon_1f016a_DEFINED
struct _twcanon_1f016a {  /* ../I2jGstLib/TwcPadMonitor.h:51 */  /* size 16 */
    GstBin * bin;  /* +0 */
    int max_mons;  /* +4 */
    GSList * stats_probes;  /* +8 */
    TwcPadMonitor * * padMonitors;  /* +12 */
};  /* ../I2jGstLib/TwcPadMonitor.h:51 */
#endif /* TWCTAG__twcanon_1f016a_DEFINED */

#ifndef TWCTAG__twcanon_1f01dd_DEFINED
#define TWCTAG__twcanon_1f01dd_DEFINED
struct _twcanon_1f01dd {  /* ../I2jPipeline/PerfCounters/../I2jHealthMon.h:19 */  /* size 128 */
    long long int ts;  /* +0 */
    long long int tsOs;  /* +8 */
    double memMb;  /* +16 */
    double cpuSecs;  /* +24 */
    int tsInCcErrs;  /* +32 */
    int tsInBufs;  /* +36 */
    int twcDataBits;  /* +40 */
    int twcDataPkts;  /* +44 */
    int vitcMuds;  /* +48 */
    int vitcSims;  /* +52 */
    int vitcJumps;  /* +56 */
    int vidDecFrms;  /* +60 */
    int audDecFrms;  /* +64 */
    int vizFrms;  /* +68 */
    int vidMixerOut;  /* +72 */
    int cirFrms;  /* +76 */
    int cirFrmsOk;  /* +80 */
    int cirSkips;  /* +84 */
    int cirWaits;  /* +88 */
    int cirLates;  /* +92 */
    int cirTooLates;  /* +96 */
    int cirPcrOk;  /* +100 */
    int vidEncFrms;  /* +104 */
    int vidEncFrmsHd;  /* +108 */
    int audEncFrms;  /* +112 */
    int audEncFrmsHd;  /* +116 */
    int tsOutBufs;  /* +120 */
    int udpOutLates;  /* +124 */
};  /* ../I2jPipeline/PerfCounters/../I2jHealthMon.h:19 */
#endif /* TWCTAG__twcanon_1f01dd_DEFINED */

#ifndef TWCTAG__twcanon_1f0428_DEFINED
#define TWCTAG__twcanon_1f0428_DEFINED
struct _twcanon_1f0428 {  /* ../I2jPipeline/PerfCounters/../I2jHealthMon.h:59 */  /* size 264 */
    int latestIx;  /* +0 */
    int n;  /* +4 */
    I2jHealthMonSample samples[2];  /* +8 */
};  /* ../I2jPipeline/PerfCounters/../I2jHealthMon.h:59 */
#endif /* TWCTAG__twcanon_1f0428_DEFINED */

#ifndef TWCTAG__twcanon_1f06d3_DEFINED
#define TWCTAG__twcanon_1f06d3_DEFINED
struct _twcanon_1f06d3 {  /* ../I2jPipeline/PerfCounters/../I2jHealthMon.h:110 */  /* size 760 */
    I2JPipeline * pipeline;  /* +0 */
    unsigned int eventEnableMask;  /* +4 */
    HANDLE timerThreadHandle;  /* +8 */
    DWORD timerThreadID;  /* +12 */
    int numSamples;  /* +16 */
    int latestIx;  /* +20 */
    I2jHealthMonSample samples[2];  /* +24 */
    I2jHealthMonSample data[2];  /* +280 */
    I2jHealthMonSample dataDelta;  /* +536 */
    int numHealthEvents;  /* +664 */
    int numEventsByType[21];  /* +668 */
    int numTsEvents;  /* +752 */
};  /* ../I2jPipeline/PerfCounters/../I2jHealthMon.h:110 */
#endif /* TWCTAG__twcanon_1f06d3_DEFINED */

#ifndef TWCTAG__twcanon_1f07e7_DEFINED
#define TWCTAG__twcanon_1f07e7_DEFINED
struct _twcanon_1f07e7 {  /* ../I2jGstLib/TwcCirrusMon.h:10 */  /* size 60 */
    int samples;  /* +0 */
    int Bypassed;  /* +4 */
    int Frame_count;  /* +8 */
    int Frames_in;  /* +12 */
    int Frames_displayed;  /* +16 */
    int Frame_queue_depth;  /* +20 */
    int Frame_underruns;  /* +24 */
    int Overruns;  /* +28 */
    int Inbound_PCIE_message_count;  /* +32 */
    int Outbound_PCIE_message_count;  /* +36 */
    int PCR_message_count;  /* +40 */
    int DMA_passes;  /* +44 */
    int DMA_min;  /* +48 */
    int DMA_ave;  /* +52 */
    int DMA_max;  /* +56 */
};  /* ../I2jGstLib/TwcCirrusMon.h:10 */
#endif /* TWCTAG__twcanon_1f07e7_DEFINED */

#ifndef TWCTAG__twcanon_1f096a_DEFINED
#define TWCTAG__twcanon_1f096a_DEFINED
struct _twcanon_1f096a {  /* ../I2jGstLib/TwcCirrusMon.h:30 */  /* size 4696 */
    gboolean simulate;  /* +0 */
    guint8 log;  /* +4 */
    TwcCirrusMonStats stats;  /* +8 */
    HANDLE driver_handle;  /* +68 */
    char hb[4096];  /* +72 */
    gboolean got_key;  /* +4168 */
    int val_len;  /* +4172 */
    char key[256];  /* +4176 */
    char val[256];  /* +4432 */
    HANDLE cirrusMonThreadHandle;  /* +4688 */
    DWORD cirrusMonThreadID;  /* +4692 */
};  /* ../I2jGstLib/TwcCirrusMon.h:30 */
#endif /* TWCTAG__twcanon_1f096a_DEFINED */

#ifndef TWCTAG__twcanon_1f0a67_DEFINED
#define TWCTAG__twcanon_1f0a67_DEFINED
struct _twcanon_1f0a67 {  /* ../I2jGstLib/TwcGstUtil.h:27 */  /* size 8 */
    GstBin * bin;  /* +0 */
    GData * subs_list;  /* +4 */
};  /* ../I2jGstLib/TwcGstUtil.h:27 */
#endif /* TWCTAG__twcanon_1f0a67_DEFINED */

#ifndef TWCTAG__twcanon_1f0bd3_DEFINED
#define TWCTAG__twcanon_1f0bd3_DEFINED
struct _twcanon_1f0bd3 {  /* ../I2jGstLib/TwcStarDataBin.h:45 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcStarDataBin.h:45 */
#endif /* TWCTAG__twcanon_1f0bd3_DEFINED */

#ifndef TWCTAG__twcanon_1f1e5b_DEFINED
#define TWCTAG__twcanon_1f1e5b_DEFINED
struct _twcanon_1f1e5b {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_1f1e5b_DEFINED */

#ifndef TWCTAG__twcanon_1f1f20_DEFINED
#define TWCTAG__twcanon_1f1f20_DEFINED
struct _twcanon_1f1f20 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_1f1f20_DEFINED */

#ifndef TWCTAG__twcanon_1f1faf_DEFINED
#define TWCTAG__twcanon_1f1faf_DEFINED
struct _twcanon_1f1faf {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_1f1faf_DEFINED */

#ifndef TWCTAG__twcanon_1f2a07_DEFINED
#define TWCTAG__twcanon_1f2a07_DEFINED
struct _twcanon_1f2a07 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */  /* size 32 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
#endif /* TWCTAG__twcanon_1f2a07_DEFINED */

#ifndef TWCTAG__twcanon_1f2c01_DEFINED
#define TWCTAG__twcanon_1f2c01_DEFINED
struct _twcanon_1f2c01 {  /* ../I2jPipeline/PerfCounters/I2jPcMgr.c:55 */  /* size 96 */
    I2JPipeline * pl;  /* +0 */
    TwcPadMonitor * * padMonitors;  /* +4 */
    gboolean initOk;  /* +8 */
    int lastUpdateTs;  /* +12 */
    unsigned int appConfigBits;  /* +16 */
    TwcMpegTsMux * tsMux;  /* +20 */
    gboolean tsMuxInited;  /* +24 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceApp;  /* +28 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceRpc;  /* +32 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceTsIn;  /* +36 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceDataStream;  /* +40 */
    PERF_COUNTERSET_INSTANCE * ObjectInstancePcr;  /* +44 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceVitc;  /* +48 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceVidDec;  /* +52 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceAudDec;  /* +56 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceViz;  /* +60 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceVideoMixer;  /* +64 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceCirrusOut;  /* +68 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceCirrusBoard;  /* +72 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceVidEnc;  /* +76 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceAudEnc;  /* +80 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceTsMux;  /* +84 */
    PERF_COUNTERSET_INSTANCE * ObjectInstanceTsOut;  /* +88 */
    int numCollects;  /* +92 */
};  /* ../I2jPipeline/PerfCounters/I2jPcMgr.c:55 */
#endif /* TWCTAG__twcanon_1f2c01_DEFINED */

#ifndef TWCTAG__twcanon_1f3808_DEFINED
#define TWCTAG__twcanon_1f3808_DEFINED
struct _twcanon_1f3808 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */  /* size 36 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
#endif /* TWCTAG__twcanon_1f3808_DEFINED */

#ifndef TWCTAG__twcanon_1f38d2_DEFINED
#define TWCTAG__twcanon_1f38d2_DEFINED
struct _twcanon_1f38d2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */  /* size 12 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
#endif /* TWCTAG__twcanon_1f38d2_DEFINED */

#ifndef TWCTAG__twcanon_1f3929_DEFINED
#define TWCTAG__twcanon_1f3929_DEFINED
struct _twcanon_1f3929 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */  /* size 16 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
#endif /* TWCTAG__twcanon_1f3929_DEFINED */

#ifndef TWCTAG__twcanon_1f3989_DEFINED
#define TWCTAG__twcanon_1f3989_DEFINED
struct _twcanon_1f3989 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */  /* size 8 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
#endif /* TWCTAG__twcanon_1f3989_DEFINED */

#ifndef TWCTAG__twcanon_1f39c5_DEFINED
#define TWCTAG__twcanon_1f39c5_DEFINED
struct _twcanon_1f39c5 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */  /* size 12 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
#endif /* TWCTAG__twcanon_1f39c5_DEFINED */

#ifndef TWCTAG__twcanon_1f3a10_DEFINED
#define TWCTAG__twcanon_1f3a10_DEFINED
struct _twcanon_1f3a10 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_1f3a10_DEFINED */

#ifndef TWCTAG__twcanon_1f3a61_DEFINED
#define TWCTAG__twcanon_1f3a61_DEFINED
struct _twcanon_1f3a61 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */  /* size 128 */
    int numFrames;  /* +0 */
    int frameSize;  /* +4 */
    int vidWidth;  /* +8 */
    int vidHeight;  /* +12 */
    int vidOffset;  /* +16 */
    int audOffset;  /* +20 */
    int audChans;  /* +24 */
    volatile int ready[2];  /* +28 */
    TwcVizGstTimestamp timestamp[2];  /* +40 */
    TwcShmQueueMcb frameQMcb;  /* +72 */
    int fastMode;  /* +108 */
    int totVizFrames;  /* +112 */
    int vizConnects;  /* +116 */
    int vizDups;  /* +120 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */
#endif /* TWCTAG__twcanon_1f3a61_DEFINED */

#ifndef TWCTAG__twcanon_1f981f_DEFINED
#define TWCTAG__twcanon_1f981f_DEFINED
struct _twcanon_1f981f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */  /* size 36 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
#endif /* TWCTAG__twcanon_1f981f_DEFINED */

#ifndef TWCTAG__twcanon_1f98e9_DEFINED
#define TWCTAG__twcanon_1f98e9_DEFINED
struct _twcanon_1f98e9 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */  /* size 12 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
#endif /* TWCTAG__twcanon_1f98e9_DEFINED */

#ifndef TWCTAG__twcanon_1f9940_DEFINED
#define TWCTAG__twcanon_1f9940_DEFINED
struct _twcanon_1f9940 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */  /* size 16 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
#endif /* TWCTAG__twcanon_1f9940_DEFINED */

#ifndef TWCTAG__twcanon_1f999b_DEFINED
#define TWCTAG__twcanon_1f999b_DEFINED
struct _twcanon_1f999b {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */  /* size 32 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
#endif /* TWCTAG__twcanon_1f999b_DEFINED */

#ifndef TWCTAG__twcanon_1f99eb_DEFINED
#define TWCTAG__twcanon_1f99eb_DEFINED
struct _twcanon_1f99eb {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */  /* size 8 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
#endif /* TWCTAG__twcanon_1f99eb_DEFINED */

#ifndef TWCTAG__twcanon_1f9a23_DEFINED
#define TWCTAG__twcanon_1f9a23_DEFINED
struct _twcanon_1f9a23 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */  /* size 12 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
#endif /* TWCTAG__twcanon_1f9a23_DEFINED */

#ifndef TWCTAG__twcanon_1f9d0d_DEFINED
#define TWCTAG__twcanon_1f9d0d_DEFINED
struct _twcanon_1f9d0d {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */  /* size 16 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
#endif /* TWCTAG__twcanon_1f9d0d_DEFINED */

#ifndef TWCTAG__twcanon_1f9d5a_DEFINED
#define TWCTAG__twcanon_1f9d5a_DEFINED
struct _twcanon_1f9d5a {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */  /* size 128 */
    int numFrames;  /* +0 */
    int frameSize;  /* +4 */
    int vidWidth;  /* +8 */
    int vidHeight;  /* +12 */
    int vidOffset;  /* +16 */
    int audOffset;  /* +20 */
    int audChans;  /* +24 */
    volatile int ready[2];  /* +28 */
    TwcVizGstTimestamp timestamp[2];  /* +40 */
    TwcShmQueueMcb frameQMcb;  /* +72 */
    int fastMode;  /* +108 */
    int totVizFrames;  /* +112 */
    int vizConnects;  /* +116 */
    int vizDups;  /* +120 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */
#endif /* TWCTAG__twcanon_1f9d5a_DEFINED */

#ifndef TWCTAG__twcanon_1fa600_DEFINED
#define TWCTAG__twcanon_1fa600_DEFINED
struct _twcanon_1fa600 {  /* ../I2jGstLib/TwcTsMpe.h:12 */  /* size 12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};  /* ../I2jGstLib/TwcTsMpe.h:12 */
#endif /* TWCTAG__twcanon_1fa600_DEFINED */

#ifndef TWCTAG__twcanon_1fa65d_DEFINED
#define TWCTAG__twcanon_1fa65d_DEFINED
struct _twcanon_1fa65d {  /* ../I2jGstLib/TwcTsMpe.h:24 */  /* size 132 */
    short unsigned int pid;  /* +0 */
    int maxUdpLen;  /* +4 */
    TwcTsMpeFilter * filters;  /* +8 */
    int numFilters;  /* +12 */
    int expCc;  /* +16 */
    int tpPktRem;  /* +20 */
    unsigned int srcIp;  /* +24 */
    unsigned int dstIp;  /* +28 */
    short unsigned int dstPort;  /* +32 */
    short int udpLen;  /* +34 */
    int udpRem;  /* +36 */
    unsigned char * udpBuf;  /* +40 */
    unsigned char hdrs[64];  /* +44 */
    int numTpPkts;  /* +108 */
    int numTpCcErrors;  /* +112 */
    int numIncomplete;  /* +116 */
    int numBadLen;  /* +120 */
    int numCcErrors;  /* +124 */
    int numGoodUdpPkts;  /* +128 */
};  /* ../I2jGstLib/TwcTsMpe.h:24 */
#endif /* TWCTAG__twcanon_1fa65d_DEFINED */

#ifndef TWCTAG__twcanon_1fa7ec_DEFINED
#define TWCTAG__twcanon_1fa7ec_DEFINED
struct _twcanon_1fa7ec {  /* ../I2jGstLib/TwcTsMpe.h:81 */  /* size 24 */
    int sockTxBufLen;  /* +0 */
    int ttl;  /* +4 */
    int sock;  /* +8 */
    int numGoodTx;  /* +12 */
    int bitsGoodTx;  /* +16 */
    GHashTable * destStats;  /* +20 */
};  /* ../I2jGstLib/TwcTsMpe.h:81 */
#endif /* TWCTAG__twcanon_1fa7ec_DEFINED */

#ifndef TWCTAG__twcanon_1fa878_DEFINED
#define TWCTAG__twcanon_1fa878_DEFINED
struct _twcanon_1fa878 {  /* ../I2jGstLib/TwcTsMpe.h:128 */  /* size 12 */
    const char * fileName;  /* +0 */
    FILE * file;  /* +4 */
    int hdrSent;  /* +8 */
};  /* ../I2jGstLib/TwcTsMpe.h:128 */
#endif /* TWCTAG__twcanon_1fa878_DEFINED */

#ifndef TWCTAG__twcanon_1fa8cb_DEFINED
#define TWCTAG__twcanon_1fa8cb_DEFINED
struct _twcanon_1fa8cb {  /* ../I2jGstLib/TwcTsCcChecker.h:9 */  /* size 73732 */
    unsigned int num_cc_errs;  /* +0 */
    char cc_last[8192];  /* +4 */
    int cc_errs[8192];  /* +8196 */
    int ts_pkts[8192];  /* +40964 */
};  /* ../I2jGstLib/TwcTsCcChecker.h:9 */
#endif /* TWCTAG__twcanon_1fa8cb_DEFINED */

#ifndef TWCTAG__twcanon_1fac17_DEFINED
#define TWCTAG__twcanon_1fac17_DEFINED
struct _twcanon_1fac17 {  /* ../I2jGstLib/TwcTsSrc.h:45 */  /* size 76 */
    struct TwcTsPktHandler_s base;  /* +0 */
    TwcTsSrc * src;  /* +8 */
    GstBuffer * dmx_buf;  /* +12 */
    GstMapInfo dmx_map;  /* +16 */
    guint8 * dmx_p;  /* +68 */
    int dmx_room;  /* +72 */
};  /* ../I2jGstLib/TwcTsSrc.h:45 */
#endif /* TWCTAG__twcanon_1fac17_DEFINED */

#ifndef TWCTAG__twcanon_1faf4c_DEFINED
#define TWCTAG__twcanon_1faf4c_DEFINED
struct _twcanon_1faf4c {  /* ../I2jPipeline/I2jStats.h:43 */  /* size 44 */
    guint32 * ptr[11];  /* +0 */
};  /* ../I2jPipeline/I2jStats.h:43 */
#endif /* TWCTAG__twcanon_1faf4c_DEFINED */

#ifndef TWCTAG__twcanon_1fb00f_DEFINED
#define TWCTAG__twcanon_1fb00f_DEFINED
struct _twcanon_1fb00f {  /* ../I2jGstLib/TwcMpeg.h:25 */  /* size 116 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};  /* ../I2jGstLib/TwcMpeg.h:25 */
#endif /* TWCTAG__twcanon_1fb00f_DEFINED */

#ifndef TWCTAG__twcanon_1fb0ac_DEFINED
#define TWCTAG__twcanon_1fb0ac_DEFINED
struct _twcanon_1fb0ac {  /* ../I2jGstLib/TwcMpeg.h:38 */  /* size 16 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};  /* ../I2jGstLib/TwcMpeg.h:38 */
#endif /* TWCTAG__twcanon_1fb0ac_DEFINED */

#ifndef TWCTAG__twcanon_1fb219_DEFINED
#define TWCTAG__twcanon_1fb219_DEFINED
struct _twcanon_1fb219 {  /* ../I2jGstLib/TwcCcQueue.h:16 */  /* size 128 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};  /* ../I2jGstLib/TwcCcQueue.h:16 */
#endif /* TWCTAG__twcanon_1fb219_DEFINED */

#ifndef TWCTAG__twcanon_1fb26b_DEFINED
#define TWCTAG__twcanon_1fb26b_DEFINED
struct _twcanon_1fb26b {  /* ../I2jGstLib/TwcCcQueue.h:80 */  /* size 40 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};  /* ../I2jGstLib/TwcCcQueue.h:80 */
#endif /* TWCTAG__twcanon_1fb26b_DEFINED */

#ifndef TWCTAG__twcanon_1fb877_DEFINED
#define TWCTAG__twcanon_1fb877_DEFINED
struct _twcanon_1fb877 {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */  /* size 40 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
#endif /* TWCTAG__twcanon_1fb877_DEFINED */

#ifndef TWCTAG__twcanon_1fb8ca_DEFINED
#define TWCTAG__twcanon_1fb8ca_DEFINED
struct _twcanon_1fb8ca {  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */  /* size 24 */
    TwcA52MetaQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    long long int delayNs;  /* +16 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */
#endif /* TWCTAG__twcanon_1fb8ca_DEFINED */

#ifndef TWCTAG__twcanon_1fc5a8_DEFINED
#define TWCTAG__twcanon_1fc5a8_DEFINED
struct _twcanon_1fc5a8 {  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */  /* size 12 */
    GstElement * aud_frame_queue;  /* +0 */
    GstElement * aud_level;  /* +4 */
    GstElement * aud_niel_enc;  /* +8 */
};  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */
#endif /* TWCTAG__twcanon_1fc5a8_DEFINED */

#ifndef TWCTAG__twcanon_1fc743_DEFINED
#define TWCTAG__twcanon_1fc743_DEFINED
struct _twcanon_1fc743 {  /* ../I2jGstLib/TwcCcDebug.h:9 */  /* size 8 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};  /* ../I2jGstLib/TwcCcDebug.h:9 */
#endif /* TWCTAG__twcanon_1fc743_DEFINED */

#ifndef TWCTAG__twcanon_1fc77d_DEFINED
#define TWCTAG__twcanon_1fc77d_DEFINED
struct _twcanon_1fc77d {  /* ../I2jGstLib/TwcMpegUserData.h:15 */  /* size 216 */
    VBIData_t vbi;  /* +0 */
    GstClockTime pts_last;  /* +120 */
    GstClockTime pts_next;  /* +128 */
    GstClockTime pts_next_raw;  /* +136 */
    GstClockTime dur_next_raw;  /* +144 */
    TwcPtsAndVitc curPtsAndVitc;  /* +152 */
    GstClockTime pts_last_frame;  /* +168 */
    guint8 top_field_first;  /* +176 */
    guint8 repeat_first_field;  /* +177 */
    GstElement * videoParser;  /* +180 */
    GMutex * lock;  /* +184 */
    int trace_level;  /* +188 */
    int num_vitc;  /* +192 */
    int num_cc;  /* +196 */
    TwcCcQueueSrc * ccQueueSrc;  /* +200 */
    TwcCcDebug ccDebug;  /* +204 */
    int num_cc_in_frame;  /* +212 */
};  /* ../I2jGstLib/TwcMpegUserData.h:15 */
#endif /* TWCTAG__twcanon_1fc77d_DEFINED */

#ifndef TWCTAG__twcanon_1fc8c5_DEFINED
#define TWCTAG__twcanon_1fc8c5_DEFINED
struct _twcanon_1fc8c5 {  /* ../I2jGstLib/TwcH264Sei.h:27 */  /* size 184 */
    VBIData_t vbi;  /* +0 */
    TwcPtsAndVitc curPtsAndVitc;  /* +120 */
    GstClockTime pts_last_frame;  /* +136 */
    int fields;  /* +144 */
    GstElement * videoParser;  /* +148 */
    GMutex * lock;  /* +152 */
    int trace_level;  /* +156 */
    int num_vitc;  /* +160 */
    int num_cc;  /* +164 */
    TwcCcQueueSrc * ccQueueSrc;  /* +168 */
    TwcCcDebug ccDebug;  /* +172 */
};  /* ../I2jGstLib/TwcH264Sei.h:27 */
#endif /* TWCTAG__twcanon_1fc8c5_DEFINED */

#ifndef TWCTAG__twcanon_1fca1e_DEFINED
#define TWCTAG__twcanon_1fca1e_DEFINED
struct _twcanon_1fca1e {  /* ../I2jGstLib/TwcPcr.h:15 */  /* size 64 */
    int trace_level;  /* +0 */
    int pcrPid;  /* +4 */
    GstElement * demux;  /* +8 */
    gboolean sendToDriver;  /* +12 */
    TwcStreamClock * twcStreamClock;  /* +16 */
    HANDLE driver_handle;  /* +20 */
    gint64 skewAccum;  /* +24 */
    gint logCount;  /* +32 */
    gint64 lastPcr;  /* +40 */
    guint32 nCallbacks;  /* +48 */
    guint32 nGoodDriver;  /* +52 */
    gint32 nBadDriver;  /* +56 */
    gint32 skewUs;  /* +60 */
};  /* ../I2jGstLib/TwcPcr.h:15 */
#endif /* TWCTAG__twcanon_1fca1e_DEFINED */

#ifndef TWCTAG__twcanon_1fcb27_DEFINED
#define TWCTAG__twcanon_1fcb27_DEFINED
struct _twcanon_1fcb27 {  /* ../I2jGstLib/TwcTelnet.h:9 */  /* size 44 */
    short int port;  /* +0 */
    int doEcho;  /* +4 */
    void (*HandleCommand)(unsigned char * , char * );  /* +8 */
    void (*ConnectStatus)(unsigned char * , gboolean );  /* +12 */
    unsigned char * clientPtr;  /* +16 */
    SOCKET listenSocket;  /* +20 */
    SOCKET ioSocket;  /* +24 */
    char * lineBuf;  /* +28 */
    int lineIndex;  /* +32 */
    HANDLE telnetThreadHandle;  /* +36 */
    DWORD telnetThreadID;  /* +40 */
};  /* ../I2jGstLib/TwcTelnet.h:9 */
#endif /* TWCTAG__twcanon_1fcb27_DEFINED */

#ifndef TWCTAG__twcanon_1fcdf2_DEFINED
#define TWCTAG__twcanon_1fcdf2_DEFINED
struct _twcanon_1fcdf2 {  /* ../I2jGstLib/TwcLog.h:13 */  /* size 32 */
    TwcLog * log;  /* +0 */
    GPrintFunc print_func;  /* +4 */
    int pipe_fds[2];  /* +8 */
    int orig_fd;  /* +16 */
    FILE * orig_file;  /* +20 */
    HANDLE threadHandle;  /* +24 */
    DWORD threadID;  /* +28 */
};  /* ../I2jGstLib/TwcLog.h:13 */
#endif /* TWCTAG__twcanon_1fcdf2_DEFINED */

#ifndef TWCTAG__twcanon_1fd1bd_DEFINED
#define TWCTAG__twcanon_1fd1bd_DEFINED
struct _twcanon_1fd1bd {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */  /* size 56 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
#endif /* TWCTAG__twcanon_1fd1bd_DEFINED */

#ifndef TWCTAG__twcanon_1fdc21_DEFINED
#define TWCTAG__twcanon_1fdc21_DEFINED
struct _twcanon_1fdc21 {  /* ../I2jGstLib/TwcTsEsSrc.h:65 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:65 */
#endif /* TWCTAG__twcanon_1fdc21_DEFINED */

#ifndef TWCTAG__twcanon_1fe13a_DEFINED
#define TWCTAG__twcanon_1fe13a_DEFINED
struct _twcanon_1fe13a {  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */  /* size 20 */
    int tsIx;  /* +0 */
    int pgmKey;  /* +4 */
    int pgmNo;  /* +8 */
    int vidPid;  /* +12 */
    int audPid;  /* +16 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */
#endif /* TWCTAG__twcanon_1fe13a_DEFINED */

#ifndef TWCTAG__twcanon_1fe1a9_DEFINED
#define TWCTAG__twcanon_1fe1a9_DEFINED
struct _twcanon_1fe1a9 {  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */  /* size 64 */
    TwcTsPgmMgr * pgmMgr;  /* +0 */
    TwcTsPgmMgrPgmPrms * pgmPrms;  /* +4 */
    TwcTsPgmMgrTs * ts;  /* +8 */
    GstPad * vidIsPad;  /* +12 */
    GstPad * audIsPad;  /* +16 */
    gboolean isH264;  /* +20 */
    gulong vidProbe;  /* +24 */
    GstPad * vidInPad;  /* +28 */
    GstPad * audInPad;  /* +32 */
    GstElement * vidParser;  /* +36 */
    int vidLinkedPid;  /* +40 */
    int audLinkedPid;  /* +44 */
    int dpiLinkedPid;  /* +48 */
    int vidFrames;  /* +52 */
    int vidFramesLast;  /* +56 */
    int vidFrameRate;  /* +60 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */
#endif /* TWCTAG__twcanon_1fe1a9_DEFINED */

#ifndef TWCTAG__twcanon_1fe316_DEFINED
#define TWCTAG__twcanon_1fe316_DEFINED
struct _twcanon_1fe316 {  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */  /* size 4 */
    TwcTsEsSrc * tsEsSrc;  /* +0 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */
#endif /* TWCTAG__twcanon_1fe316_DEFINED */

#ifndef TWCTAG__twcanon_1fe8f7_DEFINED
#define TWCTAG__twcanon_1fe8f7_DEFINED
struct _twcanon_1fe8f7 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */  /* size 16 */
    GstElement * vid_inp_sel;  /* +0 */
    GstPad * vid_pad;  /* +4 */
    GstElement * aud_inp_sel;  /* +8 */
    GstPad * aud_pad;  /* +12 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:21 */
#endif /* TWCTAG__twcanon_1fe8f7_DEFINED */

#ifndef TWCTAG__twcanon_1fe964_DEFINED
#define TWCTAG__twcanon_1fe964_DEFINED
struct _twcanon_1fe964 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */  /* size 56 */
    int frame_width;  /* +0 */
    int frame_height;  /* +4 */
    int aspectNum;  /* +8 */
    int aspectDen;  /* +12 */
    int decOpts;  /* +16 */
    GstCaps * vid_out_caps;  /* +20 */
    GstCaps * aud_caps;  /* +24 */
    int bcstPgm;  /* +28 */
    int videoScaleOpt;  /* +32 */
    int useVideoBox;  /* +36 */
    int bcstAudio;  /* +40 */
    int downMixOpt;  /* +44 */
    int h264;  /* +48 */
    TwcCcQueue * ccQueue;  /* +52 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:33 */
#endif /* TWCTAG__twcanon_1fe964_DEFINED */

#ifndef TWCTAG__twcanon_1fec50_DEFINED
#define TWCTAG__twcanon_1fec50_DEFINED
struct _twcanon_1fec50 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */  /* size 16 */
    int fc;  /* +0 */
    int rqType;  /* +4 */
    int rqId;  /* +8 */
    unsigned char * clientId;  /* +12 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */
#endif /* TWCTAG__twcanon_1fec50_DEFINED */

#ifndef TWCTAG__twcanon_1fecb0_DEFINED
#define TWCTAG__twcanon_1fecb0_DEFINED
struct _twcanon_1fecb0 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */  /* size 28 */
    TwcShmRpcRqBase base;  /* +0 */
    unsigned char timeSource;  /* +16 */
    unsigned char timerOp;  /* +17 */
    unsigned char nu1[2];  /* +18 */
    unsigned int time;  /* +20 */
    unsigned int handle;  /* +24 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */
#endif /* TWCTAG__twcanon_1fecb0_DEFINED */

#ifndef TWCTAG__twcanon_1fed35_DEFINED
#define TWCTAG__twcanon_1fed35_DEFINED
struct _twcanon_1fed35 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */  /* size 32 */
    TwcShmRpcTimerRqInfo tmrBase;  /* +0 */
    unsigned int expTime;  /* +28 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */
#endif /* TWCTAG__twcanon_1fed35_DEFINED */

#ifndef TWCTAG__twcanon_1ff370_DEFINED
#define TWCTAG__twcanon_1ff370_DEFINED
struct _twcanon_1ff370 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */  /* size 12 */
    TwcShmRpcRqLe * free;  /* +0 */
    int rqId;  /* +4 */
    int mallocs;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */
#endif /* TWCTAG__twcanon_1ff370_DEFINED */

#ifndef TWCTAG__twcanon_1ff3c3_DEFINED
#define TWCTAG__twcanon_1ff3c3_DEFINED
struct _twcanon_1ff3c3 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */  /* size 8 */
    TwcShmRpcLe head;  /* +0 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */
#endif /* TWCTAG__twcanon_1ff3c3_DEFINED */

#ifndef TWCTAG__twcanon_200a98_DEFINED
#define TWCTAG__twcanon_200a98_DEFINED
struct _twcanon_200a98 {  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */  /* size 8 */
    char * name;  /* +0 */
    int lvl;  /* +4 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */
#endif /* TWCTAG__twcanon_200a98_DEFINED */

#ifndef TWCTAG__twcanon_200adc_DEFINED
#define TWCTAG__twcanon_200adc_DEFINED
struct _twcanon_200adc {  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */  /* size 12 */
    GMutex * lock;  /* +0 */
    GSList * thread_infos;  /* +4 */
    TwcGstThreadPriOverride * pri_tab;  /* +8 */
};  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */
#endif /* TWCTAG__twcanon_200adc_DEFINED */

#ifndef TWCTAG__twcanon_200c2e_DEFINED
#define TWCTAG__twcanon_200c2e_DEFINED
struct _twcanon_200c2e {  /* ../I2jPipeline/I2jTimeKeeper.h:15 */  /* size 56 */
    I2JPipeline * pipeline;  /* +0 */
    GstClockTimeDiff latency;  /* +8 */
    gint sim_vitc;  /* +16 */
    gint trace_flags;  /* +20 */
    HANDLE timerThreadHandle;  /* +24 */
    DWORD timerThreadID;  /* +28 */
    guint num_sims;  /* +32 */
    guint num_jumps;  /* +36 */
    gint last_error;  /* +40 */
    gint abs_last_error;  /* +44 */
    gint cur_vitc;  /* +48 */
    gint raw_vitc;  /* +52 */
};  /* ../I2jPipeline/I2jTimeKeeper.h:15 */
#endif /* TWCTAG__twcanon_200c2e_DEFINED */

#ifndef TWCTAG__twcanon_200d98_DEFINED
#define TWCTAG__twcanon_200d98_DEFINED
struct _twcanon_200d98 {  /* ../I2jGstLib/TwcPadMonitor.h:21 */  /* size 64 */
    const char * name;  /* +0 */
    int flags;  /* +4 */
    long long int pts_adj;  /* +8 */
    int buffers;  /* +16 */
    int pooled;  /* +20 */
    GstClockTime last_timestamp;  /* +24 */
    GstClockTime latency;  /* +32 */
    int last_buffers;  /* +40 */
    long long int last_refTime;  /* +48 */
    GstBufferPool * last_pool;  /* +56 */
};  /* ../I2jGstLib/TwcPadMonitor.h:21 */
#endif /* TWCTAG__twcanon_200d98_DEFINED */

#ifndef TWCTAG__twcanon_200e70_DEFINED
#define TWCTAG__twcanon_200e70_DEFINED
struct _twcanon_200e70 {  /* ../I2jGstLib/TwcPadMonitor.h:51 */  /* size 16 */
    GstBin * bin;  /* +0 */
    int max_mons;  /* +4 */
    GSList * stats_probes;  /* +8 */
    TwcPadMonitor * * padMonitors;  /* +12 */
};  /* ../I2jGstLib/TwcPadMonitor.h:51 */
#endif /* TWCTAG__twcanon_200e70_DEFINED */

#ifndef TWCTAG__twcanon_200ee3_DEFINED
#define TWCTAG__twcanon_200ee3_DEFINED
struct _twcanon_200ee3 {  /* ../I2jPipeline/I2jHealthMon.h:19 */  /* size 128 */
    long long int ts;  /* +0 */
    long long int tsOs;  /* +8 */
    double memMb;  /* +16 */
    double cpuSecs;  /* +24 */
    int tsInCcErrs;  /* +32 */
    int tsInBufs;  /* +36 */
    int twcDataBits;  /* +40 */
    int twcDataPkts;  /* +44 */
    int vitcMuds;  /* +48 */
    int vitcSims;  /* +52 */
    int vitcJumps;  /* +56 */
    int vidDecFrms;  /* +60 */
    int audDecFrms;  /* +64 */
    int vizFrms;  /* +68 */
    int vidMixerOut;  /* +72 */
    int cirFrms;  /* +76 */
    int cirFrmsOk;  /* +80 */
    int cirSkips;  /* +84 */
    int cirWaits;  /* +88 */
    int cirLates;  /* +92 */
    int cirTooLates;  /* +96 */
    int cirPcrOk;  /* +100 */
    int vidEncFrms;  /* +104 */
    int vidEncFrmsHd;  /* +108 */
    int audEncFrms;  /* +112 */
    int audEncFrmsHd;  /* +116 */
    int tsOutBufs;  /* +120 */
    int udpOutLates;  /* +124 */
};  /* ../I2jPipeline/I2jHealthMon.h:19 */
#endif /* TWCTAG__twcanon_200ee3_DEFINED */

#ifndef TWCTAG__twcanon_20112e_DEFINED
#define TWCTAG__twcanon_20112e_DEFINED
struct _twcanon_20112e {  /* ../I2jPipeline/I2jHealthMon.h:59 */  /* size 264 */
    int latestIx;  /* +0 */
    int n;  /* +4 */
    I2jHealthMonSample samples[2];  /* +8 */
};  /* ../I2jPipeline/I2jHealthMon.h:59 */
#endif /* TWCTAG__twcanon_20112e_DEFINED */

#ifndef TWCTAG__twcanon_2013d9_DEFINED
#define TWCTAG__twcanon_2013d9_DEFINED
struct _twcanon_2013d9 {  /* ../I2jPipeline/I2jHealthMon.h:110 */  /* size 760 */
    I2JPipeline * pipeline;  /* +0 */
    unsigned int eventEnableMask;  /* +4 */
    HANDLE timerThreadHandle;  /* +8 */
    DWORD timerThreadID;  /* +12 */
    int numSamples;  /* +16 */
    int latestIx;  /* +20 */
    I2jHealthMonSample samples[2];  /* +24 */
    I2jHealthMonSample data[2];  /* +280 */
    I2jHealthMonSample dataDelta;  /* +536 */
    int numHealthEvents;  /* +664 */
    int numEventsByType[21];  /* +668 */
    int numTsEvents;  /* +752 */
};  /* ../I2jPipeline/I2jHealthMon.h:110 */
#endif /* TWCTAG__twcanon_2013d9_DEFINED */

#ifndef TWCTAG__twcanon_2014e1_DEFINED
#define TWCTAG__twcanon_2014e1_DEFINED
struct _twcanon_2014e1 {  /* ../I2jGstLib/TwcCirrusMon.h:10 */  /* size 60 */
    int samples;  /* +0 */
    int Bypassed;  /* +4 */
    int Frame_count;  /* +8 */
    int Frames_in;  /* +12 */
    int Frames_displayed;  /* +16 */
    int Frame_queue_depth;  /* +20 */
    int Frame_underruns;  /* +24 */
    int Overruns;  /* +28 */
    int Inbound_PCIE_message_count;  /* +32 */
    int Outbound_PCIE_message_count;  /* +36 */
    int PCR_message_count;  /* +40 */
    int DMA_passes;  /* +44 */
    int DMA_min;  /* +48 */
    int DMA_ave;  /* +52 */
    int DMA_max;  /* +56 */
};  /* ../I2jGstLib/TwcCirrusMon.h:10 */
#endif /* TWCTAG__twcanon_2014e1_DEFINED */

#ifndef TWCTAG__twcanon_201664_DEFINED
#define TWCTAG__twcanon_201664_DEFINED
struct _twcanon_201664 {  /* ../I2jGstLib/TwcCirrusMon.h:30 */  /* size 4696 */
    gboolean simulate;  /* +0 */
    guint8 log;  /* +4 */
    TwcCirrusMonStats stats;  /* +8 */
    HANDLE driver_handle;  /* +68 */
    char hb[4096];  /* +72 */
    gboolean got_key;  /* +4168 */
    int val_len;  /* +4172 */
    char key[256];  /* +4176 */
    char val[256];  /* +4432 */
    HANDLE cirrusMonThreadHandle;  /* +4688 */
    DWORD cirrusMonThreadID;  /* +4692 */
};  /* ../I2jGstLib/TwcCirrusMon.h:30 */
#endif /* TWCTAG__twcanon_201664_DEFINED */

#ifndef TWCTAG__twcanon_201761_DEFINED
#define TWCTAG__twcanon_201761_DEFINED
struct _twcanon_201761 {  /* ../I2jGstLib/TwcGstUtil.h:27 */  /* size 8 */
    GstBin * bin;  /* +0 */
    GData * subs_list;  /* +4 */
};  /* ../I2jGstLib/TwcGstUtil.h:27 */
#endif /* TWCTAG__twcanon_201761_DEFINED */

#ifndef TWCTAG__twcanon_2018cd_DEFINED
#define TWCTAG__twcanon_2018cd_DEFINED
struct _twcanon_2018cd {  /* ../I2jGstLib/TwcStarDataBin.h:45 */  /* size 12 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};  /* ../I2jGstLib/TwcStarDataBin.h:45 */
#endif /* TWCTAG__twcanon_2018cd_DEFINED */

#ifndef TWCTAG__twcanon_202ba2_DEFINED
#define TWCTAG__twcanon_202ba2_DEFINED
struct _twcanon_202ba2 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */  /* size 16 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
#endif /* TWCTAG__twcanon_202ba2_DEFINED */

#ifndef TWCTAG__twcanon_202c67_DEFINED
#define TWCTAG__twcanon_202c67_DEFINED
struct _twcanon_202c67 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */  /* size 40 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
#endif /* TWCTAG__twcanon_202c67_DEFINED */

#ifndef TWCTAG__twcanon_202cf0_DEFINED
#define TWCTAG__twcanon_202cf0_DEFINED
struct _twcanon_202cf0 {  /* ../I2jGstLib/TwcFrameTestData.h:9 */  /* size 3 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};  /* ../I2jGstLib/TwcFrameTestData.h:9 */
#endif /* TWCTAG__twcanon_202cf0_DEFINED */

#ifndef TWCTAG__twcanon_203748_DEFINED
#define TWCTAG__twcanon_203748_DEFINED
struct _twcanon_203748 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */  /* size 32 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
#endif /* TWCTAG__twcanon_203748_DEFINED */

#ifndef TWCTAG__twcanon_204328_DEFINED
#define TWCTAG__twcanon_204328_DEFINED
struct _twcanon_204328 {  /* ../I2jGstLib/TwcCirrusExerciser.h:11 */  /* size 28 */
    HANDLE hDevice;  /* +0 */
    HANDLE ThreadHandle;  /* +4 */
    DWORD ThreadID;  /* +8 */
    int Args[3];  /* +12 */
    int SleepMs;  /* +24 */
};  /* ../I2jGstLib/TwcCirrusExerciser.h:11 */
#endif /* TWCTAG__twcanon_204328_DEFINED */

#ifndef TWCTAG__twcanon_2045bc_DEFINED
#define TWCTAG__twcanon_2045bc_DEFINED
struct _twcanon_2045bc {  /* ../I2jPipeline/I2JPipeline.c:652 */  /* size 8 */
    const char * name;  /* +0 */
    const int vidFmt;  /* +4 */
};  /* ../I2jPipeline/I2JPipeline.c:652 */
#endif /* TWCTAG__twcanon_2045bc_DEFINED */

#ifndef TWCTAG__twcanon_2045f9_DEFINED
#define TWCTAG__twcanon_2045f9_DEFINED
struct _twcanon_2045f9 {  /* ../I2jPipeline/I2JPipeline.c:726 */  /* size 16 */
    const char * name;  /* +0 */
    int * p;  /* +4 */
    int dfltVal;  /* +8 */
    int opts;  /* +12 */
};  /* ../I2jPipeline/I2JPipeline.c:726 */
#endif /* TWCTAG__twcanon_2045f9_DEFINED */

#ifndef TWCTAG__twcanon_a79fd_DEFINED
#define TWCTAG__twcanon_a79fd_DEFINED
enum _twcanon_a79fd {
    GST_INPUT_SELECTOR_SYNC_MODE_ACTIVE_SEGMENT = 0,
    GST_INPUT_SELECTOR_SYNC_MODE_CLOCK = 1,
};  /* ../I2jGstLib/TwcInputSelector.h:66 */
#endif /* TWCTAG__twcanon_a79fd_DEFINED */

#ifndef TWCTAG__twcanon_1343fd_DEFINED
#define TWCTAG__twcanon_1343fd_DEFINED
enum _twcanon_1343fd {
    VIDEO_MIXER2_BACKGROUND_CHECKER = 0,
    VIDEO_MIXER2_BACKGROUND_BLACK = 1,
    VIDEO_MIXER2_BACKGROUND_WHITE = 2,
    VIDEO_MIXER2_BACKGROUND_TRANSPARENT = 3,
};  /* ../I2jGstLib/TwcVideoMixer.h:67 */
#endif /* TWCTAG__twcanon_1343fd_DEFINED */

#ifndef TWCTAG__twcanon_1bf85c_DEFINED
#define TWCTAG__twcanon_1bf85c_DEFINED
enum _twcanon_1bf85c {
    I2jUseGfxOpt_None = 0,
    I2jUseGfxOpt_GfxSrc = 1,
    I2jUseGfxOpt_ = 2,
};  /* ../I2jPipeline/I2JPipeline.h:92 */
#endif /* TWCTAG__twcanon_1bf85c_DEFINED */

#ifndef TWCTAG__twcanon_203976_DEFINED
#define TWCTAG__twcanon_203976_DEFINED
enum _twcanon_203976 {
    I2jVidFmt_Sd = 1,
    I2jVidFmt_Hd = 2,
    I2jVidFmt_HdAndSd = 4,
    I2jVidFmt_HdToSd = 8,
    I2jVidFmt_SdWide = 16,
    I2jVidFmt_Sd704 = 32,
    I2jVidFmt_ = 33,
};  /* ../I2jPipeline/I2JPipeline.h:105 */
#endif /* TWCTAG__twcanon_203976_DEFINED */

#ifndef TWCTAG__twcanon_18d91e_DEFINED
#define TWCTAG__twcanon_18d91e_DEFINED
enum _twcanon_18d91e {
    _ICONV_UNKNOWN = -1,
    _ICONV_ISO8859_1 = 0,
    _ICONV_ISO8859_2 = 1,
    _ICONV_ISO8859_3 = 2,
    _ICONV_ISO8859_4 = 3,
    _ICONV_ISO8859_5 = 4,
    _ICONV_ISO8859_6 = 5,
    _ICONV_ISO8859_7 = 6,
    _ICONV_ISO8859_8 = 7,
    _ICONV_ISO8859_9 = 8,
    _ICONV_ISO8859_10 = 9,
    _ICONV_ISO8859_11 = 10,
    _ICONV_ISO8859_12 = 11,
    _ICONV_ISO8859_13 = 12,
    _ICONV_ISO8859_14 = 13,
    _ICONV_ISO8859_15 = 14,
    _ICONV_ISO10646_UC2 = 15,
    _ICONV_EUC_KR = 16,
    _ICONV_GB2312 = 17,
    _ICONV_UTF_16BE = 18,
    _ICONV_ISO10646_UTF8 = 19,
    _ICONV_ISO6937 = 20,
    _ICONV_MAX = 21,
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:140 */
#endif /* TWCTAG__twcanon_18d91e_DEFINED */

#ifndef TWCTAG__twcanon_182e53_DEFINED
#define TWCTAG__twcanon_182e53_DEFINED
enum _twcanon_182e53 {
    BASE_MODE_SCANNING = 0,
    BASE_MODE_SEEKING = 1,
    BASE_MODE_STREAMING = 2,
    BASE_MODE_PUSHING = 3,
};  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:102 */
#endif /* TWCTAG__twcanon_182e53_DEFINED */

#ifndef TWCTAG__twcanon_182920_DEFINED
#define TWCTAG__twcanon_182920_DEFINED
enum _twcanon_182920 {
    PACKET_BAD = 0,
    PACKET_OK = 1,
    PACKET_NEED_MORE = 2,
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:176 */
#endif /* TWCTAG__twcanon_182920_DEFINED */

#ifndef TWCTAG__twcanon_19f3f9_DEFINED
#define TWCTAG__twcanon_19f3f9_DEFINED
enum _twcanon_19f3f9 {
    PES_FIELD_ID_TOP_ONLY = 0,
    PES_FIELD_ID_BOTTOM_ONLY = 1,
    PES_FIELD_ID_COMPLETE_FRAME = 16,
    PES_FIELD_ID_INVALID = 17,
};  /* ../I2jGstLib/mpegtsdemux/pesparse.h:51 */
#endif /* TWCTAG__twcanon_19f3f9_DEFINED */

#ifndef TWCTAG__twcanon_19f2a7_DEFINED
#define TWCTAG__twcanon_19f2a7_DEFINED
enum _twcanon_19f2a7 {
    PES_FLAG_PRIORITY = 8,
    PES_FLAG_DATA_ALIGNMENT = 4,
    PES_FLAG_COPYRIGHT = 2,
    PES_FLAG_ORIGINAL_OR_COPY = 1,
};  /* ../I2jGstLib/mpegtsdemux/pesparse.h:34 */
#endif /* TWCTAG__twcanon_19f2a7_DEFINED */

#ifndef TWCTAG__twcanon_19f47c_DEFINED
#define TWCTAG__twcanon_19f47c_DEFINED
enum _twcanon_19f47c {
    PES_PARSING_OK = 0,
    PES_PARSING_BAD = 1,
    PES_PARSING_NEED_MORE = 2,
};  /* ../I2jGstLib/mpegtsdemux/pesparse.h:57 */
#endif /* TWCTAG__twcanon_19f47c_DEFINED */

#ifndef TWCTAG__twcanon_19f325_DEFINED
#define TWCTAG__twcanon_19f325_DEFINED
enum _twcanon_19f325 {
    PES_TRICK_MODE_FAST_FORWARD = 0,
    PES_TRICK_MODE_SLOW_MOTION = 1,
    PES_TRICK_MODE_FREEZE_FRAME = 16,
    PES_TRICK_MODE_FAST_REVERSE = 17,
    PES_TRICK_MODE_SLOW_REVERSE = 256,
    PES_TRICK_MODE_INVALID = 4095,
};  /* ../I2jGstLib/mpegtsdemux/pesparse.h:44 */
#endif /* TWCTAG__twcanon_19f325_DEFINED */

#ifndef TWCTAG__twcanon_1a64a9_DEFINED
#define TWCTAG__twcanon_1a64a9_DEFINED
enum _twcanon_1a64a9 {
    PENDING_PACKET_EMPTY = 0,
    PENDING_PACKET_HEADER = 1,
    PENDING_PACKET_BUFFER = 2,
    PENDING_PACKET_DISCONT = 3,
};  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:110 */
#endif /* TWCTAG__twcanon_1a64a9_DEFINED */

#ifndef TWCTAG_TsMuxStreamBuffer_DEFINED
#define TWCTAG_TsMuxStreamBuffer_DEFINED
/* DWARF has only the incomplete declaration (tsmuxstream.h:91); the body is
 * private to src/tsmuxstream.c, as in upstream gst-plugins-bad. */
struct TsMuxStreamBuffer;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:91 */
#endif /* TWCTAG_TsMuxStreamBuffer_DEFINED */

#ifndef TWCTAG_TsMuxStreamState_DEFINED
#define TWCTAG_TsMuxStreamState_DEFINED
enum TsMuxStreamState {
    TSMUX_STREAM_STATE_HEADER = 0,
    TSMUX_STREAM_STATE_PACKET = 1,
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:90 */
#endif /* TWCTAG_TsMuxStreamState_DEFINED */

#ifndef TWCTAG_TsMuxStreamType_DEFINED
#define TWCTAG_TsMuxStreamType_DEFINED
enum TsMuxStreamType {
    TSMUX_ST_RESERVED = 0,
    TSMUX_ST_VIDEO_MPEG1 = 1,
    TSMUX_ST_VIDEO_MPEG2 = 2,
    TSMUX_ST_AUDIO_MPEG1 = 3,
    TSMUX_ST_AUDIO_MPEG2 = 4,
    TSMUX_ST_PRIVATE_SECTIONS = 5,
    TSMUX_ST_PRIVATE_DATA = 6,
    TSMUX_ST_MHEG = 7,
    TSMUX_ST_DSMCC = 8,
    TSMUX_ST_H222_1 = 9,
    TSMUX_ST_AUDIO_AAC = 15,
    TSMUX_ST_VIDEO_MPEG4 = 16,
    TSMUX_ST_VIDEO_H264 = 27,
    TSMUX_ST_PS_AUDIO_AC3 = 129,
    TSMUX_ST_PS_AUDIO_DTS = 138,
    TSMUX_ST_PS_AUDIO_LPCM = 139,
    TSMUX_ST_PS_DVB_SUBPICTURE = 140,
    TSMUX_ST_PS_TELETEXT = 141,
    TSMUX_ST_PS_DVD_SUBPICTURE = 255,
    TSMUX_ST_VIDEO_DIRAC = 209,
    TSMUX_ST_TWC_DPI = 210,
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:89 */
#endif /* TWCTAG_TsMuxStreamType_DEFINED */

#ifndef TWCTAG__twcanon_1b8f79_DEFINED
#define TWCTAG__twcanon_1b8f79_DEFINED
enum _twcanon_1b8f79 {
    TwcDecodeBinIn_Decode = 16,
    TwcDecodeBinIn_File = 16,
    TwcDecodeBinIn_Udp = 17,
    TwcDecodeBinIn_Bars = 2,
    TwcDecodeBinIn_Yuv = 3,
    TwcDecodeBinIn_None = 4,
    TwcDecodeBinIn_ = 5,
};  /* ../I2jGstLib/TwcDecodeBin.h:22 */
#endif /* TWCTAG__twcanon_1b8f79_DEFINED */

#ifndef TWCTAG__twcanon_b2a5b_DEFINED
#define TWCTAG__twcanon_b2a5b_DEFINED
enum _twcanon_b2a5b {
    TwcDecodeBinInOpt_UseTsSrc = 1,
    TwcDecodeBinInOpt_UseDolbyAc3 = 2,
    TwcDecodeBinInOpt_FillGaps = 4,
    TwcDecodeBinInOpt_ = 5,
};  /* ../I2jGstLib/TwcDecodeBin.h:42 */
#endif /* TWCTAG__twcanon_b2a5b_DEFINED */

#ifndef TWCTAG__twcanon_a301b_DEFINED
#define TWCTAG__twcanon_a301b_DEFINED
enum _twcanon_a301b {
    TwcDecodeBinPt_Video = 0,
    TwcDecodeBinPt_Audio = 1,
    TwcDecodeBinPt_Dpi = 2,
    TwcDecodeBinPt_ = 3,
};  /* ../I2jGstLib/TwcDecodeBin.h:63 */
#endif /* TWCTAG__twcanon_a301b_DEFINED */

#ifndef TWCTAG__twcanon_1b2307_DEFINED
#define TWCTAG__twcanon_1b2307_DEFINED
enum _twcanon_1b2307 {
    TwcEmAudioMgrSrc_DownMix = 0,
    TwcEmAudioMgrSrc_EM = 1,
    TwcEmAudioMgrSrc_Tone = 2,
    TwcEmAudioMgrSrc_Auto = 3,
    TwcEmAudioMgrSrc_ = 4,
};  /* ../I2jGstLib/TwcEmAudioMgr.h:20 */
#endif /* TWCTAG__twcanon_1b2307_DEFINED */

#ifndef TWCTAG__twcanon_1b84fa_DEFINED
#define TWCTAG__twcanon_1b84fa_DEFINED
enum _twcanon_1b84fa {
    TwcEncoderOutMgrDest_Udp = 0,
    TwcEncoderOutMgrDest_Rtp = 1,
    TwcEncoderOutMgrDest_File = 2,
    TwcEncoderOutMgrDest_EsFile = 3,
    TwcEncoderOutMgrDest_Ess = 4,
    TwcEncoderOutMgrDest_ = 5,
};  /* ../I2jGstLib/TwcEncoderOutMgr.h:41 */
#endif /* TWCTAG__twcanon_1b84fa_DEFINED */

#ifndef TWCTAG__twcanon_162125_DEFINED
#define TWCTAG__twcanon_162125_DEFINED
enum _twcanon_162125 {
    TwcEsDecodeBinStatsIx_ = 0,
};  /* ../I2jGstLib/TwcEsDecodeBin.h:135 */
#endif /* TWCTAG__twcanon_162125_DEFINED */

#ifndef TWCTAG__twcanon_21317_DEFINED
#define TWCTAG__twcanon_21317_DEFINED
enum _twcanon_21317 {
    TWC_ESS_PAD_ID_VID = 0,
    TWC_ESS_PAD_ID_AUD = 1,
    TWC_ESS_PAD_ID_DPI = 2,
    TWC_ESS_PAD_ID_AUD_EM = 3,
    TWC_ESS_PAD_ID_AUD_EM_DUPE = 4,
    TWC_ESS_PAD_ID_N = 5,
};  /* ../I2jGstLib/TwcEss.h:39 */
#endif /* TWCTAG__twcanon_21317_DEFINED */

#ifndef TWCTAG__twcanon_a7db4_DEFINED
#define TWCTAG__twcanon_a7db4_DEFINED
enum _twcanon_a7db4 {
    TwcEvtFwd_Never = 0,
    TwcEvtFwd_Always = 1,
    TwcEvtFwd_MasterFirst = 2,
    TwcEvtFwd_EOS = 3,
};  /* ../I2jGstLib/TwcInputSelector.c:235 */
#endif /* TWCTAG__twcanon_a7db4_DEFINED */

#ifndef TWCTAG__twcanon_17388f_DEFINED
#define TWCTAG__twcanon_17388f_DEFINED
enum _twcanon_17388f {
    TwcFileDecodeBinStatsIx_ = 0,
};  /* ../I2jGstLib/TwcFileDecodeBin.h:118 */
#endif /* TWCTAG__twcanon_17388f_DEFINED */

#ifndef TWCTAG__twcanon_37256_DEFINED
#define TWCTAG__twcanon_37256_DEFINED
enum _twcanon_37256 {
    TwcFrameMuxSt_Initial = 0,
    TwcFrameMuxSt_Collected = 1,
    TwcFrameMuxSt_WaitAudio = 2,
    TwcFrameMuxSt_NewSeg = 3,
    TwcFrameMuxSt_Push = 4,
    TwcFrameMuxSt_Wait = 5,
};  /* ../I2jGstLib/TwcFrameMux.h:78 */
#endif /* TWCTAG__twcanon_37256_DEFINED */

#ifndef TWCTAG__twcanon_368ab_DEFINED
#define TWCTAG__twcanon_368ab_DEFINED
enum _twcanon_368ab {
    TwcFrameTestDataGen_Cc = 1,
    TwcFrameTestDataGen_Vitc = 2,
    TwcFrameTestDataGen_Gpi = 4,
    TwcFrameTestDataGen_All = 255,
    TwcFrameTestDataGen_ = 256,
};  /* ../I2jGstLib/TwcFrameTestData.h:29 */
#endif /* TWCTAG__twcanon_368ab_DEFINED */

#ifndef TWCTAG__twcanon_11fd31_DEFINED
#define TWCTAG__twcanon_11fd31_DEFINED
enum _twcanon_11fd31 {
    TwcHdSdOutMgrChan_Hd = 0,
    TwcHdSdOutMgrChan_Sd = 1,
    TwcHdSdOutMgrChan_ = 2,
};  /* ../I2jGstLib/TwcHdSdOutMgr.h:32 */
#endif /* TWCTAG__twcanon_11fd31_DEFINED */

#ifndef TWCTAG__twcanon_11fd96_DEFINED
#define TWCTAG__twcanon_11fd96_DEFINED
enum _twcanon_11fd96 {
    TwcHdSdOutMgrOpt_Cc = 1,
    TwcHdSdOutMgrOpt_QsScale = 2,
    TwcHdSdOutMgrOpt_QsSw = 4,
    TwcHdSdOutMgrOpt_None = 0,
};  /* ../I2jGstLib/TwcHdSdOutMgr.h:41 */
#endif /* TWCTAG__twcanon_11fd96_DEFINED */

#ifndef TWCTAG__twcanon_11fe19_DEFINED
#define TWCTAG__twcanon_11fe19_DEFINED
enum _twcanon_11fe19 {
    TwcHdSdOutMgrZoomState_Idle = 0,
    TwcHdSdOutMgrZoomState_WaitStart = 1,
    TwcHdSdOutMgrZoomState_Active = 2,
    TwcHdSdOutMgrZoomState_ = 3,
};  /* ../I2jGstLib/TwcHdSdOutMgr.h:50 */
#endif /* TWCTAG__twcanon_11fe19_DEFINED */

#ifndef TWCTAG__twcanon_1755a_DEFINED
#define TWCTAG__twcanon_1755a_DEFINED
enum _twcanon_1755a {
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_NONE = 0,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_WAVEFORM = 1,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_AUTO = 2,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_FAKE = 3,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_N = 4,
};  /* ../I2jGstLib/TwcLocalOutMgr.h:46 */
#endif /* TWCTAG__twcanon_1755a_DEFINED */

#ifndef TWCTAG__twcanon_17477_DEFINED
#define TWCTAG__twcanon_17477_DEFINED
enum _twcanon_17477 {
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_AUTO = 0,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_FILE = 1,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_FAKE = 2,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_D3D = 3,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_N = 4,
};  /* ../I2jGstLib/TwcLocalOutMgr.h:35 */
#endif /* TWCTAG__twcanon_17477_DEFINED */

#ifndef TWCTAG__MpegTSPacketizerPrivate_DEFINED
#define TWCTAG__MpegTSPacketizerPrivate_DEFINED
struct _MpegTSPacketizerPrivate {  /* decl: unknown */
    /* DWARF has no member info for this body (defined in mpegtspacketizer.c).
     * Layout = gst-plugins-bad 1.0.7 mpegtspacketizer.c:145, which the fork
     * is (same function set and decl_lines); its size, 9344, is the value
     * passed to g_type_class_add_private by mpegts_packetizer_class_init. */
    guint available;                 /* +0 */
    guint8 * mapped;                 /* +4 */
    guint offset;                    /* +8 */
    guint mapped_size;               /* +12 */
    guint64 refoffset;               /* +16 */
    guint nb_seen_offsets;           /* +24 */
    GstClockTime last_in_time;       /* +32 */
    guint8 pcrtablelut[0x2000];      /* +40 */
    MpegTSPCR * observations[256];   /* +8232 MAX_PCR_OBS_CHANNELS */
    guint8 lastobsid;                /* +9256 */
    GIConv iconvs[21];               /* +9260 _ICONV_MAX */
};  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:64 */
#endif /* TWCTAG__MpegTSPacketizerPrivate_DEFINED */

#ifndef TWCTAG_TwcNetIf_s_DEFINED
#define TWCTAG_TwcNetIf_s_DEFINED
struct TwcNetIf_s {  /* decl: unknown */
    char _twc_opaque[4];  /* DWARF: no member info */
};  /* ../I2jGstLib/TwcNetIf.h:14 */
#endif /* TWCTAG_TwcNetIf_s_DEFINED */

#ifndef TWCTAG__twcanon_ef254_DEFINED
#define TWCTAG__twcanon_ef254_DEFINED
enum _twcanon_ef254 {
    TwcNielsenEnc_SampFmt_16 = 2,
    TwcNielsenEnc_SampFmt_32 = 4,
    TwcNielsenEnc_SampFmt_ = 5,
};  /* ../TwcNielsenApi/TwcNielsenApi.h:37 */
#endif /* TWCTAG__twcanon_ef254_DEFINED */

#ifndef TWCTAG__twcanon_12c86_DEFINED
#define TWCTAG__twcanon_12c86_DEFINED
enum _twcanon_12c86 {
    TWC_OUT_MGR_PAD_ID_VID = 0,
    TWC_OUT_MGR_PAD_ID_AUD = 1,
    TWC_OUT_MGR_PAD_ID_DPI = 2,
    TWC_OUT_MGR_PAD_ID_AUD_EM = 3,
    TWC_OUT_MGR_PAD_ID_N = 4,
};  /* ../I2jGstLib/TwcOutMgr.h:38 */
#endif /* TWCTAG__twcanon_12c86_DEFINED */

#ifndef TWCTAG__twcanon_b4791_DEFINED
#define TWCTAG__twcanon_b4791_DEFINED
enum _twcanon_b4791 {
    TwcPrcMgrState_Idle = 0,
    TwcPrcMgrState_Playing = 1,
    TwcPrcMgrState_Stopping = 2,
    TwcPrcMgrState_BtoBSwitching = 3,
};  /* ../I2jGstLib/prc/TwcPrcMgr.h:64 */
#endif /* TWCTAG__twcanon_b4791_DEFINED */

#ifndef TWCTAG__twcanon_b41ba_DEFINED
#define TWCTAG__twcanon_b41ba_DEFINED
enum _twcanon_b41ba {
    TwcPrcPlayer_State_Idle = 0,
    TwcPrcPlayer_State_PreRoll1 = 1,
    TwcPrcPlayer_State_PreRoll2 = 2,
    TwcPrcPlayer_State_Playing = 3,
    TwcPrcPlayer_State_Stopping = 4,
    TwcPrcPlayer_State_Done = 5,
};  /* ../I2jGstLib/prc/TwcPrcPlayer.h:68 */
#endif /* TWCTAG__twcanon_b41ba_DEFINED */

#ifndef TWCTAG__twcanon_daf1_DEFINED
#define TWCTAG__twcanon_daf1_DEFINED
enum _twcanon_daf1 {
    TwcShmRpcFilePlayerEnc_Default = 0,
    TwcShmRpcFilePlayerEnc_Mpeg2 = 1,
    TwcShmRpcFilePlayerEnc_H264 = 2,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:94 */
#endif /* TWCTAG__twcanon_daf1_DEFINED */

#ifndef TWCTAG__twcanon_db76_DEFINED
#define TWCTAG__twcanon_db76_DEFINED
enum _twcanon_db76 {
    TwcShmRpcFilePlayerFlags_UseId = 1,
    TwcShmRpcFilePlayerFlags_Load = 2,
    TwcShmRpcFilePlayerFlags_Play = 4,
    TwcShmRpcFilePlayerFlags_ = 5,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:102 */
#endif /* TWCTAG__twcanon_db76_DEFINED */

#ifndef TWCTAG__twcanon_da4f_DEFINED
#define TWCTAG__twcanon_da4f_DEFINED
enum _twcanon_da4f {
    TwcShmRpcFilePlayerFmt_Default = 0,
    TwcShmRpcFilePlayerFmt_Sd704 = 1,
    TwcShmRpcFilePlayerFmt_Sd720 = 2,
    TwcShmRpcFilePlayerFmt_Hd = 3,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:87 */
#endif /* TWCTAG__twcanon_da4f_DEFINED */

#ifndef TWCTAG__twcanon_dced_DEFINED
#define TWCTAG__twcanon_dced_DEFINED
enum _twcanon_dced {
    TwcShmRpcSwitchProgramFlag_None = 0,
    TwcShmRpcSwitchProgramFlag_Nielsen = 1,
    TwcShmRpcSwitchProgramFlag_Broadcast = 2,
    TwcShmRpcSwitchProgramFlag_Immediate = 4,
    TwcShmRpcSwitchProgramFlag_ = 8,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:135 */
#endif /* TWCTAG__twcanon_dced_DEFINED */

#ifndef TWCTAG__twcanon_ddcc_DEFINED
#define TWCTAG__twcanon_ddcc_DEFINED
enum _twcanon_ddcc {
    TwcShmRpcSwitchProgramRc_OK = 0,
    TwcShmRpcSwitchProgramRc_NotNeeded = -1,
    TwcShmRpcSwitchProgramRc_BadPgm = 1,
    TwcShmRpcSwitchProgramRc_Timeout = 2,
    TwcShmRpcSwitchProgramRc_Error = 3,
    TwcShmRpcSwitchProgramRc_ = 4,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:145 */
#endif /* TWCTAG__twcanon_ddcc_DEFINED */

#ifndef TWCTAG__twcanon_e911b_DEFINED
#define TWCTAG__twcanon_e911b_DEFINED
enum _twcanon_e911b {
    TwcStarDataBinInOpt_ = 0,
};  /* ../I2jGstLib/TwcStarDataBin.h:33 */
#endif /* TWCTAG__twcanon_e911b_DEFINED */

#ifndef TWCTAG__twcanon_e91d6_DEFINED
#define TWCTAG__twcanon_e91d6_DEFINED
enum _twcanon_e91d6 {
    TwcStarDataBinStatsIx_TsInBits = 0,
    TwcStarDataBinStatsIx_TsInBuffs = 1,
    TwcStarDataBinStatsIx_TsInCcErrors = 2,
    TwcStarDataBinStatsIx_TsdCcErrors = 3,
    TwcStarDataBinStatsIx_TsdBitsGoodTx = 4,
    TwcStarDataBinStatsIx_TsdNumGoodTx = 5,
    TwcStarDataBinStatsIx_ = 6,
};  /* ../I2jGstLib/TwcStarDataBin.h:126 */
#endif /* TWCTAG__twcanon_e91d6_DEFINED */

#ifndef TWCTAG__TwcStreamClockPrivate_DEFINED
#define TWCTAG__TwcStreamClockPrivate_DEFINED
struct _TwcStreamClockPrivate {  /* decl: unknown */
    /* DWARF has no member info for this body; `slave' is INFERRED from use in
     * ../I2jGstLib/TwcStreamClock.c (the clock this one reads its time from,
     * at +0, size 4). */
    GstClock * slave;  /* +0  INFERRED (DWARF: no member info) */
};  /* ../I2jGstLib/TwcStreamClock.h:24 */
#endif /* TWCTAG__TwcStreamClockPrivate_DEFINED */

#ifndef TWCTAG__twcanon_16967b_DEFINED
#define TWCTAG__twcanon_16967b_DEFINED
enum _twcanon_16967b {
    TwcTsDecodeBinStatsIx_ = 0,
};  /* ../I2jGstLib/TwcTsDecodeBin.h:135 */
#endif /* TWCTAG__twcanon_16967b_DEFINED */

#ifndef TWCTAG__twcanon_15bc0f_DEFINED
#define TWCTAG__twcanon_15bc0f_DEFINED
enum _twcanon_15bc0f {
    TwcTsEsSrcStatsIx_ = 0,
};  /* ../I2jGstLib/TwcTsEsSrc.h:159 */
#endif /* TWCTAG__twcanon_15bc0f_DEFINED */

#ifndef TWCTAG__twcanon_12a846_DEFINED
#define TWCTAG__twcanon_12a846_DEFINED
enum _twcanon_12a846 {
    TwcTsMuxEssDest_Udp = 0,
    TwcTsMuxEssDest_Rtp = 1,
    TwcTsMuxEssDest_File = 2,
    TwcTsMuxEssDest_EsFile = 3,
    TwcTsMuxEssDest_ = 4,
};  /* ../I2jGstLib/TwcTsMuxEss.h:39 */
#endif /* TWCTAG__twcanon_12a846_DEFINED */

#ifndef TWCTAG__twcanon_17a804_DEFINED
#define TWCTAG__twcanon_17a804_DEFINED
enum _twcanon_17a804 {
    TwcTsPgmMgrRc_OK = 0,
    TwcTsPgmMgrRc_NotNeeded = 1,
    TwcTsPgmMgrRc_ = 2,
};  /* ../I2jGstLib/TwcTsPgmMgr.h:172 */
#endif /* TWCTAG__twcanon_17a804_DEFINED */

#ifndef TWCTAG__twcanon_17a773_DEFINED
#define TWCTAG__twcanon_17a773_DEFINED
enum _twcanon_17a773 {
    TwcTsPgmMgrSs_Idle = 0,
    TwcTsPgmMgrSs_WaitTime = 1,
    TwcTsPgmMgrSs_WaitKey = 2,
    TwcTsPgmMgrSs_ = 3,
};  /* ../I2jGstLib/TwcTsPgmMgr.h:100 */
#endif /* TWCTAG__twcanon_17a773_DEFINED */

#ifndef TWCTAG__twcanon_17a860_DEFINED
#define TWCTAG__twcanon_17a860_DEFINED
enum _twcanon_17a860 {
    TwcTsPgmMgrStatsIx_ = 0,
};  /* ../I2jGstLib/TwcTsPgmMgr.h:185 */
#endif /* TWCTAG__twcanon_17a860_DEFINED */

#ifndef TWCTAG__twcanon_dafe7_DEFINED
#define TWCTAG__twcanon_dafe7_DEFINED
enum _twcanon_dafe7 {
    TwcTsSrcStatsIx_TsInBits = 0,
    TwcTsSrcStatsIx_TsInBuffs = 1,
    TwcTsSrcStatsIx_TsInCcErrors = 2,
    TwcTsSrcStatsIx_TsdCcErrors = 3,
    TwcTsSrcStatsIx_TsdBitsGoodTx = 4,
    TwcTsSrcStatsIx_TsdNumGoodTx = 5,
    TwcTsSrcStatsIx_ = 6,
};  /* ../I2jGstLib/TwcTsSrc.h:166 */
#endif /* TWCTAG__twcanon_dafe7_DEFINED */

#ifndef TWCTAG__twcanon_5730f_DEFINED
#define TWCTAG__twcanon_5730f_DEFINED
enum _twcanon_5730f {
    TwcVizGstAudFmt_22 = 0,
    TwcVizGstAudFmt_62_lr = 1,
    TwcVizGstAudFmt_62_dmx = 2,
    TwcVizGstAudFmt_66 = 3,
    TwcVizGstAudFmt_26 = 4,
    TwcVizGstAudFmt_ = 5,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:32 */
#endif /* TWCTAG__twcanon_5730f_DEFINED */

#ifndef TWCTAG__twcanon_82c8_DEFINED
#define TWCTAG__twcanon_82c8_DEFINED
enum _twcanon_82c8 {
    TwcVizGstClientRole_Pipeline = 0,
    TwcVizGstClientRole_Viz = 1,
    TwcVizGstClientRole_Observer = 2,
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:110 */
#endif /* TWCTAG__twcanon_82c8_DEFINED */

#ifndef TWCTAG__twcanon_f8af7_DEFINED
#define TWCTAG__twcanon_f8af7_DEFINED
enum _twcanon_f8af7 {
    DDPI_UDC_CNV_STATUS_NO_DATA = 0,
    DDPI_UDC_CNV_STATUS_FRMSET_OK = 1,
    DDPI_UDC_CNV_STATUS_FRMSET_ERR = 2,
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:241 */
#endif /* TWCTAG__twcanon_f8af7_DEFINED */

#ifndef TWCTAG__twcanon_f8b7a_DEFINED
#define TWCTAG__twcanon_f8b7a_DEFINED
enum _twcanon_f8b7a {
    DDPI_UDC_CNV_SYNC_STATUS_NOCHANGE_NOSYNC = 0,
    DDPI_UDC_CNV_SYNC_STATUS_NOCHANGE_INSYNC = 1,
    DDPI_UDC_CNV_SYNC_STATUS_FOUND = 2,
    DDPI_UDC_CNV_SYNC_STATUS_FOUNDEARLY = 3,
    DDPI_UDC_CNV_SYNC_STATUS_LOST = 4,
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:251 */
#endif /* TWCTAG__twcanon_f8b7a_DEFINED */

#ifndef TWCTAG__twcanon_f89c7_DEFINED
#define TWCTAG__twcanon_f89c7_DEFINED
enum _twcanon_f89c7 {
    DDPI_UDC_DEC_STATUS_NOERR = 0,
    DDPI_UDC_DEC_STATUS_IND_PARTIALERR_DEP_NOERROR = 1,
    DDPI_UDC_DEC_STATUS_IND_FULLERR_DEP_NOERROR = 2,
    DDPI_UDC_DEC_STATUS_IND_NOERR_DEP_FULLERROR = 3,
    DDPI_UDC_DEC_STATUS_IND_PARTIALERR_DEP_FULLERROR = 4,
    DDPI_UDC_DEC_STATUS_IND_FULLERR_DEP_FULLERROR = 5,
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:232 */
#endif /* TWCTAG__twcanon_f89c7_DEFINED */

#ifndef TWCTAG_ddpi_enc_delay_s_DEFINED
#define TWCTAG_ddpi_enc_delay_s_DEFINED
struct ddpi_enc_delay_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:264 */
    uint32_t latencysamps;  /* +0 */
    uint32_t flushsamps;  /* +4 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:268 */
#endif /* TWCTAG_ddpi_enc_delay_s_DEFINED */

#ifndef TWCTAG_ddpi_enc_memory_pool_s_DEFINED
#define TWCTAG_ddpi_enc_memory_pool_s_DEFINED
struct ddpi_enc_memory_pool_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:271 */
    size_t size;  /* +0 */
    void * p_mem;  /* +4 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:275 */
#endif /* TWCTAG_ddpi_enc_memory_pool_s_DEFINED */

#ifndef TWCTAG_ddpi_enc_param_s_DEFINED
#define TWCTAG_ddpi_enc_param_s_DEFINED
struct ddpi_enc_param_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:219 */
    int id;  /* +0 */
    int val;  /* +4 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:223 */
#endif /* TWCTAG_ddpi_enc_param_s_DEFINED */

#ifndef TWCTAG_ddpi_enc_param_desc_s_DEFINED
#define TWCTAG_ddpi_enc_param_desc_s_DEFINED
struct ddpi_enc_param_desc_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:225 */
    int id;  /* +0 */
    int readonly;  /* +4 */
    int errcode;  /* +8 */
    int default_val;  /* +12 */
    int range_type;  /* +16 */
    int min_val;  /* +20 */
    int max_val;  /* +24 */
    int num_range_vals;  /* +28 */
    const int * p_range_vals;  /* +32 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:236 */
#endif /* TWCTAG_ddpi_enc_param_desc_s_DEFINED */

#ifndef TWCTAG_ddpi_enc_param_desc_tab_entry_s_DEFINED
#define TWCTAG_ddpi_enc_param_desc_tab_entry_s_DEFINED
struct ddpi_enc_param_desc_tab_entry_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:239 */
    int nparams;  /* +0 */
    const ddpi_enc_param_desc * p_params;  /* +4 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:243 */
#endif /* TWCTAG_ddpi_enc_param_desc_tab_entry_s_DEFINED */

#ifndef TWCTAG_ddpi_enc_pgm_cfg_s_DEFINED
#define TWCTAG_ddpi_enc_pgm_cfg_s_DEFINED
struct ddpi_enc_pgm_cfg_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:286 */
    int init_mode;  /* +0 */
    int max_chans;  /* +4 */
    int max_wordsperframeset;  /* +8 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:291 */
#endif /* TWCTAG_ddpi_enc_pgm_cfg_s_DEFINED */

#ifndef TWCTAG_ddpi_enc_pgm_status_s_DEFINED
#define TWCTAG_ddpi_enc_pgm_status_s_DEFINED
struct ddpi_enc_pgm_status_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:310 */
    short int framesperframeset;  /* +0 */
    short int outchans;  /* +2 */
    short int bsid;  /* +4 */
    short int * p_peak;  /* +8 */
    short int complev;  /* +12 */
    short int linecomp;  /* +14 */
    short int rfcomp;  /* +16 */
    short int smr;  /* +18 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:324 */
#endif /* TWCTAG_ddpi_enc_pgm_status_s_DEFINED */

#ifndef TWCTAG_ddpi_enc_process_ip_s_DEFINED
#define TWCTAG_ddpi_enc_process_ip_s_DEFINED
struct ddpi_enc_process_ip_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:302 */
    dlb_buffer * p_pgm_pcm_buffers;  /* +0 */
    int npgms;  /* +4 */
    int nsamples;  /* +8 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:307 */
#endif /* TWCTAG_ddpi_enc_process_ip_s_DEFINED */

#ifndef TWCTAG_ddpi_enc_query_op_s_DEFINED
#define TWCTAG_ddpi_enc_query_op_s_DEFINED
struct ddpi_enc_query_op_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:246 */
    int num_pools;  /* +0 */
    int max_pgms;  /* +4 */
    int version_major;  /* +8 */
    int version_minor;  /* +12 */
    int version_update;  /* +16 */
    const char * p_copyright;  /* +20 */
    int configflags;  /* +24 */
    int defaultmode;  /* +28 */
    int p_modes[10];  /* +32 */
    const ddpi_enc_param_desc_tab_entry * p_paramtab[10];  /* +72 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:261 */
#endif /* TWCTAG_ddpi_enc_query_op_s_DEFINED */

#ifndef TWCTAG_ddpi_enc_querymem_op_s_DEFINED
#define TWCTAG_ddpi_enc_querymem_op_s_DEFINED
struct ddpi_enc_querymem_op_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:278 */
    ddpi_enc_memory_pool * p_pool_reqs;  /* +0 */
    size_t maxoutbufsize;  /* +4 */
    ddpi_enc_delay delay;  /* +8 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:283 */
#endif /* TWCTAG_ddpi_enc_querymem_op_s_DEFINED */

#ifndef TWCTAG_ddpi_enc_static_params_s_DEFINED
#define TWCTAG_ddpi_enc_static_params_s_DEFINED
struct ddpi_enc_static_params_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:294 */
    int p_modes[10];  /* +0 */
    int max_pgms;  /* +40 */
    ddpi_enc_pgm_cfg * p_pgm_cfgs;  /* +44 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:299 */
#endif /* TWCTAG_ddpi_enc_static_params_s_DEFINED */

#ifndef TWCTAG__twcanon_f8d71_DEFINED
#define TWCTAG__twcanon_f8d71_DEFINED
struct _twcanon_f8d71 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:518 */
    int pgmscl1;  /* +0 */
    int pgmscl2;  /* +4 */
    int extpgmscl;  /* +8 */
    int premixcmpsel;  /* +12 */
    int drcsrc;  /* +16 */
    int premixcmpscl;  /* +20 */
    int extpgmlscl;  /* +24 */
    int extpgmcscl;  /* +28 */
    int extpgmrscl;  /* +32 */
    int extpgmlsscl;  /* +36 */
    int extpgmrsscl;  /* +40 */
    int extpgmlfescl;  /* +44 */
    int dmixscl;  /* +48 */
    int extpgmaux1scl;  /* +52 */
    int extpgmaux2scl;  /* +56 */
    int panmean1;  /* +60 */
    int panmean2;  /* +64 */
    int paninfo1;  /* +68 */
    int paninfo2;  /* +72 */
    int spchdat;  /* +76 */
    int spchdat1;  /* +80 */
    int spchan1att;  /* +84 */
    int spchdat2;  /* +88 */
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:549 */
#endif /* TWCTAG__twcanon_f8d71_DEFINED */

#ifndef TWCTAG__twcanon_f926d_DEFINED
#define TWCTAG__twcanon_f926d_DEFINED
struct _twcanon_f926d {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:597 */
    int maxnumchannels;  /* +0 */
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:600 */
#endif /* TWCTAG__twcanon_f926d_DEFINED */

#ifndef TWCTAG__twcanon_f9011_DEFINED
#define TWCTAG__twcanon_f9011_DEFINED
struct _twcanon_f9011 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:564 */
    dlb_buffer * pcmoutbfds;  /* +0 */
    dlb_buffer * ddoutbfd;  /* +4 */
    int pcmdatavalid[8];  /* +8 */
    int nblkspcm;  /* +40 */
    int dddatavalid;  /* +44 */
    int dddatasize;  /* +48 */
    int pcmsamplerate;  /* +52 */
    int numofoutputs;  /* +56 */
    int sourcechcfg[2];  /* +60 */
    int decodechcfg[8];  /* +68 */
    int pcmupsampleflag;  /* +100 */
    int errflag[8];  /* +104 */
    unsigned int outputmap;  /* +136 */
    unsigned int lfe2idx;  /* +140 */
    unsigned int dec_timesliceblks;  /* +144 */
    DDPI_UDC_CNV_STATUS cnv_status;  /* +148 */
    DDPI_UDC_CNV_SYNC_STATUS cnv_syncstatus;  /* +152 */
    DDPI_UDC_DEC_STATUS dec_status[2];  /* +156 */
    int reencdatavalid;  /* +164 */
    ddpi_udc_reenc_mdat * p_reencoding_mdat;  /* +168 */
    int mixdatavalid;  /* +172 */
    ddpi_udc_mix_mdat * p_mixdata;  /* +176 */
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:595 */
#endif /* TWCTAG__twcanon_f9011_DEFINED */

#ifndef TWCTAG__twcanon_f92a9_DEFINED
#define TWCTAG__twcanon_f92a9_DEFINED
struct _twcanon_f92a9 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:603 */
    int num_outputs;  /* +0 */
    int num_main_outputs;  /* +4 */
    ddpi_udc_output outputs[8];  /* +8 */
    int converter;  /* +40 */
    int output_datatype;  /* +44 */
    int extension_channels;  /* +48 */
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:612 */
#endif /* TWCTAG__twcanon_f92a9_DEFINED */

#ifndef TWCTAG__twcanon_f94de_DEFINED
#define TWCTAG__twcanon_f94de_DEFINED
struct _twcanon_f94de {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:632 */
    unsigned int udc_size;  /* +0 */
    unsigned int outputbuffersize;  /* +4 */
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:636 */
#endif /* TWCTAG__twcanon_f94de_DEFINED */

#ifndef TWCTAG__twcanon_f9371_DEFINED
#define TWCTAG__twcanon_f9371_DEFINED
struct _twcanon_f9371 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:616 */
    unsigned int version_major;  /* +0 */
    unsigned int version_minor;  /* +4 */
    unsigned int version_update;  /* +8 */
    const char * p_copyright;  /* +12 */
    unsigned int delaysamples;  /* +16 */
    int debug_build;  /* +20 */
    int license_required;  /* +24 */
    char backend_name[32];  /* +28 */
    char di_version[10];  /* +60 */
    char compiler_ver[128];  /* +70 */
    char defines[256];  /* +198 */
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:629 */
#endif /* TWCTAG__twcanon_f9371_DEFINED */

#ifndef TWCTAG__twcanon_f8f80_DEFINED
#define TWCTAG__twcanon_f8f80_DEFINED
struct _twcanon_f8f80 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:552 */
    unsigned int cmixlev;  /* +0 */
    unsigned int surmixlev;  /* +4 */
    unsigned int dsurmod;  /* +8 */
    unsigned int acmod;  /* +12 */
    unsigned int samplerate;  /* +16 */
    unsigned int lfeon;  /* +20 */
};  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:560 */
#endif /* TWCTAG__twcanon_f8f80_DEFINED */

#ifndef TWCTAG_dlb_buffer_s_DEFINED
#define TWCTAG_dlb_buffer_s_DEFINED
struct dlb_buffer_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/dlb_buffer.h:17 */
    unsigned int nchannel;  /* +0 */
    ptrdiff_t nstride;  /* +4 */
    int data_type;  /* +8 */
    void * * ppdata;  /* +12 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/dlb_buffer.h:34 */
#endif /* TWCTAG_dlb_buffer_s_DEFINED */

#ifndef TWCTAG_enc_instance_s_DEFINED
#define TWCTAG_enc_instance_s_DEFINED
struct enc_instance_s {  /* decl: unknown */
    char _twc_opaque[4];  /* DWARF: no member info */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:216 */
#endif /* TWCTAG_enc_instance_s_DEFINED */

#ifndef TWCTAG_MpegTsPadData_DEFINED
#define TWCTAG_MpegTsPadData_DEFINED
struct MpegTsPadData {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:281 */  /* size 2376 */
    GstCollectData collect;  /* +0 */
    gint pid;  /* +144 */
    MpegTsPadData * sched_next;  /* +148 */
    TsMuxStream * stream;  /* +152 */
    GstBuffer * dpi_buf;  /* +156 */
    gboolean is_dpi_dupe;  /* +160 */
    gboolean is_dpi;  /* +164 */
    gint8 continuity_counter;  /* +168 */
    gint in_bufs_ready;  /* +172 */
    gint in_bufs_needed;  /* +176 */
    GstBuffer * codec_data;  /* +180 */
    gpointer prepare_data;  /* +184 */
    MpegTsPadDataPrepareFunction prepare_func;  /* +188 */
    MpegTsPadDataFreePrepareDataFunction free_func;  /* +192 */
    gint prog_id;  /* +196 */
    TsMuxProgram * prog;  /* +200 */
    gint tr_base;  /* +204 */
    TwcCcQueueConsumer * ccq;  /* +208 */
    int pesh_add_ix;  /* +212 */
    int pesh_rmv_ix;  /* +216 */
    int pesh_cur_ix;  /* +220 */
    unsigned int late;  /* +224 */
    MpegTsPesHist pesh[64];  /* +232 */
    int tb_lev;  /* +2280 */
    int vbv_lev;  /* +2284 */
    int vbv_lev_pc;  /* +2288 */
    int vbv_max;  /* +2292 */
    GstClockTime ts_last_sched;  /* +2296 */
    int bps;  /* +2304 */
    long long int tx_interval;  /* +2312 */
    long long int tx_next;  /* +2320 */
    long long int tx_credit;  /* +2328 */
    int pesh_max;  /* +2336 */
    int last_type;  /* +2340 */
    long long int last_pts;  /* +2344 */
    long long int last_corrected_pts;  /* +2352 */
    int off_pts_cnt;  /* +2360 */
    long long int last_offset;  /* +2368 */
#if defined(I2J_V615) && I2J_V615
    /* 6.15.1: .ida/jr615/dwarf_types.json MpegTsPadData (mpegtsmux.h:281,
     * size 2416): five members appended, used by mpegtsmux_fix_timestamps /
     * mpegtsmux_fix_aud_timestamps (inlined into mpegtsmux_collected
     * 0x424af4).  Zeroed by gst_collect_pads_add_pad. */
    unsigned int frame_cnt;  /* +2376  video pictures seen */
    long long int last_pts_aud;  /* +2384 */
    int off_pts_cnt_aud;  /* +2392 */
    long long int last_offset_aud;  /* +2400 */
    unsigned int aud_frame_cnt;  /* +2408  AC-3 frames seen */
#endif
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:281 */
#endif /* TWCTAG_MpegTsPadData_DEFINED */

#ifndef TWCTAG_QueryPerformanceParamsStruct_DEFINED
#define TWCTAG_QueryPerformanceParamsStruct_DEFINED
struct QueryPerformanceParamsStruct {  /* ../../../../../../pc/src/common/tsii_ioctl.h:218 */  /* size 28 */
    UINT32 roundTripRenderTime;  /* +0 */
    UINT32 idleTime;  /* +4 */
    UINT32 timerTickResolution;  /* +8 */
    UCHAR renderedFrameCount;  /* +12 */
    UCHAR freeFrameCount;  /* +13 */
    TSII_VITC renderTime;  /* +14 */
    TSII_VITC videoTime;  /* +18 */
    UCHAR boardBooted;  /* +22 */
    UCHAR blenderInited;  /* +23 */
    UCHAR rebootNeeded;  /* +24 */
    UCHAR nu1;  /* +25 */
};  /* ../../../../../../pc/src/common/tsii_ioctl.h:218 */
#endif /* TWCTAG_QueryPerformanceParamsStruct_DEFINED */

#ifndef TWCTAG_TsMux_DEFINED
#define TWCTAG_TsMux_DEFINED
struct TsMux {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:166 */  /* size 8560 */
    guint nb_streams;  /* +0 */
    GList * streams;  /* +4 */
    guint nb_programs;  /* +8 */
    GList * programs;  /* +12 */
    guint16 next_pgm_no;  /* +16 */
    guint16 next_pmt_pid;  /* +18 */
    guint16 next_stream_pid;  /* +20 */
    TsMuxSection pat;  /* +24 */
    guint16 transport_id;  /* +4424 */
    guint8 pat_version;  /* +4426 */
    gboolean pat_changed;  /* +4428 */
    guint pat_interval;  /* +4432 */
    gint64 last_pat_ts;  /* +4440 */
    TsMuxWriteFunc write_func;  /* +4448 */
    void * write_func_data;  /* +4452 */
    TsMuxAllocFunc alloc_func;  /* +4456 */
    void * alloc_func_data;  /* +4460 */
    guint8 es_info_buf[4095];  /* +4464 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:166 */
#endif /* TWCTAG_TsMux_DEFINED */

#ifndef TWCTAG_TsMuxProgram_DEFINED
#define TWCTAG_TsMuxProgram_DEFINED
struct TsMuxProgram {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:138 */  /* size 4448 */
    TsMuxSection pmt;  /* +0 */
    guint8 pmt_version;  /* +4400 */
    gboolean pmt_changed;  /* +4404 */
    guint pmt_interval;  /* +4408 */
    gint64 last_pmt_ts;  /* +4416 */
    guint16 pgm_number;  /* +4424 */
    guint16 pmt_pid;  /* +4426 */
    TsMuxStream * pcr_stream;  /* +4428 */
    GArray * streams;  /* +4432 */
    TsMuxDpiPids * dpi_pids;  /* +4436 */
    gint dpi_out_pid_adjustment;  /* +4440 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:138 */
#endif /* TWCTAG_TsMuxProgram_DEFINED */

#ifndef TWCTAG_TsMuxStream_DEFINED
#define TWCTAG_TsMuxStream_DEFINED
struct TsMuxStream {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:156 */  /* size 456 */
    TsMuxStreamState state;  /* +0 */
    TsMuxPacketInfo pi;  /* +8 */
    TsMuxStreamType stream_type;  /* +312 */
    guint8 id;  /* +316 */
    guint8 id_extended;  /* +317 */
    gboolean is_video_stream;  /* +320 */
    GList * buffers;  /* +324 */
    guint32 bytes_avail;  /* +328 */
    TsMuxStreamBuffer * cur_buffer;  /* +332 */
    guint32 cur_buffer_consumed;  /* +336 */
    TsMuxStreamBufferReleaseFunc buffer_release;  /* +340 */
    guint16 pes_payload_size;  /* +344 */
    guint16 cur_pes_payload_size;  /* +346 */
    guint16 pes_bytes_written;  /* +348 */
    gint64 pts;  /* +352 */
    gint64 dts;  /* +360 */
    gint64 last_dts;  /* +368 */
    gint64 last_pts;  /* +376 */
    gint pcr_ref;  /* +384 */
    gint64 last_pcr_gst;  /* +392 */
    gint audio_sampling;  /* +400 */
    gint audio_channels;  /* +404 */
    gint audio_bitrate;  /* +408 */
    gint audio_surround;  /* +412 */
    gint audio_bsmod;  /* +416 */
    gchar * iso_639_language_code;  /* +420 */
    gchar iso_639_audio_type;  /* +424 */
    guint payload_len;  /* +428 */
    long long int db_last_dts;  /* +432 */
    long long int db_last_pts;  /* +440 */
    int trace_flags;  /* +448 */
};  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:156 */
#endif /* TWCTAG_TsMuxStream_DEFINED */

#ifndef TWCTAG_TsiiUserFrameHeaderStruct_DEFINED
#define TWCTAG_TsiiUserFrameHeaderStruct_DEFINED
struct TsiiUserFrameHeaderStruct {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:57 */  /* size 48 */
    uint32_t hostIndex;  /* +0 */
    uint32_t nu1;  /* +4 */
    int64_t pts27;  /* +8 */
    TsiiUserFrameCc cc;  /* +16 */
    TsiiUserFrameGpi gpi;  /* +20 */
    TSII_VITC vitc;  /* +24 */
    uint32_t videoSize;  /* +28 */
    uint32_t audioSize;  /* +32 */
    uint32_t dataSize;  /* +36 */
    uint32_t sapSize;  /* +40 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:57 */
#endif /* TWCTAG_TsiiUserFrameHeaderStruct_DEFINED */

#ifndef TWCTAG_TsiiUserFrameStruct_DEFINED
#define TWCTAG_TsiiUserFrameStruct_DEFINED
struct TsiiUserFrameStruct {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:75 */  /* size 720896 */
    TsiiUserFrameHeader header;  /* +0 */
    uint8_t pad1[464];  /* +48 */
    uint8_t video[691200];  /* +512 */
    uint8_t audio[12816];  /* +691712 */
    uint8_t data[1024];  /* +704528 */
    uint8_t sap[12816];  /* +705552 */
    uint8_t pad2[2528];  /* +718368 */
};  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:75 */
#endif /* TWCTAG_TsiiUserFrameStruct_DEFINED */

#ifndef TWCTAG_TwcA52MetaQueue_s_DEFINED
#define TWCTAG_TwcA52MetaQueue_s_DEFINED
struct TwcA52MetaQueue_s {  /* ../I2jGstLib/TwcA52MetaQueue.h:56 */  /* size 72 */
    int numEnts;  /* +0 */
    TwcA52MetaQueueEntry * ents;  /* +4 */
    int nextAdd;  /* +8 */
    long long int nextPts;  /* +16 */
    GMutex * lock;  /* +24 */
    TwcA52MetaQueueSrc * mainSrc;  /* +28 */
    TwcA52MetaQueueSrc * winSrcs;  /* +32 */
    TwcA52b_bsi_t lastData;  /* +36 */
    int numAdded;  /* +68 */
};  /* ../I2jGstLib/TwcA52MetaQueue.h:56 */
#endif /* TWCTAG_TwcA52MetaQueue_s_DEFINED */

#ifndef TWCTAG_TwcEmAudioMgr_s_DEFINED
#define TWCTAG_TwcEmAudioMgr_s_DEFINED
struct TwcEmAudioMgr_s {  /* ../I2jGstLib/TwcEmAudioMgr.h:25 */  /* size 112 */
    GstBin * bin;  /* +0 */
    GstPad * norm_src;  /* +4 */
    GstPad * em_src;  /* +8 */
    gboolean aud_32bit;  /* +12 */
    int num_chans;  /* +16 */
    double emAudGain;  /* +24 */
    double emAudGainHd;  /* +32 */
    int emAudSilence;  /* +40 */
    GstPad * aud_em_out;  /* +44 */
    GstElement * aud_em_downmix;  /* +48 */
    GstElement * aud_em_caps;  /* +52 */
    GstElement * aud_em_level;  /* +56 */
    GstElement * aud_em_mux;  /* +60 */
    GstElement * aud_em_testsrc;  /* +64 */
    GstElement * aud_em_caps_em;  /* +68 */
    GstElement * aud_em_test_queue;  /* +72 */
    GstElement * aud_em_norm_queue;  /* +76 */
    GstPad * aud_em_primary_pad;  /* +80 */
    GstPad * aud_em_test_pad;  /* +84 */
    GstPad * aud_em_em_pad;  /* +88 */
    TwcEmAudioMgrSrc cmd_src;  /* +92 */
    TwcEmAudioMgrSrc cur_src;  /* +96 */
    int silence_count;  /* +100 */
    unsigned int num_switches;  /* +104 */
};  /* ../I2jGstLib/TwcEmAudioMgr.h:25 */
#endif /* TWCTAG_TwcEmAudioMgr_s_DEFINED */

#ifndef TWCTAG_TwcLog_s_DEFINED
#define TWCTAG_TwcLog_s_DEFINED
struct TwcLog_s {  /* ../I2jGstLib/TwcLog.h:57 */  /* size 176 */
    char * filePrefix;  /* +0 */
    guint opts;  /* +4 */
    gint rotationsPerDay;  /* +8 */
    GstClock * plClock;  /* +12 */
    FILE * file;  /* +16 */
    gint fileDay;  /* +20 */
    gint fileMOD;  /* +24 */
    gint secsSinceFlush;  /* +28 */
    gboolean stopped;  /* +32 */
    TwcLocalMutex mutex;  /* +36 */
    GstClockTime baseTime;  /* +72 */
    int (*extLogger)(guint8 * , const char * , ...);  /* +80 */
    guint8 * extLoggerPtr;  /* +84 */
    HANDLE timerThreadHandle;  /* +88 */
    DWORD timerThreadID;  /* +92 */
    FILE * stdout_file;  /* +96 */
    FILE * stderr_file;  /* +100 */
    TwcLogStdIo sio_out;  /* +104 */
    TwcLogStdIo sio_err;  /* +136 */
    int numFileLogs;  /* +168 */
};  /* ../I2jGstLib/TwcLog.h:57 */
#endif /* TWCTAG_TwcLog_s_DEFINED */

#ifndef TWCTAG_TwcPrcSchedItem__DEFINED
#define TWCTAG_TwcPrcSchedItem__DEFINED
struct TwcPrcSchedItem_ {  /* ../I2jGstLib/prc/TwcPrcMgr.h:33 */  /* size 64 */
    gchar * filePath;  /* +0 */
    guint32 start_vitc;  /* +4 */
    guint32 stop_vitc;  /* +8 */
    gint64 start_ts;  /* +16 */
    gint64 stop_ts;  /* +24 */
    TwcShmRpcFilePlayerFmt fmt;  /* +32 */
    TwcShmRpcFilePlayerEnc enc;  /* +36 */
    int bcstPgm;  /* +40 */
    guint32 id;  /* +44 */
    gint state;  /* +48 */
    gint64 use_by;  /* +56 */
};  /* ../I2jGstLib/prc/TwcPrcMgr.h:33 */
#endif /* TWCTAG_TwcPrcSchedItem__DEFINED */

#ifndef TWCTAG_TwcShmPipeServer_s_DEFINED
#define TWCTAG_TwcShmPipeServer_s_DEFINED
struct TwcShmPipeServer_s {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:188 */  /* size 108 */
    char * name;  /* +0 */
    int rxQueueLen;  /* +4 */
    int txQueueLen;  /* +8 */
    int rxMax;  /* +12 */
    int txMax;  /* +16 */
    unsigned char * client_data;  /* +20 */
    int (*RemoteConnect)(unsigned char * , TwcShmPipeServer * , TwcShmPipeServerRemote * );  /* +24 */
    void (*RemoteDisconnect)(unsigned char * , TwcShmPipeServer * , TwcShmPipeServerRemote * );  /* +28 */
    void (*RemoteRx)(unsigned char * , TwcShmPipeServer * , TwcShmPipeServerRemote * , unsigned char * , int );  /* +32 */
    TwcLocalMutex lock;  /* +36 */
    TwcShmPipeServerRemote * nextRemote;  /* +68 */
    TwcShmPipeServerRemote * remotes;  /* +72 */
    HANDLE hConnectEvent;  /* +76 */
    OVERLAPPED oConnect;  /* +80 */
    HANDLE serverThreadHandle;  /* +100 */
    DWORD serverThreadID;  /* +104 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:188 */
#endif /* TWCTAG_TwcShmPipeServer_s_DEFINED */

#ifndef TWCTAG_TwcTsEsSrcCbp_PadAdded_DEFINED
#define TWCTAG_TwcTsEsSrcCbp_PadAdded_DEFINED
struct TwcTsEsSrcCbp_PadAdded {  /* ../I2jGstLib/TwcTsEsSrc.h:44 */  /* size 16 */
    TwcDecodeBinPt padType;  /* +0 */
    int pgm;  /* +4 */
    int pid;  /* +8 */
    GstPad * pad;  /* +12 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:44 */
#endif /* TWCTAG_TwcTsEsSrcCbp_PadAdded_DEFINED */

#ifndef TWCTAG_TwcTsEsSrcCbp_PadRemoved_DEFINED
#define TWCTAG_TwcTsEsSrcCbp_PadRemoved_DEFINED
struct TwcTsEsSrcCbp_PadRemoved {  /* ../I2jGstLib/TwcTsEsSrc.h:52 */  /* size 16 */
    TwcDecodeBinPt padType;  /* +0 */
    int pgm;  /* +4 */
    int pid;  /* +8 */
    GstPad * pad;  /* +12 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:52 */
#endif /* TWCTAG_TwcTsEsSrcCbp_PadRemoved_DEFINED */

#ifndef TWCTAG_TwcTsPhMpeUdp_s_DEFINED
#define TWCTAG_TwcTsPhMpeUdp_s_DEFINED
struct TwcTsPhMpeUdp_s {  /* ../I2jGstLib/TwcTsSrc.h:60 */  /* size 152 */
    struct TwcTsPktHandler_s base;  /* +0 */
    TwcTsSrc * src;  /* +8 */
    TwcTsMpeUdp mpe_udp;  /* +12 */
    guint16 pid;  /* +144 */
    TwcTsPhMpeUdp * next;  /* +148 */
};  /* ../I2jGstLib/TwcTsSrc.h:60 */
#endif /* TWCTAG_TwcTsPhMpeUdp_s_DEFINED */

#ifndef TWCTAG__GstInputSelector_DEFINED
#define TWCTAG__GstInputSelector_DEFINED
struct _GstInputSelector {  /* ../I2jGstLib/TwcInputSelector.h:68 */  /* size 296 */
    GstElement element;  /* +0 */
    GstPad * srcpad;  /* +184 */
    GstPad * active_sinkpad;  /* +188 */
    guint n_pads;  /* +192 */
    guint padcount;  /* +196 */
    gboolean sync_streams;  /* +200 */
    GstInputSelectorSyncMode sync_mode;  /* +204 */
    gboolean cache_buffers;  /* +208 */
    GMutex lock;  /* +212 */
    GCond cond;  /* +220 */
    gboolean blocked;  /* +232 */
    gboolean flushing;  /* +236 */
    GstPad * master_sinkpad;  /* +240 */
    gboolean master_first;  /* +244 */
    GstPad * last_push_sinkpad;  /* +248 */
    gint64 last_push_time;  /* +256 */
    gint64 ts_time;  /* +264 */
    GstPad * ts_next_sinkpad;  /* +272 */
    gint64 ts_base;  /* +280 */
    gint64 ts_sked;  /* +288 */
};  /* ../I2jGstLib/TwcInputSelector.h:68 */
#endif /* TWCTAG__GstInputSelector_DEFINED */

#ifndef TWCTAG__GstQueue_DEFINED
#define TWCTAG__GstQueue_DEFINED
struct _GstQueue {  /* ../I2jGstLib/TwcQueue.h:95 */  /* size 640 */
    GstElement element;  /* +0 */
    GstPad * sinkpad;  /* +184 */
    GstPad * srcpad;  /* +188 */
    GstSegment sink_segment;  /* +192 */
    GstSegment src_segment;  /* +296 */
    GstClockTime sinktime;  /* +400 */
    GstClockTime srctime;  /* +408 */
    gboolean sink_tainted;  /* +416 */
    gboolean src_tainted;  /* +420 */
    GstFlowReturn srcresult;  /* +424 */
    gboolean unexpected;  /* +428 */
    gboolean eos;  /* +432 */
    GstQueueArray queue;  /* +436 */
    GstQueueSize cur_level;  /* +456 */
    GstQueueSize max_size;  /* +472 */
    GstQueueSize min_threshold;  /* +488 */
    GstQueueSize orig_min_threshold;  /* +504 */
    gint leaky;  /* +520 */
    GMutex qlock;  /* +524 */
    gboolean waiting_add;  /* +532 */
    GCond item_add;  /* +536 */
    gboolean waiting_del;  /* +548 */
    GCond item_del;  /* +552 */
    gboolean head_needs_discont;  /* +564 */
    gboolean tail_needs_discont;  /* +568 */
    gboolean push_newsegment;  /* +572 */
    gboolean silent;  /* +576 */
    gboolean newseg_applied_to_src;  /* +580 */
    gboolean last_query;  /* +584 */
    gboolean repeat_last_buffer;  /* +588 */
    guint64 min_delay_time;  /* +592 */
    GstBuffer * last_buffer;  /* +600 */
    GstClockTime lb_pts;  /* +608 */
    GstClockTime lb_dur;  /* +616 */
    int reps_cnt;  /* +624 */
    int reps_rpt;  /* +628 */
    int reps_mon;  /* +632 */
    int reps_gap;  /* +636 */
};  /* ../I2jGstLib/TwcQueue.h:95 */
#endif /* TWCTAG__GstQueue_DEFINED */

#ifndef TWCTAG__GstTSDemuxClass_DEFINED
#define TWCTAG__GstTSDemuxClass_DEFINED
struct _GstTSDemuxClass {  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:96 */  /* size 316 */
    TwcMpegTSDemuxBaseClass parent_class;  /* +0 */
};  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:96 */
#endif /* TWCTAG__GstTSDemuxClass_DEFINED */

#ifndef TWCTAG__GstVideoMixer2_DEFINED
#define TWCTAG__GstVideoMixer2_DEFINED
struct _GstVideoMixer2 {  /* ../I2jGstLib/TwcVideoMixer.h:74 */  /* size 592 */
    GstElement element;  /* +0 */
    GstPad * srcpad;  /* +184 */
    GstBufferPool * bufferPool;  /* +188 */
    GMutex lock;  /* +192 */
    GMutex setcaps_lock;  /* +200 */
    GstCollectPads * collect;  /* +208 */
    GSList * sinkpads;  /* +212 */
    gint numpads;  /* +216 */
    guint next_sinkpad;  /* +220 */
    GstVideoInfo info;  /* +224 */
    gboolean newseg_pending;  /* +336 */
    gboolean flush_stop_pending;  /* +340 */
    GstVideoMixer2Background background;  /* +344 */
    guint log_perf;  /* +348 */
    GstSegment segment;  /* +352 */
    GstClockTime ts_offset;  /* +456 */
    guint64 nframes;  /* +464 */
    gdouble proportion;  /* +472 */
    GstClockTime earliest_time;  /* +480 */
    guint64 qos_processed;  /* +488 */
    guint64 qos_dropped;  /* +496 */
    BlendFunction blend;  /* +504 */
    BlendFunction overlay;  /* +508 */
    FillCheckerFunction fill_checker;  /* +512 */
    FillColorFunction fill_color;  /* +516 */
    long long int pts[4];  /* +520 */
    int pts_ovr;  /* +552 */
    int pts_skip;  /* +556 */
    gint dp_x;  /* +560 */
    gint dp_y;  /* +564 */
    gboolean dp_queued;  /* +568 */
    guint32 dp_in[4];  /* +572 */
};  /* ../I2jGstLib/TwcVideoMixer.h:74 */
#endif /* TWCTAG__GstVideoMixer2_DEFINED */

#ifndef TWCTAG__MpegTSBase_DEFINED
#define TWCTAG__MpegTSBase_DEFINED
struct _MpegTSBase {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:115 */  /* size 392 */
    GstElement element;  /* +0 */
    GstPad * sinkpad;  /* +184 */
    MpegTSBaseMode mode;  /* +188 */
    guint64 seek_offset;  /* +192 */
    guint16 packetsize;  /* +200 */
    GHashTable * programs;  /* +204 */
    GstStructure * pat;  /* +208 */
    TwcMpegTSDemuxPacketizer2 * packetizer;  /* +212 */
    guint8 * known_psi;  /* +216 */
    guint8 * is_pes;  /* +220 */
    gboolean disposed;  /* +224 */
    gsize program_size;  /* +228 */
    gsize stream_size;  /* +232 */
    gboolean seen_pat;  /* +236 */
    gboolean upstream_live;  /* +240 */
    gboolean queried_latency;  /* +244 */
    GstSegment segment;  /* +248 */
    gchar * dpi_pids_string;  /* +352 */
    gint dpi_num_pids;  /* +356 */
    gint dpi_pids[8];  /* +360 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:115 */
#endif /* TWCTAG__MpegTSBase_DEFINED */

#ifndef TWCTAG__MpegTSParse2_DEFINED
#define TWCTAG__MpegTSParse2_DEFINED
struct _MpegTSParse2 {  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.h:51 */  /* size 400 */
    TwcMpegTSDemuxBase parent;  /* +0 */
    GstPad * srcpad;  /* +392 */
    GList * srcpads;  /* +396 */
};  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.h:51 */
#endif /* TWCTAG__MpegTSParse2_DEFINED */

#ifndef TWCTAG__TSDemuxStream_DEFINED
#define TWCTAG__TSDemuxStream_DEFINED
struct _TSDemuxStream {  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:112 */  /* size 120 */
    TwcMpegTSDemuxBaseStream stream;  /* +0 */
    GstPad * pad;  /* +12 */
    gboolean active;  /* +16 */
    GstFlowReturn flow_return;  /* +20 */
    PendingPacketState state;  /* +24 */
    guint8 * data;  /* +28 */
    guint expected_size;  /* +32 */
    guint current_size;  /* +36 */
    guint allocated_size;  /* +40 */
    GstClockTime pts;  /* +48 */
    GstClockTime dts;  /* +56 */
    guint64 raw_pts;  /* +64 */
    guint64 raw_dts;  /* +72 */
    guint64 fixed_pts;  /* +80 */
    guint64 fixed_dts;  /* +88 */
    guint nb_pts_rollover;  /* +96 */
    guint nb_dts_rollover;  /* +100 */
    guint64 last_pts;  /* +104 */
    gboolean need_newsegment;  /* +112 */
    GstTagList * taglist;  /* +116 */
};  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:112 */
#endif /* TWCTAG__TSDemuxStream_DEFINED */

#ifndef TWCTAG__TwcAuxioMixMeta_DEFINED
#define TWCTAG__TwcAuxioMixMeta_DEFINED
struct _TwcAuxioMixMeta {  /* ../I2jGstLib/TwcAudioMixMeta.h:21 */  /* size 16 */
    GstMeta meta;  /* +0 */
    TwcAuxioMixMetaData data;  /* +8 */
};  /* ../I2jGstLib/TwcAudioMixMeta.h:21 */
#endif /* TWCTAG__TwcAuxioMixMeta_DEFINED */

#ifndef TWCTAG__TwcCirrusOutMgr_DEFINED
#define TWCTAG__TwcCirrusOutMgr_DEFINED
struct _TwcCirrusOutMgr {  /* ../I2jGstLib/TwcCirrusOutMgr.h:47 */  /* size 128 */
    TwcOutMgr base;  /* +0 */
    gboolean do_audio;  /* +16 */
    int do_audio_em;  /* +20 */
    gboolean do_dpi;  /* +24 */
    int dpi_gpi;  /* +28 */
    double aud_gain;  /* +32 */
    double aud_em_gain;  /* +40 */
    int nielsenOpt;  /* +48 */
    const gchar * nielsenSid;  /* +52 */
    gboolean niel_switch;  /* +56 */
    const gchar * niel_next_sid;  /* +60 */
    long long int niel_pts;  /* +64 */
    GstElement * vid_frame_queue;  /* +72 */
    GstElement * vid_convert;  /* +76 */
    TwcCirrusOutMgrAudio aud_section[2];  /* +80 */
    GstElement * aud_niel_enc;  /* +104 */
    GstElement * dpi_queue;  /* +108 */
    GstElement * frame_mux;  /* +112 */
    GstElement * frame_queue;  /* +116 */
    GstElement * card_sink;  /* +120 */
};  /* ../I2jGstLib/TwcCirrusOutMgr.h:47 */
#endif /* TWCTAG__TwcCirrusOutMgr_DEFINED */

#ifndef TWCTAG__TwcCirrusOutMgrClass_DEFINED
#define TWCTAG__TwcCirrusOutMgrClass_DEFINED
struct _TwcCirrusOutMgrClass {  /* ../I2jGstLib/TwcCirrusOutMgr.h:83 */  /* size 100 */
    TwcOutMgrClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcCirrusOutMgr.h:83 */
#endif /* TWCTAG__TwcCirrusOutMgrClass_DEFINED */

#ifndef TWCTAG__TwcDbyDecPriv_DEFINED
#define TWCTAG__TwcDbyDecPriv_DEFINED
struct _TwcDbyDecPriv {  /* ../I2jGstLib/TwcDbyDec.c:190 */  /* size 764 */
    ddpi_udc_query_ip queryip;  /* +0 */
    ddpi_udc_query_op query_op;  /* +52 */
    ddpi_udc_query_mem_op query_mem_op;  /* +508 */
    char * udcmem;  /* +516 */
    void * dechdl;  /* +520 */
    char * outbufmem;  /* +524 */
    char * outbuf_align;  /* +528 */
    ddpi_udc_pt_op dec_op;  /* +532 */
    dlb_buffer dlb;  /* +712 */
    int * chan_data[8];  /* +728 */
    int errs;  /* +760 */
};  /* ../I2jGstLib/TwcDbyDec.c:190 */
#endif /* TWCTAG__TwcDbyDecPriv_DEFINED */

#ifndef TWCTAG__TwcEncoderOutMgr_DEFINED
#define TWCTAG__TwcEncoderOutMgr_DEFINED
struct _TwcEncoderOutMgr {  /* ../I2jGstLib/TwcEncoderOutMgr.h:75 */  /* size 200 */
    TwcOutMgr base;  /* +0 */
    int inst_no;  /* +16 */
    int do_video;  /* +20 */
    int do_audio;  /* +24 */
    int num_audio_em;  /* +28 */
    gint opt;  /* +32 */
    gint vid_bitrate;  /* +36 */
    gint aud_bitrate;  /* +40 */
    gint aud_codmod;  /* +44 */
    gint aud_bsmod;  /* +48 */
    gchar * aud_lang;  /* +52 */
    gint dmdDelay;  /* +56 */
    gint pad_bottom;  /* +60 */
    gboolean sd_16x9;  /* +64 */
    gboolean sd_704;  /* +68 */
    double aud_gain;  /* +72 */
    TwcEss * ess;  /* +80 */
    int nielsenOpt;  /* +84 */
    const gchar * nielsenSid;  /* +88 */
    gboolean niel_switch;  /* +92 */
    const gchar * niel_next_sid;  /* +96 */
    long long int niel_pts;  /* +104 */
    GstElement * vid_frame_queue;  /* +112 */
    GstElement * vid_box;  /* +116 */
    GstElement * vid_convert;  /* +120 */
    GstElement * vid_frame_queue_fc;  /* +124 */
    GstElement * vid_enc;  /* +128 */
    GstElement * vid_mpeg_queue;  /* +132 */
    GstElement * aud_frame_queue;  /* +136 */
    GstElement * aud_level;  /* +140 */
    GstElement * aud_niel_enc;  /* +144 */
    GstElement * aud_convert;  /* +148 */
    GstElement * aud_enc;  /* +152 */
    GstElement * aud_ac3_queue;  /* +156 */
    GstElement * aud_ac3_tee;  /* +160 */
    GstElement * aud_ac3_queue_dupe;  /* +164 */
    GstPad * dpi_pad;  /* +168 */
    TwcA52MetaQueueConsumer a52Mdc;  /* +176 */
};  /* ../I2jGstLib/TwcEncoderOutMgr.h:75 */
#endif /* TWCTAG__TwcEncoderOutMgr_DEFINED */

#ifndef TWCTAG__TwcEncoderOutMgrClass_DEFINED
#define TWCTAG__TwcEncoderOutMgrClass_DEFINED
struct _TwcEncoderOutMgrClass {  /* ../I2jGstLib/TwcEncoderOutMgr.h:129 */  /* size 100 */
    TwcOutMgrClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcEncoderOutMgr.h:129 */
#endif /* TWCTAG__TwcEncoderOutMgrClass_DEFINED */

#ifndef TWCTAG__TwcEsDecodeBin_DEFINED
#define TWCTAG__TwcEsDecodeBin_DEFINED
struct _TwcEsDecodeBin {  /* ../I2jGstLib/TwcEsDecodeBin.h:35 */  /* size 752 */
    GObject base;  /* +0 */
    char * name;  /* +12 */
    char * sfx;  /* +16 */
    int client_ix;  /* +20 */
    int frame_width;  /* +24 */
    int frame_height;  /* +28 */
    int aspectNum;  /* +32 */
    int aspectDen;  /* +36 */
    int use;  /* +40 */
    TwcDecodeBinInOpt opts;  /* +44 */
    int useFilmMode;  /* +48 */
    int videoScaleOpt;  /* +52 */
    int useVideoBox;  /* +56 */
    int bcstAudio;  /* +60 */
    int downMixOpt;  /* +64 */
    int h264;  /* +68 */
    GstCaps * vid_out_caps;  /* +72 */
    GstCaps * aud_out_caps;  /* +76 */
    double dropVid;  /* +80 */
    double dropAud;  /* +88 */
    TwcCcQueue * ccQueue;  /* +96 */
    TwcA52MetaQueue * a52MdQueue;  /* +100 */
    int useOverlay;  /* +104 */
    guint64 out_queue_min_delay;  /* +112 */
    int postScaleOpt;  /* +120 */
    GstElement * bin;  /* +124 */
    GstPad * vid_in_pad;  /* +128 */
    GstPad * aud_in_pad;  /* +132 */
    GstPad * vid_out_pad;  /* +136 */
    GstPad * aud_out_pad;  /* +140 */
    TwcCcQueueSrc ccQueueSrc;  /* +144 */
    TwcA52MetaQueueSrc a52MdQueueSrc;  /* +184 */
    GstElement * bcst_vid_mpeg_queue;  /* +224 */
    GstElement * bcst_vid_mpeg_parser;  /* +228 */
    GstElement * bcst_vid_mpeg_decoder;  /* +232 */
    GstElement * bcst_vid_frame_queue;  /* +236 */
    GstElement * bcst_vid_film_mode;  /* +240 */
    GstElement * bcst_vid_frame_convert;  /* +244 */
    GstElement * bcst_vid_vitc_overlay;  /* +248 */
    GstElement * bcst_vid_videoscale;  /* +252 */
    GstElement * bcst_vid_videobox;  /* +256 */
    GstElement * bcst_vid_videorate;  /* +260 */
    GstElement * bcst_vid_frame_queue_fc;  /* +264 */
    GstElement * vid_out_capsfilter;  /* +268 */
    GstElement * bcst_aud_a52_queue;  /* +272 */
    GstElement * bcst_aud_a52_parse;  /* +276 */
    GstElement * bcst_aud_a52_dec;  /* +280 */
    GstElement * bcst_aud_cvt;  /* +284 */
    GstElement * aud_out_capsfilter;  /* +288 */
    TwcMpegUserData mpegUserData;  /* +296 */
    TwcH264Sei seiMgr;  /* +512 */
    TwcA52MdCapture a52MdCapture;  /* +696 */
};  /* ../I2jGstLib/TwcEsDecodeBin.h:35 */
#endif /* TWCTAG__TwcEsDecodeBin_DEFINED */

#ifndef TWCTAG__TwcFileDecodeBin_DEFINED
#define TWCTAG__TwcFileDecodeBin_DEFINED
struct _TwcFileDecodeBin {  /* ../I2jGstLib/TwcFileDecodeBin.h:31 */  /* size 200 */
    GObject base;  /* +0 */
    char * name;  /* +12 */
    char * sfx;  /* +16 */
    int client_ix;  /* +20 */
    TwcDecodeBinCb client_cb;  /* +24 */
    unsigned char * client_ptr;  /* +28 */
    int frame_width;  /* +32 */
    int frame_height;  /* +36 */
    int aspectNum;  /* +40 */
    int aspectDen;  /* +44 */
    TwcDecodeBinInOpt opts;  /* +48 */
    int use;  /* +52 */
    char * filePath;  /* +56 */
    int fileEosSecs;  /* +60 */
    int bcstPgm;  /* +64 */
    int bcstInVidPid;  /* +68 */
    int bcstInAudPid;  /* +72 */
    int useFilmMode;  /* +76 */
    int videoScaleOpt;  /* +80 */
    int useVideoBox;  /* +84 */
    int bcstAudio;  /* +88 */
    int downMixOpt;  /* +92 */
    int h264;  /* +96 */
    GstCaps * vid_out_caps;  /* +100 */
    GstCaps * aud_out_caps;  /* +104 */
    int traceFlags;  /* +108 */
    double dropVid;  /* +112 */
    double dropAud;  /* +120 */
    TwcCcQueue * ccQueue;  /* +128 */
    TwcA52MetaQueue * a52MdQueue;  /* +132 */
    int useOverlay;  /* +136 */
    guint64 out_queue_min_delay;  /* +144 */
    int postScaleOpt;  /* +152 */
    GstElement * bin;  /* +156 */
    GstPad * vid_out_pad;  /* +160 */
    GstPad * aud_out_pad;  /* +164 */
    GstElement * ts_file_src;  /* +168 */
    GstElement * ts_file_queue;  /* +172 */
    GstElement * ts_demux;  /* +176 */
    gulong ts_demux_pad_added_cb_id;  /* +180 */
    gulong ts_demux_pad_removed_cb_id;  /* +184 */
    TwcEsDecodeBin * esDecodeBin;  /* +188 */
    int vidLinked;  /* +192 */
    int audLinked;  /* +196 */
};  /* ../I2jGstLib/TwcFileDecodeBin.h:31 */
#endif /* TWCTAG__TwcFileDecodeBin_DEFINED */

#ifndef TWCTAG__TwcFilmMode_DEFINED
#define TWCTAG__TwcFilmMode_DEFINED
struct _TwcFilmMode {  /* ../I2jGstLib/TwcFilmMode.h:43 */  /* size 1232 */
    GstElement element;  /* +0 */
    GstPad * sinkpad;  /* +184 */
    GstPad * srcpad;  /* +188 */
    GstVideoInfo vinfo;  /* +192 */
    gboolean eos;  /* +304 */
    GstVideoFrame * in_frame;  /* +308 */
    GstBufferPool * bufferPool;  /* +312 */
    GstBuffer * wk_buf;  /* +316 */
    GstVideoFrame * wk_frame;  /* +320 */
    GstVideoFrame vf1;  /* +324 */
    GstVideoFrame vf2;  /* +692 */
    GstBufferFlags in_buf_flags;  /* +1060 */
    GstClockTime pts;  /* +1064 */
    GstClockTime dur;  /* +1072 */
    TwcFilmModeTraceData trc_in;  /* +1080 */
    TwcFilmModeTraceData trc_out;  /* +1120 */
    gboolean silent;  /* +1160 */
    int log_mode_holdoff;  /* +1164 */
    int film_mode;  /* +1168 */
    gboolean logged_film_mode;  /* +1172 */
    GstClockTime cpu_stamp;  /* +1176 */
    GstClockTimeDiff cpu_ticks;  /* +1184 */
    GstClockTimeDiff copy_ticks;  /* +1192 */
    GstClockTimeDiff last_copy_ticks;  /* +1200 */
    GstClockTimeDiff cpu_time;  /* +1208 */
    GstClockTimeDiff copy_cpu_time;  /* +1216 */
    int cpu_frames;  /* +1224 */
};  /* ../I2jGstLib/TwcFilmMode.h:43 */
#endif /* TWCTAG__TwcFilmMode_DEFINED */

#ifndef TWCTAG__TwcHdSdOutMgr_DEFINED
#define TWCTAG__TwcHdSdOutMgr_DEFINED
struct _TwcHdSdOutMgr {  /* ../I2jGstLib/TwcHdSdOutMgr.h:56 */  /* size 192 */
    TwcOutMgr base;  /* +0 */
    gboolean aud_opt;  /* +16 */
    gboolean dpi_opt;  /* +20 */
    TwcHdSdOutMgrOpts opts;  /* +24 */
    gboolean sd_16x9;  /* +28 */
    gboolean sd_704;  /* +32 */
    int safe_left;  /* +36 */
    int safe_right;  /* +40 */
    gint zoom_frames;  /* +44 */
    long long int zoom_start_time;  /* +48 */
    gint zoom_cur_frame;  /* +56 */
    gint zoom_bgn[4];  /* +60 */
    gint zoom_goal[4];  /* +76 */
    TwcHdSdOutMgrZoomState zoom_state;  /* +92 */
    gboolean pp_done[4];  /* +96 */
    GstElement * tee[4];  /* +112 */
    GstPad * sinkPad[4];  /* +128 */
    GstElement * vid_queue;  /* +144 */
    GstElement * vid_crop;  /* +148 */
    GstElement * vid_scale;  /* +152 */
    GstElement * vid_caps_709;  /* +156 */
    GstElement * vid_cc;  /* +160 */
    GstElement * vid_caps_601;  /* +164 */
    GstElement * vid_out;  /* +168 */
    GstElement * aud_downmix;  /* +172 */
    GstElement * aud_caps;  /* +176 */
    TwcOutMgr * children[2];  /* +180 */
    int num_children;  /* +188 */
};  /* ../I2jGstLib/TwcHdSdOutMgr.h:56 */
#endif /* TWCTAG__TwcHdSdOutMgr_DEFINED */

#ifndef TWCTAG__TwcHdSdOutMgrClass_DEFINED
#define TWCTAG__TwcHdSdOutMgrClass_DEFINED
struct _TwcHdSdOutMgrClass {  /* ../I2jGstLib/TwcHdSdOutMgr.h:100 */  /* size 100 */
    TwcOutMgrClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcHdSdOutMgr.h:100 */
#endif /* TWCTAG__TwcHdSdOutMgrClass_DEFINED */

#ifndef TWCTAG__TwcLocalOutMgr_DEFINED
#define TWCTAG__TwcLocalOutMgr_DEFINED
struct _TwcLocalOutMgr {  /* ../I2jGstLib/TwcLocalOutMgr.h:51 */  /* size 80 */
    TwcOutMgr base;  /* +0 */
    TwcLocalOutMgrVidOutType vid_out_type;  /* +16 */
    TwcLocalOutMgrAudOutType aud_out_type;  /* +20 */
    gchar * title;  /* +24 */
    gboolean maximize;  /* +28 */
    gboolean nav_events;  /* +32 */
    gboolean deinterlace;  /* +36 */
    gint deinterlace_method;  /* +40 */
    GstElement * vid_out_queue;  /* +44 */
    GstElement * vid_convert;  /* +48 */
    GstElement * vid_deinterlace;  /* +52 */
    GstElement * vid_sink;  /* +56 */
    GstElement * aud_out_queue;  /* +60 */
    GstElement * aud_convert;  /* +64 */
    GstElement * aud_resample;  /* +68 */
    GstElement * aud_sink;  /* +72 */
    int inst_no;  /* +76 */
};  /* ../I2jGstLib/TwcLocalOutMgr.h:51 */
#endif /* TWCTAG__TwcLocalOutMgr_DEFINED */

#ifndef TWCTAG__TwcLocalOutMgrClass_DEFINED
#define TWCTAG__TwcLocalOutMgrClass_DEFINED
struct _TwcLocalOutMgrClass {  /* ../I2jGstLib/TwcLocalOutMgr.h:80 */  /* size 104 */
    TwcOutMgrClass parent_class;  /* +0 */
    int inst_no;  /* +100 */
};  /* ../I2jGstLib/TwcLocalOutMgr.h:80 */
#endif /* TWCTAG__TwcLocalOutMgrClass_DEFINED */

#ifndef TWCTAG__TwcMultiOutMgr_DEFINED
#define TWCTAG__TwcMultiOutMgr_DEFINED
struct _TwcMultiOutMgr {  /* ../I2jGstLib/TwcMultiOutMgr.h:30 */  /* size 104 */
    TwcOutMgr base;  /* +0 */
    int inst;  /* +16 */
    gboolean pp_done[4];  /* +20 */
    GstElement * tee[4];  /* +36 */
    GstPad * sinkPad[4];  /* +52 */
    TwcOutMgr * children[8];  /* +68 */
    int num_children;  /* +100 */
};  /* ../I2jGstLib/TwcMultiOutMgr.h:30 */
#endif /* TWCTAG__TwcMultiOutMgr_DEFINED */

#ifndef TWCTAG__TwcMultiOutMgrClass_DEFINED
#define TWCTAG__TwcMultiOutMgrClass_DEFINED
struct _TwcMultiOutMgrClass {  /* ../I2jGstLib/TwcMultiOutMgr.h:52 */  /* size 100 */
    TwcOutMgrClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcMultiOutMgr.h:52 */
#endif /* TWCTAG__TwcMultiOutMgrClass_DEFINED */

#ifndef TWCTAG__TwcNullOutMgr_DEFINED
#define TWCTAG__TwcNullOutMgr_DEFINED
struct _TwcNullOutMgr {  /* ../I2jGstLib/TwcNullOutMgr.h:30 */  /* size 64 */
    TwcOutMgr base;  /* +0 */
    gboolean do_audio;  /* +16 */
    gboolean do_audio_em;  /* +20 */
    gboolean do_dpi;  /* +24 */
    GstElement * vid_frame_queue;  /* +28 */
    GstElement * vid_sink;  /* +32 */
    GstElement * aud_frame_queue[2];  /* +36 */
    GstElement * aud_sink[2];  /* +44 */
    GstElement * dpi_queue;  /* +52 */
    GstElement * dpi_sink;  /* +56 */
    int instance;  /* +60 */
};  /* ../I2jGstLib/TwcNullOutMgr.h:30 */
#endif /* TWCTAG__TwcNullOutMgr_DEFINED */

#ifndef TWCTAG__TwcNullOutMgrClass_DEFINED
#define TWCTAG__TwcNullOutMgrClass_DEFINED
struct _TwcNullOutMgrClass {  /* ../I2jGstLib/TwcNullOutMgr.h:54 */  /* size 100 */
    TwcOutMgrClass parent_class;  /* +0 */
};  /* ../I2jGstLib/TwcNullOutMgr.h:54 */
#endif /* TWCTAG__TwcNullOutMgrClass_DEFINED */

#ifndef TWCTAG__TwcStarDataBin_DEFINED
#define TWCTAG__TwcStarDataBin_DEFINED
struct _TwcStarDataBin {  /* ../I2jGstLib/TwcStarDataBin.h:55 */  /* size 152 */
    GObject base;  /* +0 */
    char * name;  /* +12 */
    char * sfx;  /* +16 */
    TwcStarDataBinInOpt opts;  /* +20 */
    char * udpPath;  /* +24 */
    char * bcstInIf;  /* +28 */
    char * bcstInSrc;  /* +32 */
    int traceFlags;  /* +36 */
    GstElement * bin;  /* +40 */
    GstElement * ts_udp_src;  /* +44 */
    GstElement * ts_demux;  /* +48 */
    TwcStarDataBinStarDataPid starDataPid[8];  /* +52 */
    int starDataPids;  /* +148 */
};  /* ../I2jGstLib/TwcStarDataBin.h:55 */
#endif /* TWCTAG__TwcStarDataBin_DEFINED */

#ifndef TWCTAG__TwcTsDecodeBin_DEFINED
#define TWCTAG__TwcTsDecodeBin_DEFINED
struct _TwcTsDecodeBin {  /* ../I2jGstLib/TwcTsDecodeBin.h:42 */  /* size 200 */
    GObject base;  /* +0 */
    char * name;  /* +12 */
    char * sfx;  /* +16 */
    int client_ix;  /* +20 */
    TwcDecodeBinCb client_cb;  /* +24 */
    unsigned char * client_ptr;  /* +28 */
    int frame_width;  /* +32 */
    int frame_height;  /* +36 */
    int aspectNum;  /* +40 */
    int aspectDen;  /* +44 */
    TwcDecodeBinInOpt opts;  /* +48 */
    int use;  /* +52 */
    char * udpPath;  /* +56 */
    char * bcstInIf;  /* +60 */
    char * bcstInSrc;  /* +64 */
    int bcstPgm;  /* +68 */
    int bcstInVidPid;  /* +72 */
    int bcstInAudPid;  /* +76 */
    int useFilmMode;  /* +80 */
    int videoScaleOpt;  /* +84 */
    int useVideoBox;  /* +88 */
    int bcstAudio;  /* +92 */
    int downMixOpt;  /* +96 */
    int h264;  /* +100 */
    GstCaps * vid_out_caps;  /* +104 */
    GstCaps * aud_out_caps;  /* +108 */
    char * dpiInPids;  /* +112 */
    int traceFlags;  /* +116 */
    double dropVid;  /* +120 */
    double dropAud;  /* +128 */
    TwcCcQueue * ccQueue;  /* +136 */
    TwcA52MetaQueue * a52MdQueue;  /* +140 */
    int useOverlay;  /* +144 */
    guint64 out_queue_min_delay;  /* +152 */
    int postScaleOpt;  /* +160 */
    GstElement * bin;  /* +164 */
    GstPad * vid_out_pad;  /* +168 */
    GstPad * aud_out_pad;  /* +172 */
    GstPad * dpi_out_pad;  /* +176 */
    TwcTsEsSrc * tsEsSrc;  /* +180 */
    TwcEsDecodeBin * esDecodeBin;  /* +184 */
    int vidLinked;  /* +188 */
    int audLinked;  /* +192 */
    int dpiLinked;  /* +196 */
};  /* ../I2jGstLib/TwcTsDecodeBin.h:42 */
#endif /* TWCTAG__TwcTsDecodeBin_DEFINED */

#ifndef TWCTAG__TwcTsEsSrc_DEFINED
#define TWCTAG__TwcTsEsSrc_DEFINED
struct _TwcTsEsSrc {  /* ../I2jGstLib/TwcTsEsSrc.h:75 */  /* size 208 */
    GObject base;  /* +0 */
    char * name;  /* +12 */
    char * sfx;  /* +16 */
    int client_ix;  /* +20 */
    void (*client_cb)(unsigned char * , TwcTsEsSrc * , int , TwcTsEsSrcCbp * );  /* +24 */
    unsigned char * client_ptr;  /* +28 */
    TwcDecodeBinInOpt opts;  /* +32 */
    char * udpPath;  /* +36 */
    char * bcstInIf;  /* +40 */
    char * bcstInSrc;  /* +44 */
    int bcstPgm;  /* +48 */
    char * bcstPgms;  /* +52 */
    gboolean useTsUdpQueue;  /* +56 */
    char * dpiInPids;  /* +60 */
    int traceFlags;  /* +64 */
    GstElement * bin;  /* +68 */
    GstPad * dpi_out_pad;  /* +72 */
    GstElement * ts_udp_src;  /* +76 */
    GstElement * ts_udp_queue;  /* +80 */
    GstElement * ts_demux;  /* +84 */
    gulong ts_demux_pad_added_cb_id;  /* +88 */
    gulong ts_demux_pad_removed_cb_id;  /* +92 */
    GstElement * bcst_dpi;  /* +96 */
    GstElement * bcst_dpi_queue;  /* +100 */
    TwcTsEsSrcStarDataPid starDataPid[8];  /* +104 */
    int starDataPids;  /* +200 */
    int dpiLinked;  /* +204 */
};  /* ../I2jGstLib/TwcTsEsSrc.h:75 */
#endif /* TWCTAG__TwcTsEsSrc_DEFINED */

#ifndef TWCTAG__TwcTsMuxEss_DEFINED
#define TWCTAG__TwcTsMuxEss_DEFINED
struct _TwcTsMuxEss {  /* ../I2jGstLib/TwcTsMuxEss.h:70 */  /* size 120 */
    TwcEss base;  /* +0 */
    int inst_no;  /* +16 */
    gchar * udp_host;  /* +20 */
    int udp_port;  /* +24 */
    gchar * udp_if;  /* +28 */
    int udp_ttl;  /* +32 */
    int do_audio;  /* +36 */
    gboolean do_dpi;  /* +40 */
    gchar * dpi_pids;  /* +44 */
    int dpi_opts;  /* +48 */
    int dpi_dur;  /* +52 */
    TwcTsMuxEssDest dest;  /* +56 */
    gchar * file_path;  /* +60 */
    gint opt;  /* +64 */
    gboolean dpi_returned;  /* +68 */
    GstStructure * pgm_map;  /* +72 */
    GstElement * dpi_queue;  /* +76 */
    GstElement * dpi_tee;  /* +80 */
    GstElement * dpi_queue_dupe;  /* +84 */
    gboolean dual_dpi;  /* +88 */
    GstElement * mux;  /* +92 */
    GstElement * ts_queue;  /* +96 */
    GstElement * payloader;  /* +100 */
    GstElement * udp_sink;  /* +104 */
    GstElement * file_sink;  /* +108 */
    GstElement * aud_file_sink;  /* +112 */
    GstElement * vid_file_sink;  /* +116 */
};  /* ../I2jGstLib/TwcTsMuxEss.h:70 */
#endif /* TWCTAG__TwcTsMuxEss_DEFINED */

#ifndef TWCTAG__TwcTsPgmMgr_DEFINED
#define TWCTAG__TwcTsPgmMgr_DEFINED
struct _TwcTsPgmMgr {  /* ../I2jGstLib/TwcTsPgmMgr.h:105 */  /* size 160 */
    GObject base;  /* +0 */
    GstElement * bin;  /* +12 */
    char * name;  /* +16 */
    char * sfx;  /* +20 */
    int client_ix;  /* +24 */
    TwcTsPgmMgrPgmPrms * pgmPrms;  /* +28 */
    int numPgms;  /* +32 */
    TwcTsPgmMgrTsPrms * tsPrms;  /* +36 */
    int numTsEs;  /* +40 */
    TwcEsDecodeBin * esDecodeBin;  /* +44 */
    int bcstAudio;  /* +48 */
    TwcDecodeBinCb client_cb;  /* +52 */
    unsigned char * client_ptr;  /* +56 */
    TwcTsPgmMgrTs * tss;  /* +60 */
    TwcTsPgmMgrPgm * pgms;  /* +64 */
    int numParsers;  /* +68 */
    GstElement * vidInSel;  /* +72 */
    GstElement * audInSel;  /* +76 */
    GMutex * lock;  /* +80 */
    TwcTsPgmMgrSs swState;  /* +84 */
    int swTimer;  /* +88 */
    int swFrames;  /* +92 */
    gint64 swTime;  /* +96 */
    TwcTsPgmMgrPgm * curPgm;  /* +104 */
    TwcTsPgmMgrPgm * nxtPgm;  /* +108 */
    long long int swLastPts;  /* +112 */
    long long int swLastDts;  /* +120 */
    long long int swWkeyPts;  /* +128 */
    long long int swWkeyDts;  /* +136 */
    int swRqs;  /* +144 */
    int swOk;  /* +148 */
    int swIgnored;  /* +152 */
    int swCanceled;  /* +156 */
};  /* ../I2jGstLib/TwcTsPgmMgr.h:105 */
#endif /* TWCTAG__TwcTsPgmMgr_DEFINED */

#ifndef TWCTAG__TwcTsSrc_DEFINED
#define TWCTAG__TwcTsSrc_DEFINED
struct _TwcTsSrc {  /* ../I2jGstLib/TwcTsSrc.h:73 */  /* size 2000 */
    GstPushSrc element;  /* +0 */
    gchar * host;  /* +464 */
    gint port;  /* +468 */
    gchar * multi_iface;  /* +472 */
    gchar * multi_src;  /* +476 */
    gint buffer_size;  /* +480 */
    gboolean auto_multicast;  /* +484 */
    gboolean reuse;  /* +488 */
    guint64 timeout;  /* +496 */
    guint kill_packets;  /* +504 */
    GstBufferPool * dmx_bufferPool;  /* +508 */
    int sock;  /* +512 */
    struct TwcTsPktHandler_s * * pid_lut;  /* +516 */
    gint rx_pos;  /* +520 */
    gboolean stop;  /* +524 */
    gchar * uri;  /* +528 */
    guint64 nu1;  /* +536 */
    guint8 rx_buf[1316];  /* +544 */
    TwcTsPhDemux ph_demux;  /* +1860 */
    int num_data_pids;  /* +1936 */
    TwcTsPhMpeUdp * mpe_handlers;  /* +1940 */
    TwcTsMpeTx mpe_tx;  /* +1944 */
    TwcTsMpePcapTx pcap_tx;  /* +1968 */
    gboolean pcap_enabled;  /* +1980 */
    TwcTsCcChecker * tsCcChecker;  /* +1984 */
    guint32 numTpInBuffers;  /* +1988 */
    guint32 numTpInBits;  /* +1992 */
};  /* ../I2jGstLib/TwcTsSrc.h:73 */
#endif /* TWCTAG__TwcTsSrc_DEFINED */

#ifndef TWCTAG__TwcVizGstClient_DEFINED
#define TWCTAG__TwcVizGstClient_DEFINED
struct _TwcVizGstClient {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:112 */  /* size 80 */
    TwcVizGstClientRole role;  /* +0 */
    TwcVizGstShm * shm;  /* +4 */
    TwcShmMemory shrMem;  /* +8 */
    TwcShmMutex shmMutex;  /* +20 */
    TwcShmEvent lclEvent;  /* +36 */
    TwcShmEvent rmtEvent;  /* +44 */
    unsigned char * frames;  /* +52 */
    TwcShmMemory framesShrMem;  /* +56 */
    TwcShmQueueCcb frameQCcb;  /* +68 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:112 */
#endif /* TWCTAG__TwcVizGstClient_DEFINED */

#ifndef TWCTAG__twcanon_dc1c_DEFINED
#define TWCTAG__twcanon_dc1c_DEFINED
struct _twcanon_dc1c {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcFilePlayerFlags flags;  /* +16 */
    unsigned int id;  /* +20 */
    char filePath[256];  /* +24 */
    TwcShmRpcFilePlayerFmt fmt;  /* +280 */
    TwcShmRpcFilePlayerEnc enc;  /* +284 */
    int bcstPgm;  /* +288 */
    unsigned int vitcStart;  /* +292 */
    unsigned int vitcEnd;  /* +296 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */
#endif /* TWCTAG__twcanon_dc1c_DEFINED */

#ifndef TWCTAG__twcanon_deba_DEFINED
#define TWCTAG__twcanon_deba_DEFINED
struct _twcanon_deba {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */  /* size 36 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcSwitchProgramRc rc;  /* +16 */
    TwcShmRpcSwitchProgramFlags flags;  /* +20 */
    unsigned int switchTime;  /* +24 */
    int nielId;  /* +28 */
    int bcstId;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */
#endif /* TWCTAG__twcanon_deba_DEFINED */

#ifndef TWCTAG__twcanon_df4a_DEFINED
#define TWCTAG__twcanon_df4a_DEFINED
union _twcanon_df4a {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +None */
    TwcShmRpcTimerRqInfo timer;  /* +None */
    TwcShmRpcTimerRqInfoExt timerExt;  /* +None */
    TwcShmRpcPlayFileRqInfo playFile;  /* +None */
    TwcShmRpcSwitchProgramRqInfo switchProgram;  /* +None */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */
#endif /* TWCTAG__twcanon_df4a_DEFINED */

#ifndef TWCTAG__twcanon_36950_DEFINED
#define TWCTAG__twcanon_36950_DEFINED
struct _twcanon_36950 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_36950_DEFINED */

#ifndef TWCTAG__twcanon_51491_DEFINED
#define TWCTAG__twcanon_51491_DEFINED
struct _twcanon_51491 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_51491_DEFINED */

#ifndef TWCTAG__twcanon_573b2_DEFINED
#define TWCTAG__twcanon_573b2_DEFINED
struct _twcanon_573b2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:39 */  /* size 48 */
    TwcVizGstTimestamp timeStamp;  /* +0 */
    long long int timeDur;  /* +16 */
    TwcVizGstAudFmt audFmt;  /* +24 */
    int audSamples;  /* +28 */
    UINT8 audLevel[8];  /* +32 */
    int fillFrame;  /* +40 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:39 */
#endif /* TWCTAG__twcanon_573b2_DEFINED */

#ifndef TWCTAG__twcanon_5e3b7_DEFINED
#define TWCTAG__twcanon_5e3b7_DEFINED
struct _twcanon_5e3b7 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:39 */  /* size 48 */
    TwcVizGstTimestamp timeStamp;  /* +0 */
    long long int timeDur;  /* +16 */
    TwcVizGstAudFmt audFmt;  /* +24 */
    int audSamples;  /* +28 */
    UINT8 audLevel[8];  /* +32 */
    int fillFrame;  /* +40 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:39 */
#endif /* TWCTAG__twcanon_5e3b7_DEFINED */

#ifndef TWCTAG__twcanon_857e1_DEFINED
#define TWCTAG__twcanon_857e1_DEFINED
struct _twcanon_857e1 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_857e1_DEFINED */

#ifndef TWCTAG__twcanon_93eb7_DEFINED
#define TWCTAG__twcanon_93eb7_DEFINED
struct _twcanon_93eb7 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_93eb7_DEFINED */

#ifndef TWCTAG__twcanon_98d67_DEFINED
#define TWCTAG__twcanon_98d67_DEFINED
struct _twcanon_98d67 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_98d67_DEFINED */

#ifndef TWCTAG__twcanon_b4288_DEFINED
#define TWCTAG__twcanon_b4288_DEFINED
struct _twcanon_b4288 {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:73 */  /* size 80 */
    TwcPrcPlayer * player;  /* +0 */
    GstPad * prc_pad;  /* +4 */
    GstPad * is_pad;  /* +8 */
    GstElement * is;  /* +12 */
    gboolean is_vid;  /* +16 */
    gboolean stopping;  /* +20 */
    TwcPrcPlayer_State state;  /* +24 */
    gulong block_id;  /* +28 */
    gulong stamp_id;  /* +32 */
    long long int time_base;  /* +40 */
    long long int first_ts;  /* +48 */
    gint frames;  /* +56 */
    gint64 switch_ts;  /* +64 */
    gboolean stop_forced;  /* +72 */
};  /* ../I2jGstLib/prc/TwcPrcPlayer.h:73 */
#endif /* TWCTAG__twcanon_b4288_DEFINED */

#ifndef TWCTAG__twcanon_b45eb_DEFINED
#define TWCTAG__twcanon_b45eb_DEFINED
struct _twcanon_b45eb {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcFilePlayerFlags flags;  /* +16 */
    unsigned int id;  /* +20 */
    char filePath[256];  /* +24 */
    TwcShmRpcFilePlayerFmt fmt;  /* +280 */
    TwcShmRpcFilePlayerEnc enc;  /* +284 */
    int bcstPgm;  /* +288 */
    unsigned int vitcStart;  /* +292 */
    unsigned int vitcEnd;  /* +296 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */
#endif /* TWCTAG__twcanon_b45eb_DEFINED */

#ifndef TWCTAG__twcanon_b486e_DEFINED
#define TWCTAG__twcanon_b486e_DEFINED
struct _twcanon_b486e {  /* ../I2jGstLib/prc/TwcPrcMgr.h:76 */  /* size 112 */
    GstElement * pipeline;  /* +0 */
    TwcPrcPlPort * pl_ports;  /* +4 */
    TwcPrcSettings * settings;  /* +8 */
    GstClock * gstClock;  /* +12 */
    gint64 vizOffset;  /* +16 */
    GQueue * pend_queue;  /* +24 */
    GQueue * sched_queue;  /* +28 */
    gint sched_id;  /* +32 */
    HANDLE serviceThreadHandle;  /* +36 */
    DWORD serviceThreadID;  /* +40 */
    TwcPrcMgrState state;  /* +44 */
    TwcLocalMutex lock;  /* +48 */
    TwcPrcPlayer * cur_player;  /* +80 */
    TwcPrcPlayer * nxt_player;  /* +84 */
    int nxt_port;  /* +88 */
    int traceFlags;  /* +92 */
    int num_scheduled;  /* +96 */
    int num_played;  /* +100 */
    int num_dropped;  /* +104 */
};  /* ../I2jGstLib/prc/TwcPrcMgr.h:76 */
#endif /* TWCTAG__twcanon_b486e_DEFINED */

#ifndef TWCTAG__twcanon_bac24_DEFINED
#define TWCTAG__twcanon_bac24_DEFINED
struct _twcanon_bac24 {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:73 */  /* size 80 */
    TwcPrcPlayer * player;  /* +0 */
    GstPad * prc_pad;  /* +4 */
    GstPad * is_pad;  /* +8 */
    GstElement * is;  /* +12 */
    gboolean is_vid;  /* +16 */
    gboolean stopping;  /* +20 */
    TwcPrcPlayer_State state;  /* +24 */
    gulong block_id;  /* +28 */
    gulong stamp_id;  /* +32 */
    long long int time_base;  /* +40 */
    long long int first_ts;  /* +48 */
    gint frames;  /* +56 */
    gint64 switch_ts;  /* +64 */
    gboolean stop_forced;  /* +72 */
};  /* ../I2jGstLib/prc/TwcPrcPlayer.h:73 */
#endif /* TWCTAG__twcanon_bac24_DEFINED */

#ifndef TWCTAG__twcanon_ef4d8_DEFINED
#define TWCTAG__twcanon_ef4d8_DEFINED
struct _twcanon_ef4d8 {  /* ../I2jGstLib/TwcNielsenEncoder.c:69 */  /* size 12 */
    const char * gst_name;  /* +0 */
    TwcNielsenEnc_SampFmt sampFmt;  /* +4 */
    gint8 sig_bytes;  /* +8 */
    gint8 bytes_per_chan;  /* +9 */
};  /* ../I2jGstLib/TwcNielsenEncoder.c:69 */
#endif /* TWCTAG__twcanon_ef4d8_DEFINED */

#ifndef TWCTAG__twcanon_12b847_DEFINED
#define TWCTAG__twcanon_12b847_DEFINED
struct _twcanon_12b847 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_12b847_DEFINED */

#ifndef TWCTAG__twcanon_15bb2c_DEFINED
#define TWCTAG__twcanon_15bb2c_DEFINED
union _twcanon_15bb2c {  /* ../I2jGstLib/TwcTsEsSrc.h:42 */  /* size 16 */
    struct TwcTsEsSrcCbp_PadAdded PadAdded;  /* +None */
    struct TwcTsEsSrcCbp_PadRemoved PadRemoved;  /* +None */
};  /* ../I2jGstLib/TwcTsEsSrc.h:42 */
#endif /* TWCTAG__twcanon_15bb2c_DEFINED */

#ifndef TWCTAG__twcanon_168233_DEFINED
#define TWCTAG__twcanon_168233_DEFINED
union _twcanon_168233 {  /* ../I2jGstLib/TwcTsEsSrc.h:42 */  /* size 16 */
    struct TwcTsEsSrcCbp_PadAdded PadAdded;  /* +None */
    struct TwcTsEsSrcCbp_PadRemoved PadRemoved;  /* +None */
};  /* ../I2jGstLib/TwcTsEsSrc.h:42 */
#endif /* TWCTAG__twcanon_168233_DEFINED */

#ifndef TWCTAG__twcanon_1790bd_DEFINED
#define TWCTAG__twcanon_1790bd_DEFINED
union _twcanon_1790bd {  /* ../I2jGstLib/TwcTsEsSrc.h:42 */  /* size 16 */
    struct TwcTsEsSrcCbp_PadAdded PadAdded;  /* +None */
    struct TwcTsEsSrcCbp_PadRemoved PadRemoved;  /* +None */
};  /* ../I2jGstLib/TwcTsEsSrc.h:42 */
#endif /* TWCTAG__twcanon_1790bd_DEFINED */

#ifndef TWCTAG__twcanon_19f4d8_DEFINED
#define TWCTAG__twcanon_19f4d8_DEFINED
struct _twcanon_19f4d8 {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:59 */  /* size 104 */
    guint8 stream_id;  /* +0 */
    guint16 packet_length;  /* +2 */
    guint16 header_size;  /* +4 */
    guint8 scrambling_control;  /* +6 */
    PESHeaderFlags flags;  /* +8 */
    guint64 PTS;  /* +16 */
    guint64 DTS;  /* +24 */
    guint64 ESCR;  /* +32 */
    guint32 ES_rate;  /* +40 */
    PESTrickModeControl trick_mode;  /* +44 */
    PESFieldID field_id;  /* +48 */
    gboolean intra_slice_refresh;  /* +52 */
    guint8 frequency_truncation;  /* +56 */
    guint8 rep_cntrl;  /* +57 */
    guint8 additional_copy_info;  /* +58 */
    guint16 previous_PES_packet_CRC;  /* +60 */
    const guint8 * private_data;  /* +64 */
    guint8 pack_header_size;  /* +68 */
    const guint8 * pack_header;  /* +72 */
    gint8 program_packet_sequence_counter;  /* +76 */
    gboolean MPEG1_MPEG2_identifier;  /* +80 */
    guint8 original_stuff_length;  /* +84 */
    guint32 P_STD_buffer_size;  /* +88 */
    gsize extension_field_length;  /* +92 */
    guint8 stream_id_extension;  /* +96 */
    const guint8 * stream_id_extension_data;  /* +100 */
};  /* ../I2jGstLib/mpegtsdemux/pesparse.h:59 */
#endif /* TWCTAG__twcanon_19f4d8_DEFINED */

#ifndef TWCTAG__twcanon_1a6200_DEFINED
#define TWCTAG__twcanon_1a6200_DEFINED
struct _twcanon_1a6200 {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:59 */  /* size 104 */
    guint8 stream_id;  /* +0 */
    guint16 packet_length;  /* +2 */
    guint16 header_size;  /* +4 */
    guint8 scrambling_control;  /* +6 */
    PESHeaderFlags flags;  /* +8 */
    guint64 PTS;  /* +16 */
    guint64 DTS;  /* +24 */
    guint64 ESCR;  /* +32 */
    guint32 ES_rate;  /* +40 */
    PESTrickModeControl trick_mode;  /* +44 */
    PESFieldID field_id;  /* +48 */
    gboolean intra_slice_refresh;  /* +52 */
    guint8 frequency_truncation;  /* +56 */
    guint8 rep_cntrl;  /* +57 */
    guint8 additional_copy_info;  /* +58 */
    guint16 previous_PES_packet_CRC;  /* +60 */
    const guint8 * private_data;  /* +64 */
    guint8 pack_header_size;  /* +68 */
    const guint8 * pack_header;  /* +72 */
    gint8 program_packet_sequence_counter;  /* +76 */
    gboolean MPEG1_MPEG2_identifier;  /* +80 */
    guint8 original_stuff_length;  /* +84 */
    guint32 P_STD_buffer_size;  /* +88 */
    gsize extension_field_length;  /* +92 */
    guint8 stream_id_extension;  /* +96 */
    const guint8 * stream_id_extension_data;  /* +100 */
};  /* ../I2jGstLib/mpegtsdemux/pesparse.h:59 */
#endif /* TWCTAG__twcanon_1a6200_DEFINED */

#ifndef TWCTAG__twcanon_1b726e_DEFINED
#define TWCTAG__twcanon_1b726e_DEFINED
struct _twcanon_1b726e {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:39 */  /* size 48 */
    TwcVizGstTimestamp timeStamp;  /* +0 */
    long long int timeDur;  /* +16 */
    TwcVizGstAudFmt audFmt;  /* +24 */
    int audSamples;  /* +28 */
    UINT8 audLevel[8];  /* +32 */
    int fillFrame;  /* +40 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:39 */
#endif /* TWCTAG__twcanon_1b726e_DEFINED */

#ifndef TWCTAG__twcanon_1b9bf6_DEFINED
#define TWCTAG__twcanon_1b9bf6_DEFINED
union _twcanon_1b9bf6 {  /* ../I2jGstLib/TwcTsEsSrc.h:42 */  /* size 16 */
    struct TwcTsEsSrcCbp_PadAdded PadAdded;  /* +None */
    struct TwcTsEsSrcCbp_PadRemoved PadRemoved;  /* +None */
};  /* ../I2jGstLib/TwcTsEsSrc.h:42 */
#endif /* TWCTAG__twcanon_1b9bf6_DEFINED */

#ifndef TWCTAG__twcanon_1baad9_DEFINED
#define TWCTAG__twcanon_1baad9_DEFINED
struct _twcanon_1baad9 {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */  /* size 80 */
    TwcPrcPlayer * player;  /* +0 */
    GstPad * prc_pad;  /* +4 */
    GstPad * is_pad;  /* +8 */
    GstElement * is;  /* +12 */
    gboolean is_vid;  /* +16 */
    gboolean stopping;  /* +20 */
    TwcPrcPlayer_State state;  /* +24 */
    gulong block_id;  /* +28 */
    gulong stamp_id;  /* +32 */
    long long int time_base;  /* +40 */
    long long int first_ts;  /* +48 */
    gint frames;  /* +56 */
    gint64 switch_ts;  /* +64 */
    gboolean stop_forced;  /* +72 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */
#endif /* TWCTAG__twcanon_1baad9_DEFINED */

#ifndef TWCTAG__twcanon_1baf0d_DEFINED
#define TWCTAG__twcanon_1baf0d_DEFINED
struct _twcanon_1baf0d {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcFilePlayerFlags flags;  /* +16 */
    unsigned int id;  /* +20 */
    char filePath[256];  /* +24 */
    TwcShmRpcFilePlayerFmt fmt;  /* +280 */
    TwcShmRpcFilePlayerEnc enc;  /* +284 */
    int bcstPgm;  /* +288 */
    unsigned int vitcStart;  /* +292 */
    unsigned int vitcEnd;  /* +296 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */
#endif /* TWCTAG__twcanon_1baf0d_DEFINED */

#ifndef TWCTAG__twcanon_1bb19f_DEFINED
#define TWCTAG__twcanon_1bb19f_DEFINED
struct _twcanon_1bb19f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */  /* size 36 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcSwitchProgramRc rc;  /* +16 */
    TwcShmRpcSwitchProgramFlags flags;  /* +20 */
    unsigned int switchTime;  /* +24 */
    int nielId;  /* +28 */
    int bcstId;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */
#endif /* TWCTAG__twcanon_1bb19f_DEFINED */

#ifndef TWCTAG__twcanon_1bb22c_DEFINED
#define TWCTAG__twcanon_1bb22c_DEFINED
union _twcanon_1bb22c {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +None */
    TwcShmRpcTimerRqInfo timer;  /* +None */
    TwcShmRpcTimerRqInfoExt timerExt;  /* +None */
    TwcShmRpcPlayFileRqInfo playFile;  /* +None */
    TwcShmRpcSwitchProgramRqInfo switchProgram;  /* +None */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */
#endif /* TWCTAG__twcanon_1bb22c_DEFINED */

#ifndef TWCTAG__twcanon_1bb43d_DEFINED
#define TWCTAG__twcanon_1bb43d_DEFINED
struct _twcanon_1bb43d {  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */  /* size 112 */
    GstElement * pipeline;  /* +0 */
    TwcPrcPlPort * pl_ports;  /* +4 */
    TwcPrcSettings * settings;  /* +8 */
    GstClock * gstClock;  /* +12 */
    gint64 vizOffset;  /* +16 */
    GQueue * pend_queue;  /* +24 */
    GQueue * sched_queue;  /* +28 */
    gint sched_id;  /* +32 */
    HANDLE serviceThreadHandle;  /* +36 */
    DWORD serviceThreadID;  /* +40 */
    TwcPrcMgrState state;  /* +44 */
    TwcLocalMutex lock;  /* +48 */
    TwcPrcPlayer * cur_player;  /* +80 */
    TwcPrcPlayer * nxt_player;  /* +84 */
    int nxt_port;  /* +88 */
    int traceFlags;  /* +92 */
    int num_scheduled;  /* +96 */
    int num_played;  /* +100 */
    int num_dropped;  /* +104 */
};  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */
#endif /* TWCTAG__twcanon_1bb43d_DEFINED */

#ifndef TWCTAG__twcanon_1bcb29_DEFINED
#define TWCTAG__twcanon_1bcb29_DEFINED
struct _twcanon_1bcb29 {  /* ../I2jPipeline/I2jRpcSvr.h:14 */  /* size 188 */
    I2JPipeline * pipeline;  /* +0 */
    TwcShmPipeServer spServer;  /* +4 */
    volatile const char * serverState;  /* +112 */
    TwcLocalMutex lock;  /* +116 */
    TwcShmRqPool rqPool;  /* +148 */
    TwcShmRpcActiveRqMgr rqActv;  /* +160 */
    HANDLE timerThreadHandle;  /* +168 */
    DWORD timerThreadID;  /* +172 */
    volatile const char * timerState;  /* +176 */
    int numClients;  /* +180 */
    int numRequests;  /* +184 */
};  /* ../I2jPipeline/I2jRpcSvr.h:14 */
#endif /* TWCTAG__twcanon_1bcb29_DEFINED */

#ifndef TWCTAG__twcanon_1bed14_DEFINED
#define TWCTAG__twcanon_1bed14_DEFINED
struct _twcanon_1bed14 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_1bed14_DEFINED */

#ifndef TWCTAG__twcanon_1c64f0_DEFINED
#define TWCTAG__twcanon_1c64f0_DEFINED
union _twcanon_1c64f0 {  /* ../I2jGstLib/TwcTsEsSrc.h:42 */  /* size 16 */
    struct TwcTsEsSrcCbp_PadAdded PadAdded;  /* +None */
    struct TwcTsEsSrcCbp_PadRemoved PadRemoved;  /* +None */
};  /* ../I2jGstLib/TwcTsEsSrc.h:42 */
#endif /* TWCTAG__twcanon_1c64f0_DEFINED */

#ifndef TWCTAG__twcanon_1c742f_DEFINED
#define TWCTAG__twcanon_1c742f_DEFINED
struct _twcanon_1c742f {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */  /* size 80 */
    TwcPrcPlayer * player;  /* +0 */
    GstPad * prc_pad;  /* +4 */
    GstPad * is_pad;  /* +8 */
    GstElement * is;  /* +12 */
    gboolean is_vid;  /* +16 */
    gboolean stopping;  /* +20 */
    TwcPrcPlayer_State state;  /* +24 */
    gulong block_id;  /* +28 */
    gulong stamp_id;  /* +32 */
    long long int time_base;  /* +40 */
    long long int first_ts;  /* +48 */
    gint frames;  /* +56 */
    gint64 switch_ts;  /* +64 */
    gboolean stop_forced;  /* +72 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */
#endif /* TWCTAG__twcanon_1c742f_DEFINED */

#ifndef TWCTAG__twcanon_1c79c0_DEFINED
#define TWCTAG__twcanon_1c79c0_DEFINED
struct _twcanon_1c79c0 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcFilePlayerFlags flags;  /* +16 */
    unsigned int id;  /* +20 */
    char filePath[256];  /* +24 */
    TwcShmRpcFilePlayerFmt fmt;  /* +280 */
    TwcShmRpcFilePlayerEnc enc;  /* +284 */
    int bcstPgm;  /* +288 */
    unsigned int vitcStart;  /* +292 */
    unsigned int vitcEnd;  /* +296 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */
#endif /* TWCTAG__twcanon_1c79c0_DEFINED */

#ifndef TWCTAG__twcanon_1c7c52_DEFINED
#define TWCTAG__twcanon_1c7c52_DEFINED
struct _twcanon_1c7c52 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */  /* size 36 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcSwitchProgramRc rc;  /* +16 */
    TwcShmRpcSwitchProgramFlags flags;  /* +20 */
    unsigned int switchTime;  /* +24 */
    int nielId;  /* +28 */
    int bcstId;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */
#endif /* TWCTAG__twcanon_1c7c52_DEFINED */

#ifndef TWCTAG__twcanon_1c7cdf_DEFINED
#define TWCTAG__twcanon_1c7cdf_DEFINED
union _twcanon_1c7cdf {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +None */
    TwcShmRpcTimerRqInfo timer;  /* +None */
    TwcShmRpcTimerRqInfoExt timerExt;  /* +None */
    TwcShmRpcPlayFileRqInfo playFile;  /* +None */
    TwcShmRpcSwitchProgramRqInfo switchProgram;  /* +None */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */
#endif /* TWCTAG__twcanon_1c7cdf_DEFINED */

#ifndef TWCTAG__twcanon_1c7ef0_DEFINED
#define TWCTAG__twcanon_1c7ef0_DEFINED
struct _twcanon_1c7ef0 {  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */  /* size 112 */
    GstElement * pipeline;  /* +0 */
    TwcPrcPlPort * pl_ports;  /* +4 */
    TwcPrcSettings * settings;  /* +8 */
    GstClock * gstClock;  /* +12 */
    gint64 vizOffset;  /* +16 */
    GQueue * pend_queue;  /* +24 */
    GQueue * sched_queue;  /* +28 */
    gint sched_id;  /* +32 */
    HANDLE serviceThreadHandle;  /* +36 */
    DWORD serviceThreadID;  /* +40 */
    TwcPrcMgrState state;  /* +44 */
    TwcLocalMutex lock;  /* +48 */
    TwcPrcPlayer * cur_player;  /* +80 */
    TwcPrcPlayer * nxt_player;  /* +84 */
    int nxt_port;  /* +88 */
    int traceFlags;  /* +92 */
    int num_scheduled;  /* +96 */
    int num_played;  /* +100 */
    int num_dropped;  /* +104 */
};  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */
#endif /* TWCTAG__twcanon_1c7ef0_DEFINED */

#ifndef TWCTAG__twcanon_1c95dc_DEFINED
#define TWCTAG__twcanon_1c95dc_DEFINED
struct _twcanon_1c95dc {  /* ../I2jPipeline/I2jRpcSvr.h:14 */  /* size 188 */
    I2JPipeline * pipeline;  /* +0 */
    TwcShmPipeServer spServer;  /* +4 */
    volatile const char * serverState;  /* +112 */
    TwcLocalMutex lock;  /* +116 */
    TwcShmRqPool rqPool;  /* +148 */
    TwcShmRpcActiveRqMgr rqActv;  /* +160 */
    HANDLE timerThreadHandle;  /* +168 */
    DWORD timerThreadID;  /* +172 */
    volatile const char * timerState;  /* +176 */
    int numClients;  /* +180 */
    int numRequests;  /* +184 */
};  /* ../I2jPipeline/I2jRpcSvr.h:14 */
#endif /* TWCTAG__twcanon_1c95dc_DEFINED */

#ifndef TWCTAG__twcanon_1cb579_DEFINED
#define TWCTAG__twcanon_1cb579_DEFINED
struct _twcanon_1cb579 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_1cb579_DEFINED */

#ifndef TWCTAG__twcanon_1d422c_DEFINED
#define TWCTAG__twcanon_1d422c_DEFINED
struct _twcanon_1d422c {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */  /* size 80 */
    TwcPrcPlayer * player;  /* +0 */
    GstPad * prc_pad;  /* +4 */
    GstPad * is_pad;  /* +8 */
    GstElement * is;  /* +12 */
    gboolean is_vid;  /* +16 */
    gboolean stopping;  /* +20 */
    TwcPrcPlayer_State state;  /* +24 */
    gulong block_id;  /* +28 */
    gulong stamp_id;  /* +32 */
    long long int time_base;  /* +40 */
    long long int first_ts;  /* +48 */
    gint frames;  /* +56 */
    gint64 switch_ts;  /* +64 */
    gboolean stop_forced;  /* +72 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */
#endif /* TWCTAG__twcanon_1d422c_DEFINED */

#ifndef TWCTAG__twcanon_1d4660_DEFINED
#define TWCTAG__twcanon_1d4660_DEFINED
struct _twcanon_1d4660 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcFilePlayerFlags flags;  /* +16 */
    unsigned int id;  /* +20 */
    char filePath[256];  /* +24 */
    TwcShmRpcFilePlayerFmt fmt;  /* +280 */
    TwcShmRpcFilePlayerEnc enc;  /* +284 */
    int bcstPgm;  /* +288 */
    unsigned int vitcStart;  /* +292 */
    unsigned int vitcEnd;  /* +296 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */
#endif /* TWCTAG__twcanon_1d4660_DEFINED */

#ifndef TWCTAG__twcanon_1d48f2_DEFINED
#define TWCTAG__twcanon_1d48f2_DEFINED
struct _twcanon_1d48f2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */  /* size 36 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcSwitchProgramRc rc;  /* +16 */
    TwcShmRpcSwitchProgramFlags flags;  /* +20 */
    unsigned int switchTime;  /* +24 */
    int nielId;  /* +28 */
    int bcstId;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */
#endif /* TWCTAG__twcanon_1d48f2_DEFINED */

#ifndef TWCTAG__twcanon_1d497f_DEFINED
#define TWCTAG__twcanon_1d497f_DEFINED
union _twcanon_1d497f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +None */
    TwcShmRpcTimerRqInfo timer;  /* +None */
    TwcShmRpcTimerRqInfoExt timerExt;  /* +None */
    TwcShmRpcPlayFileRqInfo playFile;  /* +None */
    TwcShmRpcSwitchProgramRqInfo switchProgram;  /* +None */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */
#endif /* TWCTAG__twcanon_1d497f_DEFINED */

#ifndef TWCTAG__twcanon_1d4b90_DEFINED
#define TWCTAG__twcanon_1d4b90_DEFINED
struct _twcanon_1d4b90 {  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */  /* size 112 */
    GstElement * pipeline;  /* +0 */
    TwcPrcPlPort * pl_ports;  /* +4 */
    TwcPrcSettings * settings;  /* +8 */
    GstClock * gstClock;  /* +12 */
    gint64 vizOffset;  /* +16 */
    GQueue * pend_queue;  /* +24 */
    GQueue * sched_queue;  /* +28 */
    gint sched_id;  /* +32 */
    HANDLE serviceThreadHandle;  /* +36 */
    DWORD serviceThreadID;  /* +40 */
    TwcPrcMgrState state;  /* +44 */
    TwcLocalMutex lock;  /* +48 */
    TwcPrcPlayer * cur_player;  /* +80 */
    TwcPrcPlayer * nxt_player;  /* +84 */
    int nxt_port;  /* +88 */
    int traceFlags;  /* +92 */
    int num_scheduled;  /* +96 */
    int num_played;  /* +100 */
    int num_dropped;  /* +104 */
};  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */
#endif /* TWCTAG__twcanon_1d4b90_DEFINED */

#ifndef TWCTAG__twcanon_1d6277_DEFINED
#define TWCTAG__twcanon_1d6277_DEFINED
struct _twcanon_1d6277 {  /* ../I2jPipeline/I2jRpcSvr.h:14 */  /* size 188 */
    I2JPipeline * pipeline;  /* +0 */
    TwcShmPipeServer spServer;  /* +4 */
    volatile const char * serverState;  /* +112 */
    TwcLocalMutex lock;  /* +116 */
    TwcShmRqPool rqPool;  /* +148 */
    TwcShmRpcActiveRqMgr rqActv;  /* +160 */
    HANDLE timerThreadHandle;  /* +168 */
    DWORD timerThreadID;  /* +172 */
    volatile const char * timerState;  /* +176 */
    int numClients;  /* +180 */
    int numRequests;  /* +184 */
};  /* ../I2jPipeline/I2jRpcSvr.h:14 */
#endif /* TWCTAG__twcanon_1d6277_DEFINED */

#ifndef TWCTAG__twcanon_1d8214_DEFINED
#define TWCTAG__twcanon_1d8214_DEFINED
struct _twcanon_1d8214 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_1d8214_DEFINED */

#ifndef TWCTAG__twcanon_1df82c_DEFINED
#define TWCTAG__twcanon_1df82c_DEFINED
union _twcanon_1df82c {  /* ../I2jGstLib/TwcTsEsSrc.h:42 */  /* size 16 */
    struct TwcTsEsSrcCbp_PadAdded PadAdded;  /* +None */
    struct TwcTsEsSrcCbp_PadRemoved PadRemoved;  /* +None */
};  /* ../I2jGstLib/TwcTsEsSrc.h:42 */
#endif /* TWCTAG__twcanon_1df82c_DEFINED */

#ifndef TWCTAG__twcanon_1e070f_DEFINED
#define TWCTAG__twcanon_1e070f_DEFINED
struct _twcanon_1e070f {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */  /* size 80 */
    TwcPrcPlayer * player;  /* +0 */
    GstPad * prc_pad;  /* +4 */
    GstPad * is_pad;  /* +8 */
    GstElement * is;  /* +12 */
    gboolean is_vid;  /* +16 */
    gboolean stopping;  /* +20 */
    TwcPrcPlayer_State state;  /* +24 */
    gulong block_id;  /* +28 */
    gulong stamp_id;  /* +32 */
    long long int time_base;  /* +40 */
    long long int first_ts;  /* +48 */
    gint frames;  /* +56 */
    gint64 switch_ts;  /* +64 */
    gboolean stop_forced;  /* +72 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */
#endif /* TWCTAG__twcanon_1e070f_DEFINED */

#ifndef TWCTAG__twcanon_1e0b43_DEFINED
#define TWCTAG__twcanon_1e0b43_DEFINED
struct _twcanon_1e0b43 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcFilePlayerFlags flags;  /* +16 */
    unsigned int id;  /* +20 */
    char filePath[256];  /* +24 */
    TwcShmRpcFilePlayerFmt fmt;  /* +280 */
    TwcShmRpcFilePlayerEnc enc;  /* +284 */
    int bcstPgm;  /* +288 */
    unsigned int vitcStart;  /* +292 */
    unsigned int vitcEnd;  /* +296 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */
#endif /* TWCTAG__twcanon_1e0b43_DEFINED */

#ifndef TWCTAG__twcanon_1e0dd5_DEFINED
#define TWCTAG__twcanon_1e0dd5_DEFINED
struct _twcanon_1e0dd5 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */  /* size 36 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcSwitchProgramRc rc;  /* +16 */
    TwcShmRpcSwitchProgramFlags flags;  /* +20 */
    unsigned int switchTime;  /* +24 */
    int nielId;  /* +28 */
    int bcstId;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */
#endif /* TWCTAG__twcanon_1e0dd5_DEFINED */

#ifndef TWCTAG__twcanon_1e0e62_DEFINED
#define TWCTAG__twcanon_1e0e62_DEFINED
union _twcanon_1e0e62 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +None */
    TwcShmRpcTimerRqInfo timer;  /* +None */
    TwcShmRpcTimerRqInfoExt timerExt;  /* +None */
    TwcShmRpcPlayFileRqInfo playFile;  /* +None */
    TwcShmRpcSwitchProgramRqInfo switchProgram;  /* +None */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */
#endif /* TWCTAG__twcanon_1e0e62_DEFINED */

#ifndef TWCTAG__twcanon_1e1073_DEFINED
#define TWCTAG__twcanon_1e1073_DEFINED
struct _twcanon_1e1073 {  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */  /* size 112 */
    GstElement * pipeline;  /* +0 */
    TwcPrcPlPort * pl_ports;  /* +4 */
    TwcPrcSettings * settings;  /* +8 */
    GstClock * gstClock;  /* +12 */
    gint64 vizOffset;  /* +16 */
    GQueue * pend_queue;  /* +24 */
    GQueue * sched_queue;  /* +28 */
    gint sched_id;  /* +32 */
    HANDLE serviceThreadHandle;  /* +36 */
    DWORD serviceThreadID;  /* +40 */
    TwcPrcMgrState state;  /* +44 */
    TwcLocalMutex lock;  /* +48 */
    TwcPrcPlayer * cur_player;  /* +80 */
    TwcPrcPlayer * nxt_player;  /* +84 */
    int nxt_port;  /* +88 */
    int traceFlags;  /* +92 */
    int num_scheduled;  /* +96 */
    int num_played;  /* +100 */
    int num_dropped;  /* +104 */
};  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */
#endif /* TWCTAG__twcanon_1e1073_DEFINED */

#ifndef TWCTAG__twcanon_1e275f_DEFINED
#define TWCTAG__twcanon_1e275f_DEFINED
struct _twcanon_1e275f {  /* ../I2jPipeline/I2jRpcSvr.h:14 */  /* size 188 */
    I2JPipeline * pipeline;  /* +0 */
    TwcShmPipeServer spServer;  /* +4 */
    volatile const char * serverState;  /* +112 */
    TwcLocalMutex lock;  /* +116 */
    TwcShmRqPool rqPool;  /* +148 */
    TwcShmRpcActiveRqMgr rqActv;  /* +160 */
    HANDLE timerThreadHandle;  /* +168 */
    DWORD timerThreadID;  /* +172 */
    volatile const char * timerState;  /* +176 */
    int numClients;  /* +180 */
    int numRequests;  /* +184 */
};  /* ../I2jPipeline/I2jRpcSvr.h:14 */
#endif /* TWCTAG__twcanon_1e275f_DEFINED */

#ifndef TWCTAG__twcanon_1e4a16_DEFINED
#define TWCTAG__twcanon_1e4a16_DEFINED
struct _twcanon_1e4a16 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_1e4a16_DEFINED */

#ifndef TWCTAG__twcanon_1ecf78_DEFINED
#define TWCTAG__twcanon_1ecf78_DEFINED
union _twcanon_1ecf78 {  /* ../I2jGstLib/TwcTsEsSrc.h:42 */  /* size 16 */
    struct TwcTsEsSrcCbp_PadAdded PadAdded;  /* +None */
    struct TwcTsEsSrcCbp_PadRemoved PadRemoved;  /* +None */
};  /* ../I2jGstLib/TwcTsEsSrc.h:42 */
#endif /* TWCTAG__twcanon_1ecf78_DEFINED */

#ifndef TWCTAG__twcanon_1ede5b_DEFINED
#define TWCTAG__twcanon_1ede5b_DEFINED
struct _twcanon_1ede5b {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */  /* size 80 */
    TwcPrcPlayer * player;  /* +0 */
    GstPad * prc_pad;  /* +4 */
    GstPad * is_pad;  /* +8 */
    GstElement * is;  /* +12 */
    gboolean is_vid;  /* +16 */
    gboolean stopping;  /* +20 */
    TwcPrcPlayer_State state;  /* +24 */
    gulong block_id;  /* +28 */
    gulong stamp_id;  /* +32 */
    long long int time_base;  /* +40 */
    long long int first_ts;  /* +48 */
    gint frames;  /* +56 */
    gint64 switch_ts;  /* +64 */
    gboolean stop_forced;  /* +72 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */
#endif /* TWCTAG__twcanon_1ede5b_DEFINED */

#ifndef TWCTAG__twcanon_1ee28f_DEFINED
#define TWCTAG__twcanon_1ee28f_DEFINED
struct _twcanon_1ee28f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcFilePlayerFlags flags;  /* +16 */
    unsigned int id;  /* +20 */
    char filePath[256];  /* +24 */
    TwcShmRpcFilePlayerFmt fmt;  /* +280 */
    TwcShmRpcFilePlayerEnc enc;  /* +284 */
    int bcstPgm;  /* +288 */
    unsigned int vitcStart;  /* +292 */
    unsigned int vitcEnd;  /* +296 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */
#endif /* TWCTAG__twcanon_1ee28f_DEFINED */

#ifndef TWCTAG__twcanon_1ee521_DEFINED
#define TWCTAG__twcanon_1ee521_DEFINED
struct _twcanon_1ee521 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */  /* size 36 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcSwitchProgramRc rc;  /* +16 */
    TwcShmRpcSwitchProgramFlags flags;  /* +20 */
    unsigned int switchTime;  /* +24 */
    int nielId;  /* +28 */
    int bcstId;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */
#endif /* TWCTAG__twcanon_1ee521_DEFINED */

#ifndef TWCTAG__twcanon_1ee5ae_DEFINED
#define TWCTAG__twcanon_1ee5ae_DEFINED
union _twcanon_1ee5ae {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +None */
    TwcShmRpcTimerRqInfo timer;  /* +None */
    TwcShmRpcTimerRqInfoExt timerExt;  /* +None */
    TwcShmRpcPlayFileRqInfo playFile;  /* +None */
    TwcShmRpcSwitchProgramRqInfo switchProgram;  /* +None */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */
#endif /* TWCTAG__twcanon_1ee5ae_DEFINED */

#ifndef TWCTAG__twcanon_1ee7bf_DEFINED
#define TWCTAG__twcanon_1ee7bf_DEFINED
struct _twcanon_1ee7bf {  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */  /* size 112 */
    GstElement * pipeline;  /* +0 */
    TwcPrcPlPort * pl_ports;  /* +4 */
    TwcPrcSettings * settings;  /* +8 */
    GstClock * gstClock;  /* +12 */
    gint64 vizOffset;  /* +16 */
    GQueue * pend_queue;  /* +24 */
    GQueue * sched_queue;  /* +28 */
    gint sched_id;  /* +32 */
    HANDLE serviceThreadHandle;  /* +36 */
    DWORD serviceThreadID;  /* +40 */
    TwcPrcMgrState state;  /* +44 */
    TwcLocalMutex lock;  /* +48 */
    TwcPrcPlayer * cur_player;  /* +80 */
    TwcPrcPlayer * nxt_player;  /* +84 */
    int nxt_port;  /* +88 */
    int traceFlags;  /* +92 */
    int num_scheduled;  /* +96 */
    int num_played;  /* +100 */
    int num_dropped;  /* +104 */
};  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */
#endif /* TWCTAG__twcanon_1ee7bf_DEFINED */

#ifndef TWCTAG__twcanon_1efeab_DEFINED
#define TWCTAG__twcanon_1efeab_DEFINED
struct _twcanon_1efeab {  /* ../I2jPipeline/PerfCounters/../I2jRpcSvr.h:14 */  /* size 188 */
    I2JPipeline * pipeline;  /* +0 */
    TwcShmPipeServer spServer;  /* +4 */
    volatile const char * serverState;  /* +112 */
    TwcLocalMutex lock;  /* +116 */
    TwcShmRqPool rqPool;  /* +148 */
    TwcShmRpcActiveRqMgr rqActv;  /* +160 */
    HANDLE timerThreadHandle;  /* +168 */
    DWORD timerThreadID;  /* +172 */
    volatile const char * timerState;  /* +176 */
    int numClients;  /* +180 */
    int numRequests;  /* +184 */
};  /* ../I2jPipeline/PerfCounters/../I2jRpcSvr.h:14 */
#endif /* TWCTAG__twcanon_1efeab_DEFINED */

#ifndef TWCTAG__twcanon_1f2096_DEFINED
#define TWCTAG__twcanon_1f2096_DEFINED
struct _twcanon_1f2096 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_1f2096_DEFINED */

#ifndef TWCTAG__twcanon_1fdbe1_DEFINED
#define TWCTAG__twcanon_1fdbe1_DEFINED
union _twcanon_1fdbe1 {  /* ../I2jGstLib/TwcTsEsSrc.h:42 */  /* size 16 */
    struct TwcTsEsSrcCbp_PadAdded PadAdded;  /* +None */
    struct TwcTsEsSrcCbp_PadRemoved PadRemoved;  /* +None */
};  /* ../I2jGstLib/TwcTsEsSrc.h:42 */
#endif /* TWCTAG__twcanon_1fdbe1_DEFINED */

#ifndef TWCTAG__twcanon_1feb1a_DEFINED
#define TWCTAG__twcanon_1feb1a_DEFINED
struct _twcanon_1feb1a {  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */  /* size 80 */
    TwcPrcPlayer * player;  /* +0 */
    GstPad * prc_pad;  /* +4 */
    GstPad * is_pad;  /* +8 */
    GstElement * is;  /* +12 */
    gboolean is_vid;  /* +16 */
    gboolean stopping;  /* +20 */
    TwcPrcPlayer_State state;  /* +24 */
    gulong block_id;  /* +28 */
    gulong stamp_id;  /* +32 */
    long long int time_base;  /* +40 */
    long long int first_ts;  /* +48 */
    gint frames;  /* +56 */
    gint64 switch_ts;  /* +64 */
    gboolean stop_forced;  /* +72 */
};  /* ../I2jGstLib/Prc/TwcPrcPlayer.h:73 */
#endif /* TWCTAG__twcanon_1feb1a_DEFINED */

#ifndef TWCTAG__twcanon_1fef4e_DEFINED
#define TWCTAG__twcanon_1fef4e_DEFINED
struct _twcanon_1fef4e {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcFilePlayerFlags flags;  /* +16 */
    unsigned int id;  /* +20 */
    char filePath[256];  /* +24 */
    TwcShmRpcFilePlayerFmt fmt;  /* +280 */
    TwcShmRpcFilePlayerEnc enc;  /* +284 */
    int bcstPgm;  /* +288 */
    unsigned int vitcStart;  /* +292 */
    unsigned int vitcEnd;  /* +296 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */
#endif /* TWCTAG__twcanon_1fef4e_DEFINED */

#ifndef TWCTAG__twcanon_1ff1e0_DEFINED
#define TWCTAG__twcanon_1ff1e0_DEFINED
struct _twcanon_1ff1e0 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */  /* size 36 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcSwitchProgramRc rc;  /* +16 */
    TwcShmRpcSwitchProgramFlags flags;  /* +20 */
    unsigned int switchTime;  /* +24 */
    int nielId;  /* +28 */
    int bcstId;  /* +32 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */
#endif /* TWCTAG__twcanon_1ff1e0_DEFINED */

#ifndef TWCTAG__twcanon_1ff26d_DEFINED
#define TWCTAG__twcanon_1ff26d_DEFINED
union _twcanon_1ff26d {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */  /* size 300 */
    TwcShmRpcRqBase base;  /* +None */
    TwcShmRpcTimerRqInfo timer;  /* +None */
    TwcShmRpcTimerRqInfoExt timerExt;  /* +None */
    TwcShmRpcPlayFileRqInfo playFile;  /* +None */
    TwcShmRpcSwitchProgramRqInfo switchProgram;  /* +None */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */
#endif /* TWCTAG__twcanon_1ff26d_DEFINED */

#ifndef TWCTAG__twcanon_1ff47e_DEFINED
#define TWCTAG__twcanon_1ff47e_DEFINED
struct _twcanon_1ff47e {  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */  /* size 112 */
    GstElement * pipeline;  /* +0 */
    TwcPrcPlPort * pl_ports;  /* +4 */
    TwcPrcSettings * settings;  /* +8 */
    GstClock * gstClock;  /* +12 */
    gint64 vizOffset;  /* +16 */
    GQueue * pend_queue;  /* +24 */
    GQueue * sched_queue;  /* +28 */
    gint sched_id;  /* +32 */
    HANDLE serviceThreadHandle;  /* +36 */
    DWORD serviceThreadID;  /* +40 */
    TwcPrcMgrState state;  /* +44 */
    TwcLocalMutex lock;  /* +48 */
    TwcPrcPlayer * cur_player;  /* +80 */
    TwcPrcPlayer * nxt_player;  /* +84 */
    int nxt_port;  /* +88 */
    int traceFlags;  /* +92 */
    int num_scheduled;  /* +96 */
    int num_played;  /* +100 */
    int num_dropped;  /* +104 */
};  /* ../I2jGstLib/Prc/TwcPrcMgr.h:76 */
#endif /* TWCTAG__twcanon_1ff47e_DEFINED */

#ifndef TWCTAG__twcanon_200b39_DEFINED
#define TWCTAG__twcanon_200b39_DEFINED
struct _twcanon_200b39 {  /* ../I2jPipeline/I2jRpcSvr.h:14 */  /* size 188 */
    I2JPipeline * pipeline;  /* +0 */
    TwcShmPipeServer spServer;  /* +4 */
    volatile const char * serverState;  /* +112 */
    TwcLocalMutex lock;  /* +116 */
    TwcShmRqPool rqPool;  /* +148 */
    TwcShmRpcActiveRqMgr rqActv;  /* +160 */
    HANDLE timerThreadHandle;  /* +168 */
    DWORD timerThreadID;  /* +172 */
    volatile const char * timerState;  /* +176 */
    int numClients;  /* +180 */
    int numRequests;  /* +184 */
};  /* ../I2jPipeline/I2jRpcSvr.h:14 */
#endif /* TWCTAG__twcanon_200b39_DEFINED */

#ifndef TWCTAG__twcanon_202dd7_DEFINED
#define TWCTAG__twcanon_202dd7_DEFINED
struct _twcanon_202dd7 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */  /* size 16 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};  /* ../I2jGstLib/TwcFrameTestData.h:32 */
#endif /* TWCTAG__twcanon_202dd7_DEFINED */

#ifndef TWCTAG_ddpi_enc_process_op_s_DEFINED
#define TWCTAG_ddpi_enc_process_op_s_DEFINED
struct ddpi_enc_process_op_s {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:327 */
    dlb_buffer bitstream;  /* +0 */
    int noctets;  /* +16 */
    ddpi_enc_pgm_status * p_status;  /* +20 */
};  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h:332 */
#endif /* TWCTAG_ddpi_enc_process_op_s_DEFINED */

#ifndef TWCTAG_I2JPipeline_s_DEFINED
#define TWCTAG_I2JPipeline_s_DEFINED
struct I2JPipeline_s {  /* ../I2jPipeline/I2JPipeline.h:163 */  /* size 8176 */
    int argc;  /* +0 */
    char * * argv;  /* +4 */
    char * videoFmt;  /* +8 */
    int hdsdOpts;  /* +12 */
    int hdsdSafeLeft;  /* +16 */
    int hdsdSafeRight;  /* +20 */
    int simViz;  /* +24 */
    I2jUseGfxOpt useGfx;  /* +28 */
    char * bcstInPath;  /* +32 */
    char * bcstInIf;  /* +36 */
    char * bcstInSrc;  /* +40 */
    int bcstInVidPid;  /* +44 */
    int bcstInAudPid;  /* +48 */
    int bcstVidScale;  /* +52 */
    int bcstDecOpts;  /* +56 */
    int doAudio;  /* +60 */
    int emAudio;  /* +64 */
    double emAudGain;  /* +72 */
    double emAudGainHd;  /* +80 */
    int emAudSilence;  /* +88 */
    gchar * emAudLang;  /* +92 */
    int emAudBsmod;  /* +96 */
    int dolbyCert;  /* +100 */
    int bcstAudio;  /* +104 */
    int bcstAudMixDn;  /* +108 */
    int gfxAudio;  /* +112 */
    int gfxAudMixDn;  /* +116 */
    int localAudio;  /* +120 */
    int encAudio;  /* +124 */
    int cirAudio;  /* +128 */
    int bcstPgm;  /* +132 */
    int useVideoBox;  /* +136 */
    int videoOutOpt;  /* +140 */
    int useFilmMode;  /* +144 */
    int traceFlags;  /* +148 */
    int fakeMixer;  /* +152 */
    int doEncode;  /* +156 */
    int encOutOpt;  /* +160 */
    int encOutDmdDelay;  /* +164 */
    char * encOutPath;  /* +168 */
    char * encOutIf;  /* +172 */
    int encOutTtl;  /* +176 */
    int encOutJoin;  /* +180 */
    int localMon;  /* +184 */
    int cirrusOpt;  /* +188 */
    double cirrusAudGain;  /* +192 */
    int h264;  /* +200 */
    int nielsenOpt;  /* +204 */
    int nielsenMode;  /* +208 */
    char * nielsenSid;  /* +212 */
    char * nielsenSidHd;  /* +216 */
    char * nielsenSidAnf;  /* +220 */
    int latencyMs;  /* +224 */
    int memLogSecs;  /* +228 */
    int queueLogSecs;  /* +232 */
    int healthLogSecs;  /* +236 */
    int threadLogSecs;  /* +240 */
    int telnetPort;  /* +244 */
    int gdb;  /* +248 */
    int exceptOpt;  /* +252 */
    int processPriority;  /* +256 */
    int osTick;  /* +260 */
    int vizOffsetMs;  /* +264 */
    char * logFilePrefix;  /* +268 */
    int logOpts;  /* +272 */
    int logRpd;  /* +276 */
    int videoTestPattern;  /* +280 */
    char * dpiInPids;  /* +284 */
    int dpiGpi;  /* +288 */
    int dpiOpts;  /* +292 */
    int dpiDur;  /* +296 */
    char * propsFile;  /* +300 */
    int usePerfCntrs;  /* +304 */
    int encOutTotBps;  /* +308 */
    int encOutVidBps;  /* +312 */
    int encOutVidBpsHd;  /* +316 */
    int encOutVidHdPct;  /* +320 */
    int encOutPmtPid;  /* +324 */
    int encOutVidPid;  /* +328 */
    int encOutVidPidHd;  /* +332 */
    int encOutAudPid;  /* +336 */
    int encOutAudPidHd;  /* +340 */
    int encOutEmAudPid;  /* +344 */
    int encOutEmAudPidHd;  /* +348 */
    int encOutPgm;  /* +352 */
    int encOutPgmHd;  /* +356 */
    double encOutAudGain;  /* +360 */
    double encOutAudGainDnMix;  /* +368 */
    double encOutAudGainHd;  /* +376 */
    char * gveditPath;  /* +384 */
    int gveditOpt;  /* +388 */
    unsigned int healthMask;  /* +392 */
    int simVitc;  /* +396 */
    char * ts1InDataPids;  /* +400 */
    char * ts1InDataPidsXtra;  /* +404 */
    char * ts1InDataFilters[8];  /* +408 */
    int sumMins;  /* +440 */
    unsigned int sumMask;  /* +444 */
    int bcstOverlay;  /* +448 */
    char * helperProc1;  /* +452 */
    char * helperProc2;  /* +456 */
    int tsmAudBurst;  /* +460 */
    int tsmVidBurst;  /* +464 */
    int tsmFixedOh;  /* +468 */
    int tsmVarOh;  /* +472 */
    char * ts2InPath;  /* +476 */
    char * ts2InIf;  /* +480 */
    char * ts2InSrc;  /* +484 */
    char * ts2InDataPids;  /* +488 */
    char * ts2InDataPidsXtra;  /* +492 */
    char * ts2InDataFilters[8];  /* +496 */
    char * bcstPgms[4];  /* +528 */
    int vidFmt;  /* +544 */
    TwcDecodeBinIn bcstInput;  /* +548 */
    char * filePath;  /* +552 */
    int fileEosSecs;  /* +556 */
    char * udpPath;  /* +560 */
    char * ts2UdpPath;  /* +564 */
    char * udpOutIp;  /* +568 */
    int udpOutPort;  /* +572 */
    int aspectNum;  /* +576 */
    int aspectDen;  /* +580 */
    int numAudChans;  /* +584 */
    TwcEncoderOutMgrDest encOutDest;  /* +588 */
    char * encOutFilePath;  /* +592 */
    I2JPipelineDataPid * ts1data_pids;  /* +596 */
    I2JPipelineDataPid * ts2data_pids;  /* +600 */
    gboolean useTs2;  /* +604 */
    gboolean ts2DataOnly;  /* +608 */
    int vidWidth;  /* +612 */
    int vidHeight;  /* +616 */
    int vidBytes;  /* +620 */
    int vizFrameBytes;  /* +624 */
    int vizVidOffset;  /* +628 */
    int vizAudOffset;  /* +632 */
    gchar * bcstInIfIx;  /* +636 */
    gchar * ts2InIfIx;  /* +640 */
    gchar * encOutIfIx;  /* +644 */
    GstElement * pipeline;  /* +648 */
    GstCaps * aud_caps;  /* +652 */
    TwcStarDataBin * star_data_bin;  /* +656 */
    TwcBarAvBin * bcst_bar_bin;  /* +660 */
    TwcFileDecodeBin * bcst_file_bin;  /* +664 */
    int num_tses;  /* +668 */
    int num_pgms;  /* +672 */
    TwcTsPgmMgr * pgm_mgr;  /* +676 */
    TwcTsPgmMgrTsPrms pgm_mgr_ts_prms[2];  /* +680 */
    TwcTsPgmMgrPgmPrms pgm_mgr_pgm_prms[4];  /* +688 */
    TwcEsDecodeBin * bcst_es_dec;  /* +768 */
    GstElement * ts_udp_src[8];  /* +772 */
    GstElement * bcst_ts_demux;  /* +804 */
    TwcMpegUserData * mpegUserData;  /* +808 */
    TwcH264Sei * seiMgr;  /* +812 */
    GstElement * bcst_vid_dec;  /* +816 */
    GstElement * bcst_aud_dec;  /* +820 */
    GstElement * bcst_txt_overlay;  /* +824 */
    GstPad * bcst_vid_out_pad;  /* +828 */
    GstPad * bcst_aud_out_pad;  /* +832 */
    GstPad * bcst_dpi_out_pad;  /* +836 */
    TwcPrcMgr prc_mgr;  /* +840 */
    TwcPrcPlPort prc_pl_ports[2];  /* +952 */
    TwcPrcSettings prc_settings;  /* +984 */
    gboolean prc_mgr_inited;  /* +1040 */
    GstElement * gfx_src;  /* +1044 */
    GstElement * gfx_demux;  /* +1048 */
    GstElement * gfx_vid_queue;  /* +1052 */
    GstElement * gfx_vid_frame_convert;  /* +1056 */
    GstElement * gfx_vid_queue_fc;  /* +1060 */
    GstElement * gfx_aud_queue;  /* +1064 */
    GstPad * bcst_vid_sel_pad;  /* +1068 */
    GstElement * vid_out_selector;  /* +1072 */
    GstElement * vid_out_mixer;  /* +1076 */
    GstElement * vid_out_frame_convert;  /* +1080 */
    GstPad * bcst_aud_sel_pad;  /* +1084 */
    GstElement * aud_out_selector;  /* +1088 */
    GstElement * aud_out_mixer;  /* +1092 */
    TwcEmAudioMgr em_audio_mgr;  /* +1096 */
    gboolean em_audio_mgr_inited;  /* +1208 */
    GstElement * aud_out_tee;  /* +1212 */
    TwcOutMgr * out_mgr;  /* +1216 */
    TwcHdSdOutMgr * hdsd_out_mgr;  /* +1220 */
    TwcEncoderOutMgr * encoder_out_mgrs[3];  /* +1224 */
    TwcCirrusOutMgr * cirrus_out_mgr;  /* +1236 */
    TwcTsMuxEss * tsMuxEss;  /* +1240 */
    TwcMpegTsMux * enc_out_ts_mux;  /* +1244 */
    GstElement * enc_out_udp_sink;  /* +1248 */
    GstCaps * mixer_in_caps_filter;  /* +1252 */
    GstCaps * mixer_out_caps_filter;  /* +1256 */
    gchar * lastQosMsg;  /* +1260 */
    int num_qos_events;  /* +1264 */
    TwcCcQueue ccQueue;  /* +1272 */
    TwcA52MetaQueue a52MdQueue;  /* +1312 */
    TwcStreamClock * twcStreamClock;  /* +1384 */
    TwcPcr twcPcr;  /* +1392 */
    I2jTimeKeeper time_keeper;  /* +1456 */
    TwcGstUtilPropFileReader propFileReader;  /* +1512 */
    TwcVizGstClient vizGstClient;  /* +1520 */
    gboolean vizGstClientInited;  /* +1600 */
    I2jRpcSvr rpc_svr;  /* +1604 */
    gboolean rpc_svr_inited;  /* +1792 */
    TwcTelnet telnet;  /* +1796 */
    gboolean telnet_active;  /* +1840 */
    TwcLog twcLog;  /* +1848 */
    I2jStats stats;  /* +2024 */
    I2jHealthMon healthMon;  /* +2072 */
    I2jHealthMonSampler healthMonSampler;  /* +2832 */
    I2jHealthMonSampler healthMonSampler1Hz;  /* +3096 */
    int outDiscardBadSecs;  /* +3360 */
    gboolean outDiscard;  /* +3364 */
    TwcPadMonitorMgr padMonitorMgr;  /* +3368 */
    TwcPadMonitor * * padMonitors;  /* +3384 */
    TwcCirrusMon cirrusMon;  /* +3388 */
    GstClock * curClock;  /* +8084 */
    GMutex * lock;  /* +8088 */
    TwcGstThreadMgr threadMgr;  /* +8092 */
    gint oneHzTicks;  /* +8104 */
    gint memLogCounter;  /* +8108 */
    gint healthLogCounter;  /* +8112 */
    gint queueLogCounter;  /* +8116 */
    gint threadLogCounter;  /* +8120 */
    GstElement * tsErrGenElement;  /* +8124 */
    gint tsErrGenMsMin;  /* +8128 */
    gint tsErrGenMsMax;  /* +8132 */
    gint tsErrGenNumPktsMin;  /* +8136 */
    gint tsErrGenNumPktsMax;  /* +8140 */
    GMainLoop * main_loop;  /* +8144 */
    gboolean quietExit;  /* +8148 */
    HANDLE helperProc1Handle;  /* +8152 */
    HANDLE helperProc2Handle;  /* +8156 */
    TwcPadMonitor * ddpm_in;  /* +8160 */
    TwcPadMonitor * ddpm_out;  /* +8164 */
    gboolean mpts;  /* +8168 */
    gint uniquePids;  /* +8172 */
};  /* ../I2jPipeline/I2JPipeline.h:163 */
#endif /* TWCTAG_I2JPipeline_s_DEFINED */

#ifndef TWCTAG_TwcMpegTsMux_DEFINED
#define TWCTAG_TwcMpegTsMux_DEFINED
struct TwcMpegTsMux {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:137 */  /* size 728 */
    GstElement parent;  /* +0 */
    GstPad * srcpad;  /* +184 */
    GstCollectPads * collect;  /* +188 */
    GSList * cp_sorted;  /* +192 */
    gint cp_needed;  /* +196 */
    gint cp_ready;  /* +200 */
    MpegTsPadData * aud_last;  /* +204 */
    MpegTsPadData * vid_first;  /* +208 */
    MpegTsPadData * vid_last;  /* +212 */
    int aud_n;  /* +216 */
    int vid_n;  /* +220 */
    TsMux * tsmux;  /* +224 */
    TsMuxProgram * programs[32];  /* +228 */
    GstStructure * prog_map;  /* +356 */
    guint pat_interval;  /* +360 */
    guint pmt_interval;  /* +364 */
    gint alignment;  /* +368 */
    guint out_bitrate;  /* +372 */
    guint64 my_latency;  /* +376 */
    guint64 launch_delay;  /* +384 */
    gboolean flush_behind;  /* +392 */
    gboolean dpi_immediate;  /* +396 */
    gint dpi_duration;  /* +400 */
    TwcCcQueue * masterCcq;  /* +404 */
    TwcCcDebug ccDebug;  /* +408 */
    TwcFrameTestData ccTestGen;  /* +416 */
    gboolean first;  /* +432 */
    GstFlowReturn last_flow_ret;  /* +436 */
    GList * streamheader;  /* +440 */
    gboolean streamheader_sent;  /* +444 */
    gboolean is_delta;  /* +448 */
    GstClockTime last_ts;  /* +456 */
    TsMuxDpiPids dpi_pids;  /* +464 */
    MpegTsPadData * dpi_ready_pad[2];  /* +504 */
    gint64 dpi_pts[2];  /* +512 */
    guint64 dpi_last_rx_pts[2];  /* +528 */
    gboolean do_dual_dpi;  /* +544 */
    GstBuffer * out_buf;  /* +548 */
    GstMapInfo out_buf_map;  /* +552 */
    TsMuxOutBuf out_buf_desc;  /* +608 */
    gint out_buf_pkts;  /* +624 */
    gint64 out_ts;  /* +632 */
    int ns_per_ts;  /* +640 */
    long long int last_collect_ticks;  /* +648 */
    GstClockTime latency;  /* +656 */
    gboolean perf_ready;  /* +664 */
    guint trace_flags;  /* +668 */
    GstClockTime lmLastLog;  /* +672 */
    int lmMinMargin;  /* +680 */
    int lmMinMarginLast[2];  /* +684 */
    int lmMinMarginLastIx;  /* +692 */
    int lmMinMarginRecent;  /* +696 */
    int null_pkts;  /* +700 */
    int tot_pkts;  /* +704 */
    int dpi_in;  /* +708 */
    int dpi_out;  /* +712 */
    int in_waits;  /* +716 */
    int out_lates;  /* +720 */
    int vbv_lates;  /* +724 */
};  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:137 */
#endif /* TWCTAG_TwcMpegTsMux_DEFINED */

#ifndef TWCTAG_TwcPrcPlayer_s_DEFINED
#define TWCTAG_TwcPrcPlayer_s_DEFINED
struct TwcPrcPlayer_s {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:106 */  /* size 224 */
    GstElement * pipeline;  /* +0 */
    TwcPrcPlPort * pl_port;  /* +4 */
    GstClock * gstClock;  /* +8 */
    TwcPrcSettings * settings;  /* +12 */
    gint64 start_ts;  /* +16 */
    gint64 stop_ts;  /* +24 */
    int traceFlags;  /* +32 */
    TwcFileDecodeBin * decode_bin;  /* +36 */
    gchar * bin_name;  /* +40 */
    gchar * sfx_name;  /* +44 */
    TwcPrcPlayerStream vid_stream;  /* +48 */
    TwcPrcPlayerStream aud_stream;  /* +128 */
    gboolean use_audio;  /* +208 */
    TwcPrcPlayer_State state;  /* +212 */
    TwcPrcSchedItem * sched_item;  /* +216 */
};  /* ../I2jGstLib/prc/TwcPrcPlayer.h:106 */
#endif /* TWCTAG_TwcPrcPlayer_s_DEFINED */

#ifndef TWCTAG_TwcShmRpcRqLe_s_DEFINED
#define TWCTAG_TwcShmRpcRqLe_s_DEFINED
struct TwcShmRpcRqLe_s {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:190 */  /* size 308 */
    TwcShmRpcLe links;  /* +0 */
    TwcShmRpcRq rq;  /* +8 */
};  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:190 */
#endif /* TWCTAG_TwcShmRpcRqLe_s_DEFINED */

#ifndef TWCTAG__GstTSDemux_DEFINED
#define TWCTAG__GstTSDemux_DEFINED
struct _GstTSDemux {  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:58 */  /* size 33384 */
    TwcMpegTSDemuxBase parent;  /* +0 */
    gboolean emit_statistics;  /* +392 */
    gchar * program_numbers_string;  /* +396 */
    gint num_programs;  /* +400 */
    gint program_numbers[8];  /* +404 */
    TwcMpegTSDemuxBaseProgram * programs[8];  /* +436 */
    TSDemuxStream * streams[8192];  /* +468 */
    GstSegment segment;  /* +33240 */
    GstEvent * segment_event;  /* +33344 */
    gboolean calculate_update_segment;  /* +33348 */
    GstEvent * update_segment;  /* +33352 */
    GstClockTime duration;  /* +33360 */
    guint discont_wait;  /* +33368 */
    gboolean discont_done;  /* +33372 */
    GstPad * dpi_pad;  /* +33376 */
    gint dpi_pads_activated;  /* +33380 */
};  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:58 */
#endif /* TWCTAG__GstTSDemux_DEFINED */

#ifndef TWCTAG__TwcFrameMux_DEFINED
#define TWCTAG__TwcFrameMux_DEFINED
struct _TwcFrameMux {  /* ../I2jGstLib/TwcFrameMux.h:83 */  /* size 1160 */
    GstElement element;  /* +0 */
    GstPad * srcpad;  /* +184 */
    GstCollectPads * collect;  /* +188 */
    GstBufferPool * bufferPool;  /* +192 */
    GstBuffer * out_buf;  /* +196 */
    GstMapInfo out_map;  /* +200 */
    TsiiUserFrame * twc_frame;  /* +252 */
    GstClockTime out_pts;  /* +256 */
    TwcFrameMuxAudioSection audio_section[2];  /* +264 */
    gint audio_size_ix;  /* +912 */
    gboolean pads_setup;  /* +916 */
    gboolean seg_sent;  /* +920 */
    GstVideoInfo vinfo;  /* +924 */
    TwcFrameMuxPadData * dpi_pad;  /* +1036 */
    gint gpi_pid;  /* +1040 */
    GstClockTime gpi_pts;  /* +1048 */
    gint gpi_timer;  /* +1056 */
    TwcFrameMuxSt state;  /* +1060 */
    gint log_count;  /* +1064 */
    gint frames_aud;  /* +1068 */
    gint frames_vid;  /* +1072 */
    gint frames_out;  /* +1076 */
    gint64 av_drift;  /* +1080 */
    TwcCcQueueConsumer * ccq;  /* +1088 */
    unsigned char cc_char_q[32];  /* +1092 */
    int cc_char_q_add;  /* +1124 */
    int cc_char_q_rmv;  /* +1128 */
    TwcFrameTestData testGen;  /* +1132 */
    gint debugFlags;  /* +1148 */
    TwcCcDebug ccDebug;  /* +1152 */
};  /* ../I2jGstLib/TwcFrameMux.h:83 */
#endif /* TWCTAG__TwcFrameMux_DEFINED */

#ifndef TWCTAG__twcanon_be945_DEFINED
#define TWCTAG__twcanon_be945_DEFINED
struct _twcanon_be945 {  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.h:13 */  /* size 588 */
    TwcAc3EncConfig cfg;  /* +0 */
    int encmode;  /* +212 */
    ddpi_enc_query_op query_op;  /* +216 */
    ddpi_enc_pgm_cfg staticpgmcfg;  /* +328 */
    ddpi_enc_static_params staticparams;  /* +340 */
    ddpi_enc_querymem_op querymem_op;  /* +388 */
    ddpi_enc_memory_pool pool;  /* +404 */
    enc_instance * p_enc;  /* +412 */
    void * inbuf_chan_data[11];  /* +416 */
    dlb_buffer inbuf_desc;  /* +460 */
    ddpi_enc_process_ip process_ip;  /* +476 */
    ddpi_enc_pgm_status process_status;  /* +488 */
    short int peak[11];  /* +508 */
    ddpi_enc_process_op process_op;  /* +532 */
    int delay_samps;  /* +556 */
    short int peak_sec[11];  /* +560 */
    short int peak_cnt;  /* +582 */
    int trace_flags;  /* +584 */
};  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.h:13 */
#endif /* TWCTAG__twcanon_be945_DEFINED */

#ifndef TWCTAG__twcanon_c5766_DEFINED
#define TWCTAG__twcanon_c5766_DEFINED
struct _twcanon_c5766 {  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.h:13 */  /* size 588 */
    TwcAc3EncConfig cfg;  /* +0 */
    int encmode;  /* +212 */
    ddpi_enc_query_op query_op;  /* +216 */
    ddpi_enc_pgm_cfg staticpgmcfg;  /* +328 */
    ddpi_enc_static_params staticparams;  /* +340 */
    ddpi_enc_querymem_op querymem_op;  /* +388 */
    ddpi_enc_memory_pool pool;  /* +404 */
    enc_instance * p_enc;  /* +412 */
    void * inbuf_chan_data[11];  /* +416 */
    dlb_buffer inbuf_desc;  /* +460 */
    ddpi_enc_process_ip process_ip;  /* +476 */
    ddpi_enc_pgm_status process_status;  /* +488 */
    short int peak[11];  /* +508 */
    ddpi_enc_process_op process_op;  /* +532 */
    int delay_samps;  /* +556 */
    short int peak_sec[11];  /* +560 */
    short int peak_cnt;  /* +582 */
    int trace_flags;  /* +584 */
};  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.h:13 */
#endif /* TWCTAG__twcanon_c5766_DEFINED */

#ifndef TWCTAG__GstDbyEnc_DEFINED
#define TWCTAG__GstDbyEnc_DEFINED
struct _GstDbyEnc {  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.h:24 */  /* size 1200 */
    GstAudioEncoder element;  /* +0 */
    GstBufferPool * bufferPool;  /* +504 */
    gboolean eos;  /* +508 */
    gboolean cfg_dirty;  /* +512 */
    gboolean caps_dirty;  /* +516 */
    int pcm_off[6];  /* +520 */
    int dby_samp_fmt;  /* +544 */
    int pcm_delay;  /* +548 */
    guint8 * pcm_buf;  /* +552 */
    gsize out_size;  /* +556 */
    guint64 encoder_delay_ns;  /* +560 */
    int tgt_441;  /* +568 */
    int tgt_accum_441;  /* +572 */
    int act_accum_441;  /* +576 */
    TwcAc3Enc twcAc3Enc;  /* +580 */
    TwcA52b_bsi_t header_info;  /* +1168 */
};  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.h:24 */
#endif /* TWCTAG__GstDbyEnc_DEFINED */

/* The per-CU headers wrap their own DWARF type copies in
 *   #ifndef TWCG3_SHARED_TYPES
 * ('gate pass A takes them from twc_all_types.h').  This umbrella is that
 * shared-types provider, so define the macro and let those copies drop. */
#ifndef TWCG3_SHARED_TYPES
#define TWCG3_SHARED_TYPES 1
#endif
