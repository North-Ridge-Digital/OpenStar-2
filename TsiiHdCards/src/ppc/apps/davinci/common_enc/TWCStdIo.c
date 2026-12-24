/*
 * TWCStdIo.c - local file-I/O implementation behind TWCStdIo_t (TWC common library).
 *
 * Reconstructed from the decoder TWCDM6467Server (compile unit TWCStdIo.c, .text
 * 0x1000ddcc..0x1000e4b4, gcc 4.2.2 -O0 with DWARF). Each function carries its DWARF decl
 * line ("line N") and original address; names, prototypes and locals are from the DWARF.
 *
 * TWCStdIoGetStd() returns the process's TWCStdIo_t (first call: the built-in _TWCStdIo
 * below); TWCStdIoSetStd() replaces it and returns the previous one. Handles are indexes
 * into _handlemap[16], a table of Unix file descriptors (-1 = free). The first call maps
 * the predefined handles TWCStdIo_StdOut (0) -> fd 1, TWCStdIo_StdErr (1) -> fd 2,
 * TWCStdIo_StdIn (2) -> fd 0; they cannot be closed. Open takes the first free slot (also
 * 0..2 never, they are mapped), translates TWCStdIo_WRONLY/RDWR/CREAT to O_WRONLY/O_RDWR/
 * O_CREAT, always adds O_LARGEFILE and creates with mode 0700. Read and Write return 0
 * (not -1) when the system call fails, -1 for a bad handle; Seek takes TWCStdIo_Set/Cur/End.
 * TWCStdIoMaster.c serves the DM6467's remote requests with these functions.
 *
 * Encoder revision (TWCEncServer 0x1000955c-0x10009934), changes marked "enc:": Open adds
 * O_TRUNC to WRONLY and RDWR and creates with mode 0777; Close fsyncs first; open/lseek
 * with 32-bit off_t instead of open64/lseek64 (the 64-bit Seek offset is truncated).
 */
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>

#include "TWCStdIo.h"
#include "TWCMutex.h"

static int _TWCStdIo_Open(TWCStdIo_t *stdio, char *pathname, int flags);
static int _TWCStdIo_Close(TWCStdIo_t *stdio, int fd);
static int _TWCStdIo_Read(TWCStdIo_t *stdio, int fd, void *buf, int count);
static int _TWCStdIo_Write(TWCStdIo_t *stdio, int fd, void *buf, int count);
static unsigned long long _TWCStdIo_Seek(TWCStdIo_t *stdio, int fd, long long offset, int inw);

static int _handlemap[16];                                                  /* line 17 */

/* line 26, .data 0x100519ac */
static TWCStdIo_t _TWCStdIo = {
    _TWCStdIo_Open,
    _TWCStdIo_Close,
    _TWCStdIo_Read,
    _TWCStdIo_Write,
    _TWCStdIo_Seek,
};

TWCMutex_t _TWCStdioLock;                                                   /* line 32 */
TWCStdIo_t *_TWCStdIostd;                                                   /* line 33 */

/* dec line 36, 0x1000ddcc; enc 0x1000955c (TWCDM6467Server 0x10007354) */
TWCStdIo_t *TWCStdIoGetStd(void)
{
    if (_TWCStdIostd == NULL) {
        TWCMutexCreate(&_TWCStdioLock);
        memset(_handlemap, 0xff, sizeof(_handlemap));       /* all -1 */
        _handlemap[TWCStdIo_StdOut] = STDOUT_FILENO;
        _handlemap[TWCStdIo_StdErr] = STDERR_FILENO;
        _handlemap[TWCStdIo_StdIn] = STDIN_FILENO;
        _TWCStdIostd = &_TWCStdIo;
    }
    return _TWCStdIostd;
}

/* dec line 58, 0x1000de74; enc 0x10009614 (TWCDM6467Server 0x1000740c) */
TWCStdIo_t *TWCStdIoSetStd(TWCStdIo_t *std)
{
    TWCStdIo_t *retval;                                                     /* line 59 */

    retval = TWCStdIoGetStd();
    _TWCStdIostd = std;
    return retval;
}

