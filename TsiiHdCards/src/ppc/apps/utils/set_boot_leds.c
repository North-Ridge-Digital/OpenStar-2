/*
 * set_boot_leds.c - set the three boot-stage LEDs of the card to a 3-bit code.
 *
 *   usage: set_boot_leds val        val 0..7 (sscanf "%u")
 *
 * Reconstructed from /twc/utils/set_boot_leds (decoder and encoder copies byte-identical;
 * 4540 bytes, sha256 f5e8098c5c8f...). The original is stripped: function names are
 * INFERRED; each function carries its address in the original.
 *
 * Hardware: maps one page of /dev/mem at physical 0x4_F000_0000 (mmap64 offset hi=4,
 * lo=0xF0000000: the 440SPe GPIO block) and does a read-modify-write of the 32-bit
 * register at +0x700 (GPIO0 output register), bits 0..2. The value's bits go out
 * rotated: val bit 2 -> GPIO bit 0, val bit 0 -> GPIO bit 1, val bit 1 -> GPIO bit 2
 * (rlwinm at 0x10000660..0x10000674).
 *
 * Callers: /twc/run (both cards) "set_boot_leds 5" at start, 6 before the DaVinci boot,
 * 7 when the board is ready, 0 when it must be reset. /etc/init.d/rcS (both cards)
 * means to set 4 earlier but calls /twc/util/set_boot_leds (sic, "util"), which does not
 * exist; its "[ -x ... ] &&" guard skips it.
 *
 * The mapping is never unmapped; on mmap failure the descriptor is not closed (as in
 * the original; the process exits anyway).
 */
#define _LARGEFILE64_SOURCE     /* mmap64 */
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define GPIO_PHYS_BASE  0x4F0000000ULL  /* li r9,4 / lis r10,0xF000 at 0x10000644 */
#define GPIO_MAP_SIZE   4096
#define GPIO0_OR        0x700           /* lwz/stw 1792(r3) */

/* set_boot_leds 0x100005ac: main */
int main(int argc, char **argv)
{
    unsigned int val;
    int fd;
    volatile uint8_t *gpio;
    uint32_t reg;

    if (argc != 2)
    {
        printf("usage: %s val (0-7)\n", argv[0]);
        return -1;
    }
    if (sscanf(argv[1], "%u", &val) != 1 || val > 7)
    {
        printf("Invalid value %s\n", argv[1]);
        return -1;
    }

    fd = open("/dev/mem", O_RDWR);
    if (fd < 0)
    {
        perror("open");
        puts("FAILED to open /dev/mem");
        return -1;
    }
    gpio = mmap64(NULL, GPIO_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, GPIO_PHYS_BASE);
    if (gpio == MAP_FAILED)
    {
        perror("mmap");
        puts("FAILED to mmap GPIO registers");
        return -1;
    }

    reg = *(volatile uint32_t *)(gpio + GPIO0_OR) & ~7u;
    reg |= (val >> 2) & 1;              /* val bit 2 -> bit 0 */
    reg |= (val << 1) & 2;              /* val bit 0 -> bit 1 */
    reg |= (val << 1) & 4;              /* val bit 1 -> bit 2 */
    *(volatile uint32_t *)(gpio + GPIO0_OR) = reg;

    close(fd);
    return 0;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* set_boot_leds 0x100004b0 */
__do_global_dtors_aux()
/* set_boot_leds 0x1000052c */
call___do_global_dtors_aux()
/* set_boot_leds 0x10000548 */
frame_dummy()
/* set_boot_leds 0x10000590 */
call_frame_dummy()
/* set_boot_leds 0x100006f8 */
__libc_csu_fini()
/* set_boot_leds 0x10000708 */
__libc_csu_init()
/* set_boot_leds 0x100009a0 */
__do_global_ctors_aux()
/* set_boot_leds 0x100009f0 */
call___do_global_ctors_aux()
#endif
