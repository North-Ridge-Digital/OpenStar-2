/*
 * tsii_health.cpp - board health XML, tsii_bus.sys 1.0.9 (The 3D Crew).
 *
 * The card's health module sends HEALTH_OPCODE messages (TsiiKeyValueStruct) between
 * CFGRPT_START and CFGRPT_STOP (SendDecoderStartHealthCmd / SendDecoderStopHealthCmd). Each key/value
 * is appended to healthInfo.infoBuffer as XML; keys or values over 255 bytes arrive in several
 * messages (continuation = CONTINUATION_KEY / CONTINUATION_VALUE). Errors and stats values are
 * wrapped in CDATA. When the buffer passes HEALTH_BUFFER_FULL_THRESHOLD, or a reboot request /
 * board statistics / end of stats arrives, the report is closed and the listeners are signalled.
 */
#include "tsii_precomp.h"

const char kvXmlStart[]         = "<key name=\"";
const char kvXmlMid[]           = "\">";
const char kvXmlEnd[]           = "</key>";
const char cdataStart[]         = "<![CDATA[";
const char cdataEnd[]           = "]]>";
const char hlthStatsStart[]     = "<stats ";
const char hlthStatsEnd[]       = "</stats>";
const char errorStart[]         = "<error ";
const char errorEnd[]           = "</error>";
const char hlthStart[]          = "<health>";
const char hlthEnd[]            = "</health>";
const char timeAttrStart[]      = "time=\"";
const char timeAttrEnd[]        = "\">";
const char rebootStart[]        = "<reboot ";
const char rebootEnd[]          = "</reboot>";
const char boardstatsStart[]    = "<boardstats ";
const char boardstatsEnd[]      = "</boardstats>";

#define XML_LEN(s)  (sizeof(s) - 1)

/* continuation state of a key or value split over several messages */
static bool contGotValueStart;
static bool contGotKeyStart;
static bool contValue;
static bool contKey;

/* 0x1A200 InitHealth */
UCHAR InitHealth(VOID)
{
    if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->healthInfo.dpcSpinLock)))
    {
        DbgPrint("Unable to create heatlhInfo spin lock\n");
        return FALSE;
    }

    if (!gPdx->healthInfo.infoBuffer.Init(HEALTH_BUFFER_SIZE, HEALTH_BUFFER_FULL_THRESHOLD))
        return FALSE;

    gPdx->healthInfo.gotData = FALSE;
    gPdx->healthInfo.healthSignaled = FALSE;
    gPdx->healthInfo.statsSectionStarted = FALSE;
    gPdx->healthInfo.healthSectionStarted = FALSE;
    gPdx->healthInfo.gotStatus = FALSE;

    return TRUE;
}

/* 0x1A2B0 UnInitHealth */
VOID UnInitHealth(VOID)
{
    DbgPrint("UninitHealth\n");
    gPdx->healthInfo.infoBuffer.Uninit();
}

