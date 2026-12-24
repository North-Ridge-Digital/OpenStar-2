/*
 * fpga_poke_loop.c - endlessly write 0..0xffff into one FPGA register (bus/scope test).
 *
 *   fpga_poke_loop                 prompts "Enter reg num: 0x" (hex, <= 0xff), then writes
 *                                  the values 0, 1, ..., 0xffff to that register over and
 *                                  over, advancing a "/-\|" spinner on stdout after each
 *                                  full pass. Never returns once started (kill it).
 * Arguments are ignored. An empty answer exits 0; an invalid one prints "Invalid entry"
 * and exits -1.
 *
 * Reconstructed from /twc/utils/fpga_poke_loop (decoder and encoder copies
 * byte-identical; 5960 bytes, sha256 8fdf74933cd8...). Stripped original: names
 * INFERRED; each function carries its address. The register window code is fpga_mem.h.
 * Not called by any script.
 */
#include "fpga_mem.h"

/* fpga_poke_loop 0x100007bc: main */
int main(void)
{
    static unsigned int spin;      /* in .bss in the original */
    volatile void *fpga;
    unsigned int reg;
    uint16_t val;
    char line[8] = { 0 };

    fpga = FpagRegIo_Map();
    if (fpga == 0)
    {
        puts("FAILED to map FPGA address space");
        return -1;
    }

    printf("\nEnter reg num: 0x");
    fflush(stdout);
    fgets(line, 8, stdin);
    if (line[0] == '\0' || line[0] == '\n' || line[0] == '\r')
        return 0;
    reg = 0xFFFF;
    if (sscanf(line, "%x\n", &reg) != 1 || reg > FPGA_MAX_REG)
    {
        puts("Invalid entry");
        return -1;
    }

    printf("Writing register 0x%x: ", reg);
    fflush(stdout);
    val = 0;
    for (;;)
    {
        do
        {
            FPGA_REG(fpga, reg) = val;
            val++;
        } while (val != 0);

        switch (spin)
        {
        case 0: putchar('/'); break;
        case 1: putchar('-'); break;
        case 2: putchar('\\'); break;
        case 3: putchar('|'); break;
        }
        putchar('\b');
        fflush(stdout);
        spin = (spin + 1) & 3;
    }
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* fpga_poke_loop 0x100006c0 */
__do_global_dtors_aux()
/* fpga_poke_loop 0x1000073c */
call___do_global_dtors_aux()
/* fpga_poke_loop 0x10000758 */
frame_dummy()
/* fpga_poke_loop 0x100007a0 */
call_frame_dummy()
/* fpga_poke_loop 0x10000be8 */
__libc_csu_fini()
/* fpga_poke_loop 0x10000bf8 */
__libc_csu_init()
/* fpga_poke_loop 0x10000e90 */
__do_global_ctors_aux()
/* fpga_poke_loop 0x10000ee0 */
call___do_global_ctors_aux()
#endif
