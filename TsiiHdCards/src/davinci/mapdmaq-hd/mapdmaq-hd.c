/*
 * mapdmaq-hd.c - assign the EDMA3 channels used by the DSP to one transfer-controller queue.
 *
 * Reconstructed from dsp.ramdisk.uImage:/twc/mapdmaq-hd (9331 B, same on both ramdisks),
 * which carries full DWARF 2: comp_dir /db/atree/mgrosen/mapdmaq-hd, MontaVista GCC 3.4.3
 * (25.0.104.0600975), -g -O0.  Line numbers of every statement, the names and types of all
 * globals/locals/parameters are original (DWARF line table); comment text is not.
 * Lines 70-83 produce no code (INFERRED: commented-out PBBPR handling - pbbprBase is declared
 * but never used).
 *
 * EDMA3 CC base 0x01C00000; DMAQNUMn (+0x240 + 4*n) holds one 4-bit queue field per channel.
 * Usage: mapdmaq-hd [queue]   (default queue 2).  Run from /twc/runME.sh on the decoder.
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
static int dspChannels[26] = { 0, 1, 2, 3, 13, 14, 15, 24, 25, 26, 27, 30, 31, 43, 44, 45, 46, 47, 56, 57, 58, 59, 60, 61, 62, 63 };









static int setField(unsigned int val, int channel, int queue) {
    int field;

    field = channel % 8;
    val &= ~(0xf << (field * 4));
    val |= queue << (field * 4);

    return val;
}





int main(int argc, char **argv) {
    int fd;
    volatile unsigned char *edmaBase;
    volatile unsigned int *qmapBase;
    volatile unsigned char *pbbprBase;
    int i;
    int index;
    int queue;

    queue = (argc > 1) ? strtoul(argv[1], NULL, 0) : 2;

    if ((fd = open("/dev/mem", O_RDWR | O_SYNC)) < 0) {
        perror("Failed to open /dev/mem");
        exit(1);
    }

    if ((edmaBase = (volatile unsigned char *)mmap(0, 0x2000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0x01C00000)) == MAP_FAILED) {


        perror("Failed to get virtual address for DMA");
        exit(2);
    }

    qmapBase = (volatile unsigned int *)(edmaBase + 0x240);
    for (i = 0; i < sizeof(dspChannels) / sizeof(dspChannels[0]); i++) {
        index = dspChannels[i] / 8;
        qmapBase[index] = setField(qmapBase[index], dspChannels[i], queue);
    }

#if 0   /* INFERRED: lines 70-83 generate no code; pbbprBase (line 47) is never used */
    /* PBBPR (peripheral bus burst priority) tuning, disabled */
#endif









    close(fd);

    return 0;
}
