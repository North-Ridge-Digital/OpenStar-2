/*
 * tsii_wdfrequest.cpp - finding a parked request in a manual queue, tsii_bus.sys 1.0.9
 * (The 3D Crew). The pattern is the WDK sample's WdfIoQueueFindRequest /
 * WdfIoQueueRetrieveFoundRequest walk, with a match on IOCTL code, then on the request's
 * SIGNAL_CONTEXT (time code and time source, or the caller's event handle).
 */
#define TSII_SOURCE_FILE TSII_ORIGINAL_SOURCE_DIR "tsii_wdfrequest.cpp"
#include "tsii_precomp.h"

/* 0x18630 TsiiGetPendingIoctlRequest - the first request on Queue with IOCTL code FunctionCode */
NTSTATUS TsiiGetPendingIoctlRequest(WDFQUEUE Queue, ULONG FunctionCode, WDFREQUEST *Request)
{
    NTSTATUS status;
    WDFREQUEST prevTagRequest;
    WDFREQUEST tagRequest;
    WDF_REQUEST_PARAMETERS params;

    status = STATUS_UNSUCCESSFUL;

    WDF_REQUEST_PARAMETERS_INIT(&params);

    *Request = NULL;
    prevTagRequest = tagRequest = NULL;

    do
    {
        WDF_REQUEST_PARAMETERS_INIT(&params);

        WdfObjectAcquireLock(Queue);
        status = WdfIoQueueFindRequest(Queue, prevTagRequest, NULL, &params, &tagRequest);
        WdfObjectReleaseLock(Queue);

        if (prevTagRequest)
            TSII_OBJECT_DEREFERENCE(prevTagRequest, 36);

        if (status == STATUS_NO_MORE_ENTRIES)
            return STATUS_UNSUCCESSFUL;

        if (status == STATUS_NOT_FOUND)
        {
            /* the previous request went away, start over */
            prevTagRequest = tagRequest = NULL;
            continue;
        }

        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfIoQueueFindRequest failed %d!\n", status);
            return STATUS_UNSUCCESSFUL;
        }

        if (FunctionCode == params.Parameters.DeviceIoControl.IoControlCode)
        {
            WdfObjectAcquireLock(Queue);
            status = WdfIoQueueRetrieveFoundRequest(Queue, tagRequest, Request);
            WdfObjectReleaseLock(Queue);

            TSII_OBJECT_DEREFERENCE(tagRequest, 69);

            if (status == STATUS_NOT_FOUND)
            {
                prevTagRequest = tagRequest = NULL;
                continue;
            }

            if (!NT_SUCCESS(status))
            {
                DbgPrint("WdfIoQueueRetrieveNextRequest failed %d!\n", status);
                return STATUS_UNSUCCESSFUL;
            }

            TSII_ASSERT(*Request == tagRequest, 90);
            return STATUS_SUCCESS;
        }
        else
        {
            prevTagRequest = tagRequest;
            continue;
        }
    } while (TRUE);
}

/*
 * 0x187E0 TsiiGetPendingSignalRequest
 * The first request on Queue with IOCTL code FunctionCode, time source timeSource and a signal
 * time at or just before v (CompareTimeCodes -1 or 0).
 */
