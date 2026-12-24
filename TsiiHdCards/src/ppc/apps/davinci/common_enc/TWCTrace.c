/*
 * TWCTrace.c - trace/command console of the TWC common library (I2HD/decoder/common).
 *
 * Reconstructed from the decoder TWCDM6467Server (compile unit TWCTrace.c, .text
 * 0x10003ec0..0x1000706c, gcc 4.2.2 -O0 with DWARF). Each function carries its DWARF decl
 * line ("line N") and original address; names, prototypes and locals are from the DWARF.
 *
 * One TWCTrace_t per process (_ActiveTWCTrace; a second TWCTraceCreate fails while
 * _TWCTraceGlobalFlag is set). Modules (FIFOs, the host, ...) attach with
 * TWCTraceAttachModule(name, alias, command table) and get a TWCModuleTrace_t with an
 * instance id (0, 1, ... per name) and a mask (TWCTraceStd_Error/Warn/Trace/User bits,
 * initially settings.defmask). The mask is only stored here: callers test it before calling
 * TWCTracePrintf.
 *
 * Output: TWCTracePrintf formats "<sec>:<nsec 9 digits>:<alias>:" (or "<name>(<id>):", or
 * "TWCTrace:" without a module) from CLOCK_MONOTONIC, then the message, and writes it with
 * its terminating NUL into a non-blocking pipe (pipefd[1]); without an active TWCTrace it
 * prints "RAW " and the message on stdout. The worker thread drains the pipe into
 * _TWCTraceWrite.
 *
 * Transport 1, TCP (settings.fifomgr == NULL): the worker listens on settings.port (default
 * 6789; TWCDM6467Server passes its own) on INADDR_ANY, backlog 0, one client at a time;
 * everything is select()ed with settings.timeout microseconds (default 1 s). Accepted
 * sockets are made non-blocking, SO_KEEPALIVE, SO_LINGER {1, 0}. While nobody is connected,
 * pipe output goes to _TWCTraceWrite with TWCTraceSock == 0, which syslog()s it
 * (LOG_USER|LOG_WARNING) and writes each message, NUL included, to fd 0. The client gets the prompt
 * "% " (or "<alias>% " / "<name>(<id>)% " while a module has the focus); each read from
 * the socket (at most 1023 bytes) is one command line:
 *   no focus:   ""                      list modules: "Modules: ('CTRL-D' to exit trace,
 *                                       'kill' to force exit)" then "<name> <id>" or
 *                                       "<name> <id> (alias = <alias>)" per module
 *               "<name> [<id>]"         focus the module: <name> is compared (strcasecmp)
 *                                       with the module name, not the alias; without <id>
 *                                       the first one found (newest attached first)
 *               "kill"                  exit(0) of the whole process
 *               CTRL-D / CTRL-E         (first byte 4 or 5) disconnect
 *               other                   "'<x>' is not a valid module"
 *   focus:      ""                      "Commands: ('CTRL-D' to exit module)\nmask [+/-]
 *                                       hexvalue" then the usage line of every command
 *               "mask [+|-]<hex>"       set / or / and-not the module's mask, then print
 *                                       "Current mask = 0x<mask>"
 *               "<command> <args>"      call the module's callback (arg, rest of the line)
 *               CTRL-D / CTRL-E         leave the module (prints "\n")
 * The client is dropped on EOF, on a write error/timeout, or when a command returns -1.
 *
 * Transport 2, FIFOs (settings.fifomgr != NULL, the DM6467 side of a host/DSP link): no
 * socket; a producer FIFO "TraceOut" (id 1014) and a consumer FIFO "TraceIn" (id 1015),
 * 4096-byte buffers with 32 elements, carry TWCStdIoMsg_t messages (TWCStdIoFifo.h, host
 * byte order here). Each received message is one command line (payload, param2 = length).
 * Output is sent as Write messages (param1 = 0 = TWCStdIo_StdOut, param2 = paylen = length,
 * payload = text); a command result of -1 sends a Close message (all params 0). In this mode
 * the pipe is only drained after a command, to fd 1 of this process.
 *
 * Encoder revision (TWCEncServer 0x10009a18-0x1000bec8; _InsertModule and
 * _FindModuleByPtr are inlined there), changes marked "enc:": the startup semaphore is
 * named ("TRACESEM"); TWCTracePrintf without a module prefixes "GPPTrace:" and, with no
 * active TWCTrace, prints the bare message (printf("%s"), no "RAW "); TWCTraceDumpHex has an
 * ASCII column; new TWCTraceDumpDword; FIFO-mode fallback output uses puts(); the FIFO
 * worker reports a failed write to fd 1 ("TWCTrace write"); source lines moved.
 */
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <syslog.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/param.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "TWCTrace.h"
#include "TWCFifo.h"
#include "TWCStdIoFifo.h"
#include "TWCMemory.h"
#include "TWCTime.h"

