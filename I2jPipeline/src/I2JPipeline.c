/* ===========================================================================
 * I2JPipeline.c -- I2jPipeline main application: command line, GStreamer pipeline orchestration, console/telnet debug commands, health/latency instrumentation
 * The IntelliStar 2 HD transport-stream pipeline application (console PE32;
 * version string "6.14.1 10/16/2015", build banner "Built Oct 16 2015 12:00:20").
 * It wires the I2jGstLib elements (TwcInputSelector, TwcDbyDec, dbyenc,
 * twcvideoayuvtonv12, twcgfxsrc, the TS mux/demux forks, TwcStarDataBin, the
 * output managers) into a GStreamer pipeline driven from a GLib main loop, and
 * hosts the debug consoles.
 *
 * Startup (main): TwcSys_RegisterThread/RegisterPipeline, GStreamer init,
 * ProcessCommandLine (option tables checked with IntVar_Init/IntVar_Check; help
 * texts include "Waste memory (in MB)", "Write graph of pipeline to file
 * <details x>.", "Test exception handler", "MPTS Changes to tee EM Audio and DPI
 * outputs to unique PIDS when in hd+sd mode..."), pipeline construction, the
 * GstBus watches (handle_message / on_stream_status), the 1 Hz timer (OneHz),
 * the health/instrumentation probes (TwcPadMonitorMgr_*) and finally the main
 * loop. Cleanup() is the [noreturn] orderly-shutdown path.
 *
 * CONSOLE COMMANDS (ConsoleCommand / TelnetCommand dispatch; command names are
 * the shipped strings -- the PROP_DEBUG_STR "debug command" property feeds the
 * same dispatcher):
 *     status, ver, args, threads, threadsall, threadpri, trace, udtrace,
 *     seitrace, pos, pcr, mem, pools, probes, probesoff, probeflags, probeds,
 *     queues, queuelog, elements, einfo, prop, dump, dot, sleep, viz, vizfast,
 *     mixerperf, flashpop, waste, crash, break, ready, play, pause, udp, ts%d,
 *     encrates, vitc, p (status lines use "%-10s: %s
 * ")
 * plus the argv-like subcommands CMD_status / CMD_vitc / CMD_viz / CMD_encrates
 * and the "bcstpgmx key,ts,pgm,vidpid,audpid" / "Filter pid,mcBgn,mcEnd,
 * portBgn,portEnd" configuration forms (ParseDataPids -> I2JPipelineDataPid
 * filter lists for the Star data bridge; PipelineTs2.cfg / Ts2Enabled side).
 *
 * I2jPipeline_TsErrGen_* implement the TS error-injector test thread (drop N
 * packets / switch stream); I2jPipeline_JoinEncoderMulticast manages the encoder
 * multicast group; I2jPipeline_bcst_overlay_probe + I2jPipeline_bin_do_latency_
 * func are the GstPadProbe latency instrumentation; DisplaySummary prints the
 * "%-10s: %s" block under a mask; LogClock prints the clock; vitcSnAligned
 * validates VITC serial alignment (I2JR_libtsii/TwcShm/TwcVitc.c math).
 * Telnet* hooks TwcTelnet console clients; TwcSys_RegisterThread/
 * TwcSys_RemoveDeadThreads track worker threads for the threads commands;
 * _GetNielsenSid/_GetOmForList/I2jPipeline_AnfSwitchNielsenSid drive Nielsen SID
 * switching on ANF; _LaunchHelperProcess spawns the --helperproc1/2 command
 * lines (help text "Helper process (UdpMcTester)"; NOT I2jPipelineUtil.exe,
 * which is the perf-counter installer); dummy_ret_int/dummy_ret_intp are link
 * anchors.
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jPipeline/I2JPipeline.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/I2JPipeline.c
 * ========================================================================= */

#include "I2jBuildConfig.h"
#include <glib.h>
#include <gst/gst.h>
#include <windows.h>
#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Project headers in the order of the CU's DWARF line-table file list
 * (.ida/hd/cu_manifest.json, ../I2jPipeline/I2JPipeline.c).  I2jStats.h is
 * listed there but was not recovered as a file; its types are in
 * TwcDwarfTypes.h.  tsmux/tsmuxcommon.h, tsmux.h and tsmuxstream.h come in
 * through mpegtsmux.h. */
#include "TwcVitc.h"
#include "TwcShmIpc.h"
#include "TwcVizGst.h"
#include "TwcGfxSrc.h"
#include "TwcGfxDemux.h"
#include "TwcTsMpe.h"
#include "TwcTsCcChecker.h"
#include "TwcTsSrc.h"
#include "TwcMpeg.h"
#include "TwcCcQueue.h"
#include "TwcA52b.h"
#include "TwcA52MetaQueue.h"
#include "TwcOutMgr.h"
#include "TwcLocalOutMgr.h"
#include "TwcMultiOutMgr.h"
#include "TwcEss.h"
#include "TwcEncoderOutMgr.h"
#include "TwcCirrusOutMgr.h"
#include "TwcNullOutMgr.h"
#include "TwcCcDebug.h"
#include "TwcMpegUserData.h"
#include "TwcH264Sei.h"
#include "TwcStreamClock.h"
#include "TwcPcr.h"
#include "TwcTelnet.h"
#include "TwcLog.h"
#include "TwcDecodeBin.h"
#include "TwcA52MdCapture.h"
#include "TwcEsDecodeBin.h"
#include "TwcFileDecodeBin.h"
#include "TwcTsEsSrc.h"
#include "TwcBarAvBin.h"
#include "TwcTsPgmMgr.h"
#include "TwcEmAudioMgr.h"
#include "TwcPrcPlayer.h"
#include "TwcPrcMgr.h"
#include "TwcShmRpc.h"
#include "I2JPipeline.h"
#include "TwcGstThreadInfo.h"
#include "I2jRpcSvr.h"
#include "I2jTimeKeeper.h"
#include "TwcPadMonitor.h"
#include "I2jHealthMon.h"
#include "TwcCirrusMon.h"
#include "TwcGstUtil.h"
#include "TwcStarDataBin.h"
#include "TwcHdSdOutMgr.h"
#include "TwcTsMuxEss.h"
#include "TwcFrameTestData.h"
#include "mpegtsmux.h"
#include "TwcNetIf.h"
#include "TwcGstPlugIns.h"
#include "TwcUDPSink.h"
#include "TwcCirrusExerciser.h"
#include "TwcSys.h"
#include "I2jPcMgr.h"
#include "TwcOs.h"
#ifdef I2J_HAVE_MSDK
gboolean TwcMsdkSession_EvalAdapter(int);   /* jr: declared at ../I2jPipeline/I2JPipeline.c:3304 */
#endif

/* ---- file-scope objects (DWARF DW_TAG_variable) ---- */

static I2JPipeline * self;  /* DWARF None:3368 originally function-scope; one shared object, hoisted */
static GstState state;  /* DWARF None:3623  */
static GstState pending;  /* DWARF None:3624  */
static gboolean beenHere;  /* DWARF None:2090  */
static int last_rpt = -1;  /* DWARF :3529, .data 0x48e040 */
static int ms = 1000;  /* DWARF :2394 (block static of "sleep"), .data 0x48e018 */
static TwcCirrusExerciser ex;  /* DWARF None:3041  */
static I2JPipeline i2jPipeline;  /* DWARF None:126  */
/* i2jPipeline_ThreadPri[11] (DWARF :145, .data 0x48dfc0): thread-name
 * patterns raised to THREAD_PRIORITY_TIME_CRITICAL (15); NULL-terminated. */
static TwcGstThreadPriOverride i2jPipeline_ThreadPri[11] = {
  { "ts_udp_src*:src", 15 },
  { "ts_udp_queue*:src", 15 },
  { "TimeKeeper", 15 },
  { "cirrus_aud_frame_queue:src", 15 },
  { "cirrus_vid_frame_queue:src", 15 },
  { "cirrus_frame_queue:src", 15 },
  { "enc_ac3_queue_*:src", 15 },
  { "enc_mpeg_queue_*:src", 15 },
  { "enc_ts_queue_*:src", 15 },
  { "HealthMon", 15 },
  { NULL, 0 }
};
/* _I2VfEnts[15] (DWARF :658, .rdata 0x4adf60): --videofmt names -> vidFmt
 * bits, NULL-terminated. */
static const I2VfEnt _I2VfEnts[15] = {
  { "sss", 1 }, { "sd", 1 }, { "hhh", 2 }, { "hd", 2 }, { "hhhs", 7 },
  { "hd+sd", 7 }, { "hdsd", 7 }, { "hhs", 5 }, { "hss", 9 }, { "hhhw", 23 },
  { "hhw", 21 }, { "ssn", 33 }, { "hhhn", 39 }, { "hhn", 37 }, { NULL, 0 }
};
static HANDLE tsErrGenThreadHandle;  /* DWARF None:1819  */
static DWORD tsErrGenThreadID;  /* DWARF None:1820  */
static GPrintFunc telnet_old_print;  /* DWARF None:3348  */
static GPrintFunc telnet_old_printerr;  /* DWARF None:3349  */
/* Hex-Rays "wild" is the empty string literal "" at .rdata 0x4aabe8 (HD;
 * bytes 00 then "(NULL)"), used as the empty substring/wildcard argument. */

/* File-scope prototype in the original .c (DWARF declaration DIE,
 * I2JPipeline.c:38); TwcCirrusSink.h is not in this CU's line table. */
void TwcCirrusSink_SetFlashPop(TwcCirrusSink *self, gboolean flashPopMode);

/* External (non-static) globals of this CU; DWARF DW_TAG_variable with
 * DW_AT_external, all in .bss (HD addresses). */
volatile int dummy_int_wk;     /* :2298  0x4d7ac4 */
volatile int *dummy_intp_wk;   /* :2299  0x4d7ac0 */
int resume_after_error;        /* :3655  0x4d5980 */

/* ---- file-static functions (forward declarations) ---- */

