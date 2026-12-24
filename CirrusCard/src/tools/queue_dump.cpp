/*
 * queue_dump - print the ring pointers of the host<->card shared message area.
 * Reconstruction of /twc/queue_dump.arm (Cirrus i2Jr card, DM8148).
 *
 * Maps 0x20010 bytes of card DDR at physical 0xA0400000 - the TsiiMsgq block that the host
 * reaches through BAR2 after boot (TsiiBusDriver docs/HARDWARE.md "Shared message area") - and
 * prints both queue descriptors:
 *   +0x08 queues[FROM_PC] {start, end, next_wr, next_rd}   (PC -> board)
 *   +0x18 queues[TO_PC]   {start, end, next_wr, next_rd}   (board -> PC)
 * The size 0x20010 equals PcieMsgQ's mapping (to_size + 16 + from_size with two 64 KB rings).
 * No <iostream> in this TU (no ios_base::Init constructor in the original).
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define MSGQ_PHYS     0xA0400000      /* mmap offset -1606418432 */
#define MSGQ_MAP_SIZE 0x20010

/* @0x8570 */
int main(int argc, char **argv)
{
    int fd;
    unsigned int *q;        /* not volatile: the original reads each queue with one ldm */

    puts("Opening /dev/mem");
    fflush(stdout);
    fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        puts("PcieMsgQ failed to open /dev/mem");
        return -1;
    }
    puts("mmaping");
    fflush(stdout);
    q = (unsigned int *)mmap(NULL, MSGQ_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, MSGQ_PHYS);
    if (q == (unsigned int *)MAP_FAILED) {
        puts("PcieMsgQ failed to map memory");
        close(fd);
        return -1;
    }
    printf("From PC start=0x%x end=%x next_wr=%x next_rd=%x\n", q[2], q[3], q[4], q[5]);
    printf("To PC start=0x%x end=%x next_wr=%x next_rd=%x\n", q[6], q[7], q[8], q[9]);
    return 0;               /* mapping and fd left to process exit */
}
