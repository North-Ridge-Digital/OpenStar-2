#ifndef I2J_RECON_TWCFRAMEMUX_H
#define I2J_RECON_TWCFRAMEMUX_H

/* ===========================================================================
 * TwcFrameMux.h -- reconstructed interface of ../I2jGstLib/TwcFrameMux.c
 *
 * 'twcframemux' frame composer (video + 2 audio + DPI/GPI -> TsiiUserFrame
 * with CC/VITC/GPI header).  Types and enums are the DWARF originals
 * (../I2jGstLib/TwcFrameMux.h:33-157 and TwcFrameMux.c:64; the headers were
 * not recovered; +off = DWARF member offset).
 * ===========================================================================*/

#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/audio/audio.h>
#include "TwcCcQueue.h"
#include "TwcFrameTestData.h"

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */
typedef enum TsMuxStreamState TsMuxStreamState;
typedef enum TsMuxStreamType TsMuxStreamType;
typedef enum _anon_11fd31 TwcHdSdOutMgrChan;
typedef enum _anon_11fd96 TwcHdSdOutMgrOpts;
typedef enum _anon_11fe19 TwcHdSdOutMgrZoomState;
typedef enum _anon_12a846 TwcTsMuxEssDest;
typedef enum _anon_12c86 TwcOutMgrPadId;
typedef enum _anon_1343fd GstVideoMixer2Background;
typedef enum _anon_15bc0f TwcTsEsSrcStatsIx;
typedef enum _anon_162125 TwcEsDecodeBinStatsIx;
typedef enum _anon_16967b TwcTsDecodeBinStatsIx;
typedef enum _anon_17388f TwcFileDecodeBinStatsIx;
typedef enum _anon_17477 TwcLocalOutMgrVidOutType;
typedef enum _anon_1755a TwcLocalOutMgrAudOutType;
typedef enum _anon_17a773 TwcTsPgmMgrSs;
typedef enum _anon_17a804 TwcTsPgmMgrRc;
typedef enum _anon_17a860 TwcTsPgmMgrStatsIx;
typedef enum _anon_182920 MpegTSPacketizerPacketReturn;
typedef enum _anon_182e53 MpegTSBaseMode;
typedef enum _anon_18d91e LocalIconvCode;
typedef enum _anon_19f2a7 PESHeaderFlags;
typedef enum _anon_19f325 PESTrickModeControl;
typedef enum _anon_19f3f9 PESFieldID;
typedef enum _anon_19f47c PESParsingResult;
typedef enum _anon_1a64a9 PendingPacketState;
typedef enum _anon_1b2307 TwcEmAudioMgrSrc;
typedef enum _anon_1b84fa TwcEncoderOutMgrDest;
typedef enum _anon_1b8f79 TwcDecodeBinIn;
typedef enum _anon_1bf85c I2jUseGfxOpt;
typedef enum _anon_203976 I2jVidFmt;
typedef enum _anon_21317 TwcEssPadId;
typedef enum _anon_368ab TwcFrameTestDataGen;
typedef enum _anon_5730f TwcVizGstAudFmt;
typedef enum _anon_82c8 TwcVizGstClientRole;
typedef enum _anon_a301b TwcDecodeBinPt;
typedef enum _anon_a79fd GstInputSelectorSyncMode;
typedef enum _anon_a7db4 TwcEvtFwd;
typedef enum _anon_b2a5b TwcDecodeBinInOpt;
typedef enum _anon_b41ba TwcPrcPlayer_State;
typedef enum _anon_b4791 TwcPrcMgrState;
typedef enum _anon_da4f TwcShmRpcFilePlayerFmt;
typedef enum _anon_daf1 TwcShmRpcFilePlayerEnc;
typedef enum _anon_dafe7 TwcTsSrcStatsIx;
typedef enum _anon_db76 TwcShmRpcFilePlayerFlags;
typedef enum _anon_dced TwcShmRpcSwitchProgramFlags;
typedef enum _anon_ddcc TwcShmRpcSwitchProgramRc;
typedef enum _anon_e911b TwcStarDataBinInOpt;
typedef enum _anon_e91d6 TwcStarDataBinStatsIx;
typedef enum _anon_ef254 TwcNielsenEnc_SampFmt;
typedef struct CCData_s CCData_t;
typedef struct I2JPipelineDataPid_s I2JPipelineDataPid;
typedef struct I2JPipeline_s I2JPipeline;
typedef struct MpegTsPadData MpegTsPadData;
typedef struct QueryPerformanceParamsStruct QueryPerformanceParams;
typedef struct TSII_VITC_STRUCT TSII_VITC;
typedef struct TsMux TsMux;
typedef struct TsMuxPacketInfo TsMuxPacketInfo;
typedef struct TsMuxProgram TsMuxProgram;
typedef struct TsMuxSection TsMuxSection;
typedef struct TsMuxStream TsMuxStream;
typedef struct TsMuxStreamBuffer TsMuxStreamBuffer;
typedef struct TsiiUserFrameHeaderStruct TsiiUserFrameHeader;
typedef struct TsiiUserFrameStruct TsiiUserFrame;
typedef struct TwcA52MetaQueueSrc_s TwcA52MetaQueueSrc;
typedef struct TwcA52MetaQueue_s TwcA52MetaQueue;
typedef struct TwcA52b_ebsi_s TwcA52b_bsi_t;
typedef struct TwcCcQueueSrc_s TwcCcQueueSrc;
typedef struct TwcCcQueue_s TwcCcQueue;
typedef struct TwcEmAudioMgr_s TwcEmAudioMgr;
typedef struct TwcLog_s TwcLog;
typedef struct TwcMpegTsMux TwcMpegTsMux;
typedef struct TwcNetIfs_s TwcNetIfs;
typedef struct TwcPrcPlayer_s TwcPrcPlayer;
typedef struct TwcPrcSchedItem_ TwcPrcSchedItem;
typedef struct TwcShmPipeClient_s TwcShmPipeClient;
typedef struct TwcShmPipeServerRemote_s TwcShmPipeServerRemote;
typedef struct TwcShmPipeServer_s TwcShmPipeServer;
typedef struct TwcShmRpcLe_s TwcShmRpcLe;
typedef struct TwcShmRpcRqLe_s TwcShmRpcRqLe;
typedef struct TwcTsPgmMgrTs_s TwcTsPgmMgrTs;
typedef struct TwcTsPhMpeUdp_s TwcTsPhMpeUdp;
typedef struct UpdatePcrParamsStruct UpdatePcrParams;
typedef struct VideoGetParamsStruct VideoGetParams;
typedef struct _GstDbyEnc GstDbyEnc;
typedef struct _GstDbyEncClass GstDbyEncClass;
typedef struct _GstInputSelector TwcInputSelector;
typedef struct _GstInputSelectorClass TwcInputSelectorClass;
typedef struct _GstLiveAdder TwcAudioMixer;
typedef struct _GstLiveAdderPadPrivate GstLiveAdderPadPrivate;
typedef struct _GstQueue TwcQueue;
typedef struct _GstQueueArray GstQueueArray;
typedef struct _GstQueueClass TwcQueueClass;
typedef struct _GstQueueSize GstQueueSize;
typedef struct _GstSelectorPad TwcSelectorPad;
typedef struct _GstSelectorPadCachedBuffer GstSelectorPadCachedBuffer;
typedef struct _GstSelectorPadClass TwcSelectorPadClass;
typedef struct _GstTSDemux TwcGstTSDemux;
typedef struct _GstTSDemuxClass TwcGstTSDemuxClass;
typedef struct _GstVideoMixer2 TwcVideoMixer;
typedef struct _GstVideoMixer2Collect GstVideoMixer2Collect;
typedef struct _GstVideoMixer2Pad TwcVideoMixerPad;
typedef struct _GstVideoMixer2PadClass TwcVideoMixerPadClass;
typedef struct _MpegTSBase TwcMpegTSDemuxBase;
typedef struct _MpegTSBaseClass TwcMpegTSDemuxBaseClass;
typedef struct _MpegTSBaseProgram TwcMpegTSDemuxBaseProgram;
typedef struct _MpegTSBaseStream TwcMpegTSDemuxBaseStream;
typedef struct _MpegTSPCR MpegTSPCR;
typedef struct _MpegTSPacketizer2 TwcMpegTSDemuxPacketizer2;
typedef struct _MpegTSPacketizer2Class TwcMpegTSDemuxPacketizer2Class;
typedef struct _MpegTSParse2 TwcMpegTSDemuxParse2;
typedef struct _MpegTSParsePad MpegTSParsePad;
typedef struct _PERF_COUNTERSET_INSTANCE PERF_COUNTERSET_INSTANCE;
typedef struct _TIME_DYNAMIC_ZONE_INFORMATION DYNAMIC_TIME_ZONE_INFORMATION;
typedef struct _TSDemuxStream TSDemuxStream;
typedef struct _TwcAudioLevel TwcAudioLevel;
typedef struct _TwcAudioLevelClass TwcAudioLevelClass;
typedef struct _TwcAuxioMixMeta TwcAuxioMixMeta;
typedef struct _TwcBarAvBin TwcBarAvBin;
typedef struct _TwcBarAvBinClass TwcBarAvBinClass;
typedef struct _TwcByteSwap TwcByteSwap;
typedef struct _TwcCirrusOutMgr TwcCirrusOutMgr;
typedef struct _TwcCirrusOutMgrClass TwcCirrusOutMgrClass;
typedef struct _TwcCirrusSink TwcCirrusSink;
typedef struct _TwcCirrusSinkClass TwcCirrusSinkClass;
typedef struct _TwcDbyDec TwcDbyDec;
typedef struct _TwcDbyDecClass TwcDbyDecClass;
typedef struct _TwcDbyDecPriv TwcDbyDecPriv;
typedef struct _TwcEncoderOutMgr TwcEncoderOutMgr;
typedef struct _TwcEsDecodeBin TwcEsDecodeBin;
typedef struct _TwcEsDecodeBinClass TwcEsDecodeBinClass;
typedef struct _TwcEss TwcEss;
typedef struct _TwcEssClass TwcEssClass;
typedef struct _TwcFileDecodeBin TwcFileDecodeBin;
typedef struct _TwcFileDecodeBinClass TwcFileDecodeBinClass;
typedef struct _TwcFilmMode TwcFilmMode;
typedef struct _TwcGfxDemux TwcGfxDemux;
typedef struct _TwcGfxSrc TwcGfxSrc;
typedef struct _TwcGfxSrcClass TwcGfxSrcClass;
typedef struct _TwcHdSdOutMgr TwcHdSdOutMgr;
typedef struct _TwcLocalOutMgr TwcLocalOutMgr;
typedef struct _TwcLocalOutMgrClass TwcLocalOutMgrClass;
typedef struct _TwcMultiOutMgr TwcMultiOutMgr;
typedef struct _TwcNielsenEncoder TwcNielsenEncoder;
typedef struct _TwcNullOutMgr TwcNullOutMgr;
typedef struct _TwcOutMgrClass TwcOutMgrClass;
typedef struct _TwcStarDataBin TwcStarDataBin;
typedef struct _TwcStarDataBinClass TwcStarDataBinClass;
typedef struct _TwcStreamClock TwcStreamClock;
typedef struct _TwcStreamClockClass TwcStreamClockClass;
typedef struct _TwcTsDecodeBin TwcTsDecodeBin;
typedef struct _TwcTsDecodeBinClass TwcTsDecodeBinClass;
typedef struct _TwcTsEsSrc TwcTsEsSrc;
typedef struct _TwcTsEsSrcClass TwcTsEsSrcClass;
typedef struct _TwcTsMuxEss TwcTsMuxEss;
typedef struct _TwcTsMuxEssClass TwcTsMuxEssClass;
typedef struct _TwcTsPgmMgr TwcTsPgmMgr;
typedef struct _TwcTsPgmMgrClass TwcTsPgmMgrClass;
typedef struct _TwcTsSrc TwcTsSrc;
typedef struct _TwcUDPSink TwcUDPSink;
typedef struct _TwcUDPSinkClass TwcUDPSinkClass;
typedef struct _TwcVideoAyuvToNv12 TwcVideoAyuvToNv12;
typedef struct _TwcVideoAyuvToNv12Class TwcVideoAyuvToNv12Class;
typedef struct _TwcVideoConvert TwcVideoConvert;
typedef struct _TwcVizGstClient TwcVizGstClient;
typedef struct _anon_1233f VBIData_t;
typedef struct _anon_12530 TwcCcQueueEntry;
typedef struct _anon_12b0a TwcA52MetaQueueEntry;
typedef struct _anon_17a55b TwcTsPgmMgrPgmPrms;
typedef struct _anon_17a5d0 TwcTsPgmMgrPgm;
typedef struct _anon_17a739 TwcTsPgmMgrTsPrms;
typedef struct _anon_17d198 GstMPEGDescriptor;
typedef struct _anon_182610 MpegTSPacketizerStream;
typedef struct _anon_182715 MpegTSPacketizerPacket;
typedef struct _anon_18283a MpegTSPacketizerSection;
typedef struct _anon_1830a6 PIDLookup;
typedef struct _anon_18d802 MpegTSPacketizerStreamSubtable;
typedef struct _anon_19c067 MpegTSParseProgram;
typedef struct _anon_19f4d8 PESHeader;
typedef struct _anon_1a652c TsDemuxProgIter;
typedef struct _anon_1b76dd I2jStats;
typedef struct _anon_1bcb29 I2jRpcSvr;
typedef struct _anon_1bcc1e I2jTimeKeeper;
typedef struct _anon_1bce5b I2jHealthMonSample;
typedef struct _anon_1bd0a6 I2jHealthMonSampler;
typedef struct _anon_1bd351 I2jHealthMon;
typedef struct _anon_1f2c01 I2jPcMgr;
typedef struct _anon_2045bc I2VfEnt;
typedef struct _anon_2045f9 IntVarDesc;
typedef struct _anon_20fdd TwcA52MetaQueueConsumer;
typedef struct _anon_29c4b TwcFilmModeTraceData;
typedef struct _anon_2ec16 TwcPtsAndVitc;
typedef struct _anon_2eec1 TwcCcDebug;
typedef struct _anon_2eefb TwcMpegUserData;
typedef struct _anon_2f060 GstMpegvParseCallbacks;
typedef struct _anon_35ef3 TsiiUserFrameCc;
typedef struct _anon_35f54 TsiiUserFrameGpi;
typedef struct _anon_3618e TwcDpiHeader;
typedef struct _anon_36517 TwcDpiScte35SpliceInfo;
typedef struct _anon_36869 CcTestRec;
typedef struct _anon_36950 TwcFrameTestData;
typedef struct _anon_36c93 TwcCcQueueConsumer;
typedef struct _anon_47787 TwcCirrusOutMgrAudio;
typedef struct _anon_4a627 TwcPcr;
typedef struct _anon_4a739 GstMpegTSBaseCallbacks;
typedef struct _anon_4e5b3 TwcTelnet;
typedef struct _anon_4ee5 TwcPadMonitor;
typedef struct _anon_4fc1 TwcPadMonitorMgr;
typedef struct _anon_500c9 TwcLeakCheckEntry;
typedef struct _anon_5012a TwcLeakCheck;
typedef struct _anon_573b2 TwcVizGstFrameHeader;
typedef struct _anon_5db TwcGstThreadInfo;
typedef struct _anon_5e930 TwcAuxioMixMetaData;
typedef struct _anon_656bd TwcLogStdIo;
typedef struct _anon_695 TwcGstThreadPriOverride;
typedef struct _anon_6a4b7 scte35_splice_info_section_hdr;
typedef struct _anon_6a6f8 scte35_splice_info_section_trailer;
typedef struct _anon_6a77d scte35_splice_insert_hdr;
typedef struct _anon_6a837 scte35_splice_insert_trailer;
typedef struct _anon_6a88e scte35_splice_time;
typedef struct _anon_6a904 scte35_break_duration;
typedef struct _anon_6da TwcGstThreadMgr;
typedef struct _anon_6ea6 TwcTsToUdp;
typedef struct _anon_70b2 TwcTsMpe_IpHdr;
typedef struct _anon_7193 TwcTsMpe_UdpHdr;
typedef struct _anon_71fa TwcTsToUdp_Hdrs;
typedef struct _anon_7f41 TwcShmQueueMcb;
typedef struct _anon_800b TwcShmQueueCcb;
typedef struct _anon_8062 TwcShmMutex;
typedef struct _anon_80c2 TwcShmEvent;
typedef struct _anon_80fe TwcShmMemory;
typedef struct _anon_8149 TwcVizGstTimestamp;
typedef struct _anon_819a TwcVizGstShm;
typedef struct _anon_85203 TsMuxOutBuf;
typedef struct _anon_852c8 TsMuxDpiPids;
typedef struct _anon_86164 MpegTsPesHist;
typedef struct _anon_869b0 StreamData;
typedef struct _anon_9a08 TwcLocalMutex;
typedef struct _anon_a24a2 TwcH264Sei;
typedef struct _anon_a272e gst_h264_parse_hook_prms;
typedef struct _anon_b362d TwcA52MdCapture;
typedef struct _anon_b4060 TwcPrcPlPort;
typedef struct _anon_b40cd TwcPrcSettings;
typedef struct _anon_b4288 TwcPrcPlayerStream;
typedef struct _anon_b486e TwcPrcMgr;
typedef struct _anon_bcdfc TwcAc3EncConfig;
typedef struct _anon_bd2a9 TwcAc3EncConfigAcmod;
typedef struct _anon_be945 TwcAc3Enc;
typedef struct _anon_c5ecb DbyChanMapEnt;
typedef struct _anon_cd992 TwcCirrusMonStats;
typedef struct _anon_cdb19 TwcCirrusMon;
typedef struct _anon_cdde6 TwcCirrusMonParam;
typedef struct _anon_d90f TwcShmRpcRqBase;
typedef struct _anon_d96a TwcShmRpcTimerRqInfo;
typedef struct _anon_da03 TwcShmRpcTimerRqInfoExt;
typedef struct _anon_da81d TwcTsMpeFilter;
typedef struct _anon_da884 TwcTsMpeUdp;
typedef struct _anon_daa17 TwcTsMpeTx;
typedef struct _anon_daaa3 TwcTsMpePcapTx;
typedef struct _anon_daafc TwcTsCcChecker;
typedef struct _anon_dae88 TwcTsPhDemux;
typedef struct _anon_dc1c TwcShmRpcPlayFileRqInfo;
typedef struct _anon_deba TwcShmRpcSwitchProgramRqInfo;
typedef struct _anon_e01df TwcTsMpeTxDestStats;
typedef struct _anon_e03c0 TwcTsMpe_Hdrs;
typedef struct _anon_e044f TwcTsMpeTx_Se;
typedef struct _anon_e04f TwcShmRqPool;
typedef struct _anon_e05cb TwcTsMpe_PcapHdr;
typedef struct _anon_e0a2 TwcShmRpcActiveRqMgr;
typedef struct _anon_e2e78 TwcGstUtilPropFileReader;
typedef struct _anon_e53ca TwcCirrusExerciser;
typedef struct _anon_e9156 TwcStarDataBinStarDataPid;
typedef struct _anon_ef4d8 GstToNielFmtEnt;
typedef struct _anon_f9627 TwcGstDbyCopyEnt;
typedef struct _bitstate_s _bitstate_t;
typedef struct a53_TWCVITC_s a53_TWCVITC_t;
typedef struct pcap_hdr_s pcap_hdr_t;
typedef struct pcaprec_hdr_s pcaprec_hdr_t;
typedef union _anon_15bb2c TwcTsEsSrcCbp;
typedef union _anon_df4a TwcShmRpcRq;

