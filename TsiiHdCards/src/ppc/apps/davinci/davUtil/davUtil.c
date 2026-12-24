/*
 * davUtil.c - peek/poke/memory test of a DM6467 through its PCI BARs.
 *
 *   davUtil <dav#> cmd [cmd ...]       commands are executed left to right:
 *     r <bar> <offset> <len>           dump <len> bytes (decimal; whole 32-bit words) from hex
 *                                      <offset> in BAR <bar>: per line "%08X: " (position
 *                                      relative to <offset>), up to 4 words as " %08X" in DM6467
 *                                      (little-endian) order, then the 16 bytes as ASCII
 *     w <bar> <offset> <hex-wd>...     store words from hex <offset>; consumes every remaining
 *                                      argument. The words are stored in PPC (big-endian) byte
 *                                      order, i.e. NOT swapped, unlike the dump
 *     x <bar> <offset> <len>           exercise: fill <len>/4 words with their index, read them
 *                                      back, repeat until a mismatch ("At offset %X, expected=%X,
 *                                      got=%X") or SIGINT ("OK %d passes")
 *   <dav#> is the N of /dev/dm646xpci-N (used as a string); <bar> as in saBootApp:
 *   0 TCM 32 KB, 1 EMIF regs 32 KB, 2 chip MMRs 4 MB, 3 L2 128 KB, 4/5 DDR2 windows 8 MB.
 *   No BAR remapping is done: BAR4/5 show wherever saBootApp or a server left them.
 *
 * Reconstructed from /twc/davinci/davUtil (6604 B, identical on TSTORM2 and MISTRAL,
 * sha256 e5433af4...). Stripped, gcc -O2: names are INFERRED; each function carries its
 * address. Exit status 0, or -1 on a usage/open/map error or an unknown command (which
 * returns without closing the device).
 */
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <asm/byteorder.h>

#include "pcidrv.h"

#define DEVICE_NAME     "dm646xpci"
#define WORDS_PER_LINE  4

/* .data 10041424, initialised -1 */
int dev_desc = -1;
/* .bss 10041548: set by SIGINT, ends an exercise */
volatile int stop;
/* .bss 1004154c, 10041550: the current mapping */
unsigned int bar_size;
unsigned char *mapped_buffer;

/* 0x100006a0: SIGINT handler (INFERRED name; not a function in the IDA export) */
void handler(int sig)
{
    stop = 1;
}

/* 0x100006b0: map_bar - map the whole window of PCI BAR <bar>; NULL on failure.
 * An unknown <bar> keeps the previous size. */
unsigned char *map_bar(int bar)
{
    usleep(20000);
    switch (bar)                        /* jump table in .rodata (1000109c) */
    {
    case 0:
    case 1:
        bar_size = 0x8000;
        break;
    case 2:
        bar_size = 0x400000;
        break;
    case 3:
        bar_size = 0x20000;
        break;
    case 4:
    case 5:
        bar_size = 0x800000;
        break;
    }

    mapped_buffer = mmap(NULL, bar_size, PROT_READ | PROT_WRITE, MAP_SHARED, dev_desc,
                         bar * getpagesize());
    if (mapped_buffer == MAP_FAILED)
    {
        printf("Error: Cannot mmap = %d bytes buffer\n", bar_size);
        return NULL;
    }
    return mapped_buffer;
}

/* 0x100007b8: unmap_bar */
void unmap_bar(void)
{
    munmap(mapped_buffer, bar_size);
}

