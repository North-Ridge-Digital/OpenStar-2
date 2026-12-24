#ifndef I2J_RECON_TWCAUDIOMIXER_H
#define I2J_RECON_TWCAUDIOMIXER_H

/* ===========================================================================
 * TwcAudioMixer.h -- reconstructed interface of ../I2jGstLib/TwcAudioMixer.c
 *
 * 'twcaudiomixer' live audio adder (GstLiveAdder fork): N request sink pads
 * mixed sample-wise onto one continuous timeline.  Types reconstructed from
 * .debug_info (original ../I2jGstLib/TwcAudioMixer.h not recovered; +off =
 * DWARF member offset).  GstLiveAdderPadPrivate is declared in the .c at
 * line 98 and is included here for want of a better home.
 * ===========================================================================*/

#include <stdio.h>
#include <glib.h>
#include <gst/gst.h>
#include <gst/audio/audio.h>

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
typedef enum _anon_37256 TwcFrameMuxSt;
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
typedef struct _TwcFrameMux TwcFrameMux;
typedef struct _TwcFrameMuxPadData TwcFrameMuxPadData;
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
typedef struct _anon_3707a TwcFrameMuxAudioSection;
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
typedef void (*GstLiveAdderFunction)(gpointer , gpointer , gint , gint , guint8 * , guint8 * );  /* ../I2jGstLib/TwcAudioMixer.h:51 */
/* enum declared ../I2jGstLib/TwcAudioMixer.c:91 */
enum _anon_709b6 {
    PROP_0 = 0,
    PROP_LATENCY = 1,
    PROP_QUEUE_TIME = 2,
    PROP_DEBUG_STR = 3,
};
typedef enum _anon_709b6 _anon_709b6;

/* struct declared ../I2jGstLib/TwcAudioMixer.h:58 */
typedef struct _GstLiveAdder {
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
} TwcAudioMixer;

/* struct declared ../I2jGstLib/TwcAudioMixer.c:98 */
typedef struct _GstLiveAdderPadPrivate {
    GstSegment segment;  /* +0 */
    gboolean eos;  /* +104 */
    GstClockTime expected_timestamp;  /* +112 */
} GstLiveAdderPadPrivate;

/* struct declared ../I2jGstLib/TwcAudioMixer.c:435 */
typedef struct SetCapsIterCtx {
    GstPad * pad;  /* +0 */
    GstCaps * caps;  /* +4 */
    gboolean all_valid;  /* +8 */
} SetCapsIterCtx;