/* ---- types (from .debug_info; +off = member byte offset) ---- */
#ifndef TWCG3_SHARED_TYPES   /* gate pass A takes them from twc_all_types.h */
/* enum declared ../I2jGstLib/TwcFrameMux.h:49 */
enum _anon_37156 {
    TwcFrameMuxAudio_Primary = 0,
    TwcFrameMuxAudio_EM = 1,
    TwcFrameMuxAudio_N = 2,
};
typedef enum _anon_37156 _anon_37156;

/* enum declared ../I2jGstLib/TwcFrameMux.h:57 */
enum _anon_371a5 {
    TwcFrameMuxSampFmt_Unknown = 0,
    TwcFrameMuxSampFmt_Mono16 = 1,
    TwcFrameMuxSampFmt_Mono32 = 2,
    TwcFrameMuxSampFmt_Stereo16 = 3,
    TwcFrameMuxSampFmt_Stereo32 = 4,
    TwcFrameMuxSampFmt_N = 5,
};
typedef enum _anon_371a5 _anon_371a5;

/* enum declared ../I2jGstLib/TwcFrameMux.c:64 */
enum _anon_373b8 {
    PROP_0 = 0,
    PROP_OUT_FRAMES = 1,
    PROP_AV_DRIFT = 2,
    PROP_DEBUG_STR = 3,
    PROP_GPI_PID = 4,
};
typedef enum _anon_373b8 _anon_373b8;

