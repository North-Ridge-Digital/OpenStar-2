/*
 * TWCDM6467Server.c - decoder card: feed one DM6467 decoder over PCI (test/bring-up tool;
 * the production run script does not start it, tsii.x drives the decoders itself).
 *
 * Reconstructed from the decoder TWCDM6467Server (CU decoder/TWCHost/TWCDM6467Server.c,
 * compiled as C++ by gcc 4.2.2 -O0: handler is _Z7handleri, _IOThread _Z9_IOThreadPv).
 *
 * usage: TWCDM6467Server decnum [tsfile|ASI] [audioPID:videoPID:pcrPID:dataPID] [dataFile] [baseaddr]
 *   decnum    DM6467 number: /dev/dm646xpci-<decnum>, trace console on TCP 1234 + decnum
 *   tsfile    transport stream to play (looped) or "udp:<group>:<port>" (multicast join on
 *             eth0); "ASI" or no file = the DM6467 takes its input from ASI (input = 1)
 *   PIDs      default 1007:1006:1006 (audio:video:pcr); data PID has no default
 *   dataFile  where the TWC data FIFO payload is written
 *   baseaddr  hex (contains "0x") DM6467 address of the TWCRingInfo_t (default 0x87800000)
 * After the connection it sends SetInput and StartDecode, then polls the status FIFO every
 * 10 ms until SIGINT (or a DecodeErr) makes it send StopDecode; on SIGINT it exits, on
 * DecodeErr it reconnects and starts again.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <signal.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <asm/byteorder.h>

#include "TWCTrace.h"
#include "TWCTime.h"
#include "TWCDaVinciStartup.h"
#include "TWCHostDM6467.h"

unsigned int _needEnd;                  /* line 24, 0x100519dc */
unsigned int _needRestart = 1;          /* line 25, 0x100519d4 */

/* line 34, size 8: argument of _IOThread */
struct IOSettings_s {
    char *tsFileName;
    TWCHostDM6467_t *dm6467;
};
typedef struct IOSettings_s IOSettings_t;                                 /* line 37 */

static void *_IOThread(void *arg);

/* line 26, 0x100018bc: SIGINT */
void handler(int in)
{
    (void)in;
    _needEnd = 1;
    _needRestart = 0;
}

