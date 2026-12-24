#ifndef TWCG3_ALL_TYPES_H
#define TWCG3_ALL_TYPES_H
/* FULL canonical DWARF type dump (generated; see gen_types_dump.py) */
#include <glib.h>
#include <gst/gst.h>
#include <windows.h>
#include <stdio.h>

typedef struct CCData_s CCData_t;  /* ../I2jGstLib/TwcMpeg.h:20 */
typedef struct _anon_36869 CcTestRec;  /* ../I2jGstLib/TwcFrameTestData.h:14 */
typedef struct _TIME_DYNAMIC_ZONE_INFORMATION DYNAMIC_TIME_ZONE_INFORMATION;  /* ../I2jGstLib/TwcLog.c:35 */
typedef struct _anon_c5ecb DbyChanMapEnt;  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:40 */
typedef struct _GstDbyEnc GstDbyEnc;  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.h:21 */
typedef struct _GstDbyEncClass GstDbyEncClass;  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.h:22 */
typedef enum _anon_a79fd GstInputSelectorSyncMode;  /* ../I2jGstLib/TwcInputSelector.h:66 */
typedef struct _GstLiveAdderPadPrivate GstLiveAdderPadPrivate;  /* ../I2jGstLib/TwcAudioMixer.c:105 */
typedef struct _anon_17d198 GstMPEGDescriptor;  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.h:349 */
typedef struct _anon_4a739 GstMpegTSBaseCallbacks;  /* ../I2jGstLib/TwcPcr.c:41 */
typedef struct _anon_2f060 GstMpegvParseCallbacks;  /* ../I2jGstLib/TwcMpegUserData.c:14 */
typedef struct _GstQueueArray GstQueueArray;  /* ../I2jGstLib/TwcQueueArray.h:27 */
typedef struct _GstQueueSize GstQueueSize;  /* ../I2jGstLib/TwcQueue.h:52 */
typedef struct _GstSelectorPadCachedBuffer GstSelectorPadCachedBuffer;  /* ../I2jGstLib/TwcInputSelector.c:168 */
typedef struct _anon_ef4d8 GstToNielFmtEnt;  /* ../I2jGstLib/TwcNielsenEncoder.c:75 */
typedef enum _anon_1343fd GstVideoMixer2Background;  /* ../I2jGstLib/TwcVideoMixer.h:67 */
typedef struct _GstVideoMixer2Collect GstVideoMixer2Collect;  /* ../I2jGstLib/TwcVideoMixerPad.h:48 */
typedef struct I2JPipeline_s I2JPipeline;  /* ../I2jPipeline/I2JPipeline.h:33 */
typedef struct I2JPipelineDataPid_s I2JPipelineDataPid;  /* ../I2jPipeline/I2JPipeline.h:55 */
typedef struct _anon_2045bc I2VfEnt;  /* ../I2jPipeline/I2JPipeline.c:656 */
typedef struct _anon_1bd351 I2jHealthMon;  /* ../I2jPipeline/I2jHealthMon.h:131 */
typedef struct _anon_1bce5b I2jHealthMonSample;  /* ../I2jPipeline/I2jHealthMon.h:50 */
typedef struct _anon_1bd0a6 I2jHealthMonSampler;  /* ../I2jPipeline/I2jHealthMon.h:64 */
typedef struct _anon_1f2c01 I2jPcMgr;  /* ../I2jPipeline/PerfCounters/I2jPcMgr.c:86 */
typedef struct _anon_1bcb29 I2jRpcSvr;  /* ../I2jPipeline/I2jRpcSvr.h:35 */
typedef struct _anon_1b76dd I2jStats;  /* ../I2jPipeline/I2jStats.h:48 */
typedef struct _anon_1bcc1e I2jTimeKeeper;  /* ../I2jPipeline/I2jTimeKeeper.h:33 */
typedef enum _anon_1bf85c I2jUseGfxOpt;  /* ../I2jPipeline/I2JPipeline.h:92 */
typedef enum _anon_203976 I2jVidFmt;  /* ../I2jPipeline/I2JPipeline.h:105 */
typedef struct _anon_2045f9 IntVarDesc;  /* ../I2jPipeline/I2JPipeline.c:732 */
typedef enum _anon_18d91e LocalIconvCode;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:140 */
typedef enum _anon_182e53 MpegTSBaseMode;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:102 */
typedef struct _MpegTSPCR MpegTSPCR;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:209 */
typedef struct _anon_182715 MpegTSPacketizerPacket;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:141 */
typedef enum _anon_182920 MpegTSPacketizerPacketReturn;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:176 */
typedef struct _anon_18283a MpegTSPacketizerSection;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:158 */
typedef struct _anon_182610 MpegTSPacketizerStream;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:85 */
typedef struct _anon_18d802 MpegTSPacketizerStreamSubtable;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:169 */
typedef struct _MpegTSParsePad MpegTSParsePad;  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:49 */
typedef struct _anon_19c067 MpegTSParseProgram;  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:55 */
typedef struct MpegTsPadData MpegTsPadData;  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:130 */
typedef struct _anon_86164 MpegTsPesHist;  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:275 */
typedef struct _PERF_COUNTERSET_INSTANCE PERF_COUNTERSET_INSTANCE;  /* ../I2jPipeline/PerfCounters/perflib.h:98 */
typedef enum _anon_19f3f9 PESFieldID;  /* ../I2jGstLib/mpegtsdemux/pesparse.h:51 */
typedef struct _anon_19f4d8 PESHeader;  /* ../I2jGstLib/mpegtsdemux/pesparse.h:106 */
typedef enum _anon_19f2a7 PESHeaderFlags;  /* ../I2jGstLib/mpegtsdemux/pesparse.h:34 */
typedef enum _anon_19f47c PESParsingResult;  /* ../I2jGstLib/mpegtsdemux/pesparse.h:57 */
typedef enum _anon_19f325 PESTrickModeControl;  /* ../I2jGstLib/mpegtsdemux/pesparse.h:44 */
typedef struct _anon_1830a6 PIDLookup;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:417 */
typedef struct TsiiUserFrameStruct * PTsiiUserFrame;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:86 */
typedef enum _anon_1a64a9 PendingPacketState;  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:110 */
typedef struct QueryPerformanceParamsStruct QueryPerformanceParams;  /* ../../../../../../pc/src/common/tsii_ioctl.h:232 */
typedef struct _anon_869b0 StreamData;  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:175 */
typedef struct _TSDemuxStream TSDemuxStream;  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:56 */
typedef struct TSII_VITC_STRUCT TSII_VITC;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:38 */
typedef struct _anon_1a652c TsDemuxProgIter;  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:191 */
typedef struct TsMux TsMux;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:107 */
typedef struct _anon_852c8 TsMuxDpiPids;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:135 */
typedef struct _anon_85203 TsMuxOutBuf;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:115 */
typedef struct TsMuxPacketInfo TsMuxPacketInfo;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:123 */
typedef struct TsMuxProgram TsMuxProgram;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:124 */
typedef struct TsMuxSection TsMuxSection;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:106 */
typedef struct TsMuxStream TsMuxStream;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:125 */
typedef struct TsMuxStreamBuffer TsMuxStreamBuffer;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:91 */
typedef enum TsMuxStreamState TsMuxStreamState;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:90 */
typedef enum TsMuxStreamType TsMuxStreamType;  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:89 */
typedef struct TsiiUserFrameStruct TsiiUserFrame;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:86 */
typedef struct _anon_35ef3 TsiiUserFrameCc;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:46 */
typedef struct _anon_35f54 TsiiUserFrameGpi;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:54 */
typedef struct TsiiUserFrameHeaderStruct TsiiUserFrameHeader;  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:72 */
typedef struct _anon_b362d TwcA52MdCapture;  /* ../I2jGstLib/TwcA52MdCapture.h:27 */
typedef struct TwcA52MetaQueue_s TwcA52MetaQueue;  /* ../I2jGstLib/TwcA52MetaQueue.h:10 */
typedef struct _anon_20fdd TwcA52MetaQueueConsumer;  /* ../I2jGstLib/TwcA52MetaQueue.h:94 */
typedef struct _anon_12b0a TwcA52MetaQueueEntry;  /* ../I2jGstLib/TwcA52MetaQueue.h:21 */
typedef struct TwcA52MetaQueueSrc_s TwcA52MetaQueueSrc;  /* ../I2jGstLib/TwcA52MetaQueue.h:11 */
typedef struct TwcA52b_ebsi_s TwcA52b_bsi_t;  /* ../I2jGstLib/TwcA52b.h:85 */
typedef struct _anon_be945 TwcAc3Enc;  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.h:45 */
typedef struct _anon_bcdfc TwcAc3EncConfig;  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:74 */
typedef struct _anon_bd2a9 TwcAc3EncConfigAcmod;  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:204 */
typedef struct _TwcAudioLevel TwcAudioLevel;  /* ../I2jGstLib/TwcAudioLevel.h:19 */
typedef struct _TwcAudioLevelClass TwcAudioLevelClass;  /* ../I2jGstLib/TwcAudioLevel.h:20 */
typedef struct _GstLiveAdder TwcAudioMixer;  /* ../I2jGstLib/TwcAudioMixer.h:46 */
typedef struct TwcMpegTsMuxClass TwcAudioMixerClass;  /* ../I2jGstLib/TwcAudioMixer.h:47 */
typedef struct _TwcAuxioMixMeta TwcAuxioMixMeta;  /* ../I2jGstLib/TwcAudioMixMeta.h:8 */
typedef struct _anon_5e930 TwcAuxioMixMetaData;  /* ../I2jGstLib/TwcAudioMixMeta.h:16 */
typedef struct _TwcBarAvBin TwcBarAvBin;  /* ../I2jGstLib/TwcBarAvBin.h:22 */
typedef struct _TwcBarAvBinClass TwcBarAvBinClass;  /* ../I2jGstLib/TwcBarAvBin.h:23 */
typedef struct _TwcByteSwap TwcByteSwap;  /* ../I2jGstLib/TwcByteSwap.h:36 */
typedef struct _TwcAudioLevelClass TwcByteSwapClass;  /* ../I2jGstLib/TwcByteSwap.h:41 */
typedef struct _anon_2eec1 TwcCcDebug;  /* ../I2jGstLib/TwcCcDebug.h:14 */
typedef struct TwcCcQueue_s TwcCcQueue;  /* ../I2jGstLib/TwcCcQueue.h:10 */
typedef struct _anon_36c93 TwcCcQueueConsumer;  /* ../I2jGstLib/TwcCcQueue.h:89 */
typedef struct _anon_12530 TwcCcQueueEntry;  /* ../I2jGstLib/TwcCcQueue.h:21 */
typedef struct TwcCcQueueSrc_s TwcCcQueueSrc;  /* ../I2jGstLib/TwcCcQueue.h:11 */
typedef struct _anon_e53ca TwcCirrusExerciser;  /* ../I2jGstLib/TwcCirrusExerciser.h:18 */
typedef struct _anon_cdb19 TwcCirrusMon;  /* ../I2jGstLib/TwcCirrusMon.h:51 */
typedef struct _anon_cdde6 TwcCirrusMonParam;  /* ../I2jGstLib/TwcCirrusMon.c:50 */
typedef struct _anon_cd992 TwcCirrusMonStats;  /* ../I2jGstLib/TwcCirrusMon.h:28 */
typedef struct _TwcCirrusOutMgr TwcCirrusOutMgr;  /* ../I2jGstLib/TwcCirrusOutMgr.h:23 */
typedef struct _anon_47787 TwcCirrusOutMgrAudio;  /* ../I2jGstLib/TwcCirrusOutMgr.h:35 */
typedef struct _TwcCirrusOutMgrClass TwcCirrusOutMgrClass;  /* ../I2jGstLib/TwcCirrusOutMgr.h:24 */
typedef struct _TwcCirrusSink TwcCirrusSink;  /* ../I2jGstLib/TwcCirrusSink.h:35 */
typedef struct _TwcCirrusSinkClass TwcCirrusSinkClass;  /* ../I2jGstLib/TwcCirrusSink.h:36 */
typedef struct _TwcDbyDec TwcDbyDec;  /* ../I2jGstLib/TwcDbyDec.h:22 */
typedef struct _TwcDbyDecClass TwcDbyDecClass;  /* ../I2jGstLib/TwcDbyDec.h:23 */
typedef struct _TwcDbyDecPriv TwcDbyDecPriv;  /* ../I2jGstLib/TwcDbyDec.h:25 */
typedef enum _anon_1b8f79 TwcDecodeBinIn;  /* ../I2jGstLib/TwcDecodeBin.h:22 */
typedef enum _anon_b2a5b TwcDecodeBinInOpt;  /* ../I2jGstLib/TwcDecodeBin.h:42 */
typedef enum _anon_a301b TwcDecodeBinPt;  /* ../I2jGstLib/TwcDecodeBin.h:63 */
typedef struct _anon_3618e TwcDpiHeader;  /* ../I2jGstLib/TwcDpiScte35.h:14 */
typedef struct _anon_36517 TwcDpiScte35SpliceInfo;  /* ../I2jGstLib/TwcDpiScte35.h:90 */
typedef struct TwcEmAudioMgr_s TwcEmAudioMgr;  /* ../I2jGstLib/TwcEmAudioMgr.h:7 */
typedef enum _anon_1b2307 TwcEmAudioMgrSrc;  /* ../I2jGstLib/TwcEmAudioMgr.h:20 */
typedef struct _TwcEncoderOutMgr TwcEncoderOutMgr;  /* ../I2jGstLib/TwcEncoderOutMgr.h:24 */
typedef struct _TwcCirrusOutMgrClass TwcEncoderOutMgrClass;  /* ../I2jGstLib/TwcEncoderOutMgr.h:25 */
typedef enum _anon_1b84fa TwcEncoderOutMgrDest;  /* ../I2jGstLib/TwcEncoderOutMgr.h:41 */
typedef struct _TwcEsDecodeBin TwcEsDecodeBin;  /* ../I2jGstLib/TwcEsDecodeBin.h:29 */
typedef struct _TwcEsDecodeBinClass TwcEsDecodeBinClass;  /* ../I2jGstLib/TwcEsDecodeBin.h:30 */
typedef enum _anon_162125 TwcEsDecodeBinStatsIx;  /* ../I2jGstLib/TwcEsDecodeBin.h:135 */
typedef struct _TwcEss TwcEss;  /* ../I2jGstLib/TwcEss.h:26 */
typedef struct _TwcEssClass TwcEssClass;  /* ../I2jGstLib/TwcEss.h:27 */
typedef enum _anon_21317 TwcEssPadId;  /* ../I2jGstLib/TwcEss.h:39 */
typedef enum _anon_a7db4 TwcEvtFwd;  /* ../I2jGstLib/TwcInputSelector.c:235 */
typedef struct _TwcFileDecodeBin TwcFileDecodeBin;  /* ../I2jGstLib/TwcFileDecodeBin.h:25 */
typedef struct _TwcFileDecodeBinClass TwcFileDecodeBinClass;  /* ../I2jGstLib/TwcFileDecodeBin.h:26 */
typedef enum _anon_17388f TwcFileDecodeBinStatsIx;  /* ../I2jGstLib/TwcFileDecodeBin.h:118 */
typedef struct _TwcFilmMode TwcFilmMode;  /* ../I2jGstLib/TwcFilmMode.h:23 */
typedef struct TwcMpegTsMuxClass TwcFilmModeClass;  /* ../I2jGstLib/TwcFilmMode.h:24 */
typedef struct _anon_29c4b TwcFilmModeTraceData;  /* ../I2jGstLib/TwcFilmMode.h:38 */
typedef struct _TwcFrameMux TwcFrameMux;  /* ../I2jGstLib/TwcFrameMux.h:26 */
typedef struct _anon_3707a TwcFrameMuxAudioSection;  /* ../I2jGstLib/TwcFrameMux.h:45 */
typedef struct TwcMpegTsMuxClass TwcFrameMuxClass;  /* ../I2jGstLib/TwcFrameMux.h:27 */
typedef struct _TwcFrameMuxPadData TwcFrameMuxPadData;  /* ../I2jGstLib/TwcFrameMux.h:28 */
typedef enum _anon_37256 TwcFrameMuxSt;  /* ../I2jGstLib/TwcFrameMux.h:78 */
typedef struct _anon_36950 TwcFrameTestData;  /* ../I2jGstLib/TwcFrameTestData.h:40 */
typedef enum _anon_368ab TwcFrameTestDataGen;  /* ../I2jGstLib/TwcFrameTestData.h:29 */
typedef struct _TwcGfxDemux TwcGfxDemux;  /* ../I2jGstLib/TwcGfxDemux.h:23 */
typedef struct TwcMpegTsMuxClass TwcGfxDemuxClass;  /* ../I2jGstLib/TwcGfxDemux.h:24 */
typedef struct _TwcGfxSrc TwcGfxSrc;  /* ../I2jGstLib/TwcGfxSrc.h:21 */
typedef struct _TwcGfxSrcClass TwcGfxSrcClass;  /* ../I2jGstLib/TwcGfxSrc.h:22 */
typedef struct _anon_f9627 TwcGstDbyCopyEnt;  /* ../I2jGstLib/TwcDbyDec.c:1148 */
typedef struct _GstTSDemux TwcGstTSDemux;  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:53 */
typedef struct _GstTSDemuxClass TwcGstTSDemuxClass;  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:54 */
typedef struct _anon_5db TwcGstThreadInfo;  /* ../I2jGstLib/TwcGstThreadInfo.h:26 */
typedef struct _anon_6da TwcGstThreadMgr;  /* ../I2jGstLib/TwcGstThreadInfo.h:60 */
typedef struct _anon_695 TwcGstThreadPriOverride;  /* ../I2jGstLib/TwcGstThreadInfo.h:52 */
typedef struct _anon_e2e78 TwcGstUtilPropFileReader;  /* ../I2jGstLib/TwcGstUtil.h:31 */
typedef struct _anon_a24a2 TwcH264Sei;  /* ../I2jGstLib/TwcH264Sei.h:47 */
typedef struct _TwcHdSdOutMgr TwcHdSdOutMgr;  /* ../I2jGstLib/TwcHdSdOutMgr.h:23 */
typedef enum _anon_11fd31 TwcHdSdOutMgrChan;  /* ../I2jGstLib/TwcHdSdOutMgr.h:32 */
typedef struct _TwcCirrusOutMgrClass TwcHdSdOutMgrClass;  /* ../I2jGstLib/TwcHdSdOutMgr.h:24 */
typedef enum _anon_11fd96 TwcHdSdOutMgrOpts;  /* ../I2jGstLib/TwcHdSdOutMgr.h:41 */
typedef enum _anon_11fe19 TwcHdSdOutMgrZoomState;  /* ../I2jGstLib/TwcHdSdOutMgr.h:50 */
typedef struct _GstInputSelector TwcInputSelector;  /* ../I2jGstLib/TwcInputSelector.h:45 */
typedef struct _GstInputSelectorClass TwcInputSelectorClass;  /* ../I2jGstLib/TwcInputSelector.h:46 */
typedef struct _anon_5012a TwcLeakCheck;  /* ../I2jGstLib/TwcLeakCheck.h:38 */
typedef struct _anon_500c9 TwcLeakCheckEntry;  /* ../I2jGstLib/TwcLeakCheck.h:16 */
typedef struct _anon_9a08 TwcLocalMutex;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:100 */
typedef struct _TwcLocalOutMgr TwcLocalOutMgr;  /* ../I2jGstLib/TwcLocalOutMgr.h:23 */
typedef enum _anon_1755a TwcLocalOutMgrAudOutType;  /* ../I2jGstLib/TwcLocalOutMgr.h:46 */
typedef struct _TwcLocalOutMgrClass TwcLocalOutMgrClass;  /* ../I2jGstLib/TwcLocalOutMgr.h:24 */
typedef enum _anon_17477 TwcLocalOutMgrVidOutType;  /* ../I2jGstLib/TwcLocalOutMgr.h:35 */
typedef struct TwcLog_s TwcLog;  /* ../I2jGstLib/TwcLog.h:8 */
typedef struct _anon_656bd TwcLogStdIo;  /* ../I2jGstLib/TwcLog.h:24 */
typedef struct _MpegTSBase TwcMpegTSDemuxBase;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:58 */
typedef struct _MpegTSBaseClass TwcMpegTSDemuxBaseClass;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:59 */
typedef struct _MpegTSBaseProgram TwcMpegTSDemuxBaseProgram;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:61 */
typedef struct _MpegTSBaseStream TwcMpegTSDemuxBaseStream;  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:60 */
typedef struct _MpegTSPacketizer2 TwcMpegTSDemuxPacketizer2;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:62 */
typedef struct _MpegTSPacketizer2Class TwcMpegTSDemuxPacketizer2Class;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:63 */
typedef struct TsMuxStreamBuffer TwcMpegTSDemuxPacketizerPrivate;  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:64 */
typedef struct _MpegTSParse2 TwcMpegTSDemuxParse2;  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.h:48 */
typedef struct _GstTSDemuxClass TwcMpegTSDemuxParse2Class;  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.h:49 */
typedef struct TwcMpegTsMux TwcMpegTsMux;  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:128 */
typedef struct TwcMpegTsMuxClass TwcMpegTsMuxClass;  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:129 */
typedef struct _anon_2eefb TwcMpegUserData;  /* ../I2jGstLib/TwcMpegUserData.h:44 */
typedef struct _TwcMultiOutMgr TwcMultiOutMgr;  /* ../I2jGstLib/TwcMultiOutMgr.h:23 */
typedef struct _TwcCirrusOutMgrClass TwcMultiOutMgrClass;  /* ../I2jGstLib/TwcMultiOutMgr.h:24 */
typedef struct TsMuxStreamBuffer TwcNetIf;  /* ../I2jGstLib/TwcNetIf.h:14 */
typedef struct TwcNetIfs_s TwcNetIfs;  /* ../I2jGstLib/TwcNetIf.h:11 */
typedef enum _anon_ef254 TwcNielsenEnc_SampFmt;  /* ../TwcNielsenApi/TwcNielsenApi.h:37 */
typedef struct _TwcNielsenEncoder TwcNielsenEncoder;  /* ../I2jGstLib/TwcNielsenEncoder.h:23 */
typedef struct TwcMpegTsMuxClass TwcNielsenEncoderClass;  /* ../I2jGstLib/TwcNielsenEncoder.h:24 */
typedef struct _TwcNullOutMgr TwcNullOutMgr;  /* ../I2jGstLib/TwcNullOutMgr.h:23 */
typedef struct _TwcCirrusOutMgrClass TwcNullOutMgrClass;  /* ../I2jGstLib/TwcNullOutMgr.h:24 */
typedef struct _TwcEss TwcOutMgr;  /* ../I2jGstLib/TwcOutMgr.h:26 */
typedef struct _TwcOutMgrClass TwcOutMgrClass;  /* ../I2jGstLib/TwcOutMgr.h:27 */
typedef enum _anon_12c86 TwcOutMgrPadId;  /* ../I2jGstLib/TwcOutMgr.h:38 */
typedef struct _anon_4ee5 TwcPadMonitor;  /* ../I2jGstLib/TwcPadMonitor.h:35 */
typedef struct _anon_4fc1 TwcPadMonitorMgr;  /* ../I2jGstLib/TwcPadMonitor.h:58 */
typedef struct _anon_4a627 TwcPcr;  /* ../I2jGstLib/TwcPcr.h:33 */
typedef struct _anon_b486e TwcPrcMgr;  /* ../I2jGstLib/prc/TwcPrcMgr.h:108 */
typedef enum _anon_b4791 TwcPrcMgrState;  /* ../I2jGstLib/prc/TwcPrcMgr.h:64 */
typedef struct _anon_b4060 TwcPrcPlPort;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:28 */
typedef struct TwcPrcPlayer_s TwcPrcPlayer;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:15 */
typedef struct _anon_b4288 TwcPrcPlayerStream;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:91 */
typedef enum _anon_b41ba TwcPrcPlayer_State;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:68 */
typedef struct TwcPrcSchedItem_ TwcPrcSchedItem;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:16 */
typedef struct _anon_b40cd TwcPrcSettings;  /* ../I2jGstLib/prc/TwcPrcPlayer.h:50 */
typedef struct _anon_2ec16 TwcPtsAndVitc;  /* ../I2jGstLib/TwcMpeg.h:43 */
typedef struct _GstQueue TwcQueue;  /* ../I2jGstLib/TwcQueue.h:51 */
typedef struct _GstQueueClass TwcQueueClass;  /* ../I2jGstLib/TwcQueue.h:54 */
typedef struct _GstSelectorPad TwcSelectorPad;  /* ../I2jGstLib/TwcInputSelector.c:166 */
typedef struct _GstSelectorPadClass TwcSelectorPadClass;  /* ../I2jGstLib/TwcInputSelector.c:167 */
typedef struct _anon_80c2 TwcShmEvent;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:119 */
typedef struct _anon_80fe TwcShmMemory;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:148 */
typedef struct _anon_8062 TwcShmMutex;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:77 */
typedef struct TwcShmPipeClient_s TwcShmPipeClient;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:273 */
typedef struct TwcShmPipeServer_s TwcShmPipeServer;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:185 */
typedef struct TwcShmPipeServerRemote_s TwcShmPipeServerRemote;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:184 */
typedef struct _anon_800b TwcShmQueueCcb;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:39 */
typedef struct _anon_7f41 TwcShmQueueMcb;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:31 */
typedef struct _anon_e0a2 TwcShmRpcActiveRqMgr;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:233 */
typedef enum _anon_daf1 TwcShmRpcFilePlayerEnc;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:94 */
typedef enum _anon_db76 TwcShmRpcFilePlayerFlags;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:102 */
typedef enum _anon_da4f TwcShmRpcFilePlayerFmt;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:87 */
typedef struct TwcShmRpcLe_s TwcShmRpcLe;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:174 */
typedef struct _anon_dc1c TwcShmRpcPlayFileRqInfo;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:120 */
typedef union _anon_df4a TwcShmRpcRq;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:169 */
typedef struct _anon_d90f TwcShmRpcRqBase;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:46 */
typedef struct TwcShmRpcRqLe_s TwcShmRpcRqLe;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:188 */
typedef enum _anon_dced TwcShmRpcSwitchProgramFlags;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:135 */
typedef enum _anon_ddcc TwcShmRpcSwitchProgramRc;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:145 */
typedef struct _anon_deba TwcShmRpcSwitchProgramRqInfo;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:157 */
typedef struct _anon_d96a TwcShmRpcTimerRqInfo;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:67 */
typedef struct _anon_da03 TwcShmRpcTimerRqInfoExt;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:74 */
typedef struct _anon_e04f TwcShmRqPool;  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:206 */
typedef struct _TwcStarDataBin TwcStarDataBin;  /* ../I2jGstLib/TwcStarDataBin.h:24 */
typedef struct _TwcStarDataBinClass TwcStarDataBinClass;  /* ../I2jGstLib/TwcStarDataBin.h:25 */
typedef enum _anon_e911b TwcStarDataBinInOpt;  /* ../I2jGstLib/TwcStarDataBin.h:33 */
typedef struct _anon_e9156 TwcStarDataBinStarDataPid;  /* ../I2jGstLib/TwcStarDataBin.h:50 */
typedef enum _anon_e91d6 TwcStarDataBinStatsIx;  /* ../I2jGstLib/TwcStarDataBin.h:126 */
typedef struct _TwcStreamClock TwcStreamClock;  /* ../I2jGstLib/TwcStreamClock.h:22 */
typedef struct _TwcStreamClockClass TwcStreamClockClass;  /* ../I2jGstLib/TwcStreamClock.h:23 */
typedef struct TsMuxStreamBuffer TwcStreamClockPrivate;  /* ../I2jGstLib/TwcStreamClock.h:24 */
typedef struct _anon_4e5b3 TwcTelnet;  /* ../I2jGstLib/TwcTelnet.h:29 */
typedef struct _anon_daafc TwcTsCcChecker;  /* ../I2jGstLib/TwcTsCcChecker.h:16 */
typedef struct _TwcTsDecodeBin TwcTsDecodeBin;  /* ../I2jGstLib/TwcTsDecodeBin.h:26 */
typedef struct _TwcTsDecodeBinClass TwcTsDecodeBinClass;  /* ../I2jGstLib/TwcTsDecodeBin.h:27 */
typedef enum _anon_16967b TwcTsDecodeBinStatsIx;  /* ../I2jGstLib/TwcTsDecodeBin.h:135 */
typedef struct _TwcTsEsSrc TwcTsEsSrc;  /* ../I2jGstLib/TwcTsEsSrc.h:25 */
typedef union _anon_15bb2c TwcTsEsSrcCbp;  /* ../I2jGstLib/TwcTsEsSrc.h:60 */
typedef struct _TwcTsEsSrcClass TwcTsEsSrcClass;  /* ../I2jGstLib/TwcTsEsSrc.h:26 */
typedef struct _anon_e9156 TwcTsEsSrcStarDataPid;  /* ../I2jGstLib/TwcTsEsSrc.h:70 */
typedef enum _anon_15bc0f TwcTsEsSrcStatsIx;  /* ../I2jGstLib/TwcTsEsSrc.h:159 */
typedef struct _anon_da81d TwcTsMpeFilter;  /* ../I2jGstLib/TwcTsMpe.h:18 */
typedef struct _anon_daaa3 TwcTsMpePcapTx;  /* ../I2jGstLib/TwcTsMpe.h:134 */
typedef struct _anon_daa17 TwcTsMpeTx;  /* ../I2jGstLib/TwcTsMpe.h:93 */
typedef struct _anon_e01df TwcTsMpeTxDestStats;  /* ../I2jGstLib/TwcTsMpe.h:123 */
typedef struct _anon_e044f TwcTsMpeTx_Se;  /* ../I2jGstLib/TwcTsMpe.c:524 */
typedef struct _anon_da884 TwcTsMpeUdp;  /* ../I2jGstLib/TwcTsMpe.h:55 */
typedef struct _anon_e03c0 TwcTsMpe_Hdrs;  /* ../I2jGstLib/TwcTsMpe.c:109 */
typedef struct _anon_70b2 TwcTsMpe_IpHdr;  /* ../I2jGstLib/TwcTsMpe.c:85 */
typedef struct _anon_e05cb TwcTsMpe_PcapHdr;  /* ../I2jGstLib/TwcTsMpe.c:685 */
typedef struct _anon_7193 TwcTsMpe_UdpHdr;  /* ../I2jGstLib/TwcTsMpe.c:96 */
typedef struct _TwcTsMuxEss TwcTsMuxEss;  /* ../I2jGstLib/TwcTsMuxEss.h:23 */
typedef struct _TwcTsMuxEssClass TwcTsMuxEssClass;  /* ../I2jGstLib/TwcTsMuxEss.h:24 */
typedef enum _anon_12a846 TwcTsMuxEssDest;  /* ../I2jGstLib/TwcTsMuxEss.h:39 */
typedef struct _TwcTsPgmMgr TwcTsPgmMgr;  /* ../I2jGstLib/TwcTsPgmMgr.h:26 */
typedef struct _TwcTsPgmMgrClass TwcTsPgmMgrClass;  /* ../I2jGstLib/TwcTsPgmMgr.h:27 */
typedef struct _anon_17a5d0 TwcTsPgmMgrPgm;  /* ../I2jGstLib/TwcTsPgmMgr.h:68 */
typedef struct _anon_17a55b TwcTsPgmMgrPgmPrms;  /* ../I2jGstLib/TwcTsPgmMgr.h:41 */
typedef enum _anon_17a804 TwcTsPgmMgrRc;  /* ../I2jGstLib/TwcTsPgmMgr.h:172 */
typedef enum _anon_17a773 TwcTsPgmMgrSs;  /* ../I2jGstLib/TwcTsPgmMgr.h:100 */
typedef enum _anon_17a860 TwcTsPgmMgrStatsIx;  /* ../I2jGstLib/TwcTsPgmMgr.h:185 */
typedef struct TwcTsPgmMgrTs_s TwcTsPgmMgrTs;  /* ../I2jGstLib/TwcTsPgmMgr.h:29 */
typedef struct _anon_17a739 TwcTsPgmMgrTsPrms;  /* ../I2jGstLib/TwcTsPgmMgr.h:76 */
typedef struct _anon_dae88 TwcTsPhDemux;  /* ../I2jGstLib/TwcTsSrc.h:56 */
typedef struct TwcTsPhMpeUdp_s TwcTsPhMpeUdp;  /* ../I2jGstLib/TwcTsSrc.h:59 */
typedef struct _TwcTsSrc TwcTsSrc;  /* ../I2jGstLib/TwcTsSrc.h:25 */
typedef struct _TwcGfxSrcClass TwcTsSrcClass;  /* ../I2jGstLib/TwcTsSrc.h:26 */
typedef enum _anon_dafe7 TwcTsSrcStatsIx;  /* ../I2jGstLib/TwcTsSrc.h:166 */
typedef struct _anon_6ea6 TwcTsToUdp;  /* ../I2jGstLib/TwcTsToUdp.h:45 */
typedef struct _anon_71fa TwcTsToUdp_Hdrs;  /* ../I2jGstLib/TwcTsToUdp.c:108 */
typedef struct _anon_70b2 TwcTsToUdp_IpHdr;  /* ../I2jGstLib/TwcTsToUdp.c:84 */
typedef struct _anon_7193 TwcTsToUdp_UdpHdr;  /* ../I2jGstLib/TwcTsToUdp.c:95 */
typedef struct _TwcUDPSink TwcUDPSink;  /* ../I2jGstLib/TwcUDPSink.h:25 */
typedef struct _TwcUDPSinkClass TwcUDPSinkClass;  /* ../I2jGstLib/TwcUDPSink.h:26 */
typedef struct _TwcVideoAyuvToNv12 TwcVideoAyuvToNv12;  /* ../I2jGstLib/TwcVideoAyuvToNv12.h:18 */
typedef struct _TwcVideoAyuvToNv12Class TwcVideoAyuvToNv12Class;  /* ../I2jGstLib/TwcVideoAyuvToNv12.h:19 */
typedef struct _TwcVideoConvert TwcVideoConvert;  /* ../I2jGstLib/TwcVideoConvert.h:18 */
typedef struct _TwcVideoAyuvToNv12Class TwcVideoConvertClass;  /* ../I2jGstLib/TwcVideoConvert.h:19 */
typedef struct _GstVideoMixer2 TwcVideoMixer;  /* ../I2jGstLib/TwcVideoMixer.h:48 */
typedef struct TwcMpegTsMuxClass TwcVideoMixerClass;  /* ../I2jGstLib/TwcVideoMixer.h:49 */
typedef struct _GstVideoMixer2Pad TwcVideoMixerPad;  /* ../I2jGstLib/TwcVideoMixerPad.h:46 */
typedef struct _GstVideoMixer2PadClass TwcVideoMixerPadClass;  /* ../I2jGstLib/TwcVideoMixerPad.h:47 */
typedef enum _anon_5730f TwcVizGstAudFmt;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:32 */
typedef struct _TwcVizGstClient TwcVizGstClient;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:125 */
typedef enum _anon_82c8 TwcVizGstClientRole;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:110 */
typedef struct _anon_573b2 TwcVizGstFrameHeader;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:50 */
typedef struct _anon_819a TwcVizGstShm;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:99 */
typedef struct _anon_8149 TwcVizGstTimestamp;  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:18 */
typedef struct UpdatePcrParamsStruct UpdatePcrParams;  /* ../../../../../../pc/src/common/tsii_ioctl.h:287 */
typedef struct _anon_1233f VBIData_t;  /* ../I2jGstLib/TwcMpeg.h:33 */
typedef unsigned int VITCData_t;  /* ../I2jGstLib/TwcMpeg.h:9 */
typedef struct VideoGetParamsStruct VideoGetParams;  /* ../../../../../../pc/src/common/tsii_ioctl.h:113 */
typedef struct _bitstate_s _bitstate_t;  /* ../I2jGstLib/TwcA52b.c:61 */
typedef struct a53_TWCVITC_s a53_TWCVITC_t;  /* ../I2jGstLib/TwcMpeg.c:152 */
typedef struct _anon_a272e gst_h264_parse_hook_prms;  /* ../I2jGstLib/TwcH264Sei.c:34 */
typedef long long int int64_t;  /* ../../../../I2JR_libtsii/TwcShm/inttypes.h:12 */
typedef struct pcap_hdr_s pcap_hdr_t;  /* ../I2jGstLib/TwcTsMpe.c:627 */
typedef struct pcaprec_hdr_s pcaprec_hdr_t;  /* ../I2jGstLib/TwcTsMpe.c:635 */
typedef struct _anon_6a904 scte35_break_duration;  /* ../I2jGstLib/TwcDpiScte35.c:211 */
typedef struct _anon_6a4b7 scte35_splice_info_section_hdr;  /* ../I2jGstLib/TwcDpiScte35.c:74 */
typedef struct _anon_6a6f8 scte35_splice_info_section_trailer;  /* ../I2jGstLib/TwcDpiScte35.c:81 */
typedef struct _anon_6a77d scte35_splice_insert_hdr;  /* ../I2jGstLib/TwcDpiScte35.c:164 */
typedef struct _anon_6a837 scte35_splice_insert_trailer;  /* ../I2jGstLib/TwcDpiScte35.c:171 */
typedef struct _anon_6a88e scte35_splice_time;  /* ../I2jGstLib/TwcDpiScte35.c:193 */
typedef unsigned int uint32_t;  /* ../../../../I2JR_libtsii/TwcShm/inttypes.h:6 */
typedef unsigned char uint8_t;  /* ../../../../I2JR_libtsii/TwcShm/inttypes.h:4 */
enum _anon_a2583 {  /* ../I2jGstLib/TwcH264Sei.c:10 */
    GST_H264_SEI_PIC_STRUCT_FRAME = 0,
    GST_H264_SEI_PIC_STRUCT_TOP_FIELD = 1,
    GST_H264_SEI_PIC_STRUCT_BOTTOM_FIELD = 2,
    GST_H264_SEI_PIC_STRUCT_TOP_BOTTOM = 3,
    GST_H264_SEI_PIC_STRUCT_BOTTOM_TOP = 4,
    GST_H264_SEI_PIC_STRUCT_TOP_BOTTOM_TOP = 5,
    GST_H264_SEI_PIC_STRUCT_BOTTOM_TOP_BOTTOM = 6,
    GST_H264_SEI_PIC_STRUCT_FRAME_DOUBLING = 7,
    GST_H264_SEI_PIC_STRUCT_FRAME_TRIPLING = 8,
};
typedef enum _anon_a2583 _anon_a2583;
enum _anon_14455d {  /* ../I2jGstLib/TwcGstPlugIns.h:10 */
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
};
typedef enum _anon_14455d _anon_14455d;
enum _anon_4e6d {  /* ../I2jGstLib/TwcPadMonitor.h:12 */
    TwcPadMonitorFlags_LogTimes = 1,
    TwcPadMonitorFlags_NoLogJump = 2,
    TwcPadMonitorFlags_PtsAdj = 4,
    TwcPadMonitorFlags_ = 5,
};
typedef enum _anon_4e6d _anon_4e6d;
enum _anon_1b8f79 {  /* ../I2jGstLib/TwcDecodeBin.h:12 */
    TwcDecodeBinIn_Decode = 16,
    TwcDecodeBinIn_File = 16,
    TwcDecodeBinIn_Udp = 17,
    TwcDecodeBinIn_Bars = 2,
    TwcDecodeBinIn_Yuv = 3,
    TwcDecodeBinIn_None = 4,
    TwcDecodeBinIn_ = 5,
};
typedef enum _anon_1b8f79 TwcDecodeBinIn;
enum _anon_1b2307 {  /* ../I2jGstLib/TwcEmAudioMgr.h:13 */
    TwcEmAudioMgrSrc_DownMix = 0,
    TwcEmAudioMgrSrc_EM = 1,
    TwcEmAudioMgrSrc_Tone = 2,
    TwcEmAudioMgrSrc_Auto = 3,
    TwcEmAudioMgrSrc_ = 4,
};
typedef enum _anon_1b2307 TwcEmAudioMgrSrc;
enum _anon_102f7b {  /* ../I2jGstLib/TwcByteSwap.c:16 */
    PROP_0 = 0,
    PROP_SWAP_OPT = 1,
    PROP_AUTO_PATTERN = 2,
};
typedef enum _anon_102f7b _anon_102f7b;
enum _anon_1c7565 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:19 */
    TwcShmRpcFc_Null = 0,
    TwcShmRpcFc_Echo = 1,
    TwcShmRpcFc_Timer = 2,
    TwcShmRpcFc_PlayFile = 3,
    TwcShmRpcFc_SwitchProgram = 4,
    TwcShmRpcFc_ = 5,
};
typedef enum _anon_1c7565 _anon_1c7565;
enum _anon_1b75b1 {  /* ../I2jPipeline/I2jStats.h:20 */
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
};
typedef enum _anon_1b75b1 _anon_1b75b1;
enum _anon_361d9 {  /* ../I2jGstLib/TwcDpiScte35.h:21 */
    TwcDpiScte35SpliceCmd_splice_null = 0,
    TwcDpiScte35SpliceCmd_splice_schedule = 4,
    TwcDpiScte35SpliceCmd_splice_insert = 5,
    TwcDpiScte35SpliceCmd_time_signal = 6,
    TwcDpiScte35SpliceCmd_bandwidth_resv = 7,
    TwcDpiScte35SpliceCmd_private_cmd = 255,
};
typedef enum _anon_361d9 _anon_361d9;
enum _anon_b46b1 {  /* ../I2jGstLib/prc/TwcPrcMgr.h:21 */
    TwcPrcSchedItem_State_Load = 1,
    TwcPrcSchedItem_State_Play = 2,
    TwcPrcSchedItem_State_WaitStart = 4,
    TwcPrcSchedItem_State_Started = 8,
    TwcPrcSchedItem_State_Stopping = 16,
    TwcPrcSchedItem_State_LoadPlay = 3,
    TwcPrcSchedItem_State_ = 4,
};
typedef enum _anon_b46b1 _anon_b46b1;
enum _anon_368ab {  /* ../I2jGstLib/TwcFrameTestData.h:22 */
    TwcFrameTestDataGen_Cc = 1,
    TwcFrameTestDataGen_Vitc = 2,
    TwcFrameTestDataGen_Gpi = 4,
    TwcFrameTestDataGen_All = 255,
    TwcFrameTestDataGen_ = 256,
};
typedef enum _anon_368ab TwcFrameTestDataGen;
enum _anon_102e5c {  /* ../I2jGstLib/TwcByteSwap.h:22 */
    TwcByteSwapOpt_none = 0,
    TwcByteSwapOpt_man2 = 1,
    TwcByteSwapOpt_man4 = 2,
    TwcByteSwapOpt_auto2 = 3,
    TwcByteSwapOpt_auto4 = 4,
};
typedef enum _anon_102e5c _anon_102e5c;
enum _anon_5730f {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:24 */
    TwcVizGstAudFmt_22 = 0,
    TwcVizGstAudFmt_62_lr = 1,
    TwcVizGstAudFmt_62_dmx = 2,
    TwcVizGstAudFmt_66 = 3,
    TwcVizGstAudFmt_26 = 4,
    TwcVizGstAudFmt_ = 5,
};
typedef enum _anon_5730f TwcVizGstAudFmt;
enum _anon_10a59c {  /* ../I2jGstLib/TwcVideoConvert.h:25 */
    TwcVideoFilterChromaType_SD = 0,
    TwcVideoFilterChromaType_HD = 1,
    TwcVideoFilterChromaType_ = 2,
};
typedef enum _anon_10a59c _anon_10a59c;
enum _anon_b9400 {  /* ../I2jGstLib/TwcDecodeBin.h:26 */
    TwcDecodeBinUse_BcstUdp = 0,
    TwcDecodeBinUse_BcstFile = 1,
    TwcDecodeBinUse_Prc = 2,
    TwcDecodeBinUse_Mosaic = 3,
    TwcDecodeBinUse_ = 4,
};
typedef enum _anon_b9400 _anon_b9400;
enum _anon_11fd31 {  /* ../I2jGstLib/TwcHdSdOutMgr.h:27 */
    TwcHdSdOutMgrChan_Hd = 0,
    TwcHdSdOutMgrChan_Sd = 1,
    TwcHdSdOutMgrChan_ = 2,
};
typedef enum _anon_11fd31 TwcHdSdOutMgrChan;
enum _anon_5e88e {  /* ../I2jGstLib/TwcGfxDemux.h:28 */
    TwcGfxDemuxOpt_VitcHole = 1,
    TwcGfxDemuxOpt_VizHole = 2,
    TwcGfxDemuxOpt_ = 3,
};
typedef enum _anon_5e88e _anon_5e88e;
enum _anon_17477 {  /* ../I2jGstLib/TwcLocalOutMgr.h:29 */
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_AUTO = 0,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_FILE = 1,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_FAKE = 2,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_D3D = 3,
    TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_N = 4,
};
typedef enum _anon_17477 TwcLocalOutMgrVidOutType;
enum _anon_19f2a7 {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:29 */
    PES_FLAG_PRIORITY = 8,
    PES_FLAG_DATA_ALIGNMENT = 4,
    PES_FLAG_COPYRIGHT = 2,
    PES_FLAG_ORIGINAL_OR_COPY = 1,
};
typedef enum _anon_19f2a7 PESHeaderFlags;
enum _anon_e911b {  /* ../I2jGstLib/TwcStarDataBin.h:30 */
    TwcStarDataBinInOpt_ = 0,
};
typedef enum _anon_e911b TwcStarDataBinInOpt;
enum _anon_1c75ea {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:31 */
    TwcShmRpcMsgType_Rqst = 0,
    TwcShmRpcMsgType_Resp = 1,
    TwcShmRpcMsgType_Notify = 2,
    TwcShmRpcMsgType_ = 3,
};
typedef enum _anon_1c75ea _anon_1c75ea;
enum _anon_12c86 {  /* ../I2jGstLib/TwcOutMgr.h:32 */
    TWC_OUT_MGR_PAD_ID_VID = 0,
    TWC_OUT_MGR_PAD_ID_AUD = 1,
    TWC_OUT_MGR_PAD_ID_DPI = 2,
    TWC_OUT_MGR_PAD_ID_AUD_EM = 3,
    TWC_OUT_MGR_PAD_ID_N = 4,
};
typedef enum _anon_12c86 TwcOutMgrPadId;
enum _anon_21317 {  /* ../I2jGstLib/TwcEss.h:32 */
    TWC_ESS_PAD_ID_VID = 0,
    TWC_ESS_PAD_ID_AUD = 1,
    TWC_ESS_PAD_ID_DPI = 2,
    TWC_ESS_PAD_ID_AUD_EM = 3,
    TWC_ESS_PAD_ID_AUD_EM_DUPE = 4,
    TWC_ESS_PAD_ID_N = 5,
};
typedef enum _anon_21317 TwcEssPadId;
enum _anon_65774 {  /* ../I2jGstLib/TwcLog.h:32 */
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
};
typedef enum _anon_65774 _anon_65774;
enum _anon_12a846 {  /* ../I2jGstLib/TwcTsMuxEss.h:32 */
    TwcTsMuxEssDest_Udp = 0,
    TwcTsMuxEssDest_Rtp = 1,
    TwcTsMuxEssDest_File = 2,
    TwcTsMuxEssDest_EsFile = 3,
    TwcTsMuxEssDest_ = 4,
};
typedef enum _anon_12a846 TwcTsMuxEssDest;
enum _anon_15ba24 {  /* ../I2jGstLib/TwcTsEsSrc.h:32 */
    TwcTsEsSrcCbe_PadAdded = 0,
    TwcTsEsSrcCbe_PadRemoved = 1,
    TwcTsEsSrcCbe_ = 2,
};
typedef enum _anon_15ba24 _anon_15ba24;
enum _anon_ef254 {  /* ../TwcNielsenApi/TwcNielsenApi.h:33 */
    TwcNielsenEnc_SampFmt_16 = 2,
    TwcNielsenEnc_SampFmt_32 = 4,
    TwcNielsenEnc_SampFmt_ = 5,
};
typedef enum _anon_ef254 TwcNielsenEnc_SampFmt;
enum _anon_1b84fa {  /* ../I2jGstLib/TwcEncoderOutMgr.h:33 */
    TwcEncoderOutMgrDest_Udp = 0,
    TwcEncoderOutMgrDest_Rtp = 1,
    TwcEncoderOutMgrDest_File = 2,
    TwcEncoderOutMgrDest_EsFile = 3,
    TwcEncoderOutMgrDest_Ess = 4,
    TwcEncoderOutMgrDest_ = 5,
};
typedef enum _anon_1b84fa TwcEncoderOutMgrDest;
enum _anon_c49dc {  /* ./../DolbyEncSdk/include/enc_api_params.h:33 */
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
};
typedef enum _anon_c49dc _anon_c49dc;
enum _anon_11fd96 {  /* ../I2jGstLib/TwcHdSdOutMgr.h:35 */
    TwcHdSdOutMgrOpt_Cc = 1,
    TwcHdSdOutMgrOpt_QsScale = 2,
    TwcHdSdOutMgrOpt_QsSw = 4,
    TwcHdSdOutMgrOpt_None = 0,
};
typedef enum _anon_11fd96 TwcHdSdOutMgrOpts;
enum _anon_b2a5b {  /* ../I2jGstLib/TwcDecodeBin.h:36 */
    TwcDecodeBinInOpt_UseTsSrc = 1,
    TwcDecodeBinInOpt_UseDolbyAc3 = 2,
    TwcDecodeBinInOpt_FillGaps = 4,
    TwcDecodeBinInOpt_ = 5,
};
typedef enum _anon_b2a5b TwcDecodeBinInOpt;
enum _anon_19f325 {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:36 */
    PES_TRICK_MODE_FAST_FORWARD = 0,
    PES_TRICK_MODE_SLOW_MOTION = 1,
    PES_TRICK_MODE_FREEZE_FRAME = 16,
    PES_TRICK_MODE_FAST_REVERSE = 17,
    PES_TRICK_MODE_SLOW_REVERSE = 256,
    PES_TRICK_MODE_INVALID = 4095,
};
typedef enum _anon_19f325 PESTrickModeControl;
enum _anon_477e8 {  /* ../I2jGstLib/TwcCirrusOutMgr.h:38 */
    TwcCirrusOutMgrAudio_Primary = 0,
    TwcCirrusOutMgrAudio_EM = 1,
    TwcCirrusOutMgrAudio_N = 2,
};
typedef enum _anon_477e8 _anon_477e8;
enum _anon_1755a {  /* ../I2jGstLib/TwcLocalOutMgr.h:40 */
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_NONE = 0,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_WAVEFORM = 1,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_AUTO = 2,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_FAKE = 3,
    TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_N = 4,
};
typedef enum _anon_1755a TwcLocalOutMgrAudOutType;
enum _anon_12a8d5 {  /* ../I2jGstLib/TwcTsMuxEss.h:43 */
    TwcTsMuxEss_Opt_TwcUdpSink = 4,
    TwcTsMuxEss_Opt_ = 5,
};
typedef enum _anon_12a8d5 _anon_12a8d5;
enum _anon_11fe19 {  /* ../I2jGstLib/TwcHdSdOutMgr.h:44 */
    TwcHdSdOutMgrZoomState_Idle = 0,
    TwcHdSdOutMgrZoomState_WaitStart = 1,
    TwcHdSdOutMgrZoomState_Active = 2,
    TwcHdSdOutMgrZoomState_ = 3,
};
typedef enum _anon_11fe19 TwcHdSdOutMgrZoomState;
enum _anon_21753 {  /* ../I2jGstLib/TwcEncoderOutMgr.h:45 */
    TwcEncoderOutMgr_Opt_QuickSync = 1,
    TwcEncoderOutMgr_Opt_QuickSyncSw = 2,
    TwcEncoderOutMgr_Opt_TwcUdpSink = 4,
    TwcEncoderOutMgr_Opt_TwcAyuvToNv12 = 8,
    TwcEncoderOutMgr_Opt_ = 9,
};
typedef enum _anon_21753 _anon_21753;
enum _anon_c5f3f {  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:46 */
    ACMOD_DUAL_MONO = 0,
    ACMOD_1_0 = 1,
    ACMOD_2_0 = 2,
    ACMOD_3_0 = 3,
    ACMOD_2_1 = 4,
    ACMOD_3_1 = 5,
    ACMOD_2_2 = 6,
    ACMOD_3_2 = 7,
};
typedef enum _anon_c5f3f _anon_c5f3f;
enum _anon_167d1d {  /* ../I2jGstLib/TwcDecodeBin.h:46 */
    TwcDecodeBinCbe_VideoPadLinked = 0,
    TwcDecodeBinCbe_AudioPadLinked = 1,
    TwcDecodeBinCbe_DpiPadLinked = 2,
    TwcDecodeBinCbe_PadUnlinked = 3,
    TwcDecodeBinCbe_ = 4,
};
typedef enum _anon_167d1d _anon_167d1d;
enum _anon_19f3f9 {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:46 */
    PES_FIELD_ID_TOP_ONLY = 0,
    PES_FIELD_ID_BOTTOM_ONLY = 1,
    PES_FIELD_ID_COMPLETE_FRAME = 16,
    PES_FIELD_ID_INVALID = 17,
};
typedef enum _anon_19f3f9 PESFieldID;
enum _anon_2cf93 {  /* ../I2jGstLib/TwcMpeg.h:49 */
    TwcMpegParseUserDataFlags_AtscId = 1,
    TwcMpegParseUserDataFlags_Cc = 2,
    TwcMpegParseUserDataFlags_Vitc = 4,
    TwcMpegParseUserDataFlags_VitcBad = 8,
    TwcMpegParseUserDataFlags_VitcTooMany = 16,
    TwcMpegParseUserDataFlags_ = 17,
};
typedef enum _anon_2cf93 _anon_2cf93;
enum _anon_37156 {  /* ../I2jGstLib/TwcFrameMux.h:49 */
    TwcFrameMuxAudio_Primary = 0,
    TwcFrameMuxAudio_EM = 1,
    TwcFrameMuxAudio_N = 2,
};
typedef enum _anon_37156 _anon_37156;
enum _anon_12a90e {  /* ../I2jGstLib/TwcTsMuxEss.h:51 */
    TwcTsMuxEss_AudOpt_Old = 1,
    TwcTsMuxEss_AudOpt_New = 2,
    TwcTsMuxEss_AudOpt_NoMd = 4,
    TwcTsMuxEss_AudOpt_LogMd = 8,
    TwcTsMuxEss_AudOpt_Enabled = 3,
    TwcTsMuxEss_AudOpt_ = 4,
};
typedef enum _anon_12a90e _anon_12a90e;
enum _GstQueueLeaky {  /* ../I2jGstLib/TwcQueue.h:53 */
    GST_QUEUE_NO_LEAK = 0,
    GST_QUEUE_LEAK_UPSTREAM = 1,
    GST_QUEUE_LEAK_DOWNSTREAM = 2,
};
typedef enum _GstQueueLeaky _GstQueueLeaky;
enum _anon_19f47c {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:53 */
    PES_PARSING_OK = 0,
    PES_PARSING_BAD = 1,
    PES_PARSING_NEED_MORE = 2,
};
typedef enum _anon_19f47c PESParsingResult;
enum _anon_1c76b1 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:53 */
    TwcShmRpcTimerOp_SignalAtTimeCode = 0,
    TwcShmRpcTimerOp_SignalInFrames = 1,
    TwcShmRpcTimerOp_CancelTimeCode = 2,
};
typedef enum _anon_1c76b1 _anon_1c76b1;
enum _anon_868b9 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:54 */
    ARG_0 = 0,
    ARG_PROG_MAP = 1,
    ARG_PAT_INTERVAL = 2,
    ARG_PMT_INTERVAL = 3,
    ARG_ALIGNMENT = 4,
    ARG_DPI_PIDS = 5,
    ARG_BITRATE = 6,
    PROP_DEBUG_STR = 7,
    PROP_LATENCY = 8,
    PROP_LAUNCH_DELAY = 9,
    PROP_FLUSH_BEHIND = 10,
    PROP_DPI_IMMEDIATE = 11,
    PROP_DPI_DURATION = 12,
    PROP_DO_DUAL_DPI = 13,
};
typedef enum _anon_868b9 _anon_868b9;
enum _anon_217ff {  /* ../I2jGstLib/TwcEncoderOutMgr.h:56 */
    TwcEncoderOutMgr_AudOpt_Old = 1,
    TwcEncoderOutMgr_AudOpt_New = 2,
    TwcEncoderOutMgr_AudOpt_NoMd = 4,
    TwcEncoderOutMgr_AudOpt_LogMd = 8,
    TwcEncoderOutMgr_AudOpt_Enabled = 3,
    TwcEncoderOutMgr_AudOpt_ = 4,
};
typedef enum _anon_217ff _anon_217ff;
enum _anon_371a5 {  /* ../I2jGstLib/TwcFrameMux.h:57 */
    TwcFrameMuxSampFmt_Unknown = 0,
    TwcFrameMuxSampFmt_Mono16 = 1,
    TwcFrameMuxSampFmt_Mono32 = 2,
    TwcFrameMuxSampFmt_Stereo16 = 3,
    TwcFrameMuxSampFmt_Stereo32 = 4,
    TwcFrameMuxSampFmt_N = 5,
};
typedef enum _anon_371a5 _anon_371a5;
enum _anon_a301b {  /* ../I2jGstLib/TwcDecodeBin.h:57 */
    TwcDecodeBinPt_Video = 0,
    TwcDecodeBinPt_Audio = 1,
    TwcDecodeBinPt_Dpi = 2,
    TwcDecodeBinPt_ = 3,
};
typedef enum _anon_a301b TwcDecodeBinPt;
enum _anon_b41ba {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:58 */
    TwcPrcPlayer_State_Idle = 0,
    TwcPrcPlayer_State_PreRoll1 = 1,
    TwcPrcPlayer_State_PreRoll2 = 2,
    TwcPrcPlayer_State_Playing = 3,
    TwcPrcPlayer_State_Stopping = 4,
    TwcPrcPlayer_State_Done = 5,
};
typedef enum _anon_b41ba TwcPrcPlayer_State;
enum _anon_b4791 {  /* ../I2jGstLib/prc/TwcPrcMgr.h:58 */
    TwcPrcMgrState_Idle = 0,
    TwcPrcMgrState_Playing = 1,
    TwcPrcMgrState_Stopping = 2,
    TwcPrcMgrState_BtoBSwitching = 3,
};
typedef enum _anon_b4791 TwcPrcMgrState;
enum _anon_1343fd {  /* ../I2jGstLib/TwcVideoMixer.h:61 */
    VIDEO_MIXER2_BACKGROUND_CHECKER = 0,
    VIDEO_MIXER2_BACKGROUND_BLACK = 1,
    VIDEO_MIXER2_BACKGROUND_WHITE = 2,
    VIDEO_MIXER2_BACKGROUND_TRANSPARENT = 3,
};
typedef enum _anon_1343fd GstVideoMixer2Background;
enum _anon_a79fd {  /* ../I2jGstLib/TwcInputSelector.h:63 */
    GST_INPUT_SELECTOR_SYNC_MODE_ACTIVE_SEGMENT = 0,
    GST_INPUT_SELECTOR_SYNC_MODE_CLOCK = 1,
};
typedef enum _anon_a79fd GstInputSelectorSyncMode;
enum _anon_12a9b1 {  /* ../I2jGstLib/TwcTsMuxEss.h:63 */
    TwcTsMuxEss_DpiOpt_Immed = 1,
    TwcTsMuxEss_DpiOpt_ = 2,
};
typedef enum _anon_12a9b1 _anon_12a9b1;
enum _anon_b4818 {  /* ../I2jGstLib/prc/TwcPrcMgr.h:67 */
    TwcPrcMgrTraceFlag_Gen = 1,
    TwcPrcMgrTraceFlag_Player = 256,
    TwcPrcMgrTraceFlag_ = 257,
};
typedef enum _anon_b4818 _anon_b4818;
enum _anon_37256 {  /* ../I2jGstLib/TwcFrameMux.h:70 */
    TwcFrameMuxSt_Initial = 0,
    TwcFrameMuxSt_Collected = 1,
    TwcFrameMuxSt_WaitAudio = 2,
    TwcFrameMuxSt_NewSeg = 3,
    TwcFrameMuxSt_Push = 4,
    TwcFrameMuxSt_Wait = 5,
};
typedef enum _anon_37256 TwcFrameMuxSt;
enum _anon_15b461 {  /* ../I2jGstLib/TwcDecodeBin.h:70 */
    TwcDecodeBinTrace_LinkPads = 1,
    TwcDecodeBinTrace_ = 2,
};
typedef enum _anon_15b461 _anon_15b461;
enum _anon_1bf78e {  /* ../I2jPipeline/I2JPipeline.h:72 */
    I2jPipeTraceF_GstMessages = 1,
    I2jPipeTraceF_Fps = 2,
    I2jPipeTraceF_LogVizAhead = 4,
    I2jPipeTraceF_LogPcr = 8,
    I2jPipeTraceF_LogClock = 16,
    I2jPipeTraceF_PcVitcErr = 256,
    I2jPipeTraceF_LogVitcErr = 512,
    I2jPipeTraceF_ = 513,
};
typedef enum _anon_1bf78e _anon_1bf78e;
enum _anon_1bd103 {  /* ../I2jPipeline/I2jHealthMon.h:79 */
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
};
typedef enum _anon_1bd103 _anon_1bd103;
enum _anon_da4f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:82 */
    TwcShmRpcFilePlayerFmt_Default = 0,
    TwcShmRpcFilePlayerFmt_Sd704 = 1,
    TwcShmRpcFilePlayerFmt_Sd720 = 2,
    TwcShmRpcFilePlayerFmt_Hd = 3,
};
typedef enum _anon_da4f TwcShmRpcFilePlayerFmt;
enum _anon_183078 {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:82 */
    SIGNAL_SET_CALLBACKS = 0,
    LAST_SIGNAL = 1,
};
typedef enum _anon_183078 _anon_183078;
enum _anon_1bf85c {  /* ../I2jPipeline/I2JPipeline.h:87 */
    I2jUseGfxOpt_None = 0,
    I2jUseGfxOpt_GfxSrc = 1,
    I2jUseGfxOpt_ = 2,
};
typedef enum _anon_1bf85c I2jUseGfxOpt;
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
};
typedef enum TsMuxStreamType TsMuxStreamType;
enum TsMuxStreamState {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:90 */
    TSMUX_STREAM_STATE_HEADER = 0,
    TSMUX_STREAM_STATE_PACKET = 1,
};
typedef enum TsMuxStreamState TsMuxStreamState;
enum _anon_daf1 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:90 */
    TwcShmRpcFilePlayerEnc_Default = 0,
    TwcShmRpcFilePlayerEnc_Mpeg2 = 1,
    TwcShmRpcFilePlayerEnc_H264 = 2,
};
typedef enum _anon_daf1 TwcShmRpcFilePlayerEnc;
enum _anon_17a773 {  /* ../I2jGstLib/TwcTsPgmMgr.h:93 */
    TwcTsPgmMgrSs_Idle = 0,
    TwcTsPgmMgrSs_WaitTime = 1,
    TwcTsPgmMgrSs_WaitKey = 2,
    TwcTsPgmMgrSs_ = 3,
};
typedef enum _anon_17a773 TwcTsPgmMgrSs;
enum _anon_182e53 {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:94 */
    BASE_MODE_SCANNING = 0,
    BASE_MODE_SEEKING = 1,
    BASE_MODE_STREAMING = 2,
    BASE_MODE_PUSHING = 3,
};
typedef enum _anon_182e53 MpegTSBaseMode;
enum _anon_203976 {  /* ../I2jPipeline/I2JPipeline.h:96 */
    I2jVidFmt_Sd = 1,
    I2jVidFmt_Hd = 2,
    I2jVidFmt_HdAndSd = 4,
    I2jVidFmt_HdToSd = 8,
    I2jVidFmt_SdWide = 16,
    I2jVidFmt_Sd704 = 32,
    I2jVidFmt_ = 33,
};
typedef enum _anon_203976 I2jVidFmt;
enum _anon_db76 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:97 */
    TwcShmRpcFilePlayerFlags_UseId = 1,
    TwcShmRpcFilePlayerFlags_Load = 2,
    TwcShmRpcFilePlayerFlags_Play = 4,
    TwcShmRpcFilePlayerFlags_ = 5,
};
typedef enum _anon_db76 TwcShmRpcFilePlayerFlags;
enum _anon_bad47 {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:98 */
    TwcPrcPlayerTraceFlag_Gen = 1,
    TwcPrcPlayerTraceFlag_LowLevel = 2,
    TwcPrcPlayerTraceFlag_Pts = 4,
    TwcPrcPlayerTraceFlag_ = 5,
};
typedef enum _anon_bad47 _anon_bad47;
enum _anon_1a64a9 {  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:101 */
    PENDING_PACKET_EMPTY = 0,
    PENDING_PACKET_HEADER = 1,
    PENDING_PACKET_BUFFER = 2,
    PENDING_PACKET_DISCONT = 3,
};
typedef enum _anon_1a64a9 PendingPacketState;
enum _anon_82c8 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:106 */
    TwcVizGstClientRole_Pipeline = 0,
    TwcVizGstClientRole_Viz = 1,
    TwcVizGstClientRole_Observer = 2,
};
typedef enum _anon_82c8 TwcVizGstClientRole;
enum _anon_bd27e {  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:109 */
    FS48 = 0,
    FS441 = 1,
    FS32 = 2,
    FSRESERVE = 3,
};
typedef enum _anon_bd27e _anon_bd27e;
enum _anon_203a07 {  /* ../I2jPipeline/I2JPipeline.h:109 */
    I2jAudOpt_Enable = 1,
    I2jAudOpt_32Bit = 2,
    I2jAudOpt_SixChan = 4,
    I2jAudOpt_TwoChan = 8,
    I2jAudOpt_ = 9,
};
typedef enum _anon_203a07 _anon_203a07;
enum _anon_e91d6 {  /* ../I2jGstLib/TwcStarDataBin.h:114 */
    TwcStarDataBinStatsIx_TsInBits = 0,
    TwcStarDataBinStatsIx_TsInBuffs = 1,
    TwcStarDataBinStatsIx_TsInCcErrors = 2,
    TwcStarDataBinStatsIx_TsdCcErrors = 3,
    TwcStarDataBinStatsIx_TsdBitsGoodTx = 4,
    TwcStarDataBinStatsIx_TsdNumGoodTx = 5,
    TwcStarDataBinStatsIx_ = 6,
};
typedef enum _anon_e91d6 TwcStarDataBinStatsIx;
enum _anon_17388f {  /* ../I2jGstLib/TwcFileDecodeBin.h:115 */
    TwcFileDecodeBinStatsIx_ = 0,
};
typedef enum _anon_17388f TwcFileDecodeBinStatsIx;
enum _anon_18d91e {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:115 */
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
};
typedef enum _anon_18d91e LocalIconvCode;
enum _anon_a7b01 {  /* ../I2jGstLib/TwcInputSelector.c:120 */
    PROP_PAD_0 = 0,
    PROP_PAD_RUNNING_TIME = 1,
    PROP_PAD_TAGS = 2,
    PROP_PAD_ACTIVE = 3,
    PROP_PAD_ALWAYS_OK = 4,
};
typedef enum _anon_a7b01 _anon_a7b01;
enum _anon_203a6a {  /* ../I2jPipeline/I2JPipeline.h:120 */
    I2jEmAudOpt_Encode = 1,
    I2jEmAudOpt_Cirrus = 2,
    I2jEmAudOpt_Any = 3,
    I2jEmAudOpt_ = 4,
};
typedef enum _anon_203a6a _anon_203a6a;
enum _anon_dced {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:129 */
    TwcShmRpcSwitchProgramFlag_None = 0,
    TwcShmRpcSwitchProgramFlag_Nielsen = 1,
    TwcShmRpcSwitchProgramFlag_Broadcast = 2,
    TwcShmRpcSwitchProgramFlag_Immediate = 4,
    TwcShmRpcSwitchProgramFlag_ = 8,
};
typedef enum _anon_dced TwcShmRpcSwitchProgramFlags;
enum _anon_203abe {  /* ../I2jPipeline/I2JPipeline.h:130 */
    I2jUniquePidOpt_dpi = 1,
    I2jUniquePidOpt_sap = 2,
    I2jUniquePidOpt_all = 3,
    I2jUniquePidOpt_ = 4,
};
typedef enum _anon_203abe _anon_203abe;
enum _anon_16967b {  /* ../I2jGstLib/TwcTsDecodeBin.h:132 */
    TwcTsDecodeBinStatsIx_ = 0,
};
typedef enum _anon_16967b TwcTsDecodeBinStatsIx;
enum _anon_162125 {  /* ../I2jGstLib/TwcEsDecodeBin.h:133 */
    TwcEsDecodeBinStatsIx_ = 0,
};
typedef enum _anon_162125 TwcEsDecodeBinStatsIx;
enum _anon_dafae {  /* ../I2jGstLib/TwcTsSrc.h:136 */
    TwcTsSrcPidUse_Discard = 0,
    TwcTsSrcPidUse_Demux = 1,
};
typedef enum _anon_dafae _anon_dafae;
enum _anon_ddcc {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:138 */
    TwcShmRpcSwitchProgramRc_OK = 0,
    TwcShmRpcSwitchProgramRc_NotNeeded = -1,
    TwcShmRpcSwitchProgramRc_BadPgm = 1,
    TwcShmRpcSwitchProgramRc_Timeout = 2,
    TwcShmRpcSwitchProgramRc_Error = 3,
    TwcShmRpcSwitchProgramRc_ = 4,
};
typedef enum _anon_ddcc TwcShmRpcSwitchProgramRc;
enum _anon_1e54e7 {  /* ../I2jPipeline/I2JPipeline.h:142 */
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
};
typedef enum _anon_1e54e7 _anon_1e54e7;
enum _anon_3732d {  /* ../I2jGstLib/TwcFrameMux.h:145 */
    TwcFrameMuxPadType_Video = 0,
    TwcFrameMuxPadType_Audio = 1,
    TwcFrameMuxPadType_EmAudio = 2,
    TwcFrameMuxPadType_Dpi = 3,
    TwcFrameMuxPadType_ = 4,
};
typedef enum _anon_3732d _anon_3732d;
enum _anon_dafe7 {  /* ../I2jGstLib/TwcTsSrc.h:154 */
    TwcTsSrcStatsIx_TsInBits = 0,
    TwcTsSrcStatsIx_TsInBuffs = 1,
    TwcTsSrcStatsIx_TsInCcErrors = 2,
    TwcTsSrcStatsIx_TsdCcErrors = 3,
    TwcTsSrcStatsIx_TsdBitsGoodTx = 4,
    TwcTsSrcStatsIx_TsdNumGoodTx = 5,
    TwcTsSrcStatsIx_ = 6,
};
typedef enum _anon_dafe7 TwcTsSrcStatsIx;
enum _anon_15bc0f {  /* ../I2jGstLib/TwcTsEsSrc.h:156 */
    TwcTsEsSrcStatsIx_ = 0,
};
typedef enum _anon_15bc0f TwcTsEsSrcStatsIx;
enum _anon_17a804 {  /* ../I2jGstLib/TwcTsPgmMgr.h:168 */
    TwcTsPgmMgrRc_OK = 0,
    TwcTsPgmMgrRc_NotNeeded = 1,
    TwcTsPgmMgrRc_ = 2,
};
typedef enum _anon_17a804 TwcTsPgmMgrRc;
enum _anon_182920 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:172 */
    PACKET_BAD = 0,
    PACKET_OK = 1,
    PACKET_NEED_MORE = 2,
};
typedef enum _anon_182920 MpegTSPacketizerPacketReturn;
enum _anon_17a860 {  /* ../I2jGstLib/TwcTsPgmMgr.h:182 */
    TwcTsPgmMgrStatsIx_ = 0,
};
typedef enum _anon_17a860 TwcTsPgmMgrStatsIx;
enum _anon_bdef7 {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:197 */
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
};
typedef enum _anon_bdef7 _anon_bdef7;
enum _anon_f8975 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:206 */
    DDPI_UDC_DECODE_ONLY = 0,
    DDPI_UDC_CONVERT_ONLY = 1,
    DDPI_UDC_DECODE_CONVERT = 2,
};
typedef enum _anon_f8975 _anon_f8975;
enum _anon_f89c7 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:214 */
    DDPI_UDC_DEC_STATUS_NOERR = 0,
    DDPI_UDC_DEC_STATUS_IND_PARTIALERR_DEP_NOERROR = 1,
    DDPI_UDC_DEC_STATUS_IND_FULLERR_DEP_NOERROR = 2,
    DDPI_UDC_DEC_STATUS_IND_NOERR_DEP_FULLERROR = 3,
    DDPI_UDC_DEC_STATUS_IND_PARTIALERR_DEP_FULLERROR = 4,
    DDPI_UDC_DEC_STATUS_IND_FULLERR_DEP_FULLERROR = 5,
};
typedef enum _anon_f89c7 _anon_f89c7;
enum _anon_a7db4 {  /* ../I2jGstLib/TwcInputSelector.c:229 */
    TwcEvtFwd_Never = 0,
    TwcEvtFwd_Always = 1,
    TwcEvtFwd_MasterFirst = 2,
    TwcEvtFwd_EOS = 3,
};
typedef enum _anon_a7db4 TwcEvtFwd;
enum _anon_f8af7 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:236 */
    DDPI_UDC_CNV_STATUS_NO_DATA = 0,
    DDPI_UDC_CNV_STATUS_FRMSET_OK = 1,
    DDPI_UDC_CNV_STATUS_FRMSET_ERR = 2,
};
typedef enum _anon_f8af7 _anon_f8af7;
enum _anon_f8b7a {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:245 */
    DDPI_UDC_CNV_SYNC_STATUS_NOCHANGE_NOSYNC = 0,
    DDPI_UDC_CNV_SYNC_STATUS_NOCHANGE_INSYNC = 1,
    DDPI_UDC_CNV_SYNC_STATUS_FOUND = 2,
    DDPI_UDC_CNV_SYNC_STATUS_FOUNDEARLY = 3,
    DDPI_UDC_CNV_SYNC_STATUS_LOST = 4,
};
typedef enum _anon_f8b7a _anon_f8b7a;
enum _anon_be018 {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:255 */
    DDPI_ENC_DRCPROF_NONE = 0,
    DDPI_ENC_DRCPROF_FILMSTD = 1,
    DDPI_ENC_DRCPROF_FILMLIGHT = 2,
    DDPI_ENC_DRCPROF_MUSICSTD = 3,
    DDPI_ENC_DRCPROF_MUSICLIGHT = 4,
    DDPI_ENC_DRCPROF_SPEECH = 5,
};
typedef enum _anon_be018 _anon_be018;
enum _anon_be0c5 {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:266 */
    DDPI_ENC_DMIXMOD_NI = 0,
    DDPI_ENC_DMIXMOD_PL = 1,
    DDPI_ENC_DMIXMOD_ST = 2,
    DDPI_ENC_DMIXMOD_PLII = 3,
};
typedef enum _anon_be0c5 _anon_be0c5;
enum _anon_f8c60 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:308 */
    DDPI_UDC_PCMOUT_MAIN = 0,
    DDPI_UDC_PCMOUT_ASSOC = 1,
    DDPI_UDC_PCMOUT_COUNT = 8,
};
typedef enum _anon_f8c60 _anon_f8c60;
enum _anon_f8cb1 {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:316 */
    DDPI_UDC_PROG_MAIN = 0,
    DDPI_UDC_PROG_ASSOC = 1,
    DDPI_UDC_PROG_COUNT = 2,
};
typedef enum _anon_f8cb1 _anon_f8cb1;
enum _anon_f8cfc {  /* ../I2jGstLib/../TwcDolbyDecoderApi/../DolbyDecSdk/include/udc_api.h:334 */
    DDPI_UDC_INPUTMODE_SINGLEINPUT = 0,
    DDPI_UDC_INPUTMODE_DUALINPUT = 1,
    DDPI_UDC_INPUTMODE_COUNT = 2,
};
typedef enum _anon_f8cfc _anon_f8cfc;
enum _anon_be129 {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:395 */
    DDPI_ENC_DSURMOD_NI = 0,
    DDPI_ENC_DSURMOD_DISABL = 1,
    DDPI_ENC_DSURMOD_ENABLE = 2,
};
typedef enum _anon_be129 _anon_be129;
enum _anon_be17d {  /* ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api_params.h:479 */
    DDPI_ENC_TC_FRMRATECODE_2398 = 1,
    DDPI_ENC_TC_FRMRATECODE_24 = 2,
    DDPI_ENC_TC_FRMRATECODE_25 = 3,
    DDPI_ENC_TC_FRMRATECODE_2997 = 4,
    DDPI_ENC_TC_FRMRATECODE_30 = 5,
};
typedef enum _anon_be17d _anon_be17d;
struct TsMuxStreamBuffer {  /* ?:0 */
};
struct _anon_bcdfc {  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h:8 */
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
};
typedef struct _anon_bcdfc TwcAc3EncConfig;
struct _anon_2eec1 {  /* ../I2jGstLib/TwcCcDebug.h:9 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};
typedef struct _anon_2eec1 TwcCcDebug;
struct _anon_3618e {  /* ../I2jGstLib/TwcDpiScte35.h:9 */
    int nu1;  /* +0 */
    int pid;  /* +4 */
    long long int pts_adj;  /* +8 */
};
typedef struct _anon_3618e TwcDpiHeader;
struct _anon_36869 {  /* ../I2jGstLib/TwcFrameTestData.h:9 */
    unsigned char dly;  /* +0 */
    unsigned char c1;  /* +1 */
    unsigned char c2;  /* +2 */
};
typedef struct _anon_36869 CcTestRec;
struct _anon_4e5b3 {  /* ../I2jGstLib/TwcTelnet.h:9 */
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
};
typedef struct _anon_4e5b3 TwcTelnet;
struct _anon_daafc {  /* ../I2jGstLib/TwcTsCcChecker.h:9 */
    unsigned int num_cc_errs;  /* +0 */
    char cc_last[8192];  /* +4 */
    int cc_errs[8192];  /* +8196 */
    int ts_pkts[8192];  /* +40964 */
};
typedef struct _anon_daafc TwcTsCcChecker;
struct _anon_6ea6 {  /* ../I2jGstLib/TwcTsToUdp.h:10 */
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
};
typedef struct _anon_6ea6 TwcTsToUdp;
struct _anon_500c9 {  /* ../I2jGstLib/TwcLeakCheck.h:10 */
    gpointer mem;  /* +0 */
    gint size;  /* +4 */
    gint time_stamp;  /* +8 */
    gpointer stack_ptr;  /* +12 */
};
typedef struct _anon_500c9 TwcLeakCheckEntry;
struct _anon_cd992 {  /* ../I2jGstLib/TwcCirrusMon.h:10 */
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
};
typedef struct _anon_cd992 TwcCirrusMonStats;
struct _anon_2f060 {  /* ../I2jGstLib/TwcMpegUserData.c:11 */
    void (*user_data)(gpointer , gpointer , GstBuffer * , guint8 , guint8 );  /* +0 */
};
typedef struct _anon_2f060 GstMpegvParseCallbacks;
struct _anon_e53ca {  /* ../I2jGstLib/TwcCirrusExerciser.h:11 */
    HANDLE hDevice;  /* +0 */
    HANDLE ThreadHandle;  /* +4 */
    DWORD ThreadID;  /* +8 */
    int Args[3];  /* +12 */
    int SleepMs;  /* +24 */
};
typedef struct _anon_e53ca TwcCirrusExerciser;
struct _anon_da81d {  /* ../I2jGstLib/TwcTsMpe.h:12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};
typedef struct _anon_da81d TwcTsMpeFilter;
struct _anon_5db {  /* ../I2jGstLib/TwcGstThreadInfo.h:13 */
    char * name;  /* +0 */
    int id;  /* +4 */
    HANDLE handle;  /* +8 */
    char * stack;  /* +12 */
    FILETIME creation_time;  /* +16 */
    FILETIME exit_time;  /* +24 */
    FILETIME kernel_time;  /* +32 */
    FILETIME user_time;  /* +40 */
    FILETIME last_time;  /* +48 */
};
typedef struct _anon_5db TwcGstThreadInfo;
struct _anon_8149 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 */
    long long int pts;  /* +0 */
    int vitc;  /* +8 */
    int vitcSn;  /* +12 */
};
typedef struct _anon_8149 TwcVizGstTimestamp;
struct _anon_5e930 {  /* ../I2jGstLib/TwcAudioMixMeta.h:13 */
    guint8 alpha[8];  /* +0 */
};
typedef struct _anon_5e930 TwcAuxioMixMetaData;
struct _anon_656bd {  /* ../I2jGstLib/TwcLog.h:13 */
    TwcLog * log;  /* +0 */
    GPrintFunc print_func;  /* +4 */
    int pipe_fds[2];  /* +8 */
    int orig_fd;  /* +16 */
    FILE * orig_file;  /* +20 */
    HANDLE threadHandle;  /* +24 */
    DWORD threadID;  /* +28 */
};
typedef struct _anon_656bd TwcLogStdIo;
struct _anon_be945 {  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.h:13 */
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
};
typedef struct _anon_be945 TwcAc3Enc;
struct CCData_s {  /* ../I2jGstLib/TwcMpeg.h:14 */
    unsigned char type;  /* +0, bitfield */
    unsigned char valid;  /* +0, bitfield */
    unsigned char rsvd;  /* +0, bitfield */
    unsigned char payload[2];  /* +1 */
};
typedef struct CCData_s CCData_t;
struct _anon_b362d {  /* ../I2jGstLib/TwcA52MdCapture.h:14 */
    GstElement * audioParser;  /* +0 */
    TwcA52MetaQueueSrc * mdQueueSrc;  /* +4 */
    TwcA52b_bsi_t metaData;  /* +8 */
    long long int next_pts;  /* +40 */
    int trace_level;  /* +48 */
    int num_meta;  /* +52 */
};
typedef struct _anon_b362d TwcA52MdCapture;
struct _anon_1bcb29 {  /* ../I2jPipeline/I2jRpcSvr.h:14 */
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
};
typedef struct _anon_1bcb29 I2jRpcSvr;
struct _anon_2eefb {  /* ../I2jGstLib/TwcMpegUserData.h:15 */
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
};
typedef struct _anon_2eefb TwcMpegUserData;
struct _anon_4a627 {  /* ../I2jGstLib/TwcPcr.h:15 */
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
};
typedef struct _anon_4a627 TwcPcr;
struct _anon_1bcc1e {  /* ../I2jPipeline/I2jTimeKeeper.h:15 */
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
};
typedef struct _anon_1bcc1e I2jTimeKeeper;
struct _anon_12530 {  /* ../I2jGstLib/TwcCcQueue.h:16 */
    long long int pts;  /* +0 */
    VBIData_t vbiData;  /* +8 */
};
typedef struct _anon_12530 TwcCcQueueEntry;
struct _anon_12b0a {  /* ../I2jGstLib/TwcA52MetaQueue.h:16 */
    long long int pts;  /* +0 */
    TwcA52b_bsi_t metaData;  /* +8 */
};
typedef struct _anon_12b0a TwcA52MetaQueueEntry;
struct _anon_7f41 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:17 */
    int beenInited;  /* +0 */
    int numElem;  /* +4 */
    int elemSize;  /* +8 */
    volatile int numBusy;  /* +12 */
    volatile int numReady;  /* +16 */
    volatile int nxtGet;  /* +20 */
    volatile int nxtFree;  /* +24 */
    volatile int nxtAlloc;  /* +28 */
    volatile int nxtPut;  /* +32 */
};
typedef struct _anon_7f41 TwcShmQueueMcb;
struct _anon_1bce5b {  /* ../I2jPipeline/I2jHealthMon.h:19 */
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
};
typedef struct _anon_1bce5b I2jHealthMonSample;
struct _TwcAuxioMixMeta {  /* ../I2jGstLib/TwcAudioMixMeta.h:21 */
    GstMeta meta;  /* +0 */
    TwcAuxioMixMetaData data;  /* +8 */
};
typedef struct _TwcAuxioMixMeta TwcAuxioMixMeta;
struct _anon_4ee5 {  /* ../I2jGstLib/TwcPadMonitor.h:21 */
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
};
typedef struct _anon_4ee5 TwcPadMonitor;
struct _anon_5012a {  /* ../I2jGstLib/TwcLeakCheck.h:21 */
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
};
typedef struct _anon_5012a TwcLeakCheck;
struct _anon_b4060 {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:21 */
    GstElement * vid_inp_sel;  /* +0 */
    GstPad * vid_pad;  /* +4 */
    GstElement * aud_inp_sel;  /* +8 */
    GstPad * aud_pad;  /* +12 */
};
typedef struct _anon_b4060 TwcPrcPlPort;
struct TwcA52b_ebsi_s {  /* ../I2jGstLib/TwcA52b.h:23 */
    short unsigned int syncword;  /* +0 */
    short unsigned int crc1;  /* +2 */
    unsigned char fscod;  /* +4, bitfield */
    unsigned char frmsizecod;  /* +4, bitfield */
    unsigned char bsid;  /* +5, bitfield */
    unsigned char bsmod;  /* +5, bitfield */
    unsigned char acmod;  /* +6, bitfield */
    unsigned char cmixlev;  /* +6, bitfield */
    unsigned char surmixlev;  /* +6, bitfield */
    unsigned char dsurmod;  /* +7, bitfield */
    unsigned char lfeon;  /* +7, bitfield */
    unsigned char dialnorm;  /* +8, bitfield */
    unsigned char compre;  /* +8, bitfield */
    unsigned char compr;  /* +9 */
    unsigned char langcode;  /* +10, bitfield */
    unsigned char langcod;  /* +11 */
    unsigned char audprodie;  /* +12, bitfield */
    unsigned char mixlevel;  /* +12, bitfield */
    unsigned char roomtyp;  /* +12, bitfield */
    unsigned char dialnorm2;  /* +13, bitfield */
    unsigned char compr2e;  /* +13, bitfield */
    unsigned char compr2;  /* +14 */
    unsigned char langcod2e;  /* +15, bitfield */
    unsigned char langcod2;  /* +16 */
    unsigned char audprodi2e;  /* +17, bitfield */
    unsigned char mixlevel2;  /* +17, bitfield */
    unsigned char roomtyp2;  /* +17, bitfield */
    unsigned char copyrightb;  /* +18, bitfield */
    unsigned char origbs;  /* +18, bitfield */
    unsigned char xbsi1e;  /* +18, bitfield */
    unsigned char dmixmod;  /* +18, bitfield */
    unsigned char lrtcmixlev;  /* +18, bitfield */
    unsigned char lrtsurmixlev;  /* +19, bitfield */
    unsigned char lorocmixlev;  /* +19, bitfield */
    unsigned char lorosurmixlev;  /* +20, bitfield */
    unsigned char xbsi2e;  /* +20, bitfield */
    unsigned char dsurexmod;  /* +20, bitfield */
    unsigned char dheadphonmod;  /* +20, bitfield */
    unsigned char adconvtyp;  /* +21, bitfield */
    unsigned char xbsi2;  /* +22 */
    unsigned char encinfo;  /* +23, bitfield */
    unsigned char timecod1e;  /* +23, bitfield */
    short unsigned int timecod1;  /* +24, bitfield */
    short unsigned int timecod2e;  /* +24, bitfield */
    short unsigned int timecod2;  /* +26, bitfield */
    unsigned char addbsie;  /* +28, bitfield */
    unsigned char addbsil;  /* +28, bitfield */
};
typedef struct TwcA52b_ebsi_s TwcA52b_bsi_t;
struct TwcNetIfs_s {  /* ../I2jGstLib/TwcNetIf.c:24 */
    PIP_ADAPTER_ADDRESSES addresses;  /* +0 */
};
typedef struct TwcNetIfs_s TwcNetIfs;
struct _GstDbyEnc {  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.h:24 */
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
};
typedef struct _GstDbyEnc GstDbyEnc;
struct _TwcVideoAyuvToNv12 {  /* ../I2jGstLib/TwcVideoAyuvToNv12.h:24 */
    GstVideoFilter element;  /* +0 */
    gint trim_left;  /* +640 */
    gint trim_right;  /* +644 */
    gint pad_bottom;  /* +648 */
    gint chroma_alg;  /* +652 */
    gint64 cpu_uspf;  /* +656 */
    gint64 cpu_last;  /* +664 */
    gint cpu_log_cnt;  /* +672 */
    gint cpu_last_frame;  /* +676 */
};
typedef struct _TwcVideoAyuvToNv12 TwcVideoAyuvToNv12;
struct _anon_da884 {  /* ../I2jGstLib/TwcTsMpe.h:24 */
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
};
typedef struct _anon_da884 TwcTsMpeUdp;
struct TwcEmAudioMgr_s {  /* ../I2jGstLib/TwcEmAudioMgr.h:25 */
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
};
typedef struct TwcEmAudioMgr_s TwcEmAudioMgr;
struct _TIME_DYNAMIC_ZONE_INFORMATION {  /* ../I2jGstLib/TwcLog.c:25 */
    LONG Bias;  /* +0 */
    WCHAR StandardName[32];  /* +4 */
    SYSTEMTIME StandardDate;  /* +68 */
    LONG StandardBias;  /* +84 */
    WCHAR DaylightName[32];  /* +88 */
    SYSTEMTIME DaylightDate;  /* +152 */
    LONG DaylightBias;  /* +168 */
    WCHAR TimeZoneKeyName[128];  /* +172 */
    BOOLEAN DynamicDaylightTimeDisabled;  /* +428 */
};
typedef struct _TIME_DYNAMIC_ZONE_INFORMATION DYNAMIC_TIME_ZONE_INFORMATION;
struct _TwcAudioLevel {  /* ../I2jGstLib/TwcAudioLevel.h:25 */
    GstBaseTransform element;  /* +0 */
    gfloat gain;  /* +392 */
    GstAudioInfo info;  /* +396 */
    void (*transform)(TwcAudioLevel * , guint8 * , guint );  /* +692 */
};
typedef struct _TwcAudioLevel TwcAudioLevel;
struct _anon_1233f {  /* ../I2jGstLib/TwcMpeg.h:25 */
    unsigned char vitc_count;  /* +0 */
    unsigned char cc_count;  /* +1 */
    unsigned char top_field_first;  /* +2 */
    unsigned char repeat_first_field;  /* +3 */
    VITCData_t vitc[4];  /* +4 */
    CCData_t CCData[32];  /* +20 */
};
typedef struct _anon_1233f VBIData_t;
struct TwcA52MetaQueueSrc_s {  /* ../I2jGstLib/TwcA52MetaQueue.h:26 */
    TwcA52MetaQueueSrc * next;  /* +0 */
    TwcA52MetaQueue * mdq;  /* +4 */
    gboolean is_master;  /* +8 */
    gboolean base_set;  /* +12 */
    gint64 start_ts;  /* +16 */
    gint64 stop_ts;  /* +24 */
    gint64 base_ts;  /* +32 */
};
typedef struct TwcA52MetaQueueSrc_s TwcA52MetaQueueSrc;
struct TwcCcQueueSrc_s {  /* ../I2jGstLib/TwcCcQueue.h:26 */
    TwcCcQueueSrc * next;  /* +0 */
    TwcCcQueue * ccq;  /* +4 */
    gboolean is_master;  /* +8 */
    gboolean base_set;  /* +12 */
    gint64 start_ts;  /* +16 */
    gint64 stop_ts;  /* +24 */
    gint64 base_ts;  /* +32 */
};
typedef struct TwcCcQueueSrc_s TwcCcQueueSrc;
struct _TwcDbyDec {  /* ../I2jGstLib/TwcDbyDec.h:27 */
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
};
typedef struct _TwcDbyDec TwcDbyDec;
struct _anon_a24a2 {  /* ../I2jGstLib/TwcH264Sei.h:27 */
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
};
typedef struct _anon_a24a2 TwcH264Sei;
struct _anon_e2e78 {  /* ../I2jGstLib/TwcGstUtil.h:27 */
    GstBin * bin;  /* +0 */
    GData * subs_list;  /* +4 */
};
typedef struct _anon_e2e78 TwcGstUtilPropFileReader;
struct _GstQueueArray {  /* ../I2jGstLib/TwcQueueArray.h:29 */
    gpointer * array;  /* +0 */
    guint size;  /* +4 */
    guint head;  /* +8 */
    guint tail;  /* +12 */
    guint length;  /* +16 */
};
typedef struct _GstQueueArray GstQueueArray;
struct _TwcBarAvBin {  /* ../I2jGstLib/TwcBarAvBin.h:29 */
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
};
typedef struct _TwcBarAvBin TwcBarAvBin;
struct _TwcGfxSrc {  /* ../I2jGstLib/TwcGfxSrc.h:29 */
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
};
typedef struct _TwcGfxSrc TwcGfxSrc;
struct _TwcStreamClock {  /* ../I2jGstLib/TwcStreamClock.h:29 */
    GstSystemClock clock;  /* +0 */
    TwcStreamClockPrivate * priv;  /* +112 */
    gpointer _gst_reserved[4];  /* +116 */
};
typedef struct _TwcStreamClock TwcStreamClock;
struct _anon_29c4b {  /* ../I2jGstLib/TwcFilmMode.h:29 */
    gboolean tff;  /* +0 */
    gboolean rff;  /* +4 */
    GstClockTime pts;  /* +8 */
    GstClockTime dur;  /* +16 */
    GstClockTime last_pts;  /* +24 */
    unsigned int frames;  /* +32 */
    const char * name;  /* +36 */
};
typedef struct _anon_29c4b TwcFilmModeTraceData;
struct _anon_47787 {  /* ../I2jGstLib/TwcCirrusOutMgr.h:29 */
    GstElement * aud_frame_queue;  /* +0 */
    GstElement * aud_level;  /* +4 */
    GstElement * aud_niel_enc;  /* +8 */
};
typedef struct _anon_47787 TwcCirrusOutMgrAudio;
struct _TwcByteSwap {  /* ../I2jGstLib/TwcByteSwap.h:30 */
    GstBaseTransform parent;  /* +0 */
    gint swap_opt;  /* +392 */
    gint32 auto_pattern;  /* +396 */
};
typedef struct _TwcByteSwap TwcByteSwap;
struct _TwcMultiOutMgr {  /* ../I2jGstLib/TwcMultiOutMgr.h:30 */
    TwcOutMgr base;  /* +0 */
    int inst;  /* +16 */
    gboolean pp_done[4];  /* +20 */
    GstElement * tee[4];  /* +36 */
    GstPad * sinkPad[4];  /* +52 */
    TwcOutMgr * children[8];  /* +68 */
    int num_children;  /* +100 */
};
typedef struct _TwcMultiOutMgr TwcMultiOutMgr;
struct _TwcNullOutMgr {  /* ../I2jGstLib/TwcNullOutMgr.h:30 */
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
};
typedef struct _TwcNullOutMgr TwcNullOutMgr;
struct _anon_a272e {  /* ../I2jGstLib/TwcH264Sei.c:30 */
    gst_h264_parse_hook_func func;  /* +0 */
    guint8 * client_data;  /* +4 */
};
typedef struct _anon_a272e gst_h264_parse_hook_prms;
struct _anon_cdb19 {  /* ../I2jGstLib/TwcCirrusMon.h:30 */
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
};
typedef struct _anon_cdb19 TwcCirrusMon;
struct _TwcFileDecodeBin {  /* ../I2jGstLib/TwcFileDecodeBin.h:31 */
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
};
typedef struct _TwcFileDecodeBin TwcFileDecodeBin;
struct _TwcNielsenEncoder {  /* ../I2jGstLib/TwcNielsenEncoder.h:31 */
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
};
typedef struct _TwcNielsenEncoder TwcNielsenEncoder;
struct TSII_VITC_STRUCT {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:32 */
    uint8_t hour;  /* +0 */
    uint8_t minute;  /* +1 */
    uint8_t second;  /* +2 */
    uint8_t frame;  /* +3 */
};
typedef struct TSII_VITC_STRUCT TSII_VITC;
struct _anon_36950 {  /* ../I2jGstLib/TwcFrameTestData.h:32 */
    TwcFrameTestDataGen genFlags;  /* +0 */
    int frameNo;  /* +4 */
    int ccTestRecNo;  /* +8 */
    CcTestRec ccCurTestRec;  /* +12 */
};
typedef struct _anon_36950 TwcFrameTestData;
struct TwcPrcSchedItem_ {  /* ../I2jGstLib/prc/TwcPrcMgr.h:33 */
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
};
typedef struct TwcPrcSchedItem_ TwcPrcSchedItem;
struct _TwcUDPSink {  /* ../I2jGstLib/TwcUDPSink.h:33 */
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
};
typedef struct _TwcUDPSink TwcUDPSink;
struct _anon_36517 {  /* ../I2jGstLib/TwcDpiScte35.h:33 */
    gint64 pts_adjustment;  /* +0 */
    guint8 splice_command_type;  /* +8 */
    union _anon_36477 _anon_member;  /* +16 */
};
typedef struct _anon_36517 TwcDpiScte35SpliceInfo;
struct _anon_3707a {  /* ../I2jGstLib/TwcFrameMux.h:33 */
    gboolean ready;  /* +0 */
    TwcFrameMuxPadData * audio_pad;  /* +4 */
    GstAudioInfo ainfo;  /* +8 */
    gint audio_samp_fmt;  /* +304 */
    gint audio_next_out;  /* +308 */
    gint audio_next_in;  /* +312 */
    guint audio_offset;  /* +316 */
    int num_bufs;  /* +320 */
};
typedef struct _anon_3707a TwcFrameMuxAudioSection;
struct _anon_6a461 {  /* ../I2jGstLib/TwcDpiScte35.h:33 */
    gint64 pts_adjustment;  /* +0 */
    guint8 splice_command_type;  /* +8 */
    union _anon_6a3c1 _anon_member;  /* +16 */
};
struct _anon_86580 {  /* ../I2jGstLib/TwcDpiScte35.h:33 */
    gint64 pts_adjustment;  /* +0 */
    guint8 splice_command_type;  /* +8 */
    union _anon_864e0 _anon_member;  /* +16 */
};
struct _anon_b40cd {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:33 */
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
};
typedef struct _anon_b40cd TwcPrcSettings;
struct TwcTsPktHandler_s {  /* ../I2jGstLib/TwcTsSrc.h:34 */
    int (*handle_pkt)(struct TwcTsPktHandler_s * , unsigned char * );  /* +0 */
    void (*destroy)(struct TwcTsPktHandler_s * );  /* +4 */
};
struct _TwcVideoConvert {  /* ../I2jGstLib/TwcVideoConvert.h:34 */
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
};
typedef struct _TwcVideoConvert TwcVideoConvert;
struct _anon_800b {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34 */
    TwcShmQueueMcb * mcb;  /* +0 */
    unsigned char * slotMem;  /* +4 */
    int curSlot;  /* +8 */
};
typedef struct _anon_800b TwcShmQueueCcb;
struct _anon_4a739 {  /* ../I2jGstLib/TwcPcr.c:34 */
    void (*pcr_received)(gpointer , gint , gint64 , gint64 );  /* +0 */
    gboolean adj_pts_by_skew;  /* +4 */
};
typedef struct _anon_4a739 GstMpegTSBaseCallbacks;
struct _anon_c5ecb {  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:34 */
    guint64 chan_mask;  /* +0 */
    gint8 dby_order[6];  /* +8 */
    gint8 acmod;  /* +14 */
    gint8 lfe;  /* +15 */
};
typedef struct _anon_c5ecb DbyChanMapEnt;
struct _anon_17a55b {  /* ../I2jGstLib/TwcTsPgmMgr.h:34 */
    int tsIx;  /* +0 */
    int pgmKey;  /* +4 */
    int pgmNo;  /* +8 */
    int vidPid;  /* +12 */
    int audPid;  /* +16 */
};
typedef struct _anon_17a55b TwcTsPgmMgrPgmPrms;
struct _TwcEsDecodeBin {  /* ../I2jGstLib/TwcEsDecodeBin.h:35 */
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
};
typedef struct _TwcEsDecodeBin TwcEsDecodeBin;
struct _TwcGfxDemux {  /* ../I2jGstLib/TwcGfxDemux.h:37 */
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
};
typedef struct _TwcGfxDemux TwcGfxDemux;
struct _anon_2ec16 {  /* ../I2jGstLib/TwcMpeg.h:38 */
    GstClockTime pts;  /* +0 */
    VITCData_t vitc;  /* +8 */
};
typedef struct _anon_2ec16 TwcPtsAndVitc;
union _anon_36477 {  /* ../I2jGstLib/TwcDpiScte35.h:38 */
    struct _anon_362c4 cmd_null;  /* +None */
    struct _anon_362db cmd_splice_schedule;  /* +None */
    struct _anon_362f2 cmd_splice_insert;  /* +None */
    struct _anon_36432 cmd_time_signal;  /* +None */
    struct _anon_36449 cmd_bandwidth_reservation;  /* +None */
    struct _anon_36460 cmd_private_command;  /* +None */
};
union _anon_6a3c1 {  /* ../I2jGstLib/TwcDpiScte35.h:38 */
    struct _anon_6a298 cmd_null;  /* +None */
    struct _anon_6a2af cmd_splice_schedule;  /* +None */
    struct _anon_6a2c6 cmd_splice_insert;  /* +None */
    struct _anon_6a37c cmd_time_signal;  /* +None */
    struct _anon_6a393 cmd_bandwidth_reservation;  /* +None */
    struct _anon_6a3aa cmd_private_command;  /* +None */
};
union _anon_864e0 {  /* ../I2jGstLib/TwcDpiScte35.h:38 */
    struct _anon_8632d cmd_null;  /* +None */
    struct _anon_86344 cmd_splice_schedule;  /* +None */
    struct _anon_8635b cmd_splice_insert;  /* +None */
    struct _anon_8649b cmd_time_signal;  /* +None */
    struct _anon_864b2 cmd_bandwidth_reservation;  /* +None */
    struct _anon_864c9 cmd_private_command;  /* +None */
};
struct _anon_573b2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:39 */
    TwcVizGstTimestamp timeStamp;  /* +0 */
    long long int timeDur;  /* +16 */
    TwcVizGstAudFmt audFmt;  /* +24 */
    int audSamples;  /* +28 */
    UINT8 audLevel[8];  /* +32 */
    int fillFrame;  /* +40 */
};
typedef struct _anon_573b2 TwcVizGstFrameHeader;
struct _TwcVideoAyuvToNv12Class {  /* ../I2jGstLib/TwcVideoAyuvToNv12.h:40 */
    GstVideoFilterClass parent_class;  /* +0 */
};
typedef struct _TwcVideoAyuvToNv12Class TwcVideoAyuvToNv12Class;
struct _anon_d90f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:40 */
    int fc;  /* +0 */
    int rqType;  /* +4 */
    int rqId;  /* +8 */
    unsigned char * clientId;  /* +12 */
};
typedef struct _anon_d90f TwcShmRpcRqBase;
struct _TwcAudioLevelClass {  /* ../I2jGstLib/TwcAudioLevel.h:41 */
    GstBaseTransformClass parent_class;  /* +0 */
};
typedef struct _TwcAudioLevelClass TwcAudioLevelClass;
struct _TwcCirrusSink {  /* ../I2jGstLib/TwcCirrusSink.h:41 */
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
};
typedef struct _TwcCirrusSink TwcCirrusSink;
struct _TwcStreamClockClass {  /* ../I2jGstLib/TwcStreamClock.h:41 */
    GstSystemClockClass parent_class;  /* +0 */
    gpointer _gst_reserved[4];  /* +148 */
};
typedef struct _TwcStreamClockClass TwcStreamClockClass;
struct _anon_35ef3 {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:41 */
    unsigned char isValid;  /* +0 */
    unsigned char nu1;  /* +1 */
    unsigned char ccData[2];  /* +2 */
};
typedef struct _anon_35ef3 TsiiUserFrameCc;
struct _anon_362c4 {  /* ../I2jGstLib/TwcDpiScte35.h:41 */
    guint8 nu1;  /* +0 */
};
struct _TwcTsDecodeBin {  /* ../I2jGstLib/TwcTsDecodeBin.h:42 */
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
};
typedef struct _TwcTsDecodeBin TwcTsDecodeBin;
union _anon_15bb2c {  /* ../I2jGstLib/TwcTsEsSrc.h:42 */
    struct TwcTsEsSrcCbp_PadAdded PadAdded;  /* +None */
    struct TwcTsEsSrcCbp_PadRemoved PadRemoved;  /* +None */
};
typedef union _anon_15bb2c TwcTsEsSrcCbp;
struct _TwcFilmMode {  /* ../I2jGstLib/TwcFilmMode.h:43 */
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
};
typedef struct _TwcFilmMode TwcFilmMode;
struct _anon_1b76dd {  /* ../I2jPipeline/I2jStats.h:43 */
    guint32 * ptr[11];  /* +0 */
};
typedef struct _anon_1b76dd I2jStats;
struct TwcTsEsSrcCbp_PadAdded {  /* ../I2jGstLib/TwcTsEsSrc.h:44 */
    TwcDecodeBinPt padType;  /* +0 */
    int pgm;  /* +4 */
    int pid;  /* +8 */
    GstPad * pad;  /* +12 */
};
struct _TwcEss {  /* ../I2jGstLib/TwcEss.h:44 */
    GObject base;  /* +0 */
    GstBin * bin;  /* +12 */
};
typedef struct _TwcEss TwcEss;
struct _anon_cdde6 {  /* ../I2jGstLib/TwcCirrusMon.c:45 */
    const char * key;  /* +0 */
    int off;  /* +4 */
    int fmt;  /* +8 */
};
typedef struct _anon_cdde6 TwcCirrusMonParam;
struct _anon_dae88 {  /* ../I2jGstLib/TwcTsSrc.h:45 */
    struct TwcTsPktHandler_s base;  /* +0 */
    TwcTsSrc * src;  /* +8 */
    GstBuffer * dmx_buf;  /* +12 */
    GstMapInfo dmx_map;  /* +16 */
    guint8 * dmx_p;  /* +68 */
    int dmx_room;  /* +72 */
};
typedef struct _anon_dae88 TwcTsPhDemux;
struct _anon_e9156 {  /* ../I2jGstLib/TwcStarDataBin.h:45 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};
typedef struct _anon_e9156 TwcStarDataBinStarDataPid;
struct _anon_17a5d0 {  /* ../I2jGstLib/TwcTsPgmMgr.h:46 */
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
};
typedef struct _anon_17a5d0 TwcTsPgmMgrPgm;
struct _TwcCirrusOutMgr {  /* ../I2jGstLib/TwcCirrusOutMgr.h:47 */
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
};
typedef struct _TwcCirrusOutMgr TwcCirrusOutMgr;
struct _anon_695 {  /* ../I2jGstLib/TwcGstThreadInfo.h:48 */
    char * name;  /* +0 */
    int lvl;  /* +4 */
};
typedef struct _anon_695 TwcGstThreadPriOverride;
struct _TwcGfxSrcClass {  /* ../I2jGstLib/TwcGfxSrc.h:49 */
    GstPushSrcClass parent_class;  /* +0 */
};
typedef struct _TwcGfxSrcClass TwcGfxSrcClass;
struct _anon_35f54 {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:49 */
    unsigned char isValid;  /* +0 */
    unsigned char gpiBits;  /* +1 */
    unsigned char nu1[2];  /* +2 */
};
typedef struct _anon_35f54 TsiiUserFrameGpi;
struct _MpegTSParse2 {  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.h:51 */
    TwcMpegTSDemuxBase parent;  /* +0 */
    GstPad * srcpad;  /* +392 */
    GList * srcpads;  /* +396 */
};
typedef struct _MpegTSParse2 TwcMpegTSDemuxParse2;
struct _TwcLocalOutMgr {  /* ../I2jGstLib/TwcLocalOutMgr.h:51 */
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
};
typedef struct _TwcLocalOutMgr TwcLocalOutMgr;
struct _anon_4fc1 {  /* ../I2jGstLib/TwcPadMonitor.h:51 */
    GstBin * bin;  /* +0 */
    int max_mons;  /* +4 */
    GSList * stats_probes;  /* +8 */
    TwcPadMonitor * * padMonitors;  /* +12 */
};
typedef struct _anon_4fc1 TwcPadMonitorMgr;
struct _anon_19c067 {  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:51 */
    TwcMpegTSDemuxBaseProgram program;  /* +0 */
    MpegTSParsePad * tspad;  /* +40 */
};
typedef struct _anon_19c067 MpegTSParseProgram;
struct _TwcOutMgrClass {  /* ../I2jGstLib/TwcOutMgr.h:52 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*uses_pad_id)(TwcOutMgr * , TwcOutMgrPadId );  /* +68 */
    GstPad * (*get_pad)(TwcOutMgr * , TwcOutMgrPadId );  /* +72 */
    gboolean (*open)(TwcOutMgr * , GstBin * );  /* +76 */
    void (*set_ccq)(TwcOutMgr * , TwcCcQueue * );  /* +80 */
    void (*set_a52q)(TwcOutMgr * , TwcA52MetaQueue * );  /* +84 */
    void (*nielsen_config)(TwcOutMgr * , int , const gchar * );  /* +88 */
    void (*nielsen_switch)(TwcOutMgr * , const gchar * , long long int );  /* +92 */
    void (*discard)(TwcOutMgr * , gboolean );  /* +96 */
};
typedef struct _TwcOutMgrClass TwcOutMgrClass;
struct _anon_6a4b7 {  /* ../I2jGstLib/TwcDpiScte35.c:52 */
    unsigned char table_id;  /* +0 */
    unsigned char section_length_1;  /* +1, bitfield */
    unsigned char rsvd1;  /* +1, bitfield */
    unsigned char private_indicator;  /* +1, bitfield */
    unsigned char section_syntax_indicator;  /* +1, bitfield */
    unsigned char section_length_0;  /* +2 */
    unsigned char protocol_version;  /* +3 */
    unsigned char pts_adjustment_4;  /* +4, bitfield */
    unsigned char encryption_algorithm;  /* +4, bitfield */
    unsigned char encrypted_packet;  /* +4, bitfield */
    unsigned char pts_adjustment_3;  /* +5 */
    unsigned char pts_adjustment_2;  /* +6 */
    unsigned char pts_adjustment_1;  /* +7 */
    unsigned char pts_adjustment_0;  /* +8 */
    unsigned char cw_index;  /* +9 */
    unsigned char rsvd3;  /* +10 */
    unsigned char splice_command_length1;  /* +11, bitfield */
    unsigned char rsvd2;  /* +11, bitfield */
    unsigned char splice_command_length0;  /* +12 */
    unsigned char splice_command_type;  /* +13 */
};
typedef struct _anon_6a4b7 scte35_splice_info_section_hdr;
struct _TwcEssClass {  /* ../I2jGstLib/TwcEss.h:53 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*link_pad)(TwcEss * , TwcEssPadId , GstPad * , int , int );  /* +68 */
    gboolean (*set_bps)(TwcEss * , int , int );  /* +72 */
    GstPad * (*get_pad)(TwcEss * , TwcEssPadId , int , int );  /* +76 */
    void (*set_ccq)(TwcEss * , TwcCcQueue * );  /* +80 */
    gboolean (*open)(TwcEss * , GstBin * );  /* +84 */
    void (*discard)(TwcEss * , gboolean );  /* +88 */
};
typedef struct _TwcEssClass TwcEssClass;
struct _anon_362f2 {  /* ../I2jGstLib/TwcDpiScte35.h:53 */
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
};
struct _GstDbyEncClass {  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.h:54 */
    GstAudioEncoderClass parent_class;  /* +0 */
};
typedef struct _GstDbyEncClass GstDbyEncClass;
struct _GstVideoMixer2Pad {  /* ../I2jGstLib/TwcVideoMixerPad.h:55 */
    GstPad parent;  /* +0 */
    GstVideoInfo info;  /* +304 */
    gint xpos;  /* +416 */
    gint ypos;  /* +420 */
    guint zorder;  /* +424 */
    gdouble alpha;  /* +432 */
    GstVideoMixer2Collect * mixcol;  /* +440 */
};
typedef struct _GstVideoMixer2Pad TwcVideoMixerPad;
struct _TwcStarDataBin {  /* ../I2jGstLib/TwcStarDataBin.h:55 */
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
};
typedef struct _TwcStarDataBin TwcStarDataBin;
struct _anon_6da {  /* ../I2jGstLib/TwcGstThreadInfo.h:55 */
    GMutex * lock;  /* +0 */
    GSList * thread_infos;  /* +4 */
    TwcGstThreadPriOverride * pri_tab;  /* +8 */
};
typedef struct _anon_6da TwcGstThreadMgr;
struct _anon_1f2c01 {  /* ../I2jPipeline/PerfCounters/I2jPcMgr.c:55 */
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
};
typedef struct _anon_1f2c01 I2jPcMgr;
struct TwcA52MetaQueue_s {  /* ../I2jGstLib/TwcA52MetaQueue.h:56 */
    int numEnts;  /* +0 */
    TwcA52MetaQueueEntry * ents;  /* +4 */
    int nextAdd;  /* +8 */
    long long int nextPts;  /* +16 */
    GMutex * lock;  /* +24 */
    TwcA52MetaQueueSrc * mainSrc;  /* +28 */
    TwcA52MetaQueueSrc * winSrcs;  /* +32 */
    TwcA52b_bsi_t lastData;  /* +36 */
    int numAdded;  /* +68 */
};
typedef struct TwcA52MetaQueue_s TwcA52MetaQueue;
struct TwcCcQueue_s {  /* ../I2jGstLib/TwcCcQueue.h:56 */
    int numEnts;  /* +0 */
    TwcCcQueueEntry * ents;  /* +4 */
    int nextAdd;  /* +8 */
    long long int nextPts;  /* +16 */
    GMutex * lock;  /* +24 */
    TwcCcQueueSrc * mainSrc;  /* +28 */
    TwcCcQueueSrc * winSrcs;  /* +32 */
};
typedef struct TwcCcQueue_s TwcCcQueue;
struct _TwcHdSdOutMgr {  /* ../I2jGstLib/TwcHdSdOutMgr.h:56 */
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
};
typedef struct _TwcHdSdOutMgr TwcHdSdOutMgr;
struct _bitstate_s {  /* ../I2jGstLib/TwcA52b.c:56 */
    unsigned char * nb;  /* +0 */
    unsigned int be;  /* +4 */
    unsigned char bcnt;  /* +8 */
};
typedef struct _bitstate_s _bitstate_t;
struct I2JPipelineDataPid_s {  /* ../I2jPipeline/I2JPipeline.h:57 */
    I2JPipelineDataPid * next;  /* +0 */
    short unsigned int pid;  /* +4 */
    int numFilters;  /* +8 */
    TwcTsMpeFilter * filters;  /* +12 */
};
typedef struct I2JPipelineDataPid_s I2JPipelineDataPid;
struct TsiiUserFrameHeaderStruct {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:57 */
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
};
typedef struct TsiiUserFrameHeaderStruct TsiiUserFrameHeader;
struct TwcLog_s {  /* ../I2jGstLib/TwcLog.h:57 */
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
    int (*extLogger)(guint8 * , const char * , void ...);  /* +80 */
    guint8 * extLoggerPtr;  /* +84 */
    HANDLE timerThreadHandle;  /* +88 */
    DWORD timerThreadID;  /* +92 */
    FILE * stdout_file;  /* +96 */
    FILE * stderr_file;  /* +100 */
    TwcLogStdIo sio_out;  /* +104 */
    TwcLogStdIo sio_err;  /* +136 */
    int numFileLogs;  /* +168 */
};
typedef struct TwcLog_s TwcLog;
struct _MpegTSParsePad {  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:57 */
    GstPad * pad;  /* +0 */
    gint program_number;  /* +4 */
    MpegTSParseProgram * program;  /* +8 */
    gboolean pushed;  /* +12 */
    GstFlowReturn flow_return;  /* +16 */
};
typedef struct _MpegTSParsePad MpegTSParsePad;
struct _GstLiveAdder {  /* ../I2jGstLib/TwcAudioMixer.h:58 */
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
};
typedef struct _GstLiveAdder TwcAudioMixer;
struct _GstTSDemux {  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:58 */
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
};
typedef struct _GstTSDemux TwcGstTSDemux;
struct _anon_d96a {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:59 */
    TwcShmRpcRqBase base;  /* +0 */
    unsigned char timeSource;  /* +16 */
    unsigned char timerOp;  /* +17 */
    unsigned char nu1[2];  /* +18 */
    unsigned int time;  /* +20 */
    unsigned int handle;  /* +24 */
};
typedef struct _anon_d96a TwcShmRpcTimerRqInfo;
struct _anon_19f4d8 {  /* ../I2jGstLib/mpegtsdemux/pesparse.h:59 */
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
};
typedef struct _anon_19f4d8 PESHeader;
struct _anon_1bd0a6 {  /* ../I2jPipeline/I2jHealthMon.h:59 */
    int latestIx;  /* +0 */
    int n;  /* +4 */
    I2jHealthMonSample samples[2];  /* +8 */
};
typedef struct _anon_1bd0a6 I2jHealthMonSampler;
struct TwcTsPhMpeUdp_s {  /* ../I2jGstLib/TwcTsSrc.h:60 */
    struct TwcTsPktHandler_s base;  /* +0 */
    TwcTsSrc * src;  /* +8 */
    TwcTsMpeUdp mpe_udp;  /* +12 */
    guint16 pid;  /* +144 */
    TwcTsPhMpeUdp * next;  /* +148 */
};
typedef struct TwcTsPhMpeUdp_s TwcTsPhMpeUdp;
struct _TwcUDPSinkClass {  /* ../I2jGstLib/TwcUDPSink.h:62 */
    GstBaseSinkClass parent_class;  /* +0 */
};
typedef struct _TwcUDPSinkClass TwcUDPSinkClass;
struct _MpegTSBaseStream {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:63 */
    guint16 pid;  /* +0 */
    guint8 stream_type;  /* +2 */
    GstStructure * stream_info;  /* +4 */
    TwcMpegTSDemuxBaseProgram * base_pgm;  /* +8 */
};
typedef struct _MpegTSBaseStream TwcMpegTSDemuxBaseStream;
struct _anon_182610 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:66 */
    guint continuity_counter;  /* +0 */
    guint8 * section_data;  /* +4 */
    guint section_length;  /* +8 */
    guint section_allocated;  /* +12 */
    guint16 section_offset;  /* +16 */
    guint8 section_table_id;  /* +18 */
    GSList * subtables;  /* +20 */
    guint64 offset;  /* +24 */
};
typedef struct _anon_182610 MpegTSPacketizerStream;
struct _GstInputSelector {  /* ../I2jGstLib/TwcInputSelector.h:68 */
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
};
typedef struct _GstInputSelector TwcInputSelector;
struct _anon_70b2 {  /* ../I2jGstLib/TwcTsToUdp.c:69 */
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
};
typedef struct _anon_70b2 TwcTsMpe_IpHdr;
struct _anon_ef4d8 {  /* ../I2jGstLib/TwcNielsenEncoder.c:69 */
    const char * gst_name;  /* +0 */
    TwcNielsenEnc_SampFmt sampFmt;  /* +4 */
    gint8 sig_bytes;  /* +8 */
    gint8 bytes_per_chan;  /* +9 */
};
typedef struct _anon_ef4d8 GstToNielFmtEnt;
struct _TwcTsMuxEss {  /* ../I2jGstLib/TwcTsMuxEss.h:70 */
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
};
typedef struct _TwcTsMuxEss TwcTsMuxEss;
struct _anon_819a {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 */
    int numFrames;  /* +0 */
    int frameSize;  /* +4 */
    int vidWidth;  /* +8 */
    int vidHeight;  /* +12 */
    int vidOffset;  /* +16 */
    int audOffset;  /* +20 */
    int audChans;  /* +24 */
    volatile int [2] ready;  /* +28 */
    TwcVizGstTimestamp timestamp[2];  /* +40 */
    TwcShmQueueMcb frameQMcb;  /* +72 */
    int fastMode;  /* +108 */
    int totVizFrames;  /* +112 */
    int vizConnects;  /* +116 */
    int vizDups;  /* +120 */
};
typedef struct _anon_819a TwcVizGstShm;
struct _anon_da03 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:70 */
    TwcShmRpcTimerRqInfo tmrBase;  /* +0 */
    unsigned int expTime;  /* +28 */
};
typedef struct _anon_da03 TwcShmRpcTimerRqInfoExt;
struct _TwcBarAvBinClass {  /* ../I2jGstLib/TwcBarAvBin.h:71 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcBarAvBin * );  /* +68 */
};
typedef struct _TwcBarAvBinClass TwcBarAvBinClass;
struct _anon_8062 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71 */
    HANDLE ghMutex;  /* +0 */
    char * name;  /* +4 */
    HANDLE hThread;  /* +8 */
    int oldPri;  /* +12 */
};
typedef struct _anon_8062 TwcShmMutex;
struct _GstVideoMixer2PadClass {  /* ../I2jGstLib/TwcVideoMixerPad.h:72 */
    GstPadClass parent_class;  /* +0 */
};
typedef struct _GstVideoMixer2PadClass TwcVideoMixerPadClass;
struct _MpegTSBaseProgram {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:73 */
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
};
typedef struct _MpegTSBaseProgram TwcMpegTSDemuxBaseProgram;
struct _TwcTsSrc {  /* ../I2jGstLib/TwcTsSrc.h:73 */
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
};
typedef struct _TwcTsSrc TwcTsSrc;
struct _anon_b4288 {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:73 */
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
};
typedef struct _anon_b4288 TwcPrcPlayerStream;
struct _anon_17a739 {  /* ../I2jGstLib/TwcTsPgmMgr.h:73 */
    TwcTsEsSrc * tsEsSrc;  /* +0 */
};
typedef struct _anon_17a739 TwcTsPgmMgrTsPrms;
struct _GstVideoMixer2 {  /* ../I2jGstLib/TwcVideoMixer.h:74 */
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
};
typedef struct _GstVideoMixer2 TwcVideoMixer;
struct _TwcDbyDecClass {  /* ../I2jGstLib/TwcDbyDec.h:74 */
    GstAudioDecoderClass parent_class;  /* +0 */
};
typedef struct _TwcDbyDecClass TwcDbyDecClass;
struct TsiiUserFrameStruct {  /* ../../../../../../common/src/messages/tsii_user_msg_structure.h:75 */
    TsiiUserFrameHeader header;  /* +0 */
    uint8_t pad1[464];  /* +48 */
    uint8_t video[691200];  /* +512 */
    uint8_t audio[12816];  /* +691712 */
    uint8_t data[1024];  /* +704528 */
    uint8_t sap[12816];  /* +705552 */
    uint8_t pad2[2528];  /* +718368 */
};
typedef struct TsiiUserFrameStruct TsiiUserFrame;
struct _TwcEncoderOutMgr {  /* ../I2jGstLib/TwcEncoderOutMgr.h:75 */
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
};
typedef struct _TwcEncoderOutMgr TwcEncoderOutMgr;
struct _TwcTsEsSrc {  /* ../I2jGstLib/TwcTsEsSrc.h:75 */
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
};
typedef struct _TwcTsEsSrc TwcTsEsSrc;
struct _TwcCirrusSinkClass {  /* ../I2jGstLib/TwcCirrusSink.h:76 */
    GstBaseSinkClass parent_class;  /* +0 */
    void (*handoff)(GstElement * , GstBuffer * , GstPad * );  /* +400 */
    void (*preroll_handoff)(GstElement * , GstBuffer * , GstPad * );  /* +404 */
};
typedef struct _TwcCirrusSinkClass TwcCirrusSinkClass;
struct _anon_6a6f8 {  /* ../I2jGstLib/TwcDpiScte35.c:76 */
    unsigned char descriptor_loop_length[2];  /* +0 */
    unsigned char CRC_32[4];  /* +2 */
};
typedef struct _anon_6a6f8 scte35_splice_info_section_trailer;
struct _anon_b486e {  /* ../I2jGstLib/prc/TwcPrcMgr.h:76 */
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
};
typedef struct _anon_b486e TwcPrcMgr;
struct _GstQueueSize {  /* ../I2jGstLib/TwcQueue.h:78 */
    guint buffers;  /* +0 */
    guint bytes;  /* +4 */
    guint64 time;  /* +8 */
};
typedef struct _GstQueueSize GstQueueSize;
struct _TwcLocalOutMgrClass {  /* ../I2jGstLib/TwcLocalOutMgr.h:80 */
    TwcOutMgrClass parent_class;  /* +0 */
    int inst_no;  /* +100 */
};
typedef struct _TwcLocalOutMgrClass TwcLocalOutMgrClass;
struct _anon_36c93 {  /* ../I2jGstLib/TwcCcQueue.h:80 */
    TwcCcQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    int rmSlotIx[5];  /* +16 */
    int rmIx;  /* +36 */
};
typedef struct _anon_36c93 TwcCcQueueConsumer;
struct TwcTsPgmMgrTs_s {  /* ../I2jGstLib/TwcTsPgmMgr.h:81 */
    TwcTsPgmMgr * pgmMgr;  /* +0 */
    TwcTsEsSrc * tsEsSrc;  /* +4 */
    TwcTsPgmMgrPgm * pgmsx;  /* +8 */
    int numPgms;  /* +12 */
};
typedef struct TwcTsPgmMgrTs_s TwcTsPgmMgrTs;
struct _anon_daa17 {  /* ../I2jGstLib/TwcTsMpe.h:81 */
    int sockTxBufLen;  /* +0 */
    int ttl;  /* +4 */
    int sock;  /* +8 */
    int numGoodTx;  /* +12 */
    int bitsGoodTx;  /* +16 */
    GHashTable * destStats;  /* +20 */
};
typedef struct _anon_daa17 TwcTsMpeTx;
struct _TwcCirrusOutMgrClass {  /* ../I2jGstLib/TwcCirrusOutMgr.h:83 */
    TwcOutMgrClass parent_class;  /* +0 */
};
typedef struct _TwcCirrusOutMgrClass TwcCirrusOutMgrClass;
struct _TwcFrameMux {  /* ../I2jGstLib/TwcFrameMux.h:83 */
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
};
typedef struct _TwcFrameMux TwcFrameMux;
struct _anon_20fdd {  /* ../I2jGstLib/TwcA52MetaQueue.h:86 */
    TwcA52MetaQueue * master;  /* +0 */
    int lastIx;  /* +4 */
    long long int lastPts;  /* +8 */
    long long int delayNs;  /* +16 */
};
typedef struct _anon_20fdd TwcA52MetaQueueConsumer;
struct _MpegTSPacketizer2 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:87 */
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
};
typedef struct _MpegTSPacketizer2 TwcMpegTSDemuxPacketizer2;
struct _TwcStarDataBinClass {  /* ../I2jGstLib/TwcStarDataBin.h:88 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcStarDataBin * );  /* +68 */
};
typedef struct _TwcStarDataBinClass TwcStarDataBinClass;
struct _anon_7193 {  /* ../I2jGstLib/TwcTsToUdp.c:89 */
    unsigned char srcPort[2];  /* +0 */
    unsigned char dstPort[2];  /* +2 */
    unsigned char len[2];  /* +4 */
    unsigned char checkSum[2];  /* +6 */
};
typedef struct _anon_7193 TwcTsMpe_UdpHdr;
struct _PERF_COUNTERSET_INSTANCE {  /* ../I2jPipeline/PerfCounters/perflib.h:92 */
    GUID CounterSetGuid;  /* +0 */
    ULONG dwSize;  /* +16 */
    ULONG InstanceId;  /* +20 */
    ULONG InstanceNameOffset;  /* +24 */
    ULONG InstanceNameSize;  /* +28 */
};
typedef struct _PERF_COUNTERSET_INSTANCE PERF_COUNTERSET_INSTANCE;
struct _GstQueue {  /* ../I2jGstLib/TwcQueue.h:95 */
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
};
typedef struct _GstQueue TwcQueue;
struct _anon_9a08 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95 */
    CRITICAL_SECTION critSect;  /* +0 */
    HANDLE hThread;  /* +24 */
    int oldPri;  /* +28 */
};
typedef struct _anon_9a08 TwcLocalMutex;
struct _GstTSDemuxClass {  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:96 */
    TwcMpegTSDemuxBaseClass parent_class;  /* +0 */
};
typedef struct _GstTSDemuxClass TwcGstTSDemuxClass;
struct _TwcFileDecodeBinClass {  /* ../I2jGstLib/TwcFileDecodeBin.h:96 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcFileDecodeBin * );  /* +68 */
};
typedef struct _TwcFileDecodeBinClass TwcFileDecodeBinClass;
struct _GstInputSelectorClass {  /* ../I2jGstLib/TwcInputSelector.h:97 */
    GstElementClass parent_class;  /* +0 */
    gint64 (*block)(TwcInputSelector * );  /* +248 */
};
typedef struct _GstInputSelectorClass TwcInputSelectorClass;
struct _GstLiveAdderPadPrivate {  /* ../I2jGstLib/TwcAudioMixer.c:98 */
    GstSegment segment;  /* +0 */
    gboolean eos;  /* +104 */
    GstClockTime expected_timestamp;  /* +112 */
};
typedef struct _GstLiveAdderPadPrivate GstLiveAdderPadPrivate;
struct _anon_71fa {  /* ../I2jGstLib/TwcTsToUdp.c:100 */
    unsigned char tpHdr[4];  /* +0 */
    unsigned char sof;  /* +4 */
    unsigned char ethDst[6];  /* +5 */
    unsigned char ethSrc[6];  /* +11 */
    TwcTsToUdp_IpHdr ipHdr;  /* +17 */
    TwcTsToUdp_UdpHdr udpHdr;  /* +37 */
};
typedef struct _anon_71fa TwcTsToUdp_Hdrs;
struct _anon_e03c0 {  /* ../I2jGstLib/TwcTsMpe.c:101 */
    unsigned char tpHdr[4];  /* +0 */
    unsigned char sof;  /* +4 */
    unsigned char ethDst[6];  /* +5 */
    unsigned char ethSrc[6];  /* +11 */
    TwcTsMpe_IpHdr ipHdr;  /* +17 */
    TwcTsMpe_UdpHdr udpHdr;  /* +37 */
};
typedef struct _anon_e03c0 TwcTsMpe_Hdrs;
struct _anon_dc1c {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:104 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcFilePlayerFlags flags;  /* +16 */
    unsigned int id;  /* +20 */
    char filePath[256];  /* +24 */
    TwcShmRpcFilePlayerFmt fmt;  /* +280 */
    TwcShmRpcFilePlayerEnc enc;  /* +284 */
    int bcstPgm;  /* +288 */
    unsigned int vitcStart;  /* +292 */
    unsigned int vitcEnd;  /* +296 */
};
typedef struct _anon_dc1c TwcShmRpcPlayFileRqInfo;
struct _TwcTsPgmMgr {  /* ../I2jGstLib/TwcTsPgmMgr.h:105 */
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
};
typedef struct _TwcTsPgmMgr TwcTsPgmMgr;
struct TwcPrcPlayer_s {  /* ../I2jGstLib/prc/TwcPrcPlayer.h:106 */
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
};
typedef struct TwcPrcPlayer_s TwcPrcPlayer;
struct _TwcTsDecodeBinClass {  /* ../I2jGstLib/TwcTsDecodeBin.h:106 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcTsDecodeBin * );  /* +68 */
};
typedef struct _TwcTsDecodeBinClass TwcTsDecodeBinClass;
struct VideoGetParamsStruct {  /* ../../../../../../pc/src/common/tsii_ioctl.h:109 */
    UCHAR handle;  /* +0 */
    PTsiiUserFrame uFrame;  /* +4 */
};
typedef struct VideoGetParamsStruct VideoGetParams;
struct _anon_85203 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:110 */
    gint64 ts;  /* +0 */
    guint8 * data;  /* +8 */
    guint8 * user_data;  /* +12 */
};
typedef struct _anon_85203 TsMuxOutBuf;
struct _anon_1bd351 {  /* ../I2jPipeline/I2jHealthMon.h:110 */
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
};
typedef struct _anon_1bd351 I2jHealthMon;
struct _TwcTsMuxEssClass {  /* ../I2jGstLib/TwcTsMuxEss.h:111 */
    TwcEssClass parent_class;  /* +0 */
};
typedef struct _TwcTsMuxEssClass TwcTsMuxEssClass;
struct a53_TWCVITC_s {  /* ../I2jGstLib/TwcMpeg.c:111 */
    unsigned char tv_frame_units;  /* +0, bitfield */
    unsigned char marker_bit0;  /* +0, bitfield */
    unsigned char tv_frame_tens;  /* +1, bitfield */
    unsigned char marker_bit1;  /* +1, bitfield */
    unsigned char marker_bit2;  /* +2, bitfield */
    unsigned char drop_frame_flag;  /* +2, bitfield */
    unsigned char color_frame_flag;  /* +2, bitfield */
    unsigned char marker_bit4;  /* +3, bitfield */
    unsigned char tv_seconds_units;  /* +3, bitfield */
    unsigned char marker_bit3;  /* +3, bitfield */
    unsigned char field_phase_flag;  /* +4, bitfield */
    unsigned char tv_seconds_tens;  /* +4, bitfield */
    unsigned char marker_bit5;  /* +4, bitfield */
    unsigned char tv_minutes_units_hi;  /* +5, bitfield */
    unsigned char marker_bit6;  /* +5, bitfield */
    unsigned char marker_bit8;  /* +6, bitfield */
    unsigned char tv_minutes_units_lo;  /* +6, bitfield */
    unsigned char marker_bit7;  /* +6, bitfield */
    unsigned char marker_bit10;  /* +7, bitfield */
    unsigned char tv_minutes_ten;  /* +7, bitfield */
    unsigned char marker_bits9;  /* +7, bitfield */
    unsigned char tv_hours_units;  /* +8, bitfield */
    unsigned char marker_bit11;  /* +8, bitfield */
    unsigned char marker_bit12;  /* +9 */
    unsigned char markerbit13;  /* +10, bitfield */
    unsigned char tv_hours_tens;  /* +10, bitfield */
    unsigned char crc;  /* +11, bitfield */
    unsigned char markerbit14;  /* +11, bitfield */
};
typedef struct a53_TWCVITC_s a53_TWCVITC_t;
struct _TSDemuxStream {  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:112 */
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
};
typedef struct _TSDemuxStream TSDemuxStream;
struct _TwcVizGstClient {  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:112 */
    TwcVizGstClientRole role;  /* +0 */
    TwcVizGstShm * shm;  /* +4 */
    TwcShmMemory shrMem;  /* +8 */
    TwcShmMutex shmMutex;  /* +20 */
    TwcShmEvent lclEvent;  /* +36 */
    TwcShmEvent rmtEvent;  /* +44 */
    unsigned char * frames;  /* +52 */
    TwcShmMemory framesShrMem;  /* +56 */
    TwcShmQueueCcb frameQCcb;  /* +68 */
};
typedef struct _TwcVizGstClient TwcVizGstClient;
struct _TwcEsDecodeBinClass {  /* ../I2jGstLib/TwcEsDecodeBin.h:114 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcEsDecodeBin * );  /* +68 */
};
typedef struct _TwcEsDecodeBinClass TwcEsDecodeBinClass;
struct _MpegTSBase {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:115 */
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
};
typedef struct _MpegTSBase TwcMpegTSDemuxBase;
struct _anon_80c2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
};
typedef struct _anon_80c2 TwcShmEvent;
struct _MpegTSPacketizer2Class {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:119 */
    GObjectClass object_class;  /* +0 */
};
typedef struct _MpegTSPacketizer2Class TwcMpegTSDemuxPacketizer2Class;
struct _anon_e01df {  /* ../I2jGstLib/TwcTsMpe.h:119 */
    int numPkts;  /* +0 */
    gint64 numBytes;  /* +8 */
};
typedef struct _anon_e01df TwcTsMpeTxDestStats;
struct TsMuxSection {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:121 */
    TsMuxPacketInfo pi;  /* +0 */
    guint8 data[4096];  /* +304 */
};
struct _anon_182715 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:124 */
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
};
typedef struct _anon_182715 MpegTSPacketizerPacket;
struct TsMuxPacketInfo {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:127 */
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
};
struct _TwcTsEsSrcClass {  /* ../I2jGstLib/TwcTsEsSrc.h:127 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcTsEsSrc * );  /* +68 */
};
typedef struct _TwcTsEsSrcClass TwcTsEsSrcClass;
struct _anon_daaa3 {  /* ../I2jGstLib/TwcTsMpe.h:128 */
    const char * fileName;  /* +0 */
    FILE * file;  /* +4 */
    int hdrSent;  /* +8 */
};
typedef struct _anon_daaa3 TwcTsMpePcapTx;
struct _anon_852c8 {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:130 */
    gchar * dpi_pids_string;  /* +0 */
    gint dpi_num_pids;  /* +4 */
    gint dpi_pids[8];  /* +8 */
};
typedef struct _anon_852c8 TsMuxDpiPids;
struct TwcMpegTsMux {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:137 */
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
};
struct TsMuxProgram {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:138 */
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
};
struct _anon_80fe {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143 */
    HANDLE handle;  /* +0 */
    char * name;  /* +4 */
    unsigned char * mem;  /* +8 */
};
typedef struct _anon_80fe TwcShmMemory;
struct _anon_18283a {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:143 */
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
};
typedef struct _anon_18283a MpegTSPacketizerSection;
struct _GstVideoMixer2Collect {  /* ../I2jGstLib/TwcVideoMixer.c:144 */
    GstCollectData collect;  /* +0 */
    TwcVideoMixerPad * mixpad;  /* +144 */
    GstBuffer * queued;  /* +148 */
    GstBuffer * buffer;  /* +152 */
    GstClockTime start_time;  /* +160 */
    GstClockTime end_time;  /* +168 */
};
typedef struct _GstVideoMixer2Collect GstVideoMixer2Collect;
struct _anon_deba {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:147 */
    TwcShmRpcRqBase base;  /* +0 */
    TwcShmRpcSwitchProgramRc rc;  /* +16 */
    TwcShmRpcSwitchProgramFlags flags;  /* +20 */
    unsigned int switchTime;  /* +24 */
    int nielId;  /* +28 */
    int bcstId;  /* +32 */
};
typedef struct _anon_deba TwcShmRpcSwitchProgramRqInfo;
struct _anon_6a77d {  /* ../I2jGstLib/TwcDpiScte35.c:153 */
    unsigned char splice_event_id[4];  /* +0 */
    unsigned char reserved1;  /* +4, bitfield */
    unsigned char splice_event_cancel_indicator;  /* +4, bitfield */
    unsigned char reserved2;  /* +5, bitfield */
    unsigned char splice_immediate_flag;  /* +5, bitfield */
    unsigned char duration_flag;  /* +5, bitfield */
    unsigned char program_splice_flag;  /* +5, bitfield */
    unsigned char out_of_network_indicator;  /* +5, bitfield */
};
typedef struct _anon_6a77d scte35_splice_insert_hdr;
struct _TwcTsPgmMgrClass {  /* ../I2jGstLib/TwcTsPgmMgr.h:155 */
    GObjectClass parent_class;  /* +0 */
    gboolean (*open)(TwcTsPgmMgr * );  /* +68 */
};
typedef struct _TwcTsPgmMgrClass TwcTsPgmMgrClass;
struct TsMuxStream {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:156 */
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
};
struct _TwcFrameMuxPadData {  /* ../I2jGstLib/TwcFrameMux.h:157 */
    GstCollectData collect;  /* +0 */
    gint pad_type;  /* +144 */
    GstClockTime pts;  /* +152 */
};
typedef struct _TwcFrameMuxPadData TwcFrameMuxPadData;
struct _GstQueueClass {  /* ../I2jGstLib/TwcQueue.h:158 */
    GstElementClass parent_class;  /* +0 */
    void (*underrun)(TwcQueue * );  /* +248 */
    void (*running)(TwcQueue * );  /* +252 */
    void (*overrun)(TwcQueue * );  /* +256 */
    void (*pushing)(TwcQueue * );  /* +260 */
};
typedef struct _GstQueueClass TwcQueueClass;
struct _anon_18d802 {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:160 */
    guint8 table_id;  /* +0 */
    guint16 subtable_extension;  /* +2 */
    guint8 version_number;  /* +4 */
    guint32 crc;  /* +8 */
};
typedef struct _anon_18d802 MpegTSPacketizerStreamSubtable;
union _anon_df4a {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:162 */
    TwcShmRpcRqBase base;  /* +None */
    TwcShmRpcTimerRqInfo timer;  /* +None */
    TwcShmRpcTimerRqInfoExt timerExt;  /* +None */
    TwcShmRpcPlayFileRqInfo playFile;  /* +None */
    TwcShmRpcSwitchProgramRqInfo switchProgram;  /* +None */
};
typedef union _anon_df4a TwcShmRpcRq;
struct I2JPipeline_s {  /* ../I2jPipeline/I2JPipeline.h:163 */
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
};
typedef struct I2JPipeline_s I2JPipeline;
struct TsMux {  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:166 */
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
};
struct _anon_6a837 {  /* ../I2jGstLib/TwcDpiScte35.c:166 */
    unsigned char unique_program_id[2];  /* +0 */
    unsigned char avail_num;  /* +2 */
    unsigned char avails_expected;  /* +3 */
};
typedef struct _anon_6a837 scte35_splice_insert_trailer;
struct _MpegTSBaseClass {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.h:169 */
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
};
typedef struct _MpegTSBaseClass TwcMpegTSDemuxBaseClass;
struct _anon_869b0 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:169 */
    GstMapInfo map_info;  /* +0 */
    GstBuffer * buffer;  /* +52 */
    TwcMpegTsMux * mux;  /* +56 */
    MpegTsPadData * pad_data;  /* +60 */
};
typedef struct _anon_869b0 StreamData;
struct _GstSelectorPad {  /* ../I2jGstLib/TwcInputSelector.c:170 */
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
};
typedef struct _GstSelectorPad TwcSelectorPad;
struct TwcShmRpcLe_s {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:176 */
    TwcShmRpcLe * next;  /* +0 */
    TwcShmRpcLe * prev;  /* +4 */
};
typedef struct TwcShmRpcLe_s TwcShmRpcLe;
struct _MpegTSPCR {  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:178 */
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
};
typedef struct _MpegTSPCR MpegTSPCR;
struct _anon_1a652c {  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:183 */
    GHashTableIter program_iter;  /* +0 */
    GList * stream_list;  /* +24 */
    TwcMpegTSDemuxBaseProgram * program;  /* +28 */
    TSDemuxStream * stream;  /* +32 */
};
typedef struct _anon_1a652c TsDemuxProgIter;
struct _anon_6a88e {  /* ../I2jGstLib/TwcDpiScte35.c:187 */
    unsigned char pts1;  /* +0, bitfield */
    unsigned char nu1;  /* +0, bitfield */
    unsigned char time_specified_flag;  /* +0, bitfield */
    unsigned char pts0[4];  /* +1 */
};
typedef struct _anon_6a88e scte35_splice_time;
struct TwcShmPipeServer_s {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:188 */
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
};
typedef struct TwcShmPipeServer_s TwcShmPipeServer;
struct TwcShmRpcRqLe_s {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:190 */
    TwcShmRpcLe links;  /* +0 */
    TwcShmRpcRq rq;  /* +8 */
};
typedef struct TwcShmRpcRqLe_s TwcShmRpcRqLe;
struct _TwcDbyDecPriv {  /* ../I2jGstLib/TwcDbyDec.c:190 */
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
};
typedef struct _TwcDbyDecPriv TwcDbyDecPriv;
struct _GstSelectorPadCachedBuffer {  /* ../I2jGstLib/TwcInputSelector.c:193 */
    GstBuffer * buffer;  /* +0 */
    GstSegment segment;  /* +8 */
};
typedef struct _GstSelectorPadCachedBuffer GstSelectorPadCachedBuffer;
struct _GstSelectorPadClass {  /* ../I2jGstLib/TwcInputSelector.c:199 */
    GstPadClass parent;  /* +0 */
};
typedef struct _GstSelectorPadClass TwcSelectorPadClass;
struct _anon_e04f {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:200 */
    TwcShmRpcRqLe * free;  /* +0 */
    int rqId;  /* +4 */
    int mallocs;  /* +8 */
};
typedef struct _anon_e04f TwcShmRqPool;
struct _anon_bd2a9 {  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:200 */
    guint8 min_fscod;  /* +0 */
    guint8 num_chans;  /* +1 */
};
typedef struct _anon_bd2a9 TwcAc3EncConfigAcmod;
struct _anon_6a904 {  /* ../I2jGstLib/TwcDpiScte35.c:205 */
    unsigned char duration1;  /* +0, bitfield */
    unsigned char reserved;  /* +0, bitfield */
    unsigned char auto_return;  /* +0, bitfield */
    unsigned char duration0[4];  /* +1 */
};
typedef struct _anon_6a904 scte35_break_duration;
struct QueryPerformanceParamsStruct {  /* ../../../../../../pc/src/common/tsii_ioctl.h:218 */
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
};
typedef struct QueryPerformanceParamsStruct QueryPerformanceParams;
struct _anon_e0a2 {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.h:229 */
    TwcShmRpcLe head;  /* +0 */
};
typedef struct _anon_e0a2 TwcShmRpcActiveRqMgr;
struct TwcShmPipeServerRemote_s {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:246 */
    TwcShmPipeServerRemote * next;  /* +0 */
    TwcShmPipeServer * owner;  /* +4 */
    int refCount;  /* +8 */
    unsigned char * rxBuf;  /* +12 */
    HANDLE hPipe;  /* +16 */
    OVERLAPPED oRead;  /* +20 */
    long unsigned int processId;  /* +40 */
};
typedef struct TwcShmPipeServerRemote_s TwcShmPipeServerRemote;
struct TwcMpegTsMuxClass {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:262 */
    GstElementClass parent_class;  /* +0 */
};
typedef struct TwcMpegTsMuxClass TwcAudioMixerClass;
struct _anon_86164 {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:267 */
    gint64 dts;  /* +0 */
    gint64 pts;  /* +8 */
    gint len;  /* +16 */
    gint txlen;  /* +20 */
    gint type;  /* +24 */
    int late;  /* +28 */
};
typedef struct _anon_86164 MpegTsPesHist;
struct TwcShmPipeClient_s {  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:276 */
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
};
typedef struct TwcShmPipeClient_s TwcShmPipeClient;
struct MpegTsPadData {  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:281 */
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
};
struct UpdatePcrParamsStruct {  /* ../../../../../../pc/src/common/tsii_ioctl.h:284 */
    UINT64 pcr;  /* +0 */
};
typedef struct UpdatePcrParamsStruct UpdatePcrParams;
struct _anon_17d198 {  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.h:344 */
    guint n_desc;  /* +0 */
    guint8 data_length;  /* +4 */
    guint8 * data;  /* +8 */
};
typedef struct _anon_17d198 GstMPEGDescriptor;
struct _anon_1830a6 {  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:413 */
    gboolean res;  /* +0 */
    guint16 pid;  /* +4 */
};
typedef struct _anon_1830a6 PIDLookup;
struct SetCapsIterCtx {  /* ../I2jGstLib/TwcAudioMixer.c:435 */
    GstPad * pad;  /* +0 */
    GstCaps * caps;  /* +4 */
    gboolean all_valid;  /* +8 */
};
struct _anon_e044f {  /* ../I2jGstLib/TwcTsMpe.c:520 */
    char * key;  /* +0 */
    TwcTsMpeTxDestStats * s;  /* +4 */
};
typedef struct _anon_e044f TwcTsMpeTx_Se;
struct pcap_hdr_s {  /* ../I2jGstLib/TwcTsMpe.c:619 */
    guint32 magic_number;  /* +0 */
    guint16 version_major;  /* +4 */
    guint16 version_minor;  /* +6 */
    gint32 thiszone;  /* +8 */
    guint32 sigfigs;  /* +12 */
    guint32 snaplen;  /* +16 */
    guint32 network;  /* +20 */
};
typedef struct pcap_hdr_s pcap_hdr_t;
struct pcaprec_hdr_s {  /* ../I2jGstLib/TwcTsMpe.c:630 */
    guint32 ts_sec;  /* +0 */
    guint32 ts_usec;  /* +4 */
    guint32 incl_len;  /* +8 */
    guint32 orig_len;  /* +12 */
};
typedef struct pcaprec_hdr_s pcaprec_hdr_t;
struct _anon_2045bc {  /* ../I2jPipeline/I2JPipeline.c:652 */
    const char * name;  /* +0 */
    const int vidFmt;  /* +4 */
};
typedef struct _anon_2045bc I2VfEnt;
struct _anon_e05cb {  /* ../I2jGstLib/TwcTsMpe.c:677 */
    pcaprec_hdr_t h1;  /* +0 */
    guint8 mac_dst[6];  /* +16 */
    guint8 mac_src[6];  /* +22 */
    guint8 eth_typ[2];  /* +28 */
    TwcTsMpe_IpHdr ip_hdr;  /* +30 */
    TwcTsMpe_UdpHdr udp_hdr;  /* +50 */
};
typedef struct _anon_e05cb TwcTsMpe_PcapHdr;
struct _anon_2045f9 {  /* ../I2jPipeline/I2JPipeline.c:726 */
    const char * name;  /* +0 */
    int * p;  /* +4 */
    int dfltVal;  /* +8 */
    int opts;  /* +12 */
};
typedef struct _anon_2045f9 IntVarDesc;
struct _anon_f9627 {  /* ../I2jGstLib/TwcDbyDec.c:1143 */
    GstAudioFormat fmt;  /* +0 */
    int chans;  /* +4 */
    void (*pcm_copy)(TwcDbyDec * , unsigned char * );  /* +8 */
};
typedef struct _anon_f9627 TwcGstDbyCopyEnt;
typedef void (*BlendFunction)(GstVideoFrame * , gint , gint , gdouble , GstVideoFrame * );  /* ../I2jGstLib/TwcVideoMixerBlend.h:26 */
typedef void (*FillCheckerFunction)(GstVideoFrame * );  /* ../I2jGstLib/TwcVideoMixerBlend.h:27 */
typedef void (*FillColorFunction)(GstVideoFrame * , gint , gint , gint );  /* ../I2jGstLib/TwcVideoMixerBlend.h:28 */
typedef void (*GstLiveAdderFunction)(gpointer , gpointer , gint , gint , guint8 * , guint8 * );  /* ../I2jGstLib/TwcAudioMixer.h:51 */
typedef void (*MpegTsPadDataFreePrepareDataFunction)(gpointer );  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:135 */
typedef GstBuffer * (*MpegTsPadDataPrepareFunction)(GstBuffer * , MpegTsPadData * , TwcMpegTsMux * );  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:132 */
typedef void (*TsMuxAllocFunc)(TsMuxOutBuf * * , void * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:119 */
typedef void (*TsMuxStreamBufferReleaseFunc)(guint8 * , void * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:93 */
typedef gboolean (*TsMuxWriteFunc)(TsMuxOutBuf * , void * , gint64 );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:118 */
typedef void (*TwcDecodeBinCb)(unsigned char * , int , int );  /* ../I2jGstLib/TwcDecodeBin.h:80 */
typedef void (*gst_h264_parse_hook_func)(guint8 * , gint64 , gint32 , guint8 * , int );  /* ../I2jGstLib/TwcH264Sei.c:26 */

#endif
