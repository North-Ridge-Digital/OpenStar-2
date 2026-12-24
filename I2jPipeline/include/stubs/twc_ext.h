/* stubs/twc_ext.h -- SYNTAX-GATE STUB.  NOT original code and NOT an SDK.
 *
 * Declarations for the TWC headers owned by OTHER reconstruction groups
 * (TwcCcQueue.h, TwcMpeg.h, tsmux/tsmux*.h, ...), assembled from the DWARF
 * type records in include_raw/hd/types_{twc,external,prototypes,enums}.h so
 * that this group's sources can be syntax-checked before those headers
 * exist.  Struct layouts are DWARF-exact; the real headers (when the other
 * groups deliver them under include/) supersede this file.
 */
#ifndef STUB_TWC_EXT_H
#define STUB_TWC_EXT_H

#include <glib.h>
#include <gst/gst.h>

/* ======================= TwcMpeg.h ==================================== */
typedef unsigned int VITCData_t;
typedef struct CCData_s {
  unsigned char type;             /* bitfield */
  unsigned char valid;
  unsigned char rsvd;
  unsigned char payload[2];
} CCData_t;
typedef struct _VBIData {         /* TwcMpeg.h:25, size 116 */
  unsigned char vitc_count;
  unsigned char cc_count;
  unsigned char top_field_first;
  unsigned char repeat_first_field;
  VITCData_t vitc[4];
  CCData_t CCData[32];
} VBIData_t;
typedef struct _TwcPtsAndVitc {   /* TwcMpeg.h:38, size 16 */
  GstClockTime pts;
  VITCData_t vitc;
} TwcPtsAndVitc;
int TwcMpegParseUserData(VBIData_t *vbi, unsigned char *data, int flags);
/* TwcMpegParseUserDataFlags: AtscId=1, Cc=2, Vitc=4, VitcBad=8,
 * VitcTooMany=16 */
#define TwcMpegParseUserDataFlags_Cc 2

/* ======================= TwcCcQueue.h ================================= */
typedef struct TwcCcQueue_s TwcCcQueue;
typedef struct TwcCcQueueSrc_s TwcCcQueueSrc;
typedef struct _TwcCcQueueEntry {  /* TwcCcQueue.h:16, size 128 */
  gint64 pts;
  VBIData_t vbiData;
} TwcCcQueueEntry;
struct TwcCcQueueSrc_s {           /* TwcCcQueue.h:26, size 40 */
  TwcCcQueueSrc * next;
  TwcCcQueue * ccq;
  gboolean is_master;
  gboolean base_set;
  gint64 start_ts;
  gint64 stop_ts;
  gint64 base_ts;
};
struct TwcCcQueue_s {              /* TwcCcQueue.h:56, size 40 */
  int numEnts;
  TwcCcQueueEntry * ents;
  int nextAdd;
  gint64 nextPts;
  GMutex * lock;
  TwcCcQueueSrc * mainSrc;
  TwcCcQueueSrc * winSrcs;
};
typedef struct _TwcCcQueueConsumer {  /* TwcCcQueue.h:80, size 40 */
  TwcCcQueue * master;
  int lastIx;
  gint64 lastPts;
  int rmSlotIx[5];
  int rmIx;
} TwcCcQueueConsumer;
void TwcCcQueue_Init(TwcCcQueue *q, int n);
void TwcCcQueueSrc_Init(TwcCcQueueSrc *s, TwcCcQueue *q, gboolean is_master);
void TwcCcQueueSrc_Activate(TwcCcQueueSrc *s);
void TwcCcQueueSrc_Deactivate(TwcCcQueueSrc *s);
void TwcCcQueueSrc_AddVbi(TwcCcQueueSrc *s, gint64 pts, VBIData_t *vbi);
void TwcCcQueueConsumer_Init(TwcCcQueueConsumer *c, TwcCcQueue *q);
VBIData_t *TwcCcQueueConsumer_FindVbi(TwcCcQueueConsumer *c, gint64 pts);
VBIData_t *TwcCcQueueConsumer_FindVbiTsm(TwcCcQueueConsumer *c, gint64 pts);