/* line 45, 0x10001fbc */
int main(int argc, char **argv)
{
    pthread_t IOworker;                                                /* line 47 */
    int startSent;                                                     /* line 48 */
    int inputSent;                                                     /* line 49 */
    int done;                                                          /* line 50 */
    TWCTrace_t *trace;                                                 /* line 51 */
    TWCTraceSettings_t tracesettings;                                  /* line 52 */
    TWCHostDM6467_t dm6467;                                            /* line 53 */
    TWCHostDM6467Settings_t settings;                                  /* line 54 */
    IOSettings_t iosettings;                                           /* line 55 */
    int streamOn;                                                      /* line 56 */
    int baseArg;                                                       /* line 57 */
    int fileArg;                                                       /* line 58 */
    int pidArg;                                                        /* line 59 */
    int dataArg;                                                       /* line 60 */
    int decNum;                                                        /* line 61 */
    int audioPID;                                                      /* line 62 */
    int videoPID;                                                      /* line 63 */
    int pcrPID;                                                        /* line 64 */
    int dataPID;                                                       /* line 65 */
    FILE *dataFid;                                                     /* line 66 */

    signal(SIGINT, handler);
    if (argc > 5 || argc < 2)
    {
        printf("usage: %s decnum [tsfile|ASI] [audioPID:videoPID:pcrPID:dataPID] [dataFile] [baseaddr]\n", argv[0]);
        return -1;
    }
    baseArg = -1;
    pidArg = -1;
    fileArg = -1;
    dataArg = -1;
    dataFid = NULL;
    decNum = atoi(argv[1]);
    /* 2 args: file or base; 3: file + (pids if it has ':' else base); 4: file pids (data|base) */
    if (argc == 3)
    {
        if (strstr(argv[2], "0x"))
            baseArg = 2;
        else
            fileArg = 2;
    }
    if (argc > 3)
    {
        fileArg = 2;
        if (argc == 5)
        {
            pidArg = 3;
            if (strstr(argv[4], "0x"))
                baseArg = 4;
            else
                dataArg = 4;
        }
        if (argc == 4)
        {
            if (strchr(argv[3], ':'))
                pidArg = 3;
            else
                baseArg = 3;
        }
    }
    trace = TWCTraceCreate(NULL);
    if (trace == NULL)
    {
        fprintf(stderr, "Could not create trace\n");
        return -1;
    }
    TWCTraceSetDefaults(&tracesettings);
    tracesettings.port = 1234 + decNum;
    if (TWCTraceStart(trace, &tracesettings) != 0)
    {
        fprintf(stderr, "Could not start trace\n");
        return -1;
    }
    TWCHostDM6467SetDefaults(&settings);
    settings.decNum = decNum;
    if (baseArg != -1)
    {
        settings.decOffset = strtoll(argv[baseArg], NULL, 16);
        fprintf(stderr, "Using offset of 0x%08x\n", settings.decOffset);
    }
    if (pidArg == -1)
    {
        audioPID = 1007;
        videoPID = 1006;
        pcrPID = 1006;
        /* dataPID left undefined, as in the original */
    }
    else
    {
        char *str;                                                     /* line 141 */

        str = strtok(argv[pidArg], ":");
        if (str == NULL)
        {
            fprintf(stderr, "Invalid audio PID argument\n");
            return -1;
        }
        audioPID = atoi(str);
        str = strtok(NULL, ":");
        if (str == NULL)
        {
            fprintf(stderr, "Invalid video PID argument\n");
            return -1;
        }
        videoPID = atoi(str);
        str = strtok(NULL, ":");
        if (str == NULL)
        {
            fprintf(stderr, "Invalid PCR PID argument\n");
            return -1;
        }
        pcrPID = atoi(str);
        str = strtok(NULL, ":");
        if (str == NULL)
        {
            fprintf(stderr, "Invalid data PID argument\n");
            return -1;
        }
        dataPID = atoi(str);
    }
    streamOn = (fileArg != -1 && strcmp(argv[fileArg], "ASI") != 0);

    do
    {
        if (TWCHostDM6467Create(&dm6467, &settings, -1) != 0)
        {
            fprintf(stderr, "Could not establish connection to DM6467\n");
            return -1;
        }
        if (streamOn)
        {
            iosettings.tsFileName = argv[fileArg];
            iosettings.dm6467 = &dm6467;
            if (pthread_create(&IOworker, NULL, _IOThread, &iosettings) != 0)
            {
                printf("Could not start transport stream IO thread\n");
                return -1;
            }
        }
        if (dataArg != -1)
        {
            dataFid = fopen(argv[dataArg], "wb");
            if (dataFid == NULL)
                fprintf(stderr, "Warning: could not create data file %s\n", argv[dataArg]);
        }
        inputSent = 0;
        startSent = 0;
        done = 0;
        while (!done)
        {
            TWCFifoElement_t e;                                        /* line 223 */

            if (!inputSent)
            {
                int retval = dm6467.ctrl->Alloc(dm6467.ctrl, &e, sizeof(TWCDM6467CtrlMsg_t)); /* line 228 */

                if (retval == 0)
                {
                    TWCDM6467CtrlMsg_t *msg = (TWCDM6467CtrlMsg_t *)e.user;   /* line 232 */

                    msg->type = (TWCDM6467CtrlMsgTypes_t)__cpu_to_le32(SetInput);
                    msg->in.input = __cpu_to_le32(!streamOn);
                    msg->in.audioPID = __cpu_to_le32(audioPID);
                    msg->in.videoPID = __cpu_to_le32(videoPID);
                    msg->in.pcrPID = __cpu_to_le32(pcrPID);
                    msg->in.dataPID = __cpu_to_le32(dataPID);
                    msg->in.dpiPID = __cpu_to_le32(-1);
                    msg->in.audioOffsetInTics = __cpu_to_le32(3600);   /* 40 ms at 90 kHz */
                    dm6467.ctrl->Put(dm6467.ctrl, &e, sizeof(TWCDM6467CtrlMsg_t));
                    inputSent = 1;
                }
            }
            if (inputSent == 1 && !startSent)
            {
                int retval = dm6467.ctrl->Alloc(dm6467.ctrl, &e, sizeof(TWCDM6467CtrlMsg_t)); /* line 249 */

                if (retval == 0)
                {
                    TWCDM6467CtrlMsg_t *msg = (TWCDM6467CtrlMsg_t *)e.user;   /* line 253 */

                    msg->type = (TWCDM6467CtrlMsgTypes_t)__cpu_to_le32(StartDecode);
                    dm6467.ctrl->Put(dm6467.ctrl, &e, sizeof(TWCDM6467CtrlMsg_t));
                    startSent = 1;
                }
            }
            while (dm6467.status->Get(dm6467.status, &e) == 0)
            {
                TWCDM6467StatusMsg_t *msg = (TWCDM6467StatusMsg_t *)e.user;   /* line 263 */

                switch (__le32_to_cpu(msg->type))
                {
                case DecodeOK:
                    TWCTracePrintf(NULL, "%d DecoderOK\n", settings.decNum);
                    break;
                case DecodeErr:
                    _needEnd = 1;
                    TWCTracePrintf(NULL, "%d DecoderErr\n", settings.decNum);
                    break;
                default:
                    TWCTracePrintf(NULL, "%d Undefined status=%d\n", settings.decNum, __le32_to_cpu(msg->type));
                    break;
                }
                dm6467.status->Free(dm6467.status, &e);
            }
            if (dataFid != NULL)
            {
                while (dm6467.twcdata->Get(dm6467.twcdata, &e) == 0)
                {
                    fwrite(e.user, e.sz, 1, dataFid);
                    fflush(dataFid);
                    dm6467.twcdata->Free(dm6467.twcdata, &e);
                }
            }
            if (_needEnd == 1)
            {
                int retval = dm6467.ctrl->Alloc(dm6467.ctrl, &e, sizeof(TWCDM6467CtrlMsg_t)); /* line 295 */

                if (retval == 0)
                {
                    TWCDM6467CtrlMsg_t *msg = (TWCDM6467CtrlMsg_t *)e.user;   /* line 299 */

                    msg->type = (TWCDM6467CtrlMsgTypes_t)__cpu_to_le32(StopDecode);
                    dm6467.ctrl->Put(dm6467.ctrl, &e, sizeof(TWCDM6467CtrlMsg_t));
                    done = 1;
                }
            }
            usleep(10000);
        }
        if (streamOn)
        {
            pthread_kill(IOworker, SIGKILL);
            pthread_join(IOworker, NULL);
        }
        TWCHostDM6467Destroy(&dm6467);
        if (dataFid != NULL)
        {
            fclose(dataFid);
            dataFid = NULL;
        }
        if (!_needRestart)
            break;
        _needEnd = 0;
    } while (1);
    return 0;
}

