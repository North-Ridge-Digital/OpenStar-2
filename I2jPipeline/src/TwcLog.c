/* ===========================================================================
 * TwcLog.c -- logging subsystem (GStreamer debug hook + stdout/err + files)
 *
 * Purpose in the pipeline
 * -----------------------
 * Central logger for the appliance: installs a GStreamer debug log function
 * (TwcLog_GstHook via gst_debug_add_log_function), redirects glib's print /
 * printerr handlers (TwcLog_PrintfFunc / TwcLog_PrintErrFunc) and optionally
 * the raw stdout/stderr FILE streams through a pipe + reader thread
 * (TwcLogStdIo_Start/Thread), all funnelling into TwcLog_PrintOne with
 * optional wall-clock or stream-time prefixes.  Output goes to the console
 * and/or a rotating log file (TwcLog_OpenFile: "<prefix>YYYY_MM_DD_hhmm_ss
 * .txt" when rotationsPerDay <= 0, else "<prefix>-<dayofweek>-<n>-of-<r>.log"
 * reopened with "w" once its slot passes).
 *
 * Key data structures
 * -------------------
 * - TwcLog (../I2jGstLib/TwcLog.h:57, size 176): filePrefix/opts/
 *   rotationsPerDay, the pipeline GstClock (plClock) + baseTime for stream
 *   time, the log FILE* + rotation anchors (fileDay/fileMOD), stopped flag,
 *   rotation mutex, optional external logger (extLogger/extLoggerPtr), the
 *   rotation timer thread, stdout_file/stderr_file (defaults __iob[1]/[2]),
 *   the two TwcLogStdIo redirectors and numFileLogs.
 * - TwcLogStdIo (:13, size 32): pipe pair + dup'ed original fd/FILE + reader
 *   thread + the GPrintFunc to feed lines to.
 *
 * opts bit contract (TwcLogOpt, ../I2jGstLib/TwcLog.h:32) -- the low 12 bits
 * (TwcLogDest_Console = 0xFFF) configure the console, bits 12..23
 * (TwcLogDest_File = 0xFF0000) the same options for the file (code shifts
 * opts >> 12 per destination):
 *   TwcLogOpt_Gst      = 0x0001  GStreamer debug lines
 *   TwcLogOpt_Stderr   = 0x0002  g_printerr lines
 *   TwcLogOpt_Stdout   = 0x0004  g_print lines
 *   TwcLogOpt_TodTime  = 0x0010  "HH:MM:SS.mmm " wall-clock prefix
 *   TwcLogOpt_GstTime  = 0x0020  "HH:MM:SS.mmm " stream-time prefix
 *   TwcLogOpt_Detail   = 0x0040  "  file :func:line" suffix
 *   TwcLogOpt_Object   = 0x0080  pretty-printed object dump
 *   TwcLogOpt_Flush    = 0x0100  fflush after each line (file: bit 0x100000)
 *   TwcLogOpt_Rotate   = 0x1000000   (rotation; driven by rotationsPerDay)
 *   TwcLogOpt_GstDefault = 0x2000000 keep GStreamer's default log function
 *
 * GStreamer hooks: gst_debug_add_log_function(TwcLog_GstHook) (and
 * gst_debug_remove_log_function for the default one); the hook formats
 * GstCaps/GstStructure/GstTagList/GstBuffer/GstPad/GstObject/GstMessage/
 * GstQuery/GstEvent objects via structure_to_pretty_string and friends.
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcLog.c   Funcs: 17 @ 0x004162e4 .. 0x00417ffd
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/

#include "I2jBuildConfig.h"
#include "TwcLog.h"
#include <windows.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <glib.h>
#include <gst/gst.h>
#include "TwcSys.h"
#include "TwcShmIpc.h"   /* TwcLocalMutex (TwcShmIpc.h:95); CU line table */

/* File-scope statics (IDA data symbols). */
static TwcLog *twcLog;                 /* the one global logger */
static DWORD filterThreadId;           /* TwcLog_FilterByThread target */
static GPrintFunc old_print_46210;     /* saved glib print handler */
static GPrintFunc old_printerr_46211;  /* saved glib printerr handler */

/* structure_to_pretty_string @ 0x4162e4   [0x004162e4 .. 0x00416381]
 *   orig ../I2jGstLib/TwcLog.c:898   DWARF .debug_info+0x65d9e
 *   gst_structure_to_string plus a compaction pass: any '(buffer)' hex dump
 *     longer than 100 chars is shortened to '...' + its last 4 chars (in
 *     place, via memmove).
 *   ABI (asm): register args structure_to_pretty_string in %eax, s in %eax
 */
