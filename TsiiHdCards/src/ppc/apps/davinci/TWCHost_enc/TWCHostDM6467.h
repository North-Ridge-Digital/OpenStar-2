/*
 * TWCHostDM6467.h (encoder revision) - PPC host side of one DM6467 connection.
 *
 * Linked unchanged into TWCEncServer (0x10003bbc..0x100047bc) and into the encoder
 * TWCDM6467Server (0x100019b4..0x100025b4): the two copies are the same code (every
 * instruction equal apart from absolute addresses), so both programs build this one source.
 * No DWARF: the layouts below are the decoder revision's (decoder/TWCHost/TWCHostDM6467.h,
 * DWARF of the decoder TWCDM6467Server) changed to the offsets the encoder code uses
 * ("enc:" marks every change). Directory name TWCHost_enc INFERRED.
 */
#ifndef TWCHOSTDM6467_H
#define TWCHOSTDM6467_H

#include "TWCDaVinciStartup.h"
#include "TWCFifo.h"
#include "TWCFifoMaster.h"
#include "TWCStdIoMaster.h"
#include "TWCMemAllocator.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * enc: size 0x8c (TWCHostDM6467SetDefaults 0x10003c80 clears 0x8c bytes, decOffset at +0x84,
 * timeOut at +0x88). The decoder had {unsigned char decNum; decOffset; timeOut}. The four
 * strings are filled from the TWC<n>{GPPAPP,DSPAPP,ARG1,ARG2} keys of TWCEncServer's config
 * file (strncpy 32 bytes each) and never read by any code of either program.
 * Field names INFERRED from those keys.
 */
struct TWCHostDM6467Settings_s {
    int decNum;                         /* 0x00 DaVinci number (/dev/dm646xpci-N); -1 = unused */
    char gppApp[32];                    /* 0x04 */
    char dspApp[32];                    /* 0x24 */
    char arg1[32];                      /* 0x44 */
    char arg2[32];                      /* 0x64 */
    unsigned int decOffset;             /* 0x84 DM6467 address of the TWCRingInfo_t (0x84000000) */
    unsigned int timeOut;               /* 0x88 FIFO alloc time-out (10000000) */
};
typedef struct TWCHostDM6467Settings_s TWCHostDM6467Settings_t;

typedef struct TWCHostDM6467Int_s TWCHostDM6467Int_t;     /* TWCHostDM6467.c */

/* enc: size 0xa8 (memset in TWCHostDM6467Create) */
struct TWCHostDM6467_s {
    int state;                          /* 0x00 1 = connected */
    TWCHostDM6467Settings_t config;     /* 0x04 */
    TWCHostDM6467Int_t *d;              /* 0x90 */
    TWCFifo_t *ctrl;                    /* 0x94 producer 0xABCD "CtrlProducer" */
    TWCFifo_t *status;                  /* 0x98 consumer 0xABCE "StatusConsumer" */
    TWCFifo_t *ts;                      /* 0x9c consumer 0xABCF "TSFifo" (enc: was a producer) */
    TWCFifo_t *dummy;                   /* 0xa0 producer 0xABD0 "VidLockProducer" (enc: replaces
                                           twcdata; name as on the DM6467 side, TWCDavinci_s) */
    volatile unsigned int *vidLock;     /* 0xa4 enc: new; the one element of the VidLock FIFO,
                                           written by the host for the DM6467 to poll */
};
typedef struct TWCHostDM6467_s TWCHostDM6467_t;

void TWCHostDM6467SetDefaults(TWCHostDM6467Settings_t *settings);
int  TWCHostDM6467Create(TWCHostDM6467_t *p, TWCHostDM6467Settings_t *insettings, long long waitTime);
int  TWCHostDM6467AllocFifo(TWCHostDM6467_t *p, TWCDM6467StatusMsg_t *msg);   /* enc: new */
void TWCHostDM6467Destroy(TWCHostDM6467_t *p);

#ifdef __cplusplus
}
#endif
#endif