/* line 30, size 0xa4: one attached module (list head in TWCTraceInternal_t, newest first) */
struct _TWCTraceModuleInfo_s {
    struct _TWCTraceModuleInfo_s *nxt;      /* 0x00 */
    struct _TWCTraceModuleInfo_s *prev;     /* 0x04 */
    char name[64];                          /* 0x08 */
    char alias[64];                         /* 0x48 */
    TWCModuleTrace_t iface;                 /* 0x88 returned to the module */
    int numcallbacks;                       /* 0x98 */
    void *arg;                              /* 0x9c */
    TWCTraceCallback_t *cbacks;             /* 0xa0 private copy: name and usage in one buffer */
};

static void *_TWCTraceThread(void *arg);
static int _TWCTraceDoCommand(TWCTrace_t *p, const char *cmd, int len);
static void _TWCTraceBrokenPipeAction(int signal, siginfo_t *info, void *context);
static int _TWCTraceWrite(TWCTrace_t *p, const void *data, int len);
static struct _TWCTraceModuleInfo_s *_FindModuleByName(struct _TWCTraceModuleInfo_s *start, const char *name);
static inline __attribute__((always_inline)) struct _TWCTraceModuleInfo_s *_FindModuleByPtr(struct _TWCTraceModuleInfo_s *start, const TWCModuleTrace_t *iface);
static void _RemoveModule(TWCTrace_t *p, struct _TWCTraceModuleInfo_s *mod);
static inline __attribute__((always_inline)) struct _TWCTraceModuleInfo_s *_InsertModule(TWCTrace_t *p, TWCModuleInterface_t *iface);

static int _TWCTraceGlobalFlag;                                             /* line 58 */
static TWCTrace_t *_ActiveTWCTrace;                                         /* line 61 */

/* dec line 94, 0x10003ec0; enc 0x1000bc60 (TWCDM6467Server 0x10009a58) */
TWCTrace_t *TWCTraceCreate(TWCTrace_t *in)
{
    TWCTrace_t *p = in;                                                     /* line 95 */

    if (_TWCTraceGlobalFlag)
        return NULL;

    if (p == NULL) {
        /* INFERRED: TWCMalloc/TWCFree calls were a macro passing __FILE__, __LINE__ */
        p = TWCMalloc(sizeof(TWCTrace_t), 1, 1, "TWCTrace.c", 108);
        if (p == NULL)
            return NULL;
    }
    memset(p, 0, sizeof(TWCTrace_t));
    p->freeSelf = (in == NULL);

    p->priv = TWCMalloc(sizeof(TWCTraceInternal_t), 1, 1, "TWCTrace.c", 115);
    if (p->priv == NULL) {
        if (p->freeSelf)
            TWCFree(p, "TWCTrace.c", 119);
        return NULL;
    }
    memset(p->priv, 0, sizeof(TWCTraceInternal_t));

    if (TWCMutexCreate(&p->priv->mutex) != 0 ||
        TWCMutexCreate(&p->priv->pipemutex) != 0 ||
        TWCSemCreateNamed(&p->priv->startup, 0, "TRACESEM") != 0 ||   /* enc: named */
        pipe(p->priv->pipefd) != 0) {
        perror("TWCTrace");
        TWCFree(p->priv, "TWCTrace.c", 129);
        if (p->freeSelf)
            TWCFree(p, "TWCTrace.c", 131);
        return NULL;
    }

    if (fcntl(p->priv->pipefd[0], F_SETFL, O_NONBLOCK) != 0 ||
        fcntl(p->priv->pipefd[1], F_SETFL, O_NONBLOCK) != 0) {
        perror("TWCTrace");
        TWCFree(p->priv, "TWCTrace.c", 139);
        if (p->freeSelf)
            TWCFree(p, "TWCTrace.c", 141);
        return NULL;
    }

    TWCMutexLock(&p->priv->mutex);
    p->status = TWCTrace_Create;
    TWCMutexUnlock(&p->priv->mutex);

    _TWCTraceGlobalFlag = 1;
    _ActiveTWCTrace = p;
    return p;
}

/* dec line 152, 0x100041e8; enc 0x1000bb10 (TWCDM6467Server 0x10009908) */
void TWCTraceDestroy(TWCTrace_t *p)
{
    int needToWait;                                                         /* line 153 */

    TWCMutexLock(&p->priv->mutex);
    needToWait = (p->status != TWCTrace_Create);    /* the worker runs once started */
    p->status = TWCTrace_Destroy;
    TWCMutexUnlock(&p->priv->mutex);

    if (needToWait) {
        pthread_join(p->priv->TWCworkerID, NULL);
        pthread_detach(p->priv->TWCworkerID);
    }

    TWCMutexLock(&p->priv->mutex);
    while (p->priv->head != NULL)
        _RemoveModule(p, p->priv->head);
    TWCMutexUnlock(&p->priv->mutex);

    close(p->priv->pipefd[0]);
    close(p->priv->pipefd[1]);
    if (p->TWCConnectSock)
        close(p->TWCConnectSock);

    TWCMutexDestroy(&p->priv->mutex);
    TWCMutexDestroy(&p->priv->pipemutex);
    TWCSemDestroy(&p->priv->startup);
    TWCFree(p->priv, "TWCTrace.c", 181);
    if (p->freeSelf)
        TWCFree(p, "TWCTrace.c", 183);

    _TWCTraceGlobalFlag = 0;
    _ActiveTWCTrace = NULL;
}

