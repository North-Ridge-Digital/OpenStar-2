/*
 * TWCStdIoMaster.c - serves the remote file I/O of the DM6467 (TWC common library).
 *
 * Reconstructed from the decoder TWCDM6467Server (compile unit TWCStdIoMaster.c, .text
 * 0x1000e4b4..0x1000f108, gcc 4.2.2 -O0 with DWARF). Each function carries its DWARF decl
 * line ("line N") and original address; names, prototypes and locals are from the DWARF.
 * The unit's out-of-line copies of the <asm/byteorder.h> inlines (__fswab64 0x1000efd4,
 * __fswab32 0x1000f070, ___swab32 0x1000f0b0) come from __cpu_to_le32/__le64_to_cpu & co.
 *
 * Protocol: the peer (the DSP-side TWCStdIo client) sends TWCStdIoMsg_t requests
 * (TWCStdIoFifo.h; header 128 bytes, every field little-endian) on the consumer FIFO
 * "StdioConsumer" (settings.consumerId, default 1005) and receives answers on the producer
 * FIFO "StdioProducer" (settings.producerId, default 1004). Both FIFOs: 64 fixed-size
 * elements of 1152 bytes (128-byte header + up to 1024 bytes payload), 73728-byte buffer.
 *   Open  (0x1000)  param1 = TWCStdIo_* flags, payload = path (NUL-terminated)
 *                   -> RetOpen (0x1005), param1 = handle or -1
 *   Close (0x1001)  param1 = handle                          (no answer)
 *   Read  (0x1002)  param1 = handle, param2 = byte count
 *                   -> one RetRead (0x1007) per chunk of at most 1024 bytes: param1 = bytes
 *                      in this chunk, payload = data (paylen is not set); the sequence ends
 *                      when the count is satisfied or a read returns 0 (EOF or error)
 *   Write (0x1003)  param1 = handle, param2 = count, payload = data   (no answer); handles
 *                   0 and 1 (TWCStdIo_StdOut/StdErr) are not written to a file but printed
 *                   with TWCTracePrintf(NULL, payload) - the payload is the format string
 *   Seek  (0x1004)  param1 = handle, param2 = offset, param3 = TWCStdIo_Set/Cur/End
 *                   -> RetSeek (0x1009), param1 = new position or -1
 *   other           "Unrecognized IO command: %d" on the trace
 * The service thread keeps one answer element allocated in advance (needRetval): it
 * allocates before it takes a request, so a request that is answered always has its
 * element. Requests are polled: when the consumer FIFO is empty the thread sleeps
 * settings.servicePeriod ns (default 10 ms). TWCStdIoMasterDestroy sets res->done and
 * joins the thread. Requests are served with settings.baseIo (default TWCStdIoGetStd()).
 *
 * Encoder revision (TWCEncServer 0x1000c960-0x1000d3e0), changes marked "enc:": both FIFOs
 * have 128 elements (147456-byte buffers); a second TWCStdIo_t, settings.fileIo (default
 * TWCStdIoGetStd() too), serves Open and Close and every Read/Write/Seek on a handle above
 * TWCStdIo_StdIn (2); handles 0..2 go to baseIo (Write to 0/1 is still printed on the
 * trace); the short-write warning ends with a newline.
 */
#include <string.h>
#include <pthread.h>
#include <asm/byteorder.h>

#include "TWCStdIoMaster.h"
#include "TWCStdIoFifo.h"
#include "TWCFifo.h"
#include "TWCTrace.h"
#include "TWCTime.h"
#include "TWCMemory.h"

static void *_TWCStdIoMasterService(void *arg);

