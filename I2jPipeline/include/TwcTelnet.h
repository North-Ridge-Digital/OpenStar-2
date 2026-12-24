/* ===========================================================================
 * TwcTelnet.h - minimal telnet debug console server (TWC IntelliStar 2 HD
 *              I2 Pipeline, I2jGstLib).  Reconstructed from DWARF of
 *              I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2).
 *
 * Listens on 127.0.0.1:<port> (loopback only) with one client at a time.
 * Received lines are handed to the owner's HandleCommand callback; connect/
 * disconnect is reported through ConnectStatus; TwcTelnet_Print/Printf push
 * output text to the client.  Telnet option bytes (IAC sequences) are
 * skipped; "IAC EOF" (255,236) and Ctrl-D/Ctrl-E (bytes 4/5) close the
 * session.  Optional character echo (doEcho) is translated so that each LF
 * is sent as the two bytes LF CR (10,13).
 *
 * Traceability
 * ------------
 * Types   : DWARF _twcanon_4e5b3 (TwcTelnet.h:9, typedef at :29) -
 *           include_raw/hd/types_twc.h:2875
 * Original: ../I2jGstLib/TwcTelnet.c / TwcTelnet.h
 * INFERRED: struct tag "TwcTelnet_s" (original was anonymous).
 * ========================================================================= */

#ifndef TWCTELNET_H
#define TWCTELNET_H

#include <glib.h>     /* gboolean */
#include <windows.h>  /* HANDLE, DWORD, SOCKET (winsock2 via windows) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* Callback shapes (DWARF ../I2jGstLib/TwcTelnet.h); clientPtr is opaque
 * owner state. */
#ifndef TWCTYPE_TwcTelnetHandleCommand_DEFINED
#define TWCTYPE_TwcTelnetHandleCommand_DEFINED
typedef void (*TwcTelnetHandleCommand)(unsigned char *clientPtr, char *line);
#endif /* TWCTYPE_TwcTelnetHandleCommand_DEFINED */
#ifndef TWCTYPE_TwcTelnetConnectStatus_DEFINED
#define TWCTYPE_TwcTelnetConnectStatus_DEFINED
typedef void (*TwcTelnetConnectStatus)(unsigned char *clientPtr, gboolean connected);
#endif /* TWCTYPE_TwcTelnetConnectStatus_DEFINED */

/* DWARF: ../I2jGstLib/TwcTelnet.h:9  (size 44) */

/* ../I2jGstLib/TwcTelnet.c:41  ea=0x411114
 * Zero the object, record port + callbacks; sockets set to -1. */
void TwcTelnet_Init(TwcTelnet *self, short port,
                    TwcTelnetHandleCommand HandleCommand,
                    TwcTelnetConnectStatus ConnectStatus,
                    unsigned char *clientPtr);

/* ../I2jGstLib/TwcTelnet.c:60  ea=0x411150
 * WSAStartup, bind 127.0.0.1:port, listen, alloc lineBuf, spawn the worker.
 * Returns 0 on success, -1 on a socket-setup failure. */
int TwcTelnet_Start(TwcTelnet *self);

/* ../I2jGstLib/TwcTelnet.c:129  ea=0x41134c
 * Send txt to the client (LF => LFCR).  Returns the last send() result. */
int TwcTelnet_Print(TwcTelnet *self, const char *txt);

/* ../I2jGstLib/TwcTelnet.c:171  ea=0x4113f8
 * printf-style TwcTelnet_Print over a 2076-byte stack buffer (vsprintf). */
int TwcTelnet_Printf(TwcTelnet *self, const char *fmt, ...);

/* ../I2jGstLib/TwcTelnet.c:186  ea=0x410cac
 * Worker thread (accept/recv/line-edit loop); lpParam is TwcTelnet *. */
DWORD WINAPI TwcTelnetThread(LPVOID lpParam);

#endif /* TWCTELNET_H */