/* dec line 187, 0x100043d8; enc 0x1000a1b4 (TWCDM6467Server 0x10007fac) */
void TWCTraceSetDefaults(TWCTraceSettings_t *settings)
{
    memset(settings, 0, sizeof(TWCTraceSettings_t));
    settings->port = 6789;
    settings->timeout = 1000000;            /* microseconds */
    settings->defmask = TWCTraceStd_Error;
}

/* dec line 195, 0x10004440; enc 0x1000a5a0 (TWCDM6467Server 0x10008398) */
int TWCTraceStart(TWCTrace_t *p, TWCTraceSettings_t *settings)
{
    pthread_attr_t attr;                                                    /* line 196 */

    p->settings = *settings;

    if (p->settings.fifomgr != NULL) {
        {
            TWCFifoProducerSettings_t settings;                             /* line 203 */

            TWCFifoProducerSetDefaults(&settings);
            settings.id = 1014;
            settings.name = "TraceOut";
            settings.maxAllocSize = 1024;
            settings.fixedAlloc = 0;
            settings.fifoLen = 4096;
            settings.fifoElements = 32;
            settings.allocTimeOut = p->settings.timeout * 1000;
            p->priv->out = (TWCFifo_t *)p->settings.fifomgr->ProducerCreate(p->settings.fifomgr, &settings);
            if (p->priv->out == NULL)
                return -1;
        }
        {
            TWCFifoConsumerSettings_t settings;                             /* line 220 */

            TWCFifoConsumerSetDefaults(&settings);
            settings.id = 1015;
            settings.name = "TraceIn";
            settings.maxAllocSize = 1024;
            settings.fixedAlloc = 0;
            settings.fifoLen = 4096;
            settings.fifoElements = 32;
            settings.getTimeOut = p->settings.timeout * 1000;
            p->priv->in = (TWCFifo_t *)p->settings.fifomgr->ConsumerCreate(p->settings.fifomgr, &settings);
            if (p->priv->in == NULL)
                return -1;
        }
    } else {
        struct sockaddr_in tcpaddr;                                         /* line 238 */

        p->TWCConnectSock = socket(AF_INET, SOCK_STREAM, 0);
        if (p->TWCConnectSock == -1) {
            perror("TWCTrace");
            return -1;
        }
        if (fcntl(p->TWCConnectSock, F_SETFL, O_NONBLOCK) != 0) {
            perror("TWCTrace");
            close(p->TWCConnectSock);
            return -1;
        }

        tcpaddr.sin_family = AF_INET;
        tcpaddr.sin_port = htons(p->settings.port);
        tcpaddr.sin_addr.s_addr = INADDR_ANY;
        if (bind(p->TWCConnectSock, (struct sockaddr *)&tcpaddr, sizeof(tcpaddr)) != 0) {
            perror("TWCTrace");
            close(p->TWCConnectSock);
            return -1;
        }
        if (listen(p->TWCConnectSock, 0) != 0) {
            perror("TWCTrace");
            close(p->TWCConnectSock);
            return -1;
        }
        {
            struct sigaction new;                                           /* line 279 */

            memset(&new, 0, sizeof(new));
            new.sa_sigaction = _TWCTraceBrokenPipeAction;
            sigemptyset(&new.sa_mask);
            new.sa_flags = SA_SIGINFO;
            if (sigaction(SIGPIPE, &new, &p->priv->oldBrokenPipe) != 0) {
                perror("TWCTrace");
                close(p->TWCConnectSock);
                return -1;
            }
        }
    }

    pthread_attr_init(&attr);
    if (pthread_create(&p->priv->TWCworkerID, &attr, _TWCTraceThread, p) != 0)
        return -1;

    /* wait for the worker to post "startup" */
    while (TWCSemPend(&p->priv->startup, -1) != 0) {
        if (errno != EINTR)
            break;
    }

    printf("TWCTrace: Listening on port %d\n", p->settings.port);
    return 0;
}

/* dec line 325, 0x10004898; enc 0x1000a25c (TWCDM6467Server 0x10008054) */
TWCModuleTrace_t *TWCTraceAttachModule(TWCModuleInterface_t *mod)
{
    TWCTrace_t *p = _ActiveTWCTrace;                                        /* line 326 */
    struct _TWCTraceModuleInfo_s *ret;                                      /* line 327 */

    if (p == NULL)
        return NULL;

    TWCMutexLock(&p->priv->mutex);
    if (p->status == TWCTrace_Destroy) {
        TWCMutexUnlock(&p->priv->mutex);
        return NULL;
    }
    ret = _InsertModule(p, mod);
    TWCMutexUnlock(&p->priv->mutex);

    if (ret == NULL)
        return NULL;
    return &ret->iface;
}

/* dec line 346, 0x10004984; enc 0x1000a110 (TWCDM6467Server 0x10007f08) */
void TWCTraceDetachModule(TWCModuleTrace_t *mod)
{
    TWCTrace_t *p = _ActiveTWCTrace;                                        /* line 347 */
    struct _TWCTraceModuleInfo_s *ret;                                      /* line 348 */

    /* the search runs outside the lock (as in the original) */
    ret = _FindModuleByPtr(p->priv->head, mod);
    if (ret != NULL) {
        TWCMutexLock(&p->priv->mutex);
        _RemoveModule(p, ret);
        TWCMutexUnlock(&p->priv->mutex);
    }
}

