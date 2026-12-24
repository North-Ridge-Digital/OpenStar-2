/*
 * tsii_health.h - board health reporting of tsii_bus.sys 1.0.9 (The 3D Crew).
 *
 * The card sends HEALTH_OPCODE messages (TsiiKeyValueStruct): HEALTH_STAT_DONE, or KVP_CMD with
 * cmd HEALTH_ERROR / HEALTH_STAT / REBOOT_REQUEST / BOARD_STATISTICS. ProcessConfigMsg turns them
 * into XML in HealthInfo.infoBuffer:
 *   <health><stats time="MM-DD-YYYY hh:mm:ss"><key name="k">v</key>...</stats>
 *           <error time="..."><key name="k"><![CDATA[v]]></key></error>
 *           <reboot time="...">...</reboot><boardstats time="...">...</boardstats></health>
 * and completes the requests parked by IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS; IOCTL_TSII_GET_HEALTH
 * copies the buffer out.
 */
#ifndef _TSII_HEALTH_H_
#define _TSII_HEALTH_H_

/* PDB: struct HealthInfoStruct, 40 bytes */
typedef struct HealthInfoStruct
{
    StringBuffer    infoBuffer;
    WDFSPINLOCK     dpcSpinLock;
    UCHAR           healthSignaled;
    ULONG           timeDiff;
    UCHAR           statsSectionStarted;
    UCHAR           healthSectionStarted;
    UCHAR           gotData;
    UCHAR           gotStatus;
} HealthInfo, *PHealthInfo;

extern "C" {
UCHAR InitHealth(VOID);
VOID UnInitHealth(VOID);
UCHAR ProcessConfigMsg(PTsiiKeyValueParams msg);
UCHAR ExtractKvp(PTsiiKeyValueParams kvp, UCHAR type);
VOID InitHealthBuffer(VOID);
VOID HealthStartTag(VOID);
VOID FinalizeStatsBuffer(VOID);
VOID FinalizeHealthBuffer(VOID);
VOID WriteErrorToHealthBuffer(char *buff, UINT32 len);
VOID WriteStatToHealthBuffer(char *buff, UINT32 len);
VOID WriteRebootToHealthBuffer(char *buff, UINT32 len);
VOID WriteBoardstatsToHealthBuffer(char *buff, UINT32 len);
}

#endif /* _TSII_HEALTH_H_ */
