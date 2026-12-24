/*
 * led_display - show a 3-bit status code on the card's front LEDs.
 * Reconstruction of /twc/led_display.arm (Cirrus i2Jr card, DM8148).
 *
 * usage: led_display [-f] 0-7      -f: flash (blink forever, 250 ms on / 250 ms off)
 * GPIO bank 0, physical 0x48032000: OE (0x134) bits 21..23 cleared; for bit n of the value
 * GPIO0[21+n] is written to CLEARDATAOUT (0x190) when the bit is 1 (LED on: active low) and
 * to SETDATAOUT (0x194) when it is 0. Flash mode turns all three off (SET 0xE00000) between.
 * Codes used by the scripts: 7 = dispatcher running / factory test done (run_dispatcher,
 * factory_test), -f 7 = dispatcher exited, 5 = PWM/contact-closure test running,
 * -f 4 PWM test failed, -f 5 contact closure failed, 6 / -f 6 Ethernet test running / failed.
 */
#include <iostream>
#include <sstream>
#include <string>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define GPIO0_PHYS          0x48032000
#define GPIO_OE             0x134
#define GPIO_CLEARDATAOUT   0x190
#define GPIO_SETDATAOUT     0x194
#define LED_SHIFT           21
#define LED_MASK            (7u << LED_SHIFT)     /* OE &= 0xFF1FFFFF, SET 0xE00000 */

/* @0x904C */
static void usage(const char *prog)
{
    std::cout << "usage: " << prog << " [-f] 0-7" << std::endl;
}

/* @0x9180 */
int main(int argc, char **argv)
{
    int flash;
    int argi;

    if (argc != 2 && argc != 3) {
        usage(argv[0]);
        return -1;
    }
    if (argc == 3) {
        if (strcmp(argv[1], "-f") != 0) {
            usage(argv[0]);
            return -1;
        }
        flash = 1;
        argi = 2;
    } else {
        flash = 0;
        argi = 1;
    }

    std::istringstream iss(argv[argi]);
    int value = -1;
    iss >> value;
    if (iss.fail() || (unsigned int)value > 7) {
        std::cout << "Value \"" << argv[argi] << "\" must be 0-7" << std::endl;
        usage(argv[0]);
        return -1;
    }

    int fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        perror("open /dev/mem");
        return -1;
    }
    volatile unsigned int *gpio =
        (volatile unsigned int *)mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, GPIO0_PHYS);
    if (gpio == (volatile unsigned int *)MAP_FAILED) {
        perror("mmap relay regs");          /* sic: message copied from bypass */
        return -1;
    }
    gpio[GPIO_OE / 4] &= ~LED_MASK;
    for (;;) {
        for (unsigned int bit = 0; bit < 3; bit++) {
            if ((value >> bit) & 1)
                gpio[GPIO_CLEARDATAOUT / 4] = 1u << (bit + LED_SHIFT);
            else
                gpio[GPIO_SETDATAOUT / 4] = 1u << (bit + LED_SHIFT);
        }
        if (!flash)
            break;
        usleep(250000);
        gpio[GPIO_SETDATAOUT / 4] = LED_MASK;
        usleep(250000);
    }
    std::cout << "Done" << std::endl;
    std::cout.flush();
    return 0;
}

/* @0x9878 (weak instance of the library destructor emitted for the istringstream) */
/* std::stringbuf::~stringbuf( */