/* dec line 361, 0x10004a20; enc 0x10009a74 (TWCDM6467Server 0x1000786c) */
void TWCTracePrintf(TWCModuleTrace_t *mod, const char *fmt, ...)
{
    int len;                                                                /* line 362 */
    int wlen;                                                               /* line 363 */
    char msg[1024];                                                         /* line 364 */
    int startpos;                                                           /* line 365 */
    TWCTrace_t *p = _ActiveTWCTrace;                                        /* line 366 */
    struct timespec tp;                                                     /* line 367 */
    va_list vargs;                                                          /* line 368 */

    clock_gettime(CLOCK_MONOTONIC, &tp);
    if (mod != NULL) {
        if (mod->alias != NULL && mod->alias[0] != '\0')
            startpos = sprintf(msg, "%d:%09ld:%s:", (int)tp.tv_sec, tp.tv_nsec, mod->alias);
        else
            startpos = sprintf(msg, "%d:%09ld:%s(%d):", (int)tp.tv_sec, tp.tv_nsec, mod->name, mod->id);
    } else {
        startpos = sprintf(msg, "%d:%09ld:GPPTrace:", (int)tp.tv_sec, tp.tv_nsec);   /* enc */
    }

    va_start(vargs, fmt);
    len = vsnprintf(&msg[startpos], sizeof(msg) - startpos, fmt, vargs);
    va_end(vargs);

    if (p != NULL) {
        len += startpos;
        /* the message goes into the pipe with its terminating NUL */
        TWCMutexLock(&p->priv->pipemutex);
        wlen = write(p->priv->pipefd[1], msg, len + 1);
        TWCMutexUnlock(&p->priv->pipemutex);
        if (wlen != len + 1)
            p->priv->writefail++;
    } else {
        printf("%s", msg);                                  /* enc: no "RAW " */
    }
}

/* TWCEncServer 0x10009e2c (dec line 410): "OOOO:  XX XX ...  <ascii>" lines of 16 bytes */
void TWCTraceDumpHex(TWCModuleTrace_t *mod, void *data_, int len)
{
    unsigned char *data = data_;
    char buf[80];                                       /* enc: INFERRED size (+ASCII) */
    int i;

    for (i = 0; i < len; i += 16) {
        int n = len - i;
        int j;
        char *bp;

        if (n > 16)
            n = 16;
        bp = buf + sprintf(buf, "%04X: ", i);
        for (j = 0; j < n; j++)
            bp += sprintf(bp, " %02X", data[i + j]);
        /* enc: ASCII column, non-printables as '.' */
        *bp++ = ' ';
        for (j = 0; j < n; j++)
            bp[j] = isprint(data[i + j]) ? data[i + j] : '.';
        bp[n] = '\0';
        TWCTracePrintf(mod, "%s\n", buf);
    }
}

/*
 * enc: new, TWCEncServer 0x10009c70. Like TWCTraceDumpHex with the 16 bytes of a line as
 * four native (big-endian) 32-bit words " %08X"; after every line it sleeps 5 ms
 * (TWCSleep(5000000)) so that a long dump does not overrun the trace pipe.
 */
void TWCTraceDumpDword(TWCModuleTrace_t *mod, void *data_, int len)
{
    unsigned char *data = data_;
    char buf[80];                                       /* INFERRED size */
    int i;

    for (i = 0; i < len; i += 16) {
        int n = len - i;
        int j;
        char *bp;

        if (n > 16)
            n = 16;
        bp = buf + sprintf(buf, "%04X: ", i);
        for (j = 0; j < n; j += 4)
            bp += sprintf(bp, " %08X", *(unsigned int *)(data + i + j));
        *bp++ = ' ';
        for (j = 0; j < n; j++)
            bp[j] = isprint(data[i + j]) ? data[i + j] : '.';
        bp[n] = '\0';
        TWCTracePrintf(mod, "%s\n", buf);
        TWCSleep(5000000);
    }
}

