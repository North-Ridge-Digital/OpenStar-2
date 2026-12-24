/*
 * tsii_health.cpp - health/statistics XML built from the card's HEALTH_OPCODE key/value messages
 * (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew (the in-house IntelliStar developer group, Atlanta). Reconstruction of
 * c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_encoder_driver_project\sys\tsii_health.cpp
 * from the 1.0.9 checked build and its PDB, functions in the original line order.
 *
 * Text produced in healthInfo.infoBuffer (16 KB, flushed when a write passes 0x2FFF):
 *   <health>
 *     <error time="MM-DD-YYYY hh:mm:ss"><key name="K"><![CDATA[V]]></key></error>
 *     <stats time="MM-DD-YYYY hh:mm:ss"><key name="K"><![CDATA[V]]></key>...</stats>
 *     <reboot time="MM-DD-YYYY hh:mm:ss"><key name="K"><![CDATA[V]]></key></reboot>
 *   </health>
 * (no line breaks; the time is the host's KeQuerySystemTime, i.e. UTC). Keys or values longer
 * than one message arrive as continuation messages (CONTINUATION_KEY/CONTINUATION_VALUE).
 * IOCTL_TSII_GET_HEALTH returns the text; LISTEN_FOR_HEALTH_EVENTS requests are completed
 * (SignalHealthEvent) on a reboot request, at the end of a statistics report and when the
 * buffer passes the threshold.
 */
#include "tsii_precomp.h"
#include "tsii_encoder_wdf.h"

/* 0x16640.. (.rdata), static */
static const char kvXmlStart[]     = "<key name=\"";
static const char kvXmlMid[]       = "\">";
static const char kvXmlEnd[]       = "</key>";
static const char cdataStart[]     = "<![CDATA[";
static const char cdataEnd[]       = "]]>";
static const char hlthStatsStart[] = "<stats ";
static const char hlthStatsEnd[]   = "</stats>";
static const char errorStart[]     = "<error ";
static const char errorEnd[]       = "</error>";
static const char hlthStart[]      = "<health>";
static const char hlthEnd[]        = "</health>";
static const char timeAttrStart[]  = "time=\"";
static const char timeAttrEnd[]    = "\">";
static const char rebootStart[]    = "<reboot ";
static const char rebootEnd[]      = "</reboot>";

#define XML_LEN(_s)     (sizeof(_s) - 1)

/* 0x12890 InitHealth (each D0 entry; original defect: the spin lock is created anew every time,
 * parented to the driver) */
BOOLEAN
InitHealth(VOID)
{
    if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->healthInfo.dpcSpinLock))) {
        DbgPrint("Unable to create heatlhInfo spin lock\n");
        return FALSE;
    }
    if (!gPdx->healthInfo.infoBuffer.Init(HEALTH_BUFFER_SIZE, HEALTH_BUFFER_THRESHOLD)) {
        return FALSE;
    }
    gPdx->healthInfo.gotData = FALSE;
    gPdx->healthInfo.healthSignaled = FALSE;
    gPdx->healthInfo.statsSectionStarted = FALSE;
    gPdx->healthInfo.healthSectionStarted = FALSE;
    gPdx->healthInfo.gotStatus = FALSE;
    return TRUE;
}

/* 0x12930 UnInitHealth */
VOID
UnInitHealth(VOID)
{
    DbgPrint("UninitHealth\n");
    gPdx->healthInfo.infoBuffer.Uninit();
}

/*
 * 0x12960 ProcessConfigMsg -- one HEALTH_OPCODE message (DispatchMessage, DPC level):
 *   command HEALTH_STAT_DONE (0)        close the sections, mark "status complete", signal
 *   command KVP_CMD (1), cmd HEALTH_ERROR (4) / HEALTH_STAT (5) / REBOOT_REQUEST (6)
 */
