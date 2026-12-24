/*
 * tsii_wdfrequest.c -- searching the manual queues (original: sys\tsii_wdfrequest.cpp, named by
 * the __FILE__ strings below). Each helper is the WDK "WdfIoQueueFindRequest" sample loop with a
 * different match predicate; STATUS_NOT_FOUND (the found request vanished) restarts the scan.
 *
 * The WdfObjectDereference() and ASSERT() expansions are written out with the original line
 * numbers so that the rebuilt binary passes the same arguments to WdfObjectDereferenceActual /
 * RtlAssert as TSII_BUS.sys 6.12 does.
 */
#include "tsii_bus.h"

#define TSII_DEREFERENCE(_handle, _line) \
    WdfObjectDereferenceActual((_handle), NULL, (_line), (PCHAR)TSII_WDFREQUEST_CPP)

/*
 * 0x1A0A0 TsiiRetrieveRequest -- first request on Queue with IoControlCode. The find/retrieve
 * calls are made under the queue's object lock (only this helper does that).
 */
NTSTATUS
TsiiRetrieveRequest(
    _In_ WDFQUEUE Queue,
    _In_ ULONG IoControlCode,
    _Out_ WDFREQUEST *Request
    )
{
    WDF_REQUEST_PARAMETERS params;
    WDFREQUEST prevTagRequest;
    NTSTATUS status;
    WDFREQUEST tagRequest;
    BOOLEAN assertResult;

    status = STATUS_UNSUCCESSFUL;
    WDF_REQUEST_PARAMETERS_INIT(&params);                                   /* 0x1A8E0 */
    *Request = NULL;
    tagRequest = NULL;
    prevTagRequest = NULL;
    for (;;) {
        WDF_REQUEST_PARAMETERS_INIT(&params);
        WdfObjectAcquireLock(Queue);
        status = WdfIoQueueFindRequest(Queue, prevTagRequest, NULL, &params, &tagRequest);
        WdfObjectReleaseLock(Queue);
        if (prevTagRequest != NULL) {
            TSII_DEREFERENCE(prevTagRequest, 36);
        }
        if (status == STATUS_NO_MORE_ENTRIES) {
            return STATUS_UNSUCCESSFUL;
        }
        if (status == STATUS_NOT_FOUND) {
            tagRequest = NULL;
            prevTagRequest = NULL;
            continue;
        }
        if (status < 0) {
            DbgPrint("WdfIoQueueFindRequest failed %d!\n", status);
            return STATUS_UNSUCCESSFUL;
        }
        if (IoControlCode != params.Parameters.DeviceIoControl.IoControlCode) {
            prevTagRequest = tagRequest;
            continue;
        }
        WdfObjectAcquireLock(Queue);
        status = WdfIoQueueRetrieveFoundRequest(Queue, tagRequest, Request);
        WdfObjectReleaseLock(Queue);
        TSII_DEREFERENCE(tagRequest, 69);
        if (status == STATUS_NOT_FOUND) {
            tagRequest = NULL;
            prevTagRequest = NULL;
            continue;
        }
        break;
    }
    if (status < 0) {
        DbgPrint("WdfIoQueueRetrieveNextRequest failed %d!\n", status);
        return STATUS_UNSUCCESSFUL;
    }
    if (*Request == tagRequest) {
        assertResult = TRUE;
    } else {
        RtlAssert((PVOID)"*Request == tagRequest", (PVOID)TSII_WDFREQUEST_CPP, 90, NULL);
        assertResult = FALSE;
    }
    UNREFERENCED_PARAMETER(assertResult);
    return STATUS_SUCCESS;
}

/*
 * 0x1A2D0 TsiiRetrieveTimeCodeRequest -- first SIGNAL_* request (IoControlCode) of TimeSource
 * whose signal time is now or already passed relative to Vitc (TsiiCompareVitc 0 or -1).
 */
