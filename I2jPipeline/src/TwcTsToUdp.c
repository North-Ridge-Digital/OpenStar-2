/* TwcTsToUdp.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jGstLib/TwcTsToUdp.c
 *
 * PURPOSE: receive-side TS -> UDP bridge for TWC "Star Data" (see
 * PipelineTs2.cfg / "Use TS2 to receive Star Data"): takes a raw 188-byte TS
 * byte stream, keeps per-PID continuity accounting, and reassembles the UDP
 * datagrams that are MPE-style-encapsulated on ONE designated PID:
 *   - PUSI packet:  dst IP at offset 33 (4 B big-endian), dst port at 39,
 *                   UDP length at 41 (big-endian; value includes the 8-byte
 *                   UDP header), payload at 45 (up to 143 bytes).
 *   - continuation: payload at offset 4 (up to 184 bytes).
 * Completed datagrams go out a Winsock SOCK_DGRAM socket to (dstIp,dstPort).
 *
 * KEY STRUCTURES: TwcTsToUdp (include/TwcTsToUdp.h).  Per-PID globals (8192
 * entries each): CcLast (signed char, last CC, -1 unseen), CcDoCheck (per-PID
 * error accounting switch), CcErrs / Packets (int counters).  Debug statics:
 * downCtr_47154 / dpiPid_47155 for the simDpi packet injector and the 188-byte
 * test-packet template _data_start__ (DATA TABLE, contents not recovered).
 *
 * GStreamer hook-in: none (fed by the TS source elements' raw byte path).
 *
 * TRACEABILITY: raw output decomp_raw/hd/TwcTsToUdp.c; address comments per
 * function.  The packet loop's goto structure (lbl_partial/lbl_lost_synch/
 * lbl_next_packet) follows the decompilation exactly.
 */

#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glib.h>
#include "TwcTsToUdp.h"

#define NUM_PIDS 0x2000     /* 8192 PIDs */
#define TS_SYNC   71        /* 0x47 */
#define TS_LEN    188

/* IP-address byte extracts for the "lastDst" print (IDA names); the MinGW
 * HIBYTE (windef.h) is a 16-bit variant, so redefine locally. */
#undef  HIBYTE
#define HIBYTE(x) ((unsigned)(((x) >> 24) & 0xFF))
#define BYTE2(x)  ((unsigned)(((x) >> 16) & 0xFF))
#define BYTE1(x)  ((unsigned)(((x) >>  8) & 0xFF))

/* Per-PID continuity state / statistics (file-scope in the original). */
static signed char CcLast[NUM_PIDS];     /* last CC per PID, -1 = unseen */
static int         CcDoCheck[NUM_PIDS];  /* per-PID numTpCcErrors switch */
static int         CcErrs[NUM_PIDS];     /* per-PID CC error count */
static int         Packets[NUM_PIDS];    /* per-PID packet count */

/* simDpi injector state (DWARF statics). */
static int downCtr_47154 = 360000;   /* inject on 1/360000 null packets */
static int dpiPid_47155  = 220;      /* fake DPI PID, cycles 220..221 */

/* 188-byte test packet template used by simDpi: the first object of the
 * original's .data (0x48d000, hence IDA's label _data_start__; it has no
 * DWARF variable entry).  Contents read from the exe: 35 header bytes, the
 * rest 0xff stuffing.  The first 45 bytes overlay TwcTsToUdpTestFrame
 * (TS hdr + eth + IP + UDP headers).  INFERRED: the original name. */
static unsigned char _data_start__[TS_LEN] = {
  0x47, 0x60, 0xdc, 0x10, 0x00, 0xfc, 0x30, 0x1b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x05, 0x62, 0x00, 0x00, 0xe0, 0x7f, 0xdf, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x9b, 0x79, 0xd1, 0x70,
  [35 ... TS_LEN - 1] = 0xff
};