static gchar *structure_to_pretty_string(const GstStructure *s)
{
  gchar *v1;
  gchar *v2;
  const char *Str;
  char *v4;
  char *v5;
  char v6;
  unsigned int v7;
  char v8;
  const char *v9;
  size_t Size;

  v1 = gst_structure_to_string(s);
  v2 = v1;
  if ( v1 != 0 )
  {
    Str = (const char *)v1;
    while ( 1 )
    {
      v4 = strstr(Str, "(buffer)");
      v5 = v4;
      if ( v4 == NULL )
        break;
      Str = v4 + 8;
      v6 = v4[8];
      if ( v6 != 0 && v6 != 59 && v6 != 32 )
      {
        v7 = 0;
        do
          v8 = v5[++v7 + 8];
        while ( v8 != 0 && v8 != 59 && v8 != 32 );
        if ( v7 > 0x64 )   /* hex dump longer than 100 chars: compact it */
        {
          *((guint16 *)v5 + 51) = 11822;
          *((guint32 *)v5 + 26) = *(guint32 *)&Str[v7 - 4];
          v9 = &Str[v7];
          Size = strlen(&Str[v7]) + 1;
          Str = v5 + 108;
          memmove(v5 + 108, v9, Size);
        }
      }
    }
  }
  return (gchar *)v2;
}

/* TwcLogStdIo_Thread @ 0x416384   [0x00416384 .. 0x0041643f]
 *   orig ../I2jGstLib/TwcLog.c:98   DWARF .debug_info+0x65e74
 *   Pipe reader thread for a redirected stdio stream: read chunks from the
 *     pipe and push NUL-terminated lines to the saved GPrintFunc until the
 *     logger stops.
 */
DWORD WINAPI TwcLogStdIo_Thread(LPVOID lpParam)
{
  int v1;
  int v2;
  char buf;
  guint8 DstBuf[1052];

  v1 = *(guint32 *)lpParam;
  TwcSys_RegisterThread("LoggerSio", *((guint32 *)lpParam + 7));
  Sleep(0x3E8u);
  while ( *(guint32 *)(v1 + 32) == 0 )
  {
    while ( 1 )
    {
      v2 = _read(*((guint32 *)lpParam + 2), &buf, 0x400u);
      if ( v2 == 1 )
      {
        Sleep(0xAu);
        v2 = _read(*((guint32 *)lpParam + 2), DstBuf, 0x401u) + 1;
      }
      if ( v2 <= 0 )
        break;
      DstBuf[v2 - 1] = 0;
      (*((void (__cdecl **)(char *))lpParam + 1))(&buf);
      if ( *(guint32 *)(v1 + 32) != 0 )
        return 0;
    }
    Sleep(0x64u);
  }
  return 0;
}

/* TwcLog_OpenFile @ 0x416440   [0x00416440 .. 0x00416722]   (jr: 0x416454 .. 0x416792)
 *   orig ../I2jGstLib/TwcLog.c:382   DWARF .debug_info+0x66030
 *   Build difference (I2J_HAVE_VISTA_API): the Jr build prints the real UTC
 *     offset from GetDynamicTimeZoneInformation (Vista+); the HD build prints
 *     the literal 99.  The Jr CU declares the type itself because the MinGW 4.7
 *     headers lack it: struct _TIME_DYNAMIC_ZONE_INFORMATION at TwcLog.c:25,
 *     typedefs DYNAMIC_TIME_ZONE_INFORMATION / PDYNAMIC_... at :35, prototype
 *     DWORD GetDynamicTimeZoneInformation(PDYNAMIC_TIME_ZONE_INFORMATION) at :40
 *     (DWARF .ida/jr).  Current <windows.h> provides all three.
 *   Open (or rotate) the log file: timestamped name when rotationsPerDay <=
 *     0, slot name '-<dow>-<n>-of-<r>.log' otherwise (reopened 'w' when the
 *     previous slot is older than its period, else appended); prints a startup
 *     banner and remembers fileDay/fileMOD.
 *   ABI (asm): register args TwcLog_OpenFile in %eax, self in %eax
 */
