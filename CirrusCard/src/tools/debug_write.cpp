/*
 * debug_write - store the 32-bit "debug word" in the board EEPROM.
 * Reconstruction of /twc/debug_write.arm (Cirrus i2Jr card, DM8148).
 *
 * usage: debug_write [hexword]     (no argument: prompts "Enter debug value: 0x")
 * Device: /dev/i2c-1, slave 0x50 (EEPROM), SMBus I2C-block write of 4 bytes at offset 0x10.
 * Counterpart of debug_read; the value 1 makes /twc/run slow the PCIe link to gen 1.
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "compat/i2c_smbus_inline.h"

#define I2C_DEVICE       "/dev/i2c-1"
#define EEPROM_ADDR      0x50
#define EEPROM_DEBUG_REG 0x10

/* @0x86B4 */
int main(int argc, char **argv)
{
    int fd;
    char line[16];
    int value;

    fd = open(I2C_DEVICE, O_RDWR);
    if (fd < 0) {
        perror("open");
        fprintf(stderr, "Failed to open %s\n", I2C_DEVICE);
        return -1;
    }
    value = 0;
    if (argc == 1) {
        printf("Enter debug value: 0x");
        fflush(stdout);
        fgets(line, 16, stdin);
        if (sscanf(line, "%x\n", &value) != 1) {
            fprintf(stderr, "Invalid hex word %s\n", line);
            return -1;
        }
    } else if (argc == 2) {
        if (sscanf(argv[1], "%x", &value) != 1) {
            fprintf(stderr, "Invalid hex word %s\n", argv[1]);
            return -1;
        }
    }
    /* argc > 2: value stays 0 and 0 is written (no usage message). */
    if (ioctl(fd, I2C_SLAVE, EEPROM_ADDR) < 0) {
        perror("ioctl I2C_SLAVE");
        fprintf(stderr, "Failed to set i2c address\n");
        return -1;
    }
    if (i2c_smbus_write_i2c_block_data(fd, EEPROM_DEBUG_REG, 4, (__u8 *)&value) != 0) {
        perror("i2c_smbus_write_i2c_block_data");
        fprintf(stderr, "FAILED to write debug value\n");
        return -1;
    }
    close(fd);
    return 0;
}