/* ===========================================================================
 * FUNCTION : TwcTsToUdp_Init
 * ADDRESS  : 0x00402de8 .. 0x00402e57   (IDA ea 0x402de8)
 * SOURCE   : ../I2jGstLib/TwcTsToUdp.c:184
 * SUMMARY  : Init state, reset the per-PID CC tables, size the socket buffers
 *            (20 datagrams) and allocate the reassembly buffer.  Returns 0.
 * ========================================================================= */
int TwcTsToUdp_Init(TwcTsToUdp *self, unsigned short pid, int maxUdpLen)
{
    memset(self, 0, sizeof(TwcTsToUdp));
    memset(CcLast, 0xFF, sizeof(CcLast));    /* all -1: unseen */
    memset(CcDoCheck, 1, sizeof(CcDoCheck)); /* checks enabled by default */
    self->pid = pid;
    self->maxUdpLen = maxUdpLen;
    self->sockTxBufLen = 20 * maxUdpLen;
    self->ttl = 0;
    self->sock = -1;
    self->udpBuf = (unsigned char *)malloc(maxUdpLen);
    return 0;
}

/* ===========================================================================
 * FUNCTION : TwcTsToUdp_CcCheck
 * ADDRESS  : 0x00402e58 .. 0x00402e68   (IDA ea 0x402e58)
 * SOURCE   : ../I2jGstLib/TwcTsToUdp.c:207
 * SUMMARY  : Enable/disable numTpCcErrors accounting for one PID.
 * ========================================================================= */
void TwcTsToUdp_CcCheck(TwcTsToUdp *self, unsigned short pid, int doCheck)
{
    (void)self;
    CcDoCheck[pid] = doCheck;
}

/* ===========================================================================
 * FUNCTION : TwcTsToUdp_Destroy
 * ADDRESS  : 0x00402e68 .. 0x00402eab   (IDA ea 0x402e68)
 * SOURCE   : ../I2jGstLib/TwcTsToUdp.c:215
 * SUMMARY  : Close the socket and free the reassembly buffer.  Returns 0.
 * ========================================================================= */
int TwcTsToUdp_Destroy(TwcTsToUdp *self)
{
    if (self->sock != -1) {
        closesocket(self->sock);
        self->sock = -1;
    }
    if (self->udpBuf != NULL) {
        free(self->udpBuf);
        self->udpBuf = NULL;
    }
    return 0;
}

/* ===========================================================================
 * FUNCTION : TwcTsToUdp_Open
 * ADDRESS  : 0x00402eac .. 0x0040305f   (IDA ea 0x402eac)
 * SOURCE   : ../I2jGstLib/TwcTsToUdp.c:231
 * SUMMARY  : WSAStartup + UDP socket with SO_SNDBUF, SO_BROADCAST and the
 *            multicast/TTL options.  0 ok; -1 socket() fail, -2 SO_SNDBUF,
 *            -3 SO_BROADCAST, -4 TTL option fail.  Fatally exits if
 *            WSAStartup fails.
 * ========================================================================= */
int TwcTsToUdp_Open(TwcTsToUdp *self)
{
    SOCKET    s;
    u_long    bc_val[4];
    WSADATA   wsaData;

    if (self->sock != -1) {
        closesocket(self->sock);
        self->sock = -1;
    }
    if (WSAStartup(0x0002 /* MAKEWORD(2,0) */, &wsaData) != 0) {
        fwrite("WSAStartup() failed", 1, 0x13, stderr);
        exit(1);
    }
    s = socket(AF_INET, SOCK_DGRAM, 0);
    self->sock = (int)s;
    if (s == INVALID_SOCKET)
        return -1;
    if (setsockopt(s, SOL_SOCKET, SO_SNDBUF, (const char *)&self->sockTxBufLen, 4) != 0)
        return -2;
    bc_val[0] = 1;
    if (setsockopt(self->sock, SOL_SOCKET, SO_BROADCAST, (const char *)bc_val, 4) < 0)
        return -3;
    if (setsockopt(self->sock, IPPROTO_IP, IP_MULTICAST_TTL, (const char *)&self->ttl, 4) < 0
        || setsockopt(self->sock, IPPROTO_IP, IP_TTL, (const char *)&self->ttl, 4) < 0)
        return -4;
    return 0;
}

