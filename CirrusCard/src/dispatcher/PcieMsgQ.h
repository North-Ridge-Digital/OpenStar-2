/*
 * PcieMsgQ.h -- card side of the shared-memory message rings (TsiiMsgq) that the host
 * driver TSII_BUS.sys reaches through BAR2 (re-pointed to card DDR 0xA0400000 after boot).
 *
 * Reconstructed from dispatcher.arm 6.15.0.5692; class/method names from the asserts
 * ("PcieMsgQ.cpp", "int PcieMsgQ::send(TsiiMsgHeaderStruct*)",
 * "TsiiMsgHeaderStruct* const PcieMsgQ::recv()"). Member names INFERRED except fd and
 * queue (asserts "fd > 0", "queue != __null").
 *
 * Layout (12 bytes): +0 fd, +4 queue (mapping of the message area), +8 next_rd.
 */
#ifndef PCIEMSGQ_H
#define PCIEMSGQ_H

#include <stdint.h>
#include <sys/types.h>
#include <time.h>
#include "tsii_msg_structures.h"

class PcieMsgQ
{
public:
    /* phys: physical address of the message area; to_pc_size / from_pc_size: ring sizes */
    PcieMsgQ(off_t phys, unsigned to_pc_size, unsigned from_pc_size);

    int init();                         /* wait for the host's pc_sync (0x12A80) */
    int send(TsiiMsgHeaderStruct *msg); /* card -> host */
    TsiiMsgHeaderStruct *const recv();  /* host -> card; the message stays valid until the next recv() */

private:
    int fd;
    TsiiMsgq *queue;
    uint32_t next_rd;                   /* read offset to publish on the next recv() */
};

#endif
