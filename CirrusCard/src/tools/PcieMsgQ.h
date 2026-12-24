/*
 * PcieMsgQ.h - card side of the host<->card shared message rings.
 * Reconstructed from the copy linked into /twc/pcie_test.arm (functions 0x8B14..0x9180,
 * assert strings "PcieMsgQ.cpp"). dispatcher.arm links the same class (strings at
 * dispatcher.strings.txt 0x15C90..0x15D98); if the dispatcher reconstruction diverges, the
 * dispatcher version is authoritative for the shipped protocol.
 *
 * Layout matches TsiiBusDriver docs/HARDWARE.md "Shared message area" (host view through BAR2).
 */
#ifndef PCIEMSGQ_H
#define PCIEMSGQ_H

#include <stdint.h>
#include <sys/types.h>

#define TSII_MSG_SIGNATURE 0x13377331

/* 24-byte message header (send asserts msgSize >= sizeof(TsiiMsgHeader) = 0x18). */
typedef struct TsiiMsgHeaderStruct {
    uint32_t signature;     /* +0x00 0x13377331 */
    uint16_t msgSize;       /* +0x04 whole message incl. header */
    uint8_t  command;       /* +0x06 */
    uint8_t  opcode;        /* +0x07 0 = ROLLOVER filler (recv wraps to start) */
    uint64_t dmaPtr;        /* +0x08 host bus address for DMA, 0 = none */
    uint32_t dmaSize;       /* +0x10 */
    uint32_t reserved;      /* +0x14 INFERRED padding to 24 bytes (alignment of dmaPtr) */
} TsiiMsgHeader;

struct TsiiMsgQueue {
    uint32_t start;         /* offsets from the start of TsiiMsgq */
    uint32_t end;
    uint32_t next_wr;
    uint32_t next_rd;
};

enum { MSGQ_FROM_PC = 0, MSGQ_TO_PC = 1 };

struct TsiiMsgq {
    uint32_t embedded_sync;         /* +0x00 toggled by the card until the PC syncs */
    uint32_t pc_sync;               /* +0x04 card writes 0, PC writes 1 */
    TsiiMsgQueue queues[2];         /* +0x08 FROM_PC, +0x18 TO_PC; rings start at +0x28 */
};

class PcieMsgQ {
public:
    /* phys: card physical address of the TsiiMsgq block; to_pc_size / from_pc_size ring bytes.
       INFERRED parameter names: the 2nd argument sizes the TO_PC ring, the 3rd FROM_PC. */
    PcieMsgQ(off_t phys, int to_pc_size, int from_pc_size);
    int initialize();
    TsiiMsgHeaderStruct* const recv();
    int send(TsiiMsgHeaderStruct* msg);

private:
    int fd;                         /* +0 */
    TsiiMsgq * volatile queue;      /* +4  volatile pointer: the original reloads this->queue before every access */
    uint32_t pending_rd;            /* +8 next_rd to publish when the next message is fetched */
};

#endif
