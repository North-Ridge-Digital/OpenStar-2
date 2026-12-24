/*
 * PcieMsgQ.cpp - card side of the shared message rings (see PcieMsgQ.h).
 * Reconstructed from /twc/pcie_test.arm 0x8B14..0x9180. The `#line` directives reproduce the
 * __FILE__/__LINE__ values baked into the original assert calls (lines 98-105, 145-160).
 */
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include "PcieMsgQ.h"

/* @0x8E10 @0x8FCC  (C1 complete and C2 base constructor, identical bodies) */
PcieMsgQ::PcieMsgQ(off_t phys, int to_pc_size, int from_pc_size)
{
    fd = -1;
    queue = NULL;
    pending_rd = 0;
    fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        puts("PcieMsgQ failed to open /dev/mem");
        return;
    }
    /* defect: maps only 16 bytes of header although the header is 40 (0x28) bytes; harmless
       because mmap rounds up to whole pages */
    queue = (TsiiMsgq *)mmap(NULL, to_pc_size + 16 + from_pc_size, PROT_READ | PROT_WRITE,
                             MAP_SHARED, fd, phys);
    if (queue == (TsiiMsgq *)MAP_FAILED) {
        puts("PcieMsgQ failed to map memory");
        queue = NULL;
        close(fd);
        fd = -1;
        return;
    }
    queue->pc_sync = 0;
    /* order taken from the sequence of volatile this->queue reloads in the original */
    queue->queues[MSGQ_FROM_PC].start = sizeof(TsiiMsgq);                     /* 0x28 */
    queue->queues[MSGQ_FROM_PC].end = queue->queues[MSGQ_FROM_PC].start + from_pc_size;
    queue->queues[MSGQ_FROM_PC].next_wr = queue->queues[MSGQ_FROM_PC].start;
    queue->queues[MSGQ_FROM_PC].next_rd = queue->queues[MSGQ_FROM_PC].start;
    queue->queues[MSGQ_TO_PC].start = queue->queues[MSGQ_FROM_PC].end;
    queue->queues[MSGQ_TO_PC].end = queue->queues[MSGQ_TO_PC].start + to_pc_size;
    queue->queues[MSGQ_TO_PC].next_wr = queue->queues[MSGQ_TO_PC].start;
    queue->queues[MSGQ_TO_PC].next_rd = queue->queues[MSGQ_TO_PC].start;
    printf("From PC start=0x%x end=%x next_wr=%x next_rd=%x\n",
           queue->queues[MSGQ_FROM_PC].start, queue->queues[MSGQ_FROM_PC].end,
           queue->queues[MSGQ_FROM_PC].next_wr, queue->queues[MSGQ_FROM_PC].next_rd);
    printf("To PC start=0x%x end=%x next_wr=%x next_rd=%x\n",
           queue->queues[MSGQ_TO_PC].start, queue->queues[MSGQ_TO_PC].end,
           queue->queues[MSGQ_TO_PC].next_wr, queue->queues[MSGQ_TO_PC].next_rd);
}

/*
 * Handshake: toggle embedded_sync 0/1 with growing pauses (1..16 ms) until the host driver
 * writes pc_sync = 1 (TsiiBusDriver D0 entry step 5/6). Never fails. */
/* @0x8DB8 */
int PcieMsgQ::initialize()
{
    int i = 0;

    while (queue->pc_sync != 1) {
        queue->embedded_sync = i & 1;
        usleep(1000 * (i + 1));
        i = (i + 1) & 0xF;
    }
    return 0;
}

/*
 * Append msg to the TO_PC ring. Returns -1 when the ring is full. When the message does not
 * fit before end - sizeof(header), a ROLLOVER header (opcode 0, msgSize = bytes to the end)
 * is written at next_wr and the message goes to start. */
/* @0x8C00 */
int PcieMsgQ::send(TsiiMsgHeaderStruct* msg)
{
#line 98 "PcieMsgQ.cpp"
    assert(fd > 0);
    assert(queue != NULL);
    assert(msg != NULL);
    TsiiMsgQueue *q = (TsiiMsgQueue *)&queue->queues[MSGQ_TO_PC];
    uint32_t queue_size = q->end - q->start;
    assert(msg->msgSize < queue_size);
    assert(msg->msgSize >= sizeof(TsiiMsgHeader));
    assert(msg->signature == 0x13377331);
    uint32_t wr = q->next_wr;
    uint32_t rd = q->next_rd;
    uint32_t new_wr = wr + msg->msgSize;

    if (wr < rd && new_wr >= rd)
        return -1;
    if (new_wr >= q->end - sizeof(TsiiMsgHeader)) {
        new_wr = q->start + msg->msgSize;
        if (new_wr >= rd)
            return -1;
        TsiiMsgHeader rollover = { TSII_MSG_SIGNATURE, (uint16_t)(q->end - wr) };
        memcpy((char *)queue + wr, &rollover, sizeof(rollover));
        memcpy((char *)queue + q->start, msg, msg->msgSize);
    } else {
        memcpy((char *)queue + wr, msg, msg->msgSize);
    }
    q->next_wr = new_wr;
    return 0;
}

/*
 * Return the next FROM_PC message or NULL. The previous message is released (next_rd
 * published) only on the following call, so the caller may use it in place until then. */
/* @0x8B14 */
TsiiMsgHeaderStruct* const PcieMsgQ::recv()
{
#line 145 "PcieMsgQ.cpp"
    assert(fd > 0);
    assert(queue != NULL);
    TsiiMsgQueue *q = (TsiiMsgQueue *)&queue->queues[MSGQ_FROM_PC];
    if (pending_rd != 0)
        q->next_rd = pending_rd;
    uint32_t rd = q->next_rd;
    uint32_t wr = q->next_wr;
    if (rd == wr)
        return NULL;
    TsiiMsgHeaderStruct *msg = (TsiiMsgHeaderStruct *)((char *)queue + rd);
    /* lines 155-159 of the original are not recoverable */
#line 160 "PcieMsgQ.cpp"
    assert(msg->signature == 0x13377331);
    if (msg->opcode == 0) {             /* ROLLOVER: continue at start (not signature-checked) */
        rd = q->start;
        if (wr == rd)
            return NULL;
        msg = (TsiiMsgHeaderStruct *)((char *)queue + rd);
    }
    pending_rd = rd + msg->msgSize;
    return msg;
}
