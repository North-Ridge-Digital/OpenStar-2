/*
 * tsii_wdfrequest.cpp - find a request with a given IOCTL code in a manual queue
 * (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew (the in-house IntelliStar developer group, Atlanta). Reconstruction of
 * c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_encoder_driver_project\sys\tsii_wdfrequest.cpp
 * from the 1.0.9 checked build and its PDB. The loop is the WdfIoQueueFindRequest pattern of the
 * KMDF samples; WdfObjectDereference/ASSERT quote this file's original path and lines 35/68/89.
 */
#include "tsii_precomp.h"
#include "tsii_encoder_wdf.h"

/* 0x14A10 TsiiGetPendingIoctlRequest */
NTSTATUS
TsiiGetPendingIoctlRequest(
    WDFQUEUE Queue,
    ULONG FunctionCode,
    WDFREQUEST *Request
    )
{
    NTSTATUS status = STATUS_UNSUCCESSFUL;
    WDF_REQUEST_PARAMETERS params;
    WDFREQUEST tagRequest;
    WDFREQUEST prevTagRequest;

    WDF_REQUEST_PARAMETERS_INIT(&params);

    *Request = NULL;
    prevTagRequest = tagRequest = NULL;

    do {
        WDF_REQUEST_PARAMETERS_INIT(&params);
        WdfObjectAcquireLock(Queue);
        status = WdfIoQueueFindRequest(Queue, prevTagRequest, NULL, &params, &tagRequest);
        WdfObjectReleaseLock(Queue);

        if (prevTagRequest) {
            WdfObjectDereferenceActual(prevTagRequest, NULL, 35, TSII_WDFREQUEST_CPP);
        }
        if (status == STATUS_NO_MORE_ENTRIES) {
            status = STATUS_UNSUCCESSFUL;
            break;
        }
        if (status == STATUS_NOT_FOUND) {
            /* prevTagRequest left the queue meanwhile: start over */
            prevTagRequest = tagRequest = NULL;
            continue;
        }
        if (!NT_SUCCESS(status)) {
            DbgPrint("WdfIoQueueFindRequest failed %d!\n", status);
            status = STATUS_UNSUCCESSFUL;
            break;
        }

        if (FunctionCode == params.Parameters.DeviceIoControl.IoControlCode) {
            WdfObjectAcquireLock(Queue);
            status = WdfIoQueueRetrieveFoundRequest(Queue, tagRequest, Request);
            WdfObjectReleaseLock(Queue);
            WdfObjectDereferenceActual(tagRequest, NULL, 68, TSII_WDFREQUEST_CPP);
            if (status == STATUS_NOT_FOUND) {
                prevTagRequest = tagRequest = NULL;
                continue;
            }
            if (!NT_SUCCESS(status)) {
                DbgPrint("WdfIoQueueRetrieveNextRequest failed %d!\n", status);
                status = STATUS_UNSUCCESSFUL;
                break;
            }
            if (*Request != tagRequest) {
                RtlAssert((PVOID)"*Request == tagRequest", (PVOID)TSII_WDFREQUEST_CPP, 89, NULL);
            }
            status = STATUS_SUCCESS;
            break;
        } else {
            prevTagRequest = tagRequest;
        }
    } while (TRUE);

    return status;
}
