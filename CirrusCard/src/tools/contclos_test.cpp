/*
 * contclos_test - factory test of the contact-closure output/input pair.
 * Reconstruction of /twc/contclos_test.arm (Cirrus i2Jr card, DM8148).
 *
 * sysfs GPIOs (gpiolib numbering, 32 per bank):
 *   gpio106 (GPIO3[10]) - test-fixture present: '0' = no loopback fixture, test skipped
 *   gpio25  (GPIO0[25]) - contact-closure output (driven)
 *   gpio24  (GPIO0[24]) - contact-closure input (read back)
 * Drives gpio25 to 1 and expects gpio24 = '0', then drives 0 and expects '1' (the input is
 * inverted through the fixture). Exit 0 = passed or not testable, -1 = failed.
 * All sysfs access goes through system("echo ...") / popen("cat ...").
 */
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>

/* @0x8960 */
int main(int argc, char **argv)
{
    struct stat st106, st24, st25;      /* three separate buffers in the original frame */
    FILE *fp;
    char present;
    int failed;

    if (stat("/sys/class/gpio/gpio106", &st106) != 0)
        system("echo 106 > /sys/class/gpio/export");
    fp = popen("cat /sys/class/gpio/gpio106/value", "r");
    present = fgetc(fp);
    pclose(fp);
    usleep(1000000);
    if (stat("/sys/class/gpio/gpio24", &st24) != 0)
        system("echo 24 > /sys/class/gpio/export");
    if (stat("/sys/class/gpio/gpio25", &st25) != 0)
        system("echo 25 > /sys/class/gpio/export");
    system("echo 'out' > /sys/class/gpio/gpio25/direction");
    std::cout << "Testing Contact Closure " << std::endl;
    std::cout.flush();

    system("echo 1 > /sys/class/gpio/gpio25/value");
    usleep(10000);
    fp = popen("cat /sys/class/gpio/gpio24/value", "r");
    if (present == '0') {
        pclose(fp);
        usleep(1000000);
        system("echo 0 > /sys/class/gpio/gpio25/value");
        usleep(10000);
        popen("cat /sys/class/gpio/gpio24/value", "r");     /* defect: result discarded, stream leaked */
        std::cout << "Contact Closure can not be tested" << std::endl;
        std::cout.flush();
        return 0;
    }
    /* INFERRED: written with the second half duplicated in both branches; the original
       repeats pclose..popen in each arm (same code as a single `failed` flag would give
       if gcc threaded it, which this toolchain does not do) */
    if (fgetc(fp) == '0') {
        pclose(fp);
        usleep(1000000);
        system("echo 0 > /sys/class/gpio/gpio25/value");
        usleep(10000);
        fp = popen("cat /sys/class/gpio/gpio24/value", "r");
        failed = 0;
    } else {
        /* defect: prints the NEXT character of the sysfs file (normally '\n' = 10) in hex,
           not the value that failed */
        std::cout << "gpio_reg 0x" << std::hex << fgetc(fp) << std::endl;
        std::cout.flush();
        pclose(fp);
        usleep(1000000);
        system("echo 0 > /sys/class/gpio/gpio25/value");
        usleep(10000);
        fp = popen("cat /sys/class/gpio/gpio24/value", "r");
        failed = 1;
    }
    if (fgetc(fp) != '1') {
        std::cout << "gpio_reg 0x" << std::hex << fgetc(fp) << std::endl;
        std::cout.flush();
        failed = 1;
    }
    pclose(fp);
    if (failed) {
        std::cout << "Contact closure test failed" << std::endl;
        std::cout.flush();
        return -1;
    }
    std::cout << "Contact Closure test passed" << std::endl;
    std::cout.flush();
    return 0;
}

/* @0x8F78 (out-of-line copy of the inline library manipulator; no source of its own) */
/* std::hex( */