#endif /* TWCG3_SHARED_TYPES */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
void add_float32(gfloat * out, gfloat * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:181 ea=0x418e80 */
void add_float64(gdouble * out, gdouble * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:180 ea=0x418dec */
void add_int16(gint16 * out, gint16 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:175 ea=0x418a74 */
void add_int32(gint32 * out, gint32 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:174 ea=0x4189a8 */
void add_int8(gint8 * out, gint8 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:176 ea=0x418b2c */
void add_uint16(guint16 * out, guint16 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:178 ea=0x418ca4 */
void add_uint32(guint32 * out, guint32 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:177 ea=0x418bdc */
void add_uint8(guint8 * out, guint8 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:179 ea=0x418d44 */
gboolean check_eos_locked(TwcAudioMixer * adder);  /* ../I2jGstLib/TwcAudioMixer.c:1513 */
void check_other_caps(const GValue * item, gpointer user_data);  /* ../I2jGstLib/TwcAudioMixer.c:443 ea=0x4195c4 */
int cmp_ts(TwcAudioMixer * adder, long long int l, long long int r);  /* ../I2jGstLib/TwcAudioMixer.c:1059 */
gboolean forward_event(TwcAudioMixer * adder, GstEvent * event);  /* ../I2jGstLib/TwcAudioMixer.c:981 */
gboolean forward_event_func(const GValue * item, GValue * ret, gpointer user_data);  /* ../I2jGstLib/TwcAudioMixer.c:956 ea=0x41905c */
GstStateChangeReturn gst_live_adder_change_state(GstElement * element, GstStateChange transition);  /* ../I2jGstLib/TwcAudioMixer.c:1852 ea=0x41b19c */
void gst_live_adder_class_init(TwcAudioMixerClass * klass);  /* ../I2jGstLib/TwcAudioMixer.c:215 */
void gst_live_adder_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcAudioMixer.c:107 ea=0x4193b4 */
void gst_live_adder_debug_cmd(TwcAudioMixer * self, const char * cmd_);  /* ../I2jGstLib/TwcAudioMixer.c:299 */
void gst_live_adder_finalize(GObject * object);  /* ../I2jGstLib/TwcAudioMixer.c:281 ea=0x41e264 */
void gst_live_adder_flush_start(TwcAudioMixer * adder);  /* ../I2jGstLib/TwcAudioMixer.c:566 */
void gst_live_adder_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcAudioMixer.c:384 ea=0x41dd24 */
GType gst_live_adder_get_type(void);  /* ../I2jGstLib/TwcAudioMixer.c:107 ea=0x41f2e8 */
void gst_live_adder_init(TwcAudioMixer * adder);  /* ../I2jGstLib/TwcAudioMixer.c:256 ea=0x418f10 */
guint gst_live_adder_length_from_duration(TwcAudioMixer * adder, GstClockTime duration);  /* ../I2jGstLib/TwcAudioMixer.c:1036 */
void gst_live_adder_loop(gpointer data);  /* ../I2jGstLib/TwcAudioMixer.c:1533 ea=0x4196c4 */
gboolean gst_live_adder_query_duration(TwcAudioMixer * adder, GstQuery * query);  /* ../I2jGstLib/TwcAudioMixer.c:794 */
gboolean gst_live_adder_query_pos_dur(TwcAudioMixer * adder, GstFormat format, gboolean position, gint64 * outvalue);  /* ../I2jGstLib/TwcAudioMixer.c:719 ea=0x4191c4 */
gboolean gst_live_adder_query_position(TwcAudioMixer * adder, GstQuery * query);  /* ../I2jGstLib/TwcAudioMixer.c:814 */
void gst_live_adder_release_pad(GstElement * element, GstPad * pad);  /* ../I2jGstLib/TwcAudioMixer.c:1815 ea=0x41b364 */
GstPad * gst_live_adder_request_new_pad(GstElement * element, GstPadTemplate * templ, const gchar * ignored_name, const GstCaps * caps);  /* ../I2jGstLib/TwcAudioMixer.c:1737 ea=0x41e384 */
guint gst_live_adder_samples_from_duration(TwcAudioMixer * adder, GstClockTime duration);  /* ../I2jGstLib/TwcAudioMixer.c:1048 */
void gst_live_adder_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcAudioMixer.c:345 ea=0x41deb0 */
gboolean gst_live_adder_setcaps(TwcAudioMixer * adder, GstPad * pad, GstCaps * caps);  /* ../I2jGstLib/TwcAudioMixer.c:472 */
gboolean gst_live_adder_sink_event(GstPad * pad, GstObject * parent, GstEvent * event);  /* ../I2jGstLib/TwcAudioMixer.c:621 ea=0x41e9f4 */
GstCaps * gst_live_adder_sink_getcaps(TwcAudioMixer * adder, GstPad * pad, GstCaps * filter);  /* ../I2jGstLib/TwcAudioMixer.c:407 */
gboolean gst_live_adder_sink_query(GstPad * pad, GstObject * parent, GstQuery * query);  /* ../I2jGstLib/TwcAudioMixer.c:930 ea=0x41db2c */
gboolean gst_live_adder_src_activate_mode(GstPad * pad, GstObject * parent, GstPadMode mode, gboolean active);  /* ../I2jGstLib/TwcAudioMixer.c:588 ea=0x41e78c */
gboolean gst_live_adder_src_event(GstPad * pad, GstObject * parent, GstEvent * event);  /* ../I2jGstLib/TwcAudioMixer.c:1005 ea=0x41a69c */
gboolean gst_live_adder_src_query(GstPad * pad, GstObject * parent, GstQuery * query);  /* ../I2jGstLib/TwcAudioMixer.c:836 ea=0x41a834 */
GstFlowReturn gst_live_live_adder_chain(GstPad * pad, GstObject * parent, GstBuffer * buffer);  /* ../I2jGstLib/TwcAudioMixer.c:1076 ea=0x41b4f8 */
gboolean plugin_init(GstPlugin * plugin);  /* ../I2jGstLib/TwcAudioMixer.c:1894 ea=0x419610 */
void reset_pad_private(GstPad * pad);  /* ../I2jGstLib/TwcAudioMixer.c:1836 ea=0x419584 */
void set_other_caps(const GValue * item, gpointer user_data);  /* ../I2jGstLib/TwcAudioMixer.c:456 ea=0x41e6a4 */
void twc_audio_mixer_install(void);  /* ../I2jGstLib/TwcAudioMixer.c:1906 ea=0x41f374 */

#endif /* I2J_RECON_TWCAUDIOMIXER_H */
