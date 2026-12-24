/* UdpMcTester.c -- multicast UDP / MPEG-TS line tester ("UdpMcTester R12").
 *
 * Reconstruction of E:\Program Files (x86)\TWC\UdpMcTester\UdpMcTester.exe
 * (14,336 bytes, PE timestamp 0x5220B3AB = 2013-08-30 15:00:59 UTC, VS2010 SP1 Release,
 * /MD MSVCR100.dll; PDB path
 * C:\WeatherChannel\src\6.0.0\i2Jr\pc\src\apps\prod\utils\UdpMcTester\Release\UdpMcTester.pdb).
 * Raw export: decomp_native/UdpMcTester/UdpMcTester.c (IDA 9.4 / Hex-Rays).
 *
 * Three modes (first letter of the mode word decides: t/r/s):
 *   tx      generate 1316-byte datagrams of seven 188-byte TS packets on
 *           PID 0x1FEE with running continuity counters and a 32-bit
 *           datagram sequence number at packet offset 4, rate-limited;
 *   rx      join the group (optionally source-specific), check TS
 *           continuity per PID, report "CC error", "Missed %d frames"
 *           (from the 0x1FEE sequence numbers) and the received rate;
 *   stream  play a .ts file at a given rate (double-buffered reader thread,
 *           -seek <pct> start point, rewinds to it at end of file).
 * Shipped scripts: EthBurnInTx.bat / EthBurnInRx.bat (TS_Out -> TS_In cable
 * burn-in, 236.222.222.222) and stream.bat (lab clips to 235.110.110.111).
 *
 * Every function below names its original address; behaviour, constants and
 * message strings are taken from the binary.  Names are INFERRED (no PDB).
 */
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <mmsystem.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "iphlpapi.lib")

#define TS_PKT          188
#define DGRAM_BYTES     1316                    /* 7 TS packets */
#define FILE_BUF_BYTES  0xA48000                /* 8192 datagrams = 10,780,672 bytes */
#define TEST_PID        0x1FEE                  /* bytes 0x47 0x1F 0xEE */

/* ---- globals (addresses in the original .data/.bss) --------------------- */
static LARGE_INTEGER g_freq;                    /* 0x4163?? Frequency        */
static LONGLONG      g_reportTicks;             /* 0x4163B8 (60 s default)   */
static int           g_rateBps = 54000000;      /* 0x404018                  */
static int           g_report  = 1;             /* 0x40401C (-rpt)           */
static float         g_seekPct;                 /* 0x416380 (-seek)          */
static SOCKET        g_sock;                    /* s                         */
static HANDLE        g_file;                    /* hFile                     */
static char         *g_fileBuf;                 /* 0x4163A8, 2 x FILE_BUF    */
static HANDLE        g_readerThread;            /* 0x4163A4                  */
static DWORD         g_readerThreadId;          /* ThreadId                  */
static volatile int  g_bufsSent;                /* 0x4163AC consumer index   */
static volatile int  g_bufsRead;                /* 0x4163B0 producer index   */
static IP_ADAPTER_ADDRESSES **g_adapters;       /* 0x4163C4                  */
static int           g_pidCount[8192];          /* 0x404378 */
static int           g_pidCcErrors[8192];       /* 0x40C378 */
static signed char   g_pidLastCc[8192];         /* 0x414378, -1 = not seen   */

/* 0x401000 -- snapshot of GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_SKIP_DNS_SERVER). */
static IP_ADAPTER_ADDRESSES **GetAdapters(void)
{
    ULONG size = 0;
    IP_ADAPTER_ADDRESSES *list;
    IP_ADAPTER_ADDRESSES **holder;

    GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_SKIP_DNS_SERVER, NULL, NULL, &size);
    if (size == 0)
        return NULL;
    list = (IP_ADAPTER_ADDRESSES *)malloc(size);
    if (GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_SKIP_DNS_SERVER, NULL, list, &size) != 0) {
        free(list);
        return NULL;
    }
    holder = (IP_ADAPTER_ADDRESSES **)malloc(sizeof(*holder));
    *holder = list;
    return holder;
}

