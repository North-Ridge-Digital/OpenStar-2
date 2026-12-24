/*
 * TWCHostDM6467.h - host connection to one DM6467 decoder over PCI (decoder TWCDM6467Server).
 * Types from the DWARF (decoder/TWCHost/TWCHostDM6467.h).
 */
#ifndef TWCHOSTDM6467_H
#define TWCHOSTDM6467_H

#include "TWCFifo.h"

#ifdef __cplusplus
extern "C" {
#endif

/* line 48, size 0xc */
struct TWCHostDM6467Settings_s {
    unsigned char decNum;               /* /dev/dm646xpci-<decNum> */
    unsigned int decOffset;             /* DM6467 address of the TWCRingInfo_t; default 0x87800000 */
    unsigned int timeOut;               /* allocTimeOut of the CTRL and TS producers, ns; default 10 ms */
};
typedef struct TWCHostDM6467Settings_s TWCHostDM6467Settings_t;          /* line 52 */

typedef struct TWCHostDM6467Int_s TWCHostDM6467Int_t;                    /* line 55 */

/* line 59, size 0x24 */
struct TWCHostDM6467_s {
    int state;                          /* 1 once created */
    TWCHostDM6467Settings_t config;
    TWCHostDM6467Int_t *d;
    TWCFifo_t *ctrl;                    /* host -> DM6467, TWCDM6467CtrlMsg_t */
    TWCFifo_t *status;                  /* DM6467 -> host, TWCDM6467StatusMsg_t */
    TWCFifo_t *ts;                      /* host -> DM6467, transport stream (188-byte packets) */
    TWCFifo_t *twcdata;                 /* DM6467 -> host, TWC data PID payload */
};
typedef struct TWCHostDM6467_s TWCHostDM6467_t;                          /* line 67 */

void TWCHostDM6467SetDefaults(TWCHostDM6467Settings_t *settings);
int  TWCHostDM6467Create(TWCHostDM6467_t *p, TWCHostDM6467Settings_t *insettings, long long waitTime);
void TWCHostDM6467Destroy(TWCHostDM6467_t *p);

#ifdef __cplusplus
}
#endif

#endif
