/*
 * fpga_peek.c - read 16-bit FPGA registers through /dev/mem.
 *
 *   fpga_peek                      interactive: "Enter reg num: 0x", empty line ends
 *   fpga_peek reg                  print register reg as "%04x" (no newline)
 *   fpga_peek reg count            print count registers from reg, "%04x" each, all on
 *                                  one line without separators or newline
 *   fpga_peek reg count anything   verbose: "Reading ...", one "Reg 0x%x reads 0x%04x"
 *                                  line per register, then "Done"
 * reg and count are hex (sscanf "%x"); reg <= 0xff and reg + count <= 0xff.
 * Exit status 0, or -1 (255) on a bad argument or a failed mapping.
 *
 * Reconstructed from /twc/utils/fpga_peek (decoder and encoder copies byte-identical;
 * 6412 bytes, sha256 02be4734bd7a...). Stripped original: names INFERRED; each function
 * carries its address. The register window code is fpga_mem.h.
 *
 * Callers: /twc/run (decoder) "fpga_peek 18" (reg 0x18 bit 0 = Nielsen card present;
 * the script prefixes "0x" to the output), health_status/create_bootlog.sh
 * "fpga_peek 1 2" (decoder) / "fpga_peek 2 2" (encoder): FPGA version, two registers
 * printed back to back as 8 hex digits.
 */
#include "fpga_mem.h"

/* fpga_peek 0x10000794: main */
int main(int argc, char **argv)
{
    volatile void *fpga;
    unsigned int reg;
    unsigned int count = 1;
    unsigned int i;
    int verbose;
    char line[32];

    fpga = FpagRegIo_Map();
    if (fpga == 0)
    {
        puts("FAILED to map FPGA address space");
        return -1;
    }

    if (argc <= 1)
    {
        /* interactive */
        for (;;)
        {
            printf("Enter reg num: 0x");
            fflush(stdout);
            fgets(line, 5, stdin);
            if (line[0] == '\0' || line[0] == '\r' || line[0] == '\n')
                break;
            reg = 0xFFFF;
            if (sscanf(line, "%x\n", &reg) != 1 || reg > FPGA_MAX_REG)
            {
                puts("Invalid entry");
                continue;
            }
            printf("Reg 0x%x reads 0x%04x\n\n", reg, FPGA_REG(fpga, reg));
        }
        goto out;
    }

    reg = 0xFFFF;
    if (sscanf(argv[1], "%x", &reg) != 1 || reg > FPGA_MAX_REG)
    {
        printf("Invalid Address %s\n", argv[1]);
        return -1;
    }

    if (argc == 2)
    {
        verbose = 0;
    }
    else
    {
        count = 0x10000;
        if (sscanf(argv[2], "%x", &count) != 1 || count + reg > FPGA_MAX_REG)
        {
            printf("Invalid range %s max reg num is 0x%x\n", argv[2], FPGA_MAX_REG);
            return -1;
        }
        verbose = argc > 3;
        if (verbose)
            printf("Reading 0x%x registers starting at reg 0x%x\n", count, reg);
    }

    for (i = 0; i < count; i++)
    {
        if (verbose)
            printf("Reg 0x%x reads 0x%04x\n", i + reg, FPGA_REG(fpga, i + reg));
        else
            printf("%04x", FPGA_REG(fpga, i + reg));
    }
    if (verbose)
        puts("Done");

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
/* fpga_peek 0x10000698 */
__do_global_dtors_aux()
/* fpga_peek 0x10000714 */
call___do_global_dtors_aux()
/* fpga_peek 0x10000730 */
frame_dummy()
/* fpga_peek 0x10000778 */
call_frame_dummy()
/* fpga_peek 0x10000d14 */
__libc_csu_fini()
/* fpga_peek 0x10000d24 */
__libc_csu_init()
/* fpga_peek 0x10000fbc */
__do_global_ctors_aux()
/* fpga_peek 0x1000100c */
call___do_global_ctors_aux()
#endif
