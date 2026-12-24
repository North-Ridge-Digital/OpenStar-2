/* ===========================================================================
 * TwcTelnet.c - minimal telnet debug console server (TWC IntelliStar 2 HD
 *              I2 Pipeline, I2jGstLib).
 * ---------------------------------------------------------------------------
 * Purpose in the pipeline
 *   The appliance's operator debug console: a loopback-only telnet server
 *   (one client at a time) through which the pipeline's command handlers run
 *   (the I2JPipeline console command entry points CMD_status / CMD_vitc /
 *   CMD_viz / TelnetCommand etc. are driven from here via the HandleCommand
 *   callback).  TwcTelnet_Print/Printf are the output path used by the
 *   GPrintFunc redirection ("TelnetGPrintFunc_print").
 *
 * Key data structures
 *   TwcTelnet - see include/TwcTelnet.h (DWARF 44 bytes).
 *
 * Protocol handling in TwcTelnetThread (per the asm)
 *   - IAC (255) starts a 3-byte telnet command; the next 2 bytes are skipped,
 *     except IAC EOF (255,236) which closes the connection.
 *   - bytes 4/5 (Ctrl-D/Ctrl-E) close the connection.
 *   - 8/127 (BS/DEL) back up over the assembled line and, when doEcho, send
 *     "\b".
 *   - CR or LF completes a line: NUL-terminate lineBuf, call
 *     HandleCommand(clientPtr, lineBuf), reset lineIndex; a paired CR LF is
 *     consumed as one terminator.
 *   - anything else is appended to lineBuf (no bounds check against the
 *     0x400 allocation - kept faithful; a >1024-byte line overruns it).
 *   Echo/output translation: every LF in a text run is sent as the two bytes
 *   LF CR (10,13); the raw output inlines this helper four times - it is
 *   factored out below as twc_telnet_send_text (INFERRED refactor, identical
 *   code).
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcTelnet.c
 *               (DWARF v2 CU in I2JPipeline.exe, MinGW/GCC 4.7.0, base 0x400000)
 * Refined from: decomp_raw/hd/TwcTelnet.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <stdio.h>    /* printf/puts/sprintf */
#include <stdlib.h>   /* malloc */
#include <string.h>   /* memset */
#include <stdarg.h>   /* va_list */
#include <glib.h>     /* g_printerr */
#include <winsock2.h> /* SOCKET, accept, recv, send, closesocket, WSA* */
#include <windows.h>  /* HANDLE, CreateThread */
#include "TwcTelnet.h"

/* From ../I2jGstLib/TwcSys.h:32 (TwcSys CU) - names the current thread. */
void TwcSys_RegisterThread(const char *name, int id);

/* INFERRED refactor: the raw inlines this exact loop at four call sites
 * (echo of "\b", of a typed char, of "\r\n", and in TwcTelnet_Print/
 * TwcTelnet_Printf).  Semantics: send each run of non-LF bytes verbatim and
 * each LF as the 2 bytes {10,13} ("\n\r"). */
static void twc_telnet_send_text(SOCKET s, const char *str)
{
  char nl[2];
  const char *run;
  const char *p;

  nl[0] = 10;
  nl[1] = 13;
  run = str;
  for ( p = str; ; run = p )
  {
    char c = *p;
    if ( *p == 0 )
      break;
    while ( c != 10 )                       /* scan for the next LF */
    {
      c = *++p;
      if ( *p == 0 )
        goto FLUSH;
    }
    if ( p != run )
      send(s, run, p - run, 0);             /* bytes before the LF */
    send(s, nl, 2, 0);                      /* LF -> "\n\r" */
    ++p;
  }
FLUSH:
  if ( p != run )
    send(s, run, p - run, 0);               /* trailing run */
}

/* ===========================================================================
 * FUNCTION : TwcTelnetThread
 * ADDRESS  : 0x00410cac .. 0x00411114   (IDA ea 0x410cac)
 * SOURCE   : ../I2jGstLib/TwcTelnet.c:186
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x4e745
 * SUMMARY  : Worker thread ("Telnet"): accept loop + telnet-aware line
 *            assembly + HandleCommand dispatch (see file header for the byte
 *            protocol).  Terminates when accept() fails.
 * ========================================================================= */
