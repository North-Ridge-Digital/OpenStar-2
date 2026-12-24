/* ===========================================================================
 * TwcCirrusMon.c -- Cirrus output-card monitor (ioctl stats via XML)
 *
 * Purpose in the pipeline
 * -----------------------
 * Health/statistics monitor for the Cirrus AV output card (the appliance's
 * SDI/composite output path fed by TwcCirrusSink/TwcCirrusOutMgr).  A Win32
 * thread polls the Cirrus kernel driver once per second with a DeviceIoControl
 * that returns an XML "<key name=...>value</key>" stats document; a GMarkup
 * parser maps each key onto TwcCirrusMonStats fields through the static
 * 'params' key/fmt/offset table.  TwcCirrusMon_WaitReady polls the card's boot
 * state before the pipeline starts, TwcCirrusMon_Dump prints the stats.
 *
 * Key data structures
 * -------------------
 * - TwcCirrusMon (../I2jGstLib/TwcCirrusMon.h:30, size 4696): simulate flag
 *   (use the canned xml_test_txt instead of the driver), log flag (verbose
 *   debug prints), the TwcCirrusMonStats result (at +8), the driver HANDLE
 *   (+68), the 4 KB ioctl XML buffer hb[] (+72) and the GMarkup parse state
 *   (got_key/val_len/key[]/val[]) plus the monitor thread handle/id.
 * - TwcCirrusMonStats (../I2jGstLib/TwcCirrusMon.h:10, size 60): 15 int
 *   counters -- Samples, Bypassed, Frame_count, Frames_in/displayed,
 *   queue_depth/underruns, Overruns, PCIe in/out message counts, PCR count,
 *   DMA passes/min/ave/max.
 * - TwcCirrusMonParam (../I2jGstLib/TwcCirrusMon.c:50): {key, fmt, off}; fmt 0
 *   = single int (atoi), fmt 1 = the DMA quad "passes=%d, min=%d, ave=%d,
 *   max=%d" (sscanf).
 *
 * Driver protocol (from the DeviceIoControl call sites)
 * -----------------------------------------------------
 * - ioctl 0x222582, out 4 KB: XML statistics document -> self->hb.
 * - ioctl 0x22245E, out 28 bytes (qpp[]): boot/ready status;
 *   qpp[24] != 0 -> card wants reboot; qpp[22] and qpp[23] -> ready.
 *
 * GStreamer hooks: none (no element/pads/properties in this CU).
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcCirrusMon.c   Funcs: 10 @ 0x0043936c .. 0x004399c4
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/

#include "TwcCirrusMon.h"
#include <windows.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <glib.h>
#include "TwcSys.h"   /* TwcSys_RegisterThread; ../I2jGstLib/TwcSys.h is in this CU's line table */

/* File-scope statics of ../I2jGstLib/TwcCirrusMon.c, contents read from the
 * HD exe.  xml_test_txt (:25, .data 0x48d680, char[651]) is the canned
 * health XML used in simulate mode. */
static char xml_test_txt[] =
  "<health>"
  " <stats time=\"06-28-2013 18:32:52\">"
  " <key name=\"Frame queue depth\"><![CDATA[100]]></key>"
  " <key name=\"Frame underruns\"><![CDATA[101]]></key>"
  " <key name=\"Frames displayed\"><![CDATA[154]]></key>"
  " <key name=\"Frames in\"><![CDATA[255]]></key>"
  " <key name=\"Inbound PCIE message count\"><![CDATA[659]]></key>"
  " <key name=\"Outbound PCIE message count\"><![CDATA[1027]]></key>"
  " <key name=\"Overruns\"><![CDATA[102]]></key>"
  " <key name=\"PCR message count\"><![CDATA[466]]></key>"
  " <key name=\"DMA info\"><![CDATA[passes=405, min=2269, ave=2364, max=2509 us]]></key>"
  " <key name=\"Bypassed\"><![CDATA[103]]></key>"
  " <key name=\"Frame count\"><![CDATA[365]]></key>"
  " </stats>"
  " </health>";

