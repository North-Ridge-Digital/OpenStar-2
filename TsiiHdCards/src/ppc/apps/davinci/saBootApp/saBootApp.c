/*
 * saBootApp.c - boot one DM6467 over the card's internal PCI ("stand-alone boot app").
 *
 *   saBootApp N ubl u-boot kernel-uImage ramdisk-uImage bootscript
 *   /twc/run: ./saBootApp 0 ublDaVinci_729.bin u-boot.davinci dsp.uImage dsp.ramdisk.uImage
 *             bootscript0.img   (decoder 0..1, encoder 0..3 with bootscriptN_64M*.img)
 * Exit status: 0 on success, else -1 or the failing step's status.
 *
 * Reconstructed from /twc/davinci/saBootApp (7652 B, identical on TSTORM2 and MISTRAL,
 * sha256 30d5d811...). Stripped, gcc -O2: function and variable names are INFERRED (map_file
 * from its own message); each function carries its address.
 *
 * Device: /dev/dm646xpci-N of ts2_davinci.ko. dm646x_pci_mmap maps PCI BAR <page offset>
 * (E_PCI_BAR_*, pcidrv.c of the driver's DWARF): 0 TCM RAM (ARM internal RAM, 32 KB),
 * 1 EMIF regs, 2 chip MMRs, 3 L2 RAM, 4 DDR2-A window, 5 DDR2-B window (8 MB each, moved by
 * DM646X_PCI_REMAP_BAR, which writes PCIBARnTRL).
 *
 * Boot sequence (DM6467 addresses; the BAR4 window starts at 0x82000000, see below):
 *   1  UBL -> TCM + 0x20 (BAR0).
 *   2  ioctl DM646X_PCI_RUN_TCM_IMG: the driver writes the entry 0x20 at TCM+0x7E80, sets
 *      BOOTSTAT.BC (0x01C40010 bit 0) and polls until the UBL clears it again ("UBL completed
 *      its job; BC is cleared; DDR2 is initialized"), max 41 polls.
 *   3  bootscript -> BAR4 + 0x80000 = 0x82080000 (u-boot's built-in "autoscr 0x82080000";
 *      "Mapping of Boot-script to DDR2-A"; INFERRED: BAR4 starts out at 0x82000000, as the
 *      later "remapping back to 0x82000000" says).
 *   4  BAR5 -> 0x80800000: ramdisk -> +0x200000 = 0x80A00000, kernel -> +0 = 0x80800000
 *      (the bootscript's "bootm 0x80800000 0x80a00000").
 *   5  BAR4 -> 0x81000000: u-boot -> +0x80000 = 0x81080000 (u-boot TEXT_BASE); BAR4 back to
 *      0x82000000.
 *   6  ioctl 0x80045005 (pcidrv.h DM646X_PCI_SET_BOOT_ADDR) with 0x81080000: the driver
 *      stores it in the last TCM word (TCM+0x7FFC) and sets BOOTSTAT.BC again. INFERRED: the
 *      running UBL waits for BC and jumps to that address, i.e. starts u-boot, which runs the
 *      bootscript (DNUM/bootargs, bootm).
 *   7  Clear 0x80 bytes at 0x87800000 and at 0x84000000 (through BAR5): the TWCRingInfo_t
 *      magic of the decoder and the encoder TWCSerialServer/TWCDM6467Server, so that the
 *      servers wait for the freshly booted DM6467 to write it.
 * Every image is read back through the mapping and compared with the file (first 19 bad
 * bytes printed, then "%d errors in %d bytes"); a mismatch is reported but not fatal.
 * 20 ms sleeps: at the start of every map_file and around RUN_TCM_IMG.
 */
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include "pcidrv.h"

/* INFERRED names (E_PCI_BAR from ts2_davinci.ko's DWARF, pcidrv.c line 75) */
enum E_PCI_BAR {
    E_PCI_BAR_TCM_RAM = 0,
    E_PCI_BAR_EMIF_REGS = 1,
    E_PCI_BAR_CHIP_MMR = 2,
    E_PCI_BAR_L2_RAM = 3,
    E_PCI_BAR_DDR2_A = 4,
    E_PCI_BAR_DDR2_B = 5,
};

#define DEVICE_NAME     "dm646xpci"
#define VERIFY_CHUNK    1024
#define MAX_REPORTED    20              /* cmpwi r29,19 */
#define UBOOT_ENTRY     0x81080000u     /* lis r5,-32504 */

/* .data 1004183c, initialised -1 */
int dev_desc = -1;
/* .bss 10041984 */
unsigned char *mapped_buffer;

