/* TwcTsToUdp.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/TwcTsToUdp.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * Transport-stream -> UDP forwarder ("TS2 Star Data" bridge).  Consumes a raw
 * 188-byte TS byte stream, tracks continuity counters per PID, and extracts
 * UDP datagrams encapsulated inside one designated PID (MPE-style: PUSI packet
 * carries dst IP/port + UDP length at fixed offsets, payload continues across
 * subsequent packets).  Completed datagrams are sent with a Winsock datagram
 * socket.  This is the receive side of the "Use TS2 to receive Star Data" path
 * (PipelineTs2.cfg / Ts2Enabled).
 *
 * KEY STRUCTURES: TwcTsToUdp (DWARF _twcanon_6ea6, TwcTsToUdp.h:10, size 280),
 * TwcTsToUdp_IpHdr / TwcTsToUdp_UdpHdr / test-frame structs used by the simDpi
 * debug injector (TwcTsToUdp.c:69/89/100).
 *
 * Per-PID global stats/tables (file scope in TwcTsToUdp.c, indexed 0..0x1FFF):
 *   CcLast[8192]    last continuity counter per PID (-1 = unseen)
 *   CcDoCheck[8192] per-PID enable for numTpCcErrors accounting
 *   CcErrs[8192]    per-PID continuity error counts (cleared by Dump)
 *   Packets[8192]   per-PID packet counts
 */
#ifndef TWC_TS_TO_UDP_H
#define TWC_TS_TO_UDP_H

#include <winsock2.h>
#include <windows.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* Socket option numbers used by TwcTsToUdp_Open (raw constants; the BSD-style
 * names are not in winsock2.h itself -- provide fallbacks). */
#ifndef IP_MULTICAST_TTL
#define IP_MULTICAST_TTL 10
#endif
#ifndef IP_TTL
#define IP_TTL 4
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* On-wire header overlays used by the simDpi test-packet injector
 * (TwcTsToUdp.c:69 / :89 / :100). */


/* 45-byte test frame template overlay (TwcTsToUdp.c:100) copied over one TS
 * packet by the simDpi injector.  Body canonicalized to the umbrella's tag
 * _twcanon_71fa; typedef split out so it survives either definition (F1). */
#ifndef TWCTAG__twcanon_71fa_DEFINED
#define TWCTAG__twcanon_71fa_DEFINED
struct _twcanon_71fa {
    unsigned char      tpHdr[4];  /* +0  TS header (sync etc.) */
    unsigned char      sof;       /* +4 */
    unsigned char      ethDst[6]; /* +5 */
    unsigned char      ethSrc[6]; /* +11 */
    TwcTsToUdp_IpHdr   ipHdr;     /* +17 */
    TwcTsToUdp_UdpHdr  udpHdr;    /* +37 */
};
#endif /* TWCTAG__twcanon_71fa_DEFINED */
#ifndef TWCTYPE_TwcTsToUdpTestFrame_DEFINED
#define TWCTYPE_TwcTsToUdpTestFrame_DEFINED
typedef struct _twcanon_71fa TwcTsToUdpTestFrame;
#endif /* TWCTYPE_TwcTsToUdpTestFrame_DEFINED */

/* TwcTsToUdp -- ../I2jGstLib/TwcTsToUdp.h:10 (size 280). */

int  TwcTsToUdp_Init(TwcTsToUdp *self, unsigned short pid, int maxUdpLen);
void TwcTsToUdp_CcCheck(TwcTsToUdp *self, unsigned short pid, int doCheck);
int  TwcTsToUdp_Destroy(TwcTsToUdp *self);
int  TwcTsToUdp_Open(TwcTsToUdp *self);     /* 0 ok, -1 socket, -2 sndbuf,
                                             * -3 SO_BROADCAST, -4 TTL opts */
int  TwcTsToUdp_Close(TwcTsToUdp *self);
void TwcTsToUdp_ProcessTp(TwcTsToUdp *self, unsigned char *tp, int tpLen);
void TwcTsToUdp_Dump(TwcTsToUdp *self);

#ifdef __cplusplus
}
#endif
#endif /* TWC_TS_TO_UDP_H */