NTSTATUS
TsiiRetrieveTimeCodeRequest(
    _In_ WDFQUEUE Queue,
    _In_ ULONG IoControlCode,
    _Out_ WDFREQUEST *Request,
    _In_ ULONG Vitc,
    _In_ UCHAR TimeSource
    )
{
    WDF_REQUEST_PARAMETERS params;
    WDFREQUEST tagRequest;
    WDFREQUEST prevTagRequest;
    NTSTATUS status;
    PSIGNAL_CONTEXT signalContext;
    PUCHAR time;
    LONG compare;

    status = STATUS_UNSUCCESSFUL;
    WDF_REQUEST_PARAMETERS_INIT(&params);
    *Request = NULL;
    tagRequest = NULL;
    prevTagRequest = NULL;
    for (;;) {
        WDF_REQUEST_PARAMETERS_INIT(&params);
        status = WdfIoQueueFindRequest(Queue, prevTagRequest, NULL, &params, &tagRequest);
        if (prevTagRequest != NULL) {
            TSII_DEREFERENCE(prevTagRequest, 137);
        }
        if (status == STATUS_NO_MORE_ENTRIES) {
            return STATUS_UNSUCCESSFUL;
        }
        if (status == STATUS_NOT_FOUND) {
            DbgPrint("STATUS_NOT_FOUND\n");
            tagRequest = NULL;
            prevTagRequest = NULL;
            continue;
        }
        if (status < 0) {
            DbgPrint("WdfIoQueueFindRequest failed %d!\n", status);
            return STATUS_UNSUCCESSFUL;
        }
        if (IoControlCode != params.Parameters.DeviceIoControl.IoControlCode) {
            prevTagRequest = tagRequest;
            continue;
        }
        signalContext = NULL;
        signalContext = TsiiGetSignalContext(tagRequest);
        if (signalContext->TimeSource != TimeSource) {
            prevTagRequest = tagRequest;
            continue;
        }
        time = (PUCHAR)&signalContext->SignalTime;
        compare = TsiiCompareVitc(signalContext->SignalTime, Vitc);
        if (compare != -1 && compare != 0) {
            DbgPrint("Time %d:%d:%d:%d\n outside valid window", time[0], time[1], time[2], time[3]);
            prevTagRequest = tagRequest;
            continue;
        }
        DbgPrint("*Time Match* %d:%d:%d:%d\n", time[0], time[1], time[2], time[3]);
        status = WdfIoQueueRetrieveFoundRequest(Queue, tagRequest, Request);
        TSII_DEREFERENCE(tagRequest, 189);
        if (status == STATUS_NOT_FOUND) {
            DbgPrint("STATUS_NOT_FOUND 2\n");
            tagRequest = NULL;
            prevTagRequest = NULL;
            continue;
        }
        break;
    }
    if (status >= 0) {
        return STATUS_SUCCESS;
    }
    DbgPrint("WdfIoQueueRetrieveNextRequest failed %d!\n", status);
    return STATUS_UNSUCCESSFUL;
}

/*
 * 0x1A570 TsiiRetrieveEventRequest -- first request (IoControlCode) whose SIGNAL_CONTEXT
 * carries EventHandle (used by BOARD_CANCEL_TIMECODE).
 */
NTSTATUS
TsiiRetrieveEventRequest(
    _In_ WDFQUEUE Queue,
    _In_ ULONG IoControlCode,
    _Out_ WDFREQUEST *Request,
    _In_ LONGLONG EventHandle
    )
{
    WDF_REQUEST_PARAMETERS params;
    WDFREQUEST tagRequest;
    WDFREQUEST prevTagRequest;
    NTSTATUS status;
    PSIGNAL_CONTEXT signalContext;

    status = STATUS_UNSUCCESSFUL;
    WDF_REQUEST_PARAMETERS_INIT(&params);
    *Request = NULL;
    tagRequest = NULL;
    prevTagRequest = NULL;
    for (;;) {
        WDF_REQUEST_PARAMETERS_INIT(&params);
        status = WdfIoQueueFindRequest(Queue, prevTagRequest, NULL, &params, &tagRequest);
        if (prevTagRequest != NULL) {
            TSII_DEREFERENCE(prevTagRequest, 256);
        }
        if (status == STATUS_NO_MORE_ENTRIES) {
            return STATUS_UNSUCCESSFUL;
        }
        if (status == STATUS_NOT_FOUND) {
            DbgPrint("STATUS_NOT_FOUND\n");
            tagRequest = NULL;
            prevTagRequest = NULL;
            continue;
        }
        if (status < 0) {
            DbgPrint("WdfIoQueueFindRequest failed %d!\n", status);
            return STATUS_UNSUCCESSFUL;
        }
        if (IoControlCode != params.Parameters.DeviceIoControl.IoControlCode) {
            prevTagRequest = tagRequest;
            continue;
        }
        signalContext = NULL;
        signalContext = TsiiGetSignalContext(tagRequest);
        if (signalContext->EventHandle != EventHandle) {
            prevTagRequest = tagRequest;
            continue;
        }
        DbgPrint("*Handle Match* 0x%08x\n", EventHandle);
        status = WdfIoQueueRetrieveFoundRequest(Queue, tagRequest, Request);
        TSII_DEREFERENCE(tagRequest, 300);
        if (status == STATUS_NOT_FOUND) {
            DbgPrint("STATUS_NOT_FOUND 2\n");
            tagRequest = NULL;
            prevTagRequest = NULL;
            continue;
        }
        break;
    }
    if (status >= 0) {
        return STATUS_SUCCESS;
    }
    DbgPrint("WdfIoQueueRetrieveNextRequest failed %d!\n", status);
    return STATUS_UNSUCCESSFUL;
}
