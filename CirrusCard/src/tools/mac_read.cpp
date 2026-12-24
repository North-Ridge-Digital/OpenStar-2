/*
 * mac_read - print the Ethernet MAC address stored in the board EEPROM.
 * Reconstruction of /twc/mac_read.arm (Cirrus i2Jr card, DM8148).
 *
 * Device: /dev/i2c-1, slave 0x50 (EEPROM), SMBus I2C-block read of 6 bytes at offset 0x02
 * (offset 0x00 holds the 16-bit EEPROM layout version written by mac_write).
 * Output "xx:xx:xx:xx:xx:xx\n"; /etc/init.d/rcS captures it as MAC_ADDR.
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "compat/i2c_smbus_inline.h"

#define I2C_DEVICE     "/dev/i2c-1"
#define EEPROM_ADDR    0x50
#define EEPROM_MAC_REG 0x02

/* @0x85A0 */
int main(int argc, char **argv)
{
    int fd;
    unsigned char mac[6] = { 0 };    /* three zeroed halfwords in the original ({0,...,0} becomes a memcpy) */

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
    if (i2c_smbus_read_i2c_block_data(fd, EEPROM_MAC_REG, 6, mac) != 6) {
        perror("i2c read");
        fprintf(stderr, "Failed to read i2c data\n");
        return -1;
    }
    printf("%02x:%02x:%02x:%02x:%02x:%02x\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    close(fd);
    return 0;
}