/* ===========================================================================
 * FUNCTION : TwcTsToUdp_Close
 * ADDRESS  : 0x00403060 .. 0x0040308d   (IDA ea 0x403060)
 * SOURCE   : ../I2jGstLib/TwcTsToUdp.c:284
 * SUMMARY  : Close the socket.  Returns 0.
 * ========================================================================= */
int TwcTsToUdp_Close(TwcTsToUdp *self)
{
    if (self->sock != -1) {
        closesocket(self->sock);
        self->sock = -1;
    }
    return 0;
}

/* ===========================================================================
 * FUNCTION : TwcTsToUdp_ProcessTp
 * ADDRESS  : 0x00403090 .. 0x00403547   (IDA ea 0x403090)
 * SOURCE   : ../I2jGstLib/TwcTsToUdp.c:297
 * SUMMARY  : Feed one block of TS bytes: (re)sync on 0x47, run the debug
 *            killPkts/simDpi injectors, account continuity counters per PID,
 *            and reassemble+send UDP datagrams carried on self->pid.
 * NOTES    : byte offsets of the encapsulation are documented in the file
 *            header.  killPkts > 0 rewrites N packets as PID-0x1FFF nulls (test
 *            loss injection); killPkts < 0 sleeps -killPkts ms once.
 * ========================================================================= */