BOOLEAN
ProcessConfigMsg(
    PTsiiKeyValueParams msg
    )
{
    bool partial = false;               /* INFERRED: [ebp-0Dh], set but unused */
    UCHAR command;
    PTsiiKeyValueParams kvp;

    UNREFERENCED_PARAMETER(partial);

    command = msg->header.command;
    switch (command) {
    case KVP_CMD:
        kvp = msg;
        if (kvp->cmd == HEALTH_ERROR) {
            gPdx->healthInfo.gotData = TRUE;
            if (!gPdx->healthInfo.healthSectionStarted) {
                HealthStartTag();
            }
            if ((bool)ExtractKvp(kvp, HEALTH_ERROR) == false &&
                gPdx->healthInfo.infoBuffer.Size() > HEALTH_BUFFER_THRESHOLD) {
                FinalizeHealthBuffer();
                SignalHealthEvent();
                gPdx->healthInfo.healthSignaled = TRUE;
            }
        } else if (kvp->cmd == HEALTH_STAT) {
            gPdx->healthInfo.gotData = TRUE;
            if (gPdx->healthInfo.gotStatus) {
                /* first statistic after a completed report: start a new document */
                gPdx->healthInfo.gotStatus = FALSE;
                gPdx->healthInfo.infoBuffer.Flush();
                InitHealthBuffer();
            }
            if (!gPdx->healthInfo.healthSectionStarted) {
                HealthStartTag();
            }
            if ((bool)ExtractKvp(kvp, HEALTH_STAT) == false &&
                gPdx->healthInfo.infoBuffer.Size() > HEALTH_BUFFER_THRESHOLD) {
                FinalizeHealthBuffer();
                SignalHealthEvent();
                gPdx->healthInfo.healthSignaled = TRUE;
            }
        } else if (kvp->cmd == REBOOT_REQUEST) {
            DbgPrint("REBOOT_REQUEST\n");
            gPdx->healthInfo.gotData = TRUE;
            if (!gPdx->healthInfo.healthSectionStarted) {
                HealthStartTag();
            }
            if (gPdx->healthInfo.statsSectionStarted) {
                FinalizeStatsBuffer();
            }
            ExtractKvp(kvp, REBOOT_REQUEST);
            FinalizeHealthBuffer();
            SignalHealthEvent();
            gPdx->healthInfo.healthSignaled = TRUE;
        } else {
            DbgPrint("Unsupported Key-Value Pair Msg\n");
        }
        break;

    case HEALTH_STAT_DONE:
        if (!gPdx->healthInfo.healthSectionStarted) {
            HealthStartTag();
        }
        if (gPdx->healthInfo.statsSectionStarted) {
            FinalizeStatsBuffer();
        }
        FinalizeHealthBuffer();
        gPdx->healthInfo.gotStatus = TRUE;
        SignalHealthEvent();
        break;

    default:
        DbgPrint("Unsupported Msg\n");
        break;
    }
    return TRUE;
}

/*
 * 0x12BA0 ExtractKvp -- formats one key/value message as <key name="K"><![CDATA[V]]></key> and
 * appends it to the error/stats/reboot section. Returns TRUE while a continued key or value is
 * still incomplete.
 */
