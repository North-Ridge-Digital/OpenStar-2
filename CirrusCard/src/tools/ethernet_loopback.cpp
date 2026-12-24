/*
 * ethernet_loopback - factory test of the Ethernet port via the PHY's internal loopback.
 * Reconstruction of /twc/ethernet_loopback.arm (Cirrus i2Jr card, DM8148).
 *
 * Runs `ethtool -t eth0` and scans its output for "The test result is PASS" / "...FAIL".
 * Exit 0 on PASS, -1 otherwise (factory_test then flashes LED pattern 6).
 */
#include <iostream>
#include <stdio.h>
#include <string.h>

/* @0x880C */
int main(int argc, char **argv)
{
    FILE *fp;
    char line[1000];

    std::cout << "Testing Ethernet Port with PHY (internal) loopback " << std::endl;
    std::cout.flush();
    fp = popen("ethtool -t eth0", "r");
    if (fp == NULL)
        return -1;
    while (fgets(line, 1000, fp) != NULL) {
        if (strstr(line, "The test result is PASS") != NULL) {
            std::cout << "Ethernet Test passed" << std::endl;
            std::cout.flush();
            return 0;           /* defect: pipe not pclose()d on success */
        }
        if (strstr(line, "The test result is FAIL") != NULL) {
            std::cout << "Ethernet Test failed" << std::endl;
            std::cout.flush();
            break;
        }
    }
    pclose(fp);
    return -1;
}
