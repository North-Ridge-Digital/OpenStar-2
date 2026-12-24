/*
 * i2c_read - interactive I2C register/byte reader (factory/debug tool).
 * Reconstruction of /twc/i2c_read.arm (Cirrus i2Jr card, DM8148).
 *
 * usage: i2c_read [device [count]]       device defaults to /dev/i2c-1
 *   prompts "Enter i2c addr: 0x" (slave address, <= 0xFF)
 *   count == 0 (default): prompts "Enter i2c reg: 0x" and does an SMBus read-byte-data
 *   count  > 0: plain read() of min(count, 8) bytes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include "compat/i2c_smbus_inline.h"

/* @0x86F4 */
int main(int argc, char **argv)
{
    const char *device;
    int count;
    int fd;
    char line[16];
    unsigned int addr;
    int reg;
    unsigned char buf[8];

    if (argc < 2) {
        device = "/dev/i2c-1";
        count = 0;
    } else {
        device = argv[1];
        if (argc == 2)
            count = 0;
        else
            count = strtol(argv[2], NULL, 10);
    }
    fd = open(device, O_RDWR);
    if (fd < 0) {
        perror("open");
        printf("Failed to open %s\n", device);
        return -1;
    }
    printf("Enter i2c addr: 0x");
    fflush(stdout);
    fgets(line, 16, stdin);
    addr = 0xFFFF;
    if (sscanf(line, "%x\n", &addr) != 1 || addr > 0xFF) {
        printf("Invalid i2c address %s\n", line);
        return -1;
    }
    if (ioctl(fd, I2C_SLAVE, addr) < 0) {
        perror("ioctl I2C_SLAVE");
        puts("Failed to set i2c address");
        return -1;
    }
    if (count != 0) {
        ssize_t got, i;

        if (count > 8)
            count = 8;
        got = read(fd, buf, count);
        if (got != count)
            printf("read returned %d\n", got);
        printf("Data is");
        for (i = 0; i < got; i++)
            printf(" 0x%x", buf[i]);
        printf("\n");         /* gcc emits putchar('\n') */
    } else {
        printf("Enter i2c reg: 0x");
        fflush(stdout);
        fgets(line, 16, stdin);
        reg = 0xFFFF;
        /* defect: re-checks addr instead of reg, so an out-of-range register is not rejected */
        if (sscanf(line, "%x\n", &reg) != 1 || addr > 0xFF) {
            printf("Invalid i2c register %s\n", line);
            return -1;
        }
        printf("Data is 0x%x\n", i2c_smbus_read_byte_data(fd, reg));
    }
    close(fd);
    return 0;
}
