/*
 * sdPll.c - dump/program the clock synthesizers of the SD decoder and SD encoder boards.
 *
 *   sdPll cmd...                   each cmd is 'd' (decoder: /dev/i2c-0) or any other
 *                                  letter (encoder: /dev/i2c-1) followed by
 *     d      dump registers 0x00..0x1A          p      program the board's table
 *     ps     program with outputs held off      dis    disable outputs (regs 19..24)
 *     ee     program EEPROM (reg 26 bit 7 pulse) pd     program the defaults table
 *     pwrdn  power down (reg 10 low nibble cleared)
 * e.g. "sdPll dd ep". Prints "PLL utility" on stderr first; an argument starting with
 * '-' or an unknown command prints the usage and exits 1; otherwise exit 0 (failures are
 * only reported on stderr).
 *
 * Reconstructed from /twc/utils/sdPll (decoder and encoder copies byte-identical;
 * 10304 bytes, sha256 3e0b7bbe2b34...). Stripped original: names INFERRED; each function
 * carries its address. The original was compiled without optimisation (-O0: every
 * function keeps a frame pointer and spills its arguments); utils.mk builds this file
 * at -O0 too.
 *
 * Devices: plain read()/write() on the i2c-dev node after ioctl I2C_SLAVE (0x703); the
 * chip is searched at 7-bit addresses 0x69, 0x6A, 0x68, 0x6B (first that answers a
 * register-0 read). Register access protocol: one-byte read/write send the register
 * number with bit 7 set (0x80 | reg); block writes send reg, count, data. The tables are
 * register images starting at register 1 (24 bytes for the decoder, 26 for the encoder
 * and the defaults); bit 3 of registers 19..24 is the output enable. The part is not
 * named in the binary.
 *
 * Not called by the run scripts (the "BOARD_ID=SD ..." boards).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

struct pll_dev
{
    int fd;
    const char *name;               /* "Dec" / "Enc" */
    const unsigned char *cfg;       /* register image from register 1 */
    int cfg_len;
    const unsigned char *addrs;     /* I2C addresses to probe */
    int naddrs;
    int addr;                       /* address found by pll_find */
};

static const unsigned char dec_cfg[24] =
{
    0x01, 0x0a, 0x00, 0x5b, 0xf4, 0xa2, 0xe1, 0x00, 0x30, 0x2f, 0x52, 0x24,
    0x05, 0x0a, 0x02, 0x02, 0x0a, 0x0a, 0x38, 0x39, 0x3a, 0x33, 0x3c, 0x35
};
static const unsigned char dec_addrs[4] = { 0x69, 0x6a, 0x68, 0x6b };
static const unsigned char enc_cfg[26] =
{
    0x78, 0xdd, 0x26, 0xe1, 0x00, 0xd0, 0x01, 0x01, 0x00, 0x1e, 0x48, 0x02, 0x01,
    0x01, 0x01, 0x03, 0x0a, 0x01, 0x38, 0x38, 0x38, 0x3b, 0x3c, 0x38, 0x00, 0x1b
};
static const unsigned char enc_addrs[4] = { 0x69, 0x6a, 0x68, 0x6b };
static const unsigned char default_cfg[26] =
{
    0x01, 0x08, 0x00, 0x1b, 0xfa, 0xe0, 0x77, 0x40, 0x59, 0x80, 0x09, 0x09, 0x0a,
    0x14, 0x08, 0x09, 0x20, 0x04, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x09, 0x1b
};

#define PLL_NREGS           27
#define PLL_REG_OUT_FIRST   19
#define PLL_REG_OUT_LAST    24
#define PLL_OUT_ENABLE      0x08
#define PLL_REG_POWER       10
#define PLL_REG_EEPROM      26

/* sdPll 0x10000760 */
void usage(const char *msg)
{
    if (msg != NULL)
        printf("%s", msg);
    puts("\nUsage:\nsdPll  \n"
         "       dd/ed         - Decoder/Encoder Dump\n"
         "       dp/ep         - Decoder/Encoder Program\n"
         "       dps/eps       - Decoder/Encoder Program.  Smooth start\n"
         "       ddis/edis     - Decoder/Encoder Disable outputs\n"
         "       dee/eee       - Decoder/Encoder Program EEPROM\n"
         "       dpd/epd       - Decoder/Encoder Program defaults\n"
         "       epwrdn/dpwrdn - Decoder/Encoder Power donw");
}

/* sdPll 0x100007b8: write len bytes from reg on (reg, count, data) */
int pll_write_block(struct pll_dev *dev, int reg, const unsigned char *data, int len)
{
    unsigned char buf[60];      /* INFERRED size: 60 bytes of frame before the spills */

    buf[0] = reg;
    buf[1] = len;
    memcpy(buf + 2, data, len);
    if (write(dev->fd, buf, len + 2) < 0)
    {
        fprintf(stderr, "Block  write failed\n");
        return -1;
    }
    return 0;
}

