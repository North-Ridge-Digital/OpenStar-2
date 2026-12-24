/*
 * prcm_config_app - DM814x register peek/poke and canned PRCM/VENC set-ups.
 * Reconstruction of /twc/prcm_config_app.arm (Cirrus i2Jr card, DM8148).
 *
 * INFERRED: derived from TI's DM814x EZSDK "prcm_config_app" sample (version string 2.0.0.1,
 * IVAHD0 PRCM sequence, "Unkown" typo); TWC added the 'b'/'c'/'d' composite-video cases.
 *
 * usage: prcm_config_app a|p|s|t|r|w|b|c|d [addr [data]]
 *   a  device type from CONTROL_STATUS (0x48140040 bits 10:8: 0 TEST, 3 GP)
 *   p  print the IVAHD0 PRCM registers          s  power up IVAHD0 (PRCM sequence)
 *   r addr         read one register             w addr data  write, then read back
 *   t addr data    read, write, read back
 *   b  read SD_VENC 0x48105E00..0x48105F60, 0x481C51D4 and CONTROL 0x48140670 (DAC)
 *   c  program SD_VENC (0x48105E00..0x48105F60) for NTSC composite (CVBS) output
 *   d  read the PINCNTL registers 0x48140800..0x48140C34
 * Callers (/twc/run): "prcm_config_app.arm c" at start-up, and
 * "prcm_config_app.arm w 0x48100d04 0x04a50662" ("touch the CSC coeff to perfect the white balance").
 * Every access maps the 1 MB section containing the address and unmaps it again.
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

static int mem_fd;                              /* 0x11918 */
static volatile unsigned int *reg_virt;         /* 0x1191C - last mapped register address */

/* @0x85AC */
static void write_reg(unsigned int addr, unsigned int value)
{
    char *map;

    map = (char *)mmap(NULL, 0x100000, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, (addr >> 20) << 20);
    if (map == (char *)MAP_FAILED)
        printf("Could not map the register at addr: 0x%x \n", addr);   /* defect: writes anyway */
    *(volatile unsigned int *)(map + (addr & 0xFFFFF)) = value;
    reg_virt = (volatile unsigned int *)(map + (addr & 0xFFFFF));
    munmap(map, 0x100000);
}

/* @0x863C */
static unsigned int read_reg(unsigned int addr)
{
    char *map;
    unsigned int value;

    map = (char *)mmap(NULL, 0x100000, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, (addr >> 20) << 20);
    if (map == (char *)MAP_FAILED)
        printf("Could not map the register at addr: 0x%x \n", addr);   /* defect: reads anyway */
    value = *(volatile unsigned int *)(map + (addr & 0xFFFFF));
    reg_virt = (volatile unsigned int *)(map + (addr & 0xFFFFF));
    printf("\t\t\tPhy Addr : 0x%08x Data : 0x%08x\n", addr, value);
    munmap(map, 0x100000);
    return value;
}

