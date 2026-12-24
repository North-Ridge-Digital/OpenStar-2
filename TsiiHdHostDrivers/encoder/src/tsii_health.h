/*
 * tsii_health.h - health/statistics XML collected from the encoder card (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew. Reconstruction; HealthInfoStruct layout from the PDB (40 bytes).
 */
#ifndef _TSII_HEALTH_H_
#define _TSII_HEALTH_H_

#include "tsii_string_buffer.h"

/* StringBuffer sizes used by InitHealth (0x12890) */
/* HEALTH_BUFFER_SIZE (16384) comes from tsii_msg_structures.h */
#ifndef HEALTH_BUFFER_SIZE
#define HEALTH_BUFFER_SIZE          0x4000
#endif
#define HEALTH_BUFFER_THRESHOLD     0x2FFF      /* also the "buffer full, signal now" mark */

typedef struct HealthInfoStruct
{
    StringBuffer infoBuffer;                /* +0  the XML text */
    WDFSPINLOCK  dpcSpinLock;               /* +24 */
    BOOLEAN      healthSignaled;            /* +28 */
    ULONG        timeDiff;                  /* +32 unused */
    BOOLEAN      statsSectionStarted;       /* +36 "<stats ...>" open */
    BOOLEAN      healthSectionStarted;      /* +37 "<health>" open */
    BOOLEAN      gotData;                   /* +38 */
    BOOLEAN      gotStatus;                 /* +39 a HEALTH_STAT_DONE was seen */
} HealthInfo, *PHealthInfo;
C_ASSERT(sizeof(HealthInfo) == 40);

extern "C" {

BOOLEAN InitHealth(VOID);
VOID    UnInitHealth(VOID);
BOOLEAN ProcessConfigMsg(PTsiiKeyValueParams msg);
BOOLEAN ExtractKvp(PTsiiKeyValueParams kvp, UCHAR type);
VOID    InitHealthBuffer(VOID);
VOID    HealthStartTag(VOID);
VOID    FinalizeStatsBuffer(VOID);
VOID    FinalizeHealthBuffer(VOID);
VOID    WriteErrorToHealthBuffer(char *buff, unsigned int len);
VOID    WriteStatToHealthBuffer(char *buff, unsigned int len);
VOID    WriteRebootToHealthBuffer(char *buff, unsigned int len);

}

#endif /* _TSII_HEALTH_H_ */
