/*
 * at45.c - program / verify the AT45 SPI DataFlash holding the FPGA bitstream of the SD
 * decoder or SD encoder board, by bit-banging SPI on 440SPe GPIOs.
 *
 * Multi-call binary; the function is chosen by the program's base name:
 *   write_sd_decoder_spi_flash file      compare_sd_decoder_spi_flash file
 *   write_sd_encoder_spi_flash file      compare_sd_encoder_spi_flash file
 * Any other name prints "Unknown program function %s"; a wrong argument count prints
 * "usage: %s filename". Exit status 0 on "Programmed/Compared successfully", else -1.
 *
 * Reconstructed from /twc/utils/at45 (decoder and encoder copies byte-identical;
 * 7968 bytes, sha256 e669b86633f1...). Stripped original: names INFERRED, except
 * write_flash, prog_page, compare_flash and read_page, which are the function names in
 * the original's assert() messages (source file "at45.c"); prog_page and read_page were
 * inlined into their callers and are forced inline here. The asserts are reproduced with
 * the original file name and line numbers.
 *
 * Hardware: one page of /dev/mem at physical 0x4_EF60_0000; 32-bit registers at +0xB00
 * (output), +0xB04 (three-state control) and +0xB1C (input): the register layout of the
 * 440 GPIO controller (output +0, three-state +4, input +0x1C), whose 440SPe instance
 * set_boot_leds uses at 0x4_F000_0700. INFERRED: a second GPIO bank wired to the SD
 * boards' flash. Bits (bit 0 = 0x80000000):
 *   0x80000000 SCK   0x40000000 MOSI
 *   0x20000000 /CS decoder flash   0x01000000 /CS encoder flash
 *   0x04000000 MISO decoder flash  0x00008000 MISO encoder flash (input register)
 * Setup: output |= 0xF1000000 with 0x08000000 cleared, three-state control |= 0xF9000000.
 * SPI mode 3-like: per bit, SCK low, MOSI set, SCK high, sample MISO; MSB first.
 *
 * AT45 commands: 0x9F manufacturer/device ID (must be 1F 27 01: AT45DB321), 0xD7 status
 * (0xB4 -> 528-byte pages, 0xB5 -> 512-byte "power of 2" pages, bit 7 = ready),
 * 0x84 buffer 1 write, 0x83 buffer 1 to main memory page program with erase, 0x0B
 * continuous array read. At most 8192 pages; a page program is polled up to 20000
 * status reads.
 *
 * Callers: fpga/check_fpga_sd_dec.sh and check_fpga_sd_enc.sh through the names
 * /twc/utils/{compare,write}_sd_{decoder,encoder}_spi_flash (links to at45; the links are
 * not in the extracted image).
 */
#define _LARGEFILE64_SOURCE     /* mmap64 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

#define GPIO_PHYS_BASE      0x4EF600000ULL      /* li r9,4 / lis r10,0xEF60 */
#define GPIO_MAP_SIZE       4096
#define GPIO0_OR            0xB00
#define GPIO0_TCR           0xB04
#define GPIO0_IR_FROM_OR    0x1C                /* input register, relative to GPIO0_OR */

#define SPI_SCK             0x80000000u
#define SPI_MOSI            0x40000000u
#define SPI_CS_DEC          0x20000000u
#define SPI_CS_ENC          0x01000000u
#define SPI_MISO_DEC        0x04000000u
#define SPI_MISO_ENC        0x00008000u

#define AT45_CMD_ID             0x9F
#define AT45_CMD_STATUS         0xD7
#define AT45_CMD_BUF1_WRITE     0x84
#define AT45_CMD_BUF1_PROGRAM   0x83
#define AT45_CMD_READ           0x0B
#define AT45_ID                 0x1F2701
#define AT45_STATUS_528         0xB4
#define AT45_STATUS_512         0xB5
#define AT45_STATUS_READY       0x80
#define AT45_MAX_PAGES          8192
#define AT45_PROGRAM_POLLS      20000