/* enum declared ../I2jGstLib/TwcFrameMux.h:70 */
enum _anon_37256 {
    TwcFrameMuxSt_Initial = 0,
    TwcFrameMuxSt_Collected = 1,
    TwcFrameMuxSt_WaitAudio = 2,
    TwcFrameMuxSt_NewSeg = 3,
    TwcFrameMuxSt_Push = 4,
    TwcFrameMuxSt_Wait = 5,
};
typedef enum _anon_37256 TwcFrameMuxSt;

/* enum declared ../I2jGstLib/TwcFrameMux.h:145 */
enum _anon_3732d {
    TwcFrameMuxPadType_Video = 0,
    TwcFrameMuxPadType_Audio = 1,
    TwcFrameMuxPadType_EmAudio = 2,
    TwcFrameMuxPadType_Dpi = 3,
    TwcFrameMuxPadType_ = 4,
};
typedef enum _anon_3732d _anon_3732d;

/* struct declared ../I2jGstLib/TwcFrameMux.h:33 */
typedef struct _anon_3707a {  /* DWARF tag _anon_3707a (original: anonymous struct) */
    gboolean ready;  /* +0 */
    TwcFrameMuxPadData * audio_pad;  /* +4 */
    GstAudioInfo ainfo;  /* +8 */
    gint audio_samp_fmt;  /* +304 */
    gint audio_next_out;  /* +308 */
    gint audio_next_in;  /* +312 */
    guint audio_offset;  /* +316 */
    int num_bufs;  /* +320 */
} TwcFrameMuxAudioSection;