/* sdPll 0x100008a0 */
int pll_write_byte(struct pll_dev *dev, int reg, unsigned char val)
{
    unsigned char buf[2];

    buf[0] = reg + 0x80;
    buf[1] = val;
    if (write(dev->fd, buf, 2) < 0)
    {
        fprintf(stderr, "One byte write failed\n");
        return -1;
    }
    return 0;
}

/* sdPll 0x10000964: clear the output enables of registers 19..24 */
void pll_disable_outputs(struct pll_dev *dev, const unsigned char *cfg)
{
    int reg;

    for (reg = PLL_REG_OUT_FIRST; reg <= PLL_REG_OUT_LAST; reg++)
        pll_write_byte(dev, reg, cfg[reg - 1] & ~PLL_OUT_ENABLE);
}

/* sdPll 0x100009f0: not called */
int pll_read_block(struct pll_dev *dev, int reg, void *data, int len)
{
    unsigned char buf[12];

    buf[0] = reg;
    if (write(dev->fd, buf, 1) < 0)
    {
        fprintf(stderr, "Set reg no write failed\n");
        return -1;
    }
    if (read(dev->fd, data, len) < 0)
    {
        fprintf(stderr, "N byte read failed\n");
        return -1;
    }
    return 0;
}

/* sdPll 0x10000b00 */
int pll_read_byte(struct pll_dev *dev, int reg, unsigned char *val, int quiet)
{
    unsigned char buf[12];

    buf[0] = reg + 0x80;
    if (write(dev->fd, buf, 1) < 0)
    {
        if (!quiet)
            fprintf(stderr, "Set reg no write failed\n");
        return -1;
    }
    if (read(dev->fd, buf + 1, 1) < 0)
    {
        fprintf(stderr, "One byte read failed\n");
        return -1;
    }
    *val = buf[1];
    return 0;
}

/* sdPll 0x10000c34: registers 0x00..0x1A, 16 per line */
int pll_dump(struct pll_dev *dev)
{
    int reg;
    int n;
    int col;
    unsigned char val[16];

    col = 0;
    n = PLL_NREGS;
    reg = 0;
    while (n != 0)
    {
        if (pll_read_byte(dev, reg, val, 0) < 0)
            return -1;
        if (col == 0)
            printf("%02X:", reg);
        printf(" %02X", val[0]);
        reg++;
        n--;
        if (++col > 15)
        {
            col = 0;
            putchar('\n');
        }
    }
    if (col != 0)
        putchar('\n');
    return 0;
}

/* sdPll 0x10000d68: select the first address whose register 0 can be read */
int pll_find(struct pll_dev *dev)
{
    int addr;
    int i;
    unsigned char val[8];

    for (i = 0; ; i++)
    {
        if (dev->naddrs <= i)
        {
            fprintf(stderr, "Can't find %s at any address\n", dev->name);
            return -1;
        }
        addr = dev->addrs[i];
        if (ioctl(dev->fd, I2C_SLAVE, addr) < 0)
        {
            fprintf(stderr, "Failed to set slave address\n");
            return -1;
        }
        if (pll_read_byte(dev, 0, val, 1) == 0)
            break;
    }
    if (dev->addr != addr)
        dev->addr = addr;
    return 0;
}

/* sdPll 0x10000ec4: "smooth start": outputs off, program, 100 ms, outputs on */
int pll_program_smooth(struct pll_dev *dev, const unsigned char *cfg, int len)
{
    int reg;
    int ret;
    unsigned char buf[56];

    buf[0] = 1;
    buf[1] = len;
    memcpy(buf + 2, cfg, len);
    for (reg = PLL_REG_OUT_FIRST; reg <= PLL_REG_OUT_LAST; reg++)
        buf[reg + 1] &= ~PLL_OUT_ENABLE;
    for (reg = PLL_REG_OUT_FIRST; reg <= PLL_REG_OUT_LAST; reg++)
        pll_write_byte(dev, reg, buf[reg + 1]);
    ret = write(dev->fd, buf, len + 2);
    if (ret < 0)
    {
        fprintf(stderr, "Block  write failed\n");
        return -1;
    }
    usleep(100000);
    pll_find(dev);
    for (reg = PLL_REG_OUT_FIRST; reg <= PLL_REG_OUT_LAST; reg++)
        pll_write_byte(dev, reg, buf[reg + 1] | PLL_OUT_ENABLE);
    return 0;
}