static int TwcLog_OpenFile(TwcLog *self)
{
  gint rotationsPerDay;
  TwcGstThreadInfo *v3;
  CHAR *v4;
  HANDLE FileA;
  const char *v6;
  FILE *v7;
  FILE *file;
  int per;
  FILETIME CreationTime;
  FILETIME LastAccessTime;
  FILETIME LastWriteTime;
  FILETIME SystemTimeAsFileTime;
  SYSTEMTIME tod;
#ifdef I2J_HAVE_VISTA_API
  LONG bias2;                          /* StandardBias or DaylightBias */
  DYNAMIC_TIME_ZONE_INFORMATION tzi;
#endif

  rotationsPerDay = self->rotationsPerDay;
  if ( self->filePrefix == NULL )
    return -1;
  GetLocalTime(&tod);
  if ( rotationsPerDay <= 0 )
  {
    v3 = (TwcGstThreadInfo *)g_strdup_printf(
                               "%04d_%02d_%02d_%02d%02d_%02d.txt",
                               tod.wYear,
                               tod.wMonth,
                               tod.wDay,
                               tod.wHour,
                               tod.wMinute,
                               tod.wSecond);
    v4 = (CHAR *)g_strconcat(self->filePrefix, v3, NULL);
    v6 = "a";
  }
  else
  {
    per = 1440 / rotationsPerDay;
    v3 = (TwcGstThreadInfo *)g_strdup_printf(
                               "-%d-%d-of-%d.log",
                               tod.wDayOfWeek,
                               (tod.wMinute + 60 * tod.wHour) / (1440 / rotationsPerDay),
                               rotationsPerDay);
    v4 = (CHAR *)g_strconcat(self->filePrefix, v3, NULL);
    FileA = CreateFileA(v4, 0x80000000, 1u, NULL, 3u, 0, NULL);
    if ( FileA != (HANDLE)-1 )
    {
      if ( GetFileTime(FileA, &CreationTime, &LastAccessTime, &LastWriteTime) != 0 )
      {
        CloseHandle(FileA);
        GetSystemTimeAsFileTime(&SystemTimeAsFileTime);
        if ( per < (int)((*(guint64 *)&SystemTimeAsFileTime - *(guint64 *)&LastWriteTime) / 600000000LL) )
        {
          v6 = "w";
          goto LABEL_7;
        }
      }
      else
      {
        CloseHandle(FileA);
      }
    }
    v6 = "a";
  }
LABEL_7:
  v7 = fopen(v4, v6);
  if ( v7 != NULL )
  {
    file = self->file;
    self->file = v7;
    if ( file != NULL )
      fclose(file);
#ifdef I2J_HAVE_VISTA_API
    /* jr: TIME_ZONE_ID_STANDARD (1) -> StandardBias, otherwise DaylightBias */
    if ( GetDynamicTimeZoneInformation(&tzi) == 1 )
      bias2 = tzi.StandardBias;
    else
      bias2 = tzi.DaylightBias;
    fprintf(
      v7,
      "TwcLog: Started at: %02d/%02d/%4d %02d:%02d:%02d (UTC%d)\n",
      tod.wMonth,
      tod.wDay,
      tod.wYear,
      tod.wHour,
      tod.wMinute,
      tod.wSecond,
      (tzi.Bias + bias2) / -60);
#else
    fprintf(
      v7,
      "TwcLog: Started at: %02d/%02d/%4d %02d:%02d:%02d (UTC%d)\n",
      tod.wMonth,
      tod.wDay,
      tod.wYear,
      tod.wHour,
      tod.wMinute,
      tod.wSecond,
      99);   /* hd: the UTC-offset argument is the literal 99 (the Jr build
              * computes it, see above; INFERRED: placeholder in the #else) */
#endif
    self->fileDay = tod.wDay;
    self->fileMOD = tod.wMinute + 60 * tod.wHour;
    g_free((TwcGstThreadInfo *)v4);
    g_free(v3);
    return 0;
  }
  else
  {
    fprintf(self->stderr_file, "TwcLog: can't open %s\n", v4);
    g_free((TwcGstThreadInfo *)v4);
    g_free(v3);
    return -2;
  }
}

/* TwcLog_PrintOne @ 0x416724   [0x00416724 .. 0x00416927]
 *   orig ../I2jGstLib/TwcLog.c:602   DWARF .debug_info+0x663e4
 *   Print one preformatted line to a FILE with optional prefixes: wall-clock
 *     (TwcLogOpt_TodTime) and/or stream-time (TwcLogOpt_GstTime) stamps and a
 *     '> ' marker; fflush when TwcLogOpt_Flush; strings of 5 chars or less go
 *     out bare.
 */
/* Compiled as the clone _TwcLog_PrintOne.isra.7 (GCC IPA-SRA dropped the
 * unused self and narrowed opts); the source signature is the DWARF one
 * (TwcLog.h prototype, TwcLog.c:602). */
static void TwcLog_PrintOne(FILE *file, guint opts, const char *string, int len, gint64 gstTime, SYSTEMTIME *tod, TwcLog *self)
{
  char buf[108];
  char *p;

  if ( file == NULL )
    return;
  buf[0] = 0;
  if ( len > 5 )               /* tiny strings go out without any prefix */
  {
    p = buf;
    if ( (opts & TwcLogOpt_TodTime) != 0 )   /* 0x10: wall-clock prefix */
      p += sprintf(p, "%02u:%02u:%02u.%03u ", tod->wHour, tod->wMinute, tod->wSecond, tod->wMilliseconds);
    if ( (opts & TwcLogOpt_GstTime) != 0 )   /* 0x20: stream-time prefix */
      p += sprintf(
             p,
             "%02u:%02u:%02u.%03u ",
             (unsigned int)(gstTime / 3600000000000LL),
             (unsigned int)(gstTime / 60000000000LL % 60),
             (unsigned int)(gstTime / 1000000000 % 60),
             (unsigned int)(gstTime % 1000000000 / 1000000));
    if ( p != buf )
      strcpy(p, "> ");
  }
  fprintf(file, "%s%s", buf, string);
  if ( (opts & 0x100) != 0 )   /* TwcLogOpt_Flush */
    fflush(file);
}

