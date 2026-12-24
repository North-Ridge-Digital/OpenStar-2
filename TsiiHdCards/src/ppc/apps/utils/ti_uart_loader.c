/*
 * ti_uart_loader.c - boot a TI DSP over a UART with an AIS (Application Image Script)
 * file: the C64x+/DM64x ROM UART boot loader protocol.
 *
 *   ti_uart_loader [-b] [-B] [-v] [-n nielsen_num] [-o delay_ms] uart_device file
 *     -b   stay at 115200 baud (default: switch to 230400 when the boot image asks for
 *          the UART reconfiguration, see AIS_FUNCTION_EXEC below)
 *     -B   start at 230400 baud (do not try 115200 first); -b and -B are exclusive
 *     -v   verbose (opcode trace, progress dots)
 *     -n N write N (0..7) to FPGA register 0x0A before loading (selects which DSP of the
 *          Nielsen card the shared UART is routed to; INFERRED from the usage text "Set
 *          FPGA for Nielsen DSP loading")
 *     -o N opcode delay in ms (0..999, default 5): tcdrain + usleep before every opcode
 * Options are only looked for in argv[1..argc-3]; the last two arguments are always the
 * device and the file. -n and -o read their value from the next argument, which the loop
 * then also inspects as an option (harmlessly: it matches none).
 * Exit status 0 on "TI uart load success (%.1f seconds)", -1 (255) on any failure.
 *
 * Reconstructed from /twc/utils/ti_uart_loader (decoder and encoder copies
 * byte-identical; 14100 bytes, sha256 86929f621646...). Stripped original: names
 * INFERRED; each function carries its address. The original was compiled as C++: the
 * FPGA handle of -n has a destructor (FpgaRegIo_Close, 0x10001eb8) that main also calls
 * from an exception landing pad (0x100014e0, _Unwind_Resume); that pad is not reproduced
 * in C. It was also built soft-float (__floatsidf/__divdf3/__adddf3/__subdf3 calls for
 * the elapsed time).
 *
 * Protocol (all words little-endian on the wire and in the file):
 *   1. start word sync: send 'X' (0x58), expect 'R' (0x52); up to 10 tries, alternating
 *      230400/115200 baud between tries unless -b or -B
 *   2. ping opcode sync: send 0x5853590B, expect 0x5253590B, send 2, expect 2, then
 *      send 1, 2 and expect each echoed
 *   3. for each opcode in the file (after the "APIT" magic 0x41504954): send it, expect
 *      the opcode with its top byte's high nibble changed to 0x52 (ais_ack(); up to 10
 *      tries per opcode), then transfer the opcode's arguments (below) until Jump Close
 *
 * Callers: /twc/run (decoder) "ti_uart_loader -n 3 -o 20 /dev/ttyS1 nielsen.bin" when
 * FPGA reg 0x18 bit 0 reports a Nielsen card; /twc/run (encoder) "ti_uart_loader -o 20
 * /dev/ttyS1 /twc/davinci/AdspLed.bin"; davinci/bootAdsp, bootAdspMemTest,
 * bootNielMemTest.
 */
#define _LARGEFILE64_SOURCE     /* mmap64 in fpga_mem.h */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <byteswap.h>

#include "fpga_mem.h"

#define AIS_MAGIC               0x41504954u     /* "APIT" read little-endian */
#define AIS_SECTION_LOAD        0x58535901u
#define AIS_REQUEST_CRC         0x58535902u
#define AIS_ENABLE_CRC          0x58535903u
#define AIS_DISABLE_CRC         0x58535904u
#define AIS_JUMP                0x58535905u
#define AIS_JUMP_CLOSE          0x58535906u
#define AIS_SET                 0x58535907u     /* "Boot Table": type, addr, data, sleep */
#define AIS_START_OVER          0x58535908u     /* not handled (falls to "Unrecognized") */
#define AIS_SECTION_LOAD_2      0x58535909u     /* handled exactly as AIS_SECTION_LOAD */
#define AIS_SECTION_FILL        0x5853590Au
#define AIS_PING                0x5853590Bu
#define AIS_FUNCTION_EXEC       0x5853590Du
#define AIS_READ_WAIT           0x58535914u
#define AIS_SEQ_READ_ENABLE     0x58535963u

#define SYNC_START_WORD         0x58            /* 'X' */
#define SYNC_START_REPLY        0x52            /* 'R' */
#define SYNC_TRIES              10
#define OPCODE_TRIES            10

#define FPGA_REG_NIELSEN_DSP    0x0A            /* sth 40(base) */
#define UART_CFG_ARG            0x10031         /* replaces arg 2 of exec function 5 */