/* 0x401070 -- adapter whose FriendlyName equals name (e.g. "TS_In"). */
static IP_ADAPTER_ADDRESSES *FindAdapter(const char *name)
{
    wchar_t wname[256];
    IP_ADAPTER_ADDRESSES *a;

    mbstowcs(wname, name, 256);
    for (a = *g_adapters; a != NULL; a = a->Next)
        if (wcscmp(wname, a->FriendlyName) == 0)
            return a;
    return NULL;
}

/* 0x401110 -- first IPv4 unicast address of the adapter as a malloc'd string. */
static char *AdapterIpv4(IP_ADAPTER_ADDRESSES *a)
{
    IP_ADAPTER_UNICAST_ADDRESS *u;
    const unsigned char *b;
    char *s;

    for (u = a->FirstUnicastAddress; u != NULL; u = u->Next)
        if (u->Address.lpSockaddr->sa_family == AF_INET)
            break;
    if (u == NULL)
        return NULL;
    b = (const unsigned char *)&((struct sockaddr_in *)u->Address.lpSockaddr)->sin_addr;
    s = (char *)malloc(20);
    sprintf(s, "%d.%d.%d.%d", b[0], b[1], b[2], b[3]);
    return s;
}

/* 0x401170 -- fill a sockaddr_in. */
static void MakeAddr(struct sockaddr_in *sa, const char *ip, u_short port)
{
    memset(sa, 0, sizeof(*sa));
    sa->sin_family = AF_INET;
    sa->sin_addr.s_addr = inet_addr(ip);
    sa->sin_port = htons(port);
}


/* 0x4011B0 -- stream mode reader thread: fill the two halves of g_fileBuf. */
static DWORD WINAPI StreamReaderThread(LPVOID unused)
{
    LARGE_INTEGER size, seek;
    DWORD got;
    SYSTEMTIME st;
    char *dst;

    (void)unused;
    GetFileSizeEx(g_file, &size);
    /* seek point = pct of the file, rounded down to a TS packet boundary */
    seek.QuadPart = TS_PKT * ((LONGLONG)((double)size.QuadPart * g_seekPct / 100.0) / TS_PKT);
    SetFilePointerEx(g_file, seek, NULL, FILE_BEGIN);
    for (;;) {
        while (g_bufsRead - g_bufsSent > 1)
            Sleep(10);
        dst = g_fileBuf + ((g_bufsRead & 1) ? FILE_BUF_BYTES : 0);
        for (;;) {
            if (!ReadFile(g_file, dst, FILE_BUF_BYTES, &got, NULL)) {
                printf("File read error\n");
                Sleep(1000);
            }
            if (got == FILE_BUF_BYTES)
                break;
            /* short read = end of file: rewind to the seek point, refill */
            SetFilePointerEx(g_file, seek, NULL, FILE_BEGIN);
            GetLocalTime(&st);
            printf("%02d/%02d %02d:%02d:%02d Rewind\n",
                   st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        }
        ++g_bufsRead;
    }
    /* not reached: the thread dies with the process */
}

static void ReportRate(double bps)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    printf("%02d/%02d %02d:%02d:%02d %f Mbps\n",
           st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, bps / 1000000.0);
}

/* 0x401320 -- stream mode sender: rate-limited sendto of the file buffers. */
static void StreamSend(const char *mcIp, u_short port)
{
    LONGLONG bytes = 0;
    const char *p = NULL, *end = NULL;
    LARGE_INTEGER start, now;
    struct sockaddr_in to;
    LONGLONG elapsed, bits;
    double rate;
    int n;

    MakeAddr(&to, mcIp, port);
    while (g_bufsRead < 2)
        Sleep(10);
    QueryPerformanceCounter(&start);
    for (;;) {
        QueryPerformanceCounter(&now);
        elapsed = now.QuadPart - start.QuadPart;
        bits = 8 * bytes;
        while (p == NULL) {
            if (g_bufsRead == g_bufsSent) {
                Sleep(10);
            } else {
                p = g_fileBuf + ((g_bufsSent & 1) ? FILE_BUF_BYTES : 0);
                end = p + FILE_BUF_BYTES;
            }
        }
        if (elapsed <= 0) {
            Sleep(1);
            continue;
        }
        rate = (double)g_freq.QuadPart * (double)bits / (double)elapsed;
        if (elapsed > g_reportTicks) {
            if (g_report)
                ReportRate(rate);
            bytes = 0;
            start = now;
        }
        if ((double)g_rateBps > rate) {
            n = sendto(g_sock, p, DGRAM_BYTES, 0, (struct sockaddr *)&to, sizeof(to));
            p += DGRAM_BYTES;
            if (p == end) {
                p = NULL;
                ++g_bufsSent;
            }
            if (n == SOCKET_ERROR || n == 0) {
                printf("Tx error\n");
                Sleep(1000);
            } else {
                bytes += n;
            }
        } else {
            Sleep(1);
        }
    }
}