/* TwcLog_TimerThread @ 0x416928   [0x00416928 .. 0x00416a70]
 *   orig ../I2jGstLib/TwcLog.c:543   DWARF .debug_info+0x6653e
 *   Win32 housekeeping thread: once a second check the rotation deadline
 *     (day change, or slot change when rotationsPerDay > 1) and reopen the
 *     file under the mutex; fflush the file every 10 ticks unless the file
 *     TwcLogOpt_Flush bit is set.
 */
DWORD WINAPI TwcLog_TimerThread(LPVOID lpParam)
{
  int v1;
  BOOL v2;
  BOOL v3;
  int v4;
  SYSTEMTIME tod;

  TwcSys_RegisterThread("Logger", *((guint32 *)lpParam + 23));   /* timerThreadID */
  while ( 1 )
  {
    Sleep(0x3E8u);
    if ( *((guint32 *)lpParam + 8) != 0 )   /* stopped */
      break;
    GetLocalTime(&tod);
    v1 = *((guint32 *)lpParam + 2);
    if ( v1 <= 1 )
      v2 = tod.wDay != *((guint32 *)lpParam + 5);
    else
      v2 = *((guint32 *)lpParam + 6) / (1440 / v1) != (tod.wMinute + 60 * tod.wHour) / (1440 / v1);
    if ( v2 != 0 )
    {
      TwcLocalMutex_Lock((TwcLocalMutex *)((char *)lpParam + 36));
      if ( v1 <= 1 )
        v3 = tod.wDay != *((guint32 *)lpParam + 5);
      else
        v3 = *((guint32 *)lpParam + 6) / (1440 / v1) != (tod.wMinute + 60 * tod.wHour) / (1440 / v1);
      if ( v3 != 0 )
        TwcLog_OpenFile((TwcLog *)lpParam);
      TwcLocalMutex_Unlock((TwcLocalMutex *)((char *)lpParam + 36));
    }
    /* byte offset 6 is opts bits 16..23: & 0x10 = the file TwcLogOpt_Flush
     * bit (opts >> 12), NOT the fileMOD dword at the same offset (+24). */
    if ( (*((guint8 *)lpParam + 6) & 0x10) == 0 )
    {
      v4 = *((guint32 *)lpParam + 7) + 1;   /* secsSinceFlush */
      *((guint32 *)lpParam + 7) = v4;
      if ( v4 > 9 )
      {
        if ( *((guint32 *)lpParam + 4) != 0 )
          fflush(*((FILE **)lpParam + 4));
        *((guint32 *)lpParam + 7) = 0;
      }
    }
  }
  return 0;
}

/* TwcLog_Format @ 0x416a70   [0x00416a70 .. 0x00416c4b]
 *   orig ../I2jGstLib/TwcLog.c:735   DWARF .debug_info+0x666c6
 *   Format one log line into a buffer: optional time prefixes, then '<level>
 *     <category> <message>' and, with TwcLogOpt_Detail, the '  <file>
 *     :<func>:<line>' suffix; returns the end pointer.
 */
/* Compiled as the clone _TwcLog_Format.isra.4 (unused object/self dropped,
 * level and category passed as one 64-bit pair); source signature = DWARF
 * (TwcLog.c:735). */
static char *TwcLog_Format(char *p, guint opts, gint64 gstTime, SYSTEMTIME *tod,
                    GstDebugCategory *category, GstDebugLevel level,
                    const gchar *file, const gchar *function, gint line,
                    GstDebugMessage *message, GObject *object, TwcLog *self)
{
  if ( (opts & TwcLogOpt_TodTime) != 0 )   /* 0x10 */
    p += sprintf(p, "%02u:%02u:%02u.%03u ", tod->wHour, tod->wMinute, tod->wSecond, tod->wMilliseconds);
  if ( (opts & TwcLogOpt_GstTime) != 0 )   /* 0x20 */
    p += sprintf(
           p,
           "%02u:%02u:%02u.%03u ",
           (unsigned int)(gstTime / 3600000000000LL),
           (unsigned int)(gstTime / 60000000000LL % 60),
           (unsigned int)(gstTime / 1000000000 % 60),
           (unsigned int)(gstTime % 1000000000 / 1000000));
  p += sprintf(p, "%d %-10s %s", level, gst_debug_category_get_name(category), gst_debug_message_get(message));
  if ( (opts & 0x40) != 0 )   /* TwcLogOpt_Detail */
    p += sprintf(p, "  %s :%s:%d", file, function, line);
  return p;
}

/* TwcLog_GstHook @ 0x416c4c   [0x00416c4c .. 0x00417882]
 *   orig ../I2jGstLib/TwcLog.c:789   DWARF .debug_info+0x66a1b
 *   GStreamer debug log function: threshold/stop/thread-filter gating,
 *     rotation check, per-object pretty printers
 *     (caps/structure/taglist/buffer with
 *     pts,dts,dur,size,offset/pad/message/query/event), then TwcLog_Format +
 *     write to the console and/or file destinations per opts (with optional
 *     external logger and flushes).
 */