BOOLEAN
ExtractKvp(
    PTsiiKeyValueParams kvp,
    UCHAR type
    )
{
    /* continuation state across messages (0x168F8..0x168FB) */
    static bool contGotValueStart = false;
    static bool contGotKeyStart = false;
    static bool contValue = false;
    static bool contKey = false;
    int buffLen;
    unsigned char *buffPtr;
    unsigned char buff[1024];
    BOOLEAN partial;                    /* original defect: undefined for continuation > 2 */

    buffPtr = buff;
    buffLen = 0;

    if (kvp->continuation == CONTINUATION_NONE) {
        if (contKey == false && contValue == false) {
            /* complete pair in one message */
            memcpy(buffPtr, kvXmlStart, XML_LEN(kvXmlStart));
            buffPtr += XML_LEN(kvXmlStart);
            memcpy(buffPtr, kvp->key, kvp->kLen);
            buffPtr += kvp->kLen;
            memcpy(buffPtr, kvXmlMid, XML_LEN(kvXmlMid));
            buffPtr += XML_LEN(kvXmlMid);
            memcpy(buffPtr, cdataStart, XML_LEN(cdataStart));
            buffPtr += XML_LEN(cdataStart);
            memcpy(buffPtr, kvp->value, kvp->vLen);
            buffPtr += kvp->vLen;
            memcpy(buffPtr, cdataEnd, XML_LEN(cdataEnd));
            buffPtr += XML_LEN(cdataEnd);
            memcpy(buffPtr, kvXmlEnd, XML_LEN(kvXmlEnd));
            buffPtr += XML_LEN(kvXmlEnd);
            buffLen = kvp->kLen + kvp->vLen + XML_LEN(kvXmlStart) + XML_LEN(kvXmlMid) +
                      XML_LEN(cdataStart) + XML_LEN(cdataEnd) + XML_LEN(kvXmlEnd);
        } else if (contKey) {
            /* last part of a continued key, plus the value */
            memcpy(buffPtr, kvp->key, kvp->kLen);
            buffPtr += kvp->kLen;
            memcpy(buffPtr, kvXmlMid, XML_LEN(kvXmlMid));
            buffPtr += XML_LEN(kvXmlMid);
            memcpy(buffPtr, cdataStart, XML_LEN(cdataStart));
            buffPtr += XML_LEN(cdataStart);
            memcpy(buffPtr, kvp->value, kvp->vLen);
            buffPtr += kvp->vLen;
            memcpy(buffPtr, cdataEnd, XML_LEN(cdataEnd));
            buffPtr += XML_LEN(cdataEnd);
            memcpy(buffPtr, kvXmlEnd, XML_LEN(kvXmlEnd));
            buffLen = kvp->kLen + kvp->vLen + XML_LEN(kvXmlMid) + XML_LEN(cdataStart) +
                      XML_LEN(cdataEnd) + XML_LEN(kvXmlEnd);
        } else if (contValue) {
            /* last part of a continued value */
            memcpy(buffPtr, kvp->value, kvp->vLen);
            buffPtr += kvp->vLen;
            memcpy(buffPtr, cdataEnd, XML_LEN(cdataEnd));
            buffPtr += XML_LEN(cdataEnd);
            memcpy(buffPtr, kvXmlEnd, XML_LEN(kvXmlEnd));
            buffLen = kvp->vLen + XML_LEN(cdataEnd) + XML_LEN(kvXmlEnd);
        }
        partial = FALSE;
        contKey = false;
        contValue = false;
        contGotKeyStart = false;
        contGotValueStart = false;
    } else if (kvp->continuation == CONTINUATION_KEY) {
        if (!contGotKeyStart) {
            memcpy(buffPtr, kvXmlStart, XML_LEN(kvXmlStart));
            buffPtr += XML_LEN(kvXmlStart);
            buffLen += XML_LEN(kvXmlStart);
            contGotKeyStart = true;
        }
        memcpy(buffPtr, kvp->key, kvp->kLen);
        buffLen += kvp->kLen;
        partial = TRUE;
        contKey = true;
    } else if (kvp->continuation == CONTINUATION_VALUE) {
        if (!contGotValueStart) {
            memcpy(buffPtr, kvXmlMid, XML_LEN(kvXmlMid));
            buffPtr += XML_LEN(kvXmlMid);
            buffLen += XML_LEN(kvXmlMid);
            memcpy(buffPtr, cdataStart, XML_LEN(cdataStart));
            buffPtr += XML_LEN(cdataStart);
            buffLen += XML_LEN(cdataStart);
            contGotValueStart = true;
            contKey = false;
        }
        memcpy(buffPtr, kvp->value, kvp->vLen);
        buffLen += kvp->vLen;
        partial = TRUE;
        contValue = true;
    }

    if (type == HEALTH_ERROR) {
        WriteErrorToHealthBuffer((char *)buff, buffLen);
    } else if (type == HEALTH_STAT) {
        WriteStatToHealthBuffer((char *)buff, buffLen);
    } else if (type == REBOOT_REQUEST) {
        WriteRebootToHealthBuffer((char *)buff, buffLen);
    }
#pragma warning(suppress: 4701)
    return partial;
}

/* 0x13120 InitHealthBuffer -- empty the text (after GET_HEALTH returned it) */
VOID
InitHealthBuffer(VOID)
{
    WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);
    gPdx->healthInfo.infoBuffer.Flush();
    gPdx->healthInfo.healthSectionStarted = FALSE;
    WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);
}

/* 0x13170 HealthStartTag */
VOID
HealthStartTag(VOID)
{
    gPdx->healthInfo.infoBuffer.Write((char *)hlthStart, XML_LEN(hlthStart));
    gPdx->healthInfo.healthSectionStarted = TRUE;
}

/* 0x131A0 FinalizeStatsBuffer */
VOID
FinalizeStatsBuffer(VOID)
{
    gPdx->healthInfo.infoBuffer.Write((char *)hlthStatsEnd, XML_LEN(hlthStatsEnd));
    gPdx->healthInfo.statsSectionStarted = FALSE;
}

/* 0x131D0 FinalizeHealthBuffer */
VOID
FinalizeHealthBuffer(VOID)
{
    if (gPdx->healthInfo.gotData) {
        if (!gPdx->healthInfo.healthSectionStarted) {
            HealthStartTag();
        }
        if (gPdx->healthInfo.statsSectionStarted) {
            FinalizeStatsBuffer();
        }
        gPdx->healthInfo.infoBuffer.Write((char *)hlthEnd, XML_LEN(hlthEnd));
        gPdx->healthInfo.healthSectionStarted = FALSE;
        gPdx->healthInfo.gotData = FALSE;
    }
}

