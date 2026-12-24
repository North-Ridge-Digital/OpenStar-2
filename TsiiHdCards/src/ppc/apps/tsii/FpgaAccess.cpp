// FpgaAccess.cpp - shared /dev/mem mapping of the FPGA registers (tsii.x 0x10040604..0x10040840,
// compiled with optimisation). File and function names INFERRED.
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include "FpgaAccess.h"

#define FPGA_PHYS       0xFE000000u          /* decoder/encoder board */
#define FPGA_PHYS_SD    0x4C0000000ull       /* "SD Decoder" board (36-bit, mmap64) */
#define FPGA_MAP_SIZE   1024

static int s_refs;                      /* 0x1008decc */
static volatile uint32_t* s_regs;       /* 0x1008ded0 */

/* 0x10040604 unmapFpga() -- drops one reference, unmaps on the last one */
static void unmapFpga()
{
    if (s_refs != 0)
    {
        if (--s_refs == 0)
        {
            munmap((void*)s_regs, FPGA_MAP_SIZE);
            s_regs = 0;
        }
    }
}

/* 0x10040680 isSdDecoder() */
static bool isSdDecoder()
{
    const char* id = getenv("BOARD_ID");
    if (id == 0)
        return false;
    return strncmp(id, "SD Decoder", 10) == 0;
}

/* 0x100406d0 mapFpga() */
static volatile uint32_t* mapFpga()
{
    if (s_regs == 0)
    {
        int fd = ::open("/dev/mem", O_RDWR);
        if (fd < 0)
        {
            puts("FAILED to open /dev/mem");
            return 0;
        }
        if (isSdDecoder())
            s_regs = (volatile uint32_t*)mmap64(0, FPGA_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
                                                (off64_t)FPGA_PHYS_SD);
        else
            s_regs = (volatile uint32_t*)mmap(0, FPGA_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
                                              (off_t)FPGA_PHYS);
        ::close(fd);
        if (s_regs == (volatile uint32_t*)MAP_FAILED)
        {
            perror("mmap");
            puts("FAILED to map FPGA address space");
            return 0;
        }
    }
    s_refs++;
    return s_regs;
}

/* 0x100407d8 FpgaAccess::open() */
int FpgaAccess::open()
{
    if (regs_ != 0)
        return 0;
    regs_ = mapFpga();
    return regs_ != 0 ? 0 : -1;
}

/* 0x1004067c FpgaAccess::close() -- a tail call of unmapFpga(); regs_ is not cleared */
void FpgaAccess::close()
{
    unmapFpga();
}
