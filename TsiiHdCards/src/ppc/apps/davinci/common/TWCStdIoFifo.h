/*
 * TWCStdIoFifo.h - the remote-file-I/O message carried over the StdIo FIFO pair.
 */
#ifndef TWCSTDIOFIFO_H
#define TWCSTDIOFIFO_H

/* line 14 */
enum TWCStdIoMsgType_e {
    Open = 4096,
    Close = 4097,
    Read = 4098,
    Write = 4099,
    Seek = 4100,
    RetOpen = 4101,
    RetClose = 4102,
    RetRead = 4103,
    RetWrite = 4104,
    RetSeek = 4105,
};
typedef enum TWCStdIoMsgType_e TWCStdIoMsgType_t;                         /* line 25 */

/* line 28, size 0x80 + payload (all fields little-endian on the wire) */
struct TWCStdIoMsg_s {
    TWCStdIoMsgType_t type;
    unsigned int paylen;
    unsigned long long param1;
    unsigned long long param2;
    unsigned long long param3;
    unsigned char pad[96];
    unsigned char payload[];
};
typedef struct TWCStdIoMsg_s TWCStdIoMsg_t;                               /* line 36 */

#endif
