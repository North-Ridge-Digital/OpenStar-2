/*
 * pcie_mode - histogram of the PCIe LTSSM state and accumulated PCIe error status.
 * Reconstruction of /twc/pcie_mode.arm (Cirrus i2Jr card, DM8148).
 *
 * Polls the PCIe subsystem (0x51000000) every 1 ms:
 *   +0x1728 DEBUG0     bits 4:0 = LTSSM state
 *   +0x1104 PCIE_UNCERR  uncorrectable error status (AER), accumulated by OR
 *   +0x1110 PCIE_CERR    correctable error status, accumulated by OR
 * After each 1000 samples prints "state: count, " for that second; a global histogram is kept.
 * SIGINT: print UNCERR/CERR and stop (prints the global histogram); SIGHUP: print them and
 * dump the global histogram once; SIGBUS (register access fault): print and exit(-1).
 */
#include <iostream>     /* only effect: ios_base::Init static constructor (@0x89E4) */
#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define PCIE_PHYS     0x51000000
#define PCIE_MAP_SIZE 0x2000
#define PCIE_UNCERR   0x1104
#define PCIE_CERR     0x1110
#define PCIE_DEBUG0   0x1728

static volatile bool running = true;        /* 0x117A0 (.data, initialised 1) */
static unsigned int uncerr;                 /* 0x117B0 */
static unsigned int cerr;                   /* 0x117B4 */
static volatile bool dump_global = false;   /* 0x117B8 */

/* @0x8A14 */
void handler(int sig)
{
    printf("\nUNCERR=0x%08x\n", uncerr);
    printf("CERR=0x%08x\n", cerr);
    if (sig == SIGINT)
        running = false;
    else
        dump_global = true;
}

/* @0x8A64 */
static void bus_handler(int sig)
{
    running = false;
    printf("\nUNCERR=0x%08x\n", uncerr);
    printf("CERR=0x%08x\n", cerr);
    exit(-1);
}

/* @0x8AA8 */
int main(int argc, char **argv)
{
    int fd;
    volatile unsigned int *regs;

    signal(SIGINT, handler);
    signal(SIGHUP, handler);
    signal(SIGBUS, bus_handler);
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
    puts("Running");
    fflush(stdout);
    usleep(1000);

    std::map<unsigned char, unsigned int> global_counts;
    while (running) {
        std::map<unsigned char, unsigned int> counts;
        counts.clear();     /* INFERRED: the original constructs and then clears (empty _M_erase) */
        for (int n = 0; n != 1000; n++) {
            unsigned int debug0 = regs[PCIE_DEBUG0 / 4];
            unsigned int u = regs[PCIE_UNCERR / 4];
            unsigned int c = regs[PCIE_CERR / 4];

            if (u & ~uncerr) {
                printf("UNCERR was 0x%08x", uncerr);
                uncerr |= u;
                printf(", now 0x%08x\n", uncerr);
            }
            if (c & ~cerr) {
                printf("CERR was 0x%08x", cerr);
                cerr |= c;
                printf(", now 0x%08x\n", cerr);
            }
            unsigned char state = debug0 & 0x1F;
            if (counts.find(state) == counts.end())
                counts[state] = 1;
            else
                counts[state]++;
            if (global_counts.find(state) == global_counts.end())
                global_counts[state] = 1;
            else
                global_counts[state]++;
            usleep(1000);
        }
        for (std::map<unsigned char, unsigned int>::iterator it = counts.begin(); it != counts.end(); ++it)
            printf("%x: %u, ", it->first, it->second);
        printf("\n");         /* gcc emits putchar('\n') */
        if (dump_global) {
            dump_global = false;
            puts("\nGlobal values:");
            for (std::map<unsigned char, unsigned int>::iterator it = global_counts.begin();
                 it != global_counts.end(); ++it)
                printf("%x: %u\n", it->first, it->second);
            puts("End of global values\n");
        }
    }
    puts("\nGlobal values:");
    for (std::map<unsigned char, unsigned int>::iterator it = global_counts.begin(); it != global_counts.end(); ++it)
        printf("%x: %u\n", it->first, it->second);
    puts("Done");
    fflush(stdout);
    return 0;
}

/* Template instances of std::map<unsigned char, unsigned int> (library code, no source of their own): */
/* @0x90C4 */
/* std::_Rb_tree::_M_erase( */
/* @0x90F8 */
/* std::_Rb_tree::_M_insert_( */
/* @0x917C */
/* std::_Rb_tree::_M_insert_unique( */
/* @0x9254 */
/* std::_Rb_tree::_M_insert_unique_( (hint overload, libstdc++ 4.3 name) */