/* 0x1A2E0 ProcessConfigMsg - HEALTH_OPCODE messages from the card (DPC level) */
UCHAR ProcessConfigMsg(PTsiiKeyValueParams msg)
{
    UCHAR overwrite;
    UCHAR cmd;
    PTsiiKeyValueParams kvp;

    overwrite = FALSE;
    cmd = msg->header.command;

    switch (cmd)
    {
    case KVP_CMD:
        kvp = msg;

        if (kvp->cmd == HEALTH_ERROR)
        {
            DbgPrint("HEALTH_ERROR\n");
            gPdx->healthInfo.gotData = TRUE;

            if (!gPdx->healthInfo.healthSectionStarted)
                HealthStartTag();

            bool partial = ExtractKvp(msg, HEALTH_ERROR);
            if (!partial && (gPdx->healthInfo.infoBuffer.Size() > HEALTH_BUFFER_FULL_THRESHOLD))
            {
                FinalizeHealthBuffer();
                SignalHealthEvent();
                gPdx->healthInfo.healthSignaled = TRUE;
            }
        }
        else if (kvp->cmd == HEALTH_STAT)
        {
            DbgPrint("HEALTH_STAT\n");
            gPdx->healthInfo.gotData = TRUE;

            /* a new stats sequence after HEALTH_STAT_DONE starts a new report */
            if (gPdx->healthInfo.gotStatus)
            {
                gPdx->healthInfo.gotStatus = FALSE;
                gPdx->healthInfo.infoBuffer.Flush();
                InitHealthBuffer();
            }

            if (!gPdx->healthInfo.healthSectionStarted)
                HealthStartTag();

            bool partial = ExtractKvp(msg, HEALTH_STAT);
            if (!partial && (gPdx->healthInfo.infoBuffer.Size() > HEALTH_BUFFER_FULL_THRESHOLD))
            {
                FinalizeHealthBuffer();
                SignalHealthEvent();
                gPdx->healthInfo.healthSignaled = TRUE;
            }
        }
        else if (kvp->cmd == REBOOT_REQUEST)
        {
            DbgPrint("REBOOT_REQUEST\n");
            gPdx->healthInfo.gotData = TRUE;

            if (!gPdx->healthInfo.healthSectionStarted)
                HealthStartTag();

            if (gPdx->healthInfo.statsSectionStarted)
                FinalizeStatsBuffer();

            ExtractKvp(msg, REBOOT_REQUEST);
            FinalizeHealthBuffer();
            SignalHealthEvent();
            gPdx->healthInfo.healthSignaled = TRUE;
        }
        else if (kvp->cmd == BOARD_STATISTICS)
        {
            DbgPrint("BOARD_STATISTICS\n");
            gPdx->healthInfo.gotData = TRUE;

            if (!gPdx->healthInfo.healthSectionStarted)
                HealthStartTag();

            if (gPdx->healthInfo.statsSectionStarted)
                FinalizeStatsBuffer();

            ExtractKvp(msg, BOARD_STATISTICS);
            FinalizeHealthBuffer();
            SignalHealthEvent();
            gPdx->healthInfo.healthSignaled = TRUE;
        }
        else
        {
            DbgPrint("Unsupported Key-Value Pair Msg\n");
        }
        break;

    case HEALTH_STAT_DONE:
        DbgPrint("HEALTH_STAT_DONE\n");

        if (gPdx->healthInfo.statsSectionStarted)
            FinalizeStatsBuffer();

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
 * 0x1A5B0 ExtractKvp
 * Formats one key/value message as <key name="k">v</key> (v in CDATA for errors and stats) and
 * appends it to the section for its type. Returns TRUE while a split key/value is incomplete.
 */
UCHAR ExtractKvp(PTsiiKeyValueParams kvp, UCHAR type)
{
    UCHAR needCDATA;
    UINT32 buffLen;
    PUCHAR buffPtr;
    UCHAR buff[1024];
    UCHAR partial;

    buffPtr = buff;
    buffLen = 0;

    switch (type)
    {
    case HEALTH_ERROR:
    case HEALTH_STAT:
        needCDATA = TRUE;
        break;
    default:
        needCDATA = FALSE;
        break;
    }

    if (kvp->continuation == CONTINUATION_NONE)
    {
        if (!contKey && !contValue)
        {
            /* the whole pair in one message */
            memcpy(buffPtr, kvXmlStart, XML_LEN(kvXmlStart));
            buffPtr += XML_LEN(kvXmlStart);
            buffLen += XML_LEN(kvXmlStart);

            memcpy(buffPtr, kvp->key, kvp->kLen);
            buffPtr += kvp->kLen;
            buffLen += kvp->kLen;

            memcpy(buffPtr, kvXmlMid, XML_LEN(kvXmlMid));
            buffPtr += XML_LEN(kvXmlMid);
            buffLen += XML_LEN(kvXmlMid);

            if (needCDATA)
            {
                memcpy(buffPtr, cdataStart, XML_LEN(cdataStart));
                buffPtr += XML_LEN(cdataStart);
                buffLen += XML_LEN(cdataStart);
            }

            memcpy(buffPtr, kvp->value, kvp->vLen);
            buffPtr += kvp->vLen;
            buffLen += kvp->vLen;

            if (needCDATA)
            {
                memcpy(buffPtr, cdataEnd, XML_LEN(cdataEnd));
                buffPtr += XML_LEN(cdataEnd);
                buffLen += XML_LEN(cdataEnd);
            }

            memcpy(buffPtr, kvXmlEnd, XML_LEN(kvXmlEnd));
            buffPtr += XML_LEN(kvXmlEnd);
            buffLen += XML_LEN(kvXmlEnd);
        }
        else
        {
            if (contKey)
            {
                /* last piece of a split key, and the value */
                memcpy(buffPtr, kvp->key, kvp->kLen);
                buffPtr += kvp->kLen;
                buffLen += kvp->kLen;

                memcpy(buffPtr, kvXmlMid, XML_LEN(kvXmlMid));
                buffPtr += XML_LEN(kvXmlMid);
                buffLen += XML_LEN(kvXmlMid);

                if (needCDATA)
                {
                    memcpy(buffPtr, cdataStart, XML_LEN(cdataStart));
                    buffPtr += XML_LEN(cdataStart);
                    buffLen += XML_LEN(cdataStart);
                }

                memcpy(buffPtr, kvp->value, kvp->vLen);
                buffPtr += kvp->vLen;
                buffLen += kvp->vLen;

                if (needCDATA)
                {
                    memcpy(buffPtr, cdataEnd, XML_LEN(cdataEnd));
                    buffPtr += XML_LEN(cdataEnd);
                    buffLen += XML_LEN(cdataEnd);
                }

                memcpy(buffPtr, kvXmlEnd, XML_LEN(kvXmlEnd));
                buffPtr += XML_LEN(kvXmlEnd);
                buffLen += XML_LEN(kvXmlEnd);
            }
            else if (contValue)
            {
                /* last piece of a split value */
                memcpy(buffPtr, kvp->value, kvp->vLen);
                buffPtr += kvp->vLen;
                buffLen += kvp->vLen;

                if (needCDATA)
                {
                    memcpy(buffPtr, cdataEnd, XML_LEN(cdataEnd));
                    buffPtr += XML_LEN(cdataEnd);
                    buffLen += XML_LEN(cdataEnd);
                }

                memcpy(buffPtr, kvXmlEnd, XML_LEN(kvXmlEnd));
                buffPtr += XML_LEN(kvXmlEnd);
                buffLen += XML_LEN(kvXmlEnd);
            }
        }

        partial = FALSE;
        contKey = false;
        contValue = false;
        contGotKeyStart = false;
        contGotValueStart = false;
    }
    else if (kvp->continuation == CONTINUATION_KEY)
    {
        if (!contGotKeyStart)
        {
            memcpy(buffPtr, kvXmlStart, XML_LEN(kvXmlStart));
            buffPtr += XML_LEN(kvXmlStart);
            buffLen += XML_LEN(kvXmlStart);
            contGotKeyStart = true;
        }

        memcpy(buffPtr, kvp->key, kvp->kLen);
        buffPtr += kvp->kLen;
        buffLen += kvp->kLen;

        partial = TRUE;
        contKey = true;
    }
    else if (kvp->continuation == CONTINUATION_VALUE)
    {
        if (!contGotValueStart)
        {
            memcpy(buffPtr, kvXmlMid, XML_LEN(kvXmlMid));
            buffPtr += XML_LEN(kvXmlMid);
            buffLen += XML_LEN(kvXmlMid);

            if (needCDATA)
            {
                memcpy(buffPtr, cdataStart, XML_LEN(cdataStart));
                buffPtr += XML_LEN(cdataStart);
                buffLen += XML_LEN(cdataStart);
            }

            contGotValueStart = true;
            contKey = false;
        }

        memcpy(buffPtr, kvp->value, kvp->vLen);
        buffPtr += kvp->vLen;
        buffLen += kvp->vLen;

        partial = TRUE;
        contValue = true;
    }
    /* original defect: any other continuation value returns partial uninitialised */

    switch (type)
    {
    case HEALTH_ERROR:
        WriteErrorToHealthBuffer((char *)buff, buffLen);
        break;
    case HEALTH_STAT:
        WriteStatToHealthBuffer((char *)buff, buffLen);
        break;
    case REBOOT_REQUEST:
        WriteRebootToHealthBuffer((char *)buff, buffLen);
        break;
    case BOARD_STATISTICS:
        WriteBoardstatsToHealthBuffer((char *)buff, buffLen);
        break;
    default:
        break;
    }

    return partial;
}

/* 0x1ACC0 InitHealthBuffer */
VOID InitHealthBuffer(VOID)
{
    WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);
    gPdx->healthInfo.infoBuffer.Flush();
    gPdx->healthInfo.healthSectionStarted = FALSE;
    WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);
}

