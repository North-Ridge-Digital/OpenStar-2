#ifndef I2J_RECON_TSMUXSTREAM_H
#define I2J_RECON_TSMUXSTREAM_H

/* ===========================================================================
 * tsmuxstream.h -- reconstructed interface of
 * ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c
 *
 * Per-PES-stream packetizer of TWC's mpegtsmux (buffer queue + PES header
 * writer + stream-type tables).  Types/enums are the DWARF originals
 * (tsmux/tsmuxstream.h:89-91/156 with the typedef at tsmuxcommon.h:125; the
 * headers were not recovered).
 * ===========================================================================*/

#include <glib.h>

/* release callback for a queued payload chunk (INFERRED from use:
 * buffer_release(buffer->data, buffer->user_data)) */
typedef void (*TsMuxStreamBufferReleaseFunc)(guint8 *data, gpointer user_data);

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */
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
typedef void (*TsMuxStreamBufferReleaseFunc)(guint8 * , void * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:93 */
/* enum declared ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:89 */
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
};
typedef enum TsMuxStreamType TsMuxStreamType;

/* enum declared ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:90 */
enum TsMuxStreamState {
    TSMUX_STREAM_STATE_HEADER = 0,
    TSMUX_STREAM_STATE_PACKET = 1,
};
typedef enum TsMuxStreamState TsMuxStreamState;

/* struct declared ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:156 */
typedef struct TsMuxStream {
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
} TsMuxStream;

#endif /* TWCG3_SHARED_TYPES */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
gint _tsmux_stream_bytes_avail(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:330 */
void tsmux_stream_add_data(TsMuxStream * stream, guint8 * data, guint len, void * user_data, gint64 pts, gint64 dts, gboolean random_access);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:700 ea=0x42b994 */
gboolean tsmux_stream_at_pes_start(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:314 ea=0x42ad88 */
gint tsmux_stream_bytes_avail(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:351 ea=0x42adc8 */
gint tsmux_stream_bytes_in_buffer(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:367 ea=0x42aeac */
void tsmux_stream_consume(TsMuxStream * stream, guint len);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:269 ea=0x42a920 */
void tsmux_stream_find_pts_dts_within(TsMuxStream * stream, guint bound, gint64 * pts, gint64 * dts);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:543 */
void tsmux_stream_free(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:229 ea=0x42acb4 */
gboolean tsmux_stream_get_data(TsMuxStream * stream, guint8 * buf, guint len);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:437 ea=0x42b274 */
void tsmux_stream_get_es_descrs(TsMuxStream * stream, guint8 * buf, guint16 * len);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:735 ea=0x42ba70 */
guint16 tsmux_stream_get_pid(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:215 ea=0x42ac78 */
guint64 tsmux_stream_get_pts(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:1031 ea=0x42bf84 */
gboolean tsmux_stream_initialize_pes_packet(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:383 ea=0x42aee8 */
gboolean tsmux_stream_is_pcr(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:1016 ea=0x42bf70 */
TsMuxStream * tsmux_stream_new(guint16 pid, TsMuxStreamType stream_type);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:122 ea=0x42aa78 */
void tsmux_stream_pcr_ref(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:986 ea=0x42bf00 */
void tsmux_stream_pcr_unref(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:1000 ea=0x42bf38 */
guint8 tsmux_stream_pes_header_length(TsMuxStream *, TsMuxStream *);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:507 ea=0x48789c */
void tsmux_stream_set_buffer_release_func(TsMuxStream * stream, TsMuxStreamBufferReleaseFunc func);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:258 ea=0x42ad4c */
void tsmux_stream_write_pes_header(TsMuxStream * stream, guint8 * data);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:575 */

#endif /* I2J_RECON_TSMUXSTREAM_H */
