/*
 * i2c_write.c - interactive I2C write: one SMBus register byte, or n raw bytes.
 *
 *   i2c_write [device [n]]         device default /dev/i2c-0. Prompts "Enter i2c addr:
 *                                  0x" (hex, <= 0xff), then
 *                                  n == 0 (default): "Enter i2c reg: 0x", "Enter value:
 *                                    0x", SMBus write byte data
 *                                  n != 0: min(n, 8) times "Enter next value: 0x", then
 *                                    one plain write() of those bytes
 * Exit status 0, -1 (255) on errors.
 *
 * Reconstructed from /twc/utils/i2c_write (decoder and encoder copies byte-identical;
 * 5816 bytes, sha256 22e547ac4dac...). Stripped original: names INFERRED; each function
 * carries its address. ioctls: I2C_SLAVE (0x703), I2C_SMBUS (0x720, the lm-sensors
 * i2c-dev.h inline i2c_smbus_write_byte_data). Not called by any script.
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

/* i2c_write 0x1000068c: main */
int main(int argc, char **argv)
{
    const char *dev;
    int count;
    int fd;
    int n;
    int put;
    int i;
    unsigned int addr;
    unsigned int reg;
    unsigned int val;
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
        for (i = 0; i < n; i++)
        {
            printf("Enter next value: 0x");
            fflush(stdout);
            fgets(line, 16, stdin);
            val = 0xFFFF;
            if (sscanf(line, "%x\n", &val) != 1 || val > 0xFF)
                goto bad_value;
            buf[i] = val;
        }
        put = write(fd, buf, n);
        if (n != put)
            printf("write returned %d\n", put);
        goto done;
    }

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
    printf("Enter value: 0x");
    fflush(stdout);
    fgets(line, 16, stdin);
    val = 0xFFFF;
    if (sscanf(line, "%x\n", &val) != 1 || val > 0xFF)
    {
bad_value:
        printf("Invalid byte value %s\n", line);
        return -1;
    }
    data.byte = val;
    args.read_write = I2C_SMBUS_WRITE;
    args.command = reg;
    args.size = I2C_SMBUS_BYTE_DATA;
    args.data = &data;
    if (ioctl(fd, I2C_SMBUS, &args) != 0)
    {
        perror("i2c_smbus_write_byte_data");
        puts("FAILED to write byte");
        return -1;
    }
done:
    close(fd);
    return 0;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* i2c_write 0x10000590 */
__do_global_dtors_aux()
/* i2c_write 0x1000060c */
call___do_global_dtors_aux()
/* i2c_write 0x10000628 */
frame_dummy()
/* i2c_write 0x10000670 */
call_frame_dummy()
/* i2c_write 0x10000a54 */
__libc_csu_fini()
/* i2c_write 0x10000a64 */
__libc_csu_init()
/* i2c_write 0x10000cfc */
__do_global_ctors_aux()
/* i2c_write 0x10000d4c */
call___do_global_ctors_aux()
#endif
