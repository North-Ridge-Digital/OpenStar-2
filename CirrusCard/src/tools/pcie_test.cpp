/*
 * pcie_test - DMA/message loop-back test between the host driver and the card.
 * Reconstruction of /twc/pcie_test.arm (main 0x8820; PcieMsgQ in PcieMsgQ.cpp).
 *
 * 1. Opens /dev/twc_dma (twc_dma.ko) and maps its 0x5FC0000-byte DMA buffer read-only.
 * 2. Creates a PcieMsgQ at card physical 0xA0000000 with two 64 KB rings and waits for the
 *    host handshake (pc_sync == 1). NOTE: queue_dump and (per the host driver) the shipped
 *    layout use 0xA0400000; 0xA0000000 here is INFERRED to be an earlier/test placement.
 * 3. For every message from the PC that carries a DMA pointer: DMA dmaSize bytes from the
 *    host bus address into the buffer (ioctl TWC_DMA_START 0x40105401 {u64 host_addr,
 *    u32 offset, u32 size}, then TWC_DMA_WAIT 0x5402), touch the first word, and send the
 *    same message back to the PC. Prints "received/echoed" once per second.
 *    The write offset advances through the buffer and restarts at 0 when the queue runs empty
 *    or the transfer would pass the end.
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include "PcieMsgQ.h"

#define TWC_DMA_SIZE    0x05FC0000      /* same constant as dispatcher's TsiiFrame pool assert */
#define MSGQ_TEST_PHYS  0xA0000000      /* -1610612736 */

/* INFERRED names; layout from the 16-byte ioctl argument built on main's stack */
struct twc_dma_request {
    uint64_t host_addr;
    uint32_t offset;
    uint32_t size;
};
#define TWC_DMA_START   _IOW('T', 1, struct twc_dma_request)   /* 0x40105401 */
#define TWC_DMA_WAIT    _IO('T', 2)                            /* 0x5402 */

static char dma_touch;              /* 0x116D8: receives the low byte of the DMA'd word */

/* @0x8820 */
int main(int argc, char **argv)
{
    int fd;
    char *dma;
    PcieMsgQ *q;
    struct timespec tp;
    time_t last_sec;
    unsigned int received, echoed;

    puts("Opening twc_dma");
    fflush(stdout);
    fd = open("/dev/twc_dma", O_RDWR);
    if (fd < 0) {
        perror("open");
        puts("Failed to open twc_dma");
        return -1;
    }
    puts("mmaping twc_dma");
    fflush(stdout);
    dma = (char *)mmap(NULL, TWC_DMA_SIZE, PROT_READ, MAP_SHARED, fd, 0);
    if (dma == (char *)MAP_FAILED) {
        perror("mmap");
        puts("Failed to mmap");
        return -1;
    }
    printf("DMA mapped to %p\n", dma);
    puts("Creating PcieMsgQ");
    fflush(stdout);
    q = new PcieMsgQ(MSGQ_TEST_PHYS, 0x10000, 0x10000);
    puts("Calling initialize");
    fflush(stdout);
    if (q->initialize() != 0) {
        puts("Initialize failed");
        fflush(stdout);
        return -1;
    }
    last_sec = 0;
    puts("initialize done");
    fflush(stdout);
    received = 0;
    echoed = 0;
    for (;;) {
        int idle = 1;
        unsigned int offset = 0;
        TsiiMsgHeaderStruct *msg;

        while ((msg = q->recv()) != NULL) {
            if (msg->dmaPtr != 0) {
                unsigned int next = offset + msg->dmaSize;
                if (next >= TWC_DMA_SIZE) {
                    offset = 0;
                    next = msg->dmaSize;
                }
                struct twc_dma_request req;
                req.host_addr = msg->dmaPtr;
                req.offset = offset;
                req.size = msg->dmaSize;
                if (ioctl(fd, TWC_DMA_START, &req) != 0 || ioctl(fd, TWC_DMA_WAIT) != 0) {
                    perror("ioctl");
                    puts("ioctl failed");
                    fflush(stdout);
                    return -1;
                }
                dma_touch = *(volatile unsigned int *)(dma + req.offset);   /* full word load (ldr) in the original */
                if (q->send(msg) != 0) {
                    puts("Failed to send message");
                    fflush(stdout);
                    return -1;
                }
                echoed++;
                idle = 0;
                offset = next;
            }
            received++;
        }
        clock_gettime(CLOCK_MONOTONIC, &tp);
        if (tp.tv_sec != last_sec)
            printf("%u/%u\r", received, echoed);
        if (idle)
            usleep(1000);
        last_sec = tp.tv_sec;
    }
}
