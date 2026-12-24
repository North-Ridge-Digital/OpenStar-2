#ifndef I2J_RECON_TWCPRCPLAYER_H
#define I2J_RECON_TWCPRCPLAYER_H

/* ===========================================================================
 * TwcPrcPlayer.h -- reconstructed interface of ../I2jGstLib/prc/TwcPrcPlayer.c
 *
 * Pre-recorded clip player: splices TwcFileDecodeBin pads into the live
 * TwcInputSelector path and synthesizes a clip-local timeline (29.97fps video
 * / 32 ms audio frames).  Types reconstructed from .debug_info (original
 * ../I2jGstLib/prc/TwcPrcPlayer.h not recovered; +off = DWARF offsets).
 * ===========================================================================*/

#include <glib.h>
#include <gst/gst.h>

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
typedef struct TwcMpegTsMuxClass TwcAudioMixerClass;
typedef struct TwcNetIfs_s TwcNetIfs;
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
/* enum declared ../I2jGstLib/prc/TwcPrcPlayer.h:58 */
enum _anon_b41ba {
    TwcPrcPlayer_State_Idle = 0,
    TwcPrcPlayer_State_PreRoll1 = 1,
    TwcPrcPlayer_State_PreRoll2 = 2,
    TwcPrcPlayer_State_Playing = 3,
    TwcPrcPlayer_State_Stopping = 4,
    TwcPrcPlayer_State_Done = 5,
};
typedef enum _anon_b41ba TwcPrcPlayer_State;

/* enum declared ../I2jGstLib/prc/TwcPrcPlayer.h:98 */
enum _anon_bad47 {
    TwcPrcPlayerTraceFlag_Gen = 1,
    TwcPrcPlayerTraceFlag_LowLevel = 2,
    TwcPrcPlayerTraceFlag_Pts = 4,
    TwcPrcPlayerTraceFlag_ = 5,
};
typedef enum _anon_bad47 _anon_bad47;

/* struct declared ../I2jGstLib/prc/TwcPrcPlayer.h:21 */
typedef struct _anon_b4060 {  /* DWARF tag _anon_b4060 (original: anonymous struct) */
    GstElement * vid_inp_sel;  /* +0 */
    GstPad * vid_pad;  /* +4 */
    GstElement * aud_inp_sel;  /* +8 */
    GstPad * aud_pad;  /* +12 */
} TwcPrcPlPort;

/* struct declared ../I2jGstLib/prc/TwcPrcPlayer.h:33 */
typedef struct _anon_b40cd {  /* DWARF tag _anon_b40cd (original: anonymous struct) */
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
} TwcPrcSettings;

/* struct declared ../I2jGstLib/prc/TwcPrcPlayer.h:73 */
typedef struct _anon_b4288 {  /* DWARF tag _anon_b4288 (original: anonymous struct) */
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
} TwcPrcPlayerStream;

/* struct declared ../I2jGstLib/prc/TwcPrcPlayer.h:106 */
typedef struct TwcPrcPlayer_s {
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
} TwcPrcPlayer;

#endif /* TWCG3_SHARED_TYPES */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
void TwcPrcPlayerStream_Block(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:357 ea=0x434174 */
void TwcPrcPlayerStream_Connect(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:373 ea=0x4341ac */
void TwcPrcPlayerStream_Destroy1(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:430 ea=0x4342c4 */
void TwcPrcPlayerStream_Destroy2(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:439 ea=0x434304 */
TwcPrcPlayer_State TwcPrcPlayerStream_GetState(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:282 ea=0x433f34 */
void TwcPrcPlayerStream_Init(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:274 ea=0x433f28 */
int TwcPrcPlayerStream_Stop(TwcPrcPlayerStream * self, gint64 stop_ts);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:413 ea=0x43427c */
int TwcPrcPlayer_Destroy(TwcPrcPlayer * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:500 ea=0x4343e0 */
TwcPrcPlayer_State TwcPrcPlayer_GetState(TwcPrcPlayer * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:566 ea=0x434650 */
int TwcPrcPlayer_Init(TwcPrcPlayer * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:481 ea=0x434388 */
int TwcPrcPlayer_Start(TwcPrcPlayer * self, gint64 start_ts, gint64 stop_ts, gchar * filePath);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:655 ea=0x434704 */
const char * TwcPrcPlayer_State_String(TwcPrcPlayer_State s);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:464 ea=0x43436c */
int TwcPrcPlayer_Stop(TwcPrcPlayer * self, gint64 stop_ts);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:758 ea=0x434ac4 */
TwcCcQueueSrc * _GetBcstCcQueueSrc(TwcPrcPlayer * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:8 */
GstPadProbeReturn pr_blocking_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:225 ea=0x433e28 */
GstPadProbeReturn pr_timeshift_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:24 ea=0x433968 */

#endif /* I2J_RECON_TWCPRCPLAYER_H */