/* struct declared ../I2jGstLib/TwcFrameMux.h:83 */
typedef struct _TwcFrameMux {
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
} TwcFrameMux;

/* struct declared ../I2jGstLib/TwcFrameMux.h:157 */
typedef struct _TwcFrameMuxPadData {
    GstCollectData collect;  /* +0 */
    gint pad_type;  /* +144 */
    GstClockTime pts;  /* +152 */
} TwcFrameMuxPadData;

#endif /* TWCG3_SHARED_TYPES */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
void TwcFrameMux_SetCcq(TwcFrameMux * self, TwcCcQueueConsumer * ccq);  /* ../I2jGstLib/TwcFrameMux.c:1415 ea=0x40da7c */
void TwcFrameMux_SetDebugFlags(TwcFrameMux * self, gint debugFlags);  /* ../I2jGstLib/TwcFrameMux.c:1423 ea=0x40da8c */
gboolean framemux_init(GstPlugin * framemux);  /* ../I2jGstLib/TwcFrameMux.c:1435 ea=0x40c5d4 */
GstStateChangeReturn twc_frame_mux_change_state(GstElement * element, GstStateChange transition);  /* ../I2jGstLib/TwcFrameMux.c:525 ea=0x40cfd4 */
void twc_frame_mux_class_init(TwcFrameMuxClass * klass);  /* ../I2jGstLib/TwcFrameMux.c:134 */
void twc_frame_mux_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcFrameMux.c:106 ea=0x40ad7c */
GstFlowReturn twc_frame_mux_collected(GstCollectPads * pads, gpointer user_data);  /* ../I2jGstLib/TwcFrameMux.c:564 ea=0x40b010 */
gboolean twc_frame_mux_copy_audio(TwcFrameMux * self, GstBuffer * out_buf, TwcFrameMuxAudioSection * as, int audio_size);  /* ../I2jGstLib/TwcFrameMux.c:1093 */
void twc_frame_mux_copy_video(TwcFrameMux * self, GstBuffer * vid_buf, GstBuffer * out_buf);  /* ../I2jGstLib/TwcFrameMux.c:1009 ea=0x40af80 */
void twc_frame_mux_debug_cmd(TwcFrameMux * self, const char * cmd);  /* ../I2jGstLib/TwcFrameMux.c:236 */
void twc_frame_mux_dispose(GObject * object);  /* ../I2jGstLib/TwcFrameMux.c:213 ea=0x40c49c */
GstBuffer * twc_frame_mux_get_buffer(TwcFrameMux * self);  /* ../I2jGstLib/TwcFrameMux.c:1399 */
void twc_frame_mux_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcFrameMux.c:320 ea=0x40d5b4 */
GType twc_frame_mux_get_type(void);  /* ../I2jGstLib/TwcFrameMux.c:106 ea=0x40d9f0 */
void twc_frame_mux_handle_dpi_in(TwcFrameMux * self, GstBuffer * out_buf, GstBuffer * dpi_buf);  /* ../I2jGstLib/TwcFrameMux.c:1286 */
void twc_frame_mux_init(TwcFrameMux * self);  /* ../I2jGstLib/TwcFrameMux.c:185 ea=0x40a990 */
void twc_frame_mux_install(void);  /* ../I2jGstLib/TwcFrameMux.c:1459 ea=0x40daa8 */
void twc_frame_mux_release_pad(GstElement * element, GstPad * pad);  /* ../I2jGstLib/TwcFrameMux.c:390 ea=0x40d0dc */
GstPad * twc_frame_mux_request_new_pad(GstElement * element, GstPadTemplate * templ, const gchar * name, const GstCaps * caps);  /* ../I2jGstLib/TwcFrameMux.c:345 ea=0x40d208 */
void twc_frame_mux_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcFrameMux.c:298 ea=0x40d72c */
void twc_frame_mux_setup_buffer_pool(TwcFrameMux * self);  /* ../I2jGstLib/TwcFrameMux.c:1368 */
void twc_frame_mux_setup_pads(TwcFrameMux * self);  /* ../I2jGstLib/TwcFrameMux.c:916 ea=0x40aac8 */
gboolean twc_frame_mux_src_event(GstPad * pad, GstObject * parent, GstEvent * event);  /* ../I2jGstLib/TwcFrameMux.c:417 ea=0x40cf1c */
gboolean twc_frame_mux_src_query(GstPad * pad, GstObject * parent, GstQuery * query);  /* ../I2jGstLib/TwcFrameMux.c:437 ea=0x40c6ac */

#endif /* I2J_RECON_TWCFRAMEMUX_H */