/* ======================= TwcCcDebug.h ================================= */
typedef struct _TwcCcDebug {       /* TwcCcDebug.h:9, size 8 */
  int chan;
  int sawCC;
} TwcCcDebug;
void TwcCcDebug_Init(TwcCcDebug *d);
void TwcCcDebug_Trace(TwcCcDebug *d, char a, char b);
void TwcCcDebug_TraceRaw(VBIData_t *vbi, gint64 pts);

/* ======================= TwcA52b.h / TwcA52MetaQueue.h ================ */
typedef struct TwcA52b_ebsi_s TwcA52b_bsi_t;   /* opaque (size 32) */
typedef struct TwcA52MetaQueue_s TwcA52MetaQueue;
typedef struct TwcA52MetaQueueSrc_s TwcA52MetaQueueSrc;
typedef struct _TwcA52MetaQueueEntry {   /* size 40 */
  gint64 pts;
  TwcA52b_bsi_t metaData;
} TwcA52MetaQueueEntry;
struct TwcA52MetaQueueSrc_s {      /* TwcA52MetaQueue.h:26, size 40 */
  TwcA52MetaQueueSrc * next;
  TwcA52MetaQueue * mdq;
  gboolean is_master;
  gboolean base_set;
  gint64 start_ts;
  gint64 stop_ts;
  gint64 base_ts;
};
struct TwcA52MetaQueue_s {         /* TwcA52MetaQueue.h:56, size 72 */
  int numEnts;
  TwcA52MetaQueueEntry * ents;
  int nextAdd;
  gint64 nextPts;
  GMutex * lock;
  TwcA52MetaQueueSrc * mainSrc;
  TwcA52MetaQueueSrc * winSrcs;
  TwcA52b_bsi_t lastData;          /* +36 */
  int numAdded;
};
typedef struct _TwcA52MetaQueueConsumer {   /* size 24 */
  TwcA52MetaQueue * master;
  int lastIx;
  gint64 lastPts;
  gint64 delayNs;
} TwcA52MetaQueueConsumer;
void TwcA52MetaQueue_Init(TwcA52MetaQueue *q, int n);
void TwcA52MetaQueue_Dump(TwcA52MetaQueue *q, int n);
void TwcA52MetaQueueSrc_Init(TwcA52MetaQueueSrc *s, TwcA52MetaQueue *q,
                             gboolean is_master);
void TwcA52MetaQueueSrc_AddMd(TwcA52MetaQueueSrc *s, gint64 pts,
                              TwcA52b_bsi_t *md);
void TwcA52MetaQueueConsumer_Init(TwcA52MetaQueueConsumer *c,
                                  TwcA52MetaQueue *q);
void TwcA52MetaQueueConsumer_SetDelaySamples(TwcA52MetaQueueConsumer *c,
                                             int n);
TwcA52b_bsi_t *TwcA52MetaQueueConsumer_FindMd(TwcA52MetaQueueConsumer *c,
                                              gint64 pts);

/* ======================= TwcA52MdCapture.h ============================ */
typedef struct _TwcA52MdCapture {   /* TwcA52MdCapture.h:14, size 56 */
  GstElement * audioParser;
  TwcA52MetaQueueSrc * mdQueueSrc;
  TwcA52b_bsi_t metaData;          /* +8 */
  gint64 next_pts;
  int trace_level;
  int num_meta;
} TwcA52MdCapture;
void TwcA52MdCapture_Init(TwcA52MdCapture *c, TwcA52MetaQueueSrc *src);
void TwcA52MdCapture_Start(TwcA52MdCapture *c, GstElement *parser);
void TwcA52MdCapture_Destroy(TwcA52MdCapture *c);

/* ======================= TwcH264Sei.h ================================= */
typedef struct _TwcH264Sei {       /* TwcH264Sei.h:27, size 184 */
  VBIData_t vbi;
  TwcPtsAndVitc curPtsAndVitc;
  GstClockTime pts_last_frame;
  int fields;
  GstElement * videoParser;
  GMutex * lock;
  int trace_level;
  int num_vitc;
  int num_cc;
  TwcCcQueueSrc * ccQueueSrc;
  TwcCcDebug ccDebug;
} TwcH264Sei;
void TwcH264Sei_Init(TwcH264Sei *s, TwcCcQueueSrc *src);
void TwcH264Sei_Destroy(TwcH264Sei *s);
void TwcH264Sei_Start(TwcH264Sei *s, GstElement *parser);