/* sdPll 0x100010b4 */
int pll_power_down(struct pll_dev *dev)
{
    unsigned char val[12];

    if (pll_read_byte(dev, PLL_REG_POWER, val, 1) < 0)
    {
        fprintf(stderr, "Read of reg 10 failed\n");
        return -1;
    }
    val[0] &= 0xF0;
    if (pll_write_byte(dev, PLL_REG_POWER, val[0]) < 0)
    {
        fprintf(stderr, "Write of reg 10 failed\n");
        return -1;
    }
    return 0;
}

/* sdPll 0x100011b8: copy the registers to the EEPROM (reg 26 bit 7: 0 then 1) */
int pll_program_eeprom(struct pll_dev *dev)
{
    unsigned char val[12];

    if (pll_read_byte(dev, PLL_REG_EEPROM, val, 1) < 0)
    {
        fprintf(stderr, "Read of reg 26 failed\n");
        return -1;
    }
    val[0] &= ~0x80;
    if (pll_write_byte(dev, PLL_REG_EEPROM, val[0]) < 0)
    {
        fprintf(stderr, "Write of reg 26 failed\n");
        return -1;
    }
    val[0] |= 0x80;
    if (pll_write_byte(dev, PLL_REG_EEPROM, val[0]) < 0)
    {
        fprintf(stderr, "Write of reg 26 failed\n");
        return -1;
    }
    return 0;
}

/* sdPll 0x10001328 */
int pll_close(struct pll_dev *dev)
{
    if (dev->fd >= 0)
    {
        close(dev->fd);
        dev->fd = -1;
    }
    return 0;
}

/* sdPll 0x1000138c */
int pll_open(struct pll_dev *dev, const char *path)
{
    if (dev->fd >= 0)
        return 0;
    dev->fd = open(path, O_RDWR);
    if (dev->fd < 0)
    {
        fprintf(stderr, "open returned %d\n", dev->fd);
        return -1;
    }
    return 0;
}

/* sdPll 0x10001444 */
void pll_init(struct pll_dev *dev, const char *name, const unsigned char *cfg, int cfg_len,
              const unsigned char *addrs, int naddrs)
{
    memset(dev, 0, sizeof(*dev));
    dev->fd = -1;
    dev->name = name;
    dev->cfg = cfg;
    dev->cfg_len = cfg_len;
    dev->addrs = addrs;
    dev->naddrs = naddrs;
}

/* sdPll 0x100014e0: main */
int main(int argc, char **argv)
{
    struct pll_dev *dev;
    const char *arg;
    const char *cmd;
    int i;
    struct pll_dev dec;
    struct pll_dev enc;
    struct pll_dev *sel;

    fprintf(stderr, "PLL utility\n");
    pll_init(&dec, "Dec", dec_cfg, sizeof(dec_cfg), dec_addrs, sizeof(dec_addrs));
    pll_init(&enc, "Enc", enc_cfg, sizeof(enc_cfg), enc_addrs, sizeof(enc_addrs));
    pll_open(&dec, "/dev/i2c-0");
    pll_open(&enc, "/dev/i2c-1");

    i = 1;
    if (argc <= 1)
    {
        usage(NULL);
        exit(1);
    }
    while (i < argc)
    {
        arg = argv[i++];
        if (*arg == '-')
        {
            usage("don't know option\n");
            exit(1);
        }
        if (*arg == 'd')
            sel = &dec;
        else
            sel = &enc;
        dev = sel;
        cmd = arg + 1;
        if (pll_find(dev) != 0)
            continue;
        if (strcmp(cmd, "d") == 0)
            pll_dump(dev);
        else if (strcmp(cmd, "p") == 0)
            pll_write_block(dev, 1, dev->cfg, dev->cfg_len);
        else if (strcmp(cmd, "ps") == 0)
            pll_program_smooth(dev, dev->cfg, dev->cfg_len);
        else if (strcmp(cmd, "dis") == 0)
            pll_disable_outputs(dev, dev->cfg);
        else if (strcmp(cmd, "ee") == 0)
            pll_program_eeprom(dev);
        else if (strcmp(cmd, "pd") == 0)
            pll_write_block(dev, 1, default_cfg, sizeof(default_cfg));
        else if (strcmp(cmd, "pwrdn") == 0)
            pll_power_down(dev);
        else
        {
            usage("don't know command\n");
            exit(1);
        }
    }
    pll_close(&dec);
    pll_close(&enc);
    return 0;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* sdPll 0x10000664 */
__do_global_dtors_aux()
/* sdPll 0x100006e0 */
call___do_global_dtors_aux()
/* sdPll 0x100006fc */
frame_dummy()
/* sdPll 0x10000744 */
call_frame_dummy()
/* sdPll 0x10001838 */
__libc_csu_fini()
/* sdPll 0x10001848 */
__libc_csu_init()
/* sdPll 0x10001ae0 */
__do_global_ctors_aux()
/* sdPll 0x10001b30 */
call___do_global_ctors_aux()
#endif
