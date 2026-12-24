/*
 * fpga_mem.h - FPGA register window over /dev/mem, shared by fpga_peek, fpga_poke,
 * fpga_poke_loop, ti_uart_loader, ts_rec, ts_test, nielMemTest and nielCmdTest.
 *
 * Those originals each contain the same five functions in the same order at the end of
 * their code (one object linked into each program); this file holds them once and is
 * #included by each program's .c, so every program again gets its own copy. Those
 * programs are stripped; nielMemTest, which has the same code, keeps its .symtab, and the
 * names here are the ones it gives: FpagRegIo_UnMap (sic, "Fpag"),
 * FpagRegIo_NewMappingMethod, FpagRegIo_Map, and the C++ methods FpgaRegIo::Close() and
 * FpgaRegIo::Open() (written FpgaRegIo_Close/FpgaRegIo_Open here; the globals were
 * mapCount and registers). Every function carries its address in each program (tagged
 * with the program name).
 *
 * The register file is 256 registers on a 4-byte stride; each register is 16 bits wide
 * and sits in the upper (lower-addressed, big-endian) half of its word: the programs
 * read and write it with lhz/sth at base + 4*reg. The window is 1 KiB:
 *   BOARD_ID = "SD Decoder"  (strncmp 10)  mmap64 /dev/mem at 0x4_C000_0000
 *   otherwise                              mmap   /dev/mem at 0xFE000000 (32-bit off_t)
 * The non-SD offset is a 32-bit physical address; INFERRED: the 2.6.23 440SPe kernel's
 * /dev/mem fixup maps it to the PCIe-card FPGA on the EBC (the ts2_fpga.ko driver
 * reaches the same registers through its own ioremap).
 *
 * The mapping is reference-counted: FpagRegIo_Map() maps on first use and returns the
 * same pointer afterwards, FpagRegIo_UnMap() unmaps when the count drops to 0.
 */
#ifndef FPGA_MEM_H
#define FPGA_MEM_H

#ifndef _LARGEFILE64_SOURCE      /* g++ defines it (_GNU_SOURCE) */
#define _LARGEFILE64_SOURCE     /* mmap64 */
#endif
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define FPGA_MAP_SIZE       0x400
#define FPGA_PHYS_DEFAULT   0xFE000000u     /* lis r8,-512 before mmap */
#define FPGA_PHYS_SD_DEC    0x4C0000000ULL  /* li r9,4 / lis r10,0xC000 before mmap64 */
#define FPGA_MAX_REG        0xFF

/* 16-bit register n of a window returned by FpagRegIo_Map() */
#define FPGA_REG(base, n)   (*(volatile uint16_t *)((volatile uint8_t *)(base) + 4 * (n)))

/* The C++ class FpgaRegIo of the original, with its methods Open() and Close().
 * Open sets the pointer at +4 (lwz/stw 4(r3)); ti_uart_loader tests the byte at +0 as a
 * print flag without ever setting it, so its name is INFERRED. In C the methods are
 * FpgaRegIo_Open(h) and FpgaRegIo_Close(h); nielMemTest (C++, .symtab) gets the methods,
 * nielCmdTest (C++, stripped) defines FPGA_MEM_C_API for the C names plus the
 * destructor (a second "b FpagRegIo_UnMap" stub in the original). */
#if defined(__cplusplus) && !defined(FPGA_MEM_C_API)
#define FPGA_MEM_METHODS
#endif
void FpagRegIo_UnMap(void);
struct FpgaRegIo
{
    unsigned char verbose;
    volatile void *base;
#ifdef FPGA_MEM_METHODS
    int Open(void);
    void Close(void);
#elif defined(__cplusplus)
    __attribute__((always_inline)) ~FpgaRegIo() { FpagRegIo_UnMap(); }
#endif
};

/* the refcount and the mapping, adjacent in .bss (addressed as r30+0 / r30+4) */
static struct
{
    int refs;
    volatile void *base;
} g_fpga_mem;

