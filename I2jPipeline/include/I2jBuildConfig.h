/* I2jBuildConfig.h -- build-time switches selecting the HD or the Jr build of
 * I2JPipeline 6.14.1 from the one source tree.
 *
 * Evidence (docs/BUILDS.md, docs/build_diff_hd_jr.md): both binaries come from
 * the same Jenkins job and the same GCC 4.7.0 invocation directory, 1104
 * functions are identical after normalisation, every shared function and type
 * has the same DWARF decl_line in both builds (so the .c/.h files were the same
 * files), and the 12 changed functions differ only by code that is present in
 * one build and absent in the other.  The original tree therefore had
 * preprocessor switches; their names are not recorded in the binaries.
 * INFERRED: every macro name below.  What each switch controls is not.
 *
 *   I2J_BUILD_JR              Jr build (E:\Program Files (x86)\TWC\I2JrPipeline,
 *                             "Built Oct 16 2015 12:00:59"); otherwise HD
 *                             ("Built Oct 16 2015 12:00:20").
 *   I2J_HAVE_MSDK             Intel Media SDK elements twcmsdkenc / twcvideoscaler
 *                             (CUs TwcMSDKEncoder.c, TwcMsdk.c, TwcVideoScaler.c --
 *                             selected by the build system, absent from the HD
 *                             DWARF), their TwcGstPlugIns bits 0x8000/0x100000 and
 *                             the console command "qsa".
 *   I2J_HAVE_PERFCOUNTERS     Windows performance counters (I2jPcMgr.c full
 *                             implementation, ADVAPI32 Perf* imports).
 *   I2J_HAVE_VISTA_API        Vista+ KERNEL32 calls: process image names of RPC /
 *                             pipe clients, GetNamedPipeClientProcessId, the UTC
 *                             offset in the log header.  The HD unit's disk
 *                             is a Windows XP installation (no such exports);
 *                             the Jr unit runs Windows 7.
 *
 * The three feature switches always change together in the two known builds;
 * they are kept apart because they are independent in the code.
 *
 *   I2J_V615                  version 6.15.1 08/31/2018 ("Built Feb 22 2019
 *                             16:05:13", the Jr pipeline of the i2xD unit,
 *                             I:\Program Files (x86)\TWC\I2JrPipeline); only
 *                             built together with I2J_BUILD_JR (no HD build of
 *                             6.15.1 is known).  Without it the sources are
 *                             6.14.1 10/16/2015.  Every 6.15.1 change is an
 *                             "#if I2J_V615" block that names its evidence
 *                             (docs/V615.md).  INFERRED: the macro name; the
 *                             original tree simply was a later revision.
 */
#ifndef I2J_BUILD_CONFIG_H
#define I2J_BUILD_CONFIG_H

#ifdef I2J_BUILD_JR
#  ifndef I2J_HAVE_MSDK
#    define I2J_HAVE_MSDK 1
#  endif
#  ifndef I2J_HAVE_PERFCOUNTERS
#    define I2J_HAVE_PERFCOUNTERS 1
#  endif
#  ifndef I2J_HAVE_VISTA_API
#    define I2J_HAVE_VISTA_API 1
#  endif
#endif

#ifndef I2J_V615
#  define I2J_V615 0
#endif

/* version string and the one-line release note printed after it (main,
 * DisplaySummary, TelnetConnectStatus, ConsoleCommand "ver") */
#if I2J_V615
#  define I2J_VERSION_STRING "6.15.1 08/31/2018"
#  define I2J_VERSION_NOTE   "Fixed mpegtspacketizer bug (for COX backbone transport stream)"
#else
#  define I2J_VERSION_STRING "6.14.1 10/16/2015"
#  define I2J_VERSION_NOTE   "MPTS Changes to tee EM Audio and DPI outputs to unique PIDS when in hd+sd mode (no longer sharing PIDs) if configured"
#endif

/* __DATE__/__TIME__ banner: the original line was
 *   "Built " __DATE__ " " __TIME__ "\n"
 * (INFERRED; the two builds differ only in the time).  Define
 * I2J_REPRODUCE_BANNER to print the original build's string instead of the
 * compile time of the reconstruction. */
#ifdef I2J_REPRODUCE_BANNER
#  if I2J_V615
#    define I2J_BUILT_STRING "Built Feb 22 2019 16:05:13\n"
#  elif defined(I2J_BUILD_JR)
#    define I2J_BUILT_STRING "Built Oct 16 2015 12:00:59\n"
#  else
#    define I2J_BUILT_STRING "Built Oct 16 2015 12:00:20\n"
#  endif
#else
#  define I2J_BUILT_STRING "Built " __DATE__ " " __TIME__ "\n"
#endif

#endif /* I2J_BUILD_CONFIG_H */
