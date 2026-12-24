/*
 * TWCDM6467Server.c (encoder build) - encoder card: attach to one DM6467 and run its app
 * (bring-up/test tool; the encoder run script has its four launches commented out, the
 * production path is TWCEncServer).
 *
 * Reconstructed from /twc/davinci/TWCDM6467Server of the encoder image (gcc 4.2.2 -O2,
 * C++: handler is _Z7handleri; symtab, no DWARF). Only handler and main belong to this file;
 * TWCHostDM6467.c and the common library are the ones TWCEncServer links (same code).
 * Directory TWCHost_enc INFERRED. Compared with the decoder build (davinci/TWCHost):
 * no _IOThread, no TS/PID/data-file arguments, no SetInput/StartDecode; it sends StartApp,
 * prints the status messages and sends StopApp. The TS FIFO the encoder DM6467 fills is
 * never read here (TWCEncServer's job).
 *
 * usage: TWCDM6467Server num [baseaddr]
 *   num       DM6467 number: /dev/dm646xpci-<num>, trace console on TCP 1234 + num
 *   baseaddr  hex DM6467 address of the TWCRingInfo_t (default 0x84000000)
 * After the connection: vidLock = 1, StartApp; status messages are printed to the trace
 * console (AppOK / AppErr / "Undefined status"); AppErr or SIGINT end the session with
 * StopApp. After AppErr it reconnects and starts again (needRestart stays 1); after SIGINT
 * it exits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <asm/byteorder.h>

#include "TWCTrace.h"
#include "TWCDaVinciStartup.h"
#include "TWCHostDM6467.h"

unsigned int _needEnd;                  /* 0x1004d188 */
unsigned int _needRestart = 1;          /* 0x1004d184 */

/* 0x10001538: SIGINT */
void handler(int in)
{
    _needEnd = 1;
    _needRestart = 0;
}

/* 0x10001554 */
int main(int argc, char **argv)
{
    int startSent;
    int decNum;
    int baseArg;
    TWCTrace_t *trace;
    TWCTraceSettings_t tracesettings;
    TWCHostDM6467_t dm6467;
    TWCHostDM6467Settings_t settings;
    TWCFifoElement_t e;

    signal(SIGINT, handler);
    if (argc < 2 || argc > 3) {
        printf("usage: %s num [baseaddr]\n", argv[0]);
        return -1;
    }
    decNum = strtol(argv[1], NULL, 10);
    baseArg = (argc == 3) ? 2 : -1;

    trace = TWCTraceCreate(NULL);
    if (trace == NULL) {
        fprintf(stderr, "Could not create trace\n");
        return -1;
    }
    TWCTraceSetDefaults(&tracesettings);
    tracesettings.port = 1234 + decNum;
    if (TWCTraceStart(trace, &tracesettings) != 0) {
        fprintf(stderr, "Could not start trace\n");
        return -1;
    }

    TWCHostDM6467SetDefaults(&settings);
    settings.decNum = decNum;
    if (baseArg != -1) {
        settings.decOffset = strtoll(argv[baseArg], NULL, 16);
        fprintf(stderr, "Using offset of 0x%08x\n", settings.decOffset);
    }
    if (TWCHostDM6467Create(&dm6467, &settings, -1) != 0)
        goto fail;

    for (;;) {
        *dm6467.vidLock = __cpu_to_le32(1);
        startSent = 0;
        do {
            if (!startSent && dm6467.ctrl->Alloc(dm6467.ctrl, &e, sizeof(TWCDM6467CtrlMsg_t)) == 0) {
                ((TWCDM6467CtrlMsg_t *)e.user)->type = (TWCDM6467CtrlMsgTypes_t)__cpu_to_le32(StartApp);
                startSent = 1;
                dm6467.ctrl->Put(dm6467.ctrl, &e, sizeof(TWCDM6467CtrlMsg_t));
            }
            while (dm6467.status->Get(dm6467.status, &e) == 0) {
                unsigned int type = __le32_to_cpu(((TWCDM6467StatusMsg_t *)e.user)->type);

                /* no module handle: the first argument is NULL (r3 = 0 in the original) */
                if (type == AppOK) {
                    TWCTracePrintf(NULL, "%d AppOK\n", settings.decNum);
                } else if (type == AppErr) {
                    _needEnd = type;
                    TWCTracePrintf(NULL, "%d AppErr\n", settings.decNum);
                } else {
                    TWCTracePrintf(NULL, "%d Undefined status=%d\n", settings.decNum, type);
                }
                dm6467.status->Free(dm6467.status, &e);
            }
        } while (_needEnd != 1 || dm6467.ctrl->Alloc(dm6467.ctrl, &e, sizeof(TWCDM6467CtrlMsg_t)) != 0);

        ((TWCDM6467CtrlMsg_t *)e.user)->type = (TWCDM6467CtrlMsgTypes_t)__cpu_to_le32(StopApp);
        dm6467.ctrl->Put(dm6467.ctrl, &e, sizeof(TWCDM6467CtrlMsg_t));
        TWCHostDM6467Destroy(&dm6467);
        if (!_needRestart)
            return 0;
        _needEnd = 0;
        if (TWCHostDM6467Create(&dm6467, &settings, -1) != 0)
            goto fail;
    }

fail:
    fprintf(stderr, "Could not establish connection to DM6467\n");
    return -1;
}