/* 0x401540 -- tx mode: synthetic TS on PID 0x1FEE with sequence numbers.
 * Only the 4-byte TS header and the 32-bit sequence number at offset 4 of
 * each packet are written; the rest of the datagram is whatever the stack
 * buffer held (uninitialised in the original as well). */
static void TxTest(const char *mcIp, u_short port)
{
    unsigned char buf[DGRAM_BYTES];
    LONGLONG bytes = 0;
    int seq = 0, k, n;
    unsigned char cc = 0;
    LARGE_INTEGER start, now;
    struct sockaddr_in to;
    LONGLONG elapsed;
    double rate;

    MakeAddr(&to, mcIp, port);
    QueryPerformanceCounter(&start);
    for (;;) {
        QueryPerformanceCounter(&now);
        elapsed = now.QuadPart - start.QuadPart;
        if (elapsed <= 0) {
            Sleep(1);
            continue;
        }
        rate = (double)(8 * bytes) * (double)g_freq.QuadPart / (double)elapsed;
        if (elapsed > g_reportTicks) {
            if (g_report)
                ReportRate(rate);
            bytes = 0;
            start = now;
        }
        if ((double)g_rateBps > rate) {
            for (k = 0; k < 7; ++k) {
                unsigned char *pkt = buf + k * TS_PKT;
                pkt[0] = 0x47;
                pkt[1] = TEST_PID >> 8;
                pkt[2] = TEST_PID & 0xFF;
                pkt[3] = (unsigned char)(0x10 | cc);     /* payload only + CC */
                memcpy(pkt + 4, &seq, 4);
                cc = (cc + 1) & 0xF;
            }
            ++seq;
            n = sendto(g_sock, (const char *)buf, DGRAM_BYTES, 0, (struct sockaddr *)&to, sizeof(to));
            if (n == SOCKET_ERROR || n == 0) {
                printf("Tx error\n");
                Sleep(1000);
            } else {
                bytes += n;
            }
        } else {
            Sleep(1);
        }
    }
}