/* 0x1AD10 HealthStartTag */
VOID HealthStartTag(VOID)
{
    gPdx->healthInfo.infoBuffer.Write((char *)hlthStart, XML_LEN(hlthStart));
    gPdx->healthInfo.healthSectionStarted = TRUE;
}

/* 0x1AD40 FinalizeStatsBuffer */
VOID FinalizeStatsBuffer(VOID)
{
    gPdx->healthInfo.infoBuffer.Write((char *)hlthStatsEnd, XML_LEN(hlthStatsEnd));
    gPdx->healthInfo.statsSectionStarted = FALSE;
}

/* 0x1AD70 FinalizeHealthBuffer */
VOID FinalizeHealthBuffer(VOID)
{
    if (gPdx->healthInfo.gotData)
    {
        if (!gPdx->healthInfo.healthSectionStarted)
            HealthStartTag();

        if (gPdx->healthInfo.statsSectionStarted)
            FinalizeStatsBuffer();

        gPdx->healthInfo.infoBuffer.Write((char *)hlthEnd, XML_LEN(hlthEnd));
        gPdx->healthInfo.healthSectionStarted = FALSE;
        gPdx->healthInfo.gotData = FALSE;
    }
}

/* 0x1ADF0 WriteErrorToHealthBuffer - <error time="MM-DD-YYYY hh:mm:ss">...</error> */
VOID WriteErrorToHealthBuffer(char *buff, UINT32 len)
{
    LARGE_INTEGER currSysTime;
    TIME_FIELDS currTimeFields;
    char timeBuff[64];

    WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);

    gPdx->healthInfo.infoBuffer.Write((char *)errorStart, XML_LEN(errorStart));
    gPdx->healthInfo.infoBuffer.Write((char *)timeAttrStart, XML_LEN(timeAttrStart));

    KeQuerySystemTime(&currSysTime);
    RtlTimeToTimeFields(&currSysTime, &currTimeFields);
    sprintf(timeBuff, "%02d-%02d-%04d %02d:%02d:%02d", currTimeFields.Month, currTimeFields.Day,
            currTimeFields.Year, currTimeFields.Hour, currTimeFields.Minute, currTimeFields.Second);
    gPdx->healthInfo.infoBuffer.Write(timeBuff, strlen(timeBuff));

    gPdx->healthInfo.infoBuffer.Write((char *)timeAttrEnd, XML_LEN(timeAttrEnd));
    gPdx->healthInfo.infoBuffer.Write(buff, len);
    gPdx->healthInfo.infoBuffer.Write((char *)errorEnd, XML_LEN(errorEnd));

    WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);
}

