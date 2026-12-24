/*
 * pcie_slow - force the PCIe link down to gen 1 (2.5 GT/s).
 * Reconstruction of /twc/pcie_slow.arm (Cirrus i2Jr card, DM8148).
 *
 * Run by /twc/run when the EEPROM debug word (debug_read) is 00000001.
 * Registers (DM814x PCIe subsystem, physical 0x51000000; the local configuration space of
 * the endpoint is mirrored at +0x1000):
 *   +0x107C LINK_CAP        bits 3:0 max link speed  <- 1 (2.5 GT/s)
 *   +0x180C PL_GEN2         bit 17 DIRECTED_SPEED_CHANGE <- 1 (start a speed change)
 *   +0x1080 LINK_STAT_CTRL  bits 19:16 current link speed, expected 1 afterwards
 */
#include <iostream>     /* only effect: ios_base::Init static constructor (@0x86AC) */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define PCIE_PHYS          0x51000000      /* mmap offset 1358954496 */
#define PCIE_MAP_SIZE      0x2000
#define PCIE_LINK_CAP      0x107C
#define PCIE_LINK_STAT_CTRL 0x1080
#define PCIE_PL_GEN2       0x180C

/* @0x86DC */
int main(int argc, char **argv)
{
    int fd;
    volatile unsigned int *regs;

    fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        perror("open /dev/mem");
        return -1;
    }
    regs = (volatile unsigned int *)mmap(NULL, PCIE_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, PCIE_PHYS);
    if (regs == (volatile unsigned int *)MAP_FAILED) {
        perror("mmap PCIE regs");
        return -1;
    }
    puts("Slowing PCIE to gen 1");
    fflush(stdout);
    usleep(1000);
    regs[PCIE_LINK_CAP / 4] = (regs[PCIE_LINK_CAP / 4] & ~0xFu) | 1;
    regs[PCIE_PL_GEN2 / 4] |= 0x20000;
    printf("Checking ... ");
    fflush(stdout);
    usleep(1000);
    if (((regs[PCIE_LINK_STAT_CTRL / 4] >> 16) & 0xF) == 1)
        puts("Success");
    else
        puts("FAILURE");
    return 0;
}
