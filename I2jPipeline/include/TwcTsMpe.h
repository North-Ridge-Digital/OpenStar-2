/* TwcTsMpe.h -- 
 * Datagram plumbing for the Star-data / DPI paths (MPE = multi-protocol
 * encapsulation: UDP datagrams carried in DSM-CC sections of the TS).
 *
 *   TwcTsMpeUdp    -- reassembles one UDP datagram per configured PID from TS
 *                     packets (continuity tracking -> numCcErrors, section
 *                     completeness -> numIncomplete/numBadLen, per-destination
 *                     stats). Each instance carries a TwcTsMpeFilter table that
 *                     decides which datagrams it wants (filter on dst
 *                     mcBgn/mcEnd/portBgn/portEnd -- see the
 *                     "Filter pid,mcBgn,mcEnd,portBgn,portEnd" command help).
 *   TwcTsMpeTx     -- sends completed datagrams out over a Winsock UDP socket
 *                     (per-destination TTL/broadcast options and byte/packet
 *                     counters); TwcTsMpeTx_Se_Compare sorts destination stats.
 *   TwcTsMpePcapTx -- debug tap writing the datagrams to a PCAP file ("wb").
 *
 * Dump() prints the "pid/maxUdpLen/numTpPkts/numGoodUdpPkts/..." stat block;
 * TwcTx_DestStatsEnable toggles the "Destinations:" per-endpoint printout
 * ("%25s %10u %6.1f" rows). Errors print as "TwcTsMpe: ..." messages.
 *
 * The originals come from I2jGstLib/TwcTsMpe.[ch]; socket calls are Winsock2.
 *
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/TwcTsMpe.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <winsock2.h>
#include <stdio.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifndef TWCTAG__twcanon_da81d_DEFINED
#define TWCTAG__twcanon_da81d_DEFINED
struct _twcanon_da81d {  /* ../I2jGstLib/TwcTsMpe.h:12 */
    unsigned int mc_bgn;  /* +0 */
    unsigned int mc_end;  /* +4 */
    short unsigned int port_bgn;  /* +8 */
    short unsigned int port_end;  /* +10 */
};
#endif

#ifndef TWCTAG__twcanon_da884_DEFINED
#define TWCTAG__twcanon_da884_DEFINED
struct _twcanon_da884 {  /* ../I2jGstLib/TwcTsMpe.h:24 */
    short unsigned int pid;  /* +0 */
    int maxUdpLen;  /* +4 */
    TwcTsMpeFilter * filters;  /* +8 */
    int numFilters;  /* +12 */
    int expCc;  /* +16 */
    int tpPktRem;  /* +20 */
    unsigned int srcIp;  /* +24 */
    unsigned int dstIp;  /* +28 */
    short unsigned int dstPort;  /* +32 */
    short int udpLen;  /* +34 */
    int udpRem;  /* +36 */
    unsigned char * udpBuf;  /* +40 */
    unsigned char hdrs[64];  /* +44 */
    int numTpPkts;  /* +108 */
    int numTpCcErrors;  /* +112 */
    int numIncomplete;  /* +116 */
    int numBadLen;  /* +120 */
    int numCcErrors;  /* +124 */
    int numGoodUdpPkts;  /* +128 */
};
#endif

#ifndef TWCTAG__twcanon_daa17_DEFINED
#define TWCTAG__twcanon_daa17_DEFINED
struct _twcanon_daa17 {  /* ../I2jGstLib/TwcTsMpe.h:81 */
    int sockTxBufLen;  /* +0 */
    int ttl;  /* +4 */
    int sock;  /* +8 */
    int numGoodTx;  /* +12 */
    int bitsGoodTx;  /* +16 */
    GHashTable * destStats;  /* +20 */
};
#endif

#ifndef TWCTAG__twcanon_daaa3_DEFINED
#define TWCTAG__twcanon_daaa3_DEFINED
struct _twcanon_daaa3 {  /* ../I2jGstLib/TwcTsMpe.h:128 */
    const char * fileName;  /* +0 */
    FILE * file;  /* +4 */
    int hdrSent;  /* +8 */
};
#endif

#ifndef TWCTAG__twcanon_e01df_DEFINED
#define TWCTAG__twcanon_e01df_DEFINED
struct _twcanon_e01df {  /* ../I2jGstLib/TwcTsMpe.h:119 */
    int numPkts;  /* +0 */
    gint64 numBytes;  /* +8 */
};
#endif

#ifndef TWCTAG__twcanon_e027c_DEFINED
#define TWCTAG__twcanon_e027c_DEFINED
struct _twcanon_e027c {  /* ../I2jGstLib/TwcTsMpe.c:70 */
    unsigned char verLen;  /* +0 */
    unsigned char dscp;  /* +1 */
    unsigned char len[2];  /* +2 */
    unsigned char id[2];  /* +4 */
    unsigned char flagsFo[2];  /* +6 */
    unsigned char ttl;  /* +8 */
    unsigned char proto;  /* +9 */
    unsigned char hCheck[2];  /* +10 */
    unsigned char srcAddr[4];  /* +12 */
    unsigned char dstAddr[4];  /* +16 */
};
#endif