void TwcTsToUdp_ProcessTp(TwcTsToUdp *self, unsigned char *tp, int tpLen)
{
    unsigned char *p     = tp;      /* raw v3: resync/scan position */
    unsigned char *p2;              /* raw p: bytes after the current packet */
    unsigned char *tpPkt;           /* current 188-byte packet */
    unsigned char *v8;              /* packet being processed in the walk */
    int            v26;             /* bytes remaining after the current packet */
    int            v7;              /* bytes still needed to fill tpPkt */
    int            tpPktRem = self->tpPktRem;
    short          pid;
    unsigned char  teiPusi;         /* byte1 high bits: TEI(0x80)/PUSI(0x40) */
    unsigned char  ccByte;
    signed char    lastCc;
    int            killPkts;
    int            pktCc, udpRem, copyLen, maxCopy, skip, fill;
    unsigned char *payPtr;
    gboolean       done;
    SOCKADDR_IN    addr;
    unsigned char  testData[TS_LEN];

    if (tpPktRem == 0)
        goto lbl_new_stream;        /* nothing pending: tpLen spans from p */

    /* complete a partially received packet first */
    fill = (tpPktRem <= tpLen) ? tpPktRem : tpLen;
    memcpy(&self->tpPkt[TS_LEN - tpPktRem], tp, fill);
    p2 = &tp[fill];
    v26 = tpLen - fill;
    v7 = tpPktRem - fill;
    if (v7 != 0)
        goto lbl_store_partial;     /* still incomplete */
    tpPkt = self->tpPkt;

    while (1) {                     /* raw loop A: examine packet at tpPkt */
        if (*tpPkt == TS_SYNC) {
            v8 = tpPkt;
            while (1) {             /* raw loop B: walk synced packets */

                /* --- header parse --------------------------------------- */
                teiPusi = (unsigned char)(_byteswap_ushort(*(unsigned short *)(v8 + 1)) >> 8);
                pid = (short)(_byteswap_ushort(*(unsigned short *)(v8 + 1)) & 0x1FFF);
                ++self->numTpPkts;

                /* --- debug: kill/stall injection ------------------------ */
                killPkts = self->killPkts;
                if (killPkts != 0) {
                    if (killPkts < 0) {
                        Sleep((DWORD)(-killPkts));      /* one-shot stall */
                        self->killPkts = 0;
                    } else {
                        self->killPkts = killPkts - 1;  /* rewrite as null pkt */
                        v8[0] = TS_SYNC;
                        v8[1] = 31;
                        v8[2] = (unsigned char)-1;
                        v8[3] = (v8[3] & 0xF) | 0x10;
                    }
                }

                /* --- debug: simulated DPI injection -------------------- */
                if (self->simDpi != 0) {
                    memcpy(testData, _data_start__, sizeof(testData));
                    if (--downCtr_47154 == 0) {
                        downCtr_47154 = 360000;
                        if (pid == 0x1FFF) {
                            g_printerr("Simulating DPI\n");
                            memcpy(v8, testData, TS_LEN);
                            v8[2] = (unsigned char)dpiPid_47155;
                            dpiPid_47155 = (dpiPid_47155 + 1 < 222)
                                           ? dpiPid_47155 + 1 : 220;
                        } else {
                            downCtr_47154 = 1;          /* retry on next null */
                        }
                    }
                }

                /* --- per-PID continuity accounting --------------------- */
                ccByte = v8[3];
                if (pid != 0x1FFF) {
                    lastCc = CcLast[pid];
                    if ((ccByte & 0x10) != 0) {          /* payload present */
                        if ((ccByte & 0xF) != ((lastCc + 1) & 0xF) && lastCc >= 0) {
                            ++CcErrs[pid];
                            if (CcDoCheck[pid] != 0 && v8[4] != 0 && v8[5] != 0xFC)
                                ++self->numTpCcErrors;
                        }
                        CcLast[pid] = (signed char)(ccByte & 0xF);
                    }
                }
                ++Packets[pid];

                if (self->pid != pid)
                    goto lbl_next;                       /* not our data PID */

                /* --- UDP datagram extraction / reassembly --------------- */
                pktCc = v8[3] & 0xF;
                if ((teiPusi & 0x40) != 0) {
                    /* PUSI: new datagram header at fixed offsets */
                    if (self->udpRem != 0)
                        ++self->numIncomplete;           /* previous datagram lost */
                    self->dstIp   = _byteswap_ulong(*(unsigned int *)(v8 + 33));
                    self->dstPort = _byteswap_ushort(*(unsigned short *)(v8 + 39));
                    udpRem = (v8[42] | (v8[41] << 8)) - 8;
                    if (udpRem < 0 || udpRem > self->maxUdpLen) {
                        ++self->numBadLen;
                        self->udpRem = 0;
                        self->expCc = (pktCc + 1) & 0xF;
                        goto lbl_next;
                    }
                    self->udpLen = (short)(_byteswap_ushort(*(unsigned short *)(v8 + 41)) - 8);
                    self->udpRem = udpRem;
                    payPtr = v8 + 45;
                    maxCopy = 143;
                } else {
                    /* continuation: datagram CC must be continuous */
                    udpRem = self->udpRem;
                    if (udpRem != 0 && pktCc != self->expCc) {
                        ++self->numCcErrors;
                        self->udpRem = 0;
                        udpRem = 0;
                    }
                    payPtr = v8 + 4;
                    maxCopy = 184;
                }
                self->expCc = (pktCc + 1) & 0xF;
                if (udpRem == 0)
                    goto lbl_next;
                copyLen = (udpRem <= maxCopy) ? udpRem : maxCopy;
                memcpy(&self->udpBuf[self->udpLen - udpRem], payPtr, copyLen);
                done = (self->udpRem == copyLen);
                self->udpRem -= copyLen;
                if (!done)
                    goto lbl_next;

                /* --- datagram complete: transmit ------------------------ */
                addr.sin_family = AF_INET;
                addr.sin_port = htons(self->dstPort);
                addr.sin_addr.S_un.S_addr = htonl(self->dstIp);
                if (sendto(self->sock, (const char *)self->udpBuf, self->udpLen, 0,
                           (const struct sockaddr *)&addr, 16) >= 0) {
                    ++self->numGoodTx;
                    self->bitsGoodTx += 8 * self->udpLen;
                }
                if (self->dstPort == 7777)
                    ++self->num7777;
                ++self->numGoodUdpPkts;

lbl_next:
                if (v26 <= TS_LEN - 1) {
                    /* last whole packet of this block: stash any remainder */
                    if (v26 != 0) {
                        memcpy(self->tpPkt, p2, v26);
                        self->tpPktRem = TS_LEN - v26;
                    } else {
                        self->tpPktRem = 0;
                    }
                    return;
                }
lbl_advance:
                p  = p2 + TS_LEN;
                v26 -= TS_LEN;
                v8 = p2;
                if (*p2 != TS_SYNC)
                    goto lbl_lost_synch;
                p2 += TS_LEN;
            }
        }
        p = p2;                     /* current packet not synced */
lbl_lost_synch:
        ++self->numLostSynch;
        self->tpPktRem = 0;
        if (v26 <= 0)
            return;
        if (*p != TS_SYNC)
            break;                  /* scan for the next sync byte */
        skip = 0;
lbl_resynced:
        tpLen = v26 - skip;
lbl_new_stream:
        if (tpLen <= TS_LEN - 1) {
            memcpy(self->tpPkt, p, tpLen);
            v7 = TS_LEN - tpLen;
lbl_store_partial:
            self->tpPktRem = v7;
            return;
        }
        tpPkt = p;
        p2 = p + TS_LEN;
        v26 = tpLen - TS_LEN;
    }

    /* sync lost mid-block: walk forward byte-wise until 0x47 (raw post-loop) */
    {
        unsigned char *scan = p + 1;
        skip = 0;
        while (++skip != v26) {
            p = scan++;
            if (*p == TS_SYNC)
                goto lbl_resynced;
        }
    }
}