/* dec line 433, 0x10004dc8; enc 0x1000b188 (TWCDM6467Server 0x10008f80): the worker thread */
static void *_TWCTraceThread(void *arg)
{
    TWCTrace_t *p = arg;                                                    /* line 434 */

    if (p->settings.fifomgr != NULL) {
        char str[1024];                                                     /* line 438 */
        int len;                                                            /* line 439 */

        TWCMutexLock(&p->priv->mutex);
        p->status = TWCTrace_Connected;
        TWCSemPost(&p->priv->startup);
        TWCMutexUnlock(&p->priv->mutex);
        p->priv->focus = NULL;

        do {
            TWCFifoElement_t e;                                             /* line 451 */
            TWCStdIoMsg_t *msg;                                             /* line 452 */

            if (p->priv->in->Get(p->priv->in, &e) == 0) {
                int retval;                                                 /* line 456 */

                msg = (TWCStdIoMsg_t *)e.user;
                retval = _TWCTraceDoCommand(p, (const char *)msg->payload, (int)msg->param2);
                p->priv->in->Free(p->priv->in, &e);

                if (retval != 0) {
                    /* the client left: tell the host */
                    TWCMutexLock(&p->priv->pipemutex);
                    if (p->priv->out->Alloc(p->priv->out, &e, sizeof(TWCStdIoMsg_t)) == 0) {
                        TWCStdIoMsg_t *iomsg = (TWCStdIoMsg_t *)e.user;     /* line 467 */

                        iomsg->type = Close;
                        iomsg->param1 = 0;
                        iomsg->param2 = 0;
                        iomsg->paylen = 0;
                        p->priv->out->Put(p->priv->out, &e, sizeof(TWCStdIoMsg_t));
                    }
                    TWCMutexUnlock(&p->priv->pipemutex);
                }

                while ((len = read(p->priv->pipefd[0], str, sizeof(str))) > 0) {
                    if (write(1, str, len) < 0)
                        perror("TWCTrace write");                   /* enc: new */
                }

                if (p->priv->focus == NULL)
                    len = sprintf(str, "%% ");
                else if (p->priv->focus->alias[0] != '\0')
                    len = sprintf(str, "%s%% ", p->priv->focus->alias);
                else
                    len = sprintf(str, "%s(%d)%% ", p->priv->focus->name, p->priv->focus->iface.id);
                _TWCTraceWrite(p, str, len + 1);
            }
        } while (p->status != TWCTrace_Destroy);
        return NULL;
    } else {
        struct timeval tv;                                                  /* line 499 */
        int nfds;                                                           /* line 500 */
        fd_set rfds;                                                        /* line 501 */
        char str[1024];                                                     /* line 502 */
        char cmd[1024];                                                     /* line 503 */
        int len;                                                            /* line 504 */
        struct sockaddr_in tcpaddr;                                         /* line 505 */

        TWCMutexLock(&p->priv->mutex);
        p->status = TWCTrace_Idle;
        TWCMutexUnlock(&p->priv->mutex);
        TWCSemPost(&p->priv->startup);

        for (;;) {
            /* idle: wait for a client, forward trace output to syslog meanwhile */
            nfds = MAX(p->priv->pipefd[0], p->TWCConnectSock) + 1;
            do {
                tv.tv_sec = p->settings.timeout / 1000000;
                tv.tv_usec = p->settings.timeout % 1000000;
                FD_ZERO(&rfds);                                             /* line 521 */
                FD_SET(p->TWCConnectSock, &rfds);
                FD_SET(p->priv->pipefd[0], &rfds);
                select(nfds, &rfds, NULL, NULL, &tv);

                if (FD_ISSET(p->priv->pipefd[0], &rfds)) {
                    while ((len = read(p->priv->pipefd[0], str, sizeof(str))) > 0)
                        _TWCTraceWrite(p, str, len);
                }

                if (FD_ISSET(p->TWCConnectSock, &rfds)) {
                    len = sizeof(tcpaddr);
                    p->TWCTraceSock = accept(p->TWCConnectSock, (struct sockaddr *)&tcpaddr, (socklen_t *)&len);
                    if (p->TWCTraceSock == -1) {
                        perror("TWCTrace");
                        p->TWCTraceSock = 0;
                    } else {
                        int socketok = 1;                                   /* line 545 */
                        int optval;                                         /* line 546 */
                        socklen_t optlen = sizeof(optval);                  /* line 547 */

                        if (fcntl(p->TWCTraceSock, F_SETFL, O_NONBLOCK) != 0) {
                            perror("TWCTrace");
                            shutdown(p->TWCTraceSock, SHUT_RDWR);
                            p->TWCTraceSock = 0;
                            socketok = 0;
                        }
                        optval = 1;
                        if (setsockopt(p->TWCTraceSock, SOL_SOCKET, SO_KEEPALIVE, &optval, optlen) != 0) {
                            perror("TWCTrace");
                            shutdown(p->TWCTraceSock, SHUT_RDWR);
                            p->TWCTraceSock = 0;
                            socketok = 0;
                        }
                        {
                            struct linger linger;                           /* line 569 */

                            linger.l_onoff = 1;
                            linger.l_linger = 0;
                            if (setsockopt(p->TWCTraceSock, SOL_SOCKET, SO_LINGER, &linger, sizeof(linger)) != 0) {
                                perror("TWCTrace");
                                shutdown(p->TWCTraceSock, SHUT_RDWR);
                                p->TWCTraceSock = 0;
                                socketok = 0;
                            }
                        }
                        if (socketok)
                            break;
                    }
                }
            } while (p->status != TWCTrace_Destroy);

            TWCMutexLock(&p->priv->mutex);
            if (p->status == TWCTrace_Destroy) {
                TWCMutexUnlock(&p->priv->mutex);
                puts("TWCTrace: Worker exiting");
                return NULL;
            }
            p->status = TWCTrace_Connected;
            printf("TWCTrace: Accepted connection from %s\n", inet_ntoa(tcpaddr.sin_addr));
            TWCMutexUnlock(&p->priv->mutex);

            /* connected: commands from the client, trace output to the client */
            nfds = MAX(p->priv->pipefd[0], p->TWCTraceSock) + 1;
            p->priv->focus = NULL;
            sprintf(str, "%% ");
            if (_TWCTraceWrite(p, str, strlen(str)) == 0) {
                do {
                    tv.tv_sec = p->settings.timeout / 1000000;
                    tv.tv_usec = p->settings.timeout % 1000000;
                    FD_ZERO(&rfds);                                         /* line 612 */
                    FD_SET(p->TWCTraceSock, &rfds);
                    FD_SET(p->priv->pipefd[0], &rfds);
                    select(nfds, &rfds, NULL, NULL, &tv);

                    if (FD_ISSET(p->priv->pipefd[0], &rfds)) {
                        while ((len = read(p->priv->pipefd[0], str, sizeof(str))) > 0) {
                            if (_TWCTraceWrite(p, str, len) != 0)
                                goto disconnect;    /* INFERRED: label name */
                        }
                    }

                    if (FD_ISSET(p->TWCTraceSock, &rfds)) {
                        int len;                                            /* line 626 */

                        len = read(p->TWCTraceSock, cmd, sizeof(cmd) - 1);
                        if (len == 0)
                            goto disconnect;        /* EOF */
                        cmd[len] = '\0';
                        if (_TWCTraceDoCommand(p, cmd, len) != 0)
                            goto disconnect;
                        while ((len = read(p->priv->pipefd[0], str, sizeof(str))) > 0) {
                            if (_TWCTraceWrite(p, str, len) != 0)
                                goto disconnect;
                        }
                        if (p->priv->focus == NULL)
                            len = sprintf(str, "%% ");
                        else if (p->priv->focus->alias[0] != '\0')
                            len = sprintf(str, "%s%% ", p->priv->focus->alias);
                        else
                            len = sprintf(str, "%s(%d)%% ", p->priv->focus->name, p->priv->focus->iface.id);
                        _TWCTraceWrite(p, str, len + 1);
                    }
                } while (p->status != TWCTrace_Destroy);
            }
disconnect:
            TWCMutexLock(&p->priv->mutex);
            printf("TWCTrace: Lost connection to %s\n", inet_ntoa(tcpaddr.sin_addr));
            if (p->status == TWCTrace_Destroy) {
                TWCMutexUnlock(&p->priv->mutex);
                puts("TWCTrace: Worker exiting");
                return NULL;
            }
            p->status = TWCTrace_Idle;
            TWCMutexUnlock(&p->priv->mutex);
            shutdown(p->TWCTraceSock, SHUT_RDWR);
            p->TWCTraceSock = 0;
        }
    }
}

