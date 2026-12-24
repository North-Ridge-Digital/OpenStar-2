/*
 * debug_read - print the 32-bit "debug word" stored in the board EEPROM.
 * Reconstruction of /twc/debug_read.arm (Cirrus i2Jr card, DM8148).
 *
 * Device: /dev/i2c-1, slave 0x50 (board EEPROM), SMBus I2C-block read of 4 bytes at EEPROM
 * offset 0x10. Output: "%08x\n" of the little-endian word. Used by /twc/run: a value of
 * "00000001" makes it touch /slow_pcie and run /twc/pcie_slow.arm (force PCIe gen 1).
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "compat/i2c_smbus_inline.h"

#define I2C_DEVICE       "/dev/i2c-1"
#define EEPROM_ADDR      0x50     /* main: ioctl(fd, I2C_SLAVE, 80) */
#define EEPROM_DEBUG_REG 0x10     /* command byte of the block read */

/* @0x85A0 */
int main(int argc, char **argv)
{
    int fd;
    int value;

    fd = open(I2C_DEVICE, O_RDWR);
    if (fd < 0) {
        perror("open");
        fprintf(stderr, "Failed to open %s\n", I2C_DEVICE);
        return -1;
    }
    if (ioctl(fd, I2C_SLAVE, EEPROM_ADDR) < 0) {
        perror("ioctl I2C_SLAVE");
        fprintf(stderr, "Failed to set i2c address\n");
        return -1;
    }
    value = 0;
    if (i2c_smbus_read_i2c_block_data(fd, EEPROM_DEBUG_REG, 4, (__u8 *)&value) != 4) {
        perror("i2c read");
        fprintf(stderr, "Failed to read i2c data\n");
        return -1;          /* defect: fd not closed (process exits anyway) */
    }
    printf("%08x\n", value);
    close(fd);
    return 0;
}