/* ======================= TwcDecodeBin.h =============================== */
typedef enum _TwcDecodeBinIn {
  TwcDecodeBinIn_Decode = 16, TwcDecodeBinIn_File = 16,
  TwcDecodeBinIn_Udp = 17, TwcDecodeBinIn_Bars = 2, TwcDecodeBinIn_Yuv = 3,
  TwcDecodeBinIn_None = 4, TwcDecodeBinIn_ = 5
} TwcDecodeBinIn;
typedef enum _TwcDecodeBinUse {
  TwcDecodeBinUse_BcstUdp = 0, TwcDecodeBinUse_BcstFile = 1,
  TwcDecodeBinUse_Prc = 2, TwcDecodeBinUse_Mosaic = 3, TwcDecodeBinUse_ = 4
} TwcDecodeBinUse;
typedef enum _TwcDecodeBinInOpt {
  TwcDecodeBinInOpt_UseTsSrc = 1, TwcDecodeBinInOpt_UseDolbyAc3 = 2,
  TwcDecodeBinInOpt_FillGaps = 4, TwcDecodeBinInOpt_ = 5
} TwcDecodeBinInOpt;
typedef enum _TwcDecodeBinCbe {
  TwcDecodeBinCbe_VideoPadLinked = 0, TwcDecodeBinCbe_AudioPadLinked = 1,
  TwcDecodeBinCbe_DpiPadLinked = 2, TwcDecodeBinCbe_PadUnlinked = 3,
  TwcDecodeBinCbe_ = 4
} TwcDecodeBinCbe;
typedef enum _TwcDecodeBinPt {
  TwcDecodeBinPt_Video = 0, TwcDecodeBinPt_Audio = 1, TwcDecodeBinPt_Dpi = 2,
  TwcDecodeBinPt_ = 3
} TwcDecodeBinPt;
typedef enum _TwcDecodeBinTrace {
  TwcDecodeBinTrace_LinkPads = 1, TwcDecodeBinTrace_ = 2
} TwcDecodeBinTrace;
typedef void (*TwcDecodeBinCb)(unsigned char *, int, int);
void TwcDecodeBinPadTypeAndPidFromName(gchar *name, TwcDecodeBinPt *pt,
                                       int *pid);

/* ======================= TwcTsMpe.h / TwcTsSrc.h ====================== */
typedef struct _TwcTsMpeFilter {   /* TwcTsMpe.h:12, size 12 */
  unsigned int mc_bgn;
  unsigned int mc_end;
  unsigned short port_bgn;
  unsigned short port_end;
} TwcTsMpeFilter;
typedef struct _TwcTsSrc TwcTsSrc;   /* full struct in TwcTsSrc.h (unused) */
void twc_ts_src_install_udp_data_pid(TwcTsSrc *src, int pid,
                                     TwcTsMpeFilter *filters, int n);

/* ======================= TwcSys.h / TwcVitc.h ========================= */
typedef struct _TwcVizGstClient TwcVizGstClient;
void TwcSys_RemoveDeadThreads(void);
int  TwcSys_GetVitcPts(void *sysTs, void *unused, gboolean b);
unsigned int vitcToSerialTc(unsigned int vitc, int drop);
unsigned int serialTcToVitc(unsigned int stc, int drop);

/* ======================= TwcFrameTestData.h =========================== */
typedef enum _TwcFrameTestDataGen {
  TwcFrameTestDataGen_Cc = 1, TwcFrameTestDataGen_Vitc = 2,
  TwcFrameTestDataGen_Gpi = 4, TwcFrameTestDataGen_All = 255,
  TwcFrameTestDataGen_ = 256
} TwcFrameTestDataGen;
typedef struct _CcTestRec {        /* TwcFrameTestData.h:9, size 3 */
  unsigned char dly, c1, c2;
} CcTestRec;
typedef struct _TwcFrameTestData {  /* TwcFrameTestData.h:32, size 16 */
  TwcFrameTestDataGen genFlags;
  int frameNo;
  int ccTestRecNo;
  CcTestRec ccCurTestRec;
} TwcFrameTestData;
void TwcFrameTestData_Init(TwcFrameTestData *t);
void TwcFrameTestData_Gen(TwcFrameTestData *t, void *hdr);