/* fpga_peek 0x10000ad8, fpga_poke 0x10000aa4, fpga_poke_loop 0x100009ac */
/* ti_uart_loader 0x10001e40 */
/* ts_rec 0x10001eb0, ts_test 0x10000e64 */
/* nielMemTest 0x10001e3c, nielCmdTest 0x10002fd8 */
void FpagRegIo_UnMap(void)
{
    if (g_fpga_mem.refs == 0)
        return;
    if (--g_fpga_mem.refs == 0)
    {
        munmap((void *)g_fpga_mem.base, FPGA_MAP_SIZE);
        g_fpga_mem.base = 0;
    }
}

/* Close(): a single "b FpagRegIo_UnMap". The stripped programs' IDA lists do not show
 * it as a function (exec_callcmp counts calls to it as calls to FpagRegIo_UnMap), so it
 * is inline in C; nielMemTest's .symtab has it as FpgaRegIo::Close(). */
/* fpga_peek 0x10000b50, fpga_poke 0x10000b1c, fpga_poke_loop 0x10000a24 */
/* ti_uart_loader 0x10001eb8 */
/* ts_rec 0x10001f28, ts_test 0x10000edc */
/* nielMemTest 0x10001eb4, nielCmdTest 0x10003050 */
#ifndef FPGA_MEM_METHODS
static inline void FpgaRegIo_Close(struct FpgaRegIo *h)
#else
void FpgaRegIo::Close(void)
#endif
{
    FpagRegIo_UnMap();
}

/* fpga_peek 0x10000b54, fpga_poke 0x10000b20, fpga_poke_loop 0x10000a28 */
/* ti_uart_loader 0x10001ebc */
/* ts_rec 0x10001f2c, ts_test 0x10000ee0 */
/* nielMemTest 0x10001eb8, nielCmdTest 0x10003054 */
int FpagRegIo_NewMappingMethod(void)
{
    const char *id = getenv("BOARD_ID");

    if (id == NULL)
        return 0;
    return strncmp(id, "SD Decoder", 10) == 0;
}

/* fpga_peek 0x10000ba4, fpga_poke 0x10000b70, fpga_poke_loop 0x10000a78 */
/* ti_uart_loader 0x10001f0c */
/* ts_rec 0x10001f7c, ts_test 0x10000f30 */
/* nielMemTest 0x10001f08, nielCmdTest 0x100030a4 */
volatile void *FpagRegIo_Map(void)
{
    int fd;

    if (g_fpga_mem.base == 0)
    {
        fd = open("/dev/mem", O_RDWR);
        if (fd < 0)
        {
            puts("FAILED to open /dev/mem");
            return 0;
        }
        if (FpagRegIo_NewMappingMethod())
            g_fpga_mem.base = mmap64(NULL, FPGA_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED,
                                     fd, FPGA_PHYS_SD_DEC);
        else
            g_fpga_mem.base = mmap(NULL, FPGA_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED,
                                   fd, (off_t)FPGA_PHYS_DEFAULT);
        close(fd);
        if (g_fpga_mem.base == MAP_FAILED)
        {
            perror("mmap");
            puts("FAILED to map FPGA address space");
            return 0;
        }
    }
    g_fpga_mem.refs++;
    return g_fpga_mem.base;
}

/* fpga_peek 0x10000cac, fpga_poke 0x10000c78, fpga_poke_loop 0x10000b80 */
/* ti_uart_loader 0x10002014 */
/* ts_rec 0x10002084, ts_test 0x10001038 */
/* nielMemTest 0x10002010, nielCmdTest 0x100031ac */
#ifndef FPGA_MEM_METHODS
int FpgaRegIo_Open(struct FpgaRegIo *h)
{
#else
int FpgaRegIo::Open(void)
{
    FpgaRegIo *h = this;
#endif
    if (h->base != 0)
        return 0;
    h->base = FpagRegIo_Map();
    return h->base != 0 ? 0 : -1;
}

#endif /* FPGA_MEM_H */
