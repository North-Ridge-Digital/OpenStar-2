/*
 * mac_write - program the Ethernet MAC address into the board EEPROM.
 * Reconstruction of /twc/mac_write.arm (Cirrus i2Jr card, DM8148).
 *
 * usage: mac_write [xx:xx:xx:xx:xx:xx]   (no argument: prompts "Enter mac addr: ")
 * Device: /dev/i2c-1, slave 0x50 (EEPROM).
 *   1. I2C-block write of the 16-bit EEPROM layout version 0x0001 (bytes 01 00) at offset 0x00,
 *   2. 250 ms pause (EEPROM page-write time),
 *   3. I2C-block write of the 6 MAC bytes at offset 0x02.
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "compat/i2c_smbus_inline.h"

#define I2C_DEVICE         "/dev/i2c-1"
#define EEPROM_ADDR        0x50
#define EEPROM_VERSION_REG 0x00
#define EEPROM_MAC_REG     0x02
#define EEPROM_VERSION     1        /* halfword stored at sp+0x86 = 1 */

/* @0x86E4 */
int main(int argc, char **argv)
{
    int fd;
    char line[32];
    unsigned char mac[6];
    unsigned short version;

    fd = open(I2C_DEVICE, O_RDWR);
    if (fd < 0) {
        perror("open");
        fprintf(stderr, "Failed to open %s\n", I2C_DEVICE);
        return -1;
    }
    if (argc == 1) {
        printf("Enter mac addr: ");
        fflush(stdout);
        fgets(line, 32, stdin);
        if (sscanf(line, "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx\n",
                   &mac[0], &mac[1], &mac[2], &mac[3], &mac[4], &mac[5]) != 6) {
            fprintf(stderr, "Invalid mac addr %s\n", line);
            return -1;
        }
    } else if (argc == 2) {
        if (sscanf(argv[1], "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx\n",
                   &mac[0], &mac[1], &mac[2], &mac[3], &mac[4], &mac[5]) != 6) {
            fprintf(stderr, "Invalid mac addr %s\n", argv[1]);
            return -1;
        }
    }
    /* defect: with more than one argument mac[] is used uninitialised. */
    if (ioctl(fd, I2C_SLAVE, EEPROM_ADDR) < 0) {
        perror("ioctl I2C_SLAVE");
        fprintf(stderr, "Failed to set i2c address\n");
        return -1;
    }
    version = EEPROM_VERSION;
    if (i2c_smbus_write_i2c_block_data(fd, EEPROM_VERSION_REG, 2, (__u8 *)&version) != 0) {
        perror("i2c_smbus_write_i2c_block_data");
        fprintf(stderr, "FAILED to write eeprom version\n");
        return -1;
    }
    usleep(250000);
    if (i2c_smbus_write_i2c_block_data(fd, EEPROM_MAC_REG, 6, mac) != 0) {
        perror("i2c_smbus_write_i2c_block_data");
        fprintf(stderr, "FAILED to write mac addr\n");
        return -1;
    }
    close(fd);
    return 0;
}
