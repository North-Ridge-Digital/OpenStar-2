/*
 * TWCSerialServer.c - console bridge to the Linux console of one DM6467 (decoder/
 * TWCSerialServer/TWCSerialServer.c).
 *
 *   TWCSerialServer device port [baseaddr]
 *     device    N of /dev/dm646xpci-N
 *     port      TCP port to listen on, or -1: open a pseudo terminal instead and print its
 *               name ("Slave name is /dev/pts/N") on stderr
 *     baseaddr  hex DM6467 address of the TWCRingInfo_t; default 0x87800000 (decoder) /
 *               0x84000000 (encoder), the start of the DM6467's CMEM heap on each card
 *   /twc/run: decoder `TWCSerialServer 0 98`, `1 99`; encoder `0 96` .. `3 99`.
 *
 * Reconstructed from two builds of the same source:
 *   decoder /twc/davinci/TWCSerialServer (20859 B): .symtab + DWARF (GNU C 4.2.2, -O0). Names,
 *       types, locals and line numbers ("line N") are from the DWARF and its line table.
 *   encoder /twc/davinci/TWCSerialServer (14690 B): .symtab, no DWARF, -O2. Built from this
 *       file with -DTWC_ENC_BUILD; the two differences are marked with #ifdef.
 * Addresses: "dec 0x..., enc 0x..." before each function.
 *
 * Protocol (DM6467 side: its TWCSerialServer/console driver, not part of this tree):
 *   The DM6467 keeps a TWCRingInfo_t (TWCDaVinciStartup.h; every field little-endian) at
 *   baseaddr, followed by two byte rings of RING_SIZE (0x8000) bytes:
 *     baseaddr + 0x0000  TWCRingInfo_t (0x100 bytes); magic_le32 & ~0xF == 0xDEADBEE0 once
 *                        the DM6467 side has initialised it
 *     baseaddr + 0x0100  inRing   DM6467 -> host (console output); producer InWrite_le32 (DM6467),
 *                        consumer InRead_le32 (this program)
 *     baseaddr + 0x8100  outRing  host -> DM6467 (keyboard input); producer OutWrite_le32 (this
 *                        program), consumer OutRead_le32 (DM6467)
 *   Offsets are byte indices 0..0x7FFF; a ring is empty when read == write and holds at most
 *   RING_SIZE - 1 bytes. ringSz_le32 and ipc_le32 are not used here (the size is fixed).
 *   Access: ioctl DM646X_PCI_REMAP_BAR moves PCI BAR5 (8 MB window) to baseaddr rounded down
 *   to 8 MB; mmap of page offset 5 (= BAR number, see dm646x_pci_mmap) maps that window.
 *   Host side: one TCP connection at a time (listen backlog 0); bytes read from the socket
 *   (or pty master) go to outRing, inRing is drained to it; polling every 30 ms (select timeout
 *   and usleep). When the peer closes, everything is unmapped and closed and the program
 *   waits for the next connection; SIGINT ends it (return -1).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#include <pty.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <asm/byteorder.h>  /* the original used ELDK's linux/byteorder/swab.h: __fswab32 */

#include "pcidrv.h"
#include "TWCDaVinciStartup.h"

/* INFERRED names; values from the code */
#define DEVICE_NAME     "dm646xpci"     /* separate string argument of "/dev/%s-%d" */
#define RING_SIZE       0x8000          /* both rings; li 0 / ori 32768 */
#ifdef TWC_ENC_BUILD
#define DEFAULT_BASE    0x84000000u     /* enc lis r18,-31744 */
#else
#define DEFAULT_BASE    0x87800000u     /* dec lis r0,-30848 */
#endif

/* INFERRED: the original read and wrote the _le32 fields with le32_to_cpu-style macros
 * (calls of __fswab32 from linux/byteorder/swab.h, lines 176-178) */
#define LE32(x)         __le32_to_cpu(x)
#define TO_LE32(x)      __cpu_to_le32(x)

unsigned int _quit;     /* line 22; dec 0x10041de4, enc 0x10041994 */
unsigned int _done;     /* line 23; dec 0x10041de8, enc 0x10041998 */

/* line 25; dec 0x100009c4, enc 0x1000098c: SIGINT */
void handler(int in)
{
    _done = 1;          /* line 26 (the -O2 encoder build stores _quit first) */
    _quit = 1;          /* line 27 */
}