/* gst_debug_print_object (TwcLog.c:935) and gst_info_structure_to_string
 * (:926): TWC copies of the static helpers of GStreamer's gstinfo.c, inlined
 * into TwcLog_GstHook (no out-of-line copy, no DWARF low_pc).  Type tests are
 * the GStreamer 1.0.7 macros the code compiles from (mini-object type word
 * compared with _gst_caps_type/_gst_structure_type/_gst_buffer_type/
 * _gst_event_type, gst_tag_list_get_type(), gst_message_get_type(),
 * gst_query_get_type(); G_TYPE_OBJECT == 80).  The buffer format is TWC's
 * own (pts/dts/duration with GST_TIME_ARGS, size, offset, offset_end). */
static gchar *gst_debug_print_object(gpointer ptr)
{
  GObject *object = (GObject *)ptr;

  if ( GST_IS_CAPS(ptr) )
    return gst_caps_to_string((const GstCaps *)ptr);
  if ( GST_IS_STRUCTURE(ptr) )
    return structure_to_pretty_string((const GstStructure *)ptr);   /* gst_info_structure_to_string */
  if ( GST_IS_TAG_LIST(ptr) )
    return gst_tag_list_to_string((const GstTagList *)ptr);
  if ( GST_IS_BUFFER(ptr) )
  {
    GstBuffer *buf = (GstBuffer *)ptr;
    return g_strdup_printf(
             "%p, pts %" GST_TIME_FORMAT ", dts %" GST_TIME_FORMAT ", dur %" GST_TIME_FORMAT
             ", size %u, offset %I64u, offset_end %I64u",
             buf,
             GST_TIME_ARGS(GST_BUFFER_PTS(buf)),
             GST_TIME_ARGS(GST_BUFFER_DTS(buf)),
             GST_TIME_ARGS(GST_BUFFER_DURATION(buf)),
             (guint)gst_buffer_get_size(buf),
             GST_BUFFER_OFFSET(buf),
             GST_BUFFER_OFFSET_END(buf));
  }
  if ( GST_IS_PAD(object) && GST_OBJECT_NAME(object) != NULL )
    return g_strdup_printf("<%s:%s>", GST_DEBUG_PAD_NAME(object));
  if ( GST_IS_OBJECT(object) && GST_OBJECT_NAME(object) != NULL )
    return g_strdup_printf("<%s>", GST_OBJECT_NAME(object));
  if ( G_IS_OBJECT(object) )
    return g_strdup_printf("<%s@%p>", G_OBJECT_TYPE_NAME(object), object);
  if ( GST_IS_MESSAGE(object) )
  {
    GstMessage *msg = (GstMessage *)object;
    const GstStructure *st = gst_message_get_structure(msg);
    gchar *s = (st != NULL) ? structure_to_pretty_string(st) : g_strdup("(NULL)");
    gchar *ret = g_strdup_printf("%s message from element '%s': %s",
                                 GST_MESSAGE_TYPE_NAME(msg),
                                 (msg->src != NULL) ? GST_OBJECT_NAME(msg->src) : "(NULL)",
                                 s);
    g_free(s);
    return ret;
  }
  if ( GST_IS_QUERY(object) )
  {
    GstQuery *query = (GstQuery *)object;
    const GstStructure *st = gst_query_get_structure(query);
    const gchar *query_type_name;

    if ( st != NULL )
      return structure_to_pretty_string(st);
    query_type_name = gst_query_type_get_name(GST_QUERY_TYPE(query));
    if ( query_type_name != NULL )
      return g_strdup_printf("%s query", query_type_name);
    return g_strdup_printf("query of unknown type %d", GST_QUERY_TYPE(query));
  }
  if ( GST_IS_EVENT(object) )
  {
    GstEvent *event = (GstEvent *)object;
    const GstStructure *st = gst_event_get_structure(event);
    gchar *s = (st != NULL) ? structure_to_pretty_string(st) : g_strdup("(NULL)");
    gchar *ret = g_strdup_printf("%s event at time %" GST_TIME_FORMAT ": %s",
                                 GST_EVENT_TYPE_NAME(event),
                                 GST_TIME_ARGS(event->timestamp),
                                 s);
    g_free(s);
    return ret;
  }
  return g_strdup_printf("%p", ptr);
}

/* TwcLog_CheckFileRotate (TwcLog.c:475): static, inlined at every call site
 * (TwcLog_GstHook, TwcLog_PrintErrFunc, TwcLog_PrintfFunc, TwcLog_TimerThread):
 * test, lock, re-test, reopen. */
static void TwcLog_CheckFileRotate(TwcLog *self, SYSTEMTIME *tod)
{
  int r = self->rotationsPerDay;
#define TWCLOG_ROTATE_DUE() \
  ( r <= 1 ? tod->wDay != self->fileDay \
           : self->fileMOD / (1440 / r) != (tod->wMinute + 60 * tod->wHour) / (1440 / r) )

  if ( TWCLOG_ROTATE_DUE() )
  {
    TwcLocalMutex_Lock(&self->mutex);
    if ( TWCLOG_ROTATE_DUE() )
      TwcLog_OpenFile(self);
    TwcLocalMutex_Unlock(&self->mutex);
  }
#undef TWCLOG_ROTATE_DUE
}