/* dec line 17, 0x1000e4b4; enc 0x1000ca38 (TWCDM6467Server 0x1000a830) */
int TWCStdIoMasterCreate(TWCStdIoMaster_t *p, TWCStdIoMasterSettings_t *config)
{
    memset(p, 0, sizeof(TWCStdIoMaster_t));
    /* INFERRED: TWCMalloc/TWCFree calls were a macro passing __FILE__, __LINE__ */
    p->res = TWCMalloc(sizeof(TWCStdIoMasterInternal_t), 1, 1, "TWCStdIoMaster.c", 19);
    if (p->res == NULL)
        return -1;
    p->config = *config;

    {
        TWCFifoProducerSettings_t settings;                                 /* line 25 */

        TWCFifoProducerSetDefaults(&settings);
        settings.id = p->config.producerId;
        settings.name = "StdioProducer";
        settings.maxAllocSize = sizeof(TWCStdIoMsg_t) + 1024;
        settings.fixedAlloc = 1;
        settings.fifoLen = 128 * (sizeof(TWCStdIoMsg_t) + 1024);     /* enc: 128 elements */
        settings.fifoElements = 128;
        settings.allocTimeOut = p->config.servicePeriod / 10000;
        p->out = p->config.fifomgr->ProducerCreate(p->config.fifomgr, &settings);
        if (p->out == NULL) {
            TWCTracePrintf(NULL, "Could not create producer FIFO for StdIo master\n");
            TWCFree(p->res, "TWCStdIoMaster.c", 39);
            p->res = NULL;
            return -1;
        }
    }
    {
        TWCFifoConsumerSettings_t settings;                                 /* line 47 */

        TWCFifoConsumerSetDefaults(&settings);
        settings.id = p->config.consumerId;
        settings.name = "StdioConsumer";
        settings.maxAllocSize = sizeof(TWCStdIoMsg_t) + 1024;
        settings.fixedAlloc = 1;
        settings.fifoLen = 128 * (sizeof(TWCStdIoMsg_t) + 1024);     /* enc: 128 elements */
        settings.fifoElements = 128;
        settings.getTimeOut = 0;
        p->in = p->config.fifomgr->ConsumerCreate(p->config.fifomgr, &settings);
        if (p->in == NULL) {
            TWCTracePrintf(NULL, "Could not consumer FIFO for StdIo master\n");
            TWCFifoProducerDestroy(p->out);
            TWCFree(p->res, "TWCStdIoMaster.c", 62);
            p->res = NULL;
            return -1;
        }
    }

    if (pthread_create(&p->res->svcThread, NULL, _TWCStdIoMasterService, p) != 0) {
        TWCTracePrintf(NULL, "Could not start StdIo master service thread\n");
        TWCFifoConsumerDestroy(p->in);
        TWCFifoProducerDestroy(p->out);
        TWCFree(p->res, "TWCStdIoMaster.c", 77);
        p->res = NULL;
        return -1;
    }
    return 0;
}

/* dec line 86, 0x1000e7e8; enc 0x1000c9d4 (TWCDM6467Server 0x1000a7cc) */
void TWCStdIoMasterSetDefaults(TWCStdIoMasterSettings_t *settings)
{
    memset(settings, 0, sizeof(TWCStdIoMasterSettings_t));
    settings->producerId = 1004;
    settings->consumerId = 1005;
    settings->servicePeriod = 10000000;     /* ns */
    settings->baseIo = TWCStdIoGetStd();
    settings->fileIo = TWCStdIoGetStd();    /* enc: new */
}

/* dec line 95, 0x1000e860; enc 0x1000c960 (TWCDM6467Server 0x1000a758) */
void TWCStdIoMasterDestroy(TWCStdIoMaster_t *p)
{
    if (p->res == NULL)
        return;
    p->res->done = 1;
    pthread_join(p->res->svcThread, NULL);
    TWCFifoConsumerDestroy(p->in);
    TWCFifoProducerDestroy(p->out);
    TWCFree(p->res, "TWCStdIoMaster.c", 103);
    p->res = NULL;
}

