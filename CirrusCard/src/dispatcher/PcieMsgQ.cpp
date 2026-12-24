/*
 * PcieMsgQ.cpp -- reconstructed from dispatcher.arm 6.15.0.5692 (0x127DC .. 0x12E3C).
 *
 * The card owns the layout of the message area: the constructor maps it from /dev/mem and
 * writes both ring descriptors (offsets from the start of the area, which is BAR2 offset 0
 * on the host): FROM_PC ring = [0x28, 0x28+from_pc_size), TO_PC ring follows it. The host
 * driver only reads start/end (TsiiReadSharedRegister) and moves its own next_wr/next_rd.
 *
 * Original behaviour kept: the mapping length is to_pc_size + 16 + from_pc_size although
 * the header is sizeof(TsiiMsgq) = 40 bytes (harmless: mmap rounds up to whole pages);
 * embedded_sync is not initialised by the constructor; recv() does not check the
 * signature of the message found at the ring start after a rollover; a failed open/mmap
 * leaves fd = -1 / queue = NULL and the first send()/recv() asserts.
 */
#include "PcieMsgQ.h"

#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define QUEUE_BASE ((uint8_t *)queue)

/* Card -> host. Returns -1 when the TO_PC ring has no room. */




































































/* @0x128C8 */
int PcieMsgQ::send(TsiiMsgHeaderStruct *msg)
{
    assert(fd > 0);
    assert(queue != NULL);
    assert(msg != NULL);
    TsiiMsgqAdmin *q = &queue->queues[MSGQ_TO_PC];
    unsigned queue_size = q->end - q->start;
    assert(msg->msgSize < queue_size);
    assert(msg->msgSize >= sizeof(TsiiMsgHeader));
    assert(msg->signature == 0x13377331);

    uint32_t next_wr = q->next_wr + msg->msgSize;
    if (q->next_wr < q->next_rd && next_wr >= q->next_rd)
        return -1;                                  /* would overrun the reader */
    if (next_wr >= q->end - sizeof(TsiiMsgHeader)) {
        /* does not fit before the end: rollover filler, message at the ring start */
        next_wr = q->start + msg->msgSize;
        if (next_wr >= q->next_rd)
            return -1;
        TsiiFillerMsg filler;
        memset(&filler.header.msgSize, 0, sizeof(filler) - sizeof(filler.header.signature));
        filler.header.signature = MSG_SIGNATURE;
        filler.header.msgSize = q->end - q->next_wr;   /* opcode 0 = ROLLOVER_OPCODE */
        memcpy(QUEUE_BASE + q->next_wr, &filler, sizeof(filler));
        memcpy(QUEUE_BASE + q->start, msg, msg->msgSize);
    } else {
        memcpy(QUEUE_BASE + q->next_wr, msg, msg->msgSize);
    }
    q->next_wr = next_wr;
    return 0;
}

/* Host -> card. Publishes the previous message's end as next_rd (so the host may reuse
 * that space) and returns the next message, or NULL when the ring is empty. */












/* @0x127DC */
TsiiMsgHeaderStruct *const PcieMsgQ::recv()
{
    assert(fd > 0);
    assert(queue != NULL);
    TsiiMsgqAdmin *q = &queue->queues[MSGQ_FROM_PC];

    /* The message returned by the previous call has been handled: hand its space
     * back to the host. */
    if (next_rd != 0)
        q->next_rd = next_rd;

    uint32_t rd = q->next_rd;
    uint32_t wr = q->next_wr;
    if (rd == wr)
        return NULL;                    /* nothing queued */

    TsiiMsgHeaderStruct *msg = (TsiiMsgHeaderStruct *)(QUEUE_BASE + rd);
    assert(msg->signature == 0x13377331);
    if (msg->opcode == ROLLOVER_OPCODE) {
        rd = q->start;
        if (wr == rd)
            return NULL;
        msg = (TsiiMsgHeaderStruct *)(QUEUE_BASE + rd);
    }
    next_rd = rd + msg->msgSize;
    return msg;
}

/* Handshake with TSII_BUS.sys (TsiiBusEvtDeviceD0Entry waits for embedded_sync to toggle,
 * then writes pc_sync = 1): toggle embedded_sync between 0 and 1, sleeping 1..16 ms,
 * until the host has written pc_sync = 1. Never fails. */
/* @0x12A80 */
int PcieMsgQ::init()
{
    int i = 0;
    while (queue->pc_sync != 1) {
        int n = i + 1;
        queue->embedded_sync = i & 1;
        usleep(1000 * n);
        i = n & 0xF;
    }
    return 0;
}

/* Base and complete constructors (C2/C1) are identical. */
/* @0x12AD8 @0x12C94 */
PcieMsgQ::PcieMsgQ(off_t phys, unsigned to_pc_size, unsigned from_pc_size)
{
    fd = -1;
    queue = 0;
    next_rd = 0;
    fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        puts("PcieMsgQ failed to open /dev/mem");
        return;
    }
    queue = (TsiiMsgq *)mmap(0, to_pc_size + 16 + from_pc_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, phys);
    if (queue == MAP_FAILED) {
        puts("PcieMsgQ failed to map memory");
        queue = 0;
        close(fd);
        fd = -1;
        return;
    }
    queue->pc_sync = 0;
    queue->queues[MSGQ_FROM_PC].start = sizeof(TsiiMsgq);
    queue->queues[MSGQ_FROM_PC].end = queue->queues[MSGQ_FROM_PC].start + from_pc_size;
    queue->queues[MSGQ_TO_PC].start = queue->queues[MSGQ_FROM_PC].end;
    queue->queues[MSGQ_FROM_PC].next_wr = queue->queues[MSGQ_FROM_PC].start;
    queue->queues[MSGQ_TO_PC].end = queue->queues[MSGQ_TO_PC].start + to_pc_size;
    queue->queues[MSGQ_FROM_PC].next_rd = queue->queues[MSGQ_FROM_PC].start;
    queue->queues[MSGQ_TO_PC].next_rd = queue->queues[MSGQ_TO_PC].start;
    queue->queues[MSGQ_TO_PC].next_wr = queue->queues[MSGQ_TO_PC].start;
    printf("From PC start=0x%x end=%x next_wr=%x next_rd=%x\n",
           queue->queues[MSGQ_FROM_PC].start, queue->queues[MSGQ_FROM_PC].end,
           queue->queues[MSGQ_FROM_PC].next_wr, queue->queues[MSGQ_FROM_PC].next_rd);
    printf("To PC start=0x%x end=%x next_wr=%x next_rd=%x\n",
           queue->queues[MSGQ_TO_PC].start, queue->queues[MSGQ_TO_PC].end,
           queue->queues[MSGQ_TO_PC].next_wr, queue->queues[MSGQ_TO_PC].next_rd);
}