/* assert() of the original: file "at45.c", its line numbers */
#define AT45_ASSERT(expr, line, func) \
    ((expr) ? (void)0 : __assert_fail(#expr, "at45.c", line, func))

static volatile uint32_t *g_gpio_or;    /* .bss */
static unsigned int page_size;

/* at45 0x100006ac: chip select (active low) of flash dev (0 decoder, 1 encoder) */
void spi_cs(int dev, int assert_cs)
{
    uint32_t cs = dev != 0 ? SPI_CS_ENC : SPI_CS_DEC;

    if (assert_cs)
        *g_gpio_or &= ~cs;
    else
        *g_gpio_or |= cs;
}

/* at45 0x100006fc: shift one byte out and one byte in, MSB first */
unsigned char spi_xfer(int dev, unsigned char out)
{
    uint32_t miso = dev != 0 ? SPI_MISO_ENC : SPI_MISO_DEC;
    volatile uint32_t *in = g_gpio_or + GPIO0_IR_FROM_OR / 4;
    unsigned char val = 0;
    uint32_t v;
    int i;

    for (i = 0; i < 8; i++)
    {
        v = *g_gpio_or & ~SPI_SCK;
        *g_gpio_or = v;
        if (out & (0x80 >> i))
            v |= SPI_MOSI;
        else
            v &= ~SPI_MOSI;
        *g_gpio_or = v;
        *g_gpio_or = v | SPI_SCK;
        if (*in & miso)
            val |= 0x80 >> i;
    }
    return val;
}

/* at45 0x10000790 */
unsigned char at45_status(int dev)
{
    unsigned char status;

    spi_cs(dev, 1);
    spi_xfer(dev, AT45_CMD_STATUS);
    status = spi_xfer(dev, 0);
    spi_cs(dev, 0);
    return status;
}

/* gcc 4.2 kept the 2-iteration ID loop of at45_detect; stop gcc 14 peeling it */
int at45_detect(int dev) __attribute__((optimize("no-tree-ch")));

/* at45 0x100007f4: check the ID and set page_size from the status register */
int at45_detect(int dev)
{
    unsigned int id;
    int i;
    unsigned char status;

    spi_cs(dev, 1);
    spi_xfer(dev, AT45_CMD_ID);
    id = spi_xfer(dev, 0);
    for (i = 1; i <= 2; i++)
        id = (id << 8) | spi_xfer(dev, 0);
    spi_cs(dev, 0);
    if (id != AT45_ID)
    {
        printf("Invalid manufacturing data on AT45: 0x%06x\n", id);
        return -1;
    }
    status = at45_status(dev);
    if (status == AT45_STATUS_528)
    {
        page_size = 528;
        return 0;
    }
    if (status == AT45_STATUS_512)
    {
        page_size = 512;
        return 0;
    }
    printf("Invalid AT45 status register 0x%02x\n", status);
    return -1;
}

/* the page address bytes of a read/program command */
static inline __attribute__((always_inline)) void at45_page_addr(int dev, unsigned short page_num)
{
    if (page_size == 528)
    {
        spi_xfer(dev, page_num >> 6);
        spi_xfer(dev, (page_num << 2) & 0xFC);
    }
    else
    {
        spi_xfer(dev, page_num >> 7);
        spi_xfer(dev, (page_num << 1) & 0xFE);
    }
}

/* inlined into write_flash in the original (name from its assert) */
static inline __attribute__((always_inline))
int prog_page(int dev, unsigned short page_num, const unsigned char *data, unsigned short bytes)
{
    int i;
    int polls;

    AT45_ASSERT(bytes <= page_size, 323, "prog_page");
    AT45_ASSERT(page_num < 8192, 324, "prog_page");

    spi_cs(dev, 1);
    spi_xfer(dev, AT45_CMD_BUF1_WRITE);
    spi_xfer(dev, 0);
    spi_xfer(dev, 0);
    spi_xfer(dev, 0);
    for (i = 0; i < bytes; i++)
        spi_xfer(dev, data[i]);
    spi_cs(dev, 0);

    spi_cs(dev, 1);
    spi_xfer(dev, AT45_CMD_BUF1_PROGRAM);
    at45_page_addr(dev, page_num);
    spi_xfer(dev, 0);
    spi_cs(dev, 0);

    for (polls = 0; !(at45_status(dev) & AT45_STATUS_READY); )
        if (polls++ == AT45_PROGRAM_POLLS - 1)
            return -1;
    return 0;
}

/* at45 0x10000910 */
int write_flash(int dev, const char *file)
{
    int fd;
    struct stat st;
    off_t remaining;
    unsigned short page;
    unsigned short bytes;
    int got;
    int pct, last_pct;
    unsigned char buf[536];     /* INFERRED size (stack frame) */

    fd = open(file, O_RDONLY);
    if (fd < 0)
    {
        perror("open");
        printf("Failed to open file %s\n", file);
        return -1;
    }
    AT45_ASSERT(page_size > 0, 133, "write_flash");
    if (fstat(fd, &st) != 0)
    {
        perror("fstat");
        puts("Failed to get file info");
        return -1;
    }
    printf("Writing:    ");
    fflush(stdout);
    last_pct = 0xFFFF;
    page = 0;
    for (remaining = st.st_size; remaining > 0; remaining -= got)
    {
        pct = 100 * (st.st_size - remaining) / st.st_size;
        if (pct != last_pct)
        {
            printf("\b\b\b\b%3d%%", pct);
            fflush(stdout);
        }
        last_pct = pct;
        bytes = remaining <= (off_t)page_size ? (unsigned short)remaining : (unsigned short)page_size;
        got = read(fd, buf, bytes);
        if (got != bytes)
        {
            perror("read");
            puts("\nFailed to read file");
            return -1;
        }
        if (prog_page(dev, page, buf, got) != 0)
        {
            printf("\nFailed to program page %d\n", page);
            return -1;
        }
        page++;
    }
    puts("\nProgrammed successfully");
    return 0;
}

/* inlined into compare_flash in the original (name from its assert) */
static inline __attribute__((always_inline))
void read_page(int dev, unsigned short page_num, unsigned char *data)
{
    unsigned int i;

    AT45_ASSERT(page_num < 8192, 348, "read_page");
    spi_cs(dev, 1);
    spi_xfer(dev, AT45_CMD_READ);
    at45_page_addr(dev, page_num);
    spi_xfer(dev, 0);
    spi_xfer(dev, 0);           /* don't-care byte */
    for (i = 0; i < page_size; i++)
        data[i] = spi_xfer(dev, 0);
    spi_cs(dev, 0);
}

/* at45 0x10000ca0 */
int compare_flash(int dev, const char *file)
{
    int fd;
    struct stat st;
    off_t remaining;
    unsigned short page;
    unsigned short bytes;
    int got;
    int pct, last_pct;
    unsigned char filebuf[528];     /* INFERRED sizes (stack frame) */
    unsigned char flashbuf[548];

    fd = open(file, O_RDONLY);
    if (fd < 0)
    {
        perror("open");
        printf("Failed to open file %s\n", file);
        return -1;
    }
    AT45_ASSERT(page_size > 0, 186, "compare_flash");
    if (fstat(fd, &st) != 0)
    {
        perror("fstat");
        puts("Failed to get file info");
        return -1;
    }
    printf("Comparing:    ");
    fflush(stdout);
    last_pct = 0xFFFF;
    page = 0;
    for (remaining = st.st_size; remaining > 0; remaining -= got)
    {
        pct = 100 * (st.st_size - remaining) / st.st_size;
        if (pct != last_pct)
        {
            printf("\b\b\b\b%3d%%", pct);
            fflush(stdout);
        }
        last_pct = pct;
        bytes = remaining <= (off_t)page_size ? (unsigned short)remaining : (unsigned short)page_size;
        got = read(fd, filebuf, bytes);
        if (got != bytes)
        {
            perror("read");
            puts("\nFailed to read file");
            return -1;
        }
        read_page(dev, page, flashbuf);
        if (memcmp(filebuf, flashbuf, got) != 0)
        {
            printf("\nMismatch on page %u\n", page);
            return -1;
        }
        page++;
    }
    puts("\nCompared successfully");
    return 0;
}

/* at45 0x10000fec: main */
int main(int argc, char **argv)
{
    int fd;
    volatile uint8_t *gpio;
    const char *prog;
    const char *name;
    const char *slash;
    int dev;

    fd = open("/dev/mem", O_RDWR);
    if (fd < 0)
    {
        puts("FAILED to open /dev/mem");
        return -1;
    }
    gpio = mmap64(NULL, GPIO_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, GPIO_PHYS_BASE);
    if (gpio == MAP_FAILED)
    {
        perror("mmap");
        puts("FAILED to map GPIO register address space");
        return -1;
    }
    *(volatile uint32_t *)(gpio + GPIO0_TCR) |= 0xF9000000;
    *(volatile uint32_t *)(gpio + GPIO0_OR) = (*(volatile uint32_t *)(gpio + GPIO0_OR) | 0xF1000000)
                                              & ~0x08000000u;
    g_gpio_or = (volatile uint32_t *)(gpio + GPIO0_OR);

    prog = argv[0];
    slash = strrchr(prog, '/');
    name = slash != NULL ? slash + 1 : prog;

    if (strcmp(name, "write_sd_decoder_spi_flash") == 0)
    {
        if (argc != 2)
            goto usage;
        dev = 0;
        if (at45_detect(dev) != 0)
            return -1;
        goto do_write;
    }
    if (strcmp(name, "write_sd_encoder_spi_flash") == 0)
    {
        if (argc != 2)
            goto usage;
        dev = 1;
        if (at45_detect(dev) != 0)
            return -1;
        goto do_write;
    }
    if (strcmp(name, "compare_sd_decoder_spi_flash") == 0)
    {
        if (argc != 2)
            goto usage;
        dev = 0;
        if (at45_detect(dev) != 0)
            return -1;
        goto do_compare;
    }
    if (strcmp(name, "compare_sd_encoder_spi_flash") == 0)
    {
        if (argc != 2)
            goto usage;
        dev = 1;
        if (at45_detect(dev) != 0)
            return -1;
        goto do_compare;
    }
    printf("Unknown program function %s\n", name);
    return -1;

usage:
    printf("usage: %s filename\n", prog);
    return -1;

do_write:     /* one call shared by both devices, as in the original */
    return write_flash(dev, argv[1]);

do_compare:     /* one call shared by both devices, as in the original */
    return compare_flash(dev, argv[1]);
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* at45 0x100005b0 */
__do_global_dtors_aux()
/* at45 0x1000062c */
call___do_global_dtors_aux()
/* at45 0x10000648 */
frame_dummy()
/* at45 0x10000690 */
call_frame_dummy()
/* at45 0x10001224 */
__libc_csu_fini()
/* at45 0x10001234 */
__libc_csu_init()
/* at45 0x100014cc */
__do_global_ctors_aux()
/* at45 0x1000151c */
call___do_global_ctors_aux()
#endif