/* dec line 108, 0x1000e910; enc 0x1000cca4 (TWCDM6467Server 0x1000aa9c): the service thread */
static void *_TWCStdIoMasterService(void *arg)
{
    TWCStdIoMaster_t *p = arg;                                              /* line 109 */
    TWCFifo_t *out;                                                         /* line 110 */
    TWCFifo_t *in;                                                          /* line 111 */
    int needRetval;                                                         /* line 112 */
    int handle;                                                             /* line 113 */
    TWCFifoElement_t cmd;                                                   /* line 114 */
    TWCFifoElement_t retval;                                                /* line 115 */
    TWCStdIo_t *io;                                                         /* line 116 */
    TWCStdIo_t *fio;                                    /* enc: new, INFERRED name */

    io = p->config.baseIo;
    fio = p->config.fileIo;
    out = (TWCFifo_t *)p->out;
    in = (TWCFifo_t *)p->in;
    needRetval = 1;

    while (!p->res->done) {
        /* have an answer element ready before taking a request */
        while (!p->res->done && needRetval) {
            if (out->Alloc(out, &retval, sizeof(TWCStdIoMsg_t) + 1024) == 0)
                needRetval = 0;
        }

        while (in->Get(in, &cmd) == 0) {
            TWCStdIoMsg_t *msg = (TWCStdIoMsg_t *)cmd.user;                 /* line 136 */

            while (!p->res->done && needRetval) {
                if (out->Alloc(out, &retval, sizeof(TWCStdIoMsg_t) + 1024) == 0)
                    needRetval = 0;
            }

            switch (__le32_to_cpu(msg->type)) {
            case Open: {
                char *pathname = (char *)msg->payload;                      /* line 150 */
                int flags = __le64_to_cpu(msg->param1);                     /* line 151 */
                int handle;                                                 /* line 152 */

                handle = fio->Open(fio, pathname, flags);           /* enc: fileIo */
                msg = (TWCStdIoMsg_t *)retval.user;
                msg->type = __cpu_to_le32(RetOpen);
                msg->param1 = __cpu_to_le64((long long)handle);
                out->Put(out, &retval, sizeof(TWCStdIoMsg_t));
                needRetval = 1;
                break;
            }

            case Close:
                handle = __le64_to_cpu(msg->param1);
                fio->Close(fio, handle);                            /* enc: fileIo */
                break;

            case Read: {
                int count;                                                  /* line 169 */
                int tmp;                                                    /* line 170 */
                int cursz;                                                  /* line 171 */

                count = __le64_to_cpu(msg->param2);
                handle = __le64_to_cpu(msg->param1);
                while (count != 0 && !p->res->done) {
                    msg = (TWCStdIoMsg_t *)retval.user;
                    msg->type = __cpu_to_le32(RetRead);
                    cursz = (count > 1024) ? 1024 : count;
                    if (handle > TWCStdIo_StdIn)                    /* enc: fileIo for files */
                        tmp = fio->Read(fio, handle, msg->payload, cursz);
                    else
                        tmp = io->Read(io, handle, msg->payload, cursz);
                    count -= tmp;
                    msg->param1 = __cpu_to_le64((long long)tmp);
                    out->Put(out, &retval, tmp + sizeof(TWCStdIoMsg_t));
                    if (count == 0) {
                        needRetval = 1;
                    } else {
                        /* next chunk: allocate its element now */
                        while (!p->res->done) {
                            if (out->Alloc(out, &retval, sizeof(TWCStdIoMsg_t) + 1024) == 0)
                                break;
                        }
                    }
                    if (tmp == 0)
                        break;
                }
                break;
            }

            case Write: {
                int tmp;                                                    /* line 205 */
                int count;                                                  /* line 206 */

                count = __le64_to_cpu(msg->param2);
                handle = __le64_to_cpu(msg->param1);
                if (handle == TWCStdIo_StdOut || handle == TWCStdIo_StdErr) {
                    TWCTracePrintf(NULL, (const char *)msg->payload);
                } else {
                    if (handle > TWCStdIo_StdIn)                    /* enc: fileIo for files */
                        tmp = fio->Write(fio, handle, msg->payload, count);
                    else
                        tmp = io->Write(io, handle, msg->payload, count);
                    if (tmp != count)                               /* enc: newline added */
                        TWCTracePrintf(NULL, "Warning: Only %d of %d bytes written.\n", tmp, count);
                }
                break;
            }

            case Seek: {
                unsigned long long tmp;                                     /* line 225 */
                unsigned long long offset;                                  /* line 226 */
                int whence;                                                 /* line 227 */

                offset = __le64_to_cpu(msg->param2);
                whence = __le64_to_cpu(msg->param3);
                handle = __le64_to_cpu(msg->param1);
                if (handle > TWCStdIo_StdIn)                        /* enc: fileIo for files */
                    tmp = fio->Seek(fio, handle, offset, whence);
                else
                    tmp = io->Seek(io, handle, offset, whence);
                msg = (TWCStdIoMsg_t *)retval.user;
                msg->type = __cpu_to_le32(RetSeek);
                msg->param1 = __cpu_to_le64(tmp);
                out->Put(out, &retval, sizeof(TWCStdIoMsg_t));
                needRetval = 1;
                break;
            }

            default:
                TWCTracePrintf(NULL, "Unrecognized IO command: %d\n", __le32_to_cpu(msg->type));
                break;
            }

            in->Free(in, &cmd);
        }

        TWCSleep(p->config.servicePeriod);
    }
    return NULL;
}