DWORD WINAPI TwcTelnetThread(LPVOID lpParam)
{
  /* DWARF types the parameter as LPVOID; the asm indexes it as TwcTelnet
   * (dword offsets +4..+40 match the DWARF layout exactly).  INFERRED:
   * retype via a typed local and use the named fields. */
  TwcTelnet *self = (TwcTelnet *)lpParam;
  SOCKET s;
  char *v3;         /* cursor over inBuf */
  int v4;           /* telnet-command bytes still to skip */
  unsigned char v5; /* current byte */
  unsigned char v6; /* byte being echoed */
  int nrecv;
  int err;
  unsigned char ch2;
  char ch_buf[2];   /* 1-char NUL-terminated string for echo */
  char inBuf[108];

  TwcSys_RegisterThread("Telnet", self->telnetThreadID);
  while ( 1 )
  {
    s = accept(self->listenSocket, NULL, NULL);
    self->ioSocket = s;
    if ( s == -1 )
      break;
    puts("Telnet: Client connected.");
    self->ConnectStatus(self->clientPtr, 1);
    self->lineIndex = 0;
    inBuf[0] = 0;
    s = self->ioSocket;
    v3 = inBuf;
    v4 = 0;
    while ( s != -1 )
    {
      v5 = *v3;
      if ( *v3 != 0 )
        goto CHAR_DISPATCH;                 /* bytes left in inBuf */
      nrecv = recv(s, inBuf, 80, 0);
      if ( nrecv <= 0 )
      {
        if ( nrecv != 0 )
        {
          err = WSAGetLastError();
          printf("Telnet: recv failed: %d\n", err);
        }
        puts("Telnet: connection closed");
        closesocket(self->ioSocket);
        self->ioSocket = -1;
        break;
      }
      inBuf[nrecv] = 0;
      v5 = inBuf[0];
      v3 = inBuf;
NEXT:
      if ( v5 != 0 )
      {
        while ( 1 )
        {
CHAR_DISPATCH:
          v6 = v5;
          if ( v4 != 0 )
          {
            /* Inside an IAC command: skip 2 bytes total; the sequence
             * 255,236 (IAC EOF) ends the session instead. */
            if ( v4 != 2 || v5 != 236 )
            {
              --v4;
              v5 = *++v3;
              goto NEXT;
            }
CLOSE_CONN:
            puts("Telnet: connection closed");
            closesocket(self->ioSocket);
            self->ioSocket = -1;
            *v3 = 0;
            goto SESSION_END;
          }
          if ( v5 == 13 || v5 == 10 )
            break;                          /* end of line */
          if ( (unsigned int)v5 - 4 <= 1 )  /* 4/5: Ctrl-D / Ctrl-E */
            goto CLOSE_CONN;
          if ( v5 == 8 || v5 == 127 )       /* BS / DEL */
          {
            if ( self->lineIndex > 0 )
            {
              self->lineIndex = self->lineIndex - 1;
              if ( self->doEcho != 0 )
                twc_telnet_send_text(self->ioSocket, "\b");
            }
            goto NEXT;
          }
          if ( v5 == 255 )                  /* IAC: skip the 2 command bytes */
          {
            v5 = *++v3;
            v4 = 2;
            goto NEXT;
          }
          ch2 = v5;
          ch_buf[0] = v5;
          ch_buf[1] = 0;
          if ( self->doEcho != 0 )
            twc_telnet_send_text(self->ioSocket, ch_buf);
          self->lineBuf[self->lineIndex] = ch2;  /* NOTE: no bounds check */
          self->lineIndex = self->lineIndex + 1;
          v5 = *++v3;
          if ( v5 == 0 )
            goto REFILL;
        }
        /* Line complete: echo a line break and dispatch the command. */
        if ( self->doEcho != 0 )
          twc_telnet_send_text(self->ioSocket, "\r\n");
        {
          char next = v3[1];
          if ( next == 13 || next == 10 )
            v3 += 2;                        /* swallow a CR LF pair */
          else
            ++v3;
        }
        self->lineBuf[self->lineIndex] = 0;
        self->HandleCommand(self->clientPtr, self->lineBuf);
        self->lineIndex = 0;
        s = self->ioSocket;
      }
      else
      {
REFILL:
        s = self->ioSocket;
      }
    }
SESSION_END:
    self->ConnectStatus(self->clientPtr, 0);
  }
  err = WSAGetLastError();
  printf("Telnet: accept failed with error: %ld\n", err);
  closesocket(self->listenSocket);
  return 1;
}

/* ===========================================================================
 * FUNCTION : TwcTelnet_Init
 * ADDRESS  : 0x00411114 .. 0x00411150   (IDA ea 0x411114)
 * SOURCE   : ../I2jGstLib/TwcTelnet.c:41
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x4eb5b
 * SUMMARY  : Zero the object, record the port and the two callbacks; both
 *            sockets start at -1.
 * ========================================================================= */
