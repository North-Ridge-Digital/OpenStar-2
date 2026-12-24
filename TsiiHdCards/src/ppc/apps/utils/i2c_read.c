/*
 * i2c_read.c - interactive I2C read: one SMBus register byte, or n raw bytes.
 *
 *   i2c_read [device [n]]          device default /dev/i2c-0. Prompts "Enter i2c addr:
 *                                  0x" (hex, <= 0xff), then
 *                                  n == 0 (default): "Enter i2c reg: 0x", prints
 *                                    "Data is 0x%x" (SMBus read byte data; -1 = failed)
 *                                  n != 0: plain read() of min(n, 8) bytes, prints
 *                                    "Data is 0x.. 0x.."
 * Exit status 0, -1 (255) on errors.
 *
 * Reconstructed from /twc/utils/i2c_read (decoder and encoder copies byte-identical;
 * 5816 bytes, sha256 dfa9ee530b2f...). Stripped original: names INFERRED; each function
 * carries its address. ioctls: I2C_SLAVE (0x703), I2C_SMBUS (0x720, the lm-sensors
 * i2c-dev.h inline i2c_smbus_read_byte_data). Not called by any script.
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

/* i2c_read 0x100006b4: main */
int main(int argc, char **argv)
{
    const char *dev;
    int count;
    int fd;
    int n;
    int got;
    int i;
    unsigned int addr;
    unsigned int reg;
    int val;
    unsigned char buf[8];
    char line[16];
    union i2c_smbus_data data;
    struct i2c_smbus_ioctl_data args;

    if (argc <= 1)
    {
        dev = "/dev/i2c-0";
        count = 0;
    }
    else
    {
        dev = argv[1];
        count = 0;
        if (argc != 2)
            count = atoi(argv[2]);
    }

    fd = open(dev, O_RDWR);
    if (fd < 0)
    {
        perror("open");
        printf("Failed to open %s\n", dev);
        return -1;
    }

    printf("Enter i2c addr: 0x");
    fflush(stdout);
    fgets(line, 16, stdin);
    addr = 0xFFFF;
    if (sscanf(line, "%x\n", &addr) != 1 || addr > 0xFF)
    {
        printf("Invalid i2c address %s\n", line);
        return -1;
    }
    if (ioctl(fd, I2C_SLAVE, addr) < 0)
    {
        perror("ioctl I2C_SLAVE");
        puts("Failed to set i2c address");
        return -1;
    }

    if (count != 0)
    {
        n = count > 8 ? 8 : count;
        got = read(fd, buf, n);
        if (n != got)
            printf("read returned %d\n", got);
        printf("Data is");
        for (i = 0; i < got; i++)
            printf(" 0x%x", buf[i]);
        putchar('\n');
    }
    else
    {
        printf("Enter i2c reg: 0x");
        fflush(stdout);
        fgets(line, 16, stdin);
        reg = 0xFFFF;
        /* sic: tests the address again, so any register number passes */
        if (sscanf(line, "%x\n", &reg) != 1 || addr > 0xFF)
        {
            printf("Invalid i2c register %s\n", line);
            return -1;
        }
        args.read_write = I2C_SMBUS_READ;
        args.command = reg;
        args.size = I2C_SMBUS_BYTE_DATA;
        args.data = &data;
        val = -1;
        if (ioctl(fd, I2C_SMBUS, &args) == 0)
            val = data.byte;
        printf("Data is 0x%x\n", val);
    }
    close(fd);
    return 0;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* i2c_read 0x100005b8 */
__do_global_dtors_aux()
/* i2c_read 0x10000634 */
call___do_global_dtors_aux()
/* i2c_read 0x10000650 */
frame_dummy()
/* i2c_read 0x10000698 */
call_frame_dummy()
/* i2c_read 0x100009c4 */
__libc_csu_fini()
/* i2c_read 0x100009d4 */
__libc_csu_init()
/* i2c_read 0x10000c6c */
__do_global_ctors_aux()
/* i2c_read 0x10000cbc */
call___do_global_ctors_aux()
#endif