/* dec line 66, 0x1000dec4; enc 0x10009810 (TWCDM6467Server 0x10007608): returns the handle or -1 */
static int _TWCStdIo_Open(TWCStdIo_t *stdio, char *pathname, int flags)
{
    int i;                                                                  /* line 67 */

    TWCMutexLock(&_TWCStdioLock);
    for (i = 0; i < 16; i++) {
        if (_handlemap[i] == -1) {
            _handlemap[i] = 0;                  /* reserve the slot */
            break;
        }
    }
    TWCMutexUnlock(&_TWCStdioLock);
    if (i == 16)
        return -1;

    {
        int unixflags = O_LARGEFILE;                                        /* line 86 */

        unixflags |= (flags & TWCStdIo_WRONLY) ? O_WRONLY | O_TRUNC : 0;   /* enc: O_TRUNC */
        unixflags |= (flags & TWCStdIo_RDWR) ? O_RDWR | O_TRUNC : 0;       /* enc: O_TRUNC */
        unixflags |= (flags & TWCStdIo_CREAT) ? O_CREAT : 0;
        /* TWCStdIo_RDONLY is O_RDONLY (0) */
        _handlemap[i] = open(pathname, unixflags, 0777);                     /* enc: open, 0777 */
    }
    if (_handlemap[i] == -1)
        return -1;          /* open's -1 has freed the slot again */
    return i;
}

/* dec line 114, 0x1000e0a0; enc 0x100097a0 (TWCDM6467Server 0x10007598) */
static int _TWCStdIo_Close(TWCStdIo_t *stdio, int fd)
{
    int retval;                                                             /* line 115 */

    if (fd < 0 || fd >= 16 || _handlemap[fd] == -1)
        return -1;
    if (fd == TWCStdIo_StdOut || fd == TWCStdIo_StdErr || fd == TWCStdIo_StdIn)
        return -1;
    fsync(_handlemap[fd]);                                                  /* enc: new */
    retval = close(_handlemap[fd]);
    _handlemap[fd] = -1;
    return retval;
}

/* dec line 140, 0x1000e1a0; enc 0x10009744 (TWCDM6467Server 0x1000753c) */
static int _TWCStdIo_Read(TWCStdIo_t *stdio, int fd, void *buf, int count)
{
    int retval;                                                             /* line 141 */

    if (fd < 0 || fd >= 16 || _handlemap[fd] == -1)
        return -1;
    retval = read(_handlemap[fd], buf, count);
    if (retval == -1)
        retval = 0;
    return retval;
}

/* dec line 162, 0x1000e280; enc 0x100096e8 (TWCDM6467Server 0x100074e0) */
static int _TWCStdIo_Write(TWCStdIo_t *stdio, int fd, void *buf, int count)
{
    int retval;                                                             /* line 163 */

    if (fd < 0 || fd >= 16 || _handlemap[fd] == -1)
        return -1;
    retval = write(_handlemap[fd], buf, count);
    if (retval == -1)
        retval = 0;
    return retval;
}

/* dec line 186, 0x1000e360; enc 0x10009648 (TWCDM6467Server 0x10007440) */
static unsigned long long _TWCStdIo_Seek(TWCStdIo_t *stdio, int fd, long long offset, int inw)
{
    unsigned long long retval;                                              /* line 187 */
    int whence;                                                             /* line 188 */

    if (fd < 0 || fd >= 16 || _handlemap[fd] == -1)
        return -1;
    switch (inw) {
    case TWCStdIo_Set:
        whence = SEEK_SET;
        break;
    case TWCStdIo_Cur:
        whence = SEEK_CUR;
        break;
    case TWCStdIo_End:
        whence = SEEK_END;
        break;
    default:
        return -1;
    }
    retval = lseek(_handlemap[fd], offset, whence);                         /* enc: lseek */
    return retval;
}
