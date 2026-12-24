/*
 * tsii_mem_mgmt.cpp - user-mappable frame memory, tsii_bus.sys 1.0.9 (The 3D Crew).
 * Used for the 30 blender frames: each is 8 MB of physical pages below 3 GB, mapped cached into
 * system space and into the process that opened \Blender.
 */
#include "tsii_precomp.h"

/*
 * MmGetSystemAddressForMdlSafe as the WDK 7600 headers had it, a macro. (Current WDKs make it an
 * inline function, which an /Od build calls out of line.)
 */
#define WDK7_MmGetSystemAddressForMdlSafe(MDL, PRIORITY) \
    (((MDL)->MdlFlags & (MDL_MAPPED_TO_SYSTEM_VA | MDL_SOURCE_IS_NONPAGED_POOL)) ? \
        ((MDL)->MappedSystemVa) : \
        (MmMapLockedPagesSpecifyCache((MDL), KernelMode, MmCached, NULL, FALSE, (PRIORITY))))

/* 0x18CD0 CreateAndMapUserBuffer */
NTSTATUS CreateAndMapUserBuffer(PVOID *uvAddr, PMDL *mdl, PVOID *kvAddr, SIZE_T size, HANDLE pid)
{
    PHYSICAL_ADDRESS lowAddr;
    PHYSICAL_ADDRESS highAddr;
    SIZE_T allocated;

    UNREFERENCED_PARAMETER(pid);    /* the mapping goes into the current process */

    lowAddr.QuadPart = 0;
    highAddr.QuadPart = 0xBFFFFFFF;

    *mdl = MmAllocatePagesForMdl(lowAddr, highAddr, lowAddr, size);
    if (*mdl == NULL)
    {
        DbgPrint("MmAllocatePagesForMdl() failed\n");
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    allocated = MmGetMdlByteCount(*mdl);
    if (allocated < size)
    {
        DbgPrint("MmAllocatePagesForMdl() allocated less memory than we requested: req: 0x%08x allocated: 0x%08x\n",
                 size, allocated);
        /* original defect: the short MDL is leaked */
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    *kvAddr = WDK7_MmGetSystemAddressForMdlSafe(*mdl, NormalPagePriority);
    if (*kvAddr == NULL)
    {
        DbgPrint("Unable to get nonpaged kernel virtual address\n");
        /* original defect: the MDL and its pages are leaked */
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    __try
    {
        *uvAddr = MmMapLockedPagesSpecifyCache(*mdl, UserMode, MmCached, NULL, FALSE, NormalPagePriority);
    }
    /* INFERRED: the filter's source form; the code compares the exception code with 1 */
    __except (GetExceptionCode() == EXCEPTION_EXECUTE_HANDLER)
    {
        DbgPrint("MmMapLockedPagesSpecifyCache()unable to map user address\n");
        MmFreePagesFromMdl(*mdl);
        IoFreeMdl(*mdl);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (*uvAddr == NULL)
    {
        DbgPrint("MmMapLockedPagesSpecifyCache()unable to map user address\n");
        MmFreePagesFromMdl(*mdl);
        IoFreeMdl(*mdl);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return STATUS_SUCCESS;
}

/* 0x18ED0 UnmapUserBuffer */
NTSTATUS UnmapUserBuffer(PMDL mdl, PVOID userVa, PVOID kernelVa)
{
    if (mdl == NULL)
        return STATUS_UNSUCCESSFUL;

    MmUnmapLockedPages(userVa, mdl);
    MmUnmapLockedPages(kernelVa, mdl);
    MmFreePagesFromMdl(mdl);
    IoFreeMdl(mdl);

    return STATUS_SUCCESS;
}