/* 0x100007e8: main */
int main(int argc, char **argv)
{
    unsigned int offset, value;
    char ascii[WORDS_PER_LINE * 4 + 1];
    char dev_name[128] = "/dev/";
    unsigned char *p;
    int i, bar, len;

    if (argc < 2)
    {
        printf("Program requires args\n");
        printf("for eg:\n"
               "  ./davUtil <dav#> r <bar> <offset> <len>         read\n"
               "  ./davUtil <dav#> w <bar> <offset> <hex-wd>...   write\n"
               "  ./davUtil <dav#> x <bar> <offset> <len>         exercise\n");
        return -1;
    }

    snprintf(dev_name, sizeof(dev_name), "/dev/%s-%s", DEVICE_NAME, argv[1]);
    printf("Opening %s\n", dev_name);
    dev_desc = open(dev_name, O_RDWR);
    if (dev_desc == -1)
    {
        printf("Device \"%s\" could not opened\n", dev_name);
        return -1;
    }
    signal(SIGINT, handler);

    for (i = 2; i < argc; )
    {
        switch (argv[i][0])
        {
        case 'w':
            bar = atoi(argv[i + 1]);
            sscanf(argv[i + 2], "%X", &offset);
            p = map_bar(bar);
            if (p == NULL)
                goto map_failed;
            for (i += 3; i < argc; i++)
            {
                sscanf(argv[i], "%X", &value);
                *(Uint32 *)(p + offset) = value;
                offset += 4;
            }
            unmap_bar();
            break;

        case 'x':
        {
            Uint32 *mem;
            int words, k, pass;

            bar = atoi(argv[i + 1]);
            sscanf(argv[i + 2], "%X", &value);
            len = atoi(argv[i + 3]);
            p = map_bar(bar);
            if (p == NULL)
                goto map_failed;
            mem = (Uint32 *)(p + value);
            words = len / 4;
            /* INFERRED from the code: with <len> < 4 this loops forever (SIGINT is only
             * looked at inside the word loops) */
            for (pass = 0; ; pass++)
            {
                for (k = 0; k < words; k++)
                {
                    mem[k] = k;
                    if (stop)
                        goto passes_done;
                }
                for (k = 0; k < words; k++)
                {
                    if (mem[k] != (Uint32)k)
                    {
                        printf("At offset %X, expected=%X, got=%X\n", k * 4, k, (unsigned int)mem[k]);
                        goto exercise_done;
                    }
                    if (stop)
                        goto passes_done;
                }
            }
passes_done:
            stop = 0;
            printf("OK %d passes\n", pass);
exercise_done:
            i += 4;
            unmap_bar();
            break;
        }

        case 'r':
        {
            Uint32 *src;
            Uint32 v;
            int words, n, j, k, pos, c;
            char *a, *w;

            bar = atoi(argv[i + 1]);
            sscanf(argv[i + 2], "%X", &offset);
            len = atoi(argv[i + 3]);
            p = map_bar(bar);
            if (p == NULL)
                goto map_failed;
            src = (Uint32 *)(p + offset);
            pos = 0;
            for (words = (unsigned int)len / sizeof(Uint32); words > 0; words -= n)
            {
                n = (words > WORDS_PER_LINE) ? WORDS_PER_LINE : words;
                printf("%08X: ", pos);
                a = ascii;
                for (j = 0; j < n; j++)
                {
                    v = __le32_to_cpu(*src++);
                    c = v;
                    w = a;
                    for (k = 0; k < 4; k++)
                    {
                        /* bytes in DM6467 memory order; isprint is called out of line as in
                         * the original (bl isprint; INFERRED: no ctype macro there) */
                        *w++ = (isprint)((unsigned char)c) ? (unsigned char)c : '.';
                        c >>= 8;
                    }
                    printf(" %08X", (unsigned int)v);
                    a += 4;
                }
                pos += n * 4;
                *a = '\0';
                printf("  %s\n", ascii);
            }
            i += 4;
            unmap_bar();
            break;
        }

        default:
            printf("Unknown command\n");
            return -1;
        }
    }

    close(dev_desc);
    return 0;

map_failed:
    printf("Mapping failed\n");
    return -1;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* 0x100005a4 */
__do_global_dtors_aux()
/* 0x10000620 */
call___do_global_dtors_aux()
/* 0x1000063c */
frame_dummy()
/* 0x10000684 */
call_frame_dummy()
/* 0x10000d54 */
__libc_csu_fini()
/* 0x10000d64 */
__libc_csu_init()
/* 0x10000ffc */
__do_global_ctors_aux()
/* 0x1000104c */
call___do_global_ctors_aux()
#endif