/* line 328, 0x100018f4: copy the transport stream (file, looped; or UDP multicast) into the
 * TS FIFO in elements of up to 3584 packets */
static void *_IOThread(void *arg)
{
    IOSettings_t *s = (IOSettings_t *)arg;                             /* line 330 */
    TWCHostDM6467_t *dm6467 = s->dm6467;                               /* line 331 */
    int tsfile;                                                        /* line 332 */
    int pkts;                                                          /* line 333 */
    int udpflag = 0;                                                   /* line 334 */
    unsigned long long tic;                                            /* line 335 */

    if (strncasecmp(s->tsFileName, "udp:", 4) == 0)
    {
        char local[257];                                               /* line 339 */
        char *address;                                                 /* line 340 */
        char *port;                                                    /* line 341 */
        int arg;                                                       /* line 342 */
        struct ip_mreq join;                                           /* line 343 */
        struct in_addr inp;                                            /* line 344 */
        struct sockaddr_in addr;                                       /* line 345 */
        struct ifreq myaddr;                                           /* line 346 */

        udpflag = 1;
        memset(local, 0, sizeof(local));
        strncpy(local, s->tsFileName + 4, 256);
        address = strtok(local, ":");
        port = strtok(NULL, ":");
        if (address == NULL || port == NULL)
        {
            printf("Illegal UDP input specified: %s\n", s->tsFileName);
            return NULL;
        }
        if (!inet_aton(address, &inp))
        {
            printf("Illegal UDP input specified: %s\n", s->tsFileName);
            return NULL;
        }
        tsfile = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (tsfile < 0)
        {
            perror("socket creation failed");
            return NULL;
        }
        arg = 0x400000;
        if (setsockopt(tsfile, SOL_SOCKET, SO_RCVBUF, &arg, sizeof(arg)) != 0)
        {
            perror("socket length configure failed");
            close(tsfile);
            return NULL;
        }
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(atoi(port));
        if (bind(tsfile, (struct sockaddr *)&addr, sizeof(addr)) < 0)
        {
            perror("bind failed");
            close(tsfile);
            return NULL;
        }
        strcpy(myaddr.ifr_name, "eth0");
        if (ioctl(tsfile, SIOCGIFADDR, &myaddr) < 0)
        {
            perror("IP address query for eth0 failed");
            close(tsfile);
            return NULL;
        }
        memset(&join, 0, sizeof(join));
        join.imr_multiaddr = inp;
        join.imr_interface = ((struct sockaddr_in *)&myaddr.ifr_addr)->sin_addr;
        if (setsockopt(tsfile, IPPROTO_IP, IP_ADD_MEMBERSHIP, &join, sizeof(join)) < 0)
        {
            perror("multicast join failed");
            close(tsfile);
            return NULL;
        }
    }
    else
        tsfile = open(s->tsFileName, O_RDONLY | O_LARGEFILE);
    if (tsfile == -1)
    {
        printf("Could not open %s, no transport data will be sent\n", s->tsFileName);
        return NULL;
    }
    pkts = 0;
    tic = TWCTicks();
    while (!_needEnd)
    {
        TWCFifoElement_t e;                                            /* line 426 */
        int retval = dm6467->ts->Alloc(dm6467->ts, &e, 3584 * 188);    /* line 430 */

        if (retval == 0)
        {
            int numpkt = 0;                                            /* line 434 */
            int moreToRead = 1;                                        /* line 436 */

            while (moreToRead && !_needEnd)
            {
                if (udpflag)
                    numpkt += recv(tsfile, e.user + numpkt, e.sz - numpkt, MSG_WAITALL);
                else
                    numpkt += read(tsfile, e.user + numpkt, e.sz - numpkt);
                if (e.sz == numpkt)
                    moreToRead = 0;
                else if (!udpflag)
                {
                    /* short read: end of file, report the rate and start over */
                    unsigned long long now = TWCTicks();               /* line 448 */

                    printf("Rewinding %s.  Rate = %f Mbytes/s\n", s->tsFileName,
                           (pkts * 188 + numpkt) * 1000.0 / (now - tic));
                    pkts = -numpkt / 188;
                    tic = TWCTicks();
                    lseek64(tsfile, 0, SEEK_SET);
                }
            }
            numpkt /= 188;
            pkts += numpkt;
            dm6467->ts->Put(dm6467->ts, &e, numpkt * 188);
        }
    }
    close(tsfile);
    return NULL;
}
