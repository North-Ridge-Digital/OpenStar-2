# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcLog.c  (GROUP 3)

FILE = "TwcLog.c"
CU = "../I2jGstLib/TwcLog.c"

SRC_HEADER = r"""/* ===========================================================================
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
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcLog.h"',
    "#include <windows.h>",
    "#include <io.h>",
    "#include <stdio.h>",
    "#include <string.h>",
    "#include <glib.h>",
    "#include <gst/gst.h>",
    '#include "TwcSys.h"',
    '#include "TwcLocalMutex.h"',
]

SRC_PRELUDE = r"""/* File-scope statics (IDA data symbols). */
static TwcLog *twcLog;                 /* the one global logger */
static DWORD filterThreadId;           /* TwcLog_FilterByThread target */
static GPrintFunc old_print_46210;     /* saved glib print handler */
static GPrintFunc old_printerr_46211;  /* saved glib printerr handler */"""

H_INTRO = r"""/* ===========================================================================
 * TwcLog.h -- reconstructed interface of ../I2jGstLib/TwcLog.c
 *
 * Logging subsystem: GStreamer debug hook, glib print/printerr handlers, stdio
 * pipe redirection and a rotating log file.  Types and the TwcLogOpt enum are
 * the DWARF originals (../I2jGstLib/TwcLog.h:13/32/57; the header itself was
 * not recovered; +off = DWARF member offset).
 * ===========================================================================*/"""

H_INCLUDES = [
    "#include <stdio.h>",
    "#include <glib.h>",
    "#include <gst/gst.h>",
    '#include "TwcLocalMutex.h"',
]

SUMMARIES = {
    "structure_to_pretty_string":
        "gst_structure_to_string plus a compaction pass: any '(buffer)' hex "
        "dump longer than 100 chars is shortened to '...' + its last 4 chars "
        "(in place, via memmove).",
    "TwcLogStdIo_Thread":
        "Pipe reader thread for a redirected stdio stream: read chunks from the "
        "pipe and push NUL-terminated lines to the saved GPrintFunc until the "
        "logger stops.",
    "TwcLog_OpenFile":
        "Open (or rotate) the log file: timestamped name when rotationsPerDay "
        "<= 0, slot name '-<dow>-<n>-of-<r>.log' otherwise (reopened 'w' when "
        "the previous slot is older than its period, else appended); prints a "
        "startup banner and remembers fileDay/fileMOD.",
    "TwcLog_PrintOne":
        "Print one preformatted line to a FILE with optional prefixes: "
        "wall-clock (TwcLogOpt_TodTime) and/or stream-time (TwcLogOpt_GstTime) "
        "stamps and a '> ' marker; fflush when TwcLogOpt_Flush; strings of "
        "5 chars or less go out bare.",
    "TwcLog_TimerThread":
        "Win32 housekeeping thread: once a second check the rotation deadline "
        "(day change, or slot change when rotationsPerDay > 1) and reopen the "
        "file under the mutex; fflush the file every 10 ticks unless the file "
        "TwcLogOpt_Flush bit is set.",
    "TwcLog_Format":
        "Format one log line into a buffer: optional time prefixes, then "
        "'<level> <category> <message>' and, with TwcLogOpt_Detail, the "
        "'  <file> :<func>:<line>' suffix; returns the end pointer.",
    "TwcLog_GstHook":
        "GStreamer debug log function: threshold/stop/thread-filter gating, "
        "rotation check, per-object pretty printers (caps/structure/taglist/"
        "buffer with pts,dts,dur,size,offset/pad/message/query/event), then "
        "TwcLog_Format + write to the console and/or file destinations per "
        "opts (with optional external logger and flushes).",
    "TwcLog_PrintErrFunc":
        "g_printerr handler: rotation check, then TwcLog_PrintOne to stderr "
        "(console TwcLogOpt_Stderr) and to the log file (file TwcLogOpt_Stderr "
        "bits), counting numFileLogs.",
    "TwcLog_PrintfFunc":
        "g_print handler: as TwcLog_PrintErrFunc but for stdout "
        "(TwcLogOpt_Stdout bits).",
    "TwcLogStdIo_Start":
        "Redirect a stdio FILE through a CRT pipe: save the fd (dup + fdopen), "
        "dup2 the pipe write end onto it and spawn TwcLogStdIo_Thread; returns "
        "the replacement (original) FILE for continued logging.",
    "TwcLog_Init":
        "Zero-init the logger, init its rotation mutex and publish the global "
        "twcLog pointer.",
    "TwcLog_Config":
        "Set filePrefix/opts/rotationsPerDay; with no filePrefix the file "
        "destination bits are cleared (opts & 0xFF000FFF).",
    "TwcLog_SetGstClock":
        "Adopt the pipeline's GstClock for stream-time prefixes (logs the "
        "switch).",
    "TwcLog_FilterByThread":
        "Restrict logging to one thread id (0 = the calling thread); used to "
        "quiet the log during controlled sections.",
    "TwcLog_Start":
        "Wire everything up: base time + first log file, install/remove the "
        "GStreamer log function per TwcLogOpt_GstDefault, install the glib "
        "print/printerr handlers, optionally pipe-redirect stdout/stderr and "
        "spawn the rotation timer thread.",
    "TwcLog_SetExtLogger":
        "Register an external sink callback (+ opaque pointer) that receives "
        "every console line.",
    "TwcLog_End":
        "Shut down: restore the glib handlers, set stopped, drain (500 ms + "
        "200 ms sleeps) and close the log file.",
}

EDITS = [
    # -- structure_to_pretty_string: explain the compaction --
    ("""        if ( v7 > 0x64 )
        {""",
     """        if ( v7 > 0x64 )   /* hex dump longer than 100 chars: compact it */
        {"""),

    # -- TwcLog_OpenFile: the literal 99 in the banner --
    ("""      tod.wSecond,
      99);""",
     """      tod.wSecond,
      99);   /* the UTC-offset argument is the literal 99 in the export
              * (INFERRED: placeholder left in the original) */"""),

    # -- TwcLog_PrintOne: rename the .isra-mangled parameters --
    (r"""void __usercall TwcLog_PrintOne(
        FILE *a1@<eax>,
        __int16 a2@<dx>,
        const char *a3@<ecx>,
        int self,
        __int64 file,
        SYSTEMTIME *string)
{
  const char *v7; // [esp+2Ch] [ebp-80h]
  const char *v8; // [esp+2Ch] [ebp-80h]
  char *p; // [esp+30h] [ebp-7Ch]
  char buf[108]; // [esp+40h] [ebp-6Ch] BYREF

  if ( a1 != nullptr )
  {
    buf[0] = 0;
    if ( self <= 5 )
    {
LABEL_7:
      fprintf(a1, "%s%s", buf, a3);
      if ( (a2 & 0x100) != 0 )
        fflush(a1);
      return;
    }
    if ( (a2 & 0x10) != 0 )
    {
      v7 = a3;
      p = &buf[sprintf(
                 buf,
                 "%02u:%02u:%02u.%03u ",
                 string->wHour,
                 string->wMinute,
                 string->wSecond,
                 string->wMilliseconds)];
      a3 = v7;
      if ( (a2 & 0x20) == 0 )
        goto LABEL_5;
    }
    else
    {
      p = buf;
      if ( (a2 & 0x20) == 0 )
        goto LABEL_5;
    }
    v8 = a3;
    p += sprintf(
           p,
           "%02u:%02u:%02u.%03u ",
           (unsigned int)(file / 3600000000000LL),
           (unsigned int)(file / 60000000000LL % 60),
           (unsigned int)(file / 1000000000 % 60),
           (unsigned int)(file % 1000000000 / 1000000));
    a3 = v8;
LABEL_5:
    if ( p != buf )
      strcpy(p, "> ");
    goto LABEL_7;
  }
}""",
     r"""void TwcLog_PrintOne(FILE *out, __int16 opts, const char *string, int len, __int64 gstTime, SYSTEMTIME *tod)
{
  const char *v7;
  const char *v8;
  char *p;
  char buf[108];

  if ( out != nullptr )
  {
    buf[0] = 0;
    if ( len <= 5 )            /* tiny strings go out without any prefix */
    {
LABEL_7:
      fprintf(out, "%s%s", buf, string);
      if ( (opts & 0x100) != 0 )   /* TwcLogOpt_Flush */
        fflush(out);
      return;
    }
    if ( (opts & 0x10) != 0 )  /* TwcLogOpt_TodTime: wall-clock prefix */
    {
      v7 = string;
      p = &buf[sprintf(
                 buf,
                 "%02u:%02u:%02u.%03u ",
                 tod->wHour,
                 tod->wMinute,
                 tod->wSecond,
                 tod->wMilliseconds)];
      string = v7;
      if ( (opts & 0x20) == 0 )
        goto LABEL_5;
    }
    else
    {
      p = buf;
      if ( (opts & 0x20) == 0 )   /* TwcLogOpt_GstTime: stream-time prefix */
        goto LABEL_5;
    }
    v8 = string;
    p += sprintf(
           p,
           "%02u:%02u:%02u.%03u ",
           (unsigned int)(gstTime / 3600000000000LL),
           (unsigned int)(gstTime / 60000000000LL % 60),
           (unsigned int)(gstTime / 1000000000 % 60),
           (unsigned int)(gstTime % 1000000000 / 1000000));
    string = v8;
LABEL_5:
    if ( p != buf )
      strcpy(p, "> ");
    goto LABEL_7;
  }
}"""),

    # -- TwcLog_Format: rename the .isra-mangled parameters --
    (r"""char *__usercall TwcLog_Format@<eax>(
        char *Buffer@<eax>,
        char a2@<dl>,
        __int64 self,
        SYSTEMTIME *opts,
        __int64 gstTime,
        SYSTEMTIME *tod,
        GstDebugCategory *category,
        gint level,
        const gchar *file)
{
  char *v9; // ebx
  const char *v11; // esi
  const char *name; // eax
  char *v13; // ebx

  v9 = Buffer;
  if ( (a2 & 0x10) != 0 )
    v9 = &Buffer[sprintf(Buffer, "%02u:%02u:%02u.%03u ", opts->wHour, opts->wMinute, opts->wSecond, opts->wMilliseconds)];
  if ( (a2 & 0x20) != 0 )
    v9 += sprintf(
            v9,
            "%02u:%02u:%02u.%03u ",
            (unsigned int)(self / 3600000000000LL),
            (unsigned int)(self / 60000000000LL % 60),
            (unsigned int)(self / 1000000000 % 60),
            (unsigned int)(self % 1000000000 / 1000000));
  v11 = (const char *)gst_debug_message_get(file);
  name = (const char *)gst_debug_category_get_name(gstTime);
  v13 = &v9[sprintf(v9, "%d %-10s %s", HIDWORD(gstTime), name, v11)];
  if ( (a2 & 0x40) != 0 )
    v13 += sprintf(v13, "  %s :%s:%d", (const char *)tod, (const char *)category, level);
  return v13;
}""",
     r"""char *TwcLog_Format(
        char *buffer,
        char opts,
        __int64 gstTime,
        SYSTEMTIME *tod,
        __int64 level_cat,   /* packed by callers: HI = level, LO = category */
        SYSTEMTIME *file,
        GstDebugCategory *function,
        gint line,
        const gchar *message)
{
  char *v9;
  const char *v11;
  const char *name;
  char *v13;

  v9 = buffer;
  if ( (opts & 0x10) != 0 )   /* TwcLogOpt_TodTime */
    v9 = &buffer[sprintf(buffer, "%02u:%02u:%02u.%03u ", tod->wHour, tod->wMinute, tod->wSecond, tod->wMilliseconds)];
  if ( (opts & 0x20) != 0 )   /* TwcLogOpt_GstTime */
    v9 += sprintf(
            v9,
            "%02u:%02u:%02u.%03u ",
            (unsigned int)(gstTime / 3600000000000LL),
            (unsigned int)(gstTime / 60000000000LL % 60),
            (unsigned int)(gstTime / 1000000000 % 60),
            (unsigned int)(gstTime % 1000000000 / 1000000));
  v11 = (const char *)gst_debug_message_get(message);
  name = (const char *)gst_debug_category_get_name(level_cat);
  v13 = &v9[sprintf(v9, "%d %-10s %s", HIDWORD(level_cat), name, v11)];   /* level, category, message */
  if ( (opts & 0x40) != 0 )   /* TwcLogOpt_Detail */
    v13 += sprintf(v13, "  %s :%s:%d", (const char *)file, (const char *)function, line);
  return v13;
}"""),

    # -- TwcLog_GstHook: orienting note for the object dumps / smear --
    (r"""  SYSTEMTIME tod; // [esp+A0h] [ebp-82Ch] BYREF
  char buf[2076]; // [esp+B0h] [ebp-81Ch] BYREF

  if ( gst_debug_category_get_threshold(category) < (unsigned int)level )
    return;""",
     r"""  SYSTEMTIME tod; // [esp+A0h] [ebp-82Ch] BYREF
  char buf[2076]; // [esp+B0h] [ebp-81Ch] BYREF

  /* NOTE (marked): kept close to the export -- Hex-Rays smeared several calls
   * here (phantom args such as gst_tag_list_get_type(lpSystemTime), a lost v9
   * assignment) and views GObject fields through object[N].field offsets.
   * The GstBuffer/GstEvent time picks below are PTS/DTS/duration split into
   * %u:%02u:%02u.%09u via the __PAIR64__ time decompositions.  user_data is
   * TwcLog* (opts +4, rotationsPerDay +8, plClock +12, file +16, fileDay +20,
   * fileMOD +24, stopped +32, baseTime +72, extLogger +80, extLoggerPtr +84,
   * stderr_file +100, numFileLogs +168). */
  if ( gst_debug_category_get_threshold(category) < (unsigned int)level )
    return;"""),

    # -- TwcLog_TimerThread: name the dual offset-6 reads --
    (r"""  TwcSys_RegisterThread("Logger", *((_DWORD *)lpParam + 23));
  while ( 1 )
  {
    Sleep(0x3E8u);
    if ( *((_DWORD *)lpParam + 8) != 0 )
      break;""",
     r"""  TwcSys_RegisterThread("Logger", *((_DWORD *)lpParam + 23));   /* timerThreadID */
  while ( 1 )
  {
    Sleep(0x3E8u);
    if ( *((_DWORD *)lpParam + 8) != 0 )   /* stopped */
      break;"""),
    (r"""    if ( (*((_BYTE *)lpParam + 6) & 0x10) == 0 )
    {
      v4 = *((_DWORD *)lpParam + 7) + 1;
      *((_DWORD *)lpParam + 7) = v4;""",
     r"""    /* byte offset 6 is opts bits 16..23: & 0x10 = the file TwcLogOpt_Flush
     * bit (opts >> 12), NOT the fileMOD dword at the same offset (+24). */
    if ( (*((_BYTE *)lpParam + 6) & 0x10) == 0 )
    {
      v4 = *((_DWORD *)lpParam + 7) + 1;   /* secsSinceFlush */
      *((_DWORD *)lpParam + 7) = v4;"""),

    # -- TwcLog_Start: identify the CRT stdio slots --
    ("""  self->stdout_file = &__iob[1];
  self->stderr_file = &__iob[2];""",
     """  self->stdout_file = &__iob[1];   /* MSVCRT stdout */
  self->stderr_file = &__iob[2];   /* MSVCRT stderr */"""),

    # -- TwcLog_End: the printerr restore looks like an original bug --
    ("""  if ( old_print_46210 != 0 )
    g_set_print_handler(old_print_46210);
  if ( old_printerr_46211 != 0 )
    g_set_print_handler(old_printerr_46211);""",
     """  if ( old_print_46210 != 0 )
    g_set_print_handler(old_print_46210);
  if ( old_printerr_46211 != 0 )
    g_set_print_handler(old_printerr_46211);
    /* ^ kept verbatim: restoring the *printerr* handler via
     * g_set_print_handler looks like a bug in the original (cf. the symmetric
     * g_set_printerr_handler call in TwcLog_Start). */"""),
]
