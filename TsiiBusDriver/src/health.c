/*
 * health.c -- board statistics (STATS_OPCODE key/value messages) collected as XML:
 *
 *   <health><stats time="MM-DD-YYYY HH:MM:SS"><key name="K"><![CDATA[V]]></key>...</stats></health>
 *
 * IOCTL_TSII_GET_HEALTH closes the open elements, NUL-terminates, copies the text out and starts
 * a new document. The accumulator is a small "StringBuffer" class in the original (C++; the
 * trace strings say StringBuffer::Init/Uninit); here plain functions over TSII_STRING_BUFFER.
 */
#include "tsii_bus.h"

/* ------------------------------------------------------------------------------------------
 * StringBuffer (0x1BD10 .. 0x1C080)
 * ---------------------------------------------------------------------------------------- */

/* 0x1BD10 StringBuffer::Init (pool tags 'stbf' and 'tmpb') */
BOOLEAN
StringBufferInit(
    _Out_ PTSII_STRING_BUFFER Sb,
    _In_ LONG Size,
    _In_ LONG Threshold
    )
{
    DbgPrint("StringBuffer::Init()\n");
    Sb->Buffer = (PCHAR)ExAllocatePoolWithTag(NonPagedPool, Size, 'fbts');
    if (Sb->Buffer == NULL) {
        DbgPrint("Unable to allocate %u bytes of memory for StringBuffer\n", Size);
        return FALSE;
    }
    Sb->Temp = (PCHAR)ExAllocatePoolWithTag(NonPagedPool, Size, 'bpmt');
    if (Sb->Temp == NULL) {
        DbgPrint("Unable to allocate %u bytes of memory for temp StringBuffer\n", Size);
        return FALSE;
    }
    Sb->Length = 0;
    Sb->Size = Size;
    Sb->Cursor = Sb->Buffer;
    Sb->Threshold = Threshold;
    return TRUE;
}

/* 0x1BDF0 StringBuffer::Uninit */
VOID
StringBufferUninit(
    _Inout_ PTSII_STRING_BUFFER Sb
    )
{
    DbgPrint("StringBuffer::Uninit()\n");
    if (Sb->Temp != NULL) {
        ExFreePoolWithTag(Sb->Temp, 0);
        Sb->Temp = NULL;
    }
    if (Sb->Buffer != NULL) {
        ExFreePoolWithTag(Sb->Buffer, 0);
        Sb->Buffer = NULL;
    }
}

/* 0x1BFC0 StringBuffer::Reset */
VOID
StringBufferReset(
    _Inout_ PTSII_STRING_BUFFER Sb
    )
{
    Sb->Length = 0;
    Sb->Cursor = Sb->Buffer;
}

/*
 * 0x1BE70 StringBuffer::Append -- past the threshold (or the end) the buffer is discarded and
 * the new data written at the start ("saving most recent info").
 */
LONG
StringBufferAppend(
    _Inout_ PTSII_STRING_BUFFER Sb,
    _In_reads_bytes_(Length) const VOID *Data,
    _In_ LONG Length
    )
{
    LONG count;

    count = Length;
    if (Length > Sb->Size) {
        count = Sb->Size;
    } else if ((ULONG_PTR)(Sb->Cursor + Length) > (ULONG_PTR)(Sb->Buffer + Sb->Size)) {
        DbgPrint("String Buffer Limit Exceeded! Only writing %d bytes of incoming buffer!\n", Length);
        StringBufferReset(Sb);
    } else if ((ULONG_PTR)(Sb->Cursor + Length) > (ULONG_PTR)(Sb->Buffer + Sb->Threshold)) {
        DbgPrint("String Buffer Threshold reached %d, saving most recent info!\n", Sb->Threshold);
        StringBufferReset(Sb);
    }
    memcpy(Sb->Cursor, Data, count);
    Sb->Cursor += count;
    Sb->Length += count;
    return count;
}

