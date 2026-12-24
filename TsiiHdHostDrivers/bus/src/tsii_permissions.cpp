/*
 * tsii_permissions.cpp - per-handle permission check, tsii_bus.sys 1.0.9 (The 3D Crew).
 */
#include "tsii_precomp.h"

/* 0x18F20 CheckPermissions */
NTSTATUS CheckPermissions(WDFREQUEST request, FilePermissions p)
{
    WDFFILEOBJECT fileObject;

    fileObject = WdfRequestGetFileObject(request);

    if (GetWdfFileContext(fileObject)->permissions == p)
        return STATUS_SUCCESS;

    DbgPrint("Operation not permitted\n");
    return STATUS_UNSUCCESSFUL;
}