void TwcLog_GstHook(
        GstDebugCategory *category,
        GstDebugLevel level,
        const gchar *file,
        const gchar *function,
        gint line,
        GObject *object,
        GstDebugMessage *message,
        gpointer user_data)
{
  TwcLog *self = (TwcLog *)user_data;
  guint opts;
  gint64 gstTime;
  SYSTEMTIME tod;
  gchar *obj;
  char buf[2076];

  if ( level > gst_debug_category_get_threshold(category) )
    return;
  opts = self->opts;
  if ( self->stopped || (filterThreadId != 0 && GetCurrentThreadId() != filterThreadId) )
    return;
  if ( self->plClock != NULL )
    gstTime = gst_clock_get_time(self->plClock);
  else
    gstTime = gst_util_get_timestamp() - self->baseTime;
  GetLocalTime(&tod);
  TwcLog_CheckFileRotate(self, &tod);

  obj = NULL;
  if ( object != NULL && ((opts | (opts >> 12)) & TwcLogOpt_Object) != 0 )
    obj = gst_debug_print_object(object);

  if ( (opts & TwcLogOpt_Gst) != 0 )            /* console */
  {
    int (*extLogger)(guint8 *, const char *, ...) = self->extLogger;

    TwcLog_Format(buf, opts, gstTime, &tod, category, level, file, function, line, message, object, self);
    if ( obj != NULL && (opts & TwcLogOpt_Object) != 0 )
    {
      fprintf(self->stderr_file, "%s %s\n", buf, obj);
      if ( extLogger != NULL )
        extLogger(self->extLoggerPtr, "%s %s\n", buf, obj);
    }
    else
    {
      fprintf(self->stderr_file, "%s\n", buf);
      if ( extLogger != NULL )
        extLogger(self->extLoggerPtr, "%s\n", buf);
    }
    if ( (opts & TwcLogOpt_Flush) != 0 )
      fflush(self->stderr_file);
  }
  if ( ((opts >> 12) & TwcLogOpt_Gst) != 0 && self->file != NULL )   /* file */
  {
    TwcLog_Format(buf, opts >> 12, gstTime, &tod, category, level, file, function, line, message, object, self);
    if ( obj != NULL && ((opts >> 12) & TwcLogOpt_Object) != 0 )
      fprintf(self->file, "%s %s\n", buf, obj);
    else
      fprintf(self->file, "%s\n", buf);
    if ( ((opts >> 12) & TwcLogOpt_Flush) != 0 )
      fflush(self->file);
    g_atomic_int_inc(&self->numFileLogs);
  }
  if ( obj != NULL )
    g_free(obj);
}

/* TwcLog_PrintErrFunc @ 0x417884   [0x00417884 .. 0x00417a64]
 *   orig ../I2jGstLib/TwcLog.c:674   DWARF .debug_info+0x6733e
 *   g_printerr handler: rotation check, then TwcLog_PrintOne to stderr
 *     (console TwcLogOpt_Stderr) and to the log file (file TwcLogOpt_Stderr
 *     bits), counting numFileLogs.
 */
void __cdecl TwcLog_PrintErrFunc(const gchar *string)
{
  TwcLog *v1;
  signed int opts;
  int rotationsPerDay;
  BOOL v4;
  BOOL v5;
  unsigned int len;
  gint64 gstTime;
  SYSTEMTIME tod;

  v1 = twcLog;
  opts = twcLog->opts;
  len = strlen(string);
  if ( twcLog->stopped == 0 )
  {
    if ( twcLog->plClock != NULL )
      gstTime = gst_clock_get_time(twcLog->plClock);
    else
      gstTime = gst_util_get_timestamp() - v1->baseTime;
    GetLocalTime(&tod);
    rotationsPerDay = v1->rotationsPerDay;
    if ( rotationsPerDay <= 1 )
      v4 = tod.wDay != v1->fileDay;
    else
      v4 = v1->fileMOD / (1440 / rotationsPerDay) != (tod.wMinute + 60 * tod.wHour) / (1440 / rotationsPerDay);
    if ( v4 != 0 )
    {
      TwcLocalMutex_Lock(&v1->mutex);
      if ( rotationsPerDay <= 1 )
        v5 = tod.wDay != v1->fileDay;
      else
        v5 = v1->fileMOD / (1440 / rotationsPerDay) != (tod.wMinute + 60 * tod.wHour) / (1440 / rotationsPerDay);
      if ( v5 != 0 )
        TwcLog_OpenFile(v1);
      TwcLocalMutex_Unlock(&v1->mutex);
    }
    if ( (opts & 2) != 0 )
      TwcLog_PrintOne(v1->stderr_file, opts, string, len, gstTime, &tod, v1);
    if ( ((opts >> 12) & 2) != 0 )
    {
      TwcLog_PrintOne(v1->file, opts >> 12, string, len, gstTime, &tod, v1);
      g_atomic_int_inc(&v1->numFileLogs);
    }
  }
}