/* dec line 668, 0x10005bf8; enc 0x1000abf4 (TWCDM6467Server 0x100089ec): one command line of the client; -1 = disconnect */
static int _TWCTraceDoCommand(TWCTrace_t *p, const char *cmd, int len)
{
    char msg[1024];                                                         /* line 669 */
    const char *arg;                                                        /* line 670 */
    struct _TWCTraceModuleInfo_s *cur = p->priv->head;                      /* line 671 */
    struct _TWCTraceModuleInfo_s *focus;                                    /* line 672 */
    int numarg;                                                             /* line 673 */
    char cmdname[32] = { 0 };                                               /* line 674 */
    int instance;                                                           /* line 675 */

    if (p->priv->focus == NULL) {
        /* module level */
        if (cmd[0] == 4 || cmd[0] == 5)         /* CTRL-D / CTRL-E: disconnect */
            return -1;

        numarg = sscanf(cmd, "%s %d", cmdname, &instance);
        numarg = (numarg == EOF) ? 0 : numarg;
        while (cur != NULL) {
            focus = _FindModuleByName(cur, cmdname);
            if (focus == NULL)
                break;
            if (numarg == 1 || focus->iface.id == instance) {
                p->priv->focus = focus;
                break;
            }
            cur = focus->nxt;
        }

        if (p->priv->focus == NULL) {
            if (numarg == 0) {
                cur = p->priv->head;
                len = sprintf(msg, "%s\n", "Modules: ('CTRL-D' to exit trace, 'kill' to force exit)");
                _TWCTraceWrite(p, msg, len + 1);
                while (cur != NULL) {
                    instance = cur->iface.id;
                    if (cur->alias[0] != '\0')
                        len = sprintf(msg, "%s %d (alias = %s)\n", cur->name, instance, cur->alias);
                    else
                        len = sprintf(msg, "%s %d\n", cur->name, instance);
                    _TWCTraceWrite(p, msg, len + 1);
                    cur = cur->nxt;
                }
            } else {
                if (strcasecmp(cmdname, "kill") == 0)
                    exit(0);
                len = sprintf(msg, "'%s' is not a valid module\n", cmdname);
                _TWCTraceWrite(p, msg, len + 1);
            }
        }
    } else if (cmd[0] == 4 || cmd[0] == 5) {
        /* CTRL-D / CTRL-E: leave the module */
        strcpy(msg, "\n");
        len = strlen(msg);
        _TWCTraceWrite(p, msg, len + 1);
        p->priv->focus = NULL;
    } else {
        /* command level */
        numarg = sscanf(cmd, "%s %n", cmdname, &len);
        if (((numarg == EOF) ? 0 : numarg) == 0) {
            len = sprintf(msg, "%s\n", "Commands: ('CTRL-D' to exit module)\nmask [+/-] hexvalue");
            _TWCTraceWrite(p, msg, len + 1);
            for (instance = 0; instance != p->priv->focus->numcallbacks; instance++) {
                len = sprintf(msg, "%s\n", p->priv->focus->cbacks[instance].usage);
                _TWCTraceWrite(p, msg, len + 1);
            }
        } else {
            TWCTraceCallback_t *cb;                                         /* line 746 */

            arg = cmd + len;
            cb = NULL;
            for (instance = 0; instance != p->priv->focus->numcallbacks; instance++) {
                if (strcasecmp(cmdname, p->priv->focus->cbacks[instance].name) == 0) {
                    cb = &p->priv->focus->cbacks[instance];
                    break;
                }
            }

            if (cb != NULL) {
                cb->fxn(p->priv->focus->arg, arg);
            } else if (strcasecmp(cmdname, "mask") == 0) {
                int mode = -1;                                              /* line 769 */

                if (*arg == '+') {
                    mode = 0;
                    arg++;
                }
                if (*arg == '-') {
                    mode = 1;
                    arg++;
                }
                numarg = sscanf(arg, "%x", &instance);
                if (((numarg == EOF) ? 0 : numarg) != 0) {
                    switch (mode) {
                    case 0:
                        p->priv->focus->iface.mask |= instance;
                        break;
                    case 1:
                        p->priv->focus->iface.mask &= ~instance;
                        break;
                    case -1:
                        p->priv->focus->iface.mask = instance;
                        break;
                    }
                }
                len = sprintf(msg, "Current mask = 0x%x\n", p->priv->focus->iface.mask);
                _TWCTraceWrite(p, msg, len + 1);
            } else {
                len = sprintf(msg, "'%s' is not a valid command\n", cmdname);
                _TWCTraceWrite(p, msg, len + 1);
            }
        }
    }
    return 0;
}

