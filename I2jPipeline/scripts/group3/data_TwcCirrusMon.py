# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcCirrusMon.c  (GROUP 3)

FILE = "TwcCirrusMon.c"
CU = "../I2jGstLib/TwcCirrusMon.c"

SRC_HEADER = r"""/* ===========================================================================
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
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcCirrusMon.h"',
    "#include <windows.h>",
    "#include <string.h>",
    "#include <stdio.h>",
    "#include <stdlib.h>",
    "#include <glib.h>",
]

SRC_PRELUDE = r"""/* File-scope statics of ../I2jGstLib/TwcCirrusMon.c (data section; the table
 * values themselves are not part of the function export). */
extern const TwcCirrusMonParam params[];   /* XML key -> TwcCirrusMonStats field table */
extern const char xml_test_txt[];          /* canned ~650-byte XML for simulate mode */
extern const GMarkupParser xml_parser;     /* GMarkup callback table (start/end/text/
                                            * passthrough/error below) */"""

H_INTRO = r"""/* ===========================================================================
 * TwcCirrusMon.h -- reconstructed interface of ../I2jGstLib/TwcCirrusMon.c
 *
 * Cirrus output-card statistics monitor (driver ioctl -> XML -> stats struct).
 * Types reconstructed from .debug_info (original header
 * ../I2jGstLib/TwcCirrusMon.h not recovered; +off = DWARF member offset).
 * TwcCirrusMonParam is declared in the .c at line 50 and is included here for
 * want of a better home.
 * ===========================================================================*/"""

H_INCLUDES = ["#include <windows.h>"]

SUMMARIES = {
    "xml_passthrough":
        "GMarkup passthrough-text callback: intentionally empty (XML outside "
        "elements is ignored).",
    "TwcCirrusMonThread":
        "Win32 monitor thread (noreturn): once a second fetch the driver's XML "
        "stats (ioctl 0x222582; canned xml_test_txt when simulate is set) and "
        "run it through the GMarkup parser; logs ioctl/parse errors.",
    "xml_error":
        "GMarkup error callback: report the parse error position (line/char).",
    "xml_end_element":
        "GMarkup end-element callback: for the captured <key name=..> pair, "
        "walk the params table and store the value into TwcCirrusMonStats "
        "(atoi for fmt 0; the DMA quad sscanf for fmt 1); clear got_key.",
    "xml_text":
        "GMarkup text callback: accumulate the current key's value text into "
        "self->val (capped at 255 chars + NUL).",
    "xml_start_element":
        "GMarkup start-element callback: on <key name=...> capture the name "
        "into self->key and reset the value buffer; any other element "
        "disables capture until the next key.",
    "TwcCirrusMon_Init":
        "Zero-init the monitor and remember the Cirrus driver HANDLE.",
    "TwcCirrusMon_Start":
        "Spawn TwcCirrusMonThread (CreateThread; handle/id kept in the "
        "monitor struct).",
    "TwcCirrusMon_WaitReady":
        "Poll ioctl 0x22245E once a second (max 120 s) until the Cirrus card "
        "reports ready; returns 0=ready, 1=no driver handle, 2=query error, "
        "3=needs reboot, 4=timeout.",
    "TwcCirrusMon_Dump":
        "Print all 15 TwcCirrusMonStats counters with fixed-width labels.",
}

EDITS = [
    # ---- TwcCirrusMonThread: full typed rewrite of the offset soup ----
    ("""{
  DWORD v1; // edx
  char *v2; // esi
  int v3; // ebp
  void *v4; // eax
  BOOL v5; // eax
  DWORD v6; // esi
  DWORD LastError; // eax
  LPVOID lpOutBuffer[3]; // [esp+10h] [ebp-4Ch] BYREF
  DWORD v9; // [esp+2Ch] [ebp-30h]
  DWORD bytesReturned[3]; // [esp+30h] [ebp-2Ch] BYREF
  _DWORD v11[8]; // [esp+3Ch] [ebp-20h] BYREF

  TwcSys_RegisterThread("CirrusMon", *((_DWORD *)lpParam + 1173));
  while ( 1 )
  {
    while ( 1 )
    {
      do
      {
        Sleep(0x3E8u);
        if ( *(_DWORD *)lpParam != 0 )
        {
          bytesReturned[0] = 650;
          v1 = 650;
          v2 = xml_test_txt;
          goto LABEL_4;
        }
        v4 = *((void **)lpParam + 17);
      }
      while ( v4 == (void *)-1 );
      v2 = (char *)lpParam + 72;
      *((_BYTE *)lpParam + 72) = 0;
      v5 = DeviceIoControl(v4, 0x222582u, nullptr, 0, (char *)lpParam + 72, 0x1000u, bytesReturned, nullptr);
      if ( *((_BYTE *)lpParam + 4) == 0 )
        break;
      qmemcpy(lpOutBuffer, "\\"\\"\\"\\"3333DDDD", sizeof(lpOutBuffer));
      v9 = v5;
      g_printerr(
        (I2JPipeline *)"1. xml=%x, self=%x, nu1=%x %x %x %x\\n",
        (char *)lpParam + 72,
        lpParam,
        286331153,
        lpOutBuffer[0],
        lpOutBuffer[1],
        lpOutBuffer[2]);
      g_printerr((I2JPipeline *)"1. CirrusMon: rc=%X\\n", v9);
      if ( v9 != 0 )
        goto LABEL_11;
LABEL_17:
      v6 = bytesReturned[0];
      LastError = GetLastError();
      g_printerr((I2JPipeline *)"CirrusMon: ioctl error : %d, bytesReturned=%X\\n", LastError, v6);
    }
    if ( v5 == 0 )
      goto LABEL_17;
LABEL_11:
    if ( *((_BYTE *)lpParam + 4) != 0 )
    {
      g_printerr((I2JPipeline *)"2. CirrusMon: rxbytes:%d\\n", bytesReturned[0]);
      qmemcpy(lpOutBuffer, "\\"\\"\\"\\"3333DDDD", sizeof(lpOutBuffer));
      g_printerr(
        (I2JPipeline *)"2. xml=%x, self=%x, nu1=%x %x %x %x\\n",
        (char *)lpParam + 72,
        lpParam,
        286331153,
        lpOutBuffer[0],
        lpOutBuffer[1],
        lpOutBuffer[2]);
    }
    if ( bytesReturned[0] != 0 )
    {
      v1 = bytesReturned[0] - 1;
      bytesReturned[0] = v1;
      if ( v1 != 0 )
      {
LABEL_4:
        v11[0] = 0;
        *((_DWORD *)lpParam + 1042) = 0;
        v9 = v1;
        v3 = g_markup_parse_context_new(&xml_parser, 2, lpParam, 0);
        if ( g_markup_parse_context_parse(v3, v2, v9, v11) != 0 )
        {
          if ( g_markup_parse_context_end_parse(v3, v11) == 0 )
            g_printerr((I2JPipeline *)"CirrusMon: parse end failed\\n");
        }
        else
        {
          g_printerr((I2JPipeline *)"CirrusMon: parse failed\\n");
        }
        g_markup_parse_context_free(v3);
        ++*((_DWORD *)lpParam + 2);
      }
    }
  }
}""",
     """{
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
      memcpy(lpOutBuffer, "\\"\\"\\"\\"3333DDDD", sizeof(lpOutBuffer));
      dbgRc = ioctlOk;
      g_printerr(
        (I2JPipeline *)"1. xml=%x, self=%x, nu1=%x %x %x %x\\n",
        self->hb,
        self,
        286331153,
        lpOutBuffer[0],
        lpOutBuffer[1],
        lpOutBuffer[2]);
      g_printerr((I2JPipeline *)"1. CirrusMon: rc=%X\\n", dbgRc);
      if ( dbgRc != 0 )
        goto LABEL_11;
LABEL_17:
      bytesRx = bytesReturned[0];
      lastError = GetLastError();
      g_printerr((I2JPipeline *)"CirrusMon: ioctl error : %d, bytesReturned=%X\\n", lastError, bytesRx);
    }
    if ( ioctlOk == 0 )
      goto LABEL_17;
