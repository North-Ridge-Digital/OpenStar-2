/*
 * TWCTrace.h - TCP trace/command console of the TWC common library. A TWCTrace_t listens
 * on a TCP port (TWCDM6467Server: 1234 + decNum); modules attach with a name, an alias and
 * a table of commands; TWCTracePrintf output is routed to the connected client.
 * Types from the DWARF of the decoder TWCDM6467Server.
 */
#ifndef TWCTRACE_H
#define TWCTRACE_H

#include <pthread.h>
#include <signal.h>
#include "TWCMutex.h"
#include "TWCSem.h"

#ifdef __cplusplus
extern "C" {
#endif

struct TWCFifo_s;
struct TWCFifoManager_s;

typedef struct TWCTraceInternal_s TWCTraceInternal_t;                     /* line 30 */

/* line 30 (TWCTrace.c), size 0xb8 */
struct TWCTraceInternal_s {
    struct _TWCTraceModuleInfo_s *head;     /* 0x00 attached modules */
    struct _TWCTraceModuleInfo_s *focus;    /* 0x04 module selected by the client */
    pthread_t TWCworkerID;                  /* 0x08 _TWCTraceThread */
    TWCMutex_t mutex;                       /* 0x0c */
    TWCMutex_t pipemutex;                   /* 0x10 */
    int writefail;                          /* 0x14 */
    TWCSem_t startup;                       /* 0x18 */
    int pipefd[2];                          /* 0x1c wake-up pipe of the worker */
    struct sigaction oldBrokenPipe;         /* 0x24 */
    struct TWCFifo_s *out;                  /* 0xb0 */
    struct TWCFifo_s *in;                   /* 0xb4 */
};

/* line 35 */
enum TWCTraceStatus_e {
    TWCTrace_Create = 0,
    TWCTrace_Idle = 1,
    TWCTrace_Connected = 2,
    TWCTrace_Destroy = 3,
};
typedef enum TWCTraceStatus_e TWCTraceStatus_t;                           /* line 40 */

/* line 44: module trace mask bits */
enum TWCTraceStd_e {
    TWCTraceStd_Error = 1,
    TWCTraceStd_Warn = 2,
    TWCTraceStd_Trace = 4,
    TWCTraceStd_User = 4096,
};

/* line 53, size 0x10 */
struct TWCTraceSettings_s {
    int port;                               /* TCP port */
    int timeout;
    int defmask;                            /* default module mask */
    struct TWCFifoManager_s *fifomgr;
};
typedef struct TWCTraceSettings_s TWCTraceSettings_t;                     /* line 58 */

/* line 62, size 0x24 */
struct TWCTrace_s {
    TWCTraceStatus_t status;                /* 0x00 */
    int freeSelf;                           /* 0x04 */
    int TWCConnectSock;                     /* 0x08 listening socket */
    int TWCTraceSock;                       /* 0x0c connected client */
    TWCTraceInternal_t *priv;               /* 0x10 */
    TWCTraceSettings_t settings;            /* 0x14 */
};
typedef struct TWCTrace_s TWCTrace_t;                                     /* line 69 */

typedef void (*TWCTraceCallback_f)(void *, const char *);                 /* line 72 */

/* line 76, size 0xc: one console command of a module */
struct TWCTraceCallback_s {
    TWCTraceCallback_f fxn;
    const char *name;
    const char *usage;
};
typedef struct TWCTraceCallback_s TWCTraceCallback_t;                     /* line 81 */

/* line 85, size 0x14 */
struct TWCModuleInterface_s {
    void *arg;
    const char *name;
    const char *alias;
    TWCTraceCallback_t *callbacks;
    int numcallbacks;
};
typedef struct TWCModuleInterface_s TWCModuleInterface_t;                 /* line 91 */

/* line 96, size 0x10: handle returned by TWCTraceAttachModule */
struct TWCModuleTrace_s {
    const char *name;
    char *alias;
    int id;
    int mask;
};
typedef struct TWCModuleTrace_s TWCModuleTrace_t;                         /* line 101 */

TWCTrace_t *TWCTraceCreate(TWCTrace_t *in);
void TWCTraceDestroy(TWCTrace_t *p);
void TWCTraceSetDefaults(TWCTraceSettings_t *settings);
int  TWCTraceStart(TWCTrace_t *p, TWCTraceSettings_t *settings);
TWCModuleTrace_t *TWCTraceAttachModule(TWCModuleInterface_t *mod);
void TWCTraceDetachModule(TWCModuleTrace_t *mod);
void TWCTracePrintf(TWCModuleTrace_t *mod, const char *fmt, ...);
void TWCTraceDumpHex(TWCModuleTrace_t *mod, void *data_, int len);
void TWCTraceDumpDword(TWCModuleTrace_t *mod, void *data_, int len);     /* enc: new (0x10009c70) */

#ifdef __cplusplus
}
#endif
#endif