static void CMD_encrates(I2JPipeline *self);  /* ../I2jPipeline/I2JPipeline.c:1940 */
static void CMD_status(I2JPipeline *self);  /* ../I2jPipeline/I2JPipeline.c:2021 */
static void CMD_vitc(I2JPipeline *self);  /* ../I2jPipeline/I2JPipeline.c:2146 */
static void CMD_viz(I2JPipeline *self);  /* ../I2jPipeline/I2JPipeline.c:2103 */
static void Cleanup(I2JPipeline *self, gchar *reason);  /* ../I2jPipeline/I2JPipeline.c:3552 */
static void ConsoleCommand(I2JPipeline *self, char *str);  /* ../I2jPipeline/I2JPipeline.c:2326 */
static void DisplaySummary(I2JPipeline *self, gint16 mask);  /* ../I2jPipeline/I2JPipeline.c:2170 */
static void I2jPipeline_JoinEncoderMulticast(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:3894 */
static gboolean I2jPipeline_bin_do_latency_func(GstBin * bin, I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:3819 */
static void LogClock(I2JPipeline *self);  /* ../I2jPipeline/I2JPipeline.c:1726 */
static gboolean OneHz(gpointer user_data);  /* ../I2jPipeline/I2JPipeline.c:3409 */
static void ParseDataPids( char *pidList1, char *pidList2, char **filterStrings, I2JPipelineDataPid **data_pids);  /* ../I2jPipeline/I2JPipeline.c:370 */
static int ProcessCommandLine(int a1, guint32 *a2);  /* ../I2jPipeline/I2JPipeline.c:792 */
static void TelnetCommand(unsigned char * clientPtr, char * line);  /* ../I2jPipeline/I2JPipeline.c:3351 */
static void TelnetConnectStatus(unsigned char * clientPtr, gboolean connected);  /* ../I2jPipeline/I2JPipeline.c:3374 */
static void TelnetGPrintFunc_print(const gchar * string);  /* ../I2jPipeline/I2JPipeline.c:3358 */
static void TelnetGPrintFunc_printerr(const gchar * string);  /* ../I2jPipeline/I2JPipeline.c:3366 */
static HANDLE LaunchHelperProcess(char *cmd);  /* ../I2jPipeline/I2JPipeline.c:4182 */
static void bcst_decode_bin_cb(unsigned char * client_ptr, int reason, int p1);  /* ../I2jPipeline/I2JPipeline.c:3592 */
static gboolean handle_keyboard(GIOChannel * source, GIOCondition cond, I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:3332 */
static gboolean handle_message(GstBus * bus, GstMessage * msg, I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:3656 */
static int keyboard_help(const char *verb, const char *helpText, char *rest);  /* ../I2jPipeline/I2JPipeline.c:2316 */
static void on_stream_status(GstBus * bus, GstMessage * message, gpointer user_data);  /* ../I2jPipeline/I2JPipeline.c:3764 */

/* ===========================================================================
 * FUNCTION : CMD_encrates
 * ADDRESS  : 0x0047b648 .. 0x0047b885   (IDA ea 0x47b648)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:1940   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x20542b
 * STATUS   : ok (hexrays)
 * SUMMARY  : console: print/adjust encoder rates
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void CMD_encrates(I2JPipeline * self))
 * ========================================================================= */
static void CMD_encrates(I2JPipeline *self)
{
  int vidFmt;
  int v3;
  int v4;
  int bps_;
  int v6;
  int v7;
  int v8; // [esp+58h] [ebp-44h]
  int aud_em_hd_wo; // [esp+5Ch] [ebp-40h]
  int aud_em_sd_wo; // [esp+60h] [ebp-3Ch]
  int vid_sd_wo; // [esp+64h] [ebp-38h]
  int vid_sd; // [esp+68h] [ebp-34h]
  int vid_hd; // [esp+6Ch] [ebp-30h]
  int aud_em_sd; // [esp+70h] [ebp-2Ch]
  int aud_em_hd; // [esp+74h] [ebp-28h]
  int pgm_sd; // [esp+78h] [ebp-24h]
  int v17; // [esp+7Ch] [ebp-20h]

  if ( self->doEncode == 0 )
  {
    g_print("No Encoding\n");
    return;
  }
  vidFmt = self->vidFmt;
  if ( (vidFmt & 1) != 0 )
  {
    if ( (self->emAudio & 1) != 0 )
    {
      aud_em_sd_wo = mpegtsmux_AudioBpsWithOverhead(96000);
      aud_em_sd = 96000;
    }
    else
    {
      aud_em_sd_wo = 0;
      aud_em_sd = 0;
    }
    v4 = (self->doAudio & 4) == 0 ? 192000 : 384000;
    v3 = mpegtsmux_AudioBpsWithOverhead(v4);
    vid_sd = self->encOutVidBps;
    vid_sd_wo = mpegtsmux_VideoBpsWithOverhead(vid_sd);
    pgm_sd = aud_em_sd_wo + v3 + vid_sd_wo;
    v17 = vid_sd_wo + v3 + aud_em_sd_wo;
    if ( (self->vidFmt & 2) != 0 )
      goto LABEL_4;
LABEL_11:
    g_print(
      "\n"
      "TS rates (bps):\n"
      "  SD audio:  %8d (%8d)\n"
      "  HD audio:  %8d (%8d)\n"
      "  SD EM audio:  %8d (%8d)\n"
      "  HD EM audio:  %8d (%8d)\n"
      "  SD video:  %8d (%8d)\n"
      "  HD video:  %8d (%8d)\n"
      "  Misc:      %8d\n"
      "  SD Prog:   %8d\n"
      "  HD Prog:   %8d\n"
      "  TS_Out:    %8d\n",
      v3,
      v4,
      0,
      0,
      aud_em_sd_wo,
      aud_em_sd,
      0,
      0,
      vid_sd_wo,
      vid_sd,
      0,
      0,
      self->encOutTotBps - v17,
      pgm_sd,
      0,
      self->encOutTotBps);
    return;
  }
  v17 = 0;
  pgm_sd = 0;
  vid_sd_wo = 0;
  vid_sd = 0;
  aud_em_sd_wo = 0;
  aud_em_sd = 0;
  v3 = 0;
  v4 = 0;
  if ( (vidFmt & 2) == 0 )
    goto LABEL_11;
LABEL_4:
  if ( (self->emAudio & 1) != 0 )
  {
    aud_em_hd_wo = mpegtsmux_AudioBpsWithOverhead(96000);
    aud_em_hd = 96000;
  }
  else
  {
    aud_em_hd_wo = 0;
    aud_em_hd = 0;
  }
  bps_ = (self->doAudio & 8) == 0 ? 384000 : 192000;
  v6 = mpegtsmux_AudioBpsWithOverhead(bps_);
  vid_hd = self->encOutVidBpsHd;
  v8 = v6;
  v7 = mpegtsmux_VideoBpsWithOverhead(vid_hd);
  g_print(
    "\n"
    "TS rates (bps):\n"
    "  SD audio:  %8d (%8d)\n"
    "  HD audio:  %8d (%8d)\n"
    "  SD EM audio:  %8d (%8d)\n"
    "  HD EM audio:  %8d (%8d)\n"
    "  SD video:  %8d (%8d)\n"
    "  HD video:  %8d (%8d)\n"
    "  Misc:      %8d\n"
    "  SD Prog:   %8d\n"
    "  HD Prog:   %8d\n"
    "  TS_Out:    %8d\n",
    v3,
    v4,
    v8,
    bps_,
    aud_em_sd_wo,
    aud_em_sd,
    aud_em_hd_wo,
    aud_em_hd,
    vid_sd_wo,
    vid_sd,
    v7,
    vid_hd,
    self->encOutTotBps - (v7 + aud_em_hd_wo + v8 + v17),
    pgm_sd,
    aud_em_hd_wo + v8 + v7,
    self->encOutTotBps);
}

/* ===========================================================================
 * FUNCTION : keyboard_help
 * ADDRESS  : 0x0047b888 .. 0x0047b8ea   (IDA ea 0x47b888)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:2316   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2056f1
 * STATUS   : ok (hexrays)
 * SUMMARY  : console helper printing a command's help text
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: int keyboard_help(const char * verb, const char * helpText, char * rest))
 * ========================================================================= */
static int keyboard_help(const char *verb, const char *helpText, char *rest)
{
  int v5;
  int v6;
  const char *v7; // [esp+18h] [ebp-14h]

  if ( rest == NULL
    || *rest == 0
    || (v7 = helpText, v5 = g_strrstr(verb, rest), helpText = v7, v5 != 0)
    || (v6 = g_strrstr(v7, rest), helpText = v7, v6 != 0) )
  {
    g_print("%-10s: %s\n", verb, helpText);
  }
  return 0;
}

/* ===========================================================================
 * FUNCTION : ParseDataPids
 * ADDRESS  : 0x0047b8ec .. 0x0047bc3e   (IDA ea 0x47b8ec)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:370   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x205768
 * STATUS   : ok (hexrays)
 * SUMMARY  : parse the 'Filter pid,mcBgn,mcEnd,portBgn,portEnd' lists into I2JPipelineDataPid chains
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void ParseDataPids(char * pidList1, char * pidList2, char * * filterStrings, I2JPipelineDataPid * * data_pids))
 * ========================================================================= */
static void ParseDataPids( char *pidList1, char *pidList2, char **filterStrings, I2JPipelineDataPid **data_pids)
{
  int v5;
  int v6;
  const char *Buffer;
  int v8;
  int v9;
  int v10;
  int *v11;
  int v12;
  int v13;
  int i;
  char *v15;
  char v16;
  char *v17;
  const char **v18;
  const char **v19;
  const char *v20;
  unsigned int v21;
  u_long v22;
  u_long v23;
  int **v24;
  int *v25;
  unsigned int v26;
  TwcTsMpeFilter *v27;
  char *v28; // [esp+34h] [ebp-68h]
  int v29; // [esp+34h] [ebp-68h]
  I2JPipelineDataPid *mc_bgn; // [esp+38h] [ebp-64h]
  u_long mc_bgna; // [esp+38h] [ebp-64h]
  u_long mc_end; // [esp+40h] [ebp-5Ch]
  unsigned int port_bgn; // [esp+44h] [ebp-58h]
  unsigned int port_end; // [esp+48h] [ebp-54h]
  int nf; // [esp+4Ch] [ebp-50h]
  TwcTsMpeFilter *fNew; // [esp+50h] [ebp-4Ch]
  guint8 pids[60]; // [esp+60h] [ebp-3Ch]

  if ( pidList1 == NULL )
  {
    if ( pidList2 == NULL )
      return;
LABEL_44:
    Buffer = (const char *)g_strdup(pidList2);
    goto LABEL_5;
  }
  v28 = pidList2;
  v5 = g_strdup(pidList1);
  v6 = v5;
  pidList2 = v28;
  if ( v28 != NULL )
  {
    if ( v5 != 0 )
    {
      Buffer = (const char *)g_strdup_printf("%s,%s", pidList1, v28);
      g_free(v6);
      goto LABEL_5;
    }
    goto LABEL_44;
  }
  Buffer = (const char *)v5;
LABEL_5:
  if ( Buffer != NULL )
  {
    v8 = sscanf(
           Buffer,
           "%d,%d,%d,%d,%d,%d,%d,%d",
           pids,
           &pids[4],
           &pids[8],
           &pids[12],
           &pids[16],
           &pids[20],
           &pids[24],
           &pids[28]);
    g_free(Buffer);
    if ( v8 > 0 )
    {
      mc_bgn = NULL;
      v9 = 0;
      v10 = v8;
      v11 = NULL;
      while ( 1 )
      {
        while ( 1 )
        {
          v12 = *(guint32 *)&pids[4 * v9];
          if ( v12 != 0 )
            break;
LABEL_8:
          if ( ++v9 == v10 )
            goto LABEL_12;
        }
        v29 = v10;
        v13 = g_malloc0(16);
        *(guint16 *)(v13 + 4) = v12;
        v10 = v29;
        if ( mc_bgn == NULL )
        {
          v11 = (int *)v13;
          mc_bgn = (I2JPipelineDataPid *)v13;
          goto LABEL_8;
        }
        *v11 = v13;
        v11 = (int *)v13;
        if ( ++v9 == v29 )
          goto LABEL_12;
      }
    }
    mc_bgn = NULL;
LABEL_12:
    *data_pids = mc_bgn;
    for ( i = 0; i != 8; ++i )
    {
      while ( 1 )
      {
        v15 = filterStrings[i];
        if ( v15 != NULL )
          break;
LABEL_38:
        if ( ++i == 8 )
          return;
      }
      v16 = *v15;
      if ( *v15 != 0 )
      {
        v17 = filterStrings[i];
        do
        {
          while ( v16 != 58 )
          {
            v16 = *++v17;
            if ( *v17 == 0 )
              goto LABEL_19;
          }
          *v17++ = 44;
          v16 = *v17;
        }
        while ( *v17 != 0 );
      }
LABEL_19:
      v18 = (const char **)g_strsplit_set(v15, " ,:", 5);
      v19 = v18;
      if ( v18 != NULL )
      {
        v20 = *v18;
        if ( v20 != NULL )
        {
          v21 = atoi(v20);
          if ( v19[1] != NULL )
          {
            v22 = inet_addr(v19[1]);
            mc_bgna = ntohl(v22);
            if ( v19[2] != NULL )
            {
              v23 = inet_addr(v19[2]);
              mc_end = ntohl(v23);
              if ( v19[3] != NULL )
              {
                port_bgn = atoi(v19[3]);
                if ( v19[4] != NULL )
                {
                  port_end = atoi(v19[4]);
                  g_strfreev(v19);
                  if ( v21 <= 0x1FFE && mc_bgna != 0 && mc_bgna <= mc_end && port_bgn <= port_end )
                  {
                    v24 = (int **)*data_pids;
                    if ( *data_pids != NULL )
                    {
                      while ( *((guint16 *)v24 + 2) != v21 )
                      {
                        v24 = (int **)*v24;
                        if ( v24 == NULL )
                          goto bad_filter;
                      }
                      nf = (int)v24[2];
                      fNew = (TwcTsMpeFilter *)g_malloc0(12 * (nf + 1));
                      if ( nf > 0 )
                      {
                        v25 = v24[3];
                        v26 = 0;
                        do
                        {
                          fNew[v26 / 3] = *(TwcTsMpeFilter *)&v25[v26];
                          v26 += 3;
                        }
                        while ( v26 != 3 * nf );
                        g_free(v25);
                      }
                      v27 = &fNew[nf];
                      v27->mc_bgn = mc_bgna;
                      v27->mc_end = mc_end;
                      v27->port_bgn = port_bgn;
                      v27->port_end = port_end;
                      v24[3] = (int *)fNew;
                      v24[2] = (int *)(nf + 1);
                      goto LABEL_38;
                    }
                  }
                }
              }
            }
          }
        }
      }
bad_filter:
      g_printerr("Bad twcdatafilter%d\n", i);
    }
  }
}

/* ===========================================================================
 * FUNCTION : LogClock
 * ADDRESS  : 0x0047bc40 .. 0x0047c033   (IDA ea 0x47bc40)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:1726   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x205b73
 * STATUS   : ok (hexrays)
 * SUMMARY  : print the pipeline clock snapshot
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void LogClock(I2JPipeline * self))
 * ========================================================================= */
static void LogClock(I2JPipeline *self)
{
  /* Hex-Rays residue (HIDWORD&LODWORD == ~0, /3600e9, %60 ...) is the
   * GST_TIME_ARGS expansion; written back as the macro. */
  GstClockTime masterTime;
  GstClockTime time;
  GstClockTime internal_, external, rate_num, rate_denom;

  masterTime = self->twcStreamClock ? gst_clock_get_time((GstClock *)self->twcStreamClock) : 0;
  time = self->curClock ? gst_clock_get_time(self->curClock) : 0;
  g_print("Master Time:    %u:%02u:%02u.%09u, skewAccum=%3.6f\n", GST_TIME_ARGS(masterTime),
          (double)self->twcPcr.skewAccum / 1000000000.0);
  g_print("Slave Time:     %u:%02u:%02u.%09u\n", GST_TIME_ARGS(time));
  if (self->curClock != NULL) {
    gst_clock_get_calibration(self->curClock, &internal_, &external, &rate_num, &rate_denom);
    g_print("Calibration:\n");
    g_print("     internal   %lld\n", internal_);
    g_print("     external   %lld\n", external);
    g_print("     ext - int  %lld\n", external - internal_);
    g_print("     rate_num   %lld\n", rate_num);
    g_print("     rate_denom %lld\n", rate_denom);
    g_print("     rate     %10.6f (%d ppm)\n",
            (double)rate_num / (double)rate_denom,
            (int)(((double)rate_num / (double)rate_denom - 1.0) * 1000000.0));
  }
}

/* ===========================================================================
 * FUNCTION : TelnetGPrintFunc_printerr
 * ADDRESS  : 0x0047c034 .. 0x0047c05b   (IDA ea 0x47c034)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3366   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x205d7b
 * STATUS   : ok (hexrays)
 * SUMMARY  : g_printerr sink redirected to telnet
 * ========================================================================= */
static void TelnetGPrintFunc_printerr(const gchar * string)
{
  TwcTelnet_Print(&i2jPipeline.telnet, string);
  telnet_old_printerr(string);
}

/* ===========================================================================
 * FUNCTION : TelnetGPrintFunc_print
 * ADDRESS  : 0x0047c05c .. 0x0047c083   (IDA ea 0x47c05c)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3358   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x205deb
 * STATUS   : ok (hexrays)
 * SUMMARY  : g_print sink redirected to the telnet consoles
 * ========================================================================= */
static void TelnetGPrintFunc_print(const gchar * string)
{
  TwcTelnet_Print(&i2jPipeline.telnet, string);
  telnet_old_print(string);
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_bin_do_latency_func
 * ADDRESS  : 0x0047c084 .. 0x0047c858   (IDA ea 0x47c084)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3819   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x205e58
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstBin 'do-latency' handler: recompute pipeline latency
 * ========================================================================= */
static gboolean I2jPipeline_bin_do_latency_func(GstBin * bin, I2JPipeline * self)
{
  /* Adapted from GStreamer 1.0 gstbin.c gst_bin_do_latency_func (same
   * messages, "Latency:" prefix, g_printerr instead of GST_DEBUG); the
   * Hex-Rays residue is the GST_TIME_ARGS expansion. */
  GstQuery *query;
  GstClockTime min_latency, max_latency;
  gboolean res;
  gboolean live;

  g_return_val_if_fail(GST_IS_BIN (bin), FALSE);

  g_printerr("Latency: querying latency\n");
  query = gst_query_new_latency();
  if ((res = gst_element_query((GstElement *)bin, query))) {
    gst_query_parse_latency(query, &live, &min_latency, &max_latency);
    g_printerr("Latency: got min latency %u:%02u:%02u.%09u, max latency %u:%02u:%02u.%09u, live %d\n",
               GST_TIME_ARGS(min_latency), GST_TIME_ARGS(max_latency), live);
    if (max_latency < min_latency) {
      g_printerr("Latency: Impossible to configure latency: max %u:%02u:%02u.%09u < min %u:%02u:%02u.%09u. "
                 "Add queues or other buffering elements.\n",
                 GST_TIME_ARGS(max_latency), GST_TIME_ARGS(min_latency));
    }
    if (self->latencyMs != 0)
      min_latency = 1000000LL * self->latencyMs;
    res = gst_element_send_event((GstElement *)bin, gst_event_new_latency(min_latency));
    if (res)
      g_printerr("Latency: configured latency of %u:%02u:%02u.%09u\n", GST_TIME_ARGS(min_latency));
    else
      g_printerr("Latency: did not really configure latency of %u:%02u:%02u.%09u\n", GST_TIME_ARGS(min_latency));
  } else {
    g_printerr("Latency: failed to query latency\n");
  }
  gst_query_unref(query);
  return res;
}

/* ===========================================================================
 * FUNCTION : on_stream_status
 * ADDRESS  : 0x0047c858 .. 0x0047c92c   (IDA ea 0x47c858)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3764   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x206199
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstBus handler for stream-status messages
 * ========================================================================= */
static void on_stream_status(GstBus * bus, GstMessage * message, gpointer user_data)
{
  int *stream_status_object;
  int v4;
  int object;
  int v6;
  DWORD CurrentThreadId;
  I2JPipeline *v8;
  GstStreamStatusType type[4]; // [esp+20h] [ebp-2Ch]
  GstElement *owner; // [esp+30h] [ebp-1Ch]

  gst_message_parse_stream_status(message, type, &owner);
  stream_status_object = (int *)gst_message_get_stream_status_object(message);
  v4 = *stream_status_object;
  if ( v4 == gst_task_get_type() )
  {
    object = g_value_get_object(stream_status_object);
    v6 = object;
    if ( object != 0 )
    {
      if ( type[0] != GST_STREAM_STATUS_TYPE_ENTER )
        return;
      if ( *(guint32 *)(object + 20) != 0 )
      {
        CurrentThreadId = GetCurrentThreadId();
        TwcGstThreadMgr_RegisterThread(
          (TwcGstThreadMgr *)((char *)user_data + 8092),
          *(const char **)(v6 + 20),
          CurrentThreadId);
        return;
      }
    }
    else
    {
      g_assertion_message_expr(0, "../I2jPipeline/I2JPipeline.c", 3780, "on_stream_status", "task != NULL");
    }
    g_assertion_message_expr(
                          0,
                          "../I2jPipeline/I2JPipeline.c",
                          3785,
                          "on_stream_status",
                          "task->object.name != 0");
    CMD_vitc(v8);
  }
}

/* ===========================================================================
 * FUNCTION : CMD_vitc
 * ADDRESS  : 0x0047c92c .. 0x0047c986   (IDA ea 0x47c92c)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:2146   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2063b4
 * STATUS   : ok (hexrays)
 * SUMMARY  : console: print the current VITC/timecode state
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void CMD_vitc(I2JPipeline * self))
 * ========================================================================= */
static void CMD_vitc(I2JPipeline *self)
{
  g_print(
    "%02d:%02d:%02d.%02d sims=%d, jumps=%d, err=%d\n",
    (guint8)(self->time_keeper.cur_vitc >> 24),
    (guint8)(guint8)(self->time_keeper.cur_vitc >> 16),
    (guint8)(self->time_keeper.cur_vitc >> 8),
    (guint8)self->time_keeper.cur_vitc,
    self->time_keeper.num_sims,
    self->time_keeper.num_jumps,
    self->time_keeper.last_error);
}

/* ===========================================================================
 * FUNCTION : _LaunchHelperProcess
 * ADDRESS  : 0x0047c988 .. 0x0047ca36   (IDA ea 0x47c988)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:4182   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2063e8
 * STATUS   : ok (hexrays)
 * SUMMARY  : CreateProcess wrapper for helper executables
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: HANDLE _LaunchHelperProcess(char * cmd))
 * ========================================================================= */
static HANDLE LaunchHelperProcess(char *cmd)
{
  DWORD LastError;
  PROCESS_INFORMATION pi; // [esp+3Ch] [ebp-60h]
  STARTUPINFOA si_0; // [esp+4Ch] [ebp-50h]

  memset(&si_0, 0, sizeof(si_0));
  memset(&pi, 0, sizeof(pi));
  if ( CreateProcessA(NULL, cmd, NULL, NULL, 0, 0, NULL, NULL, &si_0, &pi) != 0 )
  {
    g_print("Launched helper. Process ID=%d\n", pi.dwProcessId);
    return pi.hProcess;
  }
  else
  {
    LastError = GetLastError();
    g_print("Launched helper failed with %d\n", LastError);
    return NULL;
  }
}

/* ===========================================================================
 * FUNCTION : CMD_viz
 * ADDRESS  : 0x0047ca38 .. 0x0047cfd4   (IDA ea 0x47ca38)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:2103   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2064e8
 * STATUS   : ok (hexrays)
 * SUMMARY  : console: print the Viz graphics state
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void CMD_viz(I2JPipeline * self))
 * ========================================================================= */
static void CMD_viz(I2JPipeline *self)
{
  /* Hex-Rays residue (HIDWORD&LODWORD == ~0, /3600e9, %60 ...) is the
   * GST_TIME_ARGS expansion; written back as the macro. */
  GstClockTime time;
  TwcVizGstShm *shm;
  GstClockTime ts;
  GstClockTime pts;
  int vitcSn;
  int vitcSn1;
  gint64 pos;

  gst_element_query_position(self->pipeline, GST_FORMAT_TIME, &pos);
  time = gst_clock_get_time(self->curClock);
  TwcShmMutex_Lock(&self->vizGstClient.shmMutex, -1);
  shm = self->vizGstClient.shm;
  ts = shm->timestamp[0].pts;
  vitcSn = shm->timestamp[0].vitcSn;
  pts = shm->timestamp[1].pts;
  vitcSn1 = shm->timestamp[1].vitcSn;
  TwcShmMutex_Unlock(&self->vizGstClient.shmMutex);
  g_print("VizLevel:      %d\n", vitcSn1 - vitcSn);
  g_print("VizOffset:     %d ms.\n", (int)(self->time_keeper.latency / 1000000));
  g_print("Clock Time:    %u:%02u:%02u.%09u\n", GST_TIME_ARGS(time));
  g_print("Pipeline Time: %u:%02u:%02u.%09u\n", GST_TIME_ARGS(pos));
  g_print("Disp Time:     %u:%02u:%02u.%09u\n", GST_TIME_ARGS(ts));
  g_print("Viz Time:      %u:%02u:%02u.%09u\n", GST_TIME_ARGS(pts));
  g_print("Viz Diff:      %d ms.\n", (int)((gint64)(pts - ts) / 1000000));
  g_print("Viz Connects:  %d \n", self->vizGstClient.shm->vizConnects);
  g_print("Viz Dup Conns: %d \n", self->vizGstClient.shm->vizDups);
  if (self->gfx_src != NULL)
    /* 0x47cfa0: word at gfx_src+500 = TwcGfxSrc.blankFrames */
    g_print("Viz no frames: %d\n", ((TwcGfxSrc *)self->gfx_src)->blankFrames);
}

/* ===========================================================================
 * FUNCTION : CMD_status
 * ADDRESS  : 0x0047cfd4 .. 0x0047d249   (IDA ea 0x47cfd4)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:2021   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2066d0
 * STATUS   : ok (hexrays)
 * SUMMARY  : console: print pipeline status lines
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void CMD_status(I2JPipeline * self))
 * ========================================================================= */
static void CMD_status(I2JPipeline *self)
{
  int vidFmt;
  const char *v3;
  char *encOutIf;
  char *encOutPath;
  TwcTsPgmMgrPgm *prog_cur;
  TwcFileDecodeBin *bcst_file_bin;
  TwcTsPgmMgrPgm *v8;
  TwcTsPgmMgrPgm *v9;
  char *bcstInIf;
  char *bcstInPath;
  char *videoFmt;
  int bcstPgm; // [esp+4Ch] [ebp-40h]
  int emPid; // [esp+50h] [ebp-3Ch]
  int vidLinkedPid; // [esp+54h] [ebp-38h]
  int vidPid; // [esp+58h] [ebp-34h]
  int vidPidHd; // [esp+5Ch] [ebp-30h]
  int audPid; // [esp+60h] [ebp-2Ch]
  int audPidHd; // [esp+64h] [ebp-28h]
  int emPidHd; // [esp+68h] [ebp-24h]
  int audLinkedPid; // [esp+6Ch] [ebp-20h]

  vidFmt = self->vidFmt;
  if ( (vidFmt & 1) != 0 )
  {
    vidPid = self->encOutVidPid;
    audPid = self->encOutAudPid;
    if ( (vidFmt & 2) != 0 )
      goto LABEL_3;
  }
  else
  {
    audPid = 0;
    vidPid = 0;
    if ( (vidFmt & 2) != 0 )
    {
LABEL_3:
      vidPidHd = self->encOutVidPidHd;
      audPidHd = self->encOutAudPidHd;
      if ( (self->emAudio & 1) != 0 )
        goto LABEL_4;
LABEL_8:
      emPidHd = 0;
      emPid = 0;
      goto LABEL_9;
    }
  }
  audPidHd = 0;
  vidPidHd = 0;
  if ( (self->emAudio & 1) == 0 )
    goto LABEL_8;
LABEL_4:
  emPid = self->encOutEmAudPid;
  if ( (self->uniquePids & 2) != 0 )
    emPidHd = self->encOutEmAudPidHd;
  else
    emPidHd = self->encOutEmAudPid;
LABEL_9:
  v3 = (const char *)"Y";
  if ( self->cirrusOpt == 0 )
    v3 = (guint8 *)"N";
  encOutIf = self->encOutIf;
  if ( encOutIf == NULL )
    encOutIf = "default";
  encOutPath = self->encOutPath;
  if ( encOutPath == NULL )
    encOutPath = "None";
  bcstPgm = self->bcstPgm;
  if ( self->pgm_mgr != NULL )
  {
    prog_cur = twc_ts_pgm_mgr_get_prog_cur(self->pgm_mgr);
    if ( prog_cur != NULL )
      bcstPgm = prog_cur->pgmPrms->pgmNo;
    else
      bcstPgm = 0;
    bcst_file_bin = self->bcst_file_bin;
    if ( self->pgm_mgr != NULL )
    {
      v8 = twc_ts_pgm_mgr_get_prog_cur(self->pgm_mgr);
      if ( v8 != NULL )
        audLinkedPid = v8->audLinkedPid;
      else
        audLinkedPid = 0;
      bcst_file_bin = self->bcst_file_bin;
      if ( self->pgm_mgr != NULL )
      {
        v9 = twc_ts_pgm_mgr_get_prog_cur(self->pgm_mgr);
        if ( v9 != NULL )
        {
          vidLinkedPid = v9->vidLinkedPid;
          goto LABEL_24;
        }
      }
      else if ( bcst_file_bin != NULL )
      {
LABEL_33:
        vidLinkedPid = bcst_file_bin->vidLinked;
        goto LABEL_24;
      }
      vidLinkedPid = 0;
      goto LABEL_24;
    }
  }
  else
  {
    bcst_file_bin = self->bcst_file_bin;
  }
  if ( bcst_file_bin != NULL )
  {
    audLinkedPid = bcst_file_bin->audLinked;
    goto LABEL_33;
  }
  audLinkedPid = 0;
  vidLinkedPid = 0;
LABEL_24:
  bcstInIf = self->bcstInIf;
  if ( bcstInIf == NULL )
    bcstInIf = "default";
  bcstInPath = self->bcstInPath;
  if ( bcstInPath == NULL )
    bcstInPath = "default";
  videoFmt = self->videoFmt;
  if ( videoFmt == NULL )
    videoFmt = "sd";
  g_print(
    "\n"
    "VidFmt: %s\n"
    "BcstIn: %-24s if=%-15s VidPid=%d AudPid=%d Pgm=%d\n"
    "EncOut: %-24s if=%-15s PIDS v/a: SD=%d/%d HD=%d/%d EM=%d EMHD=%d\n"
    "Cirrus: %s\n",
    videoFmt,
    bcstInPath,
    bcstInIf,
    vidLinkedPid,
    audLinkedPid,
    bcstPgm,
    encOutPath,
    encOutIf,
    vidPid,
    audPid,
    vidPidHd,
    audPidHd,
    emPid,
    emPidHd,
    v3);
}

/* ===========================================================================
 * FUNCTION : handle_message
 * ADDRESS  : 0x0047d24c .. 0x0047d6bd   (IDA ea 0x47d24c)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3656   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x20689e
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstBus sync handler: errors/EOS/application messages
 * ========================================================================= */
static gboolean handle_message(GstBus * bus, GstMessage * msg, I2JPipeline * self)
{
  const char *name;
  const char *v4;
  GstMessageType type;
  int structure;
  int v7;
  const char *v8;
  int v9;
  GstObject *src;
  const char *v11;
  const char *v12;
  const char *v14;
  GstObject *parent;
  int v16;
  int v17;
  gint64 time; // rax
  GstClock *plClock;
  TwcStreamClock *twcStreamClock;
  GstObject *v21;
  int v22;
  int v23;
  int v24;
  GError *err; // [esp+20h] [ebp-40h]
  GstState old_state[4]; // [esp+30h] [ebp-30h]
  GstClock *clock; // [esp+40h] [ebp-20h]
  GstState new_state[4]; // [esp+50h] [ebp-10h]
  GstState pending_state[10]; // [esp+60h] [ebp+0h]

  gst_element_get_state(self->pipeline, &new_state[0], &pending_state[0], 0);
  if ( new_state[0] != state || pending_state[0] != pending )
  {
    name = (const char *)gst_element_state_get_name(pending_state[0]);
    v4 = (const char *)gst_element_state_get_name(new_state[0]);
    g_printerr("Pipeline state change.  State=%s, Pending=%s\n", v4, name);
    state = new_state[0];
    pending = pending_state[0];
  }
  type = msg->type;
  if ( type == GST_MESSAGE_TAG )
    return 1;
  if ( type <= GST_MESSAGE_TAG )
  {
    if ( type == GST_MESSAGE_EOS )
    {
      g_print("End-Of-Stream reached.\n");
    }
    else
    {
      if ( type != GST_MESSAGE_ERROR )
      {
LABEL_8:
        if ( (self->traceFlags & 1) != 0 )
        {
          structure = gst_message_get_structure(msg);
          if ( structure != 0 && (v7 = gst_structure_to_string(structure), v8 = (const char *)v7, v7 != 0) )
          {
            v9 = v7;
          }
          else
          {
            v9 = 0;
            v8 = "";
          }
          src = msg->src;
          if ( src != NULL )
            v11 = src->name;
          else
            v11 = "(NULL)";
          v12 = (const char *)gst_message_type_get_name(msg->type);
          g_print("Message %s from %s\n  %s\n", v12, v11, v8);
          if ( v9 != 0 )
            g_free(v9);
        }
        return 1;
      }
      gst_message_parse_error(msg, &err, (gchar **)&clock);   /* debug string kept in the clock slot (Hex-Rays stack reuse) */
      g_printerr("Error received from element %s: %s\n", msg->src->name, err->message);
      v14 = (const char *)clock;
      if ( clock == NULL )
        v14 = "none";
      g_printerr("Debugging information: %s\n", v14);
      g_error_free(err);
      g_free(clock);
      parent = msg->src;
      if ( parent != NULL )
      {
        while ( 1 )
        {
          if ( (v16 = gst_bin_get_type(), parent->object.g_type_instance.g_class != NULL)
            && v16 == parent->object.g_type_instance.g_class->g_type
            || g_type_check_instance_is_a(parent, v16) != 0 )
          {
            if ( g_str_has_prefix(parent->name, "pr_dec") != 0 )
              break;
          }
          parent = (GstObject *)gst_object_get_parent(parent);
          if ( parent == NULL )
            goto LABEL_26;
        }
        g_printerr("Ignoring message from dynamic (PRC) bin cleanup\n");
        return 1;
      }
LABEL_26:
      if ( resume_after_error != 0 )
      {
        if ( gst_element_set_state(self->pipeline, 4) == 0 )
          g_print("Attempt to resume failed\n");
        return 1;
      }
    }
    g_main_loop_quit(self->main_loop);
    return 1;
  }
  else
  {
    switch ( type )
    {
      case GST_MESSAGE_NEW_CLOCK:
        gst_message_parse_new_clock(msg, &clock);
        time = gst_clock_get_time(clock);
        g_printerr("New clock, Name=%s, time=%lld\n", clock->object.name, time);
        plClock = clock;
        self->curClock = clock;
        TwcLog_SetGstClock(&self->twcLog, plClock);
        TwcPrcMgr_SetGstClock(&self->prc_mgr, clock);
        twcStreamClock = self->twcStreamClock;
        if ( twcStreamClock == NULL )
          return 1;
        twc_stream_clock_set_slave(twcStreamClock, clock);
        twc_stream_clock_set_slave_control(self->twcStreamClock, 1);
        return 1;
      case GST_MESSAGE_QOS:
        if ( self->lastQosMsg != NULL )
        {
          g_free(self->lastQosMsg);
          self->lastQosMsg = NULL;
        }
        v17 = gst_message_get_structure(msg);
        self->lastQosMsg = (gchar *)gst_structure_to_string(v17);
        ++self->num_qos_events;
        return 1;
      case GST_MESSAGE_STATE_CHANGED:
        gst_message_parse_state_changed(msg, old_state, new_state, pending_state);
        v21 = msg->src;
        v22 = gst_object_get_type();
        if ( v21 == (GstObject *)g_type_check_instance_cast(self->pipeline, v22) && new_state[0] == GST_STATE_PLAYING )
        {
          v23 = gst_bin_get_type();
          v24 = g_type_check_instance_cast(self->pipeline, v23);
          gst_debug_bin_to_dot_file(v24, 15, "play");
        }
        return 1;
      default:
        goto LABEL_8;
    }
  }
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_bcst_overlay_probe
 * ADDRESS  : 0x0047d6c0 .. 0x0047d83e   (IDA ea 0x47d6c0)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3947   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x206d30
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstPadProbe on the broadcast overlay path (latency marks)
 * ========================================================================= */
GstPadProbeReturn I2jPipeline_bcst_overlay_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data)
{
  /* Rewritten from the Hex-Rays body with the DWARF locals (:3950-3973);
   * raw offsets were self+824 = bcst_txt_overlay, self+676 = pgm_mgr,
   * pgm_mgr+104 = curPgm, curPgm+4 = pgmPrms, pgmPrms+4 = pgmKey,
   * buffer+40 = GstBuffer.pts. DWARF also lists an unused int vDelta (:3965). */
  I2JPipeline *self = (I2JPipeline *)user_data;

  if (info->type & GST_PAD_PROBE_TYPE_BUFFER) {
    GstBuffer *buffer = GST_PAD_PROBE_INFO_BUFFER(info);
    if (buffer != NULL) {
      GstElement *ov = self->bcst_txt_overlay;
      long long now = GST_BUFFER_PTS(buffer);
      int vitc;
      char buf[30];
      TwcVizGstTimestamp sysTs;
      TwcVizGstTimestamp vizTs;
      int pgm;

      TwcSys_GetVitcPts(&sysTs, &vizTs, 1);
      {
        GstClockTimeDiff tDelta = now - sysTs.pts;
        int vitcSn;
        long long oneFrameNs = 33366666;   /* 1001/30 ms */
        vitcSn = sysTs.vitcSn + tDelta / oneFrameNs;
        /* wrap to one day of NTSC frame serials (2589408 = 0x2782e0) */
        if (vitcSn >= 2589408)
          vitcSn %= 2589408;
        else if (vitcSn < 0)
          vitcSn += 2589408;
        vitc = serialTcToVitc(vitcSn, 1);
      }
      pgm = 0;
      if (self->pgm_mgr != NULL && self->pgm_mgr->curPgm != NULL)
        pgm = self->pgm_mgr->curPgm->pgmPrms->pgmKey;
      if (pgm)
        sprintf(buf, "%02d:%02d:%02d.%02d(%d)", (guint8)(vitc >> 24), (guint8)(vitc >> 16),
                (guint8)(vitc >> 8), (guint8)vitc, pgm);
      else
        sprintf(buf, "%02d:%02d:%02d.%02d", (guint8)(vitc >> 24), (guint8)(vitc >> 16),
                (guint8)(vitc >> 8), (guint8)vitc);
      g_object_set(ov, "text", buf, NULL);
    }
  }
  return GST_PAD_PROBE_OK;
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_JoinEncoderMulticast
 * ADDRESS  : 0x0047d840 .. 0x0047d953   (IDA ea 0x47d840)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3894   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x206eb3
 * STATUS   : ok (hexrays)
 * SUMMARY  : join/leave the encoder output multicast group
 * ========================================================================= */
static void I2jPipeline_JoinEncoderMulticast(I2JPipeline * self)
{
  gchar *encOutIfIx;
  char *encOutIf;
  char *udpOutIp;
  SOCKET v3;
  u_long v4;
  int Error;
  char mreq[4]; // [esp+24h] [ebp-1B8h]
  unsigned int v7; // [esp+28h] [ebp-1B4h]
  unsigned int v8; // [esp+2Ch] [ebp-1B0h]
  WSADATA wsaData; // [esp+30h] [ebp-1ACh]

  encOutIfIx = i2jPipeline.encOutIfIx;
  encOutIf = i2jPipeline.encOutIf;
  if ( i2jPipeline.encOutIfIx == NULL )
    encOutIfIx = i2jPipeline.encOutIf;
  udpOutIp = i2jPipeline.udpOutIp;
  WSAStartup(0x202u, &wsaData);
  v3 = socket(2, 2, 17);
  if ( v3 == -1 )
  {
    g_printerr("PlJoinMc: Can't create socket\n");
  }
  else
  {
    v4 = inet_addr(udpOutIp);
    if ( (ntohl(v4) >> 24) - 224 <= 0xF )
    {
      *(guint32 *)mreq = inet_addr(udpOutIp);
      v8 = inet_addr(encOutIfIx);
      v7 = inet_addr(encOutIf);
      if ( setsockopt(v3, 0, 15, mreq, 12) == -1 )
      {
        Error = WSAGetLastError();
        g_printerr("PlJoinMc: ERROR mcast join returned %d\n", Error);
      }
    }
  }
}

/* ===========================================================================
 * FUNCTION : TelnetConnectStatus
 * ADDRESS  : 0x0047d954 .. 0x0047da4f   (IDA ea 0x47d954)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3374   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x20706f
 * STATUS   : ok (hexrays)
 * SUMMARY  : telnet console: client connect/disconnect log
 * ========================================================================= */
static void TelnetConnectStatus(unsigned char * clientPtr, gboolean connected)
{
  *((guint32 *)clientPtr + 460) = connected;
  if ( connected != 0 )
  {
    telnet_old_print = (GPrintFunc)g_set_print_handler(TelnetGPrintFunc_print);
    telnet_old_printerr = (GPrintFunc)g_set_printerr_handler(TelnetGPrintFunc_printerr);
    TwcLog_SetExtLogger(
      (TwcLog *)(clientPtr + 1848),
      (int (*)(guint8 *, const char *, ...))TwcTelnet_Printf,
      clientPtr + 1796);
    g_print("I2 Pipeline\n");
    g_print(
      "%s %s\n",
      I2J_VERSION_STRING,
      I2J_VERSION_NOTE);
    g_print(I2J_BUILT_STRING);   /* hd "Built Oct 16 2015 12:00:20\n", jr "...12:00:59\n" */
    CMD_status((I2JPipeline *)clientPtr);
    CMD_encrates((I2JPipeline *)clientPtr);
    g_print("Health (last second):\n");
    I2jHealthMon_Print((I2jHealthMon *)(clientPtr + 2072));
  }
  else
  {
    g_set_print_handler(telnet_old_print);
    g_set_printerr_handler(telnet_old_printerr);
    TwcLog_SetExtLogger((TwcLog *)(clientPtr + 1848), NULL, clientPtr + 1796);
  }
}

/* ===========================================================================
 * FUNCTION : DisplaySummary
 * ADDRESS  : 0x0047da50 .. 0x0047dea1   (IDA ea 0x47da50)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:2170   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2072cc
 * STATUS   : ok (hexrays)
 * SUMMARY  : print the '%-10s: %s' summary block under mask
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void DisplaySummary(I2JPipeline * self, unsigned int mask))
 * ========================================================================= */
static void DisplaySummary(I2JPipeline *self, gint16 mask)
{
  TwcGstThreadMgr *p_threadMgr;
  GstElement *v5;
  GstElement *v6;

  if ( (mask & 1) != 0 )
  {
    g_print("\n");
    g_print("UDP:\n");
    v5 = self->ts_udp_src[0];
    if ( v5 != NULL )
    {
      g_printerr("ts%d:\n", 1);
      g_object_set(v5, "debug-str", "dump", 0);
    }
    v6 = self->ts_udp_src[1];
    if ( v6 != NULL )
    {
      g_printerr("ts%d:\n", 2);
      g_object_set(v6, "debug-str", "dump", 0);
    }
  }
  if ( (mask & 2) != 0 )
  {
    g_print("\n");
    g_print("Queues:\n");
    TwcGstUtil_DumpQueues((GstBin *)self->pipeline, "", 0);
    if ( (mask & 4) == 0 )
    {
LABEL_4:
      if ( (mask & 8) == 0 )
        goto LABEL_5;
      goto LABEL_37;
    }
  }
  else if ( (mask & 4) == 0 )
  {
    goto LABEL_4;
  }
  g_print("\n");
  g_print("Probes:\n");
  TwcPadMonitorMgr_PrintStatsProbes(&self->padMonitorMgr);
  if ( (mask & 8) == 0 )
  {
LABEL_5:
    if ( (mask & 0x10) == 0 )
      goto LABEL_6;
    goto LABEL_38;
  }
LABEL_37:
  g_print("\n");
  g_print("Pools:\n");
  TwcPadMonitor_PrintPools();
  if ( (mask & 0x10) == 0 )
  {
LABEL_6:
    if ( (mask & 0x20) == 0 )
      goto LABEL_7;
LABEL_41:
    g_print("\n");
    g_print("Clock:\n");
    LogClock(self);
    goto LABEL_7;
  }
LABEL_38:
  g_print("\n");
  g_print("Threads:\n");
  if ( beenHere != 0 )
  {
    p_threadMgr = &self->threadMgr;
  }
  else
  {
    beenHere = 1;
    p_threadMgr = &self->threadMgr;
    TwcGstThreadMgr_AddAllThreads(&self->threadMgr);
  }
  TwcGstThreadMgr_RemoveDeadThreads(&i2jPipeline.threadMgr);
  TwcGstThreadMgr_PrintThreads(p_threadMgr, NULL);
  if ( (mask & 0x20) != 0 )
    goto LABEL_41;
LABEL_7:
  if ( (mask & 0x40) != 0 )
  {
    g_print("\n");
    g_print("Viz:\n");
    if ( self->useGfx != I2jUseGfxOpt_None && self->vizGstClientInited != 0 )
      CMD_viz(self);
  }
  if ( (mask & 0x80u) != 0 )
  {
    g_print("\n");
    g_print("Vitc:\n");
    if ( self->useGfx != I2jUseGfxOpt_None )
      CMD_vitc(self);
  }
  if ( (mask & 0x100) != 0 )
  {
    g_print("\n");
    g_print("Health:\n");
    I2jHealthMon_Print(&self->healthMon);
  }
  if ( (mask & 0x200) != 0 )
  {
    g_print("\n");
    g_print("Health Totals:\n");
    I2jHealthMon_PrintTotals(&self->healthMon);
    if ( (mask & 0x400) == 0 )
      goto LABEL_13;
LABEL_29:
    g_print("\n");
    g_print("Status:\n");
    CMD_status(self);
    goto LABEL_13;
  }
  if ( (mask & 0x400) != 0 )
    goto LABEL_29;
LABEL_13:
  if ( (mask & 0x800) != 0 && self->prc_mgr_inited != 0 )
  {
    g_print("\n");
    TwcPrcMgr_PrintStatus(&self->prc_mgr);
  }
  if ( (mask & 0x1000) != 0 )
  {
    g_print("\n");
    g_print("Version:\n");
    g_print(
      "%s %s\n",
      I2J_VERSION_STRING,
      I2J_VERSION_NOTE);
    g_print(I2J_BUILT_STRING);   /* hd "Built Oct 16 2015 12:00:20\n", jr "...12:00:59\n" */
  }
  if ( (mask & 0x2000) != 0 && self->pgm_mgr != NULL )
  {
    g_print("\n");
    twc_ts_pgm_mgr_dump(self->pgm_mgr, 0);
  }
  if ( (mask & 0x4000) != 0 && self->rpc_svr_inited != 0 )
  {
    g_print("\n");
    g_print("RPC Status:\n");
    I2RpcSvr_Status(&self->rpc_svr);
  }
  if ( mask < 0 && self->em_audio_mgr_inited != 0 )
  {
    g_print("\n");
    TwcEmAudioMgr_DisplayStatus(&self->em_audio_mgr);
  }
}

/* ===========================================================================
 * FUNCTION : Cleanup
 * ADDRESS  : 0x0047dea4 .. 0x0047dfb9   (IDA ea 0x47dea4)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3552   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x20792e
 * STATUS   : ok (hexrays)
 * SUMMARY  : noreturn orderly shutdown: stop pipeline, log reason, exit
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void Cleanup(I2JPipeline * self, gchar * reason))
 * ========================================================================= */
static void Cleanup(I2JPipeline *self, gchar *reason)
{
  HANDLE hProcess;
  HANDLE helperProc2Handle;
  int type;
  int v6;

  if ( reason == NULL )
    reason = "NULL";
  g_print("Cleanup: %s\n", reason);
  if ( self->gveditOpt != 0 )
  {
    type = gst_bin_get_type();
    v6 = g_type_check_instance_cast(self->pipeline, type);
    gst_debug_bin_to_dot_file(v6, 15, "cleanup");
    if ( self->gveditOpt > 1 )
      ShellExecuteA(NULL, NULL, self->gveditPath, "cleanup.dot", NULL, 3);
  }
  if ( self->quietExit == 0 )
    DisplaySummary(self, -1);
  hProcess = self->helperProc1Handle;
  if ( hProcess != NULL )
    TerminateProcess(hProcess, 0);
  helperProc2Handle = self->helperProc2Handle;
  if ( helperProc2Handle != NULL )
    TerminateProcess(helperProc2Handle, 0);
  TwcLog_End(&self->twcLog);
  exit(0);
}

/* ===========================================================================
 * FUNCTION : bcst_decode_bin_cb
 * ADDRESS  : 0x0047dfbc .. 0x0047e011   (IDA ea 0x47dfbc)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3592   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x207a66
 * STATUS   : ok (hexrays)
 * SUMMARY  : decode-bin callback for the broadcast input leg (reason/p1 codes)
 * ========================================================================= */
static void bcst_decode_bin_cb(unsigned char * client_ptr, int reason, int p1)
{
  if ( reason > 2 )
  {
    if ( reason == 3 )
      Cleanup((I2JPipeline *)client_ptr, "Non-recoverable Pad Disconnect");
    goto LABEL_5;
  }
  if ( reason < 1 )
  {
    if ( reason == 0 )
    {
      TwcPcr_SetPid((TwcPcr *)(client_ptr + 1392), p1);
      return;
    }
LABEL_5:
    Cleanup((I2JPipeline *)client_ptr, "Unexpected TwcDecodeBinCbe");
  }
}

/* ===========================================================================
 * FUNCTION : OneHz
 * ADDRESS  : 0x0047e014 .. 0x0047e311   (IDA ea 0x47e014)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3409   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x207b07
 * STATUS   : ok (hexrays)
 * SUMMARY  : GLib 1 Hz timer: health bookkeeping + periodic prints
 * ========================================================================= */
static gboolean OneHz(gpointer user_data)
{
  int v1;
  int v2;
  int v3;
  int v4;
  int v5;
  int v6;
  int v7;
  int v8;
  int v9;
  int v10;
  int v11;
  int v13;
  gboolean v14;
  const char *v15;
  SYSTEMTIME st; // [esp+10h] [ebp-9Ch]
  I2jHealthMonSample s; // [esp+20h] [ebp-8Ch]

  v1 = *((guint32 *)user_data + 2026) + 1;
  *((guint32 *)user_data + 2026) = v1;
  if ( v1 == 15 )
    TwcGstThreadMgr_AddAllThreads((TwcGstThreadMgr *)((char *)user_data + 8092));
  if ( (*((guint8 *)user_data + 148) & 0x10) != 0 )
    LogClock((I2JPipeline *)user_data);
  if ( *((guint32 *)user_data + 304) != 0 && (*((guint8 *)user_data + 548) & 0x10) != 0 )
  {
    I2jHealthMonSampler_Sample((I2jHealthMonSampler *)((char *)user_data + 3096), (I2JPipeline *)user_data);
    I2jHealthMonSampler_GetDiff((I2jHealthMonSampler *)((char *)user_data + 3096), &s);
    if ( *((int *)user_data + 775) > 1 )
    {
      if ( s.vidDecFrms != 0 )
      {
        v14 = 0;
        v13 = 0;
      }
      else
      {
        v13 = *((guint32 *)user_data + 840) + 1;
        v14 = v13 > 30;
      }
      *((guint32 *)user_data + 840) = v13;
      if ( *((guint32 *)user_data + 841) != v14 )
      {
        *((guint32 *)user_data + 841) = v14;
        twc_out_mgr_discard(*((TwcOutMgr **)user_data + 304), v14);
        v15 = "Started!";
        if ( v14 == 0 )
          v15 = "Ended";
        g_printerr("Output Discarding %s\n", v15);
      }
#if I2J_V615
      /* 6.15.1 0x487550..0x48757e, DWARF I2JPipeline.c:3479-3482 (+7 source
       * lines; OneHz's tail and everything after it moved +17): when the
       * output has been discarded (no decoded video frames) for more than
       * 3 minutes, stop the main loop so the pipeline exits (INFERRED: so
       * that the supervising service restarts it).  The counter (+3360) is
       * re-read after the state change, as in the binary. */
      if ( *((int *)user_data + 840) > 180 )
      {
        g_printerr("Output Discarding for %d seconds, giving up\n", *((int *)user_data + 840));
        g_main_loop_quit(((I2JPipeline *)user_data)->main_loop);  /* +8144 */
      }
#endif
    }
  }
  v2 = *((guint32 *)user_data + 59);
  if ( v2 > 0 )
  {
    v3 = *((guint32 *)user_data + 2028) + 1;
    *((guint32 *)user_data + 2028) = v3;
    if ( v2 <= v3 )
    {
      *((guint32 *)user_data + 2028) = 0;
      I2jHealthMonSampler_Sample((I2jHealthMonSampler *)((char *)user_data + 2832), (I2JPipeline *)user_data);
      I2jHealthMonSampler_GetDiff((I2jHealthMonSampler *)((char *)user_data + 2832), &s);
      if ( *((int *)user_data + 709) > 1 )
        I2jHealthMon_PrintSampleOneLine(&s);
    }
  }
  v4 = *((guint32 *)user_data + 57);
  if ( v4 > 0 )
  {
    v5 = *((guint32 *)user_data + 2027) + 1;
    *((guint32 *)user_data + 2027) = v5;
    if ( v4 <= v5 )
    {
      *((guint32 *)user_data + 2027) = 0;
      TwcOs_PrintMemoryInfo(0);
    }
  }
  v6 = *((guint32 *)user_data + 58);
  if ( v6 > 0 )
  {
    v7 = *((guint32 *)user_data + 2029) + 1;
    *((guint32 *)user_data + 2029) = v7;
    if ( v6 <= v7 )
    {
      *((guint32 *)user_data + 2029) = 0;
      TwcGstUtil_DumpQueues(*((GstBin **)user_data + 162), "", 0);
    }
  }
  v8 = *((guint32 *)user_data + 60);
  if ( v8 > 0 )
  {
    v9 = *((guint32 *)user_data + 2030) + 1;
    *((guint32 *)user_data + 2030) = v9;
    if ( v8 <= v9 )
    {
      *((guint32 *)user_data + 2030) = 0;
      TwcGstThreadMgr_PrintThreads((TwcGstThreadMgr *)((char *)user_data + 8092), NULL);
    }
  }
  if ( *((guint32 *)user_data + 76) != 0 )
    I2jPcMgr_OneHz();
  if ( *((guint32 *)user_data + 169) != 0 )
    twc_ts_pgm_mgr_OneHz(*((TwcTsPgmMgr **)user_data + 169));
  if ( *((int *)user_data + 110) > 0 )
  {
    GetLocalTime(&st);
    v10 = st.wMinute + 60 * st.wHour;
    v11 = *((guint32 *)user_data + 110);
    if ( (v11 == 1 || v10 % v11 == 0) && v10 != last_rpt )
    {
      last_rpt = st.wMinute + 60 * st.wHour;
      g_print("Periodic Summary %02d/%02d:\n", st.wMonth, st.wDay);
      DisplaySummary((I2JPipeline *)user_data, *((guint32 *)user_data + 111));
    }
  }
  return 1;
}

/* ===========================================================================
 * FUNCTION : TwcSys_RegisterThread
 * ADDRESS  : 0x0047e314 .. 0x0047e337   (IDA ea 0x47e314)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:303   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x207d6d
 * STATUS   : ok (hexrays)
 * SUMMARY  : register a worker thread for the threads cmd
 * ========================================================================= */
void TwcSys_RegisterThread(const char * name, int id)
{
  TwcGstThreadMgr_RegisterThread(&i2jPipeline.threadMgr, name, id);
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_TsErrGen_Thread
 * ADDRESS  : 0x0047e338 .. 0x0047e3e3   (IDA ea 0x47e338)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:1838   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x207e2b
 * STATUS   : ok (hexrays)
 * SUMMARY  : error-injector worker (CreateThread)
 * ========================================================================= */
DWORD WINAPI I2jPipeline_TsErrGen_Thread(LPVOID lpParam)
{
  int v1;
  int v2;
  signed int dwMilliseconds;
  int v4;
  int v5;

  TwcSys_RegisterThread("tsErrGen", tsErrGenThreadID);
  while ( 1 )
  {
    v1 = *((guint32 *)lpParam + 2032);
    v2 = *((guint32 *)lpParam + 2033);
    if ( v1 == v2 )
    {
LABEL_7:
      Sleep(0x1F4u);
    }
    else
    {
      while ( 1 )
      {
        dwMilliseconds = g_random_int_range(v1, v2 + 1);
        if ( dwMilliseconds > 0 )
          Sleep(dwMilliseconds);
        v4 = g_random_int_range(*((guint32 *)lpParam + 2034), *((guint32 *)lpParam + 2035) + 1);
        v5 = *((guint32 *)lpParam + 2031);
        if ( v5 == 0 )
          break;
        g_object_set(v5, "kill-packets", v4, 0);
        v1 = *((guint32 *)lpParam + 2032);
        v2 = *((guint32 *)lpParam + 2033);
        if ( v1 == v2 )
          goto LABEL_7;
      }
    }
  }
}

/* ===========================================================================
 * FUNCTION : TwcSys_RemoveDeadThreads
 * ADDRESS  : 0x0047e3e4 .. 0x0047e3f7   (IDA ea 0x47e3e4)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:313   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x207f4a
 * STATUS   : ok (hexrays)
 * SUMMARY  : reap finished thread registrations
 * ========================================================================= */
void TwcSys_RemoveDeadThreads(void)
{
  TwcGstThreadMgr_RemoveDeadThreads(&i2jPipeline.threadMgr);
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_DistributeTraceFlags
 * ADDRESS  : 0x0047e3f8 .. 0x0047e41d   (IDA ea 0x47e3f8)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:323   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x207f81
 * STATUS   : ok (hexrays)
 * SUMMARY  : fan the trace/debug flags out to the elements (debug-str properties)
 * ========================================================================= */
void I2jPipeline_DistributeTraceFlags(I2JPipeline * self)
{
  int traceFlags;

  traceFlags = self->traceFlags;
  self->twcPcr.trace_level = (traceFlags & 8) != 0;
  self->time_keeper.trace_flags = (traceFlags >> 8) & 7;
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_VizLevelUnlocked
 * ADDRESS  : 0x0047e420 .. 0x0047e44e   (IDA ea 0x47e420)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:332   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x207f9f
 * STATUS   : ok (hexrays)
 * SUMMARY  : TRUE when the Viz level allows graphics to advance
 * ========================================================================= */
int I2jPipeline_VizLevelUnlocked(I2JPipeline * self)
{
  int result;

  result = self->vizGstClient.shm->timestamp[1].vitcSn - self->vizGstClient.shm->timestamp[0].vitcSn;
  if ( result > 1294704 )
  {
    result -= 2589408;
  }
  else if ( result <= -1294705 )
  {
    result += 2589408;
  }
  return result;
}

/* ===========================================================================
 * FUNCTION : IntVar_Init
 * ADDRESS  : 0x0047e450 .. 0x0047e46c   (IDA ea 0x47e450)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:735   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x208018
 * STATUS   : ok (hexrays)
 * SUMMARY  : initialize a command-line int option table
 * ========================================================================= */
void IntVar_Init(IntVarDesc * vars)
{
  IntVarDesc *v1;
  int *i;

  v1 = vars;
  for ( i = vars->p; i != NULL; i = v1->p )
  {
    *i = v1->dfltVal;
    ++v1;
  }
}

/* ===========================================================================
 * FUNCTION : IntVar_Check
 * ADDRESS  : 0x0047e46c .. 0x0047e567   (IDA ea 0x47e46c)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:744   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x208037
 * STATUS   : ok (hexrays)
 * SUMMARY  : validate one command-line int option against its table
 * ========================================================================= */
void IntVar_Check(IntVarDesc * vars_, int minVal, int maxVal, gboolean unique, int opts, const char * msg)
{
  int *p;
  IntVarDesc *v7;
  int v8;
  IntVarDesc *v9;
  int *v10;
  int v11;
  IntVarDesc *v12;
  int *v13;
  gboolean reInit; // [esp+28h] [ebp-24h]

  p = vars_->p;
  if ( p != NULL )
  {
    v7 = vars_;
    reInit = 0;
    do
    {
      v8 = *p;
      if ( *p < minVal || v8 > maxVal )
      {
        g_printerr("%s=%d is out of range %d..%d\n", v7->name, v8, minVal, maxVal);
        reInit = 1;
      }
      if ( unique != 0 && (opts & v7->opts) != 0 )
      {
        v9 = vars_;
        v10 = vars_->p;
        if ( v10 != NULL )
        {
          v11 = 0;
          do
          {
            while ( v8 != *v10 )
            {
              ++v9;
              v10 = v9->p;
              if ( v10 == NULL )
                goto LABEL_13;
            }
            v11 -= ((v9->opts & opts) == 0) - 1;
            ++v9;
            v10 = v9->p;
          }
          while ( v10 != NULL );
LABEL_13:
          if ( v11 > 1 )
          {
            g_printerr("%s=%d is not unique\n", v7->name, v8);
            reInit = 1;
          }
        }
      }
      ++v7;
      p = v7->p;
    }
    while ( p != NULL );
    v12 = vars_;
    if ( reInit != 0 )
    {
      while ( 1 )
      {
        v13 = v12->p;
        if ( v13 == NULL )
          break;
        *v13 = v12->dfltVal;
        ++v12;
      }
    }
  }
}

/* CleanupEmptyString: ../I2jPipeline/I2JPipeline.c:344, exists only inlined
 * (ProcessCommandLine's loop over the option table, 0x48006b..). */
static void CleanupEmptyString(gchar **str)
{
  if (*str != NULL && **str == 0) {
    g_free(*str);
    *str = NULL;
  }
}

/* ===========================================================================
 * FUNCTION : ProcessCommandLine
 * ADDRESS  : 0x0047e568 .. 0x00481223   (IDA ea 0x47e568)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:792   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x20826a
 * STATUS   : ok (hexrays)
 * SUMMARY  : command-line/option-file parsing and validation
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: int ProcessCommandLine(int argc, char * * argv, I2JPipeline * self))
 * ========================================================================= */
static int ProcessCommandLine(int a1, guint32 *a2)
{
  int *p_bcstPgm;
  IntVarDesc *v4;
  int *p_encOutPmtPid;
  IntVarDesc *v6;
  int *p_encOutPgm;
  IntVarDesc *v8;
  int option_group;
  int v10;
  guint32 *v11;
  const char **v12;
  const char *v13;
  int i;
  char *v15;
  guint32 *v16;
  char *dpiInPids;
  char v18;
  char *ts1InDataPids;
  char v20;
  char *ts1InDataPidsXtra;
  char v22;
  char *v23;
  char v24;
  char *ts2InDataPidsXtra;
  char v26;
  char *videoFmt;
  const I2VfEnt *v28;
  const char *name;
  int vidFmt;
  char v31;
  char hdsdOpts;
  int v33;
  int v34;
  TwcNetIfs *v35;
  char *bcstInPath;
  int v37;
  char v38;
  int v39;
  int v40;
  int v41;
  char v42;
  int v43;
  int encOutVidBps;
  int v45;
  int v46;
  int v47;
  int v48;
  char *v49;
  int v50;
  int gfxAudio;
  int encAudio;
  int v54;
  int encOutVidBpsHd;
  int v56;
  int v57;
  const char *v58;
  char *v59;
  char *v60;
  int v61;
  char *Buffer;
  int v63;
  guint32 *v64;
  char v65;
  char *v66;
  unsigned int v67;
  int v68;
  unsigned int v69;
  unsigned int v70;
  int v71;
  int v72;
  char *v73;
  GOptionContext *context; // [esp+28h] [ebp-F14h]
  GError *error; // [esp+30h] [ebp-F0Ch]
  gchar *aspectStr; // [esp+40h] [ebp-EFCh]
  gchar **v; // [esp+50h] [ebp-EECh]
  int v79; // [esp+60h] [ebp-EDCh]
  int v80; // [esp+70h] [ebp-ECCh]
  int v81; // [esp+80h] [ebp-EBCh]
  unsigned int v82; // [esp+90h] [ebp-EACh]
  int wkc[4]; // [esp+A0h] [ebp-E9Ch]
  guint32 wkv[4]; // [esp+B0h] [ebp-E8Ch]
  IntVarDesc bcstPgmDesc[2]; // [esp+C0h] [ebp-E7Ch]
  IntVarDesc encPgmDesc[3]; // [esp+E0h] [ebp-E5Ch]
  IntVarDesc encPidDesc[8]; // [esp+110h] [ebp-E2Ch]
  /* GOptionEntry table, 123 entries + terminator (0xD90 bytes = 124 x 28).
   * The binary builds it on the stack (memset + one store per non-zero field
   * in ProcessCommandLine @ 0x47e568), i.e. a local array with an initializer;
   * reconstructed from
   * the Hex-Rays stores (dword d -> entry d/7, field d%7). */
  GOptionEntry entries[] = {
    { "uniquepids", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.uniquePids,
      "Use unique PIDs in mpts pgms. 0-share, 1-dpi, 2-sap", NULL },
    { "videofmt", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.videoFmt,
      "Type of video: sd, hd, hd+sd", NULL },
    { "hdsdopts", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.hdsdOpts,
      "HD=>SD option flags. 1-Chroma cvt., 2-qs scale, 4-qs sw", NULL },
    { "hdsdsafeleft", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.hdsdSafeLeft,
      "HD=>SD left border", NULL },
    { "hdsdsaferight", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.hdsdSafeRight,
      "HD=>SD right border", NULL },
    { "usegfx", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.useGfx,
      "Use input from viz. 0-no, 1-gfxsrc, 2-appsrc", NULL },
    { "simviz", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.simViz,
      "Simulate interprocess comm.", NULL },
    { "bcstin", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.bcstInPath,
      "Type of broadcast input bars, file:<path>, udp:<ip>:<port>, none", NULL },
    { "bcstinif", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.bcstInIf,
      "Broadcast input net interface IP ", NULL },
    { "bcstinsrc", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.bcstInSrc,
      "Broadcast input source IP ", NULL },
    { "bcstpgm", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.bcstPgm,
      "MPEG program number", NULL },
    { "bcstinvidpid", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.bcstInVidPid,
      "Decoder input video PID", NULL },
    { "bcstinaudpid", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.bcstInAudPid,
      "Decoder input audio PID", NULL },
    { "bcstdecopts", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.bcstDecOpts,
      "DecodeBin option flags. 1-TsSrc, 2-DolbyAc3, 4-Fill gap", NULL },
    { "aspect", 0, 0, G_OPTION_ARG_STRING, &aspectStr,
      "Aspect ratio like 8/9 or 10/11", NULL },
    { "audio", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.doAudio,
      "Audio enable 1-enable, 2-32-bit, 4-6 chans", NULL },
    { "emaudio", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.emAudio,
      "EM Audio enable 1-enc, 2-cirrus", NULL },
    { "emaudgain", 0, 0, G_OPTION_ARG_DOUBLE, &i2jPipeline.emAudGain,
      "EM Audio Gain SD", NULL },
    { "emaudgainHd", 0, 0, G_OPTION_ARG_DOUBLE, &i2jPipeline.emAudGainHd,
      "EM Audio Gain HD", NULL },
    { "emaudsilence", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.emAudSilence,
      "EM Audio silent frames for switch back", NULL },
    { "emaudlang", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.emAudLang,
      "EM Audio Lang (eng, spa)", NULL },
    { "emaudbsmod", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.emAudBsmod,
      "EM Audio BSMOD 0-main, 2-VI", NULL },
    { "dolbycert", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.dolbyCert,
      "Use certified Dolby", NULL },
    { "bcstaudio", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.bcstAudio,
      "Decoder audio enable (2-tone)", NULL },
    { "bcstaudmixdn", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.bcstAudMixDn,
      "6 chan audio to 2", NULL },
    { "gfxaudio", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.gfxAudio,
      "Viz Audio option 0-none, 1-yes", NULL },
    { "gfxaudmixdn", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.gfxAudMixDn,
      "Viz Audio format 0-as is, 1-22, 2-lr,3-dmx", NULL },
    { "localaudio", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.localAudio,
      "Audio option 0-none, 1-waveform, 2-auto, 3-fake", NULL },
    { "encaudio", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encAudio,
      "Encoder audio option 0-none, 1-old, 2-new", NULL },
    { "ciraudio", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.cirAudio,
      "Cirrus Audio option 0-none, 1-yes", NULL },
    { "videobox", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.useVideoBox,
      "Put the 704 in 720", NULL },
    { "videoout", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.videoOutOpt,
      "Video out option 0=auto, 1-file, 2-fake, 3-directx", NULL },
    { "filmmode", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.useFilmMode,
      "Enable Film Mode", NULL },
    { "traceflags", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.traceFlags,
      "Trace flags, 1-log messages, 2-fps", NULL },
    { "healthmask", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.healthMask,
      "Health Mon enable bits", NULL },
    { "summins", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.sumMins,
      "Summary period in minutes", NULL },
    { "summask", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.sumMask,
      "Summary enable bits", NULL },
    { "fakemixer", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.fakeMixer,
      "Use Identity in place of mixer. 1-vid, 2-aud", NULL },
    { "localmonitor", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.localMon,
      "Enable local monitoring", NULL },
    { "encoutopt", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutOpt,
      "Encoder output option. 1-QS, 2-SW, 4-TwcUdp", NULL },
    { "encoutdmddelay", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutDmdDelay,
      "Encoder delay Dolby Metadata samples", NULL },
    { "encout", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.encOutPath,
      "Encoder output (none, udp,...)", NULL },
    { "encoutif", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.encOutIf,
      "Encoder output net interface IP ", NULL },
    { "encoutttl", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutTtl,
      "Encoder output mc-ttl", NULL },
    { "encouttotbps", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutTotBps,
      "Encoder output total bits/sec", NULL },
    { "encoutvidbps", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutVidBps,
      "Encoder output SD video bits/sec", NULL },
    { "encoutvidbpshd", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutVidBpsHd,
      "Encoder output HD video bits/sec", NULL },
    { "encoutvidhdpct", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutVidHdPct,
      "Encoder output video HD % of total", NULL },
    { "encoutpmtpid", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutPmtPid,
      "Encoder output PMT PID", NULL },
    { "encoutvidpid", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutVidPid,
      "Encoder output SD video PID", NULL },
    { "encoutvidpidhd", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutVidPidHd,
      "Encoder output HD video PID", NULL },
    { "encoutaudpid", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutAudPid,
      "Encoder output SD audio PID", NULL },
    { "encoutaudpidhd", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutAudPidHd,
      "Encoder output HD audio PID", NULL },
    { "encoutemaudpid", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutEmAudPid,
      "Encoder output EM audio PID", NULL },
    { "encoutemaudpidhd", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutEmAudPidHd,
      "Encoder output EM HD audio PID", NULL },
    { "encoutpgm", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutPgm,
      "Encoder output SD PMT pgm", NULL },
    { "encoutpgmhd", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutPgmHd,
      "Encoder output SD PMT pgm", NULL },
    { "encoutjoin", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.encOutJoin,
      "Encoder output multicast join for VLC", NULL },
    { "encoutaudgain", 0, 0, G_OPTION_ARG_DOUBLE, &i2jPipeline.encOutAudGain,
      "Encoder Audio Gain SD", NULL },
    { "encoutaudgaindnmix", 0, 0, G_OPTION_ARG_DOUBLE, &i2jPipeline.encOutAudGainDnMix,
      "Encoder Audio Gain DnMix", NULL },
    { "encoutaudgainhd", 0, 0, G_OPTION_ARG_DOUBLE, &i2jPipeline.encOutAudGainHd,
      "Encoder Audio Gain HD", NULL },
    { "cirrus", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.cirrusOpt,
      "Enable output to Cirrus", NULL },
    { "cirrusaudgain", 0, 0, G_OPTION_ARG_DOUBLE, &i2jPipeline.cirrusAudGain,
      "Cirrus Audio Gain", NULL },
    { "h264", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.h264,
      "Use h.264 video decoder", NULL },
    { "nielsensupport", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.nielsenOpt,
      "Use Nielsen", NULL },
    { "nielsenmodedef", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.nielsenMode,
      "Nielsen mode", NULL },
    { "nielsensiddef", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.nielsenSid,
      "Nielsen SD SID. Like: FD,350,FX", NULL },
    { "nielsensidhd", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.nielsenSidHd,
      "Nielsen HD SID. Like: FD,350,FX", NULL },
    { "nielsensidanf", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.nielsenSidAnf,
      "Nielsen ANF SID. Like: FD,350,FX", NULL },
    { "latency", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.latencyMs,
      "Pipeline fixed latency in ms.", NULL },
    { "telnet", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.telnetPort,
      "Telnet console port number", NULL },
    { "gdb", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.gdb,
      "Enable gdb support", NULL },
    { "exceptopt", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.exceptOpt,
      "Exception handler options", NULL },
    { "pri", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.processPriority,
      "Set process pri 1-above, 2-hi, 3-realtime", NULL },
    { "ostick", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.osTick,
      "OS tick period in ms.", NULL },
    { "vizoffset", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.vizOffsetMs,
      "Viz offset in ms.", NULL },
    { "logprefix", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.logFilePrefix,
      "Log file pfx, eg c:\\logs\\I2j_", NULL },
    { "logopts", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.logOpts,
      "Log options", NULL },
    { "logrpd", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.logRpd,
      "Log Rotations Per Day", NULL },
    { "dpiin", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.dpiInPids,
      "Input DPI pids, eg 220,221", NULL },
    { "dpigpi", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.dpiGpi,
      "DPI pid for GPI, eg 220", NULL },
    { "dpiopts", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.dpiOpts,
      "DPI options 1-immediate", NULL },
    { "dpidur", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.dpiDur,
      "DPI default duration in secs.", NULL },
    { "propsfile", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.propsFile,
      "Filename of configuration properties", NULL },
    { "pc", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.usePerfCntrs,
      "Enable Performance Counters", NULL },
    { "gvedit", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.gveditPath,
      "Path to gvedit", NULL },
    { "gveditopt", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.gveditOpt,
      "Gvedit option: 0-no, 1-file, 2-show", NULL },
    { "simvitc", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.simVitc,
      "Simulate VITC", NULL },
    { "bcstoverlay", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.bcstOverlay,
      "Display VITC overlay", NULL },
    { "helperproc1", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.helperProc1,
      "Helper process (UdpMcTester)", NULL },
    { "helperproc2", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.helperProc2,
      "Helper process (UdpMcTester)", NULL },
    { "bcstpgm1", 0, 0, G_OPTION_ARG_STRING, i2jPipeline.bcstPgms,
      "bcstpgmx key,ts,pgm,vidpid,audpid", NULL },
    { "bcstpgm2", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.bcstPgms[1],
      "bcstpgmx key,ts,pgm,vidpid,audpid", NULL },
    { "bcstpgm3", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.bcstPgms[2],
      "bcstpgmx key,ts,pgm,vidpid,audpid", NULL },
    { "bcstpgm4", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.bcstPgms[3],
      "bcstpgmx key,ts,pgm,vidpid,audpid", NULL },
    { "tsmaudburst", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.tsmAudBurst,
      "TS Mux max aud burst pkts", NULL },
    { "tsmvidburst", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.tsmVidBurst,
      "TS Mux max vid burst pkts", NULL },
    { "tsmfixedoh", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.tsmFixedOh,
      "TS Mux fixed vid overhead bps", NULL },
    { "tsmvaroh", 0, 0, G_OPTION_ARG_INT, &i2jPipeline.tsmVarOh,
      "TS Mux var vid overhead pct*10", NULL },
    { "twcdatapid", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts1InDataPids,
      "TWC UDP data PID list (comma sep)", NULL },
    { "ts1indatapids", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts1InDataPids,
      "TWC UDP data PID list (comma sep)", NULL },
    { "ts1indatapidsxtra", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts1InDataPidsXtra,
      "TWC UDP data additional PID list", NULL },
    { "ts1datafilter0", 0, 0, G_OPTION_ARG_STRING, i2jPipeline.ts1InDataFilters,
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts1datafilter1", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts1InDataFilters[1],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts1datafilter2", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts1InDataFilters[2],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts1datafilter3", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts1InDataFilters[3],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts1datafilter4", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts1InDataFilters[4],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts1datafilter5", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts1InDataFilters[5],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts1datafilter6", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts1InDataFilters[6],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts1datafilter7", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts1InDataFilters[7],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts2in", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InPath,
      "TS2 input: udp:<ip>:<port>, none", NULL },
    { "ts2inif", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InIf,
      "TS2 input net interface IP ", NULL },
    { "ts2insrc", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InSrc,
      "TS2 input source IP ", NULL },
    { "ts2indatapids", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InDataPids,
      "TWC UDP data PID list (comma sep)", NULL },
    { "ts2indatapidsxtra", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InDataPidsXtra,
      "TS2 additional PID list", NULL },
    { "ts2datafilter0", 0, 0, G_OPTION_ARG_STRING, i2jPipeline.ts2InDataFilters,
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts2datafilter1", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InDataFilters[1],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts2datafilter2", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InDataFilters[2],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts2datafilter3", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InDataFilters[3],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts2datafilter4", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InDataFilters[4],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts2datafilter5", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InDataFilters[5],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts2datafilter6", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InDataFilters[6],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { "ts2datafilter7", 0, 0, G_OPTION_ARG_STRING, &i2jPipeline.ts2InDataFilters[7],
      "Filter pid,mcBgn,mcEnd,portBgn,portEnd", NULL },
    { NULL }
  };

  error = NULL;
  aspectStr = NULL;
  memset(bcstPgmDesc, 0, sizeof(bcstPgmDesc));
  bcstPgmDesc[0].name = "bcstPgm";
  bcstPgmDesc[0].p = &i2jPipeline.bcstPgm;
  bcstPgmDesc[0].dfltVal = 1;
  bcstPgmDesc[0].opts = 3;
  memset(encPidDesc, 0, sizeof(encPidDesc));
  encPidDesc[0].name = "encOutPmtPid";
  encPidDesc[0].p = &i2jPipeline.encOutPmtPid;
  encPidDesc[0].dfltVal = 16;
  encPidDesc[0].opts = 3;
  encPidDesc[1].name = "encOutVidPid";
  encPidDesc[1].p = &i2jPipeline.encOutVidPid;
  encPidDesc[1].dfltVal = 32;
  encPidDesc[1].opts = 1;
  encPidDesc[2].name = "encOutAudPid";
  encPidDesc[2].p = &i2jPipeline.encOutAudPid;
  encPidDesc[2].dfltVal = 33;
  encPidDesc[2].opts = 1;
  encPidDesc[3].name = "encOutVidPidHd";
  encPidDesc[3].p = &i2jPipeline.encOutVidPidHd;
  encPidDesc[3].dfltVal = 48;
  encPidDesc[3].opts = 2;
  encPidDesc[4].name = "encOutAudPidHd";
  encPidDesc[4].p = &i2jPipeline.encOutAudPidHd;
  encPidDesc[4].dfltVal = 49;
  encPidDesc[4].opts = 2;
  encPidDesc[5].name = "encOutEmAudPid";
  encPidDesc[5].p = &i2jPipeline.encOutEmAudPid;
  encPidDesc[5].dfltVal = 34;
  encPidDesc[5].opts = 1;
  encPidDesc[6].name = "encOutEmAudPidHd";
  encPidDesc[6].p = &i2jPipeline.encOutEmAudPidHd;
  encPidDesc[6].dfltVal = 50;
  encPidDesc[6].opts = 2;
  memset(encPgmDesc, 0, sizeof(encPgmDesc));
  encPgmDesc[0].name = "encOutPgm";
  encPgmDesc[0].p = &i2jPipeline.encOutPgm;
  encPgmDesc[0].dfltVal = 1;
  encPgmDesc[0].opts = 1;
  encPgmDesc[1].name = "encOutPgmHd";
  encPgmDesc[1].p = &i2jPipeline.encOutPgmHd;
  encPgmDesc[1].dfltVal = 2;
  encPgmDesc[1].opts = 2;
  p_bcstPgm = &i2jPipeline.bcstPgm;
  v4 = bcstPgmDesc;
  do
  {
    *p_bcstPgm = v4->dfltVal;
    ++v4;
    p_bcstPgm = v4->p;
  }
  while ( p_bcstPgm != NULL );
  p_encOutPmtPid = &i2jPipeline.encOutPmtPid;
  v6 = encPidDesc;
  do
  {
    *p_encOutPmtPid = v6->dfltVal;
    ++v6;
    p_encOutPmtPid = v6->p;
  }
  while ( p_encOutPmtPid != NULL );
  p_encOutPgm = &i2jPipeline.encOutPgm;
  v8 = encPgmDesc;
  do
  {
    *p_encOutPgm = v8->dfltVal;
    ++v8;
    p_encOutPgm = v8->p;
  }
  while ( p_encOutPgm != NULL );
  i2jPipeline.bcstInput = TwcDecodeBinIn_Bars;
  i2jPipeline.hdsdOpts = -1;
  i2jPipeline.useGfx = I2jUseGfxOpt_GfxSrc;
  i2jPipeline.bcstDecOpts = 5;
  i2jPipeline.doAudio = 1;
  i2jPipeline.bcstAudio = -1;
  i2jPipeline.encAudio = -1;
  i2jPipeline.cirAudio = -1;
  i2jPipeline.gfxAudio = -1;
  i2jPipeline.gfxAudMixDn = 0;
  i2jPipeline.aspectNum = 8;
  i2jPipeline.aspectDen = 9;
  i2jPipeline.dolbyCert = -1;
  i2jPipeline.emAudio = -1;
  i2jPipeline.emAudGain = 1.678;
  i2jPipeline.emAudGainHd = 4.001;
  i2jPipeline.videoOutOpt = 3;
  i2jPipeline.cirrusAudGain = -1.0;
  i2jPipeline.useVideoBox = 0;
  i2jPipeline.useFilmMode = 1;
  i2jPipeline.traceFlags = 0;
  i2jPipeline.healthMask = -1;
  i2jPipeline.sumMins = 60;
  i2jPipeline.sumMask = 64247;
  i2jPipeline.localMon = 1;
  i2jPipeline.localAudio = 1;
  i2jPipeline.vizOffsetMs = -1500;
  i2jPipeline.latencyMs = 0;
  i2jPipeline.processPriority = 2;
  i2jPipeline.osTick = 1;
  i2jPipeline.logOpts = -1;
  i2jPipeline.dpiDur = 60;
  i2jPipeline.usePerfCntrs = 1;
  i2jPipeline.encOutOpt = -1;
  i2jPipeline.encOutDmdDelay = 3840;
  i2jPipeline.encOutTtl = 16;
  i2jPipeline.encOutTotBps = 0;
  i2jPipeline.encOutVidBps = 0;
  i2jPipeline.encOutVidBpsHd = 0;
  i2jPipeline.encOutVidHdPct = 78;
  i2jPipeline.encOutAudGain = 1.189;
  i2jPipeline.encOutAudGainDnMix = 2.865;
  i2jPipeline.encOutAudGainHd = -1.0;
  i2jPipeline.encOutJoin = 1;
  i2jPipeline.telnetPort = 6789;
  i2jPipeline.exceptOpt = 1;
  i2jPipeline.memLogSecs = 0;
  i2jPipeline.healthLogSecs = 600;
  i2jPipeline.gveditPath = "\\Program Files (x86)\\Graphviz2.30\\bin\\gvedit.exe";
  i2jPipeline.gveditOpt = 1;
  i2jPipeline.tsmAudBurst = -1;
  i2jPipeline.tsmVidBurst = -1;
  i2jPipeline.tsmFixedOh = -1;
  i2jPipeline.tsmVarOh = -1;
  context = (GOptionContext *)g_option_context_new("- I2J Pipeline");
  g_option_context_add_main_entries(context, entries, 0);
  option_group = gst_init_get_option_group();
  g_option_context_add_group(context, option_group);
  g_option_context_get_main_group(context);
  g_option_context_set_ignore_unknown_options(context, 1);
  if ( a1 > 1 )
  {
    v10 = 1;
    v11 = a2;
    do
    {
      v = (gchar **)wkv;
      wkc[0] = 2;
      v12 = (const char **)&v11[v10];
      v13 = *v12;
      if ( *v12 != NULL )
      {
        wkv[0] = *v11;
        wkv[1] = v13;
        if ( g_option_context_parse(context, wkc, &v, &error) == 0 )
        {
          g_printerr("---------------------------------- Warning ----------------------------------\n");
          g_printerr("Command option parsing error: %s\n", error->message);
          g_printerr("-----------------------------------------------------------------------------\n");
          g_clear_error(&error);
          *v12 = NULL;
          v10 = 1;
          continue;
        }
        if ( wkc[0] != 1 )
        {
          g_printerr("---------------------------------- Warning ----------------------------------\n");
          g_printerr("Command option unknown: %s\n", *v12);
          g_printerr("-----------------------------------------------------------------------------\n");
          *v12 = NULL;
        }
      }
      ++v10;
    }
    while ( a1 > v10 );
  }
  g_option_context_free(context);
  /* CleanupEmptyString (:344) inlined over every G_OPTION_ARG_STRING entry:
   * an option given as an empty string is treated as not given. */
  for ( i = 0; i < (int)G_N_ELEMENTS(entries); i++ )
  {
    if ( entries[i].arg == G_OPTION_ARG_STRING )
      CleanupEmptyString((gchar **)entries[i].arg_data);
  }
  dpiInPids = i2jPipeline.dpiInPids;
  if ( i2jPipeline.dpiInPids != NULL )
  {
    v18 = *i2jPipeline.dpiInPids;
    if ( *i2jPipeline.dpiInPids != 0 )
    {
      do
      {
        if ( v18 == 58 )
          *dpiInPids = 44;
        v18 = *++dpiInPids;
      }
      while ( *dpiInPids != 0 );
    }
  }
  ts1InDataPids = i2jPipeline.ts1InDataPids;
  if ( i2jPipeline.ts1InDataPids != NULL )
  {
    v20 = *i2jPipeline.ts1InDataPids;
    if ( *i2jPipeline.ts1InDataPids != 0 )
    {
      do
      {
        if ( v20 == 58 )
          *ts1InDataPids = 44;
        v20 = *++ts1InDataPids;
      }
      while ( *ts1InDataPids != 0 );
    }
  }
  ts1InDataPidsXtra = i2jPipeline.ts1InDataPidsXtra;
  if ( i2jPipeline.ts1InDataPidsXtra != NULL )
  {
    v22 = *i2jPipeline.ts1InDataPidsXtra;
    if ( *i2jPipeline.ts1InDataPidsXtra != 0 )
    {
      do
      {
        if ( v22 == 58 )
          *ts1InDataPidsXtra = 44;
        v22 = *++ts1InDataPidsXtra;
      }
      while ( *ts1InDataPidsXtra != 0 );
    }
  }
  v23 = i2jPipeline.ts1InDataPids;
  if ( i2jPipeline.ts1InDataPids != NULL )
  {
    v24 = *i2jPipeline.ts1InDataPids;
    if ( *i2jPipeline.ts1InDataPids != 0 )
    {
      do
      {
        if ( v24 == 58 )
          *v23 = 44;
        v24 = *++v23;
      }
      while ( *v23 != 0 );
    }
  }
  ts2InDataPidsXtra = i2jPipeline.ts2InDataPidsXtra;
  if ( i2jPipeline.ts2InDataPidsXtra != NULL )
  {
    v26 = *i2jPipeline.ts2InDataPidsXtra;
    if ( *i2jPipeline.ts2InDataPidsXtra != 0 )
    {
      do
      {
        if ( v26 == 58 )
          *ts2InDataPidsXtra = 44;
        v26 = *++ts2InDataPidsXtra;
      }
      while ( *ts2InDataPidsXtra != 0 );
    }
  }
  IntVar_Check(bcstPgmDesc, 1, 255, 0, 3, "Bcst Pgm.");
  if ( i2jPipeline.emAudLang == NULL )
    i2jPipeline.emAudLang = (gchar *)g_strdup("spa");
  if ( i2jPipeline.emAudio < 0 )
    i2jPipeline.emAudio = 3;
  if ( i2jPipeline.tsmAudBurst != -1 )
    mpegtsmux_set_max_aud_tx_burst(i2jPipeline.tsmAudBurst);
  if ( i2jPipeline.tsmVidBurst != -1 )
    mpegtsmux_set_max_vid_tx_burst(i2jPipeline.tsmVidBurst);
  if ( i2jPipeline.tsmFixedOh != -1 )
    mpegtsmux_vid_fixed_overhead(i2jPipeline.tsmFixedOh);
  if ( i2jPipeline.tsmVarOh != -1 )
    mpegtsmux_vid_variable_overhead(i2jPipeline.tsmVarOh);
  i2jPipeline.useVideoBox = -i2jPipeline.useVideoBox;
  if ( aspectStr != NULL )
  {
    sscanf(aspectStr, "%d/%d", &i2jPipeline.aspectNum, &i2jPipeline.aspectDen);
    g_free(aspectStr);
  }
  if ( i2jPipeline.hdsdOpts == -1 )
    i2jPipeline.hdsdOpts = 6;
  videoFmt = i2jPipeline.videoFmt;
  if ( i2jPipeline.videoFmt == NULL )
  {
LABEL_175:
    i2jPipeline.vidFmt = 1;
    v31 = 1;
    vidFmt = 1;
LABEL_176:
    hdsdOpts = i2jPipeline.hdsdOpts & 0xFD;
    i2jPipeline.hdsdOpts &= ~2u;
    goto LABEL_75;
  }
  v28 = _I2VfEnts;
  name = "sss";
  while ( stricmp(videoFmt, name) != 0 )
  {
    ++v28;
    name = v28->name;
    if ( v28->name == NULL )
      goto LABEL_174;
    videoFmt = i2jPipeline.videoFmt;
  }
  if ( v28->name == NULL )
  {
LABEL_174:
    g_printerr("Bad videofmt=%s, defaulting to SD\n", i2jPipeline.videoFmt);
    goto LABEL_175;
  }
  vidFmt = v28->vidFmt;
  v31 = vidFmt;
  i2jPipeline.vidFmt = vidFmt;
  if ( (vidFmt & 8) != 0 )
    i2jPipeline.bcstVidScale = 1;
  if ( (vidFmt & 1) == 0 )
    i2jPipeline.cirrusOpt = 0;
  if ( (vidFmt & 4) == 0 )
    goto LABEL_176;
  hdsdOpts = i2jPipeline.hdsdOpts;
  if ( (i2jPipeline.hdsdOpts & 2) != 0 )
    i2jPipeline.cirrusOpt = 0;
LABEL_75:
  if ( i2jPipeline.encOutOpt == -1 )
  {
    i2jPipeline.encOutOpt = 5;
    v54 = 13;
    if ( vidFmt == 1 )
    {
      i2jPipeline.encOutOpt = 7;
      v54 = 15;
    }
    if ( (hdsdOpts & 2) == 0 )
      i2jPipeline.encOutOpt = v54;
  }
  if ( (v31 & 6) != 0 )
  {
    i2jPipeline.aspectNum = 1;
    i2jPipeline.aspectDen = 1;
    i2jPipeline.numAudChans = 6;
    i2jPipeline.useVideoBox = 0;
    v33 = 1080;
    v34 = 1920;
  }
  else
  {
    if ( aspectStr == NULL )
    {
      i2jPipeline.aspectNum = 8;
      i2jPipeline.aspectDen = 9;
    }
    i2jPipeline.numAudChans = 2;
    v33 = 480;
    v34 = 720;
  }
  if ( (i2jPipeline.doAudio & 4) != 0 )
    i2jPipeline.numAudChans = 6;
  if ( (i2jPipeline.doAudio & 8) != 0 )
    i2jPipeline.numAudChans = 2;
  i2jPipeline.vidWidth = v34;
  i2jPipeline.vidHeight = v33;
  i2jPipeline.vidBytes = 4 * v34 * v33;
  i2jPipeline.vizVidOffset = 512;
  i2jPipeline.vizAudOffset = i2jPipeline.vidBytes + 512;
  i2jPipeline.vizFrameBytes = (i2jPipeline.vidBytes + 43055) & 0x1FFF000;
  if ( i2jPipeline.logOpts == -1 )
    i2jPipeline.logOpts = i2jPipeline.logFilePrefix == NULL ? 511 : 17822207;
  if ( i2jPipeline.nielsenOpt != 0 )
  {
    if ( i2jPipeline.nielsenSid == NULL )
      i2jPipeline.nielsenSid = (char *)g_strdup("FD,350,FX");
    if ( i2jPipeline.nielsenSidHd == NULL )
      i2jPipeline.nielsenSidHd = (char *)g_strdup("FD,3601,CZ");
    if ( i2jPipeline.nielsenSidAnf == NULL )
      i2jPipeline.nielsenSidAnf = (char *)g_strdup("FD,2271,VB");
  }
  v35 = TwcNetIfs_Init(NULL);
  if ( v35 != NULL )
  {
    if ( i2jPipeline.bcstInIf == NULL )
      i2jPipeline.bcstInIf = (char *)g_strdup("TS_In");
    if ( i2jPipeline.ts2InIf == NULL )
      i2jPipeline.ts2InIf = (char *)g_strdup("TS_In");
    if ( i2jPipeline.encOutIf == NULL )
      i2jPipeline.encOutIf = (char *)g_strdup("TS_Out");
    TwcNetIfs_ConvertNetIfFriendlyName(v35, &i2jPipeline.bcstInIf, &i2jPipeline.bcstInIfIx);
    TwcNetIfs_ConvertNetIfFriendlyName(v35, &i2jPipeline.ts2InIf, &i2jPipeline.ts2InIfIx);
    TwcNetIfs_ConvertNetIfFriendlyName(v35, &i2jPipeline.encOutIf, &i2jPipeline.encOutIfIx);
    TwcNetIfs_Destroy(v35);
  }
  if ( i2jPipeline.bcstInPath == NULL )
    goto LABEL_186;
  if ( g_str_has_prefix(i2jPipeline.bcstInPath, "bars") != 0 )
  {
    i2jPipeline.bcstInput = TwcDecodeBinIn_Bars;
    bcstInPath = i2jPipeline.bcstInPath;
    if ( strlen(i2jPipeline.bcstInPath) <= 5 )
      goto LABEL_102;
    sscanf((const char *const)i2jPipeline.bcstInPath + 5, "%d", &i2jPipeline.videoTestPattern);
  }
  bcstInPath = i2jPipeline.bcstInPath;
LABEL_102:
  if ( g_str_has_prefix(bcstInPath, "none") == 0 )
  {
    if ( g_str_has_prefix(i2jPipeline.bcstInPath, "file:") != 0 )
    {
      i2jPipeline.bcstInput = TwcDecodeBinIn_Decode;
      v58 = i2jPipeline.bcstInPath + 5;
      i2jPipeline.filePath = i2jPipeline.bcstInPath + 5;
      if ( i2jPipeline.bcstInPath[5] == 0 )
      {
        i2jPipeline.filePath = "c:/temp/cap.ts";
        goto LABEL_219;
      }
      goto LABEL_232;
    }
    if ( g_str_has_prefix(i2jPipeline.bcstInPath, "u") != 0 )
    {
      i2jPipeline.bcstInput = TwcDecodeBinIn_Udp;
      i2jPipeline.udpPath = (char *)g_strdup_printf("udp://%s", (const char *)i2jPipeline.bcstInPath + 4);
      goto LABEL_219;
    }
    if ( g_str_has_prefix(i2jPipeline.bcstInPath, "yuv:") != 0 )
    {
      i2jPipeline.bcstInput = TwcDecodeBinIn_Yuv;
      v58 = i2jPipeline.bcstInPath + 4;
      i2jPipeline.filePath = i2jPipeline.bcstInPath + 4;
LABEL_232:
      v59 = strchr(v58, 61);
      v60 = v59;
      if ( v59 != NULL )
      {
        sscanf(v59 + 1, "%d", &i2jPipeline.fileEosSecs);
        *v60 = 0;
      }
LABEL_219:
      if ( i2jPipeline.bcstInput == TwcDecodeBinIn_None )
        goto LABEL_104;
LABEL_187:
      ParseDataPids(
        i2jPipeline.ts1InDataPids,
        i2jPipeline.ts1InDataPidsXtra,
        i2jPipeline.ts1InDataFilters,
        &i2jPipeline.ts1data_pids);
      goto LABEL_105;
    }
    g_print("Didn't recognize bcstin=%s\n", i2jPipeline.bcstInPath);
LABEL_186:
    i2jPipeline.bcstInput = TwcDecodeBinIn_Bars;
    goto LABEL_187;
  }
  i2jPipeline.bcstInput = TwcDecodeBinIn_None;
LABEL_104:
  i2jPipeline.useGfx = I2jUseGfxOpt_None;
  i2jPipeline.cirrusOpt = 0;
LABEL_105:
  if ( i2jPipeline.ts2InPath == NULL || g_str_has_prefix(i2jPipeline.ts2InPath, "none") != 0 )
    goto LABEL_107;
  if ( g_str_has_prefix(i2jPipeline.ts2InPath, "udp:") == 0 )
  {
    g_print("Didn't recognize ts2in=%s\n", i2jPipeline.ts2InPath);
LABEL_107:
    i2jPipeline.useTs2 = 0;
    goto LABEL_108;
  }
  i2jPipeline.useTs2 = 1;
  i2jPipeline.ts2UdpPath = (char *)g_strdup_printf("udp://%s", (const char *)i2jPipeline.ts2InPath + 4);
  if ( i2jPipeline.useTs2 != 0 )
  {
    ParseDataPids(
      i2jPipeline.ts2InDataPids,
      i2jPipeline.ts2InDataPidsXtra,
      i2jPipeline.ts2InDataFilters,
      &i2jPipeline.ts2data_pids);
    i2jPipeline.ts2DataOnly = 1;
  }
LABEL_108:
  if ( i2jPipeline.bcstInput == TwcDecodeBinIn_Udp )
  {
    v61 = 0;
    while ( 1 )
    {
      Buffer = i2jPipeline.bcstPgms[v61];
      v63 = 20 * v61 + 688;
      v64 = (int *)((char *)&i2jPipeline.argc + v63);
      if ( Buffer != NULL )
        goto LABEL_238;
      if ( v61 != 0 )
      {
LABEL_250:
        i2jPipeline.num_pgms = v61;
        goto LABEL_251;
      }
      Buffer = (char *)g_strdup_printf(
                         "%d,%d,%d,%d,%d",
                         0,
                         1,
                         i2jPipeline.bcstPgm,
                         i2jPipeline.bcstInVidPid,
                         i2jPipeline.bcstInAudPid);
      if ( Buffer != NULL )
      {
LABEL_238:
        v65 = *Buffer;
        if ( *Buffer != 0 )
        {
          v66 = Buffer;
          do
          {
            while ( v65 != 58 )
            {
              v65 = *++v66;
              if ( *v66 == 0 )
                goto LABEL_243;
            }
            *v66++ = 44;
            v65 = *v66;
          }
          while ( *v66 != 0 );
        }
      }
LABEL_243:
      if ( sscanf(Buffer, "%d,%d,%d,%d,%d", &v79, &v80, &v81, &v82, wkc) != 5 )
        break;
      v67 = v80 - 1;
      *(int *)((char *)&i2jPipeline.argc + v63) = v80 - 1;
      v64[1] = v79;
      v68 = v81;
      v64[2] = v81;
      v69 = v82;
      v64[3] = v82;
      v70 = wkc[0];
      v64[4] = wkc[0];
      if ( v67 > 1 )
        goto LABEL_268;
      if ( v67 == 1 )
      {
        if ( i2jPipeline.useTs2 == 0 )
        {
LABEL_268:
          g_printerr("bcstpgm%d tsNo error\n", v61 + 1);
          goto LABEL_251;
        }
        i2jPipeline.ts2DataOnly = 0;
      }
      if ( v68 <= 0 || v69 > 0x1FFE || v70 > 0x1FFE )
      {
        g_printerr("bcstpgm%d pgm or PID error\n", v61 + 1);
        goto LABEL_251;
      }
      if ( ++v61 == 4 )
        goto LABEL_250;
    }
    g_printerr("bcstpgm%d parse error\n", v61 + 1);
LABEL_251:
    i2jPipeline.num_tses = 1;
    if ( i2jPipeline.useTs2 != 0 && i2jPipeline.ts2DataOnly == 0 )
      i2jPipeline.num_tses = 2;
  }
  if ( i2jPipeline.encOutPath == NULL )
    goto LABEL_235;
  i2jPipeline.doEncode = 1;
  v37 = i2jPipeline.vidFmt & 3;
  IntVar_Check(encPidDesc, 1, 8190, 1, v37, "PIDs");
  IntVar_Check(encPgmDesc, 1, 31, 1, v37, "Programs");
  v38 = i2jPipeline.vidFmt;
  if ( (i2jPipeline.vidFmt & 1) != 0 )
  {
    if ( (i2jPipeline.doAudio & 4) != 0 )
      v39 = mpegtsmux_AudioBpsWithOverhead(384000);
    else
      v39 = mpegtsmux_AudioBpsWithOverhead(192000);
    v38 = i2jPipeline.vidFmt;
    if ( (i2jPipeline.emAudio & 1) != 0 && (i2jPipeline.uniquePids & 2) != 0 )
    {
      v39 += mpegtsmux_AudioBpsWithOverhead(96000);
      v38 = i2jPipeline.vidFmt;
    }
  }
  else
  {
    v39 = 0;
  }
  if ( (v38 & 2) != 0 )
  {
    if ( (i2jPipeline.doAudio & 8) != 0 )
      v39 += mpegtsmux_AudioBpsWithOverhead(192000);
    else
      v39 += mpegtsmux_AudioBpsWithOverhead(384000);
    if ( (i2jPipeline.emAudio & 1) == 0 )
      goto LABEL_122;
    if ( (i2jPipeline.uniquePids & 2) == 0 )
    {
LABEL_121:
      v39 += mpegtsmux_AudioBpsWithOverhead(96000);
      goto LABEL_122;
    }
    v39 += mpegtsmux_AudioBpsWithOverhead(96000);
  }
  if ( (i2jPipeline.emAudio & 1) != 0 && (i2jPipeline.uniquePids & 2) == 0 )
    goto LABEL_121;
LABEL_122:
  v40 = v39 + 32000;
  v41 = i2jPipeline.encOutTotBps - v40;
  if ( i2jPipeline.encOutTotBps == 0 )
  {
    if ( i2jPipeline.encOutVidBps == 0 )
      i2jPipeline.encOutVidBps = 3500000;
    if ( i2jPipeline.encOutVidBpsHd == 0 )
      i2jPipeline.encOutVidBpsHd = 12000000;
  }
  v42 = i2jPipeline.vidFmt;
  v43 = i2jPipeline.vidFmt & 3;
  if ( v43 == 2 )
  {
    encOutVidBpsHd = i2jPipeline.encOutVidBpsHd;
    if ( i2jPipeline.encOutVidBpsHd <= 0 )
    {
      encOutVidBpsHd = mpegtsmux_VideoBpsForTsBps(i2jPipeline.encOutTotBps - v40);
      i2jPipeline.encOutVidBpsHd = encOutVidBpsHd;
    }
LABEL_202:
    v42 = i2jPipeline.vidFmt;
    if ( i2jPipeline.encOutTotBps <= 0 )
    {
      i2jPipeline.encOutTotBps = v40 + mpegtsmux_VideoBpsWithOverhead(encOutVidBpsHd);
      v42 = i2jPipeline.vidFmt;
    }
    goto LABEL_130;
  }
  if ( v43 != 3 )
  {
    if ( v43 != 1 )
      goto LABEL_130;
    encOutVidBpsHd = i2jPipeline.encOutVidBps;
    if ( i2jPipeline.encOutVidBps <= 0 )
    {
      encOutVidBpsHd = mpegtsmux_VideoBpsForTsBps(i2jPipeline.encOutTotBps - v40);
      i2jPipeline.encOutVidBps = encOutVidBpsHd;
    }
    goto LABEL_202;
  }
  v56 = i2jPipeline.encOutVidBps > 0;
  if ( i2jPipeline.encOutVidBpsHd > 0 )
    v56 = (i2jPipeline.encOutVidBps > 0) | 2;
  if ( v56 == 2 )
  {
LABEL_210:
    v57 = mpegtsmux_VideoBpsWithOverhead(i2jPipeline.encOutVidBpsHd);
    i2jPipeline.encOutVidBps = mpegtsmux_VideoBpsForTsBps(v41 - v57);
    v42 = i2jPipeline.vidFmt;
    goto LABEL_130;
  }
  if ( v56 != 3 )
  {
    if ( v56 == 1 )
    {
      v71 = mpegtsmux_VideoBpsWithOverhead(i2jPipeline.encOutVidBps);
      i2jPipeline.encOutVidBpsHd = mpegtsmux_VideoBpsForTsBps(v41 - v71);
      v42 = i2jPipeline.vidFmt;
      goto LABEL_130;
    }
    i2jPipeline.encOutVidBpsHd = i2jPipeline.encOutVidHdPct
                               * mpegtsmux_VideoBpsForTsBps(i2jPipeline.encOutTotBps - v40)
                               / 100;
    goto LABEL_210;
  }
  if ( i2jPipeline.encOutTotBps <= 0 )
  {
    v72 = v40 + mpegtsmux_VideoBpsWithOverhead(i2jPipeline.encOutVidBps);
    i2jPipeline.encOutTotBps = mpegtsmux_VideoBpsWithOverhead(i2jPipeline.encOutVidBpsHd) + v72;
    v42 = i2jPipeline.vidFmt;
  }
LABEL_130:
  if ( (v42 & 1) != 0 )
  {
    encOutVidBps = i2jPipeline.encOutVidBps;
    if ( i2jPipeline.encOutVidBps > 1999999 )
    {
      v45 = 1;
      if ( i2jPipeline.encOutVidBps > 8000000 )
      {
        i2jPipeline.encOutVidBps = 3500000;
        v45 = 0;
        encOutVidBps = 3500000;
      }
    }
    else
    {
      i2jPipeline.encOutVidBps = 2000000;
      v45 = 0;
      encOutVidBps = 2000000;
    }
    v46 = mpegtsmux_VideoBpsWithOverhead(encOutVidBps);
    v42 = i2jPipeline.vidFmt;
  }
  else
  {
    v46 = 0;
    v45 = 1;
  }
  if ( (v42 & 2) != 0 )
  {
    v47 = i2jPipeline.encOutVidBpsHd;
    if ( i2jPipeline.encOutVidBpsHd > 5999999 )
    {
      if ( i2jPipeline.encOutVidBpsHd > 20000000 )
      {
        i2jPipeline.encOutVidBpsHd = 12000000;
        v45 = 0;
        v47 = 12000000;
      }
    }
    else
    {
      i2jPipeline.encOutVidBpsHd = 6000000;
      v45 = 0;
      v47 = 6000000;
    }
    v46 += mpegtsmux_VideoBpsWithOverhead(v47);
  }
  v48 = v46 + v40;
  if ( v45 == 0 || v48 > i2jPipeline.encOutTotBps )
  {
    i2jPipeline.encOutTotBps = v48;
    g_printerr("Invalid Transport Stream values, using defaults\n");
  }
  if ( g_str_has_prefix(i2jPipeline.encOutPath, "u") != 0 )
  {
    i2jPipeline.encOutDest = TwcEncoderOutMgrDest_Udp;
    goto LABEL_143;
  }
  if ( g_str_has_prefix(i2jPipeline.encOutPath, "rtp:") != 0 )
  {
    i2jPipeline.encOutDest = TwcEncoderOutMgrDest_Rtp;
LABEL_143:
    if ( i2jPipeline.doEncode != 0 )
    {
      v49 = i2jPipeline.encOutPath + 4;
      v50 = g_strrstr(i2jPipeline.encOutPath + 4, ":");
      if ( v50 != 0 )
      {
        *(guint8 *)v50 = 0;
        i2jPipeline.udpOutPort = atoi((const char *)(v50 + 1));
      }
      else
      {
        i2jPipeline.udpOutPort = 1234;
      }
      if ( g_str_has_prefix(v49, "127") != 0 )
      {
        i2jPipeline.encOutIf = "127.0.0.1";
        i2jPipeline.encOutIfIx = NULL;
        i2jPipeline.udpOutIp = "239.9.9.9";
        i2jPipeline.encOutPath[3] = 0;
        v73 = (char *)g_strdup_printf("%s:%s:%d", i2jPipeline.encOutPath, i2jPipeline.udpOutIp, i2jPipeline.udpOutPort);
        g_free(i2jPipeline.encOutPath);
        i2jPipeline.encOutPath = v73;
        g_printerr("Reconfiguring for local loopback.  multicast=%s\n", i2jPipeline.udpOutIp);
      }
      else
      {
        i2jPipeline.udpOutIp = v49;
      }
    }
    goto LABEL_148;
  }
  if ( g_str_has_prefix(i2jPipeline.encOutPath, "file:") != 0 )
  {
    i2jPipeline.encOutDest = TwcEncoderOutMgrDest_File;
    goto LABEL_227;
  }
  if ( g_str_has_prefix(i2jPipeline.encOutPath, "esfile:") == 0 )
  {
    g_print("Didn't recognize encout=%s\n", i2jPipeline.encOutPath);
LABEL_235:
    i2jPipeline.doEncode = 0;
    goto LABEL_148;
  }
  i2jPipeline.encOutDest = TwcEncoderOutMgrDest_EsFile;
LABEL_227:
  if ( i2jPipeline.doEncode != 0 )
    i2jPipeline.encOutFilePath = i2jPipeline.encOutPath + 7;
LABEL_148:
  if ( i2jPipeline.bcstInput == TwcDecodeBinIn_Bars )
  {
    i2jPipeline.latencyMs = 2700;
    i2jPipeline.simVitc = 1;
  }
  if ( i2jPipeline.doAudio == 0 )
  {
    i2jPipeline.bcstAudio = 0;
    i2jPipeline.gfxAudio = 0;
    i2jPipeline.localAudio = 0;
    i2jPipeline.encAudio = 0;
    i2jPipeline.cirAudio = 0;
  }
  if ( i2jPipeline.useGfx == I2jUseGfxOpt_GfxSrc )
  {
    gfxAudio = i2jPipeline.gfxAudio;
  }
  else
  {
    i2jPipeline.gfxAudio = 0;
    gfxAudio = 0;
  }
  if ( i2jPipeline.bcstAudio == -1 )
    i2jPipeline.bcstAudio = 1;
  if ( gfxAudio == -1 )
    i2jPipeline.gfxAudio = i2jPipeline.useGfx == I2jUseGfxOpt_GfxSrc;
  encAudio = i2jPipeline.encAudio;
  if ( i2jPipeline.encAudio == -1 )
  {
    encAudio = i2jPipeline.doEncode != 0;
    i2jPipeline.encAudio = encAudio;
  }
  if ( i2jPipeline.cirAudio == -1 )
    i2jPipeline.cirAudio = i2jPipeline.cirrusOpt != 0;
  if ( i2jPipeline.simViz != 0 )
    i2jPipeline.gfxAudMixDn = 0;
  if ( i2jPipeline.dolbyCert < 0 )
  {
    i2jPipeline.dolbyCert = 1;
    if ( i2jPipeline.doAudio == 0 )
      return 0;
  }
  else if ( i2jPipeline.doAudio == 0 || i2jPipeline.dolbyCert == 0 )
  {
    return 0;
  }
  i2jPipeline.doAudio |= 2u;
  i2jPipeline.bcstDecOpts |= 2u;
  if ( encAudio != 0 )
    i2jPipeline.encAudio = encAudio | 2;
  return 0;
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_TsErrGen_Drop
 * ADDRESS  : 0x00481224 .. 0x00481259   (IDA ea 0x481224)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:1823   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x208f28
 * STATUS   : ok (hexrays)
 * SUMMARY  : error-injector: drop N TS packets
 * ========================================================================= */
void I2jPipeline_TsErrGen_Drop(I2JPipeline * self, int n)
{
  GstElement *tsErrGenElement;

  tsErrGenElement = self->tsErrGenElement;
  if ( tsErrGenElement != NULL )
    g_object_set(tsErrGenElement, "kill-packets", n, 0);
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_TsErrGen_SetStream
 * ADDRESS  : 0x0048125c .. 0x00481272   (IDA ea 0x48125c)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:1832   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x208f71
 * STATUS   : ok (hexrays)
 * SUMMARY  : error-injector: pick the target stream
 * ========================================================================= */
void I2jPipeline_TsErrGen_SetStream(I2JPipeline * self, int n)
{
  self->tsErrGenElement = self->ts_udp_src[n];
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_TsErrGen_Start
 * ADDRESS  : 0x00481274 .. 0x004812d8   (IDA ea 0x481274)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:1865   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x208f97
 * STATUS   : ok (hexrays)
 * SUMMARY  : spawn the error-injector thread
 * ========================================================================= */
void I2jPipeline_TsErrGen_Start(I2JPipeline * self)
{
  if ( tsErrGenThreadHandle == NULL )
  {
    tsErrGenThreadHandle = CreateThread(
                             NULL,
                             0,
                             I2jPipeline_TsErrGen_Thread,
                             self,
                             0,
                             &tsErrGenThreadID);
    if ( tsErrGenThreadHandle == NULL )
      g_printerr("I2jPipeline_TsErrGen: Can't create thread\n");
  }
}

/* ===========================================================================
 * FUNCTION : vitcSnAligned
 * ADDRESS  : 0x004812d8 .. 0x004813fd   (IDA ea 0x4812d8)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:1906   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x209016
 * STATUS   : ok (hexrays)
 * SUMMARY  : TRUE when the VITC serial number is aligned to alignSecs
 * ========================================================================= */
int vitcSnAligned(int vitcSn, int alignSecs, gboolean log)
{
  unsigned int v3;
  unsigned int v4;
  int result;
  unsigned int v6;
  int v7;
  unsigned int v8;
  unsigned int v9;
  unsigned int v10;
  int v11;
  unsigned int v12;
  int v13; // [esp+2Ch] [ebp-20h]

  v3 = serialTcToVitc(vitcSn, 1);
  v4 = (guint8)(v3 >> 24);
  if ( (guint8)(v3 >> 24) > 0x17u || (v7 = (guint8)(v3 >> 16), (guint8)(v3 >> 16) > 0x3Bu) )
  {
    result = vitcToSerialTc(0xFFFFFFFF, 1);
    if ( result >= 0 )
    {
      v6 = -1;
      goto LABEL_4;
    }
LABEL_10:
    v9 = -1;
    goto LABEL_13;
  }
  v8 = alignSecs * ((guint8)(v3 >> 8) / (unsigned int)alignSecs);
  if ( v8 > 0x3B )
  {
    result = vitcToSerialTc(0xFFFFFFFF, 1);
    v6 = -1;
    if ( result >= 0 )
      goto LABEL_4;
    goto LABEL_10;
  }
  v10 = v4 << 24;
  v11 = v7 << 16;
  v12 = v8 << 8;
  v6 = (v8 << 8) | (v4 << 24) | v11;
  result = vitcToSerialTc(v6, 1);
  if ( result < 0 )
  {
    v9 = v12 | v11 | v10 | 2;
LABEL_13:
    v6 = v9;
    result = vitcToSerialTc(v9, 1);
  }
LABEL_4:
  if ( log != 0 )
  {
    v13 = result;
    g_printerr("VITC: %02d:%02d:%02d.%02d\n", (guint8)(v6 >> 24), (guint8)(v6 >> 16), (guint8)(v6 >> 8), (guint8)v6);
    return v13;
  }
  return result;
}

/* ===========================================================================
 * FUNCTION : dummy_ret_int
 * ADDRESS  : 0x00481400 .. 0x0048140f   (IDA ea 0x481400)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:2301   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x20928b
 * STATUS   : ok (hexrays)
 * SUMMARY  : link anchor returning its argument
 * ========================================================================= */
int dummy_ret_int(int v)
{
  dummy_int_wk = v;
  return v;
}

/* ===========================================================================
 * FUNCTION : dummy_ret_intp
 * ADDRESS  : 0x00481410 .. 0x0048141a   (IDA ea 0x481410)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:2307   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2092a9
 * STATUS   : ok (hexrays)
 * SUMMARY  : link anchor returning a pointer-sized sentinel
 * ========================================================================= */
int * dummy_ret_intp(int v)
{
  dummy_intp_wk = (volatile int *)v;
  return (int *)v;
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_ConsoleHandler
 * ADDRESS  : 0x0048141c .. 0x00481477   (IDA ea 0x48141c)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:4018   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2092c7
 * STATUS   : ok (hexrays)
 * SUMMARY  : Win32 console ctrl handler (Ctrl-C etc.) -> Cleanup
 * ========================================================================= */
BOOL I2jPipeline_ConsoleHandler(DWORD dwCtrlType)
{
  BOOL v1;

  g_printerr("Console handler called with code %d\n", dwCtrlType);
  if ( dwCtrlType == 1 )
  {
    g_printerr("    Ignored\n");
    v1 = 1;
  }
  else
  {
    v1 = dwCtrlType != 0 && dwCtrlType - 5 <= 1;
  }
  Sleep(0xBB8u);
  return v1;
}

/* ===========================================================================
 * FUNCTION : _GetOmForList
 * ADDRESS  : 0x00481478 .. 0x0048154c   (IDA ea 0x481478)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:4096   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x20938e
 * STATUS   : ok (hexrays)
 * SUMMARY  : find the TwcOutMgr owning an output list node
 * ========================================================================= */
TwcOutMgr * _GetOmForList(I2JPipeline * self, GSList * list)
{
  GSList *v2;
  TwcMultiOutMgr *v3;
  int type;
  GstBin *bin;
  TwcNullOutMgr *v7;
  char *dpiInPids;
  BOOL v9;
  int v10;
  GstBin *v11;

  v2 = list;
  if ( list != NULL )
  {
    if ( g_slist_length(list) == 1 )
    {
      return (TwcOutMgr *)list->data;
    }
    else
    {
      v3 = twc_multi_out_mgr_new();
      type = gst_bin_get_type();
      bin = (GstBin *)g_type_check_instance_cast(self->pipeline, type);
      twc_out_mgr_open(&v3->base, bin);
      do
      {
        twc_multi_out_mgr_attach_output_mgr(v3, (TwcOutMgr *)v2->data);
        v2 = v2->next;
      }
      while ( v2 != NULL );
      return &v3->base;
    }
  }
  else
  {
    v7 = twc_null_out_mgr_new();
    v7->do_audio = 0;
    dpiInPids = self->dpiInPids;
    v9 = dpiInPids != NULL && *dpiInPids != 0;
    v7->do_dpi = v9;
    v10 = gst_bin_get_type();
    v11 = (GstBin *)g_type_check_instance_cast(self->pipeline, v10);
    twc_out_mgr_open(&v7->base, v11);
    g_printerr("No outputs specified.  Using null output manager\n");
    return &v7->base;
  }
}

/* ===========================================================================
 * FUNCTION : _GetNielsenSid
 * ADDRESS  : 0x0048154c .. 0x00481577   (IDA ea 0x48154c)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:4141   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2094a3
 * STATUS   : ok (hexrays)
 * SUMMARY  : pick the Nielsen SID for HD/ANF combinations
 * ========================================================================= */
const gchar * _GetNielsenSid(I2JPipeline * self, gboolean isHd, gboolean isAnf)
{
  if ( isAnf != 0 )
    return self->nielsenSidAnf;
  if ( isHd != 0 )
    return self->nielsenSidHd;
  return self->nielsenSid;
}

/* ===========================================================================
 * FUNCTION : I2jPipeline_AnfSwitchNielsenSid
 * ADDRESS  : 0x00481578 .. 0x00481630   (IDA ea 0x481578)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:4156   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x2094d4
 * STATUS   : ok (hexrays)
 * SUMMARY  : switch the Nielsen SID at the given PTS when ANF toggles
 * ========================================================================= */
void I2jPipeline_AnfSwitchNielsenSid(I2JPipeline * self, gboolean isAnf, gint64 pts)
{
  TwcCirrusOutMgr *cirrus_out_mgr;
  char *sid;
  TwcEncoderOutMgr *v5;
  char *nielsenSidAnf;
  TwcEncoderOutMgr *v7;
  char *nielsenSidHd;

  cirrus_out_mgr = self->cirrus_out_mgr;
  if ( cirrus_out_mgr != NULL )
  {
    if ( isAnf != 0 )
      sid = self->nielsenSidAnf;
    else
      sid = self->nielsenSid;
    twc_out_mgr_nielsen_switch(&cirrus_out_mgr->base, sid, pts);
  }
  v5 = self->encoder_out_mgrs[0];
  if ( v5 != NULL )
  {
    if ( isAnf != 0 )
      nielsenSidAnf = self->nielsenSidAnf;
    else
      nielsenSidAnf = self->nielsenSid;
    twc_out_mgr_nielsen_switch(&v5->base, nielsenSidAnf, pts);
  }
  v7 = self->encoder_out_mgrs[1];
  if ( v7 != NULL )
  {
    if ( isAnf != 0 )
      nielsenSidHd = self->nielsenSidAnf;
    else
      nielsenSidHd = self->nielsenSidHd;
    twc_out_mgr_nielsen_switch(&v7->base, nielsenSidHd, pts);
  }
}

/* ===========================================================================
 * FUNCTION : ConsoleCommand
 * ADDRESS  : 0x00481630 .. 0x004854fd   (IDA ea 0x481630)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:2326   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x209604
 * STATUS   : ok (hexrays)
 * SUMMARY  : dispatch one console/telnet command line
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void ConsoleCommand(I2JPipeline * self, char * str))
 * ========================================================================= */
static void ConsoleCommand(I2JPipeline *self, char *str)
{
  char *v3;
  char *Buffer;
  GstClockTime time; // rax
  int v6;
  int v7;
  guint64 v8; // rax
  int v9;
  int v10;
  int v11;
  GstClockTime v12; // rax
  int v13;
  int v14;
  int type;
  int v16;
  const CHAR *v17;
  int v18;
  int v19;
  int v20;
  int new_latency;
  int v22;
  int v23;
  int v24;
  int v25;
  int v26;
  GstElement *v27;
  GstElement *v28;
  gchar *Property;
  TwcPadMonitor *ProbeByName;
  gchar *v31;
  char ***p_argv;
  int argc;
  int v34;
  I2JPipeline *v35;
  GstElement *v36;
  GstElement *v37;
  int v38;
  int traceFlags;
  TwcCirrusOutMgr *v40;
  TwcGstThreadMgr *p_threadMgr;
  TwcCirrusSink *v42;
  int v43;
  TwcMpegTsMux *enc_out_ts_mux;
  int v45;
  void *v46;
  TwcCirrusOutMgr *v47;
  int v48;
  TwcCirrusOutMgr *cirrus_out_mgr;
  TwcEncoderOutMgr *v50;
  TwcTsPgmMgr *pgm_mgr;
  TwcTsPgmMgrPgm *prog_by_index;
  TwcTsPgmMgrRc v53;
  gint64 last_timestamp; // rax
  gint64 v55; // rcx
  double v56; // st7
  double v57; // st7
  TwcHdSdOutMgr *v58;
  int v59;
  int v60;
  int v61;
  TwcEncoderOutMgr *v62;
  ULONG v63;
  DWORD v64;
  char *v65;
  ULONG v66;
  DWORD v67;
  ULONG v68;
  DWORD LastError;
  gint16 v70;
  int v71;
  TwcHdSdOutMgr *hdsd_out_mgr;
  double lpParameters; // [esp+Ch] [ebp-2C0h]
  double lpDirectory_4; // [esp+14h] [ebp-2B8h]
  int v75; // [esp+30h] [ebp-29Ch]
  const char *v76; // [esp+30h] [ebp-29Ch]
  gint64 start_ts; // [esp+38h] [ebp-294h]
  int r; // [esp+58h] [ebp-274h]
  int g; // [esp+5Ch] [ebp-270h]
  ULONG bytesReturned[4]; // [esp+60h] [ebp-26Ch]
  guint8 pid[5]; // [esp+70h] [ebp-25Ch] OVERLAPPED
  int pkts[4]; // [esp+80h] [ebp-24Ch]
  guint64 pos; // [esp+90h] [ebp-23Ch]
  GstClockTime min_latency; // [esp+98h] [ebp-234h]
  GstClockTime max_latency; // [esp+A0h] [ebp-22Ch]
  /* Hex-Rays merged several per-command stack buffers; DWARF gives them as
   * separate block locals (ename[128] :2459/:2498, args int[3] :3009,
   * prop[128] :2460 -> sysTs storage, val[128] :2461 / name[256] :2602 /
   * qpp QueryPerformanceParams :3091 -> qpp).  Typed here so no command
   * writes past its object. */
  char ename_0[128];
  int args[3];
  TwcVizGstTimestamp sysTs[8]; // [esp+130h] [ebp-19Ch]
  char qpp[256];

  if ( *str != 0 )
  {
    v3 = str;
    if ( *str == 10 )
    {
LABEL_106:
      *v3 = 0;
    }
    else
    {
      while ( *++v3 != 0 )
      {
        if ( *v3 == 10 )
          goto LABEL_106;
      }
    }
  }
  g_print("%s\n", str);
  if ( *str != 0 )
  {
    Buffer = str;
    if ( *str == 32 )
    {
LABEL_105:
      *Buffer++ = 0;
    }
    else
    {
      while ( *++Buffer != 0 )
      {
        if ( *Buffer == 32 )
          goto LABEL_105;
      }
    }
    if ( strcmp(str, "help") == 0 )
    {
      if ( Buffer == NULL )
      {
        g_print("%-10s: %s\n", "dot", "Write graph of pipeline to file <details x>.");
        g_print("%-10s: %s\n", "q", "Quit");
        g_print("%-10s: %s\n", "qq", "Quit quietly");
        g_print("%-10s: %s\n", "sleep", "Sleep <ms>");
        g_print("%-10s: %s\n", "pos", "Show positions.");
        g_print("%-10s: %s\n", "einfo", "Show element information <elem>.");
        g_print("%-10s: %s\n", "prop", "Show/set element property <element> <prop> [<new-val>].");
        g_print("%-10s: %s\n", "latency", "Show latency <element>.");
        g_print("%-10s: %s\n", "pause", "Pause stream.");
        g_print("%-10s: %s\n", "play", "Play stream.");
        g_print("%-10s: %s\n", "ready", "Ready (state).");
        g_print("%-10s: %s\n", "status", "Display status.");
        g_print("%-10s: %s\n", "args", "Display command line args.");
        g_print("%-10s: %s\n", "udp", "Show UDP stats.");
        g_print("%-10s: %s\n", "mixerperf", "Show video mixer performance.");
        g_print("%-10s: %s\n", "debug", "Set Debug threshold.  <dbg-wild> <level>.");
        g_print("%-10s: %s\n", "trace", "Set trace flags <hex>.");
        g_print("%-10s: %s\n", "probes", "Display pad probes.");
        g_print("%-10s: %s\n", "pools", "Display known buffer pools");
        g_print("%-10s: %s\n", "probeflags", "Set Probe flags. <name> <flags hex>");
        g_print("%-10s: %s\n", "probesoff", "Silence all probes");
        g_print("%-10s: %s\n", "threads", "Show Thread info. [<wild>]");
        g_print("%-10s: %s\n", "threadpri", "Show Thread Priorities [<wild>]");
        g_print("%-10s: %s\n", "threadsall", "Show Thread info.");
        g_print("%-10s: %s\n", "ver", "Display version info.");
        g_print("%-10s: %s\n", "flashpop", "Set flash/pop lip synch mode <on>");
        g_print("%-10s: %s\n", "break", "Enter debugger");
        g_print("%-10s: %s\n", "crash", "Test exception handler");
        g_print("%-10s: %s\n", "udtrace", "Set MPEG User Data trace bits");
        g_print("%-10s: %s\n", "seitrace", "Set h.264 trace bits");
        g_print("%-10s: %s\n", "pcr", "Status of PCR tracking");
        g_print("%-10s: %s\n", "queues", "Dump queues [<match>]");
        g_print("%-10s: %s\n", "elements", "Dump elements");
        g_print("%-10s: %s\n", "queuelog", "Print queue info <secs>");
        g_print("%-10s: %s\n", "waste", "Waste memory (in MB)");
        g_print("%-10s: %s\n", "mem", "Print Memory info [<secs>]");
        g_print("%-10s: %s\n", "viz", "Show viz status. [<resynch>, <latency ms.>]");
        goto LABEL_175;
      }
LABEL_13:
      if ( *Buffer == 0
        || g_strrstr("dot", Buffer) != 0
        || g_strrstr("Write graph of pipeline to file <details x>.", Buffer) != 0 )
      {
        g_print("%-10s: %s\n", "dot", "Write graph of pipeline to file <details x>.");
      }
      if ( *Buffer == 0 || g_strrstr("q", Buffer) != 0 || g_strrstr("Quit", Buffer) != 0 )
        g_print("%-10s: %s\n", "q", "Quit");
      if ( *Buffer == 0 || g_strrstr("qq", Buffer) != 0 || g_strrstr("Quit quietly", Buffer) != 0 )
        g_print("%-10s: %s\n", "qq", "Quit quietly");
      if ( *Buffer == 0 || g_strrstr("sleep", Buffer) != 0 || g_strrstr("Sleep <ms>", Buffer) != 0 )
        g_print("%-10s: %s\n", "sleep", "Sleep <ms>");
      if ( *Buffer == 0 || g_strrstr("pos", Buffer) != 0 || g_strrstr("Show positions.", Buffer) != 0 )
        g_print("%-10s: %s\n", "pos", "Show positions.");
      if ( *Buffer == 0 || g_strrstr("einfo", Buffer) != 0 || g_strrstr("Show element information <elem>.", Buffer) != 0 )
        g_print("%-10s: %s\n", "einfo", "Show element information <elem>.");
      if ( *Buffer == 0
        || g_strrstr("prop", Buffer) != 0
        || g_strrstr("Show/set element property <element> <prop> [<new-val>].", Buffer) != 0 )
      {
        g_print("%-10s: %s\n", "prop", "Show/set element property <element> <prop> [<new-val>].");
      }
      if ( *Buffer == 0 || g_strrstr("latency", Buffer) != 0 || g_strrstr("Show latency <element>.", Buffer) != 0 )
        g_print("%-10s: %s\n", "latency", "Show latency <element>.");
      if ( *Buffer == 0 || g_strrstr("pause", Buffer) != 0 || g_strrstr("Pause stream.", Buffer) != 0 )
        g_print("%-10s: %s\n", "pause", "Pause stream.");
      if ( *Buffer == 0 || g_strrstr("play", Buffer) != 0 || g_strrstr("Play stream.", Buffer) != 0 )
        g_print("%-10s: %s\n", "play", "Play stream.");
      if ( *Buffer == 0 || g_strrstr("ready", Buffer) != 0 || g_strrstr("Ready (state).", Buffer) != 0 )
        g_print("%-10s: %s\n", "ready", "Ready (state).");
      if ( *Buffer == 0 || g_strrstr("status", Buffer) != 0 || g_strrstr("Display status.", Buffer) != 0 )
        g_print("%-10s: %s\n", "status", "Display status.");
      if ( *Buffer == 0 || g_strrstr("args", Buffer) != 0 || g_strrstr("Display command line args.", Buffer) != 0 )
        g_print("%-10s: %s\n", "args", "Display command line args.");
      if ( *Buffer == 0 || g_strrstr("udp", Buffer) != 0 || g_strrstr("Show UDP stats.", Buffer) != 0 )
        g_print("%-10s: %s\n", "udp", "Show UDP stats.");
      if ( *Buffer == 0
        || g_strrstr("mixerperf", Buffer) != 0
        || g_strrstr("Show video mixer performance.", Buffer) != 0 )
      {
        g_print("%-10s: %s\n", "mixerperf", "Show video mixer performance.");
      }
      if ( *Buffer == 0
        || g_strrstr("debug", Buffer) != 0
        || g_strrstr("Set Debug threshold.  <dbg-wild> <level>.", Buffer) != 0 )
      {
        g_print("%-10s: %s\n", "debug", "Set Debug threshold.  <dbg-wild> <level>.");
      }
      if ( *Buffer == 0 || g_strrstr("trace", Buffer) != 0 || g_strrstr("Set trace flags <hex>.", Buffer) != 0 )
        g_print("%-10s: %s\n", "trace", "Set trace flags <hex>.");
      if ( *Buffer == 0 || g_strrstr("probes", Buffer) != 0 || g_strrstr("Display pad probes.", Buffer) != 0 )
        g_print("%-10s: %s\n", "probes", "Display pad probes.");
      if ( *Buffer == 0 || g_strrstr("pools", Buffer) != 0 || g_strrstr("Display known buffer pools", Buffer) != 0 )
        g_print("%-10s: %s\n", "pools", "Display known buffer pools");
      if ( *Buffer == 0
        || g_strrstr("probeflags", Buffer) != 0
        || g_strrstr("Set Probe flags. <name> <flags hex>", Buffer) != 0 )
      {
        g_print("%-10s: %s\n", "probeflags", "Set Probe flags. <name> <flags hex>");
      }
      if ( *Buffer == 0 || g_strrstr("probesoff", Buffer) != 0 || g_strrstr("Silence all probes", Buffer) != 0 )
        g_print("%-10s: %s\n", "probesoff", "Silence all probes");
      if ( *Buffer == 0 || g_strrstr("threads", Buffer) != 0 || g_strrstr("Show Thread info. [<wild>]", Buffer) != 0 )
        g_print("%-10s: %s\n", "threads", "Show Thread info. [<wild>]");
      if ( *Buffer == 0
        || g_strrstr("threadpri", Buffer) != 0
        || g_strrstr("Show Thread Priorities [<wild>]", Buffer) != 0 )
      {
        g_print("%-10s: %s\n", "threadpri", "Show Thread Priorities [<wild>]");
      }
      if ( *Buffer == 0 || g_strrstr("threadsall", Buffer) != 0 || g_strrstr("Show Thread info.", Buffer) != 0 )
        g_print("%-10s: %s\n", "threadsall", "Show Thread info.");
      if ( *Buffer == 0 || g_strrstr("ver", Buffer) != 0 || g_strrstr("Display version info.", Buffer) != 0 )
        g_print("%-10s: %s\n", "ver", "Display version info.");
      if ( *Buffer == 0
        || g_strrstr("flashpop", Buffer) != 0
        || g_strrstr("Set flash/pop lip synch mode <on>", Buffer) != 0 )
      {
        g_print("%-10s: %s\n", "flashpop", "Set flash/pop lip synch mode <on>");
      }
      if ( *Buffer == 0 || g_strrstr("break", Buffer) != 0 || g_strrstr("Enter debugger", Buffer) != 0 )
        g_print("%-10s: %s\n", "break", "Enter debugger");
      if ( *Buffer == 0 || g_strrstr("crash", Buffer) != 0 || g_strrstr("Test exception handler", Buffer) != 0 )
        g_print("%-10s: %s\n", "crash", "Test exception handler");
      if ( *Buffer == 0 || g_strrstr("udtrace", Buffer) != 0 || g_strrstr("Set MPEG User Data trace bits", Buffer) != 0 )
        g_print("%-10s: %s\n", "udtrace", "Set MPEG User Data trace bits");
      if ( *Buffer == 0 || g_strrstr("seitrace", Buffer) != 0 || g_strrstr("Set h.264 trace bits", Buffer) != 0 )
        g_print("%-10s: %s\n", "seitrace", "Set h.264 trace bits");
      if ( *Buffer == 0 || g_strrstr("pcr", Buffer) != 0 || g_strrstr("Status of PCR tracking", Buffer) != 0 )
        g_print("%-10s: %s\n", "pcr", "Status of PCR tracking");
      if ( *Buffer == 0 || g_strrstr("queues", Buffer) != 0 || g_strrstr("Dump queues [<match>]", Buffer) != 0 )
        g_print("%-10s: %s\n", "queues", "Dump queues [<match>]");
      if ( *Buffer == 0 || g_strrstr("elements", Buffer) != 0 || g_strrstr("Dump elements", Buffer) != 0 )
        g_print("%-10s: %s\n", "elements", "Dump elements");
      if ( *Buffer == 0 || g_strrstr("queuelog", Buffer) != 0 || g_strrstr("Print queue info <secs>", Buffer) != 0 )
        g_print("%-10s: %s\n", "queuelog", "Print queue info <secs>");
      if ( *Buffer == 0 || g_strrstr("waste", Buffer) != 0 || g_strrstr("Waste memory (in MB)", Buffer) != 0 )
        g_print("%-10s: %s\n", "waste", "Waste memory (in MB)");
      if ( *Buffer == 0 || g_strrstr("mem", Buffer) != 0 || g_strrstr("Print Memory info [<secs>]", Buffer) != 0 )
        g_print("%-10s: %s\n", "mem", "Print Memory info [<secs>]");
      if ( *Buffer == 0
        || g_strrstr("viz", Buffer) != 0
        || g_strrstr("Show viz status. [<resynch>, <latency ms.>]", Buffer) != 0 )
      {
        g_print("%-10s: %s\n", "viz", "Show viz status. [<resynch>, <latency ms.>]");
      }
      if ( *Buffer != 0 && g_strrstr("vizfast", Buffer) == 0 && g_strrstr("Run viz really fast. [<on>]", Buffer) == 0 )
      {
LABEL_176:
        /* command dispatch table: names are the shipped strings listed in the file header */
        keyboard_help("viztest", "fiddle with timestamp", Buffer);
        keyboard_help("svc", "SimViz Color <r> <g> <b> <a>", Buffer);
        keyboard_help("fmdebug", "Frame Mux debug. sim: 1-cc, 2-vitc, 4-gpi log: 100-cc, 200-vitc, 400-gpi", Buffer);
        keyboard_help("fmcmd", "Issue command to FrameMux", Buffer);
        keyboard_help("tmcmd", "Issue command to TS mux", Buffer);
        keyboard_help("uscmd", "Issue command to UDP sink", Buffer);
        keyboard_help("cscmd", "Issue command to CirrusSink", Buffer);
        keyboard_help("vdcmd", "Issue command to video decoder", Buffer);
        keyboard_help("vecmd", "Issue command to SD video encoder", Buffer);
        keyboard_help("vehcmd", "Issue command to HD video encoder", Buffer);
        keyboard_help("gdcmd", "Issue command to graphics(VIZ) demux", Buffer);
        keyboard_help("ts1cmd", "Issue command to transport source", Buffer);
        keyboard_help("ts2cmd", "Issue command to transport source", Buffer);
        keyboard_help("amxcmd", "Issue command to audio mixer", Buffer);
        keyboard_help("vmxcmd", "Issue command to video mixer", Buffer);
        keyboard_help("cccmd", "Chroma conversion RGB=>YUV", Buffer);
        keyboard_help("vscmd", "Issue command to video scaler", Buffer);
        keyboard_help("ql", "do latency query (debug)", Buffer);
        keyboard_help("ts1drop", "Drop n transport packets", Buffer);
        keyboard_help("ts2drop", "Drop n transport packets", Buffer);
        keyboard_help("ts1errgen", "Random TS errors <ms min> <ms max> <pkts min> <pkts max>", Buffer);
        keyboard_help("ts2errgen", "Random TS errors <ms min> <ms max> <pkts min> <pkts max>", Buffer);
        keyboard_help("ts1route", "Route <pid> <0-discard, 1-demux>", Buffer);
        keyboard_help("health", "Print Health status [<secs>] [<mask>]", Buffer);
        keyboard_help("healthsum", "Print Health summary", Buffer);
        keyboard_help("sum", "Print status summary", Buffer);
        keyboard_help("vitc", "Print VITC status", Buffer);
        keyboard_help("prcstatus", "Status", Buffer);
        keyboard_help("prcdebug", "Set debug flags", Buffer);
        keyboard_help("cdd", "Cirrus Driver debug <fc> <p1> <p2>", Buffer);
        keyboard_help("cdex", "Cirrus Driver exerciser <fc> <p1> <p2> <sleep ms.>)", Buffer);
        keyboard_help("cds", "Cirrus Driver stats", Buffer);
        keyboard_help("cdhealth", "Cirrus Driver Get Health (testing)", Buffer);
        keyboard_help("cdperf", "Cirrus Driver Query Performance", Buffer);
        keyboard_help("ddcmd", "Issue command to Dolby Decoder", Buffer);
        keyboard_help("decmd", "Issue command to SD Dolby Encoder", Buffer);
        keyboard_help("dehcmd", "Issue command to HD Dolby Encoder", Buffer);
        keyboard_help("deecmd", "Issue command to EM Dolby Encoder", Buffer);
#if I2J_V615
        /* 6.15.1 0x48c226 / 0x48c237, DWARF I2JPipeline.c:3152 / 3157: help
         * for the two new console commands "necmd" / "nehcmd".  The help call
         * and the command's strcmp share one source line (per-command macro,
         * 5 source lines per command), hence +10 lines for everything after
         * the command table. */
        keyboard_help("necmd", "Issue command to SD nielsen encoder", Buffer);
        keyboard_help("nehcmd", "Issue command to HD nielsen encoder", Buffer);
#endif
        keyboard_help("emsrc", "Switch EM src. 0-norm, 1-EM, 2-Tone, 3-Auto", Buffer);
        keyboard_help("emstatus", "EM status", Buffer);
        keyboard_help("dmd", "Dump Dolby metadata <level>", Buffer);
        keyboard_help("ddt", "Dump dolby decoder timestamps", Buffer);
        keyboard_help("vc", "Video cut l | r | c | f | w | z | t [<left> <right> <top> <bottom>]", Buffer);
        keyboard_help("pmswix", "Switch Bcst Program <ix> <secs>", Buffer);
        keyboard_help("pmstatus", "Program manager Summary <level>", Buffer);
        keyboard_help("s", "Quick Summary", Buffer);
        keyboard_help("pout", "Print to stdout", Buffer);
        keyboard_help("perr", "Print to stderr", Buffer);
        keyboard_help("anf", "ANF <on> <sec>", Buffer);
        keyboard_help("discard", "Discard output <on>", Buffer);
#ifdef I2J_HAVE_MSDK
        keyboard_help("qsa", "Quick sysnc eval adapter", Buffer);   /* jr only; text verbatim */
#endif
        keyboard_help("rpcstatus", "Display rpc server status", Buffer);
        if ( *str == 0 )
        {
LABEL_177:
          g_print("\n");
          goto LABEL_138;
        }
        goto LABEL_138;
      }
LABEL_175:
      g_print("%-10s: %s\n", "vizfast", "Run viz really fast. [<on>]");
      goto LABEL_176;
    }
  }
  else
  {
    Buffer = str;
    if ( strcmp(str, "help") == 0 )
      goto LABEL_13;
  }
  if ( strcmp(str, "dot") == 0 )
  {
    pkts[0] = 15;
    strcpy(qpp, "test");
    sscanf(Buffer, "%s %x", qpp, pkts);
    v14 = pkts[0];
    type = gst_bin_get_type();
    v16 = g_type_check_instance_cast(self->pipeline, type);
    gst_debug_bin_to_dot_file(v16, v14, qpp);
    v17 = (const CHAR *)g_strdup_printf("%s.dot", qpp);
    ShellExecuteA(NULL, NULL, self->gveditPath, v17, NULL, 3);
    g_free(v17);
    goto LABEL_138;
  }
  if ( strcmp(str, "q") == 0 )
  {
    g_main_loop_quit(self->main_loop);
    goto LABEL_138;
  }
  if ( strcmp(str, "qq") == 0 )
  {
    self->quietExit = 1;
    g_main_loop_quit(self->main_loop);
    goto LABEL_138;
  }
  if ( strcmp(str, "sleep") == 0 )
  {
    sscanf(Buffer, "%d", &ms);
    Sleep(ms);
    goto LABEL_138;
  }
  if ( strcmp(str, "pos") == 0 )
  {
    /* GST_TIME_ARGS expansions written back as the macro */
    if ( self->curClock != NULL )
    {
      time = gst_clock_get_time(self->curClock);
      g_print("Clock Time:    %u:%02u:%02u.%09u\n", GST_TIME_ARGS(time));
    }
    if ( gst_element_query_position(self->pipeline, GST_FORMAT_TIME, (gint64 *)&max_latency) != 0 )
      g_print("Pipeline Time: %u:%02u:%02u.%09u\n", GST_TIME_ARGS(max_latency));
    goto LABEL_138;
  }
  if ( strcmp(str, "einfo") == 0 )
  {
    v22 = gst_bin_get_type();
    v23 = g_type_check_instance_cast(self->pipeline, v22);
    v20 = gst_bin_get_by_name(v23, Buffer);
    if ( v20 == 0 )
    {
      g_print("Not found\n");
      goto LABEL_138;
    }
    if ( gst_element_query_position(v20, 3, &pos) != 0 )
    {
      g_print("Position:    %u:%02u:%02u.%09u\n", GST_TIME_ARGS(pos));
    }
    new_latency = gst_query_new_latency();
    if ( gst_element_query(v20, new_latency) != 0 )
    {
      gst_query_parse_latency(new_latency, pkts, &min_latency, &max_latency);
      g_print(
        "Live:        %d\nMin Latency: %f\nMax Latency: %f\n",
        pkts[0],
        (double)min_latency / 1000000000.0,
        (double)min_latency / 1000000000.0);
    }
LABEL_150:
    gst_mini_object_unref(new_latency);
    g_object_unref(v20);
    goto LABEL_138;
  }
  if ( strcmp(str, "prop") == 0 )
  {
    v24 = sscanf(Buffer, "%s %s %s", ename_0, sysTs, qpp);
    v25 = gst_bin_get_type();
    v26 = g_type_check_instance_cast(self->pipeline, v25);
    v27 = (GstElement *)gst_bin_get_by_name(v26, ename_0);
    v28 = v27;
    if ( v27 != NULL )
    {
      Property = TwcGstUtil_GetProperty(v27, (const gchar *)sysTs);
      v76 = Property;
      if ( v24 == 3 )
      {
        TwcGstUtil_SetProperty(v28, (const gchar *)sysTs, qpp);
        v31 = TwcGstUtil_GetProperty(v28, (const gchar *)sysTs);
        g_print("Changed %s from %s to %s\n", (const char *)sysTs, v76, v31);
        g_free(v31);
      }
      else
      {
        g_print("%s is %s\n", (const char *)sysTs, Property);
      }
      g_free(v76);
      g_object_unref(v28);
    }
    else
    {
      g_print("Element not found\n");
    }
    goto LABEL_138;
  }
  if ( strcmp(str, "latency") == 0 )
  {
    sscanf(Buffer, "%s", qpp);
    v18 = gst_bin_get_type();
    v19 = g_type_check_instance_cast(self->pipeline, v18);
    v20 = gst_bin_get_by_name(v19, qpp);
    if ( v20 == 0 )
    {
      g_print("Element not found\n");
      goto LABEL_138;
    }
    new_latency = gst_query_new_latency();
    if ( gst_element_query(v20, new_latency) != 0 )
    {
      gst_query_parse_latency(new_latency, pkts, &min_latency, &max_latency);
      g_print(
        "live=%d, min=%5.3f, max=%5.3f\n",
        pkts[0],
        (double)min_latency / 1000000000.0,
        (double)max_latency / 1000000000.0);
    }
    else
    {
      g_print("failed\n");
    }
    goto LABEL_150;
  }
  if ( strcmp(str, "pause") == 0 )
  {
    if ( gst_element_set_state(self->pipeline, 3) == 0 )
      Cleanup(self, "Unable to set the pipeline to the paused state.");
    goto LABEL_138;
  }
  if ( strcmp(str, "play") == 0 )
  {
    if ( gst_element_set_state(self->pipeline, 4) == 0 )
      Cleanup(self, "Unable to set the pipeline to the playing state.");
    goto LABEL_138;
  }
  if ( strcmp(str, "ready") == 0 )
  {
    if ( gst_element_set_state(self->pipeline, 2) == 0 )
      Cleanup(self, "Unable to set the pipeline to the ready state.");
    goto LABEL_138;
  }
  if ( strcmp(str, "status") == 0 )
  {
    CMD_status(self);
    CMD_encrates(self);
    goto LABEL_138;
  }
  if ( strcmp(str, "args") == 0 )
  {
    p_argv = &self->argv;
    argc = self->argc;
    if ( self->argc > 0 )
    {
      v34 = 0;
      do
      {
        if ( (*p_argv)[v34] != NULL )
        {
          g_print("%s\n", (*p_argv)[v34]);
          argc = self->argc;
        }
        ++v34;
      }
      while ( v34 < argc );
    }
    goto LABEL_138;
  }
  if ( strcmp(str, "udp") == 0 )
  {
    v35 = self;
    v36 = self->ts_udp_src[0];
    if ( v36 != NULL )
    {
      g_printerr("ts%d:\n", 1);
      g_object_set(v36, "debug-str", "dump", 0);
      v35 = self;
    }
    v37 = v35->ts_udp_src[1];
    if ( v37 != NULL )
    {
      g_printerr("ts%d:\n", 2);
      g_object_set(v37, "debug-str", "dump", 0);
    }
    goto LABEL_138;
  }
  if ( strcmp(str, "mixerperf") == 0 )
  {
    v38 = atoi(Buffer);
    g_object_set(self->vid_out_mixer, "log-perf", v38, 0);
    goto LABEL_138;
  }
  if ( strcmp(str, "debug") == 0 )
  {
    pkts[0] = 0;
    sscanf(Buffer, "%s %d", qpp, pkts);
    gst_debug_set_threshold_for_name(qpp, pkts[0]);
    goto LABEL_138;
  }
  if ( strcmp(str, "trace") == 0 )
  {
    sscanf(Buffer, "%x", &self->traceFlags);
    traceFlags = self->traceFlags;
    self->twcPcr.trace_level = (traceFlags & 8) != 0;
    self->time_keeper.trace_flags = (traceFlags >> 8) & 7;
    goto LABEL_138;
  }
  if ( strcmp(str, "probes") == 0 )
  {
    TwcPadMonitorMgr_PrintStatsProbes(&self->padMonitorMgr);
    goto LABEL_138;
  }
  if ( strcmp(str, "pools") == 0 )
  {
    TwcPadMonitor_PrintPools();
    goto LABEL_138;
  }
  if ( strcmp(str, "probeflags") == 0 )
  {
    pkts[0] = 1;
    qpp[0] = 0;
    sscanf(Buffer, "%s %X", qpp, pkts);
    ProbeByName = TwcPadMonitorMgr_FindProbeByName(&self->padMonitorMgr, qpp);
    if ( ProbeByName != NULL )
      ProbeByName->flags = pkts[0];
    goto LABEL_138;
  }
  if ( strcmp(str, "probesoff") == 0 )
  {
    TwcPadMonitorMgr_UpdateFlags(&self->padMonitorMgr, 2, 0);
    goto LABEL_138;
  }
  if ( strcmp(str, "threads") == 0 )
  {
    if ( beenHere != 0 )
    {
      p_threadMgr = &self->threadMgr;
    }
    else
    {
      beenHere = 1;
      p_threadMgr = &self->threadMgr;
      TwcGstThreadMgr_AddAllThreads(&self->threadMgr);
    }
    TwcGstThreadMgr_RemoveDeadThreads(&i2jPipeline.threadMgr);
    TwcGstThreadMgr_PrintThreads(p_threadMgr, Buffer);
    goto LABEL_138;
  }
  if ( strcmp(str, "threadpri") == 0 )
  {
    TwcGstThreadMgr_PrintThreadPrioritys(&self->threadMgr, Buffer);
    goto LABEL_138;
  }
  if ( strcmp(str, "threadsall") == 0 )
  {
    TwcGstThreadMgr_AddAllThreads(&self->threadMgr);
    goto LABEL_138;
  }
  if ( strcmp(str, "ver") == 0 )
  {
    g_print(
      "%s %s\n",
      I2J_VERSION_STRING,
      I2J_VERSION_NOTE);
    g_print(I2J_BUILT_STRING);   /* hd "Built Oct 16 2015 12:00:20\n", jr "...12:00:59\n" */
    goto LABEL_138;
  }
  if ( strcmp(str, "flashpop") == 0 )
  {
    pkts[0] = 1;
    sscanf(Buffer, "%d", pkts);
    v42 = (TwcCirrusSink *)gst_bin_get_by_name(self->pipeline, "cirrus_sink");
    if ( v42 != NULL )
      TwcCirrusSink_SetFlashPop(v42, pkts[0] != 0);
    else
      g_print("CirrusSink not found\n");
    goto LABEL_138;
  }
  if ( strcmp(str, "break") == 0 )
  {
    __debugbreak();
    goto LABEL_138;
  }
  if ( strcmp(str, "crash") == 0 )
  {
    pkts[0] = 1;
    *(guint32 *)pid = 305419896;
    sscanf(Buffer, "%d", pkts);
    if ( pkts[0] == 3 )
    {
      v48 = g_malloc(16);
      *(guint32 *)(v48 + 16) = 99;
      g_free(v48);
    }
    else if ( pkts[0] > 3 )
    {
      if ( pkts[0] == 4 )
      {
        v43 = g_malloc(16);
        *(guint32 *)(v43 + 16) = 99;
        goto LABEL_299;
      }
      if ( pkts[0] == 99 )
      {
        dummy_intp_wk = (volatile int *)&pid[1];
        v43 = *(guint32 *)&pid[1];
        goto LABEL_299;
      }
    }
    else
    {
      if ( pkts[0] == 1 )
      {
        dummy_int_wk = 0;
        v43 = *(guint32 *)pid / dummy_int_wk;   /* divide by the volatile zero */
        goto LABEL_299;
      }
      if ( pkts[0] == 2 )
      {
        dummy_intp_wk = (volatile int *)4;
        v43 = *dummy_intp_wk;                   /* read through the volatile pointer */
        goto LABEL_299;
      }
    }
    v43 = *(guint32 *)pid;
LABEL_299:
    dummy_int_wk = v43;
    goto LABEL_138;
  }
  if ( strcmp(str, "udtrace") == 0 )
  {
    sscanf(Buffer, "%x", &self->mpegUserData->trace_level);
    goto LABEL_138;
  }
  if ( strcmp(str, "seitrace") == 0 )
  {
    sscanf(Buffer, "%x", &self->seiMgr->trace_level);
    goto LABEL_138;
  }
  if ( strcmp(str, "pcr") == 0 )
  {
    pkts[0] = 0;
    if ( self->twcStreamClock != NULL )
    {
      sscanf(Buffer, "%d", pkts);
      if ( pkts[0] != 0 )
        twc_stream_clock_set_skew(self->twcStreamClock, 1000000LL * pkts[0]);
    }
    LogClock(self);
    goto LABEL_138;
  }
  if ( strcmp(str, "queues") == 0 )
  {
    TwcGstUtil_DumpQueues((GstBin *)self->pipeline, Buffer, 0);
    goto LABEL_138;
  }
  if ( strcmp(str, "elements") == 0 )
  {
    TwcGstUtil_DumpElements((GstBin *)self->pipeline, Buffer, 0, 0);
    goto LABEL_138;
  }
  if ( strcmp(str, "queuelog") == 0 )
  {
    pkts[0] = 1;
    sscanf(Buffer, "%d", pkts);
    self->queueLogSecs = pkts[0];
    goto LABEL_138;
  }
  if ( strcmp(str, "waste") == 0 )
  {
    *(guint32 *)pid = 100;
    pkts[0] = 1;
    sscanf(Buffer, "%d %d", pid, pkts);
    v45 = 0;
    if ( pkts[0] > 0 )
    {
      while ( 1 )
      {
        v46 = malloc(*(guint32 *)pid << 20);
        if ( v46 == NULL )
          break;
        g_print("%X\n", v46);
        if ( pkts[0] <= ++v45 )
          goto LABEL_138;
      }
      if ( v45 == 0 )
        g_print("failed\n");
    }
    goto LABEL_138;
  }
  if ( strcmp(str, "mem") == 0 )
  {
    sscanf(Buffer, "%d", &self->memLogSecs);
    TwcOs_PrintMemoryInfo(0);
    goto LABEL_138;
  }
  if ( strcmp(str, "viz") == 0 )
  {
    *(guint32 *)pid = 0;
    pkts[0] = -1;
    sscanf(Buffer, "%d %d", pid, pkts);
    if ( self->useGfx != I2jUseGfxOpt_None && self->vizGstClientInited != 0 )
      CMD_viz(self);
    if ( pkts[0] != -1 )
      I2jTimeKeeper_SetLatency(&self->time_keeper, 1000000LL * pkts[0]);
    if ( *(guint32 *)pid != 0 )
      self->vizGstClient.shm->timestamp[1] = self->vizGstClient.shm->timestamp[0];
    goto LABEL_138;
  }
  if ( strcmp(str, "vizfast") == 0 )
  {
    pkts[0] = 1;
    sscanf(Buffer, "%d", pkts);
    self->vizGstClient.shm->fastMode = pkts[0];
    goto LABEL_138;
  }
  if ( strcmp(str, "viztest") == 0 )
  {
    pkts[0] = 1000;
    sscanf(Buffer, "%d", pkts);
    self->vizGstClient.shm->timestamp[1].pts += 1000000LL * pkts[0];
    goto LABEL_138;
  }
  if ( strcmp(str, "svc") == 0 )
  {
    pkts[0] = 255;
    sscanf(Buffer, "%d %d %d %d", &r, &g, pid, pkts);
    {
      /* block-scope declaration, DWARF DW_TAG_subprogram SimVizOverrideColor :2811 */
      void SimVizOverrideColor(unsigned int);
      SimVizOverrideColor((g << 8) | r | (*(guint32 *)pid << 16) | (pkts[0] << 24));
    }
    goto LABEL_138;
  }
  if ( strcmp(str, "fmdebug") == 0 )
  {
    sscanf(Buffer, "%X", pkts);
    cirrus_out_mgr = self->cirrus_out_mgr;
    if ( cirrus_out_mgr != NULL )
      TwcFrameMux_SetDebugFlags((TwcFrameMux *)cirrus_out_mgr->frame_mux, pkts[0]);
    goto LABEL_138;
  }
  if ( strcmp(str, "fmcmd") == 0 )
  {
    v40 = self->cirrus_out_mgr;
    if ( v40 != NULL )
      g_object_set(v40->frame_mux, "debug-str", Buffer, 0);
    goto LABEL_138;
  }
  if ( strcmp(str, "tmcmd") == 0 )
  {
    enc_out_ts_mux = self->enc_out_ts_mux;
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
    goto LABEL_518;
  }
  if ( strcmp(str, "uscmd") == 0 )
  {
    enc_out_ts_mux = (TwcMpegTsMux *)self->enc_out_udp_sink;
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
    goto LABEL_518;
  }
  if ( strcmp(str, "cscmd") == 0 )
  {
    v47 = self->cirrus_out_mgr;
    if ( v47 != NULL )
      g_object_set(v47->card_sink, "debug-str", Buffer, 0);
    goto LABEL_138;
  }
  if ( strcmp(str, "vdcmd") == 0 )
  {
    enc_out_ts_mux = (TwcMpegTsMux *)self->bcst_vid_dec;
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
    goto LABEL_518;
  }
  if ( strcmp(str, "vecmd") == 0 )
  {
    v50 = self->encoder_out_mgrs[0];
    if ( v50 == NULL )
      goto LABEL_138;
LABEL_379:
    g_object_set(v50->vid_enc, "debug-str", Buffer, 0);
    goto LABEL_138;
  }
  if ( strcmp(str, "vehcmd") == 0 )
  {
    v50 = self->encoder_out_mgrs[1];
    if ( v50 == NULL )
      goto LABEL_138;
    goto LABEL_379;
  }
  if ( strcmp(str, "gdcmd") == 0 )
  {
    enc_out_ts_mux = (TwcMpegTsMux *)self->gfx_demux;
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
    goto LABEL_518;
  }
  if ( strcmp(str, "ts1cmd") == 0 )
  {
    enc_out_ts_mux = (TwcMpegTsMux *)self->ts_udp_src[0];
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
    goto LABEL_518;
  }
  if ( strcmp(str, "ts2cmd") == 0 )
  {
    enc_out_ts_mux = (TwcMpegTsMux *)self->ts_udp_src[1];
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
    goto LABEL_518;
  }
  if ( strcmp(str, "amxcmd") == 0 )
  {
    enc_out_ts_mux = (TwcMpegTsMux *)self->aud_out_mixer;
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
    goto LABEL_518;
  }
  if ( strcmp(str, "vmxcmd") == 0 )
  {
    enc_out_ts_mux = (TwcMpegTsMux *)self->vid_out_mixer;
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
    goto LABEL_518;
  }
  if ( strcmp(str, "cccmd") == 0 )
  {
    enc_out_ts_mux = (TwcMpegTsMux *)self->gfx_vid_frame_convert;
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
    goto LABEL_518;
  }
  if ( strcmp(str, "vscmd") == 0 )
  {
    hdsd_out_mgr = self->hdsd_out_mgr;
    if ( hdsd_out_mgr == NULL )
      goto LABEL_138;
    enc_out_ts_mux = (TwcMpegTsMux *)hdsd_out_mgr->vid_scale;
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
LABEL_518:
    g_object_set(enc_out_ts_mux, "debug-str", Buffer, 0);
    goto LABEL_138;
  }
  if ( strcmp(str, "ql") == 0 )
  {
    I2jPipeline_bin_do_latency_func((GstBin *)self->pipeline, self);
    goto LABEL_138;
  }
  if ( strcmp(str, "ts1drop") == 0 )
  {
    pkts[0] = 10000;
    sscanf(Buffer, "%d", pkts);
    self->tsErrGenElement = self->ts_udp_src[0];
    I2jPipeline_TsErrGen_Drop(self, pkts[0]);
    goto LABEL_138;
  }
  if ( strcmp(str, "ts2drop") == 0 )
  {
    pkts[0] = 10000;
    sscanf(Buffer, "%d", pkts);
    self->tsErrGenElement = self->ts_udp_src[1];
    I2jPipeline_TsErrGen_Drop(self, pkts[0]);
    goto LABEL_138;
  }
  if ( strcmp(str, "ts1errgen") == 0 )
  {
    sscanf(
      Buffer,
      "%d %d %d %d",
      &self->tsErrGenMsMin,
      &self->tsErrGenMsMax,
      &self->tsErrGenNumPktsMin,
      &self->tsErrGenNumPktsMax);
    self->tsErrGenElement = self->ts_udp_src[0];
    I2jPipeline_TsErrGen_Start(self);
    goto LABEL_138;
  }
  if ( strcmp(str, "ts2errgen") == 0 )
  {
    sscanf(
      Buffer,
      "%d %d %d %d",
      &self->tsErrGenMsMin,
      &self->tsErrGenMsMax,
      &self->tsErrGenNumPktsMin,
      &self->tsErrGenNumPktsMax);
    self->tsErrGenElement = self->ts_udp_src[1];
    I2jPipeline_TsErrGen_Start(self);
    goto LABEL_138;
  }
  if ( strcmp(str, "ts1route") == 0 )
  {
    *(guint32 *)pid = 0;
    pkts[0] = 0;
    sscanf(Buffer, "%d %d", pid, pkts);
    if ( *(guint32 *)pid != 0 )
      twc_ts_src_route_pids((TwcTsSrc *)self->ts_udp_src[0], *(int *)pid, *(int *)pid, pkts[0], 0);
    goto LABEL_138;
  }
  if ( strcmp(str, "health") == 0 )
  {
    *(guint32 *)pid = 0;
    pkts[0] = -1;
    I2jHealthMon_Print(&self->healthMon);
    v71 = sscanf(Buffer, "%d %x", pid, pkts);
    if ( v71 > 0 )
    {
      self->healthLogSecs = *(guint32 *)pid;
      if ( v71 != 1 )
        self->healthMon.eventEnableMask = pkts[0];
    }
    goto LABEL_138;
  }
  if ( strcmp(str, "healthsum") == 0 )
  {
    I2jHealthMon_PrintTotals(&self->healthMon);
    goto LABEL_138;
  }
  if ( strcmp(str, "sum") == 0 )
  {
    *(guint32 *)pid = -1;
    pkts[0] = -1;
    sscanf(Buffer, "%x %d", pid, pkts);
    if ( pkts[0] < 0 )
    {
      v70 = *(guint16 *)pid;
    }
    else
    {
      self->sumMins = pkts[0];
      v70 = *(guint16 *)pid;
      self->sumMask = *(guint32 *)pid;
    }
    DisplaySummary(self, v70);
    goto LABEL_138;
  }
  if ( strcmp(str, "vitc") == 0 )
  {
    if ( self->useGfx != I2jUseGfxOpt_None )
      CMD_vitc(self);
    goto LABEL_138;
  }
  if ( strcmp(str, "prcstatus") == 0 )
  {
    TwcPrcMgr_PrintStatus(&self->prc_mgr);
    goto LABEL_138;
  }
  if ( strcmp(str, "prcdebug") == 0 )
  {
    pkts[0] = 771;
    sscanf(Buffer, "%x", pkts);
    TwcPrcMgr_SetTraceFlags(&self->prc_mgr, pkts[0]);
    goto LABEL_138;
  }
  if ( strcmp(str, "cdd") == 0 )
  {
    bytesReturned[0] = 0;
    args[0] = 0;
    args[1] = 0;
    args[2] = 0;
    sscanf(Buffer, "%d %d %d", &args[0], &args[1], &args[2]);
    if ( DeviceIoControl(self->twcPcr.driver_handle, 0x222016u, args, 0xCu, NULL, 0, bytesReturned, NULL) == 0 )
    {
      v68 = bytesReturned[0];
      LastError = GetLastError();
      g_print("Error : %d, bytesReturned=%X\n", LastError, v68);
    }
    if ( bytesReturned[0] != 0 )
      g_print("bytesReturned=%X\n", bytesReturned[0]);
    goto LABEL_138;
  }
  if ( strcmp(str, "cdex") == 0 )
  {
    TwcCirrusExerciser_Init(&ex, self->twcPcr.driver_handle);
    sscanf(Buffer, "%d %d %d %d", ex.Args, &ex.Args[1], &ex.Args[2], &ex.SleepMs);
    TwcCirrusExerciser_Start(&ex);
    goto LABEL_138;
  }
  if ( strcmp(str, "cds") == 0 )
  {
    TwcCirrusMon_Dump(&self->cirrusMon);
    goto LABEL_138;
  }
  if ( strcmp(str, "cdhealth") == 0 )
  {
    bytesReturned[0] = 0;
    v65 = (char *)g_malloc(0x2000);
    *v65 = 0;
    if ( DeviceIoControl(self->twcPcr.driver_handle, 0x222582u, NULL, 0, v65, 0x2000u, bytesReturned, NULL) != 0 )
    {
      g_print("Health: %s\n", v65);
    }
    else
    {
      v66 = bytesReturned[0];
      v67 = GetLastError();
      g_print("Error : %d, bytesReturned=%X\n", v67, v66);
    }
    g_free(v65);
    goto LABEL_138;
  }
  if ( strcmp(str, "cdperf") == 0 )
  {
    bytesReturned[0] = 0;
    if ( DeviceIoControl(self->twcPcr.driver_handle, 0x22245Eu, NULL, 0, qpp, 0x1Cu, bytesReturned, NULL) != 0 )
    {
      g_print(
        "\n"
        "roundTripRenderTime:   %d\n"
        "idleTime:              %d\n"
        "timerTickResolution:   %d\n"
        "renderedFrameCount:    %d\n"
        "freeFrameCount:        %d\n"
        "boardBooted:           %d\n"
        "blenderInited:         %d\n"
        "rebootNeeded:          %d\n",
        ((QueryPerformanceParams *)qpp)->roundTripRenderTime,
        ((QueryPerformanceParams *)qpp)->idleTime,
        ((QueryPerformanceParams *)qpp)->timerTickResolution,
        ((QueryPerformanceParams *)qpp)->renderedFrameCount,
        ((QueryPerformanceParams *)qpp)->freeFrameCount,
        ((QueryPerformanceParams *)qpp)->boardBooted,
        ((QueryPerformanceParams *)qpp)->blenderInited,
        ((QueryPerformanceParams *)qpp)->rebootNeeded);
    }
    else
    {
      v63 = bytesReturned[0];
      v64 = GetLastError();
      g_print("Error : %d, bytesReturned=%X\n", v64, v63);
    }
    goto LABEL_138;
  }
  if ( strcmp(str, "ddcmd") == 0 )
  {
    enc_out_ts_mux = (TwcMpegTsMux *)self->bcst_aud_dec;
    if ( enc_out_ts_mux == NULL )
      goto LABEL_138;
    goto LABEL_518;
  }
  if ( strcmp(str, "decmd") == 0 )
  {
    v62 = self->encoder_out_mgrs[0];
    if ( v62 == NULL )
      goto LABEL_138;
    goto LABEL_469;
  }
  if ( strcmp(str, "dehcmd") == 0 )
  {
    v62 = self->encoder_out_mgrs[1];
    if ( v62 == NULL )
      goto LABEL_138;
    goto LABEL_469;
  }
  if ( strcmp(str, "deecmd") == 0 )
  {
    v62 = self->encoder_out_mgrs[2];
    if ( v62 == NULL )
      goto LABEL_138;
LABEL_469:
    g_object_set(v62->aud_enc, "debug-str", Buffer, 0);
    goto LABEL_138;
  }
#if I2J_V615
  /* 6.15.1 "necmd": strcmp at 0x48d964 (DWARF I2JPipeline.c:3152), body
   * 0x48e31d..0x48e358 (3154-3155).  Pass the argument text as the
   * "debug-str" property of the SD encoder output manager's Nielsen
   * watermark encoder (TwcEncoderOutMgr.aud_niel_enc, +0x90). */
  if ( strcmp(str, "necmd") == 0 )
  {
    if ( self->encoder_out_mgrs[0] != NULL )
      g_object_set(self->encoder_out_mgrs[0]->aud_niel_enc, "debug-str", Buffer, NULL);
    goto LABEL_138;
  }
  /* 6.15.1 "nehcmd": strcmp at 0x48d97c (3157), body 0x48e2e2..0x48e31d
   * (3159-3160): same for the HD encoder output manager. */
  if ( strcmp(str, "nehcmd") == 0 )
  {
    if ( self->encoder_out_mgrs[1] != NULL )
      g_object_set(self->encoder_out_mgrs[1]->aud_niel_enc, "debug-str", Buffer, NULL);
    goto LABEL_138;
  }
#endif
  if ( strcmp(str, "emsrc") == 0 )
  {
    pkts[0] = 0;
    sscanf(Buffer, "%d", pkts);
    if ( self->em_audio_mgr_inited != 0 )
      TwcEmAudioMgr_SetSrc(&self->em_audio_mgr, (TwcEmAudioMgrSrc)pkts[0]);
  }
  else if ( strcmp(str, "emstatus") == 0 )
  {
    if ( self->em_audio_mgr_inited != 0 )
      TwcEmAudioMgr_DisplayStatus(&self->em_audio_mgr);
  }
  else
  {
    if ( strcmp(str, "dmd") == 0 )
    {
      pkts[0] = 1;
      sscanf(Buffer, "%x", pkts);
      TwcA52MetaQueue_Dump(&self->a52MdQueue, pkts[0]);
      goto LABEL_138;
    }
    if ( strcmp(str, "ddt") == 0 )
    {
      pkts[0] = 1;
      sscanf(Buffer, "%x", pkts);
      last_timestamp = self->ddpm_in->last_timestamp;
      v55 = self->ddpm_out->last_timestamp;
      lpDirectory_4 = (double)(gint64)(last_timestamp - v55) / 1000000.0;
      v56 = (double)(guint64)v55;
      lpParameters = v56 / 1000000.0;
      v57 = (double)(guint64)last_timestamp;
      g_print("in=%f, out=%f, diff=%f ms\n", v57 / 1000000.0, lpParameters, lpDirectory_4);
    }
    else if ( strcmp(str, "vc") == 0 )
    {
      /* block statics (DWARF :3190): l .data 0x48e020, r .data 0x48e030,
       * t/b .bss.  ConsoleCommand's own local r (the "svc" command) would
       * shadow a file-scope r here. */
      static int l = 240, r = 240, t, b;

      switch ( *Buffer )
      {
        case 'c':
          l = 240;
          r = 240;
          t = 0;
          b = 0;
          break;
        case 'f':
        case 'w':
          l = 0;
          r = 0;
          t = 0;
          b = 0;
          break;
        case 'l':
          l = 0;
          r = 480;
          t = 0;
          b = 0;
          break;
        case 'r':
          l = 480;
          r = 0;
          t = 0;
          b = 0;
          break;
        case 't':
          l = 130;
          r = 1400;
          t = 780;
          b = 20;
          break;
        case 'z':
          l = 144;
          r = 144;
          t = 0;
          b = 0;
          break;
        default:
          sscanf(Buffer, "%d %d %d %d", &l, &r, &t, &b);
          break;
      }
      v58 = self->hdsd_out_mgr;
      if ( v58 != NULL )
      {
        if ( Buffer[1] == 105 )
          twc_hdsd_out_mgr_crop(v58, l, r, t, b);
        else
          twc_hdsd_out_mgr_zoom(v58, l, r, t, b, 8, 0);
      }
    }
    else if ( strcmp(str, "pmswix") == 0 )
    {
      if ( self->pgm_mgr != NULL )
      {
        *(guint32 *)pid = 1;
        pkts[0] = 11;
        sscanf(Buffer, "%d %d", pid, pkts);
        prog_by_index = twc_ts_pgm_mgr_get_prog_by_index(self->pgm_mgr, *(int *)pid);
        if ( prog_by_index != NULL )
        {
          if ( pkts[0] != 0 )
          {
            TwcSys_GetVitcPts(sysTs, NULL, 1);
            v59 = vitcSnAligned(sysTs[0].vitcSn + 30 * pkts[0], 10, 1);
            v60 = v59 - sysTs[0].vitcSn;
            v61 = v59 - sysTs[0].vitcSn + 2589408;
            if ( v60 <= -1294705 )
              v60 = v61;
            start_ts = sysTs[0].pts + 2 * v60 / 3 + 33366666LL * v60;
          }
          else
          {
            start_ts = 0;
          }
          v53 = twc_ts_pgm_mgr_switch_pgm(self->pgm_mgr, prog_by_index, start_ts);
          if ( v53 != TwcTsPgmMgrRc_OK )
            g_print("rc=%d\n", v53);
        }
        else
        {
          g_print("Program not found\n");
        }
      }
    }
    else
    {
      if ( strcmp(str, "pmstatus") != 0 )
      {
        if ( strcmp(str, "s") == 0 )
        {
          g_print(
            "%s %s\n",
            I2J_VERSION_STRING,
            I2J_VERSION_NOTE);
          g_print(I2J_BUILT_STRING);   /* hd "Built Oct 16 2015 12:00:20\n", jr "...12:00:59\n" */
          CMD_status(self);
          CMD_encrates(self);
          g_print("Health (last second):\n");
          I2jHealthMon_Print(&self->healthMon);
          goto LABEL_138;
        }
        if ( strcmp(str, "pout") == 0 )
        {
          puts(Buffer);
          goto LABEL_138;
        }
        if ( strcmp(str, "perr") == 0 )
        {
          fprintf(&_iob[2], "%s\n", Buffer);
          goto LABEL_138;
        }
        if ( strcmp(str, "anf") == 0 )
        {
          pkts[0] = 0;
          sscanf(Buffer, "%d %d", pid, pkts);
          I2jPipeline_AnfSwitchNielsenSid(self, *(gboolean *)pid, 1000000000LL * pkts[0]);
          goto LABEL_138;
        }
        if ( strcmp(str, "discard") == 0 )
        {
          pkts[0] = 1;
          sscanf(Buffer, "%d", pkts);
          twc_out_mgr_discard(self->out_mgr, pkts[0]);
          goto LABEL_138;
        }
#ifdef I2J_HAVE_MSDK
        /* jr only (ConsoleCommand 0x488700 .. 0x48c62b): "qsa <accel>" -- evaluate
         * the Intel Quick Sync adapter.  The Jr CU declares the callee locally:
         * gboolean TwcMsdkSession_EvalAdapter(int) at I2JPipeline.c:3304. */
        if ( strcmp(str, "qsa") == 0 )
        {
          pkts[0] = 0;
          sscanf(Buffer, "%d", pkts);
          TwcMsdkSession_EvalAdapter(pkts[0]);
          goto LABEL_138;
        }
#endif
        if ( strcmp(str, "rpcstatus") == 0 )
        {
          I2RpcSvr_Status(&self->rpc_svr);
          goto LABEL_138;
        }
        if ( *str != 0 )
        {
          g_print("Don't know %s (%s)\n", str, Buffer);
          g_print("  Try s, health, status, ver or help.\n");
          goto LABEL_138;
        }
        goto LABEL_177;
      }
      pkts[0] = 2;
      sscanf(Buffer, "%x", pkts);
      pgm_mgr = self->pgm_mgr;
      if ( pgm_mgr != NULL )
        twc_ts_pgm_mgr_dump(pgm_mgr, pkts[0]);
    }
  }
LABEL_138:
  g_print("\n");
}

/* ===========================================================================
 * FUNCTION : handle_keyboard
 * ADDRESS  : 0x00485500 .. 0x0048555f   (IDA ea 0x485500)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3332   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x20de3a
 * STATUS   : ok (hexrays)
 * SUMMARY  : GIOChannel stdin handler -> ConsoleCommand
 * ========================================================================= */
static gboolean handle_keyboard(GIOChannel * source, GIOCondition cond, I2JPipeline * self)
{
  gchar *str; // [esp+2Ch] [ebp-10h]

  str = NULL;
  if ( g_io_channel_read_line(source, &str, 0, 0, 0) == 1 )
    ConsoleCommand(self, str);
  g_free(str);
  return 1;
}

/* ===========================================================================
 * FUNCTION : TelnetCommand
 * ADDRESS  : 0x00485560 .. 0x0048556d   (IDA ea 0x485560)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:3351   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x20deee
 * STATUS   : ok (hexrays)
 * SUMMARY  : telnet console: dispatch one command line
 * ========================================================================= */
static void TelnetCommand(unsigned char * clientPtr, char * line)
{
  ConsoleCommand((I2JPipeline *)clientPtr, line);
}

/* ===========================================================================
 * Helpers that exist in the binary only as inlined copies inside main.
 * DWARF keeps their abstract DIEs (no low_pc) and the DW_TAG_inlined_subroutine
 * instances under main; bodies below are rebuilt from those instances and the
 * Hex-Rays output of main (decomp_raw/hd/_main_hexrays.c, produced by
 * scripts/ida_main_decompile.py).  Addresses are HD (Jr main is the same code
 * at 0x490024; see COVERAGE.md).
 * ========================================================================= */

/* _GetTsSrc: ../I2jPipeline/I2JPipeline.c:164, inlined at 0x48a9a7 and 0x48b910. */
static GstElement *_GetTsSrc(I2JPipeline *self, int ix)
{
  return self->ts_udp_src[ix];
}

/* I2jPipeline_InitStats: ../I2jPipeline/I2JPipeline.c:237, inlined in main at
 * 0x48a95e..0x48aaa7.  Locals s, i, dummy0 (DWARF :239-241), tss (:251), us (:291).
 * dummy0 is a stack local in the original too (loclist, not static): every
 * slot is first pointed at it, then the slots that have a real counter are
 * redirected (the 4-slot SSE store at 0x48a97b is GCC's vectorised loop). */
static void I2jPipeline_InitStats(I2JPipeline *self)
{
  I2jStats *s = &self->stats;
  int i;
  guint32 dummy0 = 0;

  for (i = 0; i < I2jStatsIx_; i++)
    s->ptr[i] = &dummy0;
  {
    TwcTsSrc *tss = (TwcTsSrc *)_GetTsSrc(self, 0);
    if (tss == NULL)
      tss = (TwcTsSrc *)_GetTsSrc(self, 1);
    if (tss != NULL) {
      s->ptr[I2jStatsIx_TsInBits] = twc_ts_src_get_stats_ptr(tss, TwcTsSrcStatsIx_TsInBits);
      s->ptr[I2jStatsIx_TsInBuffs] = twc_ts_src_get_stats_ptr(tss, TwcTsSrcStatsIx_TsInBuffs);
      s->ptr[I2jStatsIx_TsInCcErrors] = twc_ts_src_get_stats_ptr(tss, TwcTsSrcStatsIx_TsInCcErrors);
      s->ptr[I2jStatsIx_TsdCcErrors] = twc_ts_src_get_stats_ptr(tss, TwcTsSrcStatsIx_TsdCcErrors);
      s->ptr[I2jStatsIx_TsdBitsGoodTx] = twc_ts_src_get_stats_ptr(tss, TwcTsSrcStatsIx_TsdBitsGoodTx);
      s->ptr[I2jStatsIx_TsdNumGoodTx] = twc_ts_src_get_stats_ptr(tss, TwcTsSrcStatsIx_TsdNumGoodTx);
    }
  }
  if (self->h264 && self->seiMgr != NULL)
    s->ptr[I2jStatsIx_VitcNumRx] = (guint32 *)&self->seiMgr->num_vitc;
  else if (self->mpegUserData != NULL)
    s->ptr[I2jStatsIx_VitcNumRx] = (guint32 *)&self->mpegUserData->num_vitc;
  if (self->useGfx != I2jUseGfxOpt_None) {
    s->ptr[I2jStatsIx_VitcNumSims] = &self->time_keeper.num_sims;
    s->ptr[I2jStatsIx_VitcNumJumps] = &self->time_keeper.num_jumps;
    s->ptr[I2jStatsIx_VitcAbsLastError] = (guint32 *)&self->time_keeper.abs_last_error;
  }
  if (self->tsMuxEss != NULL && self->tsMuxEss->udp_sink != NULL) {
    /* 0x48aa87: &udp_sink[3] as GstElement (184*3 = 552) = TwcUDPSink.num_sent */
    TwcUDPSink *us = (TwcUDPSink *)self->tsMuxEss->udp_sink;
    s->ptr[I2jStatsIx_TsOutBuffs] = &us->num_sent;
  }
}

/* GetProgramsForTsIx: ../I2jPipeline/I2JPipeline.c:616, inlined in main's
 * UDP-input loop (sprintf calls 0x48b18e/0x48b442, g_strdup 0x48b463).
 * Locals i, wks[256], so (:618-620), pp (:625).  Builds "pgm,pgm,..." for the
 * programs configured on transport stream tsIx. */
static gchar *GetProgramsForTsIx(I2JPipeline *self, int tsIx)
{
  int i;
  char wks[256];
  int so = 0;

  wks[0] = 0;
  for (i = 0; i < self->num_pgms; i++) {
    TwcTsPgmMgrPgmPrms *pp = &self->pgm_mgr_pgm_prms[i];
    if (pp->tsIx == tsIx) {
      if (so)
        so += sprintf(&wks[so], ",%d", pp->pgmNo);
      else
        so = sprintf(wks, "%d", pp->pgmNo);
    }
  }
  return g_strdup(wks);
}

/* print_ver: ../I2jPipeline/I2JPipeline.c:1772, unprototyped (DWARF
 * DW_AT_prototyped absent), inlined in main at 0x488fbd..0x488fe5.
 * INFERRED: the "Built ..." line is __DATE__ " " __TIME__ (format matches);
 * I2jBuildConfig.h pins it to the original HD/Jr stamps. */
static void print_ver()
{
  g_print("%s %s\n", I2J_VERSION_STRING, I2J_VERSION_NOTE);
  g_print(I2J_BUILT_STRING);
}

/* prc_init: ../I2jPipeline/I2JPipeline.c:1783, inlined in main at 0x48b551
 * (the inlined_subroutine starts at the prc_mgr_inited test).  Local pm (:1785). */
static void prc_init(I2JPipeline *self)
{
  TwcPrcMgr *pm = &self->prc_mgr;

  if (self->prc_mgr_inited)
    return;
  self->prc_mgr_inited = TRUE;
  self->prc_settings.frame_width = self->vidWidth;
  self->prc_settings.frame_height = self->vidHeight;
  self->prc_settings.aspectNum = self->aspectNum;
  self->prc_settings.aspectDen = self->aspectDen;
  self->prc_settings.decOpts = self->bcstDecOpts & ~4;
  self->prc_settings.vid_out_caps = self->mixer_in_caps_filter;
  self->prc_settings.aud_caps = self->aud_caps;
  self->prc_settings.bcstPgm = 2;
  self->prc_settings.useVideoBox = -8;
  self->prc_settings.bcstAudio = self->bcstAudio != 0;
  self->prc_settings.h264 = 1;
  self->prc_settings.ccQueue = &self->ccQueue;
  TwcPrcMgr_Init(pm);
  pm->pipeline = self->pipeline;
  pm->pl_ports = self->prc_pl_ports;
  pm->settings = &self->prc_settings;
  pm->vizOffset = 1000000LL * self->vizOffsetMs;
  TwcPrcMgr_Start(pm);
}

/* I2jPipeline_SaveArgs: ../I2jPipeline/I2JPipeline.c:4058, inlined in main
 * (g_malloc0 0x488ea2, g_strdup 0x488ebf).  Locals argv (:4060), i (:4061),
 * arg (:4067).  Keeps a private copy of the expanded command line. */
static void I2jPipeline_SaveArgs(I2JPipeline *self, int argc, char **argv_)
{
  char **argv = g_malloc0(argc * sizeof(char *));
  int i;

  for (i = 0; i < argc; i++) {
    char *arg = argv_[i];
    if (arg != NULL)
      argv[i] = g_strdup(arg);
  }
  self->argc = argc;
  self->argv = argv;
}

/* ===========================================================================
 * FUNCTION : main
 * ADDRESS  : 0x00488e1c .. 0x0048c1dd   (IDA ea 0x488e1c; Jr 0x00490024 .. 0x004933e5)
 * SOURCE   : ../I2jPipeline/I2JPipeline.c:4218   (CU ../I2jPipeline/I2JPipeline.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x20df59
 * STATUS   : reconstructed C (from decomp_raw/hd/_main_hexrays.c + DWARF scopes)
 * SUMMARY  : application entry: init, build, run the GLib main loop
 *
 * Hex-Rays failed with -12 until the bogus IDA sp delta after the g_malloc0
 * call (0x488e9d) was corrected; scripts/ida_main_decompile.py records the
 * fix.  The body below follows that pseudocode statement for statement but is
 * written in the block structure the DWARF lexical scopes give (locals and
 * their source lines are cited).  Cleanup() exits the process; GCC 4.7
 * detected that (IPA noreturn), which is why Hex-Rays shows fall-through
 * after several Cleanup calls.
 * ========================================================================= */
int main(int argc_, char **argv_)
{
  GstBus *bus;                        /* :4219 */
  GstStateChangeReturn ret;           /* :4220 */
  I2JPipeline *self = &i2jPipeline;   /* :4221 (DW_OP_addr 0x4d59a0, stack_value) */
  gboolean ok;                        /* :4222 */
  GIOChannel *io_stdin;               /* :4223 */
  int argc;                           /* :4224 */
  char **argv;                        /* :4225 */

  memset(self, 0, sizeof(*self));
  self->bcstInput = TwcDecodeBinIn_Decode;
  TwcSys_RegisterPipeline((guint8 *)self);
  argc = argc_;
  argv = argv_;
  TwcGstUtil_ExpandArgs(&argc, &argv);
  I2jPipeline_SaveArgs(self, argc, argv);
  ProcessCommandLine(argc, argv);

  if (self->processPriority) {
    /* :4256.  GCC turned the switch into CSWTCH_419_0 at .rdata 0x4ade00
     * = { 0x8000, 0x80 }, default 0x100. */
    DWORD pri;
    switch (self->processPriority) {
    case 1:  pri = ABOVE_NORMAL_PRIORITY_CLASS; break;
    case 2:  pri = HIGH_PRIORITY_CLASS; break;
    default: pri = REALTIME_PRIORITY_CLASS; break;
    }
    if (!SetPriorityClass(GetCurrentProcess(), pri))
      g_printerr("Set process priority failed\n");
  }
  if (self->osTick) {
    /* block-scope declaration, DWARF DW_TAG_subprogram timeBeginPeriod :4275 */
    MMRESULT WINAPI timeBeginPeriod(UINT);
    if (timeBeginPeriod(self->osTick) != TIMERR_NOERROR)
      g_printerr("Failed to speed up the OS timer rate\n");
  }
  gst_init(&argc, &argv);
  if (self->exceptOpt) {
    HMODULE h = LoadLibraryA("exchndl.dll");   /* :4289 */
    if (h != NULL)
      g_printerr("Dr.MinGw loaded\n");
  }
  self->lock = g_mutex_new();
  TwcGstThreadMgr_Init(&self->threadMgr, i2jPipeline_ThreadPri);
  gst_debug_set_colored(FALSE);
  TwcLog_Init(&self->twcLog);
  TwcLog_Config(&self->twcLog, self->logFilePrefix, self->logOpts, self->logRpd);
  TwcLog_Start(&self->twcLog);
  print_ver();
  {
    int tid = GetCurrentThreadId();   /* :4314 */
    TwcSys_RegisterThread("main", tid);
  }

  if (self->useGfx != I2jUseGfxOpt_None) {
    if (self->simViz) {
      /* block-scope declaration, DWARF DW_TAG_subprogram SimVizStart :4324 */
      int SimVizStart(I2JPipeline *, int);
      int tid = SimVizStart(self, self->simViz);   /* :4325 */
      TwcSys_RegisterThread("SimViz", tid);
    }
    {
      int numFrames = 10;                     /* :4331 */
      int frameSize = self->vizFrameBytes;    /* :4332 */
      int vidWidth = self->vidWidth;          /* :4333 */
      int vidHeight = self->vidHeight;        /* :4334 */
      int vidOffset = self->vizVidOffset;     /* :4335 */
      int audOffset = self->vizAudOffset;     /* :4336 */
      int rc;                                 /* :4337 */
      rc = TwcVizGstClient_PipelineInit(&self->vizGstClient, numFrames, frameSize,
                                        vidWidth, vidHeight, vidOffset, audOffset,
                                        self->numAudChans);
      if (rc != 0)
        Cleanup(self, "TwcVizGstClient_PipelineInit failed.  Multiple Pipelines?");
      self->vizGstClientInited = TRUE;
      TwcSys_RegisterTwcVizGstClient(&self->vizGstClient);
    }
  }
  TwcGstPlugIns_Install(0xFFFFFFFF);   /* 0x489087: pushed as the guint64 0x00000000ffffffff */
  self->pipeline = gst_pipeline_new("i2j-pipeline");
  TwcPadMonitorMgr_Init(&self->padMonitorMgr, 12, (GstBin *)self->pipeline);
  self->padMonitors = self->padMonitorMgr.padMonitors;
  {
    char *capsStr = "video/x-raw,format=AYUV,width=%d,height=%d,framerate=30000/1001,pixel-aspect-ratio=%d/%d";   /* :4369 */
    gchar *acaps_text = g_strdup_printf(capsStr, self->vidWidth, self->vidHeight,
                                        self->aspectNum, self->aspectDen);                                         /* :4372 */
    self->mixer_in_caps_filter = gst_caps_from_string(acaps_text);
    g_free(acaps_text);
  }
  {
    char *capsStr = "video/x-raw,format=AYUV,width=%d,height=%d,framerate=30000/1001,pixel-aspect-ratio=%d/%d";   /* :4381 */
    gchar *acaps_text = g_strdup_printf(capsStr, self->vidWidth, self->vidHeight,
                                        self->aspectNum, self->aspectDen);                                         /* :4384 */
    self->mixer_out_caps_filter = gst_caps_from_string(acaps_text);
    g_free(acaps_text);
  }
  {
    char *capsStr = "audio/x-raw,format=%s,channels=%d";   /* :4393 */
    gchar *acaps_text = g_strdup_printf(capsStr, (self->doAudio & 2) ? "S32LE" : "S16LE",
                                        self->numAudChans);  /* :4394 */
    self->aud_caps = gst_caps_from_string(acaps_text);
    g_free(acaps_text);
  }
  TwcCcQueue_Init(&self->ccQueue, 300);
  TwcA52MetaQueue_Init(&self->a52MdQueue, 16);

  if (self->bcstInput != TwcDecodeBinIn_None) {
    /* ---- output managers (:4416-4800) ---- */
    int n_audio_dst = 0;     /* :4416  outputs that carry audio */
    int n_audio_src;         /* :4417  audio sources (gfx, bcst) */
    GSList *hdoms = NULL;    /* :4418 */
    GSList *sdoms = NULL;    /* :4419 */
    int pass;                /* :4420  0 = SD (vidFmt bit 0), 1 = HD (vidFmt bit 1) */
    int enc_ix;              /* :4421 */

    n_audio_src = (self->gfxAudio != 0) + (self->bcstAudio != 0);
    if (n_audio_src == 0) {
      self->encAudio = 0;
      self->cirAudio = 0;
      self->localAudio = 0;
    }
    for (pass = 0; pass < 2; pass++) {
      GSList *oms = NULL;    /* :4438 */
      if ((self->vidFmt & (1 << pass)) == 0)
        continue;
      if (self->localMon) {
        TwcLocalOutMgrAudOutType local_audio_opt = self->localAudio;   /* :4448 */
        TwcLocalOutMgr *local_out_mgr = twc_local_out_mgr_new();       /* :4449 */
        local_out_mgr->vid_out_type = self->videoOutOpt;
        local_out_mgr->aud_out_type = local_audio_opt;
        twc_out_mgr_open(&local_out_mgr->base, GST_BIN(self->pipeline));
        n_audio_dst += local_out_mgr->aud_out_type != 0;
        oms = g_slist_append(oms, local_out_mgr);
      }
      if (pass == 0 && self->cirrusOpt) {
        self->cirrus_out_mgr = twc_cirrus_out_mgr_new();
        self->cirrus_out_mgr->do_audio = self->cirAudio;
        self->cirrus_out_mgr->do_dpi = self->dpiInPids != NULL && *self->dpiInPids != 0;
        self->cirrus_out_mgr->dpi_gpi = self->dpiGpi;
        self->cirrus_out_mgr->aud_gain = self->cirrusAudGain;
        twc_out_mgr_nielsen_config(&self->cirrus_out_mgr->base, self->nielsenOpt, self->nielsenSid);
        if (self->emAudio & 2) {
          self->cirrus_out_mgr->do_audio_em = self->cirAudio;
          self->cirrus_out_mgr->aud_em_gain = -1.0;
        }
        twc_out_mgr_open(&self->cirrus_out_mgr->base, GST_BIN(self->pipeline));
        n_audio_dst += self->cirrus_out_mgr->do_audio != 0;
        self->out_mgr = &self->cirrus_out_mgr->base;
        oms = g_slist_append(oms, self->cirrus_out_mgr);
      }
      if (self->doEncode) {
        TwcTsMuxEss *mux;        /* :4491 */
        TwcEncoderOutMgr *eom;   /* :4492 */
        gboolean isHd = pass;    /* :4493 */
        gboolean downCvt;        /* :4494 */
        int inst = isHd;         /* :4495  (same location list as isHd) */
        int pgm;                 /* :4496 */
        int vidPid;              /* :4497 */
        int audPid;              /* :4498 */

        mux = self->tsMuxEss;
        self->mpts = self->vidFmt & 4;
        if (isHd) {
          pgm = self->encOutPgmHd;
          vidPid = self->encOutVidPidHd;
          audPid = self->encOutAudPidHd;
        } else {
          pgm = self->encOutPgm;
          vidPid = self->encOutVidPid;
          audPid = self->encOutAudPid;
        }
        downCvt = !isHd && self->mpts;
        if (mux == NULL) {
          mux = twc_ts_mux_ess_new();
          self->tsMuxEss = mux;
          mux->inst_no = 0;
          mux->opt = self->encOutOpt;
          mux->dest = self->encOutDest;
          mux->do_audio = self->encAudio;
          if (self->dpiInPids != NULL && *self->dpiInPids != 0) {
            mux->do_dpi = TRUE;
            mux->dual_dpi = (self->vidFmt & 4) && (self->uniquePids & 1);
          } else {
            mux->do_dpi = FALSE;
            mux->dual_dpi = FALSE;
          }
          mux->dpi_pids = self->dpiInPids;
          mux->dpi_opts = self->dpiOpts;
          mux->dpi_dur = self->dpiDur;
          mux->udp_host = self->udpOutIp;
          mux->udp_port = self->udpOutPort;
          mux->udp_if = self->encOutIfIx ? self->encOutIfIx : self->encOutIf;
          mux->udp_ttl = self->encOutTtl;
          mux->file_path = self->encOutFilePath;
          twc_ess_open(&mux->base, GST_BIN(self->pipeline));
          self->enc_out_udp_sink = mux->udp_sink;
          self->enc_out_ts_mux = (TwcMpegTsMux *)mux->mux;
          if (self->encOutPmtPid >= 32 && self->encOutPmtPid <= 8090) {
            self->enc_out_ts_mux->tsmux->next_pmt_pid = self->encOutPmtPid;
            g_print("next_pmt_pid initialized to %d\n", self->encOutPmtPid);
          } else {
            g_print("configured encoutpmtpid outside the allowed range of 32 - 8090, so using old default of %d\n", 16);
          }
        }
        eom = twc_encoder_out_mgr_new();
        eom->inst_no = inst;
        eom->opt = self->encOutOpt;
        eom->vid_bitrate = isHd ? self->encOutVidBpsHd : self->encOutVidBps;
        eom->dmdDelay = self->encOutDmdDelay;
        eom->pad_bottom = isHd ? 8 : 0;
        eom->sd_16x9 = !isHd && (self->vidFmt & 0x10) != 0;
        eom->sd_704 = !isHd && (self->vidFmt & 0x20) != 0;
        eom->do_audio = self->encAudio;
        {
          /* :4580.  doAudio bit 3 forces stereo; SD carries 5.1 only with bit 2. */
          gboolean sixChan = !(self->doAudio & 8) && (isHd || (self->doAudio & 4));
          if (sixChan) {
            eom->aud_bitrate = 384000;
            eom->aud_codmod = 15;
            eom->aud_gain = self->encOutAudGainHd;
          } else {
            eom->aud_bitrate = 192000;
            eom->aud_codmod = 2;
            eom->aud_gain = (downCvt && !(self->doAudio & 8)) ? self->encOutAudGainDnMix
                                                               : self->encOutAudGain;
          }
        }
        eom->ess = &mux->base;
        twc_out_mgr_nielsen_config(&eom->base, self->nielsenOpt,
                                   isHd ? self->nielsenSidHd : self->nielsenSid);
        twc_out_mgr_open(&eom->base, GST_BIN(self->pipeline));
        n_audio_dst += eom->do_audio != 0;
        twc_encoder_out_mgr_link_pad_to_ess(eom, &mux->base, TWC_ESS_PAD_ID_VID, pgm, vidPid);
        twc_encoder_out_mgr_link_pad_to_ess(eom, &mux->base, TWC_ESS_PAD_ID_AUD, pgm, audPid);
        self->encoder_out_mgrs[inst] = eom;
        oms = g_slist_append(oms, eom);
      }
      if (pass == 0)
        sdoms = oms;
      else
        hdoms = oms;
    }
    if ((self->encAudio & 3) && (self->emAudio & 1)) {
      /* EM (emergency) audio encoder, instance 2 (:4637-4639) */
      TwcTsMuxEss *mux = self->tsMuxEss;   /* :4637 */
      TwcEncoderOutMgr *eom;               /* :4638 */
      int inst = 2;                        /* :4639 */

      eom = twc_encoder_out_mgr_new();
      eom->inst_no = inst;
      eom->do_video = FALSE;
      eom->do_audio = self->encAudio;
      eom->num_audio_em = self->mpts ? ((self->uniquePids & 2) ? 2 : 1) : 1;
      eom->aud_bsmod = self->emAudBsmod;
      eom->aud_lang = self->emAudLang;
      eom->dmdDelay = self->encOutDmdDelay;
      eom->aud_bitrate = 96000;
      eom->aud_codmod = 1;
      eom->aud_gain = -1.0;
      eom->ess = &mux->base;
      twc_out_mgr_open(&eom->base, GST_BIN(self->pipeline));
      n_audio_dst++;
      if (self->vidFmt & 4) {
        if (self->uniquePids & 2) {
          twc_encoder_out_mgr_link_pad_to_ess(eom, &mux->base, TWC_ESS_PAD_ID_AUD_EM,
                                              self->encOutPgm, self->encOutEmAudPid);
          twc_encoder_out_mgr_link_pad_to_ess(eom, &mux->base, TWC_ESS_PAD_ID_AUD_EM_DUPE,
                                              self->encOutPgmHd, self->encOutEmAudPidHd);
        } else {
          /* negative program number: 0x489ee0 negates encOutPgmHd */
          twc_encoder_out_mgr_link_pad_to_ess(eom, &mux->base, TWC_ESS_PAD_ID_AUD_EM,
                                              -self->encOutPgmHd, self->encOutEmAudPid);
        }
      } else if (self->vidFmt == 1) {
        twc_encoder_out_mgr_link_pad_to_ess(eom, &mux->base, TWC_ESS_PAD_ID_AUD_EM,
                                            self->encOutPgm, self->encOutEmAudPid);
      } else if (self->vidFmt == 2) {
        twc_encoder_out_mgr_link_pad_to_ess(eom, &mux->base, TWC_ESS_PAD_ID_AUD_EM,
                                            self->encOutPgmHd, self->encOutEmAudPidHd);
      }
      self->encoder_out_mgrs[inst] = eom;
      if (hdoms != NULL)
        hdoms = g_slist_append(hdoms, eom);
      else
        sdoms = g_slist_append(sdoms, eom);
    }
    if (n_audio_dst == 0) {
      self->bcstAudio = 0;
      self->encAudio = 0;
      self->cirAudio = 0;
      self->gfxAudio = 0;
    }
    {
      TwcOutMgr *hdom = NULL;   /* :4715 */
      TwcOutMgr *sdom = NULL;   /* :4716 */
      if (self->vidFmt & 2)
        hdom = _GetOmForList(self, hdoms);
      if (self->vidFmt & 1)
        sdom = _GetOmForList(self, sdoms);
      if (self->vidFmt & 4) {
        self->hdsd_out_mgr = twc_hdsd_out_mgr_new();
        self->hdsd_out_mgr->aud_opt = n_audio_dst != 0;
        self->hdsd_out_mgr->dpi_opt = self->dpiInPids != NULL && *self->dpiInPids != 0;
        self->hdsd_out_mgr->opts = self->hdsdOpts;
        self->hdsd_out_mgr->sd_16x9 = (self->vidFmt & 0x10) != 0;
        self->hdsd_out_mgr->sd_704 = (self->vidFmt & 0x20) != 0;
        self->hdsd_out_mgr->safe_left = self->hdsdSafeLeft;
        self->hdsd_out_mgr->safe_right = self->hdsdSafeRight;
        twc_out_mgr_open(&self->hdsd_out_mgr->base, GST_BIN(self->pipeline));
        if (hdom != NULL)
          twc_hdsd_out_mgr_attach_output_mgr(self->hdsd_out_mgr, hdom, TwcHdSdOutMgrChan_Hd);
        twc_hdsd_out_mgr_attach_output_mgr(self->hdsd_out_mgr, sdom, TwcHdSdOutMgrChan_Sd);
        self->out_mgr = &self->hdsd_out_mgr->base;
      } else {
        self->out_mgr = (self->vidFmt & 2) ? hdom : sdom;
      }
    }
    twc_out_mgr_set_a52q(self->out_mgr, &self->a52MdQueue);
    g_slist_free(hdoms);
    g_slist_free(sdoms);
    (void)enc_ix;
  }

  if (self->bcstInput != TwcDecodeBinIn_None) {
    /* ---- video output: selector -> mixer -> frame convert -> out_mgr ---- */
    self->vid_out_selector = gst_element_factory_make("twc-input-selector", "vid_out_selector");
    self->vid_out_mixer = gst_element_factory_make((self->fakeMixer & 1) ? "identity" : "twcvideomixer",
                                                   "vid_out_mixer");
    if (self->vid_out_selector == NULL || self->vid_out_mixer == NULL)
      Cleanup(self, "Not all elements could be created.\n");
    g_object_set(self->vid_out_selector, "sync-streams", TRUE, "sync-mode", 0, NULL);
    if (!(self->fakeMixer & 1))
      TwcGstUtil_SetProperty(self->vid_out_mixer, "background", "transparent");
    if (self->hdsdOpts & 2) {
      self->vid_out_frame_convert = gst_element_factory_make("twcvideoayuvtonv12", "vid_out_frame_convert");
      g_object_set(self->vid_out_frame_convert, "pad-bottom", 8, NULL);
    } else {
      self->vid_out_frame_convert = gst_element_factory_make("videoconvert", "vid_out_frame_convert");
    }
    gst_bin_add_many(GST_BIN(self->pipeline), self->vid_out_selector, self->vid_out_mixer,
                     self->vid_out_frame_convert, NULL);
    gst_element_link(self->vid_out_selector, self->vid_out_mixer);
    if (self->fakeMixer & 1)
      ok = gst_element_link(self->vid_out_mixer, self->vid_out_frame_convert);
    else
      ok = gst_element_link_filtered(self->vid_out_mixer, self->vid_out_frame_convert,
                                     self->mixer_out_caps_filter);
    if (!ok)
      Cleanup(self, "Elements could not be linked.");
    {
      GstPad *srcPad, *sinkPad;   /* :4820 */
      GstPadLinkReturn plr;       /* :4821 */
      srcPad = gst_element_get_static_pad(self->vid_out_frame_convert, "src");
      sinkPad = twc_out_mgr_get_pad(self->out_mgr, TWC_OUT_MGR_PAD_ID_VID);
      plr = gst_pad_link(srcPad, sinkPad);
      gst_object_unref(srcPad);
      gst_object_unref(sinkPad);
      (void)plr;
    }
    self->bcst_vid_sel_pad = gst_element_get_request_pad(self->vid_out_selector, "sink_%u");
    g_object_set(self->bcst_vid_sel_pad, "always-ok", TRUE, NULL);
    {
      int i;               /* :4839 */
      TwcPrcPlPort *plp;   /* :4840 */
      for (i = 0; i < 2; i++) {
        plp = &self->prc_pl_ports[i];
        plp->vid_inp_sel = self->vid_out_selector;
        plp->vid_pad = gst_element_get_request_pad(self->vid_out_selector, "sink_%u");
        g_object_set(plp->vid_pad, "always-ok", TRUE, NULL);
      }
    }
  }

  if (self->bcstInput != TwcDecodeBinIn_None) {
    /* ---- broadcast input (:4859-5230) ---- */
    gboolean useVideobox = self->useVideoBox > 0;   /* :4859 */
    gchar *inIf;                                    /* :4860 */

    switch (self->bcstInput) {
    case TwcDecodeBinIn_Decode: {
      TwcFileDecodeBin *b = twc_file_decode_bin_new();   /* :4867 */
      self->bcst_file_bin = b;
      b->name = "bcst_dec";
      b->client_cb = bcst_decode_bin_cb;
      b->client_ptr = (guint8 *)self;
      b->frame_width = self->vidWidth;
      b->frame_height = self->vidHeight;
      b->aspectNum = self->aspectNum;
      b->aspectDen = self->aspectDen;
      b->opts = self->bcstDecOpts;
      b->use = 1;
      b->filePath = self->filePath;
      b->fileEosSecs = self->fileEosSecs;
      b->bcstPgm = self->bcstPgm;
      b->bcstInVidPid = self->bcstInVidPid;
      b->bcstInAudPid = self->bcstInAudPid;
      b->useFilmMode = self->useFilmMode;
      b->videoScaleOpt = self->bcstVidScale;
      b->useVideoBox = self->useVideoBox;
      b->bcstAudio = self->bcstAudio;
      b->downMixOpt = self->bcstAudMixDn;
      b->h264 = self->h264;
      if (!useVideobox)
        b->vid_out_caps = self->mixer_in_caps_filter;
      b->aud_out_caps = self->aud_caps;
      b->ccQueue = &self->ccQueue;
      b->a52MdQueue = &self->a52MdQueue;
      b->useOverlay = self->bcstOverlay;
      b->out_queue_min_delay = 2000000000;   /* 2 s */
      if (!twc_file_decode_bin_open(b))
        Cleanup(self, "TwcFileDecodeBin open failed");
      TwcCcQueueSrc_Activate(&b->esDecodeBin->ccQueueSrc);
      gst_bin_add(GST_BIN(self->pipeline), b->bin);
      self->bcst_ts_demux = b->ts_demux;
      self->seiMgr = &b->esDecodeBin->seiMgr;
      self->mpegUserData = &b->esDecodeBin->mpegUserData;
      self->bcst_vid_dec = b->esDecodeBin->bcst_vid_mpeg_decoder;
      self->bcst_aud_dec = b->esDecodeBin->bcst_aud_a52_dec;
      self->bcst_txt_overlay = b->esDecodeBin->bcst_vid_vitc_overlay;
      self->bcst_vid_out_pad = b->vid_out_pad;
      self->bcst_aud_out_pad = b->aud_out_pad;
      break;
    }
    case TwcDecodeBinIn_Udp: {
      TwcEsDecodeBin *b = twc_es_decode_bin_new();   /* :4936 */
      self->bcst_es_dec = b;
      b->name = "bcst_dec";
      b->frame_width = self->vidWidth;
      b->frame_height = self->vidHeight;
      b->aspectNum = self->aspectNum;
      b->aspectDen = self->aspectDen;
      b->use = 0;
      b->opts = self->bcstDecOpts;
      b->useFilmMode = self->useFilmMode;
      b->videoScaleOpt = self->bcstVidScale;
      b->useVideoBox = self->useVideoBox;
      b->bcstAudio = self->bcstAudio;
      b->downMixOpt = self->bcstAudMixDn;
      b->h264 = self->h264;
      if (!useVideobox)
        b->vid_out_caps = self->mixer_in_caps_filter;
      b->aud_out_caps = self->aud_caps;
      b->ccQueue = &self->ccQueue;
      b->a52MdQueue = &self->a52MdQueue;
      b->useOverlay = self->bcstOverlay;
      b->out_queue_min_delay = 2000000000;
      if (!twc_es_decode_bin_open(b))
        Cleanup(self, "TwcDecodeBin open failed");
      TwcCcQueueSrc_Activate(&b->ccQueueSrc);
      gst_bin_add_many(GST_BIN(self->pipeline), b->bin, NULL);
      self->seiMgr = &b->seiMgr;
      self->mpegUserData = &b->mpegUserData;
      self->bcst_vid_dec = b->bcst_vid_mpeg_decoder;
      self->bcst_aud_dec = b->bcst_aud_a52_dec;
      self->bcst_txt_overlay = b->bcst_vid_vitc_overlay;
      self->bcst_vid_out_pad = b->vid_out_pad;
      self->bcst_aud_out_pad = b->aud_out_pad;
      {
        int i;                                       /* :4995 */
        int n = self->num_tses;                      /* :4996 */
        TwcTsPgmMgrTsPrms *tsps = self->pgm_mgr_ts_prms;   /* :4997 */
        TwcTsPgmMgrTsPrms *tsp;                      /* :4998 */
        for (i = 0; i < n; i++) {
          TwcTsEsSrc *tses;   /* :5003 */
          tsp = &tsps[i];
          tses = twc_ts_es_src_new();
          tsp->tsEsSrc = tses;
          tses->name = "bcst_ts";
          if (i == 0) {
            tses->sfx = "";
            tses->client_ix = 0;
            tses->opts = self->bcstDecOpts;
            inIf = self->bcstInIfIx;
            if (inIf == NULL)
              inIf = self->bcstInIf ? self->bcstInIf : "default";
            tses->udpPath = self->udpPath;
            tses->bcstInIf = inIf;
            tses->bcstInSrc = self->bcstInSrc;
          } else {
            tses->sfx = g_strdup_printf("_%d", i);
            tses->client_ix = 0;
            tses->opts = self->bcstDecOpts;
            inIf = self->ts2InIfIx;
            if (inIf == NULL)
              inIf = self->ts2InIf ? self->ts2InIf : "default";
            tses->udpPath = self->ts2UdpPath;
            tses->bcstInIf = inIf;
            tses->bcstInSrc = self->ts2InSrc;
          }
          tses->bcstPgms = GetProgramsForTsIx(self, i);
          tses->useTsUdpQueue = TRUE;
          if (i == 0) {
            I2JPipelineDataPid *dp;   /* :5054 */
            tses->dpiInPids = self->dpiInPids;
            for (dp = self->ts1data_pids; dp != NULL; dp = dp->next)
              twc_ts_es_src_install_star_pid(tses, dp->pid, dp->filters, dp->numFilters);
          }
          if (!twc_ts_es_src_open(tses))
            Cleanup(self, "ts_es open failed");
          gst_bin_add_many(GST_BIN(self->pipeline), tses->bin, NULL);
          if (i == 0) {
            self->bcst_ts_demux = tses->ts_demux;
            self->bcst_dpi_out_pad = tses->dpi_out_pad;
          }
          self->ts_udp_src[i] = tses->ts_udp_src;
        }
      }
      {
        TwcTsPgmMgr *pm = twc_ts_pgm_mgr_new();   /* :5084 */
        self->pgm_mgr = pm;
        pm->bin = self->pipeline;
        pm->name = "pgm_mgr";
        pm->sfx = "";
        pm->client_ix = 0;
        pm->pgmPrms = self->pgm_mgr_pgm_prms;
        pm->numPgms = self->num_pgms;
        pm->tsPrms = self->pgm_mgr_ts_prms;
        pm->numTsEs = self->num_tses;
        pm->esDecodeBin = self->bcst_es_dec;
        pm->bcstAudio = self->bcstAudio;
        pm->client_cb = bcst_decode_bin_cb;
        pm->client_ptr = (guint8 *)self;
        if (!twc_ts_pgm_mgr_open(pm))
          Cleanup(self, "ts_es open failed");
      }
      break;
    }
    case TwcDecodeBinIn_Bars: {
      TwcBarAvBin *b = twc_bar_av_bin_new();   /* :5115 */
      self->bcst_bar_bin = b;
      b->name = "bcst_dec";
      b->videoTestPattern = self->videoTestPattern;
      b->frame_width = self->vidWidth;
      b->frame_height = self->vidHeight;
      b->aspectNum = self->aspectNum;
      b->aspectDen = self->aspectDen;
      b->bcstAudio = self->bcstAudio;
      b->numAudChans = self->numAudChans;
      b->preRecorded = 0;
      b->vid_out_caps = self->mixer_in_caps_filter;
      b->aud_out_caps = self->aud_caps;
      if (!twc_bar_av_bin_open(b))
        Cleanup(self, "TwcBarAvBin open failed");
      gst_bin_add(GST_BIN(self->pipeline), b->bin);
      self->bcst_vid_out_pad = b->vid_out_pad;
      self->bcst_aud_out_pad = b->aud_out_pad;
      break;
    }
    default:
      break;
    }
    g_object_set(self->vid_out_selector, "active-pad", self->bcst_vid_sel_pad, NULL);
    if (gst_pad_link(self->bcst_vid_out_pad, self->bcst_vid_sel_pad) != GST_PAD_LINK_OK)
      Cleanup(self, "Elements could not be linked (vid dec..mixer).");
    if (self->useVideoBox >= 0) {
      GstPad *pad = gst_element_get_static_pad(self->vid_out_mixer, "sink_0");   /* :5161 */
      if (pad != NULL) {
        g_object_set(pad, "xpos", self->useVideoBox, NULL);
        gst_object_unref(pad);
      }
    }
    if (self->bcstInput == TwcDecodeBinIn_Decode || self->bcstInput == TwcDecodeBinIn_Udp) {
      TwcPcr_Init(&self->twcPcr);
      TwcPcr_Start(&self->twcPcr, self->bcst_ts_demux, self->cirrusOpt != 0);
      if (self->cirrusOpt) {
        TwcCirrusMon_Init(&self->cirrusMon, self->twcPcr.driver_handle);
        self->cirrusMon.simulate = self->cirrusOpt & 4;
        self->cirrusMon.log = self->cirrusOpt & 8;
        if (!(self->cirrusOpt & 2))
          TwcCirrusMon_WaitReady(&self->cirrusMon);
        TwcCirrusMon_Start(&self->cirrusMon);
      }
      if (self->bcst_dpi_out_pad != NULL) {
        GstPad *srcPad, *sinkPad;   /* :5196 */
        GstPadLinkReturn plr;       /* :5197 */
        srcPad = self->bcst_dpi_out_pad;
        sinkPad = twc_out_mgr_get_pad(self->out_mgr, TWC_OUT_MGR_PAD_ID_DPI);
        if (sinkPad != NULL) {
          plr = gst_pad_link(srcPad, sinkPad);
          gst_object_unref(sinkPad);
          (void)plr;
        } else {
          g_printerr("DPI requested, but no destinations\n");
        }
      }
      twc_out_mgr_set_ccq(self->out_mgr, &self->ccQueue);
      if (self->bcstOverlay) {
        GstPad *pad = gst_element_get_static_pad(self->bcst_txt_overlay, "video_sink");   /* :5227 */
        gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER, I2jPipeline_bcst_overlay_probe, self, NULL);
      }
    }
  }

  if (self->useGfx != I2jUseGfxOpt_None) {
    /* ---- graphics (Viz) input (:5245-5360) ---- */
    if (self->useGfx == I2jUseGfxOpt_GfxSrc) {
      gchar *aud_samp_str;   /* :5245 */
      self->gfx_src = gst_element_factory_make("twcgfxsrc", "gfx_src");
      self->gfx_demux = gst_element_factory_make("twcgfxdemux", "gfx_demux");
      self->gfx_vid_queue = gst_element_factory_make("queue", "gfx_vid_queue");
      self->gfx_vid_frame_convert = gst_element_factory_make((self->fakeMixer & 1) ? "identity" : "twcvideoconvert",
                                                             "gfx_vid_frame_convert");
      self->gfx_vid_queue_fc = gst_element_factory_make("queue", "gfx_vid_queue_fc");
      if (self->gfx_src == NULL || self->gfx_demux == NULL || self->gfx_vid_queue == NULL
          || self->gfx_vid_frame_convert == NULL || self->gfx_vid_queue_fc == NULL)
        Cleanup(self, "Not all elements could be created.\n");
      TwcGfxSrc_SetVizGstClient((TwcGfxSrc *)self->gfx_src, &self->vizGstClient);
      aud_samp_str = (self->doAudio & 2) ? "S32LE" : "S16LE";
      g_object_set(self->gfx_demux,
                   "pixel-aspect-ratio", self->aspectNum, self->aspectDen,
                   "mix-opt", self->gfxAudMixDn,
                   "aud-samp-fmt", aud_samp_str,
                   "aud-num-chans", self->numAudChans,
                   NULL);
      if (self->bcstOverlay) {
        TwcGfxDemux *gd = (TwcGfxDemux *)self->gfx_demux;   /* :5281 */
        gd->opts = self->bcstOverlay >> 1;
      }
      g_object_set(self->gfx_vid_queue, "max-size-buffers", 100, "max-size-bytes", 0,
                   "max-size-time", (guint64)0, NULL);
      g_object_set(self->gfx_vid_queue_fc, "max-size-buffers", 2, "max-size-bytes", 0,
                   "max-size-time", (guint64)0, NULL);
      gst_bin_add_many(GST_BIN(self->pipeline), self->gfx_src, self->gfx_demux, self->gfx_vid_queue,
                       self->gfx_vid_frame_convert, self->gfx_vid_queue_fc, NULL);
      if (!gst_element_link_many(self->gfx_src, self->gfx_demux, self->gfx_vid_queue,
                                 self->gfx_vid_frame_convert, self->gfx_vid_queue_fc, NULL))
        Cleanup(self, "Elements could not be linked (viz in).");
    }
    if (self->fakeMixer & 1) {
      GstElement *fs = gst_element_factory_make("fakesink", "gfx_sink");   /* :5327 */
      gst_bin_add_many(GST_BIN(self->pipeline), fs, NULL);
      ok = gst_element_link(self->gfx_vid_queue_fc, fs);
    } else {
      ok = gst_element_link_filtered(self->gfx_vid_queue_fc, self->vid_out_mixer,
                                     self->mixer_in_caps_filter);
    }
    if (!ok)
      Cleanup(self, "Elements could not be linked (vid viz..mixer).\n");
    if (self->useGfx == I2jUseGfxOpt_GfxSrc && self->gfxAudio) {
      self->gfx_aud_queue = gst_element_factory_make("queue", "gfx_aud_queue");
      if (self->gfx_aud_queue == NULL)
        Cleanup(self, "Not all elements could be created.\n");
      g_object_set(self->gfx_aud_queue, "max-size-buffers", 100, "max-size-bytes", 0,
                   "max-size-time", (guint64)0, NULL);
      gst_bin_add_many(GST_BIN(self->pipeline), self->gfx_aud_queue, NULL);
      if (!gst_element_link_many(self->gfx_demux, self->gfx_aud_queue, NULL))
        Cleanup(self, "Elements could not be linked (viz in).");
    }
  }

  if (self->bcstInput != TwcDecodeBinIn_None) {
    /* ---- audio output: [tee/EM] <- [mixer] <- gfx queue / bcst selector (:5376-5530) ---- */
    int nAudio;                  /* :5376 */
    GstPadLinkReturn linkRes;    /* :5377 */
    nAudio = (self->bcst_aud_out_pad != NULL) + (self->gfx_aud_queue != NULL);
    if (nAudio > 0) {
      GstPad *sinkPad;   /* :5384 */
      GstPad *srcPad;    /* :5385 */
      sinkPad = twc_out_mgr_get_pad(self->out_mgr, TWC_OUT_MGR_PAD_ID_AUD);
      if (self->emAudio & 3) {
        self->aud_out_tee = gst_element_factory_make("tee", "aud_out_tee");
        gst_bin_add(GST_BIN(self->pipeline), self->aud_out_tee);
        srcPad = gst_element_get_request_pad(self->aud_out_tee, "src_%u");
        linkRes = gst_pad_link(srcPad, sinkPad);
        if (linkRes != GST_PAD_LINK_OK)
          Cleanup(self, "Can't link EM pads tee");
        gst_object_unref(srcPad);
        gst_object_unref(sinkPad);
        {
          TwcEmAudioMgr *emm = &self->em_audio_mgr;   /* :5408 */
          emm->bin = GST_BIN(self->pipeline);
          emm->norm_src = gst_element_get_request_pad(self->aud_out_tee, "src_%u");
          emm->em_src = gst_element_get_static_pad(self->gfx_demux, "audio-em");
          emm->aud_32bit = (self->doAudio & 2) != 0;
          emm->num_chans = self->numAudChans;
          emm->emAudGain = self->emAudGain;
          emm->emAudGainHd = self->emAudGainHd;
          emm->emAudSilence = self->emAudSilence;
          if (!TwcEmAudioMgr_Init(emm))
            Cleanup(self, "Can't init TwcEmAudioMgr");
          self->em_audio_mgr_inited = TRUE;
          srcPad = emm->aud_em_out;
          sinkPad = twc_out_mgr_get_pad(self->out_mgr, TWC_OUT_MGR_PAD_ID_AUD_EM);
          linkRes = gst_pad_link(srcPad, sinkPad);
          if (linkRes != GST_PAD_LINK_OK)
            Cleanup(self, "Can't link EM pads OM");
          gst_object_unref(srcPad);
          gst_object_unref(sinkPad);
        }
        sinkPad = gst_element_get_static_pad(self->aud_out_tee, "sink");
      }
      if (nAudio == 2 && !(self->fakeMixer & 2)) {
        self->aud_out_mixer = gst_element_factory_make("twcaudiomixer", "aud_out_mixer");
        g_object_set(self->aud_out_mixer, "latency", 2200, NULL);
        gst_bin_add(GST_BIN(self->pipeline), self->aud_out_mixer);
        srcPad = gst_element_get_static_pad(self->aud_out_mixer, "src");
        linkRes = gst_pad_link(srcPad, sinkPad);
        gst_object_unref(srcPad);
        gst_object_unref(sinkPad);
        sinkPad = NULL;
      }
      if (self->gfx_aud_queue != NULL) {
        if (self->fakeMixer & 2) {
          GstElement *sink = gst_element_factory_make("fakesink", "gfx_aud_sink");   /* :5460 */
          gst_bin_add(GST_BIN(self->pipeline), sink);
          if (!gst_element_link(self->gfx_aud_queue, sink))
            Cleanup(self, "Can't link fake gfx_aud_sink");
        } else {
          srcPad = gst_element_get_static_pad(self->gfx_aud_queue, "src");
          if (sinkPad == NULL)
            sinkPad = gst_element_get_request_pad(self->aud_out_mixer, "sink_%u");
          linkRes = gst_pad_link(srcPad, sinkPad);
          gst_object_unref(srcPad);
          gst_object_unref(sinkPad);
          sinkPad = NULL;
        }
      }
      if (self->bcst_aud_out_pad != NULL) {
        self->aud_out_selector = gst_element_factory_make("twc-input-selector", "aud_out_selector");
        g_object_set(self->aud_out_selector, "sync-streams", TRUE, "sync-mode", 0, NULL);
        gst_bin_add_many(GST_BIN(self->pipeline), self->aud_out_selector, NULL);
        srcPad = gst_element_get_static_pad(self->aud_out_selector, "src");
        if (sinkPad == NULL)
          sinkPad = gst_element_get_request_pad(self->aud_out_mixer, "sink_%u");
        linkRes = gst_pad_link(srcPad, sinkPad);
        gst_object_unref(sinkPad);
        gst_object_unref(srcPad);
        self->bcst_aud_sel_pad = gst_element_get_request_pad(self->aud_out_selector, "sink_%u");
        g_object_set(self->bcst_aud_sel_pad, "always-ok", TRUE, NULL);
        gst_pad_link(self->bcst_aud_out_pad, self->bcst_aud_sel_pad);
        g_object_set(self->aud_out_selector, "active-pad", self->bcst_aud_sel_pad, NULL);
        {
          int i;               /* :5511 */
          TwcPrcPlPort *plp;   /* :5512 */
          for (i = 0; i < 2; i++) {
            plp = &self->prc_pl_ports[i];
            plp->aud_inp_sel = self->aud_out_selector;
            plp->aud_pad = gst_element_get_request_pad(self->aud_out_selector, "sink_%u");
            g_object_set(plp->aud_pad, "always-ok", TRUE, NULL);
          }
        }
      }
    }
    (void)linkRes;
  }

  if (self->useTs2 && self->ts2DataOnly) {
    /* ---- second TS carrying data (STAR) PIDs only (:5533-5560) ---- */
    TwcStarDataBin *sdb;   /* :5533 */
    gchar *inIf;           /* :5534 */
    I2JPipelineDataPid *dp;   /* :5552 */
    inIf = self->ts2InIfIx;
    if (inIf == NULL)
      inIf = self->ts2InIf ? self->ts2InIf : "default";
    sdb = twc_star_data_bin_new();
    self->star_data_bin = sdb;
    sdb->udpPath = self->ts2UdpPath;
    sdb->bcstInIf = inIf;
    sdb->bcstInSrc = self->ts2InSrc;
    for (dp = self->ts2data_pids; dp != NULL; dp = dp->next)
      twc_star_data_bin_install_star_pid(sdb, dp->pid, dp->filters, dp->numFilters);
    if (!twc_star_data_bin_open(sdb))
      Cleanup(self, "TwcStarDataBin open failed");
    gst_bin_add_many(GST_BIN(self->pipeline), sdb->bin, NULL);
    self->ts_udp_src[1] = sdb->ts_udp_src;
  }

  {
    /* ---- element property file, with $substitutions (:5574) ---- */
    char buf[32];
    TwcGstUtilPropFileReader_Init(&self->propFileReader, (GstBin *)self->pipeline);
    sprintf(buf, "%d", self->encOutTotBps);
    TwcGstUtilPropFileReader_AddSubstitution(&self->propFileReader, "$encouttotbps", buf);
    sprintf(buf, "%d", self->encOutOpt & 1);
    TwcGstUtilPropFileReader_AddSubstitution(&self->propFileReader, "$encvidqs", buf);
    sprintf(buf, "%d", (self->vidFmt & 6) != 0);
    TwcGstUtilPropFileReader_AddSubstitution(&self->propFileReader, "$hd", buf);
    sprintf(buf, "%d", self->numAudChans == 6);
    TwcGstUtilPropFileReader_AddSubstitution(&self->propFileReader, "$aud6chans", buf);
    TwcGstUtilPropFileReader_ProcessFile(&self->propFileReader, self->propsFile);
  }
  I2jPipeline_DistributeTraceFlags(self);   /* inlined at 0x48a30e */

  /* ---- pad statistics probes; the last argument is the I2jHealthMon slot (-1 = none) ---- */
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "ts_udp_src", "src", "ts_udp_src", 0);
  self->ddpm_in = TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_aud_a52_dec", "sink", "aud_dec_in", -1);
  self->ddpm_out = TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_aud_a52_dec", "src", "aud_dec", 2);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_vid_mpeg_queue", "sink", "bcst_vid", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_vid_mpeg_decoder", "sink", "vid_dec-in", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_vid_mpeg_decoder", "src", "vid_dec-out", 1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_vid_film_mode", "sink", "film-in", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_vid_film_mode", "src", "film-out", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_vid_frame_convert", "sink", "bcst_fc-in", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_vid_frame_convert", "src", "bcst_fc-out", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_vid_videobox", "sink", "vidbox-in", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "bcst_vid_videobox", "src", "vidbox-out", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "vid_out_selector", "sink_0", "vidsel-in", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "vid_out_selector", "src", "vidsel-out", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "aud_out_selector", "sink_0", "audsel-in", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "aud_out_selector", "src", "audsel-out", -1);
  TwcPadMonitorMgr_InstallStatsProbeByElement(&self->padMonitorMgr, self->gfx_demux, "video", "gfx_vid", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "vid_out_mixer", "sink_0", "vid_mixer_bcst", 4);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "vid_out_mixer", "sink_1", "vid_mixer_gfx", 3);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "vid_out_mixer", "src", "vid_mixer-out", 5);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "vid_out_frame_convert", "src", "vid_out_fc", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "aud_out_mixer", "sink_1", "aud_mixer_bcst", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "aud_out_mixer", "sink_0", "aud_mixer_gfx", -1);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "aud_out_mixer", "src", "aud-mixer-out", -1);
  if (self->emAudio & 3) {
    TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "aud_em_mux", "sink_0", "aud_em_mux_pri", -1);
    TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "aud_em_mux", "sink_2", "aud_em_mux_em", -1);
    TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "aud_em_mux", "src", "aud_em_mux_out", -1);
  }
  if (self->hdsd_out_mgr != NULL) {
    TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "hdsd_vid_scale", "src", "hdsd_scale", -1);
    TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "hdsd_aud_downmix", "src", "hdsd_downmix", -1);
  }
  if (self->cirrus_out_mgr != NULL) {
    TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "cirrus_frame_mux", "pad0", "frame_mux_vid", -1);
    TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "cirrus_frame_mux", "pad1", "frame_mux_aud", -1);
    TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "cirrus_frame_mux", "src", "frame_mux-out", -1);
    TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "cirrus_sink", "sink", "cirrus_sink", 11);
  }
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "enc_vid_enc_0", "src", "vid_enc_sd", 6);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "enc_aud_enc_0", "src", "aud_enc_sd", 7);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "enc_vid_enc_1", "src", "vid_enc_hd", 8);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "enc_aud_enc_1", "src", "aud_enc_hd", 9);
  TwcPadMonitorMgr_InstallStatsProbeByName(&self->padMonitorMgr, "enc_udp_0", "sink", "enc_udp", 10);
  I2jPipeline_InitStats(self);

  I2jHealthMon_Init(&self->healthMon, self);
  self->healthMon.eventEnableMask = self->healthMask;
  I2jHealthMon_Start(&self->healthMon);
  if (self->healthLogSecs > 10)
    self->healthLogCounter = self->healthLogSecs - 10;

  self->twcStreamClock = twc_stream_clock_new("TWC Broadcast stream clock");
  TwcPcr_SetMasterClock(&self->twcPcr, self->twcStreamClock);

  bus = gst_element_get_bus(self->pipeline);
  gst_bus_add_watch(bus, (GstBusFunc)handle_message, self);
  gst_bus_enable_sync_message_emission(bus);
  g_signal_connect(bus, "sync-message::stream-status", G_CALLBACK(on_stream_status), self);
  gst_object_unref(bus);
  g_signal_connect(self->pipeline, "do-latency", G_CALLBACK(I2jPipeline_bin_do_latency_func), self);

  self->main_loop = g_main_loop_new(NULL, FALSE);
  g_timeout_add(1000, OneHz, self);
  if (self->telnetPort) {
    TwcTelnet_Init(&self->telnet, self->telnetPort, TelnetCommand, TelnetConnectStatus, (guint8 *)self);
    TwcTelnet_Start(&self->telnet);
  }
  if (!self->gdb) {
    /* 0x48b785: mingw.org fileno(stdin) expands to _iob[0]._file */
    io_stdin = g_io_channel_win32_new_fd(fileno(stdin));
    g_io_add_watch(io_stdin, G_IO_IN, (GIOFunc)handle_keyboard, self);
  }
  if (self->useGfx != I2jUseGfxOpt_None) {
    I2jTimeKeeper_Init(&self->time_keeper, self);
    self->time_keeper.sim_vitc = self->simVitc;
    I2jTimeKeeper_SetLatency(&self->time_keeper, 1000000LL * self->vizOffsetMs);
    I2jTimeKeeper_Start(&self->time_keeper);
  }
  if (self->usePerfCntrs)
    I2jPcMgr_Start(self);

  ret = gst_element_set_state(self->pipeline, GST_STATE_PAUSED);
  {
    gchar *pause_ret;   /* :5794 */
    switch (ret) {
    case GST_STATE_CHANGE_FAILURE:
      Cleanup(self, "Unable to set the pipeline to the paused state.");
      /* Cleanup exits */
    case GST_STATE_CHANGE_ASYNC:
      pause_ret = "ASYNC";
      break;
    case GST_STATE_CHANGE_SUCCESS:
      pause_ret = "OK";
      break;
    case GST_STATE_CHANGE_NO_PREROLL:
      pause_ret = "NO_PREROLL";
      break;
    default:
      pause_ret = "?";
      break;
    }
    g_printerr("Set pipeline to paused.  Result: %s\n", pause_ret);
  }
  ret = gst_element_set_state(self->pipeline, GST_STATE_PLAYING);
  if (ret == GST_STATE_CHANGE_FAILURE)
    Cleanup(self, "Unable to set the pipeline to the playing state.");

  prc_init(self);
  if (self->useGfx != I2jUseGfxOpt_None) {
    I2RpcSvr_Init(&self->rpc_svr, self);
    I2RpcSvr_Start(&self->rpc_svr);
    self->rpc_svr_inited = TRUE;
  }
  if (self->doEncode && self->encOutJoin)
    I2jPipeline_JoinEncoderMulticast(self);
  if (self->helperProc1 != NULL)
    self->helperProc1Handle = LaunchHelperProcess(self->helperProc1);
  if (self->helperProc2 != NULL)
    self->helperProc2Handle = LaunchHelperProcess(self->helperProc2);

  g_main_loop_run(self->main_loop);
  Cleanup(self, "Normal exit.");
  return 0;
}
