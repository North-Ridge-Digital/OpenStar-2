/* I2JPipeline.h -- 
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
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jPipeline/I2JPipeline.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include <windows.h>
#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "TwcSys.h"
#include "TwcVitc.h"
#include "TwcPadMonitor.h"
#include "TwcTsMpe.h"
#include "TwcStarDataBin.h"
#include "TwcEss.h"
#include "TwcMultiOutMgr.h"
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

















#ifndef TWCTAG__twcanon_2045bc_DEFINED
#define TWCTAG__twcanon_2045bc_DEFINED
struct _twcanon_2045bc {  /* ../I2jPipeline/I2JPipeline.c:652 */
    const char * name;  /* +0 */
    const int vidFmt;  /* +4 */
};
#endif

#ifndef TWCTAG__twcanon_2045f9_DEFINED
#define TWCTAG__twcanon_2045f9_DEFINED
struct _twcanon_2045f9 {  /* ../I2jPipeline/I2JPipeline.c:726 */
    const char * name;  /* +0 */
    int * p;  /* +4 */
    int dfltVal;  /* +8 */
    int opts;  /* +12 */
};
#endif









/* ---- public API (DWARF decl lines in comments) ---- */

extern void I2jPipeline_AnfSwitchNielsenSid(I2JPipeline * self, gboolean isAnf, gint64 pts);  /* ../I2jPipeline/I2JPipeline.c:4156 */
extern BOOL I2jPipeline_ConsoleHandler(DWORD dwCtrlType);  /* ../I2jPipeline/I2JPipeline.c:4018 */
extern void I2jPipeline_DistributeTraceFlags(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:323 */
extern void I2jPipeline_TsErrGen_Drop(I2JPipeline * self, int n);  /* ../I2jPipeline/I2JPipeline.c:1823 */
extern void I2jPipeline_TsErrGen_SetStream(I2JPipeline * self, int n);  /* ../I2jPipeline/I2JPipeline.c:1832 */
extern void I2jPipeline_TsErrGen_Start(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:1865 */
extern DWORD WINAPI I2jPipeline_TsErrGen_Thread(LPVOID lpParam);  /* ../I2jPipeline/I2JPipeline.c:1838 */
extern int I2jPipeline_VizLevelUnlocked(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:332 */
extern GstPadProbeReturn I2jPipeline_bcst_overlay_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jPipeline/I2JPipeline.c:3947 */
extern void IntVar_Check(IntVarDesc * vars_, int minVal, int maxVal, gboolean unique, int opts, const char * msg);  /* ../I2jPipeline/I2JPipeline.c:744 */
extern void IntVar_Init(IntVarDesc * vars);  /* ../I2jPipeline/I2JPipeline.c:735 */
extern void TwcSys_RegisterThread(const char * name, int id);  /* ../I2jPipeline/I2JPipeline.c:303 */
extern void TwcSys_RemoveDeadThreads(void);  /* ../I2jPipeline/I2JPipeline.c:313 */
extern const gchar * _GetNielsenSid(I2JPipeline * self, gboolean isHd, gboolean isAnf);  /* ../I2jPipeline/I2JPipeline.c:4141 */
extern TwcOutMgr * _GetOmForList(I2JPipeline * self, GSList * list);  /* ../I2jPipeline/I2JPipeline.c:4096 */
extern int dummy_ret_int(int v);  /* ../I2jPipeline/I2JPipeline.c:2301 */
extern int * dummy_ret_intp(int v);  /* ../I2jPipeline/I2JPipeline.c:2307 */
extern int main(int argc_, char * * argv_);  /* ../I2jPipeline/I2JPipeline.c:4218 */
extern int vitcSnAligned(int vitcSn, int alignSecs, gboolean log);  /* ../I2jPipeline/I2JPipeline.c:1906 */

/* File-static in the original build (defined in I2JPipeline.c, not exported):
 *   CMD_encrates, CMD_status, CMD_vitc, CMD_viz, Cleanup, ConsoleCommand, DisplaySummary, I2jPipeline_JoinEncoderMulticast, I2jPipeline_bin_do_latency_func, LogClock, OneHz, ParseDataPids, ProcessCommandLine, TelnetCommand, TelnetConnectStatus, TelnetGPrintFunc_print, TelnetGPrintFunc_printerr, _LaunchHelperProcess, bcst_decode_bin_cb, handle_keyboard, handle_message, keyboard_help, on_stream_status
 */