NTSTATUS TsiiGetPendingSignalRequest(WDFQUEUE Queue, ULONG FunctionCode, WDFREQUEST *Request,
                                     TSII_VITC v, UCHAR timeSource)
{
    int match;
    PSIGNAL_CONTEXT signalContext;
    NTSTATUS status;
    WDFREQUEST prevRequest;
    WDFREQUEST signalRequest;
    WDF_REQUEST_PARAMETERS params;

    WDF_REQUEST_PARAMETERS_INIT(&params);

    *Request = NULL;
    prevRequest = signalRequest = NULL;

    do
    {
        WDF_REQUEST_PARAMETERS_INIT(&params);

        /* original defect: unlike TsiiGetPendingIoctlRequest the queue lock is not taken */
        status = WdfIoQueueFindRequest(Queue, prevRequest, NULL, &params, &signalRequest);

        if (prevRequest)
            TSII_OBJECT_DEREFERENCE(prevRequest, 137);

        if (status == STATUS_NO_MORE_ENTRIES)
            return STATUS_UNSUCCESSFUL;

        if (status == STATUS_NOT_FOUND)
        {
            DbgPrint("STATUS_NOT_FOUND\n");
            prevRequest = signalRequest = NULL;
            continue;
        }

        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfIoQueueFindRequest failed %d!\n", status);
            return STATUS_UNSUCCESSFUL;
        }

        if (FunctionCode == params.Parameters.DeviceIoControl.IoControlCode)
        {
            signalContext = GetSignalContext(signalRequest);

            if (signalContext->timeSource == timeSource)
            {
                match = CompareTimeCodes(signalContext->vitc, v);
                if ((match == -1) || (match == 0))
                {
                    DbgPrint("*Time Match* %d:%d:%d:%d\n", signalContext->vitc.hour, signalContext->vitc.minute,
                             signalContext->vitc.second, signalContext->vitc.frame);

                    status = WdfIoQueueRetrieveFoundRequest(Queue, signalRequest, Request);

                    TSII_OBJECT_DEREFERENCE(signalRequest, 189);

                    if (status == STATUS_NOT_FOUND)
                    {
                        DbgPrint("STATUS_NOT_FOUND 2\n");
                        prevRequest = signalRequest = NULL;
                        continue;
                    }

                    if (!NT_SUCCESS(status))
                    {
                        DbgPrint("WdfIoQueueRetrieveNextRequest failed %d!\n", status);
                        return STATUS_UNSUCCESSFUL;
                    }

                    return STATUS_SUCCESS;
                }
                else
                {
                    DbgPrint("Time %d:%d:%d:%d\n outside valid window", signalContext->vitc.hour,
                             signalContext->vitc.minute, signalContext->vitc.second, signalContext->vitc.frame);
                    prevRequest = signalRequest;
                    continue;
                }
            }
            else
            {
                prevRequest = signalRequest;
                continue;
            }
        }
        else
        {
            prevRequest = signalRequest;
            continue;
        }
    } while (TRUE);
}

/* 0x18A20 TsiiGetPendingSignalHandleRequest - the request on Queue whose signal event handle is h */
NTSTATUS TsiiGetPendingSignalHandleRequest(WDFQUEUE Queue, ULONG FunctionCode, WDFREQUEST *Request,
                                           HANDLE h)
{
    NTSTATUS status;
    WDFREQUEST prevRequest;
    WDFREQUEST signalRequest;
    WDF_REQUEST_PARAMETERS params;

    WDF_REQUEST_PARAMETERS_INIT(&params);

    *Request = NULL;
    prevRequest = signalRequest = NULL;

    do
    {
        WDF_REQUEST_PARAMETERS_INIT(&params);

        status = WdfIoQueueFindRequest(Queue, prevRequest, NULL, &params, &signalRequest);

        if (prevRequest)
            TSII_OBJECT_DEREFERENCE(prevRequest, 256);

        if (status == STATUS_NO_MORE_ENTRIES)
            return STATUS_UNSUCCESSFUL;

        if (status == STATUS_NOT_FOUND)
        {
            DbgPrint("STATUS_NOT_FOUND\n");
            prevRequest = signalRequest = NULL;
            continue;
        }

        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfIoQueueFindRequest failed %d!\n", status);
            return STATUS_UNSUCCESSFUL;
        }

        if (FunctionCode == params.Parameters.DeviceIoControl.IoControlCode)
        {
            if (GetSignalContext(signalRequest)->handle == h)
            {
                DbgPrint("*Handle Match* 0x%08x\n", h);

                status = WdfIoQueueRetrieveFoundRequest(Queue, signalRequest, Request);

                TSII_OBJECT_DEREFERENCE(signalRequest, 300);

                if (status == STATUS_NOT_FOUND)
                {
                    DbgPrint("STATUS_NOT_FOUND 2\n");
                    prevRequest = signalRequest = NULL;
                    continue;
                }

                if (!NT_SUCCESS(status))
                {
                    DbgPrint("WdfIoQueueRetrieveNextRequest failed %d!\n", status);
                    return STATUS_UNSUCCESSFUL;
                }

                return STATUS_SUCCESS;
            }
            else
            {
                prevRequest = signalRequest;
                continue;
            }
        }
        else
        {
            prevRequest = signalRequest;
            continue;
        }
    } while (TRUE);
}