/* TwcLog_PrintfFunc @ 0x417a64   [0x00417a64 .. 0x00417c44]
 *   orig ../I2jGstLib/TwcLog.c:637   DWARF .debug_info+0x67549
 *   g_print handler: as TwcLog_PrintErrFunc but for stdout (TwcLogOpt_Stdout
 *     bits).
 */
void __cdecl TwcLog_PrintfFunc(const gchar *string)
{
  TwcLog *v1;
  signed int opts;
  int rotationsPerDay;
  BOOL v4;
  BOOL v5;
  unsigned int len;
  gint64 gstTime;
  SYSTEMTIME tod;

  v1 = twcLog;
  opts = twcLog->opts;
  len = strlen(string);
  if ( twcLog->stopped == 0 )
  {
    if ( twcLog->plClock != NULL )
      gstTime = gst_clock_get_time(twcLog->plClock);
    else
      gstTime = gst_util_get_timestamp() - v1->baseTime;
    GetLocalTime(&tod);
    rotationsPerDay = v1->rotationsPerDay;
    if ( rotationsPerDay <= 1 )
      v4 = tod.wDay != v1->fileDay;
    else
      v4 = v1->fileMOD / (1440 / rotationsPerDay) != (tod.wMinute + 60 * tod.wHour) / (1440 / rotationsPerDay);
    if ( v4 != 0 )
    {
      TwcLocalMutex_Lock(&v1->mutex);
      if ( rotationsPerDay <= 1 )
        v5 = tod.wDay != v1->fileDay;
      else
        v5 = v1->fileMOD / (1440 / rotationsPerDay) != (tod.wMinute + 60 * tod.wHour) / (1440 / rotationsPerDay);
      if ( v5 != 0 )
        TwcLog_OpenFile(v1);
      TwcLocalMutex_Unlock(&v1->mutex);
    }
    if ( (opts & 4) != 0 )
      TwcLog_PrintOne(v1->stdout_file, opts, string, len, gstTime, &tod, v1);
    if ( ((opts >> 12) & 4) != 0 )
    {
      TwcLog_PrintOne(v1->file, opts >> 12, string, len, gstTime, &tod, v1);
      g_atomic_int_inc(&v1->numFileLogs);
    }
  }
}

/* TwcLogStdIo_Start @ 0x417c44   [0x00417c44 .. 0x00417d52]
 *   orig ../I2jGstLib/TwcLog.c:147   DWARF .debug_info+0x67752
 *   Redirect a stdio FILE through a CRT pipe: save the fd (dup + fdopen),
 *     dup2 the pipe write end onto it and spawn TwcLogStdIo_Thread; returns
 *     the replacement (original) FILE for continued logging.
 */
FILE *__cdecl TwcLogStdIo_Start(TwcLogStdIo *self, TwcLog *log, FILE *file_to_hook, GPrintFunc print_func)
{
  int v4;
  HANDLE Thread;

  self->log = log;
  self->print_func = print_func;
  if ( _pipe(self->pipe_fds, 0x400u, 0x4000) != 0 )
  {
    puts("TwcLog:  Can't create pipe");
    return file_to_hook;
  }
  else
  {
    v4 = _dup(file_to_hook->_file);
    self->orig_fd = v4;
    self->orig_file = fdopen(v4, "w+");
    if ( _dup2(self->pipe_fds[1], file_to_hook->_file) != 0 )
    {
      puts("TwcLog:  Can't redirect pipe");
      return file_to_hook;
    }
    else
    {
      setvbuf(file_to_hook, NULL, 4, 0);
      Thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)TwcLogStdIo_Thread, self, 0, &self->threadID);
      self->threadHandle = Thread;
      if ( Thread == NULL )
        g_printerr("TwcLog: Can't create sio thread\n");
      return self->orig_file;
    }
  }
}

/* TwcLog_Init @ 0x417d54   [0x00417d54 .. 0x00417d7f]
 *   orig ../I2jGstLib/TwcLog.c:200   DWARF .debug_info+0x678bb
 *   Zero-init the logger, init its rotation mutex and publish the global
 *     twcLog pointer.
 */
void __cdecl TwcLog_Init(TwcLog *self)
{
  memset(self, 0, sizeof(TwcLog));
  TwcLocalMutex_Init(&self->mutex);
  twcLog = self;
}

/* TwcLog_Config @ 0x417d80   [0x00417d80 .. 0x00417da8]
 *   orig ../I2jGstLib/TwcLog.c:210   DWARF .debug_info+0x678fd
 *   Set filePrefix/opts/rotationsPerDay; with no filePrefix the file
 *     destination bits are cleared (opts & 0xFF000FFF).
 */
void __cdecl TwcLog_Config(TwcLog *self, char *filePrefix, guint opts, gint rotationsPerDay)
{
  guint v4;

  v4 = opts;
  if ( filePrefix == NULL )
    v4 = opts & 0xFF000FFF;
  self->filePrefix = filePrefix;
  self->opts = v4;
  self->rotationsPerDay = rotationsPerDay;
}