/* params (:52, .rdata 0x49bba0, const TwcCirrusMonParam[12]): XML key ->
 * TwcCirrusMonStats field offset, fmt 1 = "DMA info" (parsed with sscanf). */
static const TwcCirrusMonParam params[] = {
  { "Bypassed",                    G_STRUCT_OFFSET(TwcCirrusMonStats, Bypassed), 0 },
  { "Frame count",                 G_STRUCT_OFFSET(TwcCirrusMonStats, Frame_count), 0 },
  { "Frame queue depth",           G_STRUCT_OFFSET(TwcCirrusMonStats, Frame_queue_depth), 0 },
  { "Frame underruns",             G_STRUCT_OFFSET(TwcCirrusMonStats, Frame_underruns), 0 },
  { "Frames displayed",            G_STRUCT_OFFSET(TwcCirrusMonStats, Frames_displayed), 0 },
  { "Frames in",                   G_STRUCT_OFFSET(TwcCirrusMonStats, Frames_in), 0 },
  { "Inbound PCIE message count",  G_STRUCT_OFFSET(TwcCirrusMonStats, Inbound_PCIE_message_count), 0 },
  { "Outbound PCIE message count", G_STRUCT_OFFSET(TwcCirrusMonStats, Outbound_PCIE_message_count), 0 },
  { "Overruns",                    G_STRUCT_OFFSET(TwcCirrusMonStats, Overruns), 0 },
  { "PCR message count",           G_STRUCT_OFFSET(TwcCirrusMonStats, PCR_message_count), 0 },
  { "DMA info",                    G_STRUCT_OFFSET(TwcCirrusMonStats, DMA_passes), 1 },
  { NULL, 0, 0 }
};

static GMarkupParser xml_parser;   /* defined after the callbacks (:340) */

/* xml_passthrough @ 0x43936c   [0x0043936c .. 0x0043936d]
 *   orig ../I2jGstLib/TwcCirrusMon.c:310   DWARF .debug_info+0xcdf12
 *   GMarkup passthrough-text callback: intentionally empty (XML outside
 *     elements is ignored).
 */
void __cdecl xml_passthrough(
        GMarkupParseContext *context,
        const gchar *passthrough_text,
        gsize text_len,
        gpointer user_data,
        GError **error)
{
  ;
}

/* TwcCirrusMonThread @ 0x439370   [0x00439370 .. 0x004395a9]
 *   orig ../I2jGstLib/TwcCirrusMon.c:381   DWARF .debug_info+0xcdffe
 *   Win32 monitor thread (noreturn): once a second fetch the driver's XML
 *     stats (ioctl 0x222582; canned xml_test_txt when simulate is set) and run
 *     it through the GMarkup parser; logs ioctl/parse errors.
 */