/* dec line 832, 0x10006400; enc 0x10009a18 (TWCDM6467Server 0x10007810): SIGPIPE handler (SA_SIGINFO) */
static void _TWCTraceBrokenPipeAction(int signal, siginfo_t *info, void *context)
{
    printf("TWCTrace: Received signal %d\n", signal);
    printf("TWCTrace: Broken pipe originated in process %d\n", info->si_pid);
    /* si_fd shares its offset with si_uid */
    printf("TWCTrace: Broken pipe associated with descriptor %d\n", info->si_fd);
}

/* dec line 839, 0x10006478; enc 0x1000a8b0 (TWCDM6467Server 0x100086a8): send to the client; -1 when it is gone */
static int _TWCTraceWrite(TWCTrace_t *p, const void *data, int len)
{
    if (p->settings.fifomgr != NULL) {
        int wlen;                                                           /* line 842 */
        TWCFifoElement_t e;                                                 /* line 843 */

        TWCMutexLock(&p->priv->pipemutex);
        wlen = p->priv->out->Alloc(p->priv->out, &e, len + sizeof(TWCStdIoMsg_t));
        if (wlen == 0) {
            TWCStdIoMsg_t *iomsg = (TWCStdIoMsg_t *)e.user;                 /* line 849 */

            iomsg->type = Write;
            iomsg->param1 = 0;                 /* TWCStdIo_StdOut */
            iomsg->param2 = len;
            iomsg->paylen = len;
            memcpy(iomsg->payload, data, len);
            p->priv->out->Put(p->priv->out, &e, len + sizeof(TWCStdIoMsg_t));
        }
        TWCMutexUnlock(&p->priv->pipemutex);
        if (wlen == -1) {
            p->priv->writefail++;
            puts(data);                                     /* enc: puts */
        }
    } else {
        const char *ptr = data;                                             /* line 868 */
        ssize_t retval;                                                     /* line 869 */
        int wait = p->settings.timeout;                                     /* line 870 */

        while (len != 0) {
            if (p->TWCTraceSock == 0) {
                /* no client: syslog the (NUL-terminated) message, then write one
                 * string, NUL included, to fd 0 (TWCTraceSock) */
                char *end = (char *)&ptr[len - 1];                          /* line 881 */

                *end = '\0';
                syslog(LOG_USER | LOG_WARNING, "%s", ptr);
                retval = 1;
                while (*ptr++)
                    retval++;
                ptr -= retval;
                write(p->TWCTraceSock, ptr, retval);
            } else {
                retval = write(p->TWCTraceSock, ptr, len);
            }

            if (retval == -1) {
                fd_set wfds;                                                /* line 905 */
                struct timeval tv;                                          /* line 906 */

                if (errno != EAGAIN || wait == 0)
                    return -1;
                tv.tv_sec = wait / 1000000;
                tv.tv_usec = wait % 1000000;
                FD_ZERO(&wfds);                                             /* line 909 */
                FD_SET(p->TWCTraceSock, &wfds);
                select(p->TWCTraceSock + 1, NULL, &wfds, NULL, &tv);
                /* Linux select() leaves the unused time in tv */
                wait -= tv.tv_sec * 1000000 + tv.tv_usec;
            } else {
                len -= retval;
                ptr += retval;
            }
        }
    }
    return 0;
}