/* TwcLog_SetGstClock @ 0x417da8   [0x00417da8 .. 0x00417dc9]
 *   orig ../I2jGstLib/TwcLog.c:224   DWARF .debug_info+0x6795b
 *   Adopt the pipeline's GstClock for stream-time prefixes (logs the
 *     switch).
 */
void __cdecl TwcLog_SetGstClock(TwcLog *self, GstClock *plClock)
{
  if ( self->plClock != plClock )
  {
    self->plClock = plClock;
    g_printerr("TwcLog:  Switching to Pipeline clock\n");
  }
}

/* TwcLog_FilterByThread @ 0x417dcc   [0x00417dcc .. 0x00417de5]
 *   orig ../I2jGstLib/TwcLog.c:236   DWARF .debug_info+0x679bb
 *   Restrict logging to one thread id (0 = the calling thread); used to
 *     quiet the log during controlled sections.
 */
void __cdecl TwcLog_FilterByThread(int threadId)
{
  DWORD CurrentThreadId;

  CurrentThreadId = threadId;
  if ( threadId == 0 )
    CurrentThreadId = GetCurrentThreadId();
  filterThreadId = CurrentThreadId;
}

/* TwcLog_Start @ 0x417de8   [0x00417de8 .. 0x00417f7c]
 *   orig ../I2jGstLib/TwcLog.c:247   DWARF .debug_info+0x67a34
 *   Wire everything up: base time + first log file, install/remove the
 *     GStreamer log function per TwcLogOpt_GstDefault, install the glib
 *     print/printerr handlers, optionally pipe-redirect stdout/stderr and
 *     spawn the rotation timer thread.
 */
void __cdecl TwcLog_Start(TwcLog *self)
{
  guint opts;
  int v2;
  guint v3;
  HANDLE Thread;

  opts = self->opts;
  self->baseTime = gst_util_get_timestamp();
  TwcLog_OpenFile(self);
  if ( (opts & 0x2000000) == 0 )
    gst_debug_remove_log_function(0);
  v2 = opts | (opts >> 12);
  if ( (opts & 1 | ((opts & 0x1000) != 0)) != 0 )
  {
    if ( (char *)TwcLog_GstHook == (char *)&gst_debug_log_default )
      gst_debug_add_log_function(0, self, 0);
    else
      gst_debug_add_log_function(TwcLog_GstHook, self, 0);
  }
  v3 = self->opts | ((int)self->opts >> 12);
  if ( (v3 & 4) != 0 )
  {
    old_print_46210 = g_set_print_handler(TwcLog_PrintfFunc);
    if ( (v3 & 2) == 0 )
      goto LABEL_8;
  }
  else if ( (v3 & 2) == 0 )
  {
    goto LABEL_8;
  }
  old_printerr_46211 = g_set_printerr_handler(TwcLog_PrintErrFunc);
LABEL_8:
  self->stdout_file = stdout;   /* MSVCRT _iob[1] */
  self->stderr_file = stderr;   /* MSVCRT _iob[2] */
  if ( (v2 & 4) != 0 )
    self->stdout_file = TwcLogStdIo_Start(&self->sio_out, self, stdout, TwcLog_PrintfFunc);
  if ( (v2 & 2) != 0 )
    self->stderr_file = TwcLogStdIo_Start(&self->sio_err, self, stderr, TwcLog_PrintErrFunc);
  Thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)TwcLog_TimerThread, self, 0, &self->timerThreadID);
  self->timerThreadHandle = Thread;
  if ( Thread == NULL )
    g_printerr("TwcLog: Can't create timer thread\n");
}

/* TwcLog_SetExtLogger @ 0x417f7c   [0x00417f7c .. 0x00417f8f]
 *   orig ../I2jGstLib/TwcLog.c:292   DWARF .debug_info+0x67c4b
 *   Register an external sink callback (+ opaque pointer) that receives
 *     every console line.
 */
void __cdecl TwcLog_SetExtLogger(TwcLog *self, int (*extLogger)(guint8 *, const char *, ...), guint8 *extLoggerPtr)
{
  self->extLogger = extLogger;
  self->extLoggerPtr = extLoggerPtr;
}

/* TwcLog_End @ 0x417f90   [0x00417f90 .. 0x00417ffd]
 *   orig ../I2jGstLib/TwcLog.c:303   DWARF .debug_info+0x67ca3
 *   Shut down: restore the glib handlers, set stopped, drain (500 ms + 200
 *     ms sleeps) and close the log file.
 */
void __cdecl TwcLog_End(TwcLog *self)
{
  FILE *file;

  Sleep(0x1F4u);
  if ( old_print_46210 != 0 )
    g_set_print_handler(old_print_46210);
  if ( old_printerr_46211 != 0 )
    g_set_print_handler(old_printerr_46211);
    /* ^ kept verbatim: restoring the *printerr* handler via
     * g_set_print_handler looks like a bug in the original (cf. the symmetric
     * g_set_printerr_handler call in TwcLog_Start). */
  self->stopped = 1;
  Sleep(0xC8u);
  file = self->file;
  if ( file != NULL )
  {
    self->file = NULL;
    fclose(file);
  }
}