static int g_uart_fd = -1;              /* .data */
static unsigned int g_opcode_delay_ms = 5;
static int g_file_fd = -1;
static unsigned char g_allow_230k = 1;  /* cleared by -b */

static unsigned int g_bytes;            /* .bss: words/bytes moved; never printed */
static unsigned char g_start_230k;      /* -B */
static unsigned char g_verbose;         /* -v */
static unsigned char g_at_230k;
static struct timespec g_t_end;
static struct timespec g_t_start;

/* ti_uart_loader 0x10000ad8: the ROM's acknowledgement of an opcode, 0x58xxxxxx -> 0x52xxxxxx */
uint32_t ais_ack(uint32_t opcode)
{
    return (opcode & 0xF0FFFFFF) | 0x02000000;
}

/* ti_uart_loader 0x10000ae4 */
void usage(const char *prog)
{
    printf("usage: %s [-b] [-v] [-n nielsen_num] [-o delay_ms] uart_device file\n", prog);
    puts("\t-b Use 115.2kbps; do not change to 230.4kbps during load");
    puts("\t-B Start with 230.4kbps (makes autobaud work faster)");
    puts("\t-v Verbose message printing");
    puts("\t-n Set FPGA for Nielsen DSP loading");
    puts("\t-o Set Opcode delay in ms (default = 5ms)");
}

/* ti_uart_loader 0x10000b4c */
void opcode_delay(void)
{
    tcdrain(g_uart_fd);
    usleep(1000 * g_opcode_delay_ms);
}

/* ti_uart_loader 0x10000b8c: send one word, little-endian */
int uart_write_word(uint32_t w)
{
    uint32_t le = bswap_32(w);

    return write(g_uart_fd, &le, 4) == 4 ? 0 : -1;
}

/* ti_uart_loader 0x10000bec: copy one word from the file to the UART unchanged; with
 * print set, show it (as the raw big-endian view of the little-endian bytes) */
int copy_word(int print)
{
    uint32_t raw;

    if (read(g_file_fd, &raw, 4) != 4)
        return -1;
    if (print)
        printf("0x%08x\n", raw);
    if (write(g_uart_fd, &raw, 4) != 4)
        return -1;
    g_bytes += 4;
    return 0;
}

/* ti_uart_loader 0x10000c9c: read one little-endian word from the file */
int file_read_word(uint32_t *w)
{
    uint32_t raw;

    if (read(g_file_fd, &raw, 4) != 4)
        return -1;
    *w = bswap_32(raw);
    g_bytes += 4;
    return 0;
}

/* ti_uart_loader 0x10000d20: read one little-endian word from the UART */
int uart_read_word(uint32_t *w)
{
    uint32_t raw;

    if (read(g_uart_fd, &raw, 4) != 4)
        return -1;
    *w = bswap_32(raw);
    return 0;
}