DWORD WINAPI TwcCirrusMonThread(LPVOID lpParam)
{
  TwcCirrusMon *self = (TwcCirrusMon *)lpParam;
  DWORD xmlLen;                /* was v1: bytes of XML to parse */
  char *xml;                   /* was v2: buffer handed to the parser */
  GMarkupParseContext *ctx;    /* was v3 */
  HANDLE hDrv;                 /* was v4 */
  BOOL ioctlOk;                /* was v5 */
  DWORD bytesRx;               /* was v6 */
  DWORD lastError;
  LPVOID lpOutBuffer[3];       /* 12-byte debug scribble (4 quote bytes then 3333DDDD) */
  DWORD dbgRc;
  DWORD bytesReturned[3];
  GError *parseError;          /* was v11 */

  TwcSys_RegisterThread("CirrusMon", self->cirrusMonThreadID);
  while ( 1 )
  {
    while ( 1 )
    {
      do
      {
        Sleep(0x3E8u);         /* poll period: 1 s */
        if ( self->simulate != 0 )
        {
          bytesReturned[0] = 650;
          xmlLen = 650;
          xml = (char *)xml_test_txt;
          goto LABEL_4;
        }
        hDrv = self->driver_handle;
      }
      while ( hDrv == (HANDLE)-1 );
      xml = self->hb;
      self->hb[0] = 0;
      /* fetch the XML stats document from the Cirrus driver */
      ioctlOk = DeviceIoControl(hDrv, 0x222582u, NULL, 0, self->hb, 0x1000u, bytesReturned, NULL);
      if ( self->log == 0 )
        break;
      /* verbose debug prints (self->log set): stack scribble + buffer dump */
      memcpy(lpOutBuffer, "\"\"\"\"3333DDDD", sizeof(lpOutBuffer));
      dbgRc = ioctlOk;
      g_printerr(
        "1. xml=%x, self=%x, nu1=%x %x %x %x\n",
        self->hb,
        self,
        286331153,
        lpOutBuffer[0],
        lpOutBuffer[1],
        lpOutBuffer[2]);
      g_printerr("1. CirrusMon: rc=%X\n", dbgRc);
      if ( dbgRc != 0 )
        goto LABEL_11;
LABEL_17:
      bytesRx = bytesReturned[0];
      lastError = GetLastError();
      g_printerr("CirrusMon: ioctl error : %d, bytesReturned=%X\n", lastError, bytesRx);
    }
    if ( ioctlOk == 0 )
      goto LABEL_17;
LABEL_11:
    if ( self->log != 0 )
    {
      g_printerr("2. CirrusMon: rxbytes:%d\n", bytesReturned[0]);
      memcpy(lpOutBuffer, "\"\"\"\"3333DDDD", sizeof(lpOutBuffer));
      g_printerr(
        "2. xml=%x, self=%x, nu1=%x %x %x %x\n",
        self->hb,
        self,
        286331153,
        lpOutBuffer[0],
        lpOutBuffer[1],
        lpOutBuffer[2]);
    }
    if ( bytesReturned[0] != 0 )
    {
      xmlLen = bytesReturned[0] - 1;   /* strip the trailing NUL from the driver */
      bytesReturned[0] = xmlLen;
      if ( xmlLen != 0 )
      {
LABEL_4:
        parseError = NULL;
        self->got_key = 0;
        dbgRc = xmlLen;
        /* flags 2 = G_MARKUP_TREAT_CDATA_AS_TEXT (INFERRED from genums order) */
        ctx = g_markup_parse_context_new(&xml_parser, 2, self, 0);
        if ( g_markup_parse_context_parse(ctx, xml, dbgRc, &parseError) != 0 )
        {
          if ( g_markup_parse_context_end_parse(ctx, &parseError) == 0 )
            g_printerr("CirrusMon: parse end failed\n");
        }
        else
        {
          g_printerr("CirrusMon: parse failed\n");
        }
        g_markup_parse_context_free(ctx);
        ++self->stats.samples;
      }
    }
  }
}

/* xml_error @ 0x4395ac   [0x004395ac .. 0x004395eb]
 *   orig ../I2jGstLib/TwcCirrusMon.c:324   DWARF .debug_info+0xce349
 *   GMarkup error callback: report the parse error position (line/char).
 */
void __cdecl xml_error(GMarkupParseContext *context, GError *error, gpointer user_data)
{
  gint line_number;
  gint char_number[4];

  g_markup_parse_context_get_position(context, &line_number, char_number);
  g_printerr("CirrusMon parse error: line=%d, char=%d\n", line_number, char_number[0]);
}

/* xml_end_element @ 0x4395ec   [0x004395ec .. 0x004396b6]
 *   orig ../I2jGstLib/TwcCirrusMon.c:238   DWARF .debug_info+0xce40c
 *   GMarkup end-element callback: for the captured <key name=..> pair, walk
 *     the params table and store the value into TwcCirrusMonStats (atoi for
 *     fmt 0; the DMA quad sscanf for fmt 1); clear got_key.
 */