#ifndef TWCTAG__twcanon_e035b_DEFINED
#define TWCTAG__twcanon_e035b_DEFINED
struct _twcanon_e035b {  /* ../I2jGstLib/TwcTsMpe.c:90 */
    unsigned char srcPort[2];  /* +0 */
    unsigned char dstPort[2];  /* +2 */
    unsigned char len[2];  /* +4 */
    unsigned char checkSum[2];  /* +6 */
};
#endif

#ifndef TWCTAG__twcanon_e03c0_DEFINED
#define TWCTAG__twcanon_e03c0_DEFINED
struct _twcanon_e03c0 {  /* ../I2jGstLib/TwcTsMpe.c:101 */
    unsigned char tpHdr[4];  /* +0 */
    unsigned char sof;  /* +4 */
    unsigned char ethDst[6];  /* +5 */
    unsigned char ethSrc[6];  /* +11 */
    TwcTsMpe_IpHdr ipHdr;  /* +17 */
    TwcTsMpe_UdpHdr udpHdr;  /* +37 */
};
#endif

#ifndef TWCTAG__twcanon_e044f_DEFINED
#define TWCTAG__twcanon_e044f_DEFINED
struct _twcanon_e044f {  /* ../I2jGstLib/TwcTsMpe.c:520 */
    char * key;  /* +0 */
    TwcTsMpeTxDestStats * s;  /* +4 */
};
#endif



#ifndef TWCTAG__twcanon_e05cb_DEFINED
#define TWCTAG__twcanon_e05cb_DEFINED
struct _twcanon_e05cb {  /* ../I2jGstLib/TwcTsMpe.c:677 */
    pcaprec_hdr_t h1;  /* +0 */
    guint8 mac_dst[6];  /* +16 */
    guint8 mac_src[6];  /* +22 */
    guint8 eth_typ[2];  /* +28 */
    TwcTsMpe_IpHdr ip_hdr;  /* +30 */
    TwcTsMpe_UdpHdr udp_hdr;  /* +50 */
};
#endif













/* ---- public API (DWARF decl lines in comments) ---- */

extern void TwcTsMpePcapTx_Init(TwcTsMpePcapTx * self, int option, const char * fileName);  /* ../I2jGstLib/TwcTsMpe.c:640 */
extern void TwcTsMpePcapTx_SendUdp(TwcTsMpePcapTx * self, TwcTsMpeUdp * udp);  /* ../I2jGstLib/TwcTsMpe.c:687 */
extern int TwcTsMpePcapTx_Start(TwcTsMpePcapTx * self);  /* ../I2jGstLib/TwcTsMpe.c:652 */
extern void TwcTsMpePcapTx_Stop(TwcTsMpePcapTx * self);  /* ../I2jGstLib/TwcTsMpe.c:662 */
extern void TwcTsMpeTx_DestStatsEnable(TwcTsMpeTx * self, gboolean enable);  /* ../I2jGstLib/TwcTsMpe.c:591 */
extern void TwcTsMpeTx_Dump(TwcTsMpeTx * self);  /* ../I2jGstLib/TwcTsMpe.c:535 */
extern void TwcTsMpeTx_Init(TwcTsMpeTx * self, int sockTxBufLen, int ttl);  /* ../I2jGstLib/TwcTsMpe.c:338 */
extern void TwcTsMpeTx_SendUdp(TwcTsMpeTx * self, TwcTsMpeUdp * udp, guint16 pid);  /* ../I2jGstLib/TwcTsMpe.c:465 */
extern int TwcTsMpeTx_Start(TwcTsMpeTx * self);  /* ../I2jGstLib/TwcTsMpe.c:352 */
extern void TwcTsMpeTx_Stop(TwcTsMpeTx * self);  /* ../I2jGstLib/TwcTsMpe.c:453 */
extern void TwcTsMpeUdp_Destroy(TwcTsMpeUdp * self);  /* ../I2jGstLib/TwcTsMpe.c:134 */
extern void TwcTsMpeUdp_Dump(TwcTsMpeUdp * self);  /* ../I2jGstLib/TwcTsMpe.c:301 */
extern int TwcTsMpeUdp_HandlePacket(TwcTsMpeUdp * self, unsigned char * p);  /* ../I2jGstLib/TwcTsMpe.c:158 */
extern void TwcTsMpeUdp_Init(TwcTsMpeUdp * self, guint16 pid, int maxUdpLen);  /* ../I2jGstLib/TwcTsMpe.c:118 */
extern void TwcTsMpeUdp_SetFilters(TwcTsMpeUdp * self, TwcTsMpeFilter * filters, int numFilters);  /* ../I2jGstLib/TwcTsMpe.c:146 */

/* File-static in the original build (defined in TwcTsMpe.c, not exported):
 *   TwcTsMpeTx_Se_Compare
 */