/* ======================= TwcVizGst.h / TwcShmIpc.h ==================== */
typedef struct _TwcVizGstTimestamp {   /* TwcVizGst.h:13, size 16 */
  gint64 pts;
  int vitc;
  int vitcSn;
} TwcVizGstTimestamp;
typedef enum _TwcVizGstAudFmt {
  TwcVizGstAudFmt_22 = 0, TwcVizGstAudFmt_62_lr = 1,
  TwcVizGstAudFmt_62_dmx = 2, TwcVizGstAudFmt_66 = 3,
  TwcVizGstAudFmt_26 = 4, TwcVizGstAudFmt_ = 5
} TwcVizGstAudFmt;
typedef struct _TwcVizGstFrameHeader {  /* TwcVizGst.h:39, size 48 */
  TwcVizGstTimestamp timeStamp;
  gint64 timeDur;
  TwcVizGstAudFmt audFmt;
  int audSamples;
  guint8 audLevel[8];
  int fillFrame;
} TwcVizGstFrameHeader;
typedef struct _TwcShmQueueMcb {    /* TwcShmIpc.h:17, size 36 */
  int beenInited, numElem, elemSize;
  volatile int numBusy, numReady, nxtGet, nxtFree, nxtAlloc, nxtPut;
} TwcShmQueueMcb;
typedef struct _TwcShmQueueCcb {    /* TwcShmIpc.h:34, size 12 */
  TwcShmQueueMcb * mcb;
  unsigned char * slotMem;
  int curSlot;
} TwcShmQueueCcb;
typedef struct _TwcShmMutex {       /* TwcShmIpc.h:71, size 16 */
  void * ghMutex;
  char * name;
  void * hThread;
  int oldPri;
} TwcShmMutex;
typedef struct _TwcShmEvent {       /* TwcShmIpc.h:115, size 8 */
  void * handle;
  char * name;
} TwcShmEvent;
typedef struct _TwcShmMemory {      /* TwcShmIpc.h:143, size 12 */
  void * handle;
  char * name;
  unsigned char * mem;
} TwcShmMemory;
typedef struct _TwcVizGstShm {      /* TwcVizGst.h:70, size 128 */
  int numFrames, frameSize, vidWidth, vidHeight, vidOffset, audOffset, audChans;
  volatile int ready[2];
  TwcVizGstTimestamp timestamp[2];
  TwcShmQueueMcb frameQMcb;
  int fastMode, totVizFrames, vizConnects, vizDups;
} TwcVizGstShm;
typedef enum _TwcVizGstClientRole {
  TwcVizGstClientRole_Pipeline = 0, TwcVizGstClientRole_Viz = 1,
  TwcVizGstClientRole_Observer = 2
} TwcVizGstClientRole;
struct _TwcVizGstClient {          /* TwcVizGst.h:112, size 80 */
  TwcVizGstClientRole role;
  TwcVizGstShm * shm;
  TwcShmMemory shrMem;
  TwcShmMutex shmMutex;
  TwcShmEvent lclEvent;
  TwcShmEvent rmtEvent;
  unsigned char * frames;
  TwcShmMemory framesShrMem;
  TwcShmQueueCcb frameQCcb;
};
void TwcVizGstClient_Init(TwcVizGstClient *c, TwcVizGstClientRole role);
int  TwcShmMutex_Lock(TwcShmMutex *m, int to);
int  TwcShmMutex_Unlock(TwcShmMutex *m);
int  TwcShmEvent_Wait(TwcShmEvent *e, int to);
int  TwcShmEvent_Wake(TwcShmEvent *e);
void *TwcShmQueue_Alloc(TwcShmQueueCcb *c);
void TwcShmQueue_Put(TwcShmQueueCcb *c);
void TwcShmQueue_Free(TwcShmQueueCcb *c);
gint64 TwcShm_GetTicks(void);
gint64 TwcShm_TicksToMs(gint64 ticks);

