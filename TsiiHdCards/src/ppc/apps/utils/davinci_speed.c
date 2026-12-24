/*
 * davinci_speed.c - print the DM6467 speed grade of the card, read from a GPIO strap.
 *
 *   davinci_speed                  prints "729" or "990" (no newline), exit 0;
 *                                  -1 (255) if /dev/mem cannot be opened or mapped
 * Arguments are ignored.
 *
 * Reconstructed from /twc/utils/davinci_speed (decoder and encoder copies byte-identical;
 * 4428 bytes, sha256 0a9f56977baf...). Stripped original: names INFERRED; each function
 * carries its address.
 *
 * Hardware: maps one page of /dev/mem at physical 0x4_F000_0000 (440SPe GPIO block, as
 * set_boot_leds) and tests bit 0x2000 of the 32-bit register at +0x71C (GPIO0 input
 * register): set -> "729", clear -> "990". INFERRED: the bit is a board strap (resistor)
 * fitted according to the DaVinci part's speed grade.
 *
 * Callers: /twc/run (encoder) `if [ \`davinci_speed\` == "990" ]` selects
 * ublDaVinci_990.bin + the *_1ghz bootscripts + TWCHD1GHz_proto.par ("Rev C Encoder"),
 * otherwise the 729 set.
 */
#define _LARGEFILE64_SOURCE     /* mmap64 */
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define GPIO_PHYS_BASE  0x4F0000000ULL  /* li r9,4 / lis r10,0xF000 */
#define GPIO_MAP_SIZE   4096
#define GPIO0_IR        0x71C           /* lwz 1820(r3) */
#define SPEED_STRAP_729 0x2000          /* andi. r9,r0,8192 */

/* davinci_speed 0x100005cc: main */
int main(void)
{
    int fd;
    volatile uint8_t *gpio;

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

    if (*(volatile uint32_t *)(gpio + GPIO0_IR) & SPEED_STRAP_729)
        printf("729");
    else
        printf("990");
    fflush(stdout);
    close(fd);
    return 0;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* davinci_speed 0x100004d0 */
__do_global_dtors_aux()
/* davinci_speed 0x1000054c */
call___do_global_dtors_aux()
/* davinci_speed 0x10000568 */
frame_dummy()
/* davinci_speed 0x100005b0 */
call_frame_dummy()
/* davinci_speed 0x100006b0 */
__libc_csu_fini()
/* davinci_speed 0x100006c0 */
__libc_csu_init()
/* davinci_speed 0x10000958 */
__do_global_ctors_aux()
/* davinci_speed 0x100009a8 */
call___do_global_ctors_aux()
#endif
