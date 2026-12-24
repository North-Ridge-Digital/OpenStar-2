/*
 * bypass - switch the video bypass relays.
 * Reconstruction of /twc/bypass.arm (Cirrus i2Jr card, DM8148).
 *
 * usage: bypass 0|1
 *   1 = bypass (relays drop: the input video passes straight through) - run by
 *       /twc/run_dispatcher after dispatcher.arm exits;
 *   0 = relays energised (the card's output is on air) - run by /twc/factory_test.
 * GPIO bank 0, physical 0x48032000: OE (0x134) bits 18,19 cleared (outputs), then the pair
 * 0xC0000 is written to CLEARDATAOUT (0x190) for "1" or SETDATAOUT (0x194) for "0".
 */
#include <iostream>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define GPIO0_PHYS          0x48032000      /* mmap offset 1208164352 */
#define GPIO_OE             0x134
#define GPIO_CLEARDATAOUT   0x190
#define GPIO_SETDATAOUT     0x194
#define RELAY_BITS          0x000C0000      /* GPIO0[18] | GPIO0[19] */

/* @0x8894 */
static void usage(const char *prog)
{
    std::cout << "usage: " << prog << " 0|1" << std::endl;
}

/* @0x89C8 */
int main(int argc, char **argv)
{
    int bypass;
    int fd;
    volatile unsigned int *gpio;

    if (argc != 2) {
        usage(argv[0]);
        return -1;
    }
    if (strcmp(argv[1], "0") == 0)
        bypass = 0;
    else if (strcmp(argv[1], "1") == 0)
        bypass = 1;
    else {
        usage(argv[0]);
        return -1;
    }
    std::cout << "Opening device" << std::endl;
    std::cout.flush();
    fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        perror("open /dev/mem");
        return -1;
    }
    std::cout << "Mapping" << std::endl;
    std::cout.flush();
    gpio = (volatile unsigned int *)mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, GPIO0_PHYS);
    if (gpio == (volatile unsigned int *)MAP_FAILED) {
        perror("mmap relay regs");
        return -1;
    }
    std::cout << "Bypassing" << std::endl;
    std::cout.flush();
    gpio[GPIO_OE / 4] &= ~RELAY_BITS;
    if (bypass)
        gpio[GPIO_CLEARDATAOUT / 4] = RELAY_BITS;
    else
        gpio[GPIO_SETDATAOUT / 4] = RELAY_BITS;
    std::cout << "Done" << std::endl;
    std::cout.flush();
    return 0;
}