void __cdecl xml_end_element(
        GMarkupParseContext *context,
        const gchar *element_name,
        gpointer user_data,
        GError **error)
{
  TwcCirrusMon *self = (TwcCirrusMon *)user_data;
  const char *keyName;              /* was Str2 (starts at params[0].key, "Bypassed") */
  const TwcCirrusMonParam *v5;      /* param cursor */
  int fmt;
  int *v7;

  if ( self->got_key != 0 && self->val_len > 0 )
  {
    /* linear walk of the key -> stats-offset table; params[0].key is
     * "Bypassed" (the compiler folded its string into the comparison). */
    keyName = "Bypassed";
    v5 = params;
    while ( 1 )
    {
      if ( strcmp(self->key, keyName) != 0 )
        goto LABEL_5;
      fmt = v5->fmt;
      if ( fmt != 0 )
      {
        if ( fmt != 1 )
          goto LABEL_5;
        /* fmt 1: DMA quad "passes, min, ave, max" -> stats.off+0/4/8/12 */
        sscanf(
          self->val,
          "passes=%d, min=%d, ave=%d, max=%d",
          (char *)&self->stats + v5->off,
          (char *)&self->stats + v5->off + 4,
          (char *)&self->stats + v5->off + 8,
          (char *)&self->stats + v5->off + 12);
        ++v5;
        keyName = v5->key;
        if ( v5->key == NULL )
          break;
      }
      else
      {
        /* fmt 0: single integer counter */
        v7 = (int *)((char *)&self->stats + v5->off);
        *v7 = atoi(self->val);
LABEL_5:
        ++v5;
        keyName = v5->key;
        if ( v5->key == NULL )
          break;
      }
    }
  }
  self->got_key = 0;
}

/* xml_text @ 0x4396b8   [0x004396b8 .. 0x00439711]
 *   orig ../I2jGstLib/TwcCirrusMon.c:283   DWARF .debug_info+0xce4f7
 *   GMarkup text callback: accumulate the current key's value text into
 *     self->val (capped at 255 chars + NUL).
 */
void __cdecl xml_text(
        GMarkupParseContext *context,
        const gchar *text,
        gsize text_len,
        gpointer user_data,
        GError **error)
{
  TwcCirrusMon *self = (TwcCirrusMon *)user_data;
  int len;              /* was v5 */
  gsize total;          /* was v6 */

  if ( self->got_key != 0 && text_len != 0 )
  {
    len = self->val_len;
    if ( len + text_len + 1 <= 0x100 )   /* val[256] with NUL */
    {
      memcpy(self->val + len, text, text_len);
      total = self->val_len + text_len;
      self->val_len = total;
      self->val[total] = 0;
    }
  }
}

/* xml_start_element @ 0x439714   [0x00439714 .. 0x00439792]
 *   orig ../I2jGstLib/TwcCirrusMon.c:210   DWARF .debug_info+0xce580
 *   GMarkup start-element callback: on <key name=...> capture the name into
 *     self->key and reset the value buffer; any other element disables capture
 *     until the next key.
 */
void __cdecl xml_start_element(
        GMarkupParseContext *context,
        const gchar *element_name,
        const gchar **attribute_names,
        const gchar **attribute_values,
        gpointer user_data,
        GError **error)
{
  TwcCirrusMon *self = (TwcCirrusMon *)user_data;

  if ( strcmp(element_name, "key") == 0 && *attribute_names != NULL && strcmp(*attribute_names, "name") == 0 )
  {
    self->got_key = 1;
    strncpy(self->key, *attribute_values, 0x100u);
    self->val_len = 0;
  }
  else
  {
    self->got_key = 0;
  }
}

/* xml_parser (:340, .data 0x48d90c) = { start_element 0x439714,
 * end_element 0x4395ec, text 0x4396b8, passthrough 0x43936c, error 0x4395ac } */
static GMarkupParser xml_parser = {
  xml_start_element,
  xml_end_element,
  xml_text,
  xml_passthrough,
  xml_error
};

/* TwcCirrusMon_Init @ 0x439794   [0x00439794 .. 0x004397ad]
 *   orig ../I2jGstLib/TwcCirrusMon.c:78   DWARF .debug_info+0xce62d
 *   Zero-init the monitor and remember the Cirrus driver HANDLE.
 */
void __cdecl TwcCirrusMon_Init(TwcCirrusMon *self, HANDLE driver_handle)
{
  memset(self, 0, sizeof(TwcCirrusMon));
  self->driver_handle = driver_handle;
}