/* ======================= TwcDpiScte35.h =============================== */
typedef struct _TwcDpiSpliceInsert {   /* TwcDpiScte35.h:53, size 56 */
  guint32 splice_event_id;
  gboolean splice_event_cancel_indicator;
  gboolean out_of_network_indicator;
  gboolean program_splice_flag;
  gboolean duration_flag;
  gboolean splice_immediate_flag;
  guint64 pts;
  gboolean auto_return;
  gint64 duration;
  guint16 unique_program_id;
  guint8 avail_num;
  guint8 avails_expected;
} TwcDpiSpliceInsert;
typedef union _TwcDpiCmd {
  char cmd_null[56];
  TwcDpiSpliceInsert cmd_splice_insert;
} TwcDpiCmd;
/* union at +16 is unnamed in DWARF -> anonymous member, so the raw's
 * flattened accesses (si->cmd_splice_insert.*) work without a pun macro.
 * Local copy guarded by the umbrella's TWCTYPE macro (F1 dedupe). */
#ifndef TWCTYPE_TwcDpiScte35SpliceInfo_DEFINED
#define TWCTYPE_TwcDpiScte35SpliceInfo_DEFINED
typedef struct _TwcDpiScte35SpliceInfo {   /* TwcDpiScte35.h:33, size 72 */
  gint64 pts_adjustment;
  guint8 splice_command_type;
  union _TwcDpiCmd;                      /* union at +16 (anonymous member) */
} TwcDpiScte35SpliceInfo;
#endif /* TWCTYPE_TwcDpiScte35SpliceInfo_DEFINED */
int  TwcDpiScte35_ParseSpliceInfo(TwcDpiScte35SpliceInfo *si, guint8 *buf);
void TwcDpiScte35_DumpSpliceInfo(TwcDpiScte35SpliceInfo *si);
int  TwcDpiScte35_FormatSpliceInfo(TwcDpiScte35SpliceInfo *si, guint8 *buf);

/* ======================= TwcAudioMixMeta.h ============================ */
typedef struct _TwcAuxioMixMeta {
  struct { char alpha[8]; } data;
} TwcAuxioMixMeta;
TwcAuxioMixMeta *gst_buffer_add_twc_audio_mix_meta(GstBuffer *buf);

