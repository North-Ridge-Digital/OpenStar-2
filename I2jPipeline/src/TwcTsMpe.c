/* ===========================================================================
 * TwcTsMpe.c -- TwcTsMpeUdp/TwcTsMpeTx/TwcTsMpePcapTx: MPE-over-TS UDP datagram reassembly, UDP re-transmission and PCAP capture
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
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/TwcTsMpe.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcTsMpe.c
 * ========================================================================= */

#include <glib.h>
#include <winsock2.h>
#include <stdio.h>
#include <string.h>   /* memcpy, memset */
#include "TwcTsMpe.h"

/* ---- file-static functions (forward declarations) ---- */

static int TwcTsMpeTx_Se_Compare(const void * * l_, const void * * r_);  /* ../I2jGstLib/TwcTsMpe.c:527 */

/* ===========================================================================
 * FUNCTION : TwcTsMpeTx_Se_Compare
 * ADDRESS  : 0x0043da8c .. 0x0043daa5   (IDA ea 0x43da8c)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:527   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe067a
 * STATUS   : ok (hexrays)
 * SUMMARY  : qsort comparator over destination stat entries (by address/port)
 * ========================================================================= */
static int TwcTsMpeTx_Se_Compare(const void * * l_, const void * * r_)
{
  return strcmp(*(const char **)l_, *(const char **)r_);
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeUdp_Init
 * ADDRESS  : 0x0043daa8 .. 0x0043dadb   (IDA ea 0x43daa8)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:118   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe06f5
 * STATUS   : ok (hexrays)
 * SUMMARY  : init a reassembly slot for one PID (max datagram maxUdpLen), zero its counters
 * ========================================================================= */
void TwcTsMpeUdp_Init(TwcTsMpeUdp * self, guint16 pid, int maxUdpLen)
{
  memset(self, 0, sizeof(TwcTsMpeUdp));
  self->pid = pid;
  self->maxUdpLen = maxUdpLen;
  self->udpBuf = (guint8 *)malloc(maxUdpLen);
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeUdp_Destroy
 * ADDRESS  : 0x0043dadc .. 0x0043daff   (IDA ea 0x43dadc)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:134   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe075f
 * STATUS   : ok (hexrays)
 * SUMMARY  : free the reassembly buffer and counters of one slot
 * ========================================================================= */
void TwcTsMpeUdp_Destroy(TwcTsMpeUdp * self)
{
  if ( self->udpBuf != NULL )
  {
    free(self->udpBuf);
    self->udpBuf = NULL;
  }
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeUdp_SetFilters
 * ADDRESS  : 0x0043db00 .. 0x0043db13   (IDA ea 0x43db00)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:146   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe07a1
 * STATUS   : ok (hexrays)
 * SUMMARY  : attach the TwcTsMpeFilter acceptance table (numFilters entries)
 * ========================================================================= */
void TwcTsMpeUdp_SetFilters(TwcTsMpeUdp * self, TwcTsMpeFilter * filters, int numFilters)
{
  self->filters = filters;
  self->numFilters = numFilters;
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeUdp_HandlePacket
 * ADDRESS  : 0x0043db14 .. 0x0043dcb9   (IDA ea 0x43db14)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:158   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe07fc
 * STATUS   : ok (hexrays)
 * SUMMARY  : feed one TS packet of the PID: continuity/length checks, section reassembly, UDP header extraction; 1 = a good datagram was completed into self->udp
 * ========================================================================= */
int TwcTsMpeUdp_HandlePacket(TwcTsMpeUdp * self, unsigned char * p)
{
  guint8 v3;
  unsigned int v4;
  guint16 v5;
  int numFilters;
  TwcTsMpeFilter *filters;
  int v8;
  int udpRem;
  char v10;
  guint8 *v11;
  signed int v12;
  int v13;
  int v14;
  guint8 cc; // [esp+0h] [ebp-20h]

  if ( *p != 71 )
    return 0;
  v3 = p[1];
  ++self->numTpPkts;
  cc = p[3] & 0xF;
  if ( (v3 & 0x40) != 0 )
  {
    if ( self->udpRem != 0 )
      ++self->numIncomplete;
    self->srcIp = _byteswap_ulong(*(guint32 *)(p + 29));
    v4 = _byteswap_ulong(*(guint32 *)(p + 33));
    self->dstIp = v4;
    v5 = _byteswap_ushort(*(guint16 *)(p + 39));
    self->dstPort = v5;
    numFilters = self->numFilters;
    if ( numFilters > 0 )
    {
      filters = self->filters;
      v8 = 0;
      while ( v4 < filters->mc_bgn || v4 > filters->mc_end || v5 < filters->port_bgn || v5 > filters->port_end )
      {
        ++v8;
        ++filters;
        if ( v8 == numFilters )
          return 0;
      }
      if ( v8 == numFilters )
        return 0;
    }
    v14 = (p[42] | (p[41] << 8)) - 8;
    if ( v14 < 0 || v14 > self->maxUdpLen )
    {
      ++self->numBadLen;
      self->udpRem = 0;
      self->expCc = (cc + 1) & 0xF;
      return 0;
    }
    self->udpLen = _byteswap_ushort(*(guint16 *)(p + 41)) - 8;
    self->udpRem = v14;
    memcpy(self->hdrs, p, 0x2Du);
    v11 = p + 45;
    udpRem = v14;
    v10 = cc;
    v12 = 143;
  }
  else
  {
    udpRem = self->udpRem;
    v10 = p[3] & 0xF;
    if ( udpRem != 0 && cc != self->expCc )
    {
      /* MPE sections ride in TS packets of self->pid; the counter names are the DWARF fields (see include/TwcTsMpe.h) */
      ++self->numCcErrors;
      self->udpRem = 0;
      udpRem = 0;
    }
    v11 = p + 4;
    v12 = 184;
  }
  self->expCc = (v10 + 1) & 0xF;
  if ( udpRem == 0 )
    return 0;
  if ( udpRem <= v12 )
    v12 = udpRem;
  memcpy(&self->udpBuf[self->udpLen - udpRem], v11, v12);
  v13 = self->udpRem - v12;
  self->udpRem = v13;
  if ( v13 != 0 )
    return 0;
  ++self->numGoodUdpPkts;
  return 1;
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeUdp_Dump
 * ADDRESS  : 0x0043dcbc .. 0x0043ddd7   (IDA ea 0x43dcbc)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:301   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe090c
 * STATUS   : ok (hexrays)
 * SUMMARY  : print the pid/maxUdpLen/counter stat block (and last src/dst)
 * ========================================================================= */
void TwcTsMpeUdp_Dump(TwcTsMpeUdp * self)
{
  g_print("\n");
  g_print("pid             %d\n", self->pid);
  g_print("maxUdpLen       %d\n", self->maxUdpLen);
  g_print("numTpPkts       %d\n", self->numTpPkts);
  g_print("numGoodUdpPkts  %d\n", self->numGoodUdpPkts);
  g_print("numCcErrors     %d\n", self->numCcErrors);
  g_print("numIncomplete   %d\n", self->numIncomplete);
  g_print("numBadLen       %d\n", self->numBadLen);
  g_print(
    "lastSrc         %d.%d.%d.%d\n",
    (guint8)(self->srcIp >> 24),
    (guint8)(self->srcIp >> 16),
    (guint8)(self->srcIp >> 8),
    (guint8)self->srcIp);
  g_print(
    "lastDst         %d.%d.%d.%d:%d\n",
    (guint8)(self->dstIp >> 24),
    (guint8)(self->dstIp >> 16),
    (guint8)(self->dstIp >> 8),
    (guint8)self->dstIp,
    self->dstPort);
  g_print("\n");
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeTx_Init
 * ADDRESS  : 0x0043ddd8 .. 0x0043ddfe   (IDA ea 0x43ddd8)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:338   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe0a3e
 * STATUS   : ok (hexrays)
 * SUMMARY  : init a UDP sender: socket buffer size + TTL config slots
 * ========================================================================= */
void TwcTsMpeTx_Init(TwcTsMpeTx * self, int sockTxBufLen, int ttl)
{
  memset(self, 0, sizeof(TwcTsMpeTx));
  self->sockTxBufLen = sockTxBufLen;
  self->ttl = ttl;
  self->sock = -1;
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeTx_Start
 * ADDRESS  : 0x0043de00 .. 0x0043e04d   (IDA ea 0x43de00)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:352   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe0ac1
 * STATUS   : ok (hexrays)
 * SUMMARY  : WSAStartup + create/configure the UDP socket (ttl, mc ttl, broadcast, sockTxBufLen); 0 on success
 * ========================================================================= */
int TwcTsMpeTx_Start(TwcTsMpeTx * self)
{
  SOCKET s;
  int Error;
  unsigned int bc_val[4]; // [esp+20h] [ebp-1BCh]
  struct sockaddr_in addr; // [esp+30h] [ebp-1ACh]
  WSADATA wsaData; // [esp+40h] [ebp-19Ch]

  if ( self->sock != -1 )
  {
    closesocket(self->sock);
    self->sock = -1;
  }
  if ( WSAStartup(0x202u, &wsaData) != 0 )
  {
    g_printerr("TwcTsMpe: WSAStartup() failed");
    exit(1);
  }
  s = socket(2, 2, 17);
  self->sock = s;
  if ( s == -1 )
    return -1;
  if ( setsockopt(s, 0xFFFF, 4097, (const char *)self, 4) != 0 )
  {
    g_printerr("TwcTsMpe: Can't set socket buffer size\n");
    return -2;
  }
  else
  {
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(0);
    /* IP_MULTICAST_IF = loopback interface */
    if ( setsockopt(self->sock, 0, 9, (const char *)&addr.sin_addr, 4) != 0 )
    {
      Error = WSAGetLastError();
      g_printerr("TwcTsMpe: ERROR if dest %d.\n", Error);
    }
    bc_val[0] = 1;
    if ( setsockopt(self->sock, 0xFFFF, 32, (const char *)bc_val, 4) < 0 )
    {
      g_printerr("TwcTsMpe: Error setting broadcast\n");
      return -3;
    }
    else
    {
      if ( self->ttl < 0 )
        return 0;
      if ( setsockopt(self->sock, 0, 10, (const char *)&self->ttl, 4) < 0 )
      {
        g_printerr("TwcTsMpe: Error setting mc ttl\n");
        return -4;
      }
      else
      {
        if ( setsockopt(self->sock, 0, 4, (const char *)&self->ttl, 4) >= 0 )
          return 0;
        g_printerr("TwcTsMpe: Error setting ttl\n");
        return -4;
      }
    }
  }
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeTx_Stop
 * ADDRESS  : 0x0043e050 .. 0x0043e075   (IDA ea 0x43e050)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:453   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe0d6f
 * STATUS   : ok (hexrays)
 * SUMMARY  : tear the socket down
 * ========================================================================= */
void TwcTsMpeTx_Stop(TwcTsMpeTx * self)
{
  if ( self->sock != -1 )
  {
    closesocket(self->sock);
    self->sock = -1;
  }
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeTx_SendUdp
 * ADDRESS  : 0x0043e078 .. 0x0043e1cb   (IDA ea 0x43e078)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:465   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe0d97
 * STATUS   : ok (hexrays)
 * SUMMARY  : send one reassembled datagram to its destination, updating the per-destination stats for the given pid
 * ========================================================================= */
void TwcTsMpeTx_SendUdp(TwcTsMpeTx * self, TwcTsMpeUdp * udp, guint16 pid)
{
  int v3;
  int udpLen;
  int v5;
  int v6;
  struct sockaddr addr; // [esp+3Ch] [ebp-60h]
  char key[78]; // [esp+4Eh] [ebp-4Eh]

  memset(&addr, 0, sizeof(addr));
  addr.sa_family = 2;
  *(guint16 *)addr.sa_data = htons(udp->dstPort);
  *(guint32 *)&addr.sa_data[2] = htonl(udp->dstIp);
  v3 = sendto(self->sock, (const char *)udp->udpBuf, udp->udpLen, 0, &addr, 16);
  udpLen = udp->udpLen;
  if ( udpLen == v3 )
  {
    ++self->numGoodTx;
    self->bitsGoodTx += 8 * udpLen;
  }
  if ( self->destStats != NULL )
  {
    sprintf(
      key,
      "(%u):%d.%d.%d.%d:%d",
      pid,
      (guint8)(udp->dstIp >> 24),
      (guint8)(udp->dstIp >> 16),
      (guint8)(udp->dstIp >> 8),
      (guint8)udp->dstIp,
      udp->dstPort);
    v5 = g_hash_table_lookup(self->destStats, key);
    if ( v5 == 0 )
    {
      v5 = g_malloc0(16);
      v6 = g_strdup(key);
      g_hash_table_insert(self->destStats, v6, v5);
    }
    ++*(guint32 *)v5;
    *(guint64 *)(v5 + 8) += udp->udpLen;
  }
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeTx_Dump
 * ADDRESS  : 0x0043e1cc .. 0x0043e323   (IDA ea 0x43e1cc)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:535   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe0efa
 * STATUS   : ok (hexrays)
 * SUMMARY  : print the sender config + the 'Destinations:' per-endpoint table
 * ========================================================================= */
void TwcTsMpeTx_Dump(TwcTsMpeTx * self)
{
  int numOfElements, i;
  TwcTsMpeTx_Se *base, *se;
  char *key;
  TwcTsMpeTxDestStats *st;
  GHashTableIter iter;

  g_print("\n");
  g_print("sockTxBufLen    %d\n", self->sockTxBufLen);
  g_print("ttl             %d\n", self->ttl);
  g_print("sock            %d\n", self->sock);
  g_print("numGoodTx       %d\n", self->numGoodTx);
  if ( self->destStats != NULL )
  {
    numOfElements = g_hash_table_size(self->destStats);
    if ( numOfElements != 0 )
    {
      /* sort the (key, stats) pairs by key (TwcTsMpeTx_Se_Compare) */
      base = (TwcTsMpeTx_Se *)g_malloc0(8 * numOfElements);
      g_hash_table_iter_init(&iter, self->destStats);
      se = base;
      while ( g_hash_table_iter_next(&iter, (gpointer *)&key, (gpointer *)&st) != 0 )
      {
        se->key = key;
        se->s = st;
        ++se;
      }
      qsort(base, numOfElements, 8u, TwcTsMpeTx_Se_Compare);
      g_print("Destinations:\n");
      for ( i = 0; i < numOfElements; ++i )
        g_print("%25s %10u %6.1f\n",           /* key, packets, average bytes per packet */
                base[i].key, base[i].s->numPkts,
                (double)base[i].s->numBytes / (double)base[i].s->numPkts);
      g_free(base);
    }
  }
}

/* ===========================================================================
 * FUNCTION : TwcTsMpeTx_DestStatsEnable
 * ADDRESS  : 0x0043e324 .. 0x0043e376   (IDA ea 0x43e324)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:591   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe0faf
 * STATUS   : ok (hexrays)
 * ========================================================================= */
void TwcTsMpeTx_DestStatsEnable(TwcTsMpeTx * self, gboolean enable)
{
  GHashTable *destStats;

  destStats = self->destStats;
  if ( destStats != NULL )
  {
    self->destStats = NULL;
    g_hash_table_destroy(destStats);
  }
  if ( enable != 0 )
    self->destStats = (GHashTable *)g_hash_table_new_full(&g_str_hash, &g_str_equal, g_free, g_free);
}

/* ===========================================================================
 * FUNCTION : TwcTsMpePcapTx_Init
 * ADDRESS  : 0x0043e378 .. 0x0043e390   (IDA ea 0x43e378)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:640   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe1037
 * STATUS   : ok (hexrays)
 * SUMMARY  : open a PCAP capture file (option/filename) for the datagram tap
 * ========================================================================= */
void TwcTsMpePcapTx_Init(TwcTsMpePcapTx * self, int option, const char * fileName)
{
  memset(self, 0, sizeof(TwcTsMpePcapTx));
  self->fileName = fileName;
}

/* ===========================================================================
 * FUNCTION : TwcTsMpePcapTx_Start
 * ADDRESS  : 0x0043e390 .. 0x0043e3bb   (IDA ea 0x43e390)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:652   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe1099
 * STATUS   : ok (hexrays)
 * SUMMARY  : start capturing (0 on success)
 * ========================================================================= */
int TwcTsMpePcapTx_Start(TwcTsMpePcapTx * self)
{
  self->file = fopen(self->fileName, "wb");
  self->hdrSent = 0;
  return 0;
}

/* ===========================================================================
 * FUNCTION : TwcTsMpePcapTx_Stop
 * ADDRESS  : 0x0043e3bc .. 0x0043e3df   (IDA ea 0x43e3bc)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:662   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe10ed
 * STATUS   : ok (hexrays)
 * SUMMARY  : stop capturing / close the capture file
 * ========================================================================= */
void TwcTsMpePcapTx_Stop(TwcTsMpePcapTx * self)
{
  if ( self->file != NULL )
  {
    fclose(self->file);
    self->file = NULL;
  }
}

/* ===========================================================================
 * FUNCTION : TwcTsMpePcapTx_SendUdp
 * ADDRESS  : 0x0043e3e0 .. 0x0043e523   (IDA ea 0x43e3e0)
 * SOURCE   : ../I2jGstLib/TwcTsMpe.c:687   (CU ../I2jGstLib/TwcTsMpe.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe1131
 * STATUS   : ok (hexrays)
 * SUMMARY  : write one datagram to the PCAP file
 * ========================================================================= */
void TwcTsMpePcapTx_SendUdp(TwcTsMpePcapTx * self, TwcTsMpeUdp * udp)
{
  int v2;
  int v3;
  gint64 tv; // [esp+14h] [ebp-78h]
  int eth_typ; // [esp+1Ch] [ebp-70h] OVERLAPPED
  gint16 v6; // [esp+20h] [ebp-6Ch]
  gint16 v7; // [esp+22h] [ebp-6Ah]
  int v8; // [esp+24h] [ebp-68h]
  int v9; // [esp+28h] [ebp-64h]
  int v10; // [esp+2Ch] [ebp-60h]
  int v11; // [esp+30h] [ebp-5Ch]
  gint64 h_0; // [esp+34h] [ebp-58h]
  int len; // [esp+3Ch] [ebp-50h]
  int v14; // [esp+40h] [ebp-4Ch]
  int v15; // [esp+44h] [ebp-48h]
  gint16 v16; // [esp+48h] [ebp-44h]
  int v17; // [esp+4Ah] [ebp-42h]
  gint16 v18; // [esp+4Eh] [ebp-3Eh]
  gint16 v19; // [esp+50h] [ebp-3Ch]
  guint32 v20[14]; // [esp+52h] [ebp-3Ah]

  if ( self->hdrSent == 0 )
  {
    eth_typ = -1582119980;
    v6 = 2;
    v7 = 4;
    v8 = 0;
    v9 = 0;
    v10 = 1500;
    v11 = 1;
    fwrite(&eth_typ, 0x18u, 1u, self->file);
    self->hdrSent = 1;
  }
  strcpy((char *)&eth_typ, "\b");
  v2 = udp->udpLen + 42;
  g_get_current_time(&tv);
  h_0 = tv;
  len = v2;
  v14 = v2;
  v15 = *(guint32 *)&udp->hdrs[5];
  v16 = *(guint16 *)&udp->hdrs[9];
  v17 = *(guint32 *)&udp->hdrs[11];
  v18 = *(guint16 *)&udp->hdrs[15];
  v19 = eth_typ;
  memcpy(v20, &udp->hdrs[17], 0x14u);
  v3 = *(guint32 *)&udp->hdrs[41];
  v20[5] = *(guint32 *)&udp->hdrs[37];
  v20[6] = v3;
  fwrite(&h_0, 0x3Au, 1u, self->file);
  fwrite(udp->udpBuf, udp->udpLen, 1u, self->file);
}


/* [ARG-COUNT-NOT-RECOVERED] calls wrapped in an old-style () cast where the visible argument list contradicts the DWARF prototype: WSAStartup (scripts/group0_refine.py wrap_degenerate_calls) */