/* 0x1BF80 StringBuffer::Terminate -- writes a NUL (counted in Length, cursor not advanced) */
PTSII_STRING_BUFFER
StringBufferTerminate(
    _Inout_ PTSII_STRING_BUFFER Sb
    )
{
    memset(Sb->Cursor, 0, 1);
    ++Sb->Length;
    return Sb;
}

/* 0x1BFF0 StringBuffer::CopyOut */
LONG
StringBufferCopyOut(
    _In_ PTSII_STRING_BUFFER Sb,
    _Out_writes_bytes_(Length) PVOID Destination,
    _In_ LONG Length
    )
{
    LONG count;

    count = Length;
    if (Length > Sb->Size) {
        DbgPrint("Requested %d bytes, but buffer only %d bytes in size\n", Length, Sb->Size);
        count = Sb->Size;
    }
    memcpy(Destination, Sb->Buffer, count);
    return count;
}

/* 0x1C060 StringBuffer::GetLength (IDA: unknown_libname_2) */
LONG
StringBufferLength(
    _In_ PTSII_STRING_BUFFER Sb
    )
{
    return Sb->Length;
}

/* 0x1C080 StringBuffer::GetFree */
LONG
StringBufferFree(
    _In_ PTSII_STRING_BUFFER Sb
    )
{
    return Sb->Size - Sb->Length;
}

/* ------------------------------------------------------------------------------------------
 * Health document (0x1B600 .. 0x1BAE0)
 * ---------------------------------------------------------------------------------------- */

/* 0x1B600 InitHealth (from D0Entry) */
BOOLEAN
InitHealth(VOID)
{
    if (WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->HealthLock) < 0) {
        DbgPrint("Unable to create heatlhInfo spin lock\n");
        return FALSE;
    }
    if (!StringBufferInit(&gPdx->HealthBuffer, 4096, 3584)) {
        DbgPrint("T2: Health buffer init failed\n");
        return FALSE;
    }
    gPdx->HealthAvailable = FALSE;
    gPdx->Health376 = FALSE;
    gPdx->StatsOpen = FALSE;
    gPdx->HealthOpen = FALSE;
    gPdx->Health387 = FALSE;
    return TRUE;
}

/* 0x1B6C0 UninitHealth (from D0Exit) */
VOID
UninitHealth(VOID)
{
    DbgPrint("UninitHealth\n");
    StringBufferUninit(&gPdx->HealthBuffer);
}

/* 0x1B9D0 */
static VOID
HealthOpenDocument(VOID)
{
    StringBufferAppend(&gPdx->HealthBuffer, "<health>", 8);
    gPdx->HealthOpen = TRUE;
}

/* 0x1BA10 */
static VOID
HealthCloseStats(VOID)
{
    StringBufferAppend(&gPdx->HealthBuffer, "</stats>", 8);
    gPdx->StatsOpen = FALSE;
}

/* 0x1BA50 HealthClose -- closes the document if anything was added since the last reset */
VOID
HealthClose(VOID)
{
    if (gPdx->HealthAvailable) {
        if (!gPdx->HealthOpen) {
            HealthOpenDocument();
        }
        if (gPdx->StatsOpen) {
            HealthCloseStats();
        }
        StringBufferAppend(&gPdx->HealthBuffer, "</health>", 9);
        gPdx->HealthOpen = FALSE;
        gPdx->HealthAvailable = FALSE;
    }
}

/* 0x1B960 HealthReset */
VOID
HealthReset(
    _In_ BOOLEAN Lock
    )
{
    if (Lock) {
        WdfSpinLockAcquire(gPdx->HealthLock);
    }
    StringBufferReset(&gPdx->HealthBuffer);
    gPdx->HealthOpen = FALSE;
    if (Lock) {
        WdfSpinLockRelease(gPdx->HealthLock);
    }
}

/* 0x1BAE0 -- appends one <key> element, opening a <stats time="..."> element first if needed.
 * The time is the system (UTC) time read from KUSER_SHARED_DATA. */