/* 0x13250 WriteErrorToHealthBuffer -- <error time="...">KVP</error> */
VOID
WriteErrorToHealthBuffer(
    char *buff,
    unsigned int len
    )
{
    TIME_FIELDS currTimeFields;
    LARGE_INTEGER currSysTime;
    char timeBuff[68];

    WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);
    gPdx->healthInfo.infoBuffer.Write((char *)errorStart, XML_LEN(errorStart));
    gPdx->healthInfo.infoBuffer.Write((char *)timeAttrStart, XML_LEN(timeAttrStart));
    KeQuerySystemTime(&currSysTime);
    RtlTimeToTimeFields(&currSysTime, &currTimeFields);
    sprintf(timeBuff, "%02d-%02d-%04d %02d:%02d:%02d",
            currTimeFields.Month, currTimeFields.Day, currTimeFields.Year,
            currTimeFields.Hour, currTimeFields.Minute, currTimeFields.Second);
    gPdx->healthInfo.infoBuffer.Write(timeBuff, (int)strlen(timeBuff));
    gPdx->healthInfo.infoBuffer.Write((char *)timeAttrEnd, XML_LEN(timeAttrEnd));
    gPdx->healthInfo.infoBuffer.Write(buff, len);
    gPdx->healthInfo.infoBuffer.Write((char *)errorEnd, XML_LEN(errorEnd));
    WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);
}

/* 0x13390 WriteStatToHealthBuffer -- opens <stats time="..."> once per report, then the KVP */
VOID
WriteStatToHealthBuffer(
    char *buff,
    unsigned int len
    )
{
    TIME_FIELDS currTimeFields;
    LARGE_INTEGER currSysTime;
    char timeBuff[68];
    int statsHdrLen = 0;                /* INFERRED name: [ebp-64h], counted but unused */

    WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);
    if (!gPdx->healthInfo.statsSectionStarted) {
        gPdx->healthInfo.infoBuffer.Write((char *)hlthStatsStart, XML_LEN(hlthStatsStart));
        statsHdrLen += XML_LEN(hlthStatsStart);
        gPdx->healthInfo.infoBuffer.Write((char *)timeAttrStart, XML_LEN(timeAttrStart));
        statsHdrLen += XML_LEN(timeAttrStart);
        KeQuerySystemTime(&currSysTime);
        RtlTimeToTimeFields(&currSysTime, &currTimeFields);
        sprintf(timeBuff, "%02d-%02d-%04d %02d:%02d:%02d",
                currTimeFields.Month, currTimeFields.Day, currTimeFields.Year,
                currTimeFields.Hour, currTimeFields.Minute, currTimeFields.Second);
        gPdx->healthInfo.infoBuffer.Write(timeBuff, (int)strlen(timeBuff));
        statsHdrLen += (int)strlen(timeBuff);
        gPdx->healthInfo.infoBuffer.Write((char *)timeAttrEnd, XML_LEN(timeAttrEnd));
        statsHdrLen += XML_LEN(timeAttrEnd);
        gPdx->healthInfo.statsSectionStarted = TRUE;
    }
    gPdx->healthInfo.infoBuffer.Write(buff, len);
    WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);
}

/* 0x13540 WriteRebootToHealthBuffer -- <reboot time="...">KVP</reboot> */
VOID
WriteRebootToHealthBuffer(
    char *buff,
    unsigned int len
    )
{
    TIME_FIELDS currTimeFields;
    LARGE_INTEGER currSysTime;
    char timeBuff[68];

    WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);
    gPdx->healthInfo.infoBuffer.Write((char *)rebootStart, XML_LEN(rebootStart));
    gPdx->healthInfo.infoBuffer.Write((char *)timeAttrStart, XML_LEN(timeAttrStart));
    KeQuerySystemTime(&currSysTime);
    RtlTimeToTimeFields(&currSysTime, &currTimeFields);
    sprintf(timeBuff, "%02d-%02d-%04d %02d:%02d:%02d",
            currTimeFields.Month, currTimeFields.Day, currTimeFields.Year,
            currTimeFields.Hour, currTimeFields.Minute, currTimeFields.Second);
    gPdx->healthInfo.infoBuffer.Write(timeBuff, (int)strlen(timeBuff));
    gPdx->healthInfo.infoBuffer.Write((char *)timeAttrEnd, XML_LEN(timeAttrEnd));
    gPdx->healthInfo.infoBuffer.Write(buff, len);
    gPdx->healthInfo.infoBuffer.Write((char *)rebootEnd, XML_LEN(rebootEnd));
    WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);
}