/* 0x401840 -- rx mode: continuity check + loss count + rate. */
static void RxTest(void)
{
    unsigned char buf[DGRAM_BYTES];
    LONGLONG bytes = 0;
    int expectSeq = 0, missed, seq, rc, k;
    LARGE_INTEGER start, now;
    LONGLONG elapsed;
    SYSTEMTIME st;

    QueryPerformanceCounter(&start);
    for (;;) {
        rc = recv(g_sock, (char *)buf, DGRAM_BYTES, 0);
        if (rc <= 0) {
            printf("rc=%d, last error=%d\n", rc, WSAGetLastError());
            Sleep(1000);
        } else {
            bytes += rc;
            if (rc == DGRAM_BYTES) {
                memcpy(&seq, buf + 4, 4);
                missed = 0;
                if (buf[1] == (TEST_PID >> 8) && buf[2] == (TEST_PID & 0xFF))
                    missed = seq - expectSeq;
                expectSeq = seq + 1;
                for (k = 0; k < 7; ++k) {
                    const unsigned char *pkt = buf + k * TS_PKT;
                    int ccv = pkt[3] & 0xF;
                    int pid = ((pkt[1] << 8) | pkt[2]) & 0x1FFF;
                    if (pid != 0x1FFF && (pkt[3] & 0x10) != 0) {
                        int exp = (g_pidLastCc[pid] + 1) & 0xF;
                        if (ccv != exp && g_pidLastCc[pid] >= 0) {
                            ++g_pidCcErrors[pid];
                            /* INFERRED: bytes 4/5 = adaptation_field_length /
                             * flags; the binary tests exactly these values. */
                            if (pkt[4] != 0 && pkt[5] != 0xFC) {
                                GetLocalTime(&st);
                                printf("%02d/%02d %02d:%02d:%02d CC error: PID=%d, exp=%d, got=%d\n",
                                       st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
                                       pid, exp, ccv);
                            }
                        }
                        g_pidLastCc[pid] = (signed char)ccv;
                    }
                    ++g_pidCount[pid];
                }
                if (missed != 0) {
                    GetLocalTime(&st);
                    printf("%02d/%02d %02d:%02d:%02d Missed %d frames\n",
                           st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, missed);
                }
            } else {
                printf("Unexp len = %d\n", rc);
            }
        }
        QueryPerformanceCounter(&now);
        elapsed = now.QuadPart - start.QuadPart;
        if (elapsed > g_reportTicks) {
            if (g_report)
                ReportRate((double)bytes * 8.0 * (double)g_freq.QuadPart / (double)elapsed);
            bytes = 0;
            start = now;
        }
    }
}

/* 0x401B10 */
static void Usage(void)
{
    printf("UdpMcTester [-port 1234] [-report <secs>] [-seek <pct>] [-src <ip>] [-ttl <n>] "
           "tx/rx/st <mc-ip> <if-ip> <Mbps> <file>\n");
    exit(1);
}

enum { MODE_TX = 0, MODE_RX = 1, MODE_STREAM = 2 };