/* ======================= tsmux/tsmux*.h =============================== */
typedef enum TsMuxStreamState {
  TSMUX_STREAM_STATE_HEADER = 0,
  TSMUX_STREAM_STATE_PACKET = 1
} TsMuxStreamState;
typedef enum TsMuxStreamType {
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
  TSMUX_ST_TWC_DPI = 210
} TsMuxStreamType;
typedef struct TsMuxPacketInfo {    /* tsmuxcommon.h:127, size 304 */
  guint16 pid;
  guint32 flags;
  guint32 pes_header_length;
  gboolean packet_start_unit_indicator;
  guint8 packet_count;
  guint stream_avail;
  guint64 pcr, opcr;
  guint8 splice_countdown, private_data_len, private_data[256];
} TsMuxPacketInfo;
typedef struct TsMuxSection {       /* tsmux.h:121, size 4400 */
  TsMuxPacketInfo pi;
  guint8 data[4096];
} TsMuxSection;
typedef struct TsMuxStreamBuffer TsMuxStreamBuffer;
typedef void (*TsMuxStreamBufferReleaseFunc)(guint8 *data, void *user);
typedef struct TsMuxStream {        /* tsmuxstream.h:156, size 456 */
  TsMuxStreamState state;
  TsMuxPacketInfo pi;
  TsMuxStreamType stream_type;
  guint8 id, id_extended;
  gboolean is_video_stream;
  GList * buffers;
  guint32 bytes_avail;
  TsMuxStreamBuffer * cur_buffer;
  guint32 cur_buffer_consumed;
  TsMuxStreamBufferReleaseFunc buffer_release;
  guint16 pes_payload_size, cur_pes_payload_size, pes_bytes_written;
  gint64 pts, dts, last_dts, last_pts;
  gint pcr_ref;
  gint64 last_pcr_gst;
  gint audio_sampling, audio_channels, audio_bitrate, audio_surround;
  gint audio_bsmod;
  gchar * iso_639_language_code;
  gchar iso_639_audio_type;
  guint payload_len;
  gint64 db_last_dts, db_last_pts;
  int trace_flags;
} TsMuxStream;
typedef struct _TsMuxOutBuf {       /* tsmux.h:110, size 16 */
  gint64 ts;
  guint8 * data;
  guint8 * user_data;
} TsMuxOutBuf;
typedef struct _TsMuxDpiPids {      /* tsmux.h:130, size 40 */
  gchar * dpi_pids_string;
  gint dpi_num_pids;
  gint dpi_pids[8];
} TsMuxDpiPids;
typedef struct TsMuxProgram {       /* tsmux.h:138, size 4448 */
  TsMuxSection pmt;
  guint8 pmt_version;
  gboolean pmt_changed;
  guint pmt_interval;
  gint64 last_pmt_ts;
  guint16 pgm_number, pmt_pid;
  TsMuxStream * pcr_stream;
  GArray_dummy * streams;
  TsMuxDpiPids * dpi_pids;
  gint dpi_out_pid_adjustment;
} TsMuxProgram;
typedef struct _GArray_dummy GArray_dummy;
typedef struct TsMux {              /* tsmux.h:166, size 8560 */
  guint nb_streams;
  GList * streams;
  guint nb_programs;
  GList * programs;
  guint16 next_pgm_no, next_pmt_pid, next_stream_pid;
  TsMuxSection pat;
  guint16 transport_id;
  guint8 pat_version;
  gboolean pat_changed;
  guint pat_interval;
  gint64 last_pat_ts;
  gpointer write_func, write_func_data, alloc_func, alloc_func_data;
  guint8 es_info_buf[4095];
} TsMux;
typedef void (*TsMuxAllocFunc)(TsMuxOutBuf **buf, void *user);
typedef gboolean (*TsMuxWriteFunc)(TsMuxOutBuf *buf, void *user, gint64 pcr);

TsMux *tsmux_new(void);
void   tsmux_free(TsMux *t);
void   tsmux_set_write_func(TsMux *t, TsMuxWriteFunc fn, void *user);
void   tsmux_set_alloc_func(TsMux *t, TsMuxAllocFunc fn, void *user);
void   tsmux_set_pat_interval(TsMux *t, guint n);
void   tsmux_set_pmt_interval(TsMuxProgram *p, guint n);
guint16 tsmux_get_new_pid(TsMux *t);
TsMuxStream *tsmux_find_stream(TsMux *t, gint pid);
TsMuxStream *tsmux_create_stream(TsMux *t, TsMuxStreamType type, guint16 pid);
TsMuxProgram *tsmux_program_new(TsMux *t);
void   tsmux_program_add_stream(TsMuxProgram *p, TsMuxStream *s);
void   tsmux_program_set_pcr_stream(TsMuxProgram *p, TsMuxStream *s);
void   tsmux_stream_set_buffer_release_func(TsMuxStream *s,
                                           TsMuxStreamBufferReleaseFunc fn);
void   tsmux_stream_add_data(TsMuxStream *s, guint8 *data, guint32 len,
                             void *user, gint64 pts, gint64 dts,
                             gboolean keyframe);
gboolean tsmux_stream_at_pes_start(TsMuxStream *s);
guint64 tsmux_stream_get_pts(TsMuxStream *s);
gint tsmux_stream_bytes_avail(TsMuxStream *s);   /* DWARF tsmuxstream.h:245: gint */
gboolean tsmux_stream_get_data(TsMuxStream *s, guint8 *out, guint32 len);
gboolean tsmux_write_stream_packet(TsMux *t, TsMuxStream *s, gint64 now,
                                   gboolean stuffing);

#endif /* STUB_TWC_EXT_H */
