/*
 * pcie_reg - interactively read and write one register of the PCIe subsystem.
 * Reconstruction of /twc/pcie_reg.arm (Cirrus i2Jr card, DM8148).
 *
 * Maps 0x2000 bytes at 0x51000000 (PCIe application registers 0x000-0xFFF, local
 * configuration space 0x1000-0x1FFF). Prompts for a register offset (hex), prints it,
 * prompts for a new value and writes it. The offset is not range-checked (defect: an
 * offset >= 0x2000 faults).
 */
#include <iostream>     /* only effect: ios_base::Init static constructor (@0x8714) */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define PCIE_PHYS     0x51000000
#define PCIE_MAP_SIZE 0x2000

/* @0x8744 */
int main(int argc, char **argv)
{
    int fd;
    volatile unsigned int *regs;
    unsigned int reg;
    unsigned int value;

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
    printf("PCIE reg num: 0x");
    fflush(stdout);
    if (scanf("%x", &reg) != 1) {
        puts("Invalid register number");
        return -1;
    }
    printf("PCIE reg 0x%x reads 0x", reg);
    fflush(stdout);
    usleep(1000);
    printf("%08x\n", regs[reg >> 2]);
    printf("New value: 0x");
    fflush(stdout);
    if (scanf("%x", &value) != 1) {
        puts("Invalid register value");
        return -1;
    }
    printf("Writing 0x%08x to reg 0x%x\n", value, reg);
    fflush(stdout);
    usleep(1000);
    regs[reg >> 2] = value;
    puts("Done");
    fflush(stdout);
    return 0;
}
