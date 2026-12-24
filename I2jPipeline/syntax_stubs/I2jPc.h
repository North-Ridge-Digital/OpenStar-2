/* I2jPc.h -- SYNTAX SHIM ONLY (see syntax_stubs policy in CMakeLists.txt CMAKE-G6).
 * The real header is generated at build time by the Windows SDK tool ctrpp from
 * resources/i2jPc.man (-prefix I2jPc).  This shim declares the symbols the Jr
 * build of src/I2jPcMgr.c uses, with the names and I2jPc.h decl lines from the
 * Jr DWARF (.ida/jr/dwarf_globals.json); no values. */
#ifndef I2JPC_SYNTAX_SHIM_H
#define I2JPC_SYNTAX_SHIM_H
#include <windows.h>
#include <perflib.h>

extern const GUID I2jPcTwcPipelineProvider_SymGuid;  /* I2jPc.h:21 */
extern const GUID I2jPcApp_symGuid;  /* I2jPc.h:23 */
extern const GUID I2jPcRpc_symGuid;  /* I2jPc.h:25 */
extern const GUID I2jPcTsIn_symGuid;  /* I2jPc.h:27 */
extern const GUID I2jPcDataStream_symGuid;  /* I2jPc.h:29 */
extern const GUID I2jPcPcr_symGuid;  /* I2jPc.h:31 */
extern const GUID I2jPcVitc_symGuid;  /* I2jPc.h:33 */
extern const GUID I2jPcVidDec_symGuid;  /* I2jPc.h:35 */
extern const GUID I2jPcAudDec_symGuid;  /* I2jPc.h:37 */
extern const GUID I2jPcViz_symGuid;  /* I2jPc.h:39 */
extern const GUID I2jPcVideoMixer_symGuid;  /* I2jPc.h:41 */
extern const GUID I2jPcCirrusOut_symGuid;  /* I2jPc.h:43 */
extern const GUID I2jPcCirrusBoard_symGuid;  /* I2jPc.h:45 */
extern const GUID I2jPcVidEnc_symGuid;  /* I2jPc.h:47 */
extern const GUID I2jPcAudEnc_symGuid;  /* I2jPc.h:49 */
extern const GUID I2jPcTsMux_symGuid;  /* I2jPc.h:51 */
extern const GUID I2jPcTsOut_symGuid;  /* I2jPc.h:53 */
extern HANDLE I2jPcTwcPipelineProvider_Sym;  /* I2jPc.h:56 */
extern struct I2jPcApp_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcApp_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:65 */
extern struct I2jPcRpc_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcRpc_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:78 */
extern struct I2jPcTsIn_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcTsIn_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:89 */
extern struct I2jPcDataStream_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcDataStream_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:100 */
extern struct I2jPcPcr_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcPcr_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:112 */
extern struct I2jPcVitc_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcVitc_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:126 */
extern struct I2jPcVidDec_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcVidDec_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:137 */
extern struct I2jPcAudDec_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcAudDec_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:145 */
extern struct I2jPcViz_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcViz_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:154 */
extern struct I2jPcVideoMixer_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcVideoMixer_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:165 */
extern struct I2jPcCirrusOut_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcCirrusOut_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:180 */
extern struct I2jPcCirrusBoard_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcCirrusBoard_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:207 */
extern struct I2jPcVidEnc_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcVidEnc_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:230 */
extern struct I2jPcAudEnc_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcAudEnc_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:240 */
extern struct I2jPcTsMux_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcTsMux_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:258 */
extern struct I2jPcTsOut_symInfo_s { PERF_COUNTERSET_INFO CounterSet; } I2jPcTsOut_symInfo;  /* real type: counter-set info + PERF_COUNTER_INFO[] */  /* I2jPc.h:275 */

#endif