/* TwcCirrusMon_Start @ 0x4397b0   [0x004397b0 .. 0x00439813]
 *   orig ../I2jGstLib/TwcCirrusMon.c:87   DWARF .debug_info+0xce672
 *   Spawn TwcCirrusMonThread (CreateThread; handle/id kept in the monitor
 *     struct).
 */
int __cdecl TwcCirrusMon_Start(TwcCirrusMon *self)
{
  HANDLE Thread;

  Thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)TwcCirrusMonThread, self, 0, &self->cirrusMonThreadID);
  self->cirrusMonThreadHandle = Thread;
  if ( Thread == NULL )
    g_printerr("TwcCirrusMon: Can't create cirrusMon thread\n");
  return 0;
}

/* TwcCirrusMon_WaitReady @ 0x439814   [0x00439814 .. 0x00439942]
 *   orig ../I2jGstLib/TwcCirrusMon.c:109   DWARF .debug_info+0xce6fb
 *   Poll ioctl 0x22245E once a second (max 120 s) until the Cirrus card
 *     reports ready; returns 0=ready, 1=no driver handle, 2=query error,
 *     3=needs reboot, 4=timeout.
 */
int __cdecl TwcCirrusMon_WaitReady(TwcCirrusMon *self)
{
  HANDLE driver_handle;
  int i;
  ULONG bytesReturned[4];
  guint8 qpp[60];

  driver_handle = self->driver_handle;
  if ( driver_handle != (HANDLE)-1 )
  {
    for ( i = 1; ; ++i )
    {
      /* status query: 28-byte qpp block; [24]=needs-reboot, [22]+[23]=ready */
      if ( DeviceIoControl(driver_handle, 0x22245Eu, NULL, 0, qpp, 0x1Cu, bytesReturned, NULL) == 0 )
      {
        g_printerr("CirrusMon: Error on query perf.\n");
        return 2;
      }
      if ( qpp[24] != 0 )
      {
        g_printerr("CirrusMon: Cirrus needs reboot\n");
        return 3;
      }
      if ( qpp[22] != 0 && qpp[23] != 0 )
      {
        g_printerr("CirrusMon: Cirrus ready\n");
        return 0;
      }
      if ( i == 1 )
      {
        g_printerr("CirrusMon: Waiting for Cirrus startup\n");
        Sleep(0x3E8u);
      }
      else
      {
        Sleep(0x3E8u);
        if ( i == 120 )
        {
          g_printerr("CirrusMon: Timed out waiting for Cirrus startup\n");
          return 4;
        }
      }
      driver_handle = self->driver_handle;
    }
  }
  return 1;
}

/* TwcCirrusMon_Dump @ 0x439944   [0x00439944 .. 0x004399c4]
 *   orig ../I2jGstLib/TwcCirrusMon.c:165   DWARF .debug_info+0xce857
 *   Print all 15 TwcCirrusMonStats counters with fixed-width labels.
 */
void __cdecl TwcCirrusMon_Dump(TwcCirrusMon *self)
{
  g_printerr(
    "\n"
                   "Samples:                     %d\n"
                   "Frame_count:                 %d\n"
                   "Bypassed:                    %d\n"
                   "Frame_queue_depth:           %d\n"
                   "Frame_underruns:             %d\n"
                   "Frames_displayed:            %d\n"
                   "Frames_in:                   %d\n"
                   "Inbound_PCIE_message_count:  %d\n"
                   "Outbound_PCIE_message_count: %d\n"
                   "Overruns:                    %d\n"
                   "PCR_message_count:           %d\n"
                   "DMA_passes:                  %d\n"
                   "DMA_min:                     %d\n"
                   "DMA_ave:                     %d\n"
                   "DMA_max:                     %d\n",
    self->stats.samples,
    self->stats.Frame_count,
    self->stats.Bypassed,
    self->stats.Frame_queue_depth,
    self->stats.Frame_underruns,
    self->stats.Frames_displayed,
    self->stats.Frames_in,
    self->stats.Inbound_PCIE_message_count,
    self->stats.Outbound_PCIE_message_count,
    self->stats.Overruns,
    self->stats.PCR_message_count,
    self->stats.DMA_passes,
    self->stats.DMA_min,
    self->stats.DMA_ave,
    self->stats.DMA_max);
}
