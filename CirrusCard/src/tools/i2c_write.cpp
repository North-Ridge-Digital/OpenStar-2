/*
 * i2c_write - interactive I2C register/byte writer (factory/debug tool).
 * Reconstruction of /twc/i2c_write.arm (Cirrus i2Jr card, DM8148).
 *
 * usage: i2c_write [device [count]]      device defaults to /dev/i2c-1
 *   prompts "Enter i2c addr: 0x"
 *   count == 0 (default): prompts register and value, SMBus write-byte-data
 *   count  > 0: prompts min(count, 8) bytes ("Enter next value: 0x") and write()s them raw.
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include "compat/i2c_smbus_inline.h"

/* @0x86C0 */
int main(int argc, char **argv)
{
    const char *device;
    int count;
    int fd;
    char line[16];
    unsigned int addr;
    unsigned int reg;
    unsigned int value;
    unsigned char buf[8];
    int i;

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
        ssize_t written;

        if (count > 8)
            count = 8;
        for (i = 0; i < count; i++) {
            printf("Enter next value: 0x");
            fflush(stdout);
            fgets(line, 16, stdin);
            reg = 0xFFFF;               /* the original reuses the register slot (sp+0x58) */
            if (sscanf(line, "%x\n", &reg) != 1 || reg > 0xFF) {
                printf("Invalid byte value %s\n", line);
                return -1;
            }
            buf[i] = reg;
        }
        written = write(fd, buf, count);
        if (written != count)
            printf("write returned %d\n", written);
    } else {
        printf("Enter i2c reg: 0x");
        fflush(stdout);
        fgets(line, 16, stdin);
        reg = 0xFFFF;
        /* defect: re-checks addr instead of reg */
        if (sscanf(line, "%x\n", &reg) != 1 || addr > 0xFF) {
            printf("Invalid i2c register %s\n", line);
            return -1;
        }
        printf("Enter value: 0x");
        fflush(stdout);
        fgets(line, 16, stdin);
        value = 0xFFFF;
        if (sscanf(line, "%x\n", &value) != 1 || value > 0xFF) {
            printf("Invalid byte value %s\n", line);
            return -1;
        }
        if (i2c_smbus_write_byte_data(fd, reg, value) != 0) {
            perror("i2c_smbus_write_byte_data");
            puts("FAILED to write byte");
            return -1;
        }
    }
    close(fd);
    return 0;
}
