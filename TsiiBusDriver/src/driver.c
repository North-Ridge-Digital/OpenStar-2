/*
 * driver.c -- DriverEntry and driver-object callbacks.
 *
 * The image entry point (0x1C2AC "start") is the KMDF 1.9 stub: __security_init_cookie, then
 * FxDriverEntry (0x1C184, from wdfdriverentry.lib: WdfVersionBind, class binding, unload
 * displacement), which calls this DriverEntry (0x26010, INIT section). The stub is supplied by the
 * WDK library and is not reconstructed here.
 */
#include "tsii_bus.h"

PDEVICE_EXTENSION gPdx;                 /* 0x220B0 */
PWSTR g_szwUbootPrimaryPath;            /* 0x220B8 */

#ifdef ALLOC_PRAGMA
#pragma alloc_text(INIT, DriverEntry)
#pragma alloc_text(PAGE, TsiiBusEvtDriverContextCleanup)
#endif

/*
 * 0x26010 DriverEntry
 * Creates the WDF driver object, then reads the REG_SZ value "UbootPrimary" from the service key
 * (the INF sets none; the installer helpers may) into g_szwUbootPrimaryPath, which D0Entry uses as
 * the stage-1 boot image name below \DosDevices\C:\I2Jr\. The WdfDriverCreate status is returned
 * even when the registry read fails.
 */
NTSTATUS
DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath
    )
{
    ULONG numberOfBytes;
    WDF_DRIVER_CONFIG config;
    HANDLE keyHandle;
    WDFDRIVER driver;
    WDF_OBJECT_ATTRIBUTES attributes;
    PWCHAR valueBuffer;
    NTSTATUS status;
    int i;
    ULONG resultLength;
    UNICODE_STRING valueName;
    ULONG length;
    OBJECT_ATTRIBUTES objectAttributes;
    PVOID keyValueInformation;
    NTSTATUS regStatus;
    PUCHAR data;
    BOOLEAN keyOpened;

    status = STATUS_SUCCESS;
    WDF_DRIVER_CONFIG_INIT(&config, TsiiBusEvtDeviceAdd);           /* 0x15A70 */
    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);                        /* 0x15A30 */
    attributes.EvtCleanupCallback = TsiiBusEvtDriverContextCleanup;
    DbgPrint("Calling WdfDriverCreate %wZ\n", RegistryPath);
    status = WdfDriverCreate(DriverObject, RegistryPath, &attributes, &config, &driver);
    if (status >= 0) {
        DbgPrint("TSII Bus DriverEntry() comleted with success\n");
    } else {
        DbgPrint("WdfDriverCreate failed with status 0x%x\n", status);
    }

    valueBuffer = NULL;
    numberOfBytes = 0;
    keyHandle = NULL;
    for (i = 0; i < 1; ++i) {
        regStatus = STATUS_SUCCESS;
        InitializeObjectAttributes(&objectAttributes, RegistryPath,
                                   OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, NULL);
        regStatus = ZwOpenKey(&keyHandle, KEY_READ, &objectAttributes);
        keyOpened = (regStatus >= 0);
        if (regStatus < 0) {
            DbgPrint("Failed to open Registry %wZ key\n", RegistryPath);
            break;
        }
        keyValueInformation = NULL;
        length = 0;
        resultLength = 0;
        RtlInitUnicodeString(&valueName, L"UbootPrimary");
        regStatus = ZwQueryValueKey(keyHandle, &valueName, KeyValueFullInformation,
                                    keyValueInformation, length, &resultLength);
        if (regStatus == STATUS_BUFFER_TOO_SMALL || regStatus == STATUS_BUFFER_OVERFLOW) {
            length = resultLength;
            keyValueInformation = ExAllocatePoolWithTag(NonPagedPool, resultLength, 'iger');
            if (keyValueInformation == NULL) {
                DbgPrint("Unable to alloc memory for registry keyinfo size=%d\n", length);
                break;
            }
            memset(keyValueInformation, 0, length);
            regStatus = ZwQueryValueKey(keyHandle, &valueName, KeyValueFullInformation,
                                        keyValueInformation, length, &resultLength);
            if (regStatus != STATUS_SUCCESS || resultLength != length || keyValueInformation == NULL) {
                break;
            }
            if (valueBuffer == NULL) {
                numberOfBytes = ((PKEY_VALUE_FULL_INFORMATION)keyValueInformation)->DataLength;
                data = NULL;
                data = (PUCHAR)keyValueInformation +
                       ((PKEY_VALUE_FULL_INFORMATION)keyValueInformation)->DataOffset;
                valueBuffer = (PWCHAR)ExAllocatePoolWithTag(NonPagedPool, numberOfBytes, 'kger');
                if (valueBuffer == NULL) {
                    DbgPrint("Unable to alloc memory for registry keyvalue size=%d\n", numberOfBytes);
                    numberOfBytes = 0;
                    break;
                }
                memcpy(valueBuffer, data, numberOfBytes);
            }
            ExFreePoolWithTag(keyValueInformation, 'iger');
        }
    }
    UNREFERENCED_PARAMETER(keyOpened);
    if (keyHandle != NULL) {
        ZwClose(keyHandle);
    }
    if (numberOfBytes != 0) {
        DbgPrint("registry value for ImagePath = %ls\n", valueBuffer);
        /* The original passes no argument for %d (edx holds whatever DbgPrint left there). */
#pragma warning(suppress: 4473)
        DbgPrint("m_ulFramePathLength = %d\n");
        g_szwUbootPrimaryPath = valueBuffer;
    }
    return status;
}

/*
 * 0x24990 -- EvtCleanupCallback of the driver object (set in DriverEntry). The message says
 * "Device"; the device object's cleanup (0x24920) says "Driver" -- the names are swapped in the
 * original.
 */
VOID
TsiiBusEvtDriverContextCleanup(
    _In_ WDFOBJECT Object
    )
{
    UNREFERENCED_PARAMETER(Object);
    DbgPrint("TS_II_BUS Device Cleanup\n");
    TSII_PAGED_CODE();
}