/* 0x1AF40 WriteStatToHealthBuffer - stats share one <stats time="..."> section */
VOID WriteStatToHealthBuffer(char *buff, UINT32 len)
{
    UINT32 statsLen;
    LARGE_INTEGER currSysTime;
    TIME_FIELDS currTimeFields;
    char timeBuff[64];

    statsLen = 0;

    WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);

    if (!gPdx->healthInfo.statsSectionStarted)
    {
        gPdx->healthInfo.infoBuffer.Write((char *)hlthStatsStart, XML_LEN(hlthStatsStart));
        statsLen += XML_LEN(hlthStatsStart);
        gPdx->healthInfo.infoBuffer.Write((char *)timeAttrStart, XML_LEN(timeAttrStart));
        statsLen += XML_LEN(timeAttrStart);

        KeQuerySystemTime(&currSysTime);
        RtlTimeToTimeFields(&currSysTime, &currTimeFields);
        sprintf(timeBuff, "%02d-%02d-%04d %02d:%02d:%02d", currTimeFields.Month, currTimeFields.Day,
                currTimeFields.Year, currTimeFields.Hour, currTimeFields.Minute, currTimeFields.Second);
        gPdx->healthInfo.infoBuffer.Write(timeBuff, strlen(timeBuff));
        statsLen += strlen(timeBuff);

        gPdx->healthInfo.infoBuffer.Write((char *)timeAttrEnd, XML_LEN(timeAttrEnd));
        statsLen += XML_LEN(timeAttrEnd);

        gPdx->healthInfo.statsSectionStarted = TRUE;
    }

    gPdx->healthInfo.infoBuffer.Write(buff, len);

    WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);
}

