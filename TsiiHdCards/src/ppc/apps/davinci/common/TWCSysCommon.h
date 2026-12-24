/*
 * TWCSysCommon.h - generic 128-byte system message (FIFO master control channel).
 */
#ifndef TWCSYSCOMMON_H
#define TWCSYSCOMMON_H

/* line 29, size 0x80 */
struct TWCSysMsg_s {
    int type;
    int arg0;
    int arg1;
    int pad[29];
};
typedef struct TWCSysMsg_s TWCSysMsg_t;                                   /* line 34 */

#endif