/* @0x86D8 */
int main(int argc, char **argv)
{
    unsigned int addr, data, type, a;

    printf("DM814X %s version: %d.%d.%d.%d\n", argv[0], 2, 0, 0, 1);
    if (argc < 2) {
        printf("Usage: %s [a|p|s|t|r|w|b|c]\n", argv[0]);
        exit(1);
    }
    mem_fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (mem_fd == -1)
        puts("Could not open the mem file ");          /* continues anyway */

    switch (argv[1][0]) {
    case 'a':
        puts("DM814X Device Details");
        type = (read_reg(0x48140040) & 0x700) >> 8;
        printf("Device Type : ");
        if (type == 3)
            puts("GP");
        else if (type == 0)
            puts("TEST");
        else
            puts("Unkown");
        break;
    case 's':
        puts("Doing PRCM settings...");
        puts("\tPRCM for IVHD0 is in Progress, Please wait.....  ");
        write_reg(0x48180600, 2);                       /* CM_IVAHD0_CLKSTCTRL: SW_WKUP */
        while (read_reg(0x48180C04) != 0x37)            /* PM_IVAHD0_PWRSTST: ON */
            ;
        puts("\tPRCM for IVHD0 is Check Power is On, Please wait.....  ");
        write_reg(0x48180620, 2);                       /* CM_IVAHD0_IVAHD_CLKCTRL: enable */
        write_reg(0x48180624, 2);                       /* CM_IVAHD0_SL2_CLKCTRL: enable */
        while ((read_reg(0x48180600) & 0x100) == 0)     /* IVAHD0_GCLK active */
            ;
        puts("\tPRCM for IVHD0 is IVAHD0_GCLK is Active, Please wait.....  ");
        write_reg(0x48180C10, 3);                       /* RM_IVAHD0_RSTCTRL */
        while ((read_reg(0x48180C14) & 4) == 0)         /* RM_IVAHD0_RSTST */
            ;
        puts("\tPRCM for IVHD0 is Enable IVHD0 logic & SL2, Please wait.....  ");
        write_reg(0x58088000, 0xEAFFFFFE);              /* "b ." self-loop into IVAHD0 ICONT1 ITCM */
        write_reg(0x58098000, 0xEAFFFFFE);              /* ... and ICONT2 ITCM */
        write_reg(0x48180C10, 0);
        while (read_reg(0x48180C14) != 7)
            ;
        puts("\tPRCM for IVHD0 is Done Successfully  ");
        puts("PRCM Initialization completed ");
        break;
    case 'p':
        puts("PRCM settings");
        puts("\tPRCM for IVHD0 is in Progress, Please wait.....  ");
        read_reg(0x48180600);
        read_reg(0x48180620);
        read_reg(0x48180624);
        read_reg(0x48180C10);
        read_reg(0x58088000);
        read_reg(0x58098000);
        read_reg(0x48180C10);
        puts("\tPRCM for IVHD0 is Done Successfully  ");
        puts("\tPRCM Print completed ");
        break;
    case 't':
        if (argc < 4) {
            puts("Please enter read address");          /* sic: messages of 't' and 'r' swapped */
            exit(0);
        }
        addr = strtoul(argv[2], NULL, 0);
        data = strtoul(argv[3], NULL, 0);
        printf("Trying to test Addr: 0x%x data :0x%x\n", addr, data);
        puts("Before write");
        read_reg(addr);
        puts("Writing data");
        write_reg(addr, data);
        puts("After writing");
        read_reg(addr);
        break;
    case 'r':
        if (argc == 2) {
            puts("Please enter test address & size");
            exit(0);
        }
        addr = strtoul(argv[2], NULL, 0);
        printf("Trying to read Addr: 0x%x\n", addr);
        puts("read register");
        read_reg(addr);
        break;
    case 'w':
        if (argc < 4) {
            puts("Please enter write address & size");
            exit(0);
        }
        addr = strtoul(argv[2], NULL, 0);
        data = strtoul(argv[3], NULL, 0);
        printf("Trying to write Addr: 0x%x data :0x%x\n", addr, data);
        puts("Writing data");
        write_reg(addr, data);
        puts("After writing");
        read_reg(addr);
        break;
    case 'b':
        puts("\t ***** Read SD_VENC, DAC registers for CVBS Output ***** ");
        for (a = 0x48105E00; a != 0x48105F64; a += 4)
            read_reg(a);
        read_reg(0x481C51D4);
        read_reg(0x48140670);
        puts("\t ***** Successfully read registers for Composite Video ....***** ");
        break;
    case 'c':
        puts("\t ***** Configuring DSS, VENC, DAC for CVBS Output ***** ");
        /* SD_VENC register image, main 0x86D8 'c' case (89 immediate writes) */
        write_reg(0x48105E00, 0x4FFF0000);
        write_reg(0x48105E04, 0x00000005);
        write_reg(0x48105E08, 0x00000000);
        write_reg(0x48105E0C, 0x020D06B4);
        write_reg(0x48105E10, 0x00000000);
        write_reg(0x48105E14, 0x00040000);
        write_reg(0x48105E18, 0x00090005);
        write_reg(0x48105E1C, 0x000C0006);
        write_reg(0x48105E20, 0x00000008);
        write_reg(0x48105E24, 0x200C000E);
        write_reg(0x48105E28, 0x069200F2);
        write_reg(0x48105E2C, 0x02040024);
        write_reg(0x48105E30, 0x02050025);
        write_reg(0x48105E34, 0x00040000);
        write_reg(0x48105E38, 0x00090005);
        write_reg(0x48105E3C, 0x000C0006);
        write_reg(0x48105E40, 0x00000008);
        write_reg(0x48105E44, 0x200C000E);
        write_reg(0x48105E48, 0x069200F2);
        write_reg(0x48105E4C, 0x02060022);
        write_reg(0x48105E50, 0x02070021);
        write_reg(0x48105E54, 0x00000000);
        write_reg(0x48105E58, 0x00010000);
        write_reg(0x48105E5C, 0x00000000);
        write_reg(0x48105E60, 0x00000000);
        write_reg(0x48105E64, 0x00000000);
        write_reg(0x48105E68, 0x00000000);
        write_reg(0x48105E6C, 0x00000000);
        write_reg(0x48105E70, 0x00000000);
        write_reg(0x48105E74, 0x00000000);
        write_reg(0x48105E78, 0x00000000);
        write_reg(0x48105E7C, 0x00000000);
        write_reg(0x48105E80, 0x00000003);
        write_reg(0x48105E84, 0x00000006);
        write_reg(0x48105E88, 0x069400F4);
        write_reg(0x48105E8C, 0x02070022);
        write_reg(0x48105E90, 0x02070022);
        write_reg(0x48105E94, 0x00D3008F);
        write_reg(0x48105E98, 0x00000000);
        write_reg(0x48105E9C, 0x039800BC);
        write_reg(0x48105EA0, 0x01A20006);
        write_reg(0x48105EA4, 0x034400BC);
        write_reg(0x48105EA8, 0x00000010);
        write_reg(0x48105EAC, 0x003E0143);
        write_reg(0x48105EB0, 0x000000A4);
        write_reg(0x48105EB4, 0x000000B2);
        write_reg(0x48105EB8, 0x00D31F74);
        write_reg(0x48105EBC, 0x00001FB9);
        write_reg(0x48105EC0, 0x00000000);
        write_reg(0x48105EC4, 0x1FD01F06);
        write_reg(0x48105EC8, 0x0000012A);
        write_reg(0x48105ECC, 0x00000000);
        write_reg(0x48105ED0, 0x0037011D);
        write_reg(0x48105ED4, 0x00000091);
        write_reg(0x48105ED8, 0x0000009D);
        write_reg(0x48105EDC, 0x00D31F74);
        write_reg(0x48105EE0, 0x00001FB9);
        write_reg(0x48105EE4, 0x00000000);
        write_reg(0x48105EE8, 0x1FD01F06);
        write_reg(0x48105EEC, 0x00001FB9);
        write_reg(0x48105EF0, 0x00000000);
        write_reg(0x48105EF4, 0x00000FFF);
        write_reg(0x48105EF8, 0x180007FF);
        write_reg(0x48105EFC, 0x180007FF);
        write_reg(0x48105F00, 0x00000FFF);
        write_reg(0x48105F04, 0x00000FFF);
        write_reg(0x48105F08, 0x00000FFF);
        write_reg(0x48105F0C, 0x00000000);
        write_reg(0x48105F10, 0x00004020);
        write_reg(0x48105F14, 0x0C000000);
        write_reg(0x48105F18, 0x00002820);
        write_reg(0x48105F1C, 0x00000000);
        write_reg(0x48105F20, 0x004EEC06);
        write_reg(0x48105F24, 0x00004303);
        write_reg(0x48105F28, 0x00004444);
        write_reg(0x48105F2C, 0x00004444);
        write_reg(0x48105F30, 0x00000000);
        write_reg(0x48105F34, 0x00000000);
        write_reg(0x48105F38, 0x00000000);
        write_reg(0x48105F3C, 0x00000000);
        write_reg(0x48105F40, 0x00000000);
        write_reg(0x48105F44, 0x00000000);
        write_reg(0x48105F48, 0x00870000);
        write_reg(0x48105F4C, 0x00210019);
        write_reg(0x48105F50, 0x00000000);
        write_reg(0x48105F54, 0x00000000);
        write_reg(0x48105F58, 0x004EEC06);
        write_reg(0x48105F5C, 0x00000000);
        write_reg(0x48105F60, 0x00000000);
        puts("\t ***** Successfully Configured for Composite Video ....***** ");
        break;
    case 'd':
        puts("\t ***** Read PINCNTL Registers ***** ");
        for (a = 0x48140800; a != 0x48140C38; a += 4)
            read_reg(a);
        puts("\t ***** Successfully read PINCNTL registers ***** ");
        break;
    default:
        puts("Choose right option");
        break;
    }
    close(mem_fd);
    return 0;
}