/* 0x1000077c: map_file - copy a file to <offset> in the window of PCI BAR <bar> and verify
 * it. 0 = loaded (even with verification errors), -1 = mmap/open/read failure. */
int map_file(char *filename, int bar, unsigned int offset)
{
    unsigned int bar_size;
    FILE *fp;
    unsigned int size, nread, pos, chunk;
    int n, i, errors;
    unsigned char fbuf[VERIFY_CHUNK];
    unsigned char mbuf[VERIFY_CHUNK];

    printf("map_file %s %d 0x%x\n", filename, bar, offset);
    usleep(20000);

    bar_size = 0;
    switch (bar)                        /* jump table in .rodata (100012ac) */
    {
    case E_PCI_BAR_TCM_RAM:
    case E_PCI_BAR_EMIF_REGS:
        bar_size = 0x8000;
        break;
    case E_PCI_BAR_CHIP_MMR:
        bar_size = 0x400000;
        break;
    case E_PCI_BAR_L2_RAM:
        bar_size = 0x20000;
        break;
    case E_PCI_BAR_DDR2_A:
    case E_PCI_BAR_DDR2_B:
        bar_size = 0x800000;
        break;
    }

    mapped_buffer = mmap(NULL, bar_size, PROT_READ | PROT_WRITE, MAP_SHARED, dev_desc,
                         bar * getpagesize());
    if (mapped_buffer == MAP_FAILED)
    {
        printf("Error: Cannot mmap = %d bytes buffer\n", bar_size);
        return -1;
    }

    fp = fopen(filename, "rb");
    if (fp == NULL)
    {
        printf("Specified file \"%s\" not found\n", filename);
        munmap(mapped_buffer, bar_size);
        return -1;
    }

    fseek(fp, 0, SEEK_END);
    size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    nread = fread(mapped_buffer + offset, 1, size, fp);
    if (nread < size)
    {
        printf("Could only read %d bytes from the file \"%s\"", nread, filename);
        fclose(fp);
        munmap(mapped_buffer, bar_size);
        return -1;
    }

    /* verification: read the file again and compare with the device memory */
    fseek(fp, 0, SEEK_SET);
    if (size != 0)
    {
        errors = 0;
        for (pos = 0; pos < size; pos += n)
        {
            chunk = VERIFY_CHUNK;
            if (size - pos <= VERIFY_CHUNK)
                chunk = size - pos;
            n = fread(fbuf, 1, chunk, fp);
            if (n != (int)chunk)
            {
                printf("Verification read failed\n");
                break;
            }
            memcpy(mbuf, mapped_buffer + offset + pos, chunk);
            for (i = 0; i < n; i++)
            {
                if (fbuf[i] != mbuf[i])
                {
                    if (++errors < MAX_REPORTED)
                        printf("Verification failed at offset %X, exp=%02X, got=%02X\n",
                               offset + pos + i, fbuf[i], mbuf[i]);
                }
            }
        }
        if (errors != 0)
            printf("%d errors in %d bytes\n", errors, size);
    }

    fclose(fp);
    munmap(mapped_buffer, bar_size);
    return 0;
}

/* 0x10000ab0: clear_shared_mem (INFERRED name) - move BAR5 to <addr> and zero <len> bytes
 * there (one page is mapped) */
int clear_shared_mem(unsigned int addr, unsigned int len)
{
    DM646x_Remap_Bar_Args remap_bar_args;
    unsigned int page;
    unsigned char *p;

    remap_bar_args.bar_number = E_PCI_BAR_DDR2_B;
    remap_bar_args.new_window = addr;
    if (ioctl(dev_desc, DM646X_PCI_REMAP_BAR, &remap_bar_args) != 0)
    {
        printf("FAILED to remap bar\n");
        return -1;
    }

    page = getpagesize();
    p = mmap(NULL, page, PROT_READ | PROT_WRITE, MAP_SHARED, dev_desc,
             E_PCI_BAR_DDR2_B * page);
    if (p == MAP_FAILED)
    {
        printf("FAILED to map memory\n");
        return -1;
    }
    memset(p, 0, len);
    munmap(p, page);
    return 0;
}

