#ifndef I2J_RECON_TWCLOG_H
#define I2J_RECON_TWCLOG_H

/* ===========================================================================
 * TwcLog.h -- reconstructed interface of ../I2jGstLib/TwcLog.c
 *
 * Logging subsystem: GStreamer debug hook, glib print/printerr handlers, stdio
 * pipe redirection and a rotating log file.  Types and the TwcLogOpt enum are
 * the DWARF originals (../I2jGstLib/TwcLog.h:13/32/57; the header itself was
 * not recovered; +off = DWARF member offset).
 * ===========================================================================*/

#include <stdio.h>
#include <glib.h>
#include <gst/gst.h>
/* TwcLocalMutex: no "TwcLocalMutex.h" existed.  The DWARF line table of the
 * TwcLog.c CU lists ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h, and the type's
 * decl_file is TwcShmIpc.h:95 (size 32: CRITICAL_SECTION + owner/boost
 * fields), so the original header included TwcShmIpc.h. */
#include "TwcShmIpc.h"

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
FILE * TwcLogStdIo_Start(TwcLogStdIo * self, TwcLog * log, FILE * file_to_hook, GPrintFunc print_func);  /* ../I2jGstLib/TwcLog.c:147 ea=0x417c44 */
DWORD WINAPI TwcLogStdIo_Thread(LPVOID lpParam);  /* ../I2jGstLib/TwcLog.c:98 ea=0x416384 */
int TwcLog_CloseFile(TwcLog * self, FILE * nextFile);  /* ../I2jGstLib/TwcLog.c:321 */
void TwcLog_Config(TwcLog * self, char * filePrefix, guint opts, gint rotationsPerDay);  /* ../I2jGstLib/TwcLog.c:210 ea=0x417d80 */
void TwcLog_End(TwcLog * self);  /* ../I2jGstLib/TwcLog.c:303 ea=0x417f90 */
void TwcLog_FilterByThread(int threadId);  /* ../I2jGstLib/TwcLog.c:236 ea=0x417dcc */
int TwcLog_GetFileAgeInMins(const char * fn);  /* ../I2jGstLib/TwcLog.c:348 */
void TwcLog_GstHook(GstDebugCategory * category, GstDebugLevel level, const gchar * file, const gchar * function, gint line, GObject * object, GstDebugMessage * message, gpointer user_data);  /* ../I2jGstLib/TwcLog.c:789 ea=0x416c4c */
void TwcLog_HookStdXxx(TwcLog * self, gboolean connected);  /* ../I2jGstLib/TwcLog.c:711 */
void TwcLog_Init(TwcLog * self);  /* ../I2jGstLib/TwcLog.c:200 ea=0x417d54 */
void TwcLog_PrintErrFunc(const gchar * string);  /* ../I2jGstLib/TwcLog.c:674 ea=0x417884 */
void TwcLog_PrintfFunc(const gchar * string);  /* ../I2jGstLib/TwcLog.c:637 ea=0x417a64 */
void TwcLog_SetExtLogger(TwcLog * self, int (*extLogger)(guint8 *, const char *, ...), guint8 * extLoggerPtr);  /* ../I2jGstLib/TwcLog.c:292 ea=0x417f7c */
void TwcLog_SetGstClock(TwcLog * self, GstClock * plClock);  /* ../I2jGstLib/TwcLog.c:224 ea=0x417da8 */
void TwcLog_Start(TwcLog * self);  /* ../I2jGstLib/TwcLog.c:247 ea=0x417de8 */
char * TwcLog_TimeStamp(TwcLog * self, char * p, long long int time);  /* ../I2jGstLib/TwcLog.c:578 */
DWORD WINAPI TwcLog_TimerThread(LPVOID lpParam);  /* ../I2jGstLib/TwcLog.c:543 ea=0x416928 */
void TwcLog_TimerThreadStart(TwcLog * self);  /* ../I2jGstLib/TwcLog.c:523 */
char * TwcLog_Tod(TwcLog * self, char * p, SYSTEMTIME * tod);  /* ../I2jGstLib/TwcLog.c:592 */

/* gst_debug_print_object (:935), gst_info_structure_to_string (:926),
 * structure_to_pretty_string (:898, regparm => static) and
 * TwcLog_CheckFileRotate (:475) are file-static in TwcLog.c, as are
 * TwcLog_OpenFile (regparm call ABI), TwcLog_PrintOne and TwcLog_Format
 * (compiled as .isra clones, which GCC only makes of local functions). */

#endif /* I2J_RECON_TWCLOG_H */
