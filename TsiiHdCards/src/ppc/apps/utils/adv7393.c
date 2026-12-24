/*
 * adv7393.c - initialise the ADV7393 video encoder (DAC) over I2C.
 *
 *   adv7393                        (no arguments) prints "ADV7393 configured", exit 0;
 *                                  -1 (255) if the bus cannot be opened/addressed, and
 *                                  _exit(-1) on the first failed register write
 *
 * Reconstructed from /twc/utils/adv7393 (decoder and encoder copies byte-identical;
 * 4648 bytes, sha256 22a74cb93eed...). Stripped original: names INFERRED; each function
 * carries its address.
 *
 * Device: /dev/i2c-1, slave 0x2A (7-bit; 0x54 in 8-bit notation), SMBus byte-data
 * writes (ioctl I2C_SMBUS 0x720, the lm-sensors i2c-dev.h inline
 * i2c_smbus_write_byte_data, hence its name in the perror text). Sequence:
 *   0x17 <= 0x02   software reset; then 200 ms
 *   0x00 <= 0x10   0x01 <= 0x00   0x80 <= 0x10   0x82 <= 0xCB
 * (register meanings per the ADV7393 data sheet: power mode / DAC enables, mode select,
 * SD mode registers 1 and 2; INFERRED, the binary has only the numbers).
 *
 * Not called by the run scripts (the DaVinci side normally drives the encoder).
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

#define ADV7393_I2C_DEV     "/dev/i2c-1"
#define ADV7393_I2C_ADDR    0x2A

static int g_i2c_fd = -1;       /* .data */

/* adv7393 0x100005b0 */
void adv7393_write(unsigned char reg, unsigned char val)
{
    union i2c_smbus_data data;
    struct i2c_smbus_ioctl_data args;

    data.byte = val;
    args.read_write = I2C_SMBUS_WRITE;
    args.command = reg;
    args.size = I2C_SMBUS_BYTE_DATA;
    args.data = &data;
    if (ioctl(g_i2c_fd, I2C_SMBUS, &args) != 0)
    {
        perror("i2c_smbus_write_byte_data");
        printf("FAILED to write reg 0x%x\n", reg);
        _exit(-1);
    }
}

/* adv7393 0x1000063c: main */
int main(void)
{
    g_i2c_fd = open(ADV7393_I2C_DEV, O_RDWR);
    if (g_i2c_fd < 0)
    {
        perror("open");
        printf("Failed to open %s\n", ADV7393_I2C_DEV);
        return -1;
    }
    if (ioctl(g_i2c_fd, I2C_SLAVE, ADV7393_I2C_ADDR) < 0)
    {
        perror("ioctl I2C_SLAVE");
        puts("Failed to set i2c address");
        return -1;
    }
    adv7393_write(0x17, 0x02);
    usleep(200000);
    adv7393_write(0x00, 0x10);
    adv7393_write(0x01, 0x00);
    adv7393_write(0x80, 0x10);
    adv7393_write(0x82, 0xCB);
    puts("ADV7393 configured");
    close(g_i2c_fd);
    return 0;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* adv7393 0x100004b4 */
__do_global_dtors_aux()
/* adv7393 0x10000530 */
call___do_global_dtors_aux()
/* adv7393 0x1000054c */
frame_dummy()
/* adv7393 0x10000594 */
call_frame_dummy()
/* adv7393 0x10000744 */
__libc_csu_fini()
/* adv7393 0x10000754 */
__libc_csu_init()
/* adv7393 0x100009ec */
__do_global_ctors_aux()
/* adv7393 0x10000a3c */
call___do_global_ctors_aux()
#endif