/* 0x10000b8c: main */
int main(int argc, char **argv)
{
    char dev_name[128] = "/dev/";
    DM646x_Remap_Bar_Args remap_bar_args;
    int ret;

    if (argc != 7)
    {
        printf("Program requires file names to be passed to it\n");
        printf("for eg: [linux-prompt]# ./saBootApp.o 0/1 ublDavinci.bin u-boot.bin uImage.hd "
               "initrd_psp.image bootScript.img\n");
        return -1;
    }

    /* argv[1] is used as a string: "/dev/dm646xpci-<argv[1]>" */
    snprintf(dev_name, sizeof(dev_name), "/dev/%s-%s", DEVICE_NAME, argv[1]);
    printf("Opening %s\n", dev_name);
    dev_desc = open(dev_name, O_RDWR);
    if (dev_desc == -1)
    {
        printf("Device \"%s\" could not opened\n", dev_name);
        return -1;
    }

    /* 1-2: UBL into the ARM TCM and run it (it initialises DDR2) */
    ret = map_file(argv[2], E_PCI_BAR_TCM_RAM, 0x20);
    if (ret != 0)
    {
        printf("Mapping of UBL to IRAM failed\n");
        close(dev_desc);
        return ret;
    }
    usleep(20000);
    printf("ioctl DM646X_PCI_RUN_TCM_IMG\n");
    usleep(20000);
    if (ioctl(dev_desc, DM646X_PCI_RUN_TCM_IMG) != 0)
    {
        printf("Failed to run the UBL\n");
        close(dev_desc);
        return -1;
    }
    usleep(20000);

    /* 3: bootscript -> 0x82080000 */
    ret = map_file(argv[6], E_PCI_BAR_DDR2_A, 0x80000);
    if (ret != 0)
    {
        printf("Mapping of Boot-script to DDR2-A failed\n");
        close(dev_desc);
        return ret;
    }

    /* 4: ramdisk -> 0x80A00000, kernel -> 0x80800000 */
    remap_bar_args.bar_number = E_PCI_BAR_DDR2_B;
    remap_bar_args.new_window = 0x80800000;
    if (ioctl(dev_desc, DM646X_PCI_REMAP_BAR, &remap_bar_args) != 0)
    {
        printf("Error: Bar remapping to 0x80800000 failed\n");
        close(dev_desc);
        return -1;
    }
    ret = map_file(argv[5], E_PCI_BAR_DDR2_B, 0x200000);
    if (ret != 0)
    {
        printf("Mapping of initrd image to DDR2 failed\n");
        close(dev_desc);
        return ret;
    }
    ret = map_file(argv[4], E_PCI_BAR_DDR2_B, 0);
    if (ret != 0)
    {
        printf("Mapping of linux uImage to DDR2 failed\n");
        close(dev_desc);
        return ret;
    }

    /* 5: u-boot -> 0x81080000, then BAR4 back to its start value */
    remap_bar_args.bar_number = E_PCI_BAR_DDR2_A;
    remap_bar_args.new_window = 0x81000000;
    if (ioctl(dev_desc, DM646X_PCI_REMAP_BAR, &remap_bar_args) != 0)
    {
        printf("Error: Bar remapping to 0x81000000 failed\n");
        close(dev_desc);
        return -1;
    }
    ret = map_file(argv[3], E_PCI_BAR_DDR2_A, 0x80000);
    if (ret != 0)
    {
        printf("Mapping of uBoot to DDR2 failed\n");
        close(dev_desc);
        return ret;
    }
    remap_bar_args.bar_number = E_PCI_BAR_DDR2_A;
    remap_bar_args.new_window = 0x82000000;
    if (ioctl(dev_desc, DM646X_PCI_REMAP_BAR, &remap_bar_args) != 0)
    {
        printf("Error: Bar remapping back to 0x82000000 failed\n");
        close(dev_desc);
        return -1;
    }

    /* 6: let the UBL jump to u-boot */
    ret = ioctl(dev_desc, DM646X_PCI_SET_BOOT_ADDR, UBOOT_ENTRY);
    if (ret != 0)
    {
        printf("Could not write boot address\n");
        close(dev_desc);
        return ret;
    }

    /* 7: invalidate the console/IPC rendezvous of both server flavours */
    clear_shared_mem(0x87800000, 0x80);
    clear_shared_mem(0x84000000, 0x80);
    close(dev_desc);
    return ret;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* 0x10000680 */
__do_global_dtors_aux()
/* 0x100006fc */
call___do_global_dtors_aux()
/* 0x10000718 */
frame_dummy()
/* 0x10000760 */
call_frame_dummy()
/* 0x10000f64 */
__libc_csu_fini()
/* 0x10000f74 */
__libc_csu_init()
/* 0x1000120c */
__do_global_ctors_aux()
/* 0x1000125c */
call___do_global_ctors_aux()
#endif