/* line 40; dec 0x100009fc, enc 0x100009a4 */
int main(int argc, char **argv)
{
    struct timeval tics;                        /* line 44 */
    int master;                                 /* line 45 */
    int slave = -1;                             /* line 46 */
    int result, retval;                         /* line 47 */
    int device;                                 /* line 48 */
    int nfds;                                   /* line 49 */
    DM646x_Remap_Bar_Args remap_bar_args;       /* line 50 */
    char dev_name[128] = "/dev/";               /* line 51 */
    int dev_desc = -1;                          /* line 52 */
    unsigned int bar_number = 5, bar_size = 0x800000;  /* line 53 */
    unsigned char *mapped_buffer = NULL;        /* line 54 */
    volatile TWCRingInfo_t *r;                  /* line 55 */
    int roff, woff, rem;                        /* line 56 */
    unsigned char *inRing, *outRing;            /* line 57 */
    fd_set readfds;                             /* line 58 */
    char name[32];                              /* line 59 */
    int port = -1;                              /* line 60 */
    unsigned int baseAddr;                      /* line 61 */
    unsigned int baseOffset;                    /* line 62 */
    unsigned char cmd[256];                     /* line 63 */
    int sock = -1;                              /* line 64 */

    signal(SIGINT, handler);                    /* line 66 */

    if ((argc > 4) || (argc < 3))               /* line 69 */
    {
        printf("usage: %s device port [baseaddr]\n", argv[0]);  /* line 71 */
        return -1;
    }

    baseAddr = DEFAULT_BASE;                    /* line 75 */
    baseOffset = 0;                             /* line 76 */
    if (argc > 2)                               /* line 77 */
        port = atoi(argv[2]);
    if (argc > 3)                               /* line 79 */
    {
        baseAddr = strtoll(argv[3], NULL, 16);  /* line 81 */
        baseOffset = baseAddr % bar_size;       /* line 82 */
        baseAddr = (baseAddr / bar_size) * bar_size;  /* line 83 */
    }

    /* point BAR5 at the ring once (checks the device; done again for every connection) */
    device = atoi(argv[1]);                     /* line 87 */
    snprintf(dev_name, sizeof(dev_name), "/dev/%s-%d", DEVICE_NAME, device);
    dev_desc = open(dev_name, O_RDWR);          /* line 89 */
    if (dev_desc == -1)
    {
        printf("Device \"%s\" could not opened\n", dev_name);  /* line 92 */
        return -1;
    }
    remap_bar_args.bar_number = bar_number;     /* line 97 */
    remap_bar_args.new_window = baseAddr;
    result = ioctl(dev_desc, DM646X_PCI_REMAP_BAR, &remap_bar_args);  /* line 99 */
    if (result != 0)
    {
        printf("Bar remapping failed\n");       /* line 102 */
        return -1;
    }
    close(dev_desc);                            /* line 105 */

    do
    {
        if (port != -1)                         /* line 109 */
        {
            struct sockaddr_in tcpaddr;         /* line 111 */
            tcpaddr.sin_family = AF_INET;       /* line 112 */
            tcpaddr.sin_port = htons(port);
            tcpaddr.sin_addr.s_addr = INADDR_ANY;
            printf("Waiting for slave connection on port %d\n", port);  /* line 115 */
            if (sock == -1)
            {
                sock = socket(AF_INET, SOCK_STREAM, 0);  /* line 118 */

                if (sock == -1)                 /* line 121 */
                {
                    perror("socket open failed");
                    return -1;
                }
                if (bind(sock, (struct sockaddr *)&tcpaddr, sizeof(tcpaddr)) == -1)  /* line 126 */
                {
                    perror("Connection failed");
                    return -1;
                }

                listen(sock, 0);                /* line 132 */
            }
            retval = sizeof(tcpaddr);           /* line 134 */
            master = accept(sock, (struct sockaddr *)&tcpaddr, (socklen_t *)&retval);
            if (master == -1)                   /* line 136 */
            {
                perror("Accept failed");
                return -1;
            }

            printf("Slave is %s:%d\n", inet_ntoa(tcpaddr.sin_addr), port);  /* line 143 */
        }

#ifdef TWC_ENC_BUILD
        /* enc 0x10000b88: the encoder prints the ring address itself */
        printf("Connecting to shared memory at base address 0x%08x\n", baseAddr + baseOffset);
#else
        printf("Connecting to shared memory at base address 0x%08x\n", baseAddr);  /* line 146 */
#endif

        device = atoi(argv[1]);                 /* line 149 */
        snprintf(dev_name, sizeof(dev_name), "/dev/%s-%d", DEVICE_NAME, device);
        dev_desc = open(dev_name, O_RDWR);
        if (dev_desc == -1)                     /* line 152 */
        {
            printf("Device \"%s\" could not opened\n", dev_name);
            return -1;
        }

        remap_bar_args.bar_number = bar_number; /* line 159 */
        remap_bar_args.new_window = baseAddr;
        result = ioctl(dev_desc, DM646X_PCI_REMAP_BAR, &remap_bar_args);
        if (result != 0)                        /* line 162 */
        {
            printf("Bar remapping failed\n");
            return -1;
        }

        /* page offset = BAR number: dm646x_pci_mmap maps BAR5's physical window */
        mapped_buffer = mmap(NULL, bar_size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_LOCKED,
                             dev_desc, getpagesize() * bar_number);  /* line 169 */

        if (mapped_buffer == MAP_FAILED)        /* line 172 */
        {
            printf("Error: Cannot mmap = %d bytes buffer\n", bar_size);  /* line 174 */
            return -1;
        }

        r = (volatile TWCRingInfo_t *)(mapped_buffer + baseOffset);  /* line 180 */
        inRing = mapped_buffer + baseOffset + sizeof(TWCRingInfo_t);  /* line 181 */
        outRing = inRing + RING_SIZE;           /* line 182 */
        if ((LE32(r->magic_le32) & TWC_RING_MAGIC_MASK) != TWC_RING_MAGIC)  /* line 183 */
            printf("Waiting for magic number to appear in shared memory. . .\n");
        while (((LE32(r->magic_le32) & TWC_RING_MAGIC_MASK) != TWC_RING_MAGIC) && !_done)  /* line 185 */
            usleep(30000);

        if (port == -1)                         /* line 188 */
        {
            retval = openpty(&master, &slave, name, NULL, NULL);  /* line 191 */

            if (retval == -1)                   /* line 196 */
            {
                fprintf(stderr, "Could not open pseudo terminal\n");
                return -1;
            }

            fprintf(stderr, "Slave name is %s\n", name);  /* line 203 */
        }

        nfds = master + 1;                      /* line 206 */

        while (!_done)                          /* line 208 */
        {
            FD_ZERO(&readfds);                  /* line 211: block { __i, __arr } of the macro */
            FD_SET(master, &readfds);
            tics.tv_sec = 0;                    /* line 213 */
            tics.tv_usec = 30000;
            retval = select(nfds, &readfds, NULL, NULL, &tics);  /* line 215 */
            if (retval == -1)
                perror(NULL);                   /* line 217 */

            if (retval > 0)                     /* line 219 */
            {
                if (FD_ISSET(master, &readfds)) /* line 221 */
                {
                    /* host -> DM6467: append what arrived to outRing */
                    retval = read(master, cmd, sizeof(cmd));  /* line 224 */
                    if (retval <= 0)
                    {
                        /* 0 from a pty is not end of file */
                        if ((retval < 0) || (port != -1))  /* line 227 */
                        {
                            printf("Slave Connection closed, exiting server\n");  /* line 230 */
                            _done = 1;
                            continue;
                        }
                    }

                    /* wait until it fits */
                    woff = LE32(r->OutWrite_le32);  /* line 240 */
                    roff = LE32(r->OutRead_le32);
                    rem = roff - woff - 1;
                    rem += (roff > woff) ? 0 : RING_SIZE;  /* line 243 */

                    while ((rem < retval) && !_done)  /* line 246 */
                    {
                        usleep(30000);          /* line 248 */
                        woff = LE32(r->OutWrite_le32);
                        roff = LE32(r->OutRead_le32);
                        rem = roff - woff - 1;
                        rem += (roff > woff) ? 0 : RING_SIZE;  /* line 252 */
                    }

                    if ((retval + woff) >= RING_SIZE)  /* line 256 */
                    {
                        memcpy(&outRing[woff], cmd, RING_SIZE - woff);  /* line 258 */
                        memcpy(outRing, &cmd[RING_SIZE - woff], retval + woff - RING_SIZE);
                        woff = retval + woff - RING_SIZE;  /* line 260 */
                    }
                    else
                    {
                        memcpy(&outRing[woff], cmd, retval);  /* line 264 */
                        woff += retval;
                    }
                    r->OutWrite_le32 = TO_LE32(woff);  /* line 267 */
                    woff = LE32(r->OutWrite_le32);
                    roff = LE32(r->OutRead_le32);  /* line 269 */
                }
            }

            /* DM6467 -> host: drain inRing, one contiguous piece per pass */
            do
            {
                woff = LE32(r->InWrite_le32);   /* line 279 */
                roff = LE32(r->InRead_le32);
                rem = woff - roff;
                rem += (roff > woff) ? RING_SIZE : 0;  /* line 282 */
                if (rem != 0)
                {
                    if ((roff + rem) > RING_SIZE)  /* line 285 */
                        rem = RING_SIZE - roff;

                    write(master, &inRing[roff], rem);  /* line 291 */
                    roff += rem;
                    roff = (roff == RING_SIZE) ? 0 : roff;  /* line 293 */
                    r->InRead_le32 = TO_LE32(roff);
                }
            } while ((rem != 0) && !_done);     /* line 296 */
        }

        close(master);                          /* line 298 */
        if (slave != -1)
            close(slave);                       /* line 300 */
        munmap(mapped_buffer, bar_size);
        close(dev_desc);                        /* line 302 */
        _done = 0;
    } while (!_quit);                           /* line 304 */

    if (sock != -1)                             /* line 306 */
        shutdown(sock, SHUT_RDWR);

    return -1;                                  /* line 309 */
}