/* 0x401B30 */
int main(int argc, char **argv)
{
    const char *srcIp = NULL, *mcIp, *fileName = NULL;
    char *ifIp;
    int port = 1238, ttl = 64, mode = MODE_TX, left;
    char **a;
    WSADATA wsa;
    int opt;

    printf("UdpMcTester R12.\n");
    if (g_freq.QuadPart == 0)
        QueryPerformanceFrequency(&g_freq);
    g_reportTicks = 60 * g_freq.QuadPart;
    left = argc - 1;
    a = argv + 1;
    g_adapters = GetAdapters();

    if (left != 0) {
        while (**a == '-') {
            if (left < 2)
                Usage();
            if (strcmp(a[0], "-port") == 0) {
                sscanf(a[1], "%d", &port);
            } else if (strcmp(a[0], "-ttl") == 0) {
                ttl = atoi(a[1]);
            } else if (strcmp(a[0], "-src") == 0) {
                srcIp = a[1];
            } else if (strcmp(a[0], "-report") == 0) {
                g_reportTicks = atoi(a[1]) * g_freq.QuadPart;
                if (g_reportTicks <= 0)
                    Usage();
            } else if (strcmp(a[0], "-rpt") == 0) {
                g_report = atoi(a[1]);
            } else if (strcmp(a[0], "-seek") == 0) {
                sscanf(a[1], "%f", &g_seekPct);
            } else {
                Usage();
            }
            left -= 2;
            a += 2;
            if (left == 0)
                Usage();
        }
    }
    if (left < 3)
        Usage();
    switch (**a) {
    case 'r': mode = MODE_RX; break;
    case 's': mode = MODE_STREAM; break;
    case 't': mode = MODE_TX; break;
    default:  Usage();
    }
    mcIp = a[1];
    ifIp = a[2];
    if (!isdigit((unsigned char)*ifIp)) {
        IP_ADAPTER_ADDRESSES *ad = g_adapters ? FindAdapter(ifIp) : NULL;
        if (ad == NULL) {
            printf("Interface name not found: %s\n", ifIp);
            exit(1);
        }
        ifIp = AdapterIpv4(ad);
    }
    if (ifIp == NULL)
        exit(1);
    if (left - 3 > 0) {
        double mbps = 54.0;
        sscanf(a[3], "%lf", &mbps);
        g_rateBps = (int)(mbps * 1000000.0);
        if (g_rateBps == 0)
            Usage();
        if (left - 4 > 0)
            fileName = a[4];
    }

    WSAStartup(MAKEWORD(2, 2), &wsa);
    g_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    opt = 20250000;
    if (setsockopt(g_sock, SOL_SOCKET, SO_RCVBUF, (const char *)&opt, sizeof(opt)) != 0)
        printf("Can't set socket buffer size\n");
    if (setsockopt(g_sock, SOL_SOCKET, SO_SNDBUF, (const char *)&opt, sizeof(opt)) != 0)
        printf("Can't set socket buffer size\n");

    if (mode == MODE_RX) {
        struct sockaddr_in local;
        opt = 1;
        if (setsockopt(g_sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt)) != 0)
            printf("ERROR setsockopt returned %d.\n", WSAGetLastError());
        MakeAddr(&local, ifIp, (u_short)port);
        if (bind(g_sock, (struct sockaddr *)&local, sizeof(local)) != 0)
            printf("ERROR bind returned %d.\n", WSAGetLastError());
        if (srcIp != NULL) {
            struct ip_mreq_source m;
            m.imr_multiaddr.s_addr = inet_addr(mcIp);
            m.imr_interface.s_addr = inet_addr(ifIp);
            m.imr_sourceaddr.s_addr = inet_addr(srcIp);
            if (setsockopt(g_sock, IPPROTO_IP, IP_ADD_SOURCE_MEMBERSHIP, (const char *)&m, sizeof(m)) == SOCKET_ERROR)
                printf("ERROR mcast join returned %d.\n", WSAGetLastError());
        } else {
            struct ip_mreq m;
            m.imr_multiaddr.s_addr = inet_addr(mcIp);
            m.imr_interface.s_addr = inet_addr(ifIp);
            if (setsockopt(g_sock, IPPROTO_IP, IP_ADD_MEMBERSHIP, (const char *)&m, sizeof(m)) == SOCKET_ERROR)
                printf("ERROR mcast join returned %d.\n", WSAGetLastError());
        }
    } else {
        struct sockaddr_in local;
        MakeAddr(&local, ifIp, 0);
        if (setsockopt(g_sock, IPPROTO_IP, IP_MULTICAST_IF, (const char *)&local.sin_addr, 4) != 0)
            printf("ERROR if dest %d.\n", WSAGetLastError());
        if (ttl >= 0) {
            if (setsockopt(g_sock, IPPROTO_IP, IP_MULTICAST_TTL, (const char *)&ttl, sizeof(ttl)) < 0) {
                printf("Error setting mc ttl\n");
                return -4;
            }
            if (setsockopt(g_sock, IPPROTO_IP, IP_TTL, (const char *)&ttl, sizeof(ttl)) < 0) {
                printf("Error setting ttl\n");
                return -4;
            }
        }
    }

    if (!SetPriorityClass(GetCurrentProcess(), REALTIME_PRIORITY_CLASS))
        printf("Set process priority failed\n");
    if (!SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL))
        printf("TwcShmThread_SetPri: pri boost failed\n");
    if (timeBeginPeriod(1) != TIMERR_NOERROR)
        printf("Failed to speed up timer\n");
    memset(g_pidLastCc, -1, sizeof(g_pidLastCc));

    if (mode == MODE_TX) {
        printf("Multicast UDP Tester - TX\n");
        TxTest(mcIp, (u_short)port);
    }
    if (mode == MODE_RX) {
        printf("Multicast UDP Tester - RX\n");
        RxTest();
    }
    printf("Multicast UDP Tester - Stream\n");
    g_file = CreateFileA(fileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                         FILE_ATTRIBUTE_READONLY, NULL);
    if (g_file == INVALID_HANDLE_VALUE) {
        printf("Can't open file\n");
        Usage();
    }
    g_fileBuf = (char *)malloc(2 * FILE_BUF_BYTES);
    g_readerThread = CreateThread(NULL, 0, StreamReaderThread, NULL, 0, &g_readerThreadId);
    if (g_readerThread == NULL)
        printf("Can't create stream reader thread\n");
    StreamSend(mcIp, (u_short)port);
    return 0;
}