LABEL_11:
    if ( self->log != 0 )
    {
      g_printerr((I2JPipeline *)"2. CirrusMon: rxbytes:%d\\n", bytesReturned[0]);
      memcpy(lpOutBuffer, "\\"\\"\\"\\"3333DDDD", sizeof(lpOutBuffer));
      g_printerr(
        (I2JPipeline *)"2. xml=%x, self=%x, nu1=%x %x %x %x\\n",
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
            g_printerr((I2JPipeline *)"CirrusMon: parse end failed\\n");
        }
        else
        {
          g_printerr((I2JPipeline *)"CirrusMon: parse failed\\n");
        }
        g_markup_parse_context_free(ctx);
        ++self->stats.samples;
      }
    }
  }
}"""),

    # ---- xml_start_element: typed fields ----
    ("""  if ( strcmp(element_name, "key") == 0 && *attribute_names != nullptr && strcmp(*attribute_names, "name") == 0 )
  {
    *((_DWORD *)user_data + 1042) = 1;
    strncpy((char *)user_data + 4176, *attribute_values, 0x100u);
    *((_DWORD *)user_data + 1043) = 0;
  }
  else
  {
    *((_DWORD *)user_data + 1042) = 0;
  }""",
     """  TwcCirrusMon *self = (TwcCirrusMon *)user_data;

  if ( strcmp(element_name, "key") == 0 && *attribute_names != nullptr && strcmp(*attribute_names, "name") == 0 )
  {
    self->got_key = 1;
    strncpy(self->key, *attribute_values, 0x100u);
    self->val_len = 0;
  }
  else
  {
    self->got_key = 0;
  }"""),

    # ---- xml_text: typed fields ----
    ("""  int v5; // edx
  gsize v6; // ebx

  if ( *((_DWORD *)user_data + 1042) != 0 && text_len != 0 )
  {
    v5 = *((_DWORD *)user_data + 1043);
    if ( v5 + text_len + 1 <= 0x100 )
    {
      qmemcpy((char *)user_data + v5 + 4432, text, text_len);
      v6 = *((_DWORD *)user_data + 1043) + text_len;
      *((_DWORD *)user_data + 1043) = v6;
      *((_BYTE *)user_data + v6 + 4432) = 0;
    }
  }""",
     """  TwcCirrusMon *self = (TwcCirrusMon *)user_data;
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
  }"""),

    # ---- xml_end_element: typed fields + params walk ----
    ("""  const char *Str2; // eax
  const TwcCirrusMonParam *v5; // edi
  int fmt; // eax
  int *v7; // [esp+28h] [ebp-24h]

  if ( *((_DWORD *)user_data + 1042) != 0 && *((int *)user_data + 1043) > 0 )
  {
    Str2 = "Bypassed";
    v5 = params;
    while ( 1 )
    {
      if ( strcmp((const char *)user_data + 4176, Str2) != 0 )
        goto LABEL_5;
      fmt = v5->fmt;
      if ( fmt != 0 )
      {
        if ( fmt != 1 )
          goto LABEL_5;
        sscanf(
          (const char *const)user_data + 4432,
          "passes=%d, min=%d, ave=%d, max=%d",
          (char *)user_data + v5->off + 8,
          (char *)user_data + v5->off + 12,
          (char *)user_data + v5->off + 16,
          (char *)user_data + v5->off + 20);
        ++v5;
        Str2 = v5->key;
        if ( v5->key == nullptr )
          break;
      }
      else
      {
        v7 = (int *)((char *)user_data + v5->off + 8);
        *v7 = atoi((const char *)user_data + 4432);
LABEL_5:
        ++v5;
        Str2 = v5->key;
        if ( v5->key == nullptr )
          break;
      }
    }
  }
  *((_DWORD *)user_data + 1042) = 0;""",
     """  TwcCirrusMon *self = (TwcCirrusMon *)user_data;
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
        if ( v5->key == nullptr )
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
        if ( v5->key == nullptr )
          break;
      }
    }
  }
  self->got_key = 0;"""),

    # ---- WaitReady: name the polled status bytes ----
    ("""      if ( DeviceIoControl(driver_handle, 0x22245Eu, nullptr, 0, qpp, 0x1Cu, bytesReturned, nullptr) == 0 )
      {
        g_printerr((I2JPipeline *)"CirrusMon: Error on query perf.\\n");
        return 2;
      }
      if ( qpp[24] != 0 )""",
     """      /* status query: 28-byte qpp block; [24]=needs-reboot, [22]+[23]=ready */
      if ( DeviceIoControl(driver_handle, 0x22245Eu, nullptr, 0, qpp, 0x1Cu, bytesReturned, nullptr) == 0 )
      {
        g_printerr((I2JPipeline *)"CirrusMon: Error on query perf.\\n");
        return 2;
      }
      if ( qpp[24] != 0 )"""),
]
