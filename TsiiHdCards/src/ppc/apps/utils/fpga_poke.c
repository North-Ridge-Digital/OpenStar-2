/*
 * fpga_poke.c - write a 16-bit FPGA register through /dev/mem.
 *
 *   fpga_poke reg value            write value (hex, <= 0xffff) to reg (hex, <= 0xff),
 *                                  print "Writing 0x%04x to reg 0x%x" and "Done"
 *   fpga_poke                      (any argc other than 3) interactive: prompts for
 *                                  register and value until an empty line
 * Exit status 0, or -1 (255) on a bad argument or a failed mapping.
 *
 * Reconstructed from /twc/utils/fpga_poke (decoder and encoder copies byte-identical;
 * 6276 bytes, sha256 71efc245b9ea...). Stripped original: names INFERRED; each function
 * carries its address. The register window code is fpga_mem.h.
 *
 * Callers: /twc/run (decoder) "fpga_poke 14 1" before starting ts_rec (UDP transport
 * stream input), "fpga_poke 30 2" and "fpga_poke 3e 2" in standalone mode ("Set ASI
 * input").
 */
#include "fpga_mem.h"

/* fpga_poke 0x10000794: main */
int main(int argc, char **argv)
{
    volatile void *fpga;
    unsigned int reg;
    unsigned int val;
    char line[20];

    fpga = FpagRegIo_Map();
    if (fpga == 0)
    {
        puts("FAILED to map FPGA address space");
        return -1;
    }

    if (argc == 3)
    {
        reg = 0xFFFF;
        val = 0xFFFFFFFF;
        if (sscanf(argv[1], "%x", &reg) != 1 || reg > FPGA_MAX_REG)
        {
            printf("Invalid Address %s\n", argv[1]);
            return -1;
        }
        if (sscanf(argv[2], "%x", &val) != 1 || val > 0xFFFF)
        {
            printf("Invalid Value %s\n", argv[2]);
            return -1;
        }
        printf("Writing 0x%04x to reg 0x%x\n", val, reg);
        fflush(stdout);
        FPGA_REG(fpga, reg) = val;
        puts("Done");
        goto out;
    }

    /* interactive; fgets reads at most 4 characters per answer. INFERRED: the original
     * has the "Enter reg num" prompt twice (at the loop top, and inline after "Done"):
     * gcc 4.2 block duplication of the loop header, kept as one loop here. */
    for (;;)
    {
        printf("\nEnter reg num: 0x");
        fflush(stdout);
        fgets(line, 5, stdin);
        if (line[0] == '\0' || line[0] == '\n' || line[0] == '\r')
            break;
        reg = 0xFFFF;
        if (sscanf(line, "%x\n", &reg) != 1 || reg > FPGA_MAX_REG)
        {
            puts("Invalid entry");
            continue;
        }
        printf("Enter value: 0x");
        fflush(stdout);
        fgets(line, 5, stdin);
        if (line[0] == '\0')
            break;
        val = 0xFFFFFFFF;
        if (sscanf(line, "%x\n", &val) != 1 || val > 0xFFFF)
        {
            puts("Invalid entry");
            continue;
        }
        printf("Writing 0x%04x to reg 0x%x\n", val, reg);
        fflush(stdout);
        FPGA_REG(fpga, reg) = val;
        puts("Done");
    }
out:
    FpagRegIo_UnMap();
    return 0;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* fpga_poke 0x10000698 */
__do_global_dtors_aux()
/* fpga_poke 0x10000714 */
call___do_global_dtors_aux()
/* fpga_poke 0x10000730 */
frame_dummy()
/* fpga_poke 0x10000778 */
call_frame_dummy()
/* fpga_poke 0x10000ce0 */
__libc_csu_fini()
/* fpga_poke 0x10000cf0 */
__libc_csu_init()
/* fpga_poke 0x10000f88 */
__do_global_ctors_aux()
/* fpga_poke 0x10000fd8 */
call___do_global_ctors_aux()
#endif