/* 0x1B100 WriteRebootToHealthBuffer - <reboot time="...">...</reboot> */
VOID WriteRebootToHealthBuffer(char *buff, UINT32 len)
{
    LARGE_INTEGER currSysTime;
    TIME_FIELDS currTimeFields;
    char timeBuff[64];

    WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);

    gPdx->healthInfo.infoBuffer.Write((char *)rebootStart, XML_LEN(rebootStart));
    gPdx->healthInfo.infoBuffer.Write((char *)timeAttrStart, XML_LEN(timeAttrStart));

    KeQuerySystemTime(&currSysTime);
    RtlTimeToTimeFields(&currSysTime, &currTimeFields);
    sprintf(timeBuff, "%02d-%02d-%04d %02d:%02d:%02d", currTimeFields.Month, currTimeFields.Day,
            currTimeFields.Year, currTimeFields.Hour, currTimeFields.Minute, currTimeFields.Second);
    gPdx->healthInfo.infoBuffer.Write(timeBuff, strlen(timeBuff));

    gPdx->healthInfo.infoBuffer.Write((char *)timeAttrEnd, XML_LEN(timeAttrEnd));
    gPdx->healthInfo.infoBuffer.Write(buff, len);
    gPdx->healthInfo.infoBuffer.Write((char *)rebootEnd, XML_LEN(rebootEnd));

    WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);
}

/* 0x1B250 WriteBoardstatsToHealthBuffer - <boardstats time="...">...</boardstats> */
VOID WriteBoardstatsToHealthBuffer(char *buff, UINT32 len)
{
    UINT32 statsLen;
    LARGE_INTEGER currSysTime;
    TIME_FIELDS currTimeFields;
    char timeBuff[64];

    statsLen = 0;

    WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);

    gPdx->healthInfo.infoBuffer.Write((char *)boardstatsStart, XML_LEN(boardstatsStart));
    statsLen += XML_LEN(boardstatsStart);
    gPdx->healthInfo.infoBuffer.Write((char *)timeAttrStart, XML_LEN(timeAttrStart));
    statsLen += XML_LEN(timeAttrStart);

    KeQuerySystemTime(&currSysTime);
    RtlTimeToTimeFields(&currSysTime, &currTimeFields);
    sprintf(timeBuff, "%02d-%02d-%04d %02d:%02d:%02d", currTimeFields.Month, currTimeFields.Day,
            currTimeFields.Year, currTimeFields.Hour, currTimeFields.Minute, currTimeFields.Second);
    gPdx->healthInfo.infoBuffer.Write(timeBuff, strlen(timeBuff));
    statsLen += strlen(timeBuff);

    gPdx->healthInfo.infoBuffer.Write((char *)timeAttrEnd, XML_LEN(timeAttrEnd));
    statsLen += XML_LEN(timeAttrEnd);

    gPdx->healthInfo.infoBuffer.Write(buff, len);
    gPdx->healthInfo.infoBuffer.Write((char *)boardstatsEnd, XML_LEN(boardstatsEnd));

    WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);
}
