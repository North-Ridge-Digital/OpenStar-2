/*
 * TWCStdIo.h - file-I/O abstraction of the TWC common library. TWCStdIoGetStd() returns the
 * local implementation (open/close/read/write/lseek64 on this host); TWCStdIoMaster serves
 * the DM6467's remote file requests with it.
 */
#ifndef TWCSTDIO_H
#define TWCSTDIO_H

#include "TWCMutex.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TWCStdIo_s TWCStdIo_t;                                     /* line 30 */

typedef int (*Open_f)(TWCStdIo_t *, char *, int);                         /* line 63 */
typedef int (*Close_f)(TWCStdIo_t *, int);                                /* line 70 */
typedef int (*Read_f)(TWCStdIo_t *, int, void *, int);                    /* line 80 */
typedef int (*Write_f)(TWCStdIo_t *, int, void *, int);                   /* line 89 */
typedef unsigned long long (*Seek_f)(TWCStdIo_t *, int, long long, int);  /* line 99 */

/* line 30, size 0x14 */
struct TWCStdIo_s {
    Open_f Open;
    Close_f Close;
    Read_f Read;
    Write_f Write;
    Seek_f Seek;
};

/* line 34 */
enum TWCStdIo_flags {
    TWCStdIo_RDONLY = 1,
    TWCStdIo_WRONLY = 2,
    TWCStdIo_RDWR = 4,
    TWCStdIo_CREAT = 8,
};

/* line 43 */
enum TWCStdIo_offset {
    TWCStdIo_Set = 0,
    TWCStdIo_Cur = 1,
    TWCStdIo_End = 2,
};

/* line 51: predefined handles */
enum TWCStdIo_handle {
    TWCStdIo_StdOut = 0,
    TWCStdIo_StdErr = 1,
    TWCStdIo_StdIn = 2,
};

TWCStdIo_t *TWCStdIoGetStd(void);
TWCStdIo_t *TWCStdIoSetStd(TWCStdIo_t *std);

extern TWCMutex_t _TWCStdioLock;       /* TWCStdIo.c line 32 */
extern TWCStdIo_t *_TWCStdIostd;       /* TWCStdIo.c line 33 */

#ifdef __cplusplus
}
#endif
#endif
