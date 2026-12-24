/* ===========================================================================
 * I2jPcMgr.h - Windows performance counter manager (I2 Pipeline, TWC
 *              IntelliStar 2 HD).  Reconstructed from DWARF of
 *              I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2).
 *
 * The I2jPcMgr singleton feeds the per-object PERF_COUNTERSET_INSTANCE
 * counters declared by the ETW/perf instrumentation manifest
 * resources/i2jPc.man (provider "TwcPipelineProvider",
 * "TWC I2 Pipeline Application").  Counter sets cover the whole pipeline:
 * app, rpc, tsIn, dataStream, pcr, vitc, vidDec, audDec, viz, videoMixer,
 * cirrusOut, cirrusBoard, vidEnc, audEnc, tsMux, tsOut.
 *
 * NOTE (binary fact): in the HD build the perf-counter code is compiled
 * out - I2jPcMgr_Start() only prints "I2jPcMgr: Performance Counters
 * Disabled!!!" and I2jPcMgr_OneHz() is empty; the Jr build
 * (I2J_HAVE_PERFCOUNTERS, include/I2jBuildConfig.h) has the full
 * implementation (see src/I2jPcMgr.c, docs/BUILDS.md).
 *
 * Traceability
 * ------------
 * Types   : DWARF _twcanon_1f2c01 (I2jPcMgr.c:55, typedef I2jPcMgr at
 *           I2jPcMgr.c:86) - include_raw/hd/types_twc.h:7928
 * Original: ../I2jPipeline/PerfCounters/I2jPcMgr.c (CU in I2JPipeline.exe)
 * INFERRED: struct tag "I2jPcMgr_s" (original struct was anonymous);
 *           storage class of theI2jPcMgr (declared in the .c).
 * ========================================================================= */

#ifndef I2JPCMGR_H
#define I2JPCMGR_H

#include <glib.h>   /* GLib-2.0: gboolean (C:/MinGW/include/glib-2.0) */
#include <windows.h> /* MinGW winnt/windef: DWORD */
#include <winperf.h> /* PERF_COUNTERSET_INSTANCE (perflib counters) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* From I2JPipeline.h (../I2jPipeline/I2JPipeline.h:163) - full definition is
 * owned by the I2JPipeline CU; src/I2jPcMgr.c includes that real header.
 * Forward use here is by DWARF struct tag to avoid clashing with its
 * `typedef struct I2JPipeline_s I2JPipeline;`. */
struct I2JPipeline_s;

/* From ../I2jGstLib/TwcPadMonitor.h:35 / :58 (owned by the TwcPadMonitor CU) */

/* From ../I2jGstLib/mpegtsmux/mpegtsmux.h:137 (owned by the mpegtsmux CU) */

/* DWARF: ../I2jPipeline/PerfCounters/I2jPcMgr.c:55  (size 96, i386)
 * PERF_COUNTERSET_INSTANCE comes from <windows.h> (winperf.h). */

/* ../I2jPipeline/PerfCounters/I2jPcMgr.c:621  ea=0x47b570
 * Attach the manager to the pipeline (and print the "disabled" notice). */
void I2jPcMgr_Start(struct I2JPipeline_s *pl_ /* I2JPipeline * */);

/* ../I2jPipeline/PerfCounters/I2jPcMgr.c:759  ea=0x47b594
 * Once-per-second counter tick (empty stub in this build). */
void I2jPcMgr_OneHz(void);

#include "I2jBuildConfig.h"
#ifdef I2J_HAVE_PERFCOUNTERS
/* Jr build only (I2jPcMgr.c:643 / :714): */
void I2jPcMgr_UpdateValues(I2jPcMgr *self);
unsigned long __stdcall I2jPcMgr_ControlCallback(unsigned long RequestCode, void *Buffer, unsigned long BufferSize);
#endif

#endif /* I2JPCMGR_H */