/* ti_uart_loader 0x10000d94: main */
int main(int argc, char **argv)
{
    const char *dev;
    const char *file;
    struct termios tio;
    uint32_t op;
    uint32_t w;
    uint32_t crc_file, crc_uart;
    uint32_t args;
    uint32_t expect;
    unsigned char c;
    unsigned int resp = 0;  /* INFERRED: uninitialised in the original (register garbage
                               if the very first read times out) */
    int tries;
    int i;
    unsigned int j;
    unsigned int n;
    speed_t speed;
    int remaining, total, chunk, got, off, left, wr;
    unsigned char buf[4096];

    if (argc <= 3)
    {
        if (argc != 3)
            goto bad_usage;
        dev = argv[1];
        file = argv[2];
    }
    else
    {
        for (i = 1; i != argc - 2; i++)
        {
            const char *opt = argv[i];

            if (strcmp(opt, "-b") == 0)
                g_allow_230k = 0;
            else if (strcmp(opt, "-B") == 0)
                g_start_230k = 1;
            else if (strcmp(opt, "-v") == 0)
                g_verbose = 1;
            else if (strcmp(opt, "-n") == 0)
            {
                int num = -1;
                struct FpgaRegIo fpga;

                if (sscanf(argv[i + 1], "%d", &num) != 1 || num < 0 || num > 7)
                    goto bad_usage;
                /* sic: the original sets only the pointer and leaves the handle's flag
                 * byte uninitialised: stack garbage decides whether the line below
                 * prints (read through a volatile access here to keep it so) */
                fpga.base = 0;
                FpgaRegIo_Open(&fpga);
                FPGA_REG(fpga.base, FPGA_REG_NIELSEN_DSP) = (uint16_t)num;
                if (*(volatile unsigned char *)&fpga.verbose)
                    printf("FPGA Reg %02X <= %04X\n", FPGA_REG_NIELSEN_DSP, (uint16_t)num);
                FpgaRegIo_Close(&fpga);
            }
            else if (strcmp(opt, "-o") == 0)
            {
                int ms = -1;

                if (sscanf(argv[i + 1], "%d", &ms) != 1 || ms < 0 || ms > 999)
                    goto bad_usage;
                g_opcode_delay_ms = ms;
            }
        }
        dev = argv[argc - 2];
        file = argv[argc - 1];
    }
    if (g_start_230k && !g_allow_230k)
    {
        puts("Cannot specify options -b and -B together");
        return -1;
    }

    g_file_fd = open(file, O_RDONLY);
    if (g_file_fd < 0)
    {
        printf("Failed to open file %s\n", file);
        return -1;
    }
    if (file_read_word(&w) != 0)
    {
        printf("Failed to read file %s\n", file);
        return -1;
    }
    if (w != AIS_MAGIC)
    {
        printf("Expected magic word 0x%x, got 0x%x\n", AIS_MAGIC, w);
        return -1;
    }
    if (strlen(dev) <= 5 || memcmp(dev, "/dev/", 5) != 0)
    {
        printf("Device file %s does not start with /dev/\n", dev);
        return -1;
    }

    /* 8N1 raw, no flow control, read timeout 5 s */
    g_uart_fd = open(dev, O_RDWR);
    if (g_uart_fd < 0
        || (tcflush(g_uart_fd, TCIOFLUSH), tcgetattr(g_uart_fd, &tio) != 0)
        || (cfmakeraw(&tio), cfsetspeed(&tio, g_start_230k ? B230400 : B115200) != 0)
        || (tio.c_cflag &= ~(CRTSCTS | PARENB | CSTOPB | CSIZE),
            tio.c_cflag |= CLOCAL | CREAD | CS8,
            tio.c_cc[VMIN] = 0,
            tio.c_cc[VTIME] = 50,
            tcsetattr(g_uart_fd, TCSANOW, &tio) != 0))
    {
        printf("Failed to open or configure uart device %s\n", dev);
        return -1;
    }
    clock_gettime(CLOCK_REALTIME, &g_t_start);

    /* 1. start word sync */
    if (g_verbose)
        puts("start_word_sync");
    for (tries = 0; ; )
    {
        c = SYNC_START_WORD;
        if (write(g_uart_fd, &c, 1) != 1)
        {
            puts("Failed to send");
            goto sync_failed;
        }
        if (read(g_uart_fd, &c, 1) == 1)
            resp = c;
        else if (g_verbose)
            puts("Failed to receive response");
        if (resp == SYNC_START_REPLY)
            break;
        if (g_verbose)
            printf("Expected 0x52, got 0x%02x\n", resp);
        if (!g_start_230k && g_allow_230k)
        {
            /* alternate: try 0 -> 230400, try 1 -> 115200, ... */
            speed = (tries & 1) ? B115200 : B230400;
            if (g_verbose)
                printf("Switching baud to %s\n", speed == B115200 ? "115.2kbps" : "230.4kbps");
            if (tcgetattr(g_uart_fd, &tio) != 0)
            {
                puts("tcgetattr failed");
                goto sync_failed;
            }
            if (cfsetspeed(&tio, speed) != 0)
            {
                puts("cfsetspeed failed");
                goto sync_failed;
            }
            if (tcsetattr(g_uart_fd, TCSANOW, &tio) != 0)
            {
                puts("tcsetattr failed");
                goto sync_failed;
            }
            g_at_230k = speed == B230400;
        }
        if (tries++ == SYNC_TRIES - 1)
            goto sync_failed;
    }

    /* 2. ping opcode sync */
    if (g_verbose)
        puts("ping_opcode_sync");
    if (uart_write_word(AIS_PING) != 0)
    {
        puts("Failed to send ping");
        goto ping_failed;
    }
    if (uart_read_word(&w) != 0)
    {
        puts("Failed to get ping response");
        goto ping_failed;
    }
    opcode_delay();
    expect = ais_ack(AIS_PING);
    if (expect != w)
    {
        printf("Expected 0x%x, got 0x%x\n", expect, w);
        goto ping_failed;
    }
    if (uart_write_word(2) != 0)
    {
        puts("Failed to send 2");
        goto ping_failed;
    }
    if (uart_read_word(&w) != 0)
    {
        puts("Failed to get posn response");
        goto ping_failed;
    }
    if (w != 2)
    {
        printf("Expected 0x%x, got 0x%x\n", 2, w);
        goto ping_failed;
    }
    for (n = 1; n <= 2; n++)     /* a loop in the original (see utils.mk) */
    {
        opcode_delay();
        if (uart_write_word(n) != 0)
        {
            puts("Failed to send 2");
            goto ping_failed;
        }
        if (uart_read_word(&w) != 0)
        {
            printf("Failed to get %u response\n", n);
            goto ping_failed;
        }
        if (w != n)
        {
            printf("Expected 0x%x, got 0x%x\n", n, w);
            goto ping_failed;
        }
    }
    g_at_230k = g_start_230k;

    /* 3. the opcodes of the AIS file */
    for (;;)
    {
        opcode_delay();
        if (file_read_word(&op) != 0)
        {
            /* sic: argv[2], which is the file only when no options are given */
            printf("Failed to read file %s\n", argv[2]);
            return -1;
        }
        for (tries = 0; ; )
        {
            if (uart_write_word(op) != 0)
            {
                puts("Failed to send in ais_os");
                goto ais_failed;
            }
            if (uart_read_word(&w) == 0)
            {
                if (tries != 0)
                    puts("+");
                expect = ais_ack(op);
                if (expect == w)
                    break;
                printf("\nais_os exp 0x%x, got 0x%x\n", expect, w);
            }
            else
            {
                if (tries == 0)
                    printf("ais_os 0x%08x: ", op);
                putchar('-');
                fflush(stdout);
                opcode_delay();
            }
            if (tries++ == OPCODE_TRIES - 1)
            {
                putchar('\n');
                goto ais_failed;
            }
        }

        switch (op)
        {
        case AIS_SECTION_LOAD:
        case AIS_SECTION_LOAD_2:
            if (copy_word(0) != 0)
                goto rw_addr_failed;
            if (file_read_word(&w) != 0)
                goto section_size_failed;
            if (g_verbose)
                printf("Loading section %u bytes", w);
            if (uart_write_word(w) != 0)
            {
                puts("\nFailed to write section size");
                return -1;
            }
            total = remaining = (w + 3) & ~3u;
            w = total;
            while (remaining > 0)
            {
                chunk = (unsigned int)remaining > sizeof(buf) ? (int)sizeof(buf) : remaining;
                got = read(g_file_fd, buf, chunk);
                if (got < 0)
                {
                    puts("Failed reading file");
                    puts("\nFailed to write section to uart");
                    return -1;
                }
                /* a premature end of file (got == 0) loops forever, as in the original */
                for (off = 0, left = got; left > 0; )
                {
                    wr = write(g_uart_fd, buf + off, left);
                    if (wr <= 0)
                    {
                        usleep(1000);
                    }
                    else
                    {
                        off += wr;
                        left -= wr;
                        if (g_verbose)
                        {
                            putchar('.');
                            fflush(stdout);
                        }
                    }
                }
                remaining -= got;
            }
            g_bytes += total;
            if (g_verbose)
                puts(".");
            continue;

        case AIS_REQUEST_CRC:
            if (g_verbose)
                puts("Request CRC");
            if (file_read_word(&crc_file) != 0)
            {
                puts("Failed to read CRC from file");
                return -1;
            }
            if (uart_read_word(&crc_uart) != 0)
            {
                puts("Failed to get CRC back from uart");
                return -1;
            }
            if (crc_file != crc_uart)
            {
                printf("CRC mismatch, file 0x%x uart 0x%x\n", crc_file, crc_uart);
                return -1;
            }
            file_read_word(&crc_file);  /* the seek word after the CRC, not used */
            continue;

        case AIS_ENABLE_CRC:
            if (g_verbose)
                puts("CRC En");
            continue;

        case AIS_DISABLE_CRC:
            if (g_verbose)
                puts("CRC Dis");
            continue;

        case AIS_JUMP:
            if (g_verbose)
                puts("Jump");
            if (copy_word(0) != 0)
                goto rw_addr_failed;
            continue;

        case AIS_JUMP_CLOSE:
            if (g_verbose)
                printf("Jump Close: ");
            if (copy_word(g_verbose) != 0)
            {
                puts("\nFailed to read/write addr");
                return -1;
            }
            clock_gettime(CLOCK_REALTIME, &g_t_end);
            printf("TI uart load success (%.1f seconds)\n",
                   ((double)g_t_end.tv_sec + (double)g_t_end.tv_nsec / 1000000000.0)
                   - ((double)g_t_start.tv_sec + (double)g_t_start.tv_nsec / 1000000000.0));
            return 0;

        case AIS_SET:
            if (g_verbose)
                puts("Boot Table");
            if (copy_word(g_verbose) != 0)
                goto rw_type_failed;
            if (copy_word(g_verbose) != 0)
                goto rw_addr_failed;
            if (copy_word(g_verbose) != 0)
                goto rw_data_failed;
            if (copy_word(g_verbose) != 0)
            {
                puts("Failed to read/write sleep");
                return -1;
            }
            continue;

        case AIS_SECTION_FILL:
            if (copy_word(0) != 0)
                goto rw_addr_failed;
            if (file_read_word(&w) != 0)
                goto section_size_failed;
            if (uart_write_word(w) != 0)
            {
                puts("Failed to write section size");
                return -1;
            }
            if (g_verbose)
                printf("Section fill %u bytes\n", w);
            if (copy_word(0) != 0)
                goto rw_type_failed;
            if (copy_word(0) != 0)
                goto rw_data_failed;
            continue;

        case AIS_FUNCTION_EXEC:
            if (g_verbose)
                printf("Exec ");
            if (file_read_word(&args) != 0)
            {
                puts("\nFailed to read args from file");
                return -1;
            }
            if (g_verbose)
                printf("0x%08x\n", args);
            if (uart_write_word(args) != 0)
            {
                puts("Failed to write args");
                return -1;
            }
            /* low half: function index, high half: argument count. Function 5's third
             * argument is the UART configuration: replaced by UART_CFG_ARG unless -b.
             * INFERRED: 0x10031 makes the ROM switch its UART to 230400. */
            for (j = 0; j < args >> 16; j++)
            {
                if (g_allow_230k && (args & 0xFFFF) == 5 && j == 2)
                {
                    if (file_read_word(&w) != 0)
                    {
                        puts("Failed to read args from file");
                        return -1;
                    }
                    w = UART_CFG_ARG;
                    if (uart_write_word(UART_CFG_ARG) != 0)
                    {
                        puts("Failed to write uart cfg");
                        return -1;
                    }
                }
                else if (copy_word(0) != 0)
                {
                    puts("Failed to read/write args");
                    return -1;
                }
            }
            if (!g_allow_230k || g_at_230k)
                continue;
            tcdrain(g_uart_fd);
            usleep(100000);
            if (g_verbose)
                puts("Setting 230400 baud");
            if (tcgetattr(g_uart_fd, &tio) != 0)
            {
                puts("tcgetattr failed");
                return -1;
            }
            if (cfsetspeed(&tio, B230400) != 0)
            {
                puts("cfsetspeed failed");
                return -1;
            }
            if (tcsetattr(g_uart_fd, TCSANOW, &tio) != 0)
            {
                puts("tcsetattr failed");
                return -1;
            }
            usleep(100000);
            g_at_230k = 1;
            continue;

        case AIS_READ_WAIT:
            if (g_verbose)
                puts("Read Wait");
            if (copy_word(0) != 0)
                goto rw_addr_failed;
            if (copy_word(0) != 0)
            {
                puts("Failed to read/write mask");
                return -1;
            }
            if (copy_word(0) != 0)
            {
                puts("Failed to read/write value");
                return -1;
            }
            continue;

        case AIS_SEQ_READ_ENABLE:
            if (g_verbose)
                puts("Sequence Read Enable");
            continue;

        default:
            printf("Unrecognized opcode 0x%x\n", op);
            return -1;
        }
    }

bad_usage:
    usage(argv[0]);
    return -1;
sync_failed:
    puts("Failed in start word sync");
    return -1;
ping_failed:
    puts("Failed in ping opcode sync");
    return -1;
ais_failed:
    puts("ais_os failed");
    return -1;
rw_addr_failed:
    puts("Failed to read/write addr");
    return -1;
rw_type_failed:
    puts("Failed to read/write type");
    return -1;
rw_data_failed:
    puts("Failed to read/write data");
    return -1;
section_size_failed:
    puts("Failed to read section size");
    return -1;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* ti_uart_loader 0x100009dc */
__do_global_dtors_aux()
/* ti_uart_loader 0x10000a58 */
call___do_global_dtors_aux()
/* ti_uart_loader 0x10000a74 */
frame_dummy()
/* ti_uart_loader 0x10000abc */
call_frame_dummy()
/* ti_uart_loader 0x1000207c */
__libc_csu_fini()
/* ti_uart_loader 0x1000208c */
__libc_csu_init()
/* ti_uart_loader 0x10002324 */
__do_global_ctors_aux()
/* ti_uart_loader 0x10002374 */
call___do_global_ctors_aux()
#endif