/* ===========================================================================
 * FUNCTION : TwcTsToUdp_Dump
 * ADDRESS  : 0x00403548 .. 0x004036e8   (IDA ea 0x403548)
 * SOURCE   : ../I2jGstLib/TwcTsToUdp.c:599
 * SUMMARY  : Print the forwarder state + counters, then the per-PID packet/CC
 *            table for every PID seen (CcLast != -1), clearing CcErrs as it
 *            goes (delta reporting).
 * ========================================================================= */
void TwcTsToUdp_Dump(TwcTsToUdp *self)
{
    int i;

    g_print("pid             %d\n", self->pid);
    g_print("maxUdpLen       %d\n", self->maxUdpLen);
    g_print("sockTxBufLen    %d\n", self->sockTxBufLen);
    g_print("ttl             %d\n", self->ttl);
    g_print("sock            %d\n", self->sock);
    g_print("numTpPkts       %d\n", self->numTpPkts);
    g_print("numGoodUdpPkts  %d\n", self->numGoodUdpPkts);
    g_print("numGoodTx       %d\n", self->numGoodTx);
    g_print("numLostSynch    %d\n", self->numLostSynch);
    g_print("numCcErrors     %d\n", self->numCcErrors);
    g_print("numIncomplete   %d\n", self->numIncomplete);
    g_print("numBadLen       %d\n", self->numBadLen);
    g_print("num7777         %d\n", self->num7777);
    g_print("lastDst         %d.%d.%d.%d:%d\n",
            (int)HIBYTE(self->dstIp), (int)BYTE2(self->dstIp),
            (int)BYTE1(self->dstIp), (int)(guint8)self->dstIp,
            self->dstPort);
    for (i = 0; i != NUM_PIDS; ++i) {
        if (CcLast[i] != -1) {
            g_print("PID %4d, Packets %9d, CC Errs %d\n", i, Packets[i], CcErrs[i]);
            CcErrs[i] = 0;
        }
    }
}