/* dec line 930, 0x100068dc; enc 0x1000a1dc (TWCDM6467Server 0x10007fd4) */
static struct _TWCTraceModuleInfo_s *_FindModuleByName(struct _TWCTraceModuleInfo_s *start, const char *name)
{
    if (name == NULL)
        return NULL;
    while (start != NULL) {
        if (strcasecmp(name, start->name) == 0)
            break;
        start = start->nxt;
    }
    return start;
}

/* dec line 942, 0x10006970; enc: inlined, no symbol */
static inline __attribute__((always_inline)) struct _TWCTraceModuleInfo_s *_FindModuleByPtr(struct _TWCTraceModuleInfo_s *start, const TWCModuleTrace_t *iface)
{
    while (start != NULL) {
        if (&start->iface == iface)
            break;
        start = start->nxt;
    }
    return start;
}

/* dec line 953, 0x100069cc; enc 0x10009fc8 (TWCDM6467Server 0x10007dc0): caller holds priv->mutex */
static void _RemoveModule(TWCTrace_t *p, struct _TWCTraceModuleInfo_s *mod)
{
    struct _TWCTraceModuleInfo_s *prev = mod->prev;                         /* line 954 */
    struct _TWCTraceModuleInfo_s *nxt = mod->nxt;                           /* line 955 */
    int i;                                                                  /* line 956 */
    char *str;                                                              /* line 957 */

    for (i = 0; i < mod->numcallbacks; i++) {
        str = (char *)mod->cbacks[i].name;      /* name and usage share this buffer */
        TWCFree(str, "TWCTrace.c", 1008);
    }
    if (i != 0)
        TWCFree(mod->cbacks, "TWCTrace.c", 1010);
    TWCFree(mod, "TWCTrace.c", 1011);

    /* the list is relinked after the free (only pointer values of mod are used) */
    if (p->priv->head == mod)
        p->priv->head = nxt;
    if (prev != NULL)
        prev->nxt = nxt;
    if (nxt != NULL)
        nxt->prev = prev;
    if (p->priv->focus == mod)
        p->priv->focus = NULL;
}

/* dec line 988, 0x10006b38; enc: inlined, no symbol: caller holds priv->mutex */
static inline __attribute__((always_inline)) struct _TWCTraceModuleInfo_s *_InsertModule(TWCTrace_t *p, TWCModuleInterface_t *iface)
{
    struct _TWCTraceModuleInfo_s *retval;                                   /* line 989 */
    int i;                                                                  /* line 990 */

    retval = TWCMalloc(sizeof(struct _TWCTraceModuleInfo_s), 1, 1, "TWCTrace.c", 1040);
    if (retval == NULL)
        return NULL;
    memset(retval, 0, sizeof(struct _TWCTraceModuleInfo_s));

    strcpy(retval->name, iface->name);
    if (iface->alias != NULL)
        strcpy(retval->alias, iface->alias);
    retval->iface.name = retval->name;
    retval->iface.alias = retval->alias;
    retval->iface.mask = p->settings.defmask;

    {
        int id = -1;                                                        /* line 1004 */
        struct _TWCTraceModuleInfo_s *start;                                /* line 1005 */

        /* instance id: one more than the highest id of a module of the same name */
        start = p->priv->head;
        while ((start = _FindModuleByName(start, retval->name)) != NULL) {
            id = MAX(start->iface.id, id);
            start = start->nxt;
        }
        retval->iface.id = id + 1;
    }

    retval->numcallbacks = iface->numcallbacks;
    retval->arg = iface->arg;
    if (retval->numcallbacks != 0) {
        retval->cbacks = TWCMalloc(retval->numcallbacks * sizeof(TWCTraceCallback_t), 1, 1, "TWCTrace.c", 1067);
        if (retval->cbacks == NULL) {
            TWCFree(retval, "TWCTrace.c", 1070);
            return NULL;
        }
        for (i = 0; i < retval->numcallbacks; i++) {
            char *str;                                                      /* line 1028 */

            retval->cbacks[i].fxn = iface->callbacks[i].fxn;
            /* "name\0usage\0" in one buffer */
            str = TWCMalloc(strlen(iface->callbacks[i].name) + strlen(iface->callbacks[i].usage) + 2,
                            1, 1, "TWCTrace.c", 1079);
            if (str == NULL) {
                /* frees entries i..1 (entry i is not allocated yet, entry 0 leaks), as
                 * in the original */
                while (i != 0) {
                    str = (char *)retval->cbacks[i].name;
                    TWCFree(str, "TWCTrace.c", 1085);
                    i--;
                }
                TWCFree(retval->cbacks, "TWCTrace.c", 1088);
                TWCFree(retval, "TWCTrace.c", 1089);
                return NULL;
            }
            strcpy(str, iface->callbacks[i].name);
            strcpy(str + strlen(iface->callbacks[i].name) + 1, iface->callbacks[i].usage);
            retval->cbacks[i].name = str;
            retval->cbacks[i].usage = str + strlen(iface->callbacks[i].name) + 1;
        }
    }

    if (p->priv->head != NULL) {
        retval->nxt = p->priv->head;
        p->priv->head->prev = retval;
    }
    p->priv->head = retval;
    return retval;
}
