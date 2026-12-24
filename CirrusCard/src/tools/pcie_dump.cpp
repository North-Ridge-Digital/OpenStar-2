/*
 * pcie_dump - dump control-module and PCIe subsystem registers.
 * Reconstruction of /twc/pcie_dump.arm (Cirrus i2Jr card, DM8148).
 *
 * Run at the end of /etc/init.d's /twc/run: `/twc/pcie_dump.arm > /pcie_regs.txt`.
 * 1. Control module, physical 0x48140000 (0x20000 bytes): 5 registers, names padded to 26.
 * 2. PCIe subsystem, physical 0x51000000 (0x2000 bytes): 34 registers, names padded to 17.
 * Tables are copied from .rodata 0x8A78 (5 entries) and 0x8AA0 (34 entries), {name, offset}.
 * Every line is followed by fflush + usleep(1000) (slow on purpose: a stalled register read
 * shows which register hangs the bus).
 */
#include <iostream>     /* only effect: ios_base::Init static constructor (@0x8778) */
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define CTRL_PHYS     0x48140000      /* mmap offset 1209270272: DM814x control module */
#define CTRL_MAP_SIZE 0x20000
#define PCIE_PHYS     0x51000000
#define PCIE_MAP_SIZE 0x2000

struct reg_name {
    const char *name;
    unsigned int offset;
};

/* .rodata 0x8A78 */
static const struct reg_name cm_regs[] = {
    { "PCIE_CFG",                 0x480 },
    { "DEV_FEATURE",              0x604 },
    { "PRCM_DEBUG_ALWON_DEFAULT", 0x6B0 },
    { "PCIE_PLLCFG0",             0x6D8 },
    { "PCIE_PLLSTATUS",           0x6EC },
};

/* .rodata 0x8AA0. Application registers below 0x1000, local config space at 0x1000+. */
static const struct reg_name pcie_regs[] = {
    { "ACT_STATUS",     0x028 },
    { "IB_BAR0",        0x300 },
    { "IB_START0_LO",   0x304 },
    { "IB_START0_HI",   0x308 },
    { "IB_OFFSET",      0x30C },
    { "PCS_CFG0",       0x380 },
    { "PCS_CFG1",       0x384 },
    { "PCS_STATUS",     0x388 },
    { "SERDES_STATUS",  0x38C },
    { "SERDES_RXCFG0",  0x390 },
    { "SERDES_RXCFG1",  0x394 },
    { "SERDES_RXCFG2",  0x398 },
    { "SERDES_RXCFG3",  0x39C },
    { "SERDES_RXCFG4",  0x3A0 },
    { "SERDES_TXCFG0",  0x3A4 },
    { "SERDES_TXCFG1",  0x3A8 },
    { "SERDES_TXCFG2",  0x3AC },
    { "SERDES_TXCFG3",  0x3B0 },
    { "SERDES_TXCFG4",  0x3B4 },
    { "DEVICE_CAP",     0x1074 },
    { "LINK_CAP",       0x107C },
    { "LINK_STAT_CTRL", 0x1080 },
    { "LINK_CTRL2",     0x10A0 },
    { "PCIE_UNCERR",    0x1104 },
    { "PCIE_CERR",      0x1110 },
    { "HDR_LOG0",       0x111C },
    { "RC_ERR_ST",      0x1130 },
    { "PL_ACKTIMER",    0x1130 },   /* defect in the table: same offset as RC_ERR_ST (PL_ACKTIMER is 0x1700) */
    { "PL_FORCE_LINK",  0x1708 },
    { "ACK_FREQ",       0x170C },
    { "PL_LINK_CTRL",   0x1710 },
    { "DEBUG0",         0x1728 },
    { "DEBUG1",         0x172C },
    { "PL_GEN2",        0x180C },
};

/* @0x87A8 */
int main(int argc, char **argv)
{
    int fd;
    volatile unsigned int *regs;
    unsigned int i;
    size_t len, pad, j;

    fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        perror("open /dev/mem");
        return -1;
    }
    regs = (volatile unsigned int *)mmap(NULL, CTRL_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, CTRL_PHYS);
    if (regs == (volatile unsigned int *)MAP_FAILED) {
        perror("mmap CM regs");
        return -1;
    }
    puts("CM Registers:");
    fflush(stdout);
    usleep(1000);
    for (i = 0; i < sizeof(cm_regs) / sizeof(cm_regs[0]); i++) {
        len = strlen(cm_regs[i].name);
        printf("%s", cm_regs[i].name);
        fflush(stdout);
        usleep(1000);
        pad = 26 - len;
        for (j = 0; j < pad; j++)
            printf(" ");     /* gcc emits putchar(' ') */
        printf("%08x\n", regs[cm_regs[i].offset >> 2]);
        fflush(stdout);
        usleep(1000);
    }
    puts("Done");
    fflush(stdout);
    munmap((void *)regs, CTRL_MAP_SIZE);

    regs = (volatile unsigned int *)mmap(NULL, PCIE_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, PCIE_PHYS);
    if (regs == (volatile unsigned int *)MAP_FAILED) {
        perror("mmap PCIE regs");
        return -1;
    }
    puts("PCIE Registers:");
    fflush(stdout);
    usleep(1000);
    for (i = 0; i < sizeof(pcie_regs) / sizeof(pcie_regs[0]); i++) {
        len = strlen(pcie_regs[i].name);
        printf("%s", pcie_regs[i].name);
        fflush(stdout);
        usleep(1000);
        pad = 17 - len;
        for (j = 0; j < pad; j++)
            printf(" ");     /* gcc emits putchar(' ') */
        printf("%08x\n", regs[pcie_regs[i].offset >> 2]);
        fflush(stdout);
        usleep(1000);
    }
    puts("Done");
    fflush(stdout);
    return 0;
}