static VOID
HealthAppendStats(
    _In_reads_bytes_(Length) const VOID *Element,
    _In_ LONG Length
    )
{
    CHAR timeString[64];
    LARGE_INTEGER time;
    TIME_FIELDS timeFields;
    LONG written;

    written = 0;
    WdfSpinLockAcquire(gPdx->HealthLock);
    if (!gPdx->StatsOpen) {
        StringBufferAppend(&gPdx->HealthBuffer, "<stats ", 7);
        written += 7;
        StringBufferAppend(&gPdx->HealthBuffer, "time=\"", 6);
        written += 6;
        KeQuerySystemTime(&time);
        RtlTimeToTimeFields(&time, &timeFields);
        sprintf(timeString, "%02d-%02d-%04d %02d:%02d:%02d", timeFields.Month, timeFields.Day,
                timeFields.Year, timeFields.Hour, timeFields.Minute, timeFields.Second);
        StringBufferAppend(&gPdx->HealthBuffer, timeString, (LONG)strlen(timeString));
        written += (LONG)strlen(timeString);
        StringBufferAppend(&gPdx->HealthBuffer, "\">", 2);
        written += 2;
        gPdx->StatsOpen = TRUE;
    }
    StringBufferAppend(&gPdx->HealthBuffer, Element, Length);
    WdfSpinLockRelease(gPdx->HealthLock);
    UNREFERENCED_PARAMETER(written);
}

/* 0x1B760 -- formats <key name="K"><![CDATA[V]]></key> */
static BOOLEAN
HealthAppendKeyValue(
    _In_ PTsiiKeyValueParams Message
    )
{
    CHAR element[1024];
    PCHAR p;
    LONG unused;

    unused = 0;
    memcpy(element, "<key name=\"", 11);
    p = element + 11;
    memcpy(p, Message->key, Message->kLen);
    p += Message->kLen;
    *(PUSHORT)p = '>' << 8 | '"';
    p += 2;
    memcpy(p, "<![CDATA[", 9);
    p += 9;
    memcpy(p, Message->value, Message->vLen);
    p += Message->vLen;
    memcpy(p, "]]>", 3);
    p += 3;
    memcpy(p, "</key>", 6);
    p += 6;
    *p = '\0';
    HealthAppendStats(element, Message->kLen + Message->vLen + 31);
    UNREFERENCED_PARAMETER(unused);
    return FALSE;
}

/*
 * 0x1B6F0 ProcessHealthMsg -- STATS_OPCODE handler (msgq.c) and DIAG fc 9. Dropped when fewer
 * than 512 bytes are free.
 */
BOOLEAN
ProcessHealthMsg(
    _In_ PTsiiKeyValueParams Message
    )
{
    if (StringBufferFree(&gPdx->HealthBuffer) < 512) {
        return FALSE;
    }
    if (!gPdx->HealthOpen) {
        HealthOpenDocument();
    }
    HealthAppendKeyValue(Message);
    gPdx->HealthAvailable = TRUE;
    return TRUE;
}

/*
 * 0x1B4B0 IOCTL_TSII_GET_HEALTH -- output >= 4096 bytes; Information = text length incl. NUL.
 * Requires the Board to be open (message says "Decoder").
 */
VOID
TsiiGetHealth(
    _In_ WDFREQUEST Request
    )
{
    PVOID buffer;
    size_t length;
    LONG healthLength;
    PVOID outBuffer;
    NTSTATUS status;
    ULONG information;

    status = STATUS_UNSUCCESSFUL;
    information = 0;
    if (!gPdx->BoardOpen) {
        DbgPrint("Decoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestRetrieveOutputBuffer(Request, TSII_HEALTH_OUTPUT_SIZE, &buffer, &length);
    if (status < 0) {
        DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    outBuffer = buffer;
    WdfSpinLockAcquire(gPdx->HealthLock);
    HealthClose();
    StringBufferTerminate(&gPdx->HealthBuffer);
    healthLength = StringBufferLength(&gPdx->HealthBuffer);
    StringBufferCopyOut(&gPdx->HealthBuffer, outBuffer, healthLength);
    length = healthLength;
    information = healthLength;
    HealthReset(FALSE);
    WdfSpinLockRelease(gPdx->HealthLock);
    WdfRequestCompleteWithInformation(Request, status, information);
}
