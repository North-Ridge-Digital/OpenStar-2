/*
 * pll.c - program the clock synthesizer of the HD card (outputs Y2 and Y6) over I2C.
 *
 *   pll                            (no arguments) prints "Configuring PLL... Done";
 *                                  exit 0, or -1 (255) on the first failure
 *
 * Reconstructed from /twc/utils/pll (decoder and encoder copies byte-identical;
 * 5184 bytes, sha256 57f200641e93...). Stripped original: names INFERRED; each function
 * carries its address.
 *
 * Device: /dev/i2c-1, slave 0x6C (7-bit). SMBus transfers through ioctl I2C_SMBUS
 * (0x720), as the lm-sensors i2c-dev.h inlines (their names are in the perror texts):
 *   write byte data   reg 0x81 <= 0x04
 *   write block data  cmd 0x14, 12 bytes  (output Y2)
 *   write block data  cmd 0x34, 12 bytes  (output Y6)
 * The block contents are the two 12-byte tables in .rodata (copied to the stack). The
 * synthesizer part is not named in the binary.
 *
 * Not called by the run scripts.
 */
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

#define PLL_I2C_DEV     "/dev/i2c-1"
#define PLL_I2C_ADDR    0x6C

/* lm-sensors i2c-dev.h style SMBus helpers (inlined in the original, forced here) */
static inline __attribute__((always_inline)) int i2c_smbus_access(int fd, char rw, unsigned char cmd, int size,
                                   union i2c_smbus_data *data)
{
    struct i2c_smbus_ioctl_data args;

    args.read_write = rw;
    args.command = cmd;
    args.size = size;
    args.data = data;
    return ioctl(fd, I2C_SMBUS, &args);
}

static inline __attribute__((always_inline)) int i2c_smbus_write_byte_data(int fd, unsigned char cmd, unsigned char val)
{
    union i2c_smbus_data data;

    data.byte = val;
    return i2c_smbus_access(fd, I2C_SMBUS_WRITE, cmd, I2C_SMBUS_BYTE_DATA, &data);
}

static inline __attribute__((always_inline)) int i2c_smbus_write_block_data(int fd, unsigned char cmd, unsigned char len,
                                             const unsigned char *values)
{
    union i2c_smbus_data data;
    int i;

    if (len > 32)
        len = 32;
    for (i = 1; i <= len; i++)
        data.block[i] = values[i - 1];
    data.block[0] = len;
    return i2c_smbus_access(fd, I2C_SMBUS_WRITE, cmd, I2C_SMBUS_BLOCK_DATA, &data);
}

/* pll 0x10000614: main */
int main(void)
{
    const unsigned char y2_cfg[12] =
        { 0x6f, 0x02, 0x03, 0x03, 0xdb, 0x76, 0x72, 0x07, 0xdb, 0x76, 0x72, 0x07 };
    const unsigned char y6_cfg[12] =
        { 0x6f, 0x02, 0x09, 0x09, 0xc0, 0x04, 0x82, 0x07, 0xc0, 0x04, 0x82, 0x07 };
    int fd;

    fd = open(PLL_I2C_DEV, O_RDWR);
    if (fd < 0)
    {
        perror("open");
        puts("Failed to open /dev/i2c-1");
        return -1;
    }
    if (ioctl(fd, I2C_SLAVE, PLL_I2C_ADDR) < 0)
    {
        perror("ioctl I2C_SLAVE");
        puts("Failed to set i2c address");
        return -1;
    }

    printf("Configuring PLL... ");
    fflush(stdout);
    if (i2c_smbus_write_byte_data(fd, 0x81, 0x04) != 0)
    {
        perror("i2c_smbus_write_byte");
        puts("FAILED to write byte for reg 0x1");
        return -1;
    }
    if (i2c_smbus_write_block_data(fd, 0x14, sizeof(y2_cfg), y2_cfg) != 0)
    {
        perror("i2c_smbus_write_block_data");
        puts("FAILED to write block for Y2");
        return -1;
    }
    if (i2c_smbus_write_block_data(fd, 0x34, sizeof(y6_cfg), y6_cfg) != 0)
    {
        perror("i2c_smbus_write_block_data");
        puts("FAILED to write block for Y6");
        return -1;
    }
    puts("Done");
    close(fd);
    return 0;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* pll 0x10000518 */
__do_global_dtors_aux()
/* pll 0x10000594 */
call___do_global_dtors_aux()
/* pll 0x100005b0 */
frame_dummy()
/* pll 0x100005f8 */
call_frame_dummy()
/* pll 0x10000898 */
__libc_csu_fini()
/* pll 0x100008a8 */
__libc_csu_init()
/* pll 0x10000b40 */
__do_global_ctors_aux()
/* pll 0x10000b90 */
call___do_global_ctors_aux()
#endif