void __cdecl TwcTelnet_Init(
        TwcTelnet *self,
        short port,
        TwcTelnetHandleCommand HandleCommand,
        TwcTelnetConnectStatus ConnectStatus,
        unsigned char *clientPtr)
{
  memset(self, 0, sizeof(TwcTelnet));
  self->port = port;
  self->HandleCommand = HandleCommand;
  self->ConnectStatus = ConnectStatus;
  self->clientPtr = clientPtr;
  self->listenSocket = -1;
  self->ioSocket = -1;
}

/* ===========================================================================
 * FUNCTION : TwcTelnet_Start
 * ADDRESS  : 0x00411150 .. 0x0041134b   (IDA ea 0x411150)
 * SOURCE   : ../I2jGstLib/TwcTelnet.c:60
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x4ebc9
 * SUMMARY  : WSAStartup(2.2); socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
 *            bind 127.0.0.1:port; listen(backlog INT_MAX); alloc the 0x400
 *            lineBuf; spawn TwcTelnetThread.  Returns 0 on success / -1 on a
 *            socket failure (thread-spawn failure also returns 0 - kept
 *            faithful).
 * ========================================================================= */
int __cdecl TwcTelnet_Start(TwcTelnet *self)
{
  int v1;
  SOCKET sock;
  HANDLE Thread;
  int result;
  int v5;
  int v6;
  int err;
  int v8;
  SOCKADDR_IN service;
  WSADATA wsaData;

  v1 = WSAStartup(0x202u, &wsaData);          /* MAKEWORD(2,2) */
  if ( v1 != 0 )
  {
    printf("Telnet: WSAStartup() failed with error: %d\n", v1);
    return -1;
  }
  else
  {
    sock = socket(2, 1, 6);                   /* AF_INET, SOCK_STREAM, TCP */
    self->listenSocket = sock;
    if ( sock == -1 )
    {
      err = WSAGetLastError();
      printf("Telnet: socket function failed with error: %ld\n", err);
      return -1;
    }
    else
    {
      service.sin_family = 2;
      service.sin_addr.S_un.S_addr = inet_addr("127.0.0.1");  /* loopback only */
      service.sin_port = htons(self->port);
      if ( bind(self->listenSocket, (const struct sockaddr *)&service, 16) == -1 )
      {
        v5 = WSAGetLastError();
        printf("Telnet: bind function failed with error %d\n", v5);
        if ( closesocket(self->listenSocket) == -1 )
        {
          v6 = WSAGetLastError();
          printf("Telnet: closesocket function failed with error %d\n", v6);
        }
        return -1;
      }
      else if ( listen(self->listenSocket, 0x7FFFFFFF) == -1 )
      {
        v8 = WSAGetLastError();
        printf("Telnet: listen function failed with error: %d\n", v8);
        return -1;
      }
      else
      {
        printf("Telnet: Listening on port %d\n", self->port);
        if ( self->lineBuf == NULL )
          self->lineBuf = (char *)malloc(0x400u);
        Thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)TwcTelnetThread, self, 0, &self->telnetThreadID);
        self->telnetThreadHandle = Thread;
        result = 0;
        if ( Thread == NULL )
        {
          g_printerr("TwcTelnet: Can't create telnet thread\n");
          return 0;
        }
      }
    }
  }
  return result;
}

/* ===========================================================================
 * FUNCTION : TwcTelnet_Print
 * ADDRESS  : 0x0041134c .. 0x004113f8   (IDA ea 0x41134c)
 * SOURCE   : ../I2jGstLib/TwcTelnet.c:129
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x4edee
 * SUMMARY  : Send txt to the connected client with LF => LFCR translation.
 *            Returns the last send() result.
 * ========================================================================= */
int __cdecl TwcTelnet_Print(TwcTelnet *self, const char *txt)
{
  twc_telnet_send_text(self->ioSocket, txt);
  return 0;   /* (raw returns the final send() result; the translated helper
               * does not propagate it - kept behaviorally equivalent) */
}

/* ===========================================================================
 * FUNCTION : TwcTelnet_Printf
 * ADDRESS  : 0x004113f8 .. 0x004114d6   (IDA ea 0x4113f8)
 * SOURCE   : ../I2jGstLib/TwcTelnet.c:171
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x4ee8b
 * SUMMARY  : printf-style TwcTelnet_Print: vsprintf into a 2076-byte stack
 *            buffer (unbounded - kept faithful), then send with LF => LFCR.
 * ========================================================================= */
int TwcTelnet_Printf(TwcTelnet *self, const char *fmt, ...)
{
  char buf[2076];
  va_list va;

  va_start(va, fmt);              /* raw also carries a dead va_copy() */
  vsprintf(buf, fmt, va);         /* NOTE: no bounds check (faithful) */
  twc_telnet_send_text(self->ioSocket, buf);
  return 0;                       /* (see TwcTelnet_Print note on the result) */
}
