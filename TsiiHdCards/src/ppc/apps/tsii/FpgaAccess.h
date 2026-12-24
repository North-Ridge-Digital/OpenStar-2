/*
 * FpgaAccess.h - direct register access to the card FPGA through /dev/mem.
 *
 * The decoder/encoder FPGA register window is mapped from physical 0xFE000000 (or
 * 0x4C0000000 via mmap64 on the "SD Decoder" board, BOARD_ID) - 1 KB, shared by every
 * user through a reference count (FpgaAccess.cpp, built with optimisation: tsii.x
 * 0x10040604..0x10040840). Registers are 32 bits apart; tsii.x only touches their
 * first (most significant, big-endian) halfword.
 *
 * The class itself is header-only apart from open()/close(): its inline members were
 * emitted out of line in main.cpp's unit (-O0) and called from main, NielsenMgr and
 * BrdConfigMgr. Class, member and file names are INFERRED (the binary keeps none);
 * the helper is the same one the /twc/utils fpga_peek/fpga_poke tools use (same
 * "FAILED to open /dev/mem" / "FAILED to map FPGA address space" messages).
 */
#ifndef TSII_FPGAACCESS_H
#define TSII_FPGAACCESS_H

#include <stdio.h>
#include <stdint.h>

class FpgaAccess
{
public:
    /* 0x1000b864 FpgaAccess::FpgaAccess() -- note: verbose_ is left uninitialised */
    FpgaAccess() { regs_ = 0; open(); }

    /* 0x1000b934 FpgaAccess::~FpgaAccess() */
    ~FpgaAccess() { close(); }

    /* 0x1000a71c FpgaAccess::read(int) */
    uint16_t read(int reg) { return *(volatile uint16_t*)&regs_[reg]; }

    /* 0x1000b8a8 FpgaAccess::write(int, uint16_t) */
    void write(int reg, uint16_t value)
    {
        *(volatile uint16_t*)&regs_[reg] = value;
        if (verbose_)
            printf("FPGA Reg %02X <= %04X\n", reg, value);
    }

    int open();     /* 0 = mapped, -1 = failed */
    void close();

private:
    bool verbose_;                  /* +0 */
    volatile uint32_t* regs_;       /* +4 */
};

#endif /* TSII_FPGAACCESS_H */
