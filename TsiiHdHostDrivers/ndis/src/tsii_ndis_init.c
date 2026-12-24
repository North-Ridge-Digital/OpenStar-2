/*
 * tsii_ndis_init.c - adapter allocation, send/receive resources and registry parameters of
 * tsii_ndis.sys 1.0.9 (The 3D Crew; derived from the KMDF ndisedge sample's init code).
 * Reconstructed from the original image and PDB
 * (c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_ndis_driver_project\tsii_ndis_driver_project\sys\tsii_ndis_init.c).
 */
#include "tsii_precomp.h"

#define TSII_THIS_FILE TSII_SRC_DIR "tsii_ndis_init.c"

ULONG   g_ulAddress = 0;                        /* .data: last byte of the generated MAC */
UCHAR   TestMacAddress[ETH_LENGTH_OF_ADDRESS];  /* .data: declared, never used */

#pragma alloc_text(PAGE, NICAllocAdapter)
#pragma alloc_text(PAGE, NICFreeAdapter)
#pragma alloc_text(PAGE, NICFreeSendResources)
#pragma alloc_text(PAGE, NICFreeRecvResources)
#pragma alloc_text(PAGE, NICReadRegParameters)
#pragma alloc_text(PAGE, NICInitializeAdapter)
#pragma alloc_text(PAGE, NICInitAdapterWorker)

/* 0x14150 NICAllocAdapter */
NDIS_STATUS
NICAllocAdapter(
    OUT PMP_ADAPTER *pAdapter
    )
{
    PMP_ADAPTER Adapter = NULL;
    NDIS_STATUS Status = NDIS_STATUS_RESOURCES;
    BOOLEAN     bFalse = FALSE;

    TSII_PAGED_CODE(37);

    *pAdapter = NULL;

    do {
        Status = NdisAllocateMemoryWithTag((PVOID *)&Adapter, sizeof(MP_ADAPTER), NIC_TAG);
        if (Status != NDIS_STATUS_SUCCESS) {
            DbgPrint("Failed to allocate memory for adapter context\n");
            return NDIS_STATUS_RESOURCES;
        }
        NdisZeroMemory(Adapter, sizeof(MP_ADAPTER));

        NdisAllocateSpinLock7600(&Adapter->Lock);
        NdisInitializeListHead(&Adapter->List);
        KeInitializeEvent(&Adapter->InitEvent.Event, SynchronizationEvent, TRUE);
        NdisInitializeEvent(&Adapter->HaltEvent);
    } while (bFalse);

    *pAdapter = Adapter;
    return Status;
}

/* 0x14250 NICFreeAdapter */
VOID
NICFreeAdapter(
    IN PMP_ADAPTER Adapter
    )
{
    TSII_PAGED_CODE(95);

    TSII_ASSERT(Adapter, 97);
    TSII_ASSERT(!Adapter->RefCount, 99);

    NdisFreeMemory(Adapter, sizeof(MP_ADAPTER), 0);
}

/* 0x10740 NICAllocSendResources (not pageable: spin lock list inserts) */
NDIS_STATUS
NICAllocSendResources(
    IN PMP_ADAPTER Adapter
    )
{
    PUCHAR      pTCBMem = NULL;
    PTCB        pTCB;
    NDIS_STATUS Status;
    ULONG       index;
    PNDIS_BUFFER Buffer = NULL;
    BOOLEAN     bFalse = FALSE;

    DbgPrint("NICAllocSendResources()-->\n");

    do {
        NdisInitializeListHead(&Adapter->SendWaitList);
        NdisInitializeListHead(&Adapter->SendFreeList);
        NdisInitializeListHead(&Adapter->SendBusyList);
        NdisAllocateSpinLock7600(&Adapter->SendLock);

        MP_SET_FLAG(Adapter, fMP_SEND_SIDE_RESOURCE_ALLOCATED);

        Status = NdisAllocateMemoryWithTag((PVOID *)&pTCBMem, sizeof(TCB) * NIC_MAX_BUSY_SENDS, NIC_TAG);
        if (Status != NDIS_STATUS_SUCCESS) {
            DbgPrint("Failed to allocate memory for TCB's\n");
            break;
        }
        NdisZeroMemory(pTCBMem, sizeof(TCB) * NIC_MAX_BUSY_SENDS);
        Adapter->TCBMem = pTCBMem;

        NdisAllocateBufferPool(&Status, &Adapter->SendBufferPoolHandle, NIC_MAX_BUSY_SENDS);
        if (Status != NDIS_STATUS_SUCCESS) {
            DbgPrint("NdisAllocateBufferPool for send buffer failed\n");
            break;
        }

        for (index = 0; index < NIC_MAX_BUSY_SENDS; index++) {
            pTCB = (PTCB)pTCBMem;

            NdisAllocateBuffer(&Status, &Buffer, Adapter->SendBufferPoolHandle,
                               (PVOID)&pTCB->Data[0], NIC_BUFFER_SIZE);
            if (Status != NDIS_STATUS_SUCCESS) {
                DbgPrint("NdisAllocateBuffer failed\n");
                break;
            }
            pTCB->Buffer = Buffer;
            pTCB->pData = (PUCHAR)&pTCB->Data[0];
            pTCB->Adapter = Adapter;

            TSII_ASSERT(Adapter->TargetDeviceObject, 210);
            if (Adapter->TargetDeviceObject == NULL) {
                Status = NDIS_STATUS_FAILURE;
                break;
            }
            pTCB->Irp = IoAllocateIrp(Adapter->TargetDeviceObject->StackSize, FALSE);
            if (pTCB->Irp == NULL) {
                Status = NDIS_STATUS_RESOURCES;
                break;
            }
            pTCB->IrpLock = IRPLOCK_COMPLETED;

            NdisInterlockedInsertTailList(&Adapter->SendFreeList, &pTCB->List, &Adapter->SendLock);

            pTCBMem = pTCBMem + sizeof(TCB);
        }
    } while (bFalse);

    DbgPrint("<-- NICAllocSendResources() %x\n", Status);
    return Status;
}

/* 0x14310 NICFreeSendResources */
VOID
NICFreeSendResources(
    IN PMP_ADAPTER Adapter
    )
{
    PTCB pTCB;

    DbgPrint("--> NICFreeSendResources\n");
    TSII_PAGED_CODE(256);

    if (!MP_TEST_FLAG(Adapter, fMP_SEND_SIDE_RESOURCE_ALLOCATED)) {
        return;
    }

    while (!IsListEmpty(&Adapter->SendFreeList)) {
        pTCB = (PTCB)NdisInterlockedRemoveHeadList(&Adapter->SendFreeList, &Adapter->SendLock);
        if (!pTCB) {
            break;
        }
        if (pTCB->Buffer) {
            NdisFreeBuffer(pTCB->Buffer);
        }
        if (pTCB->Irp) {
            IoFreeIrp(pTCB->Irp);
        }
    }

    if (Adapter->SendBufferPoolHandle) {
        NdisFreeBufferPool(Adapter->SendBufferPoolHandle);
        Adapter->SendBufferPoolHandle = NULL;
    }

    if (Adapter->TCBMem) {
        NdisFreeMemory(Adapter->TCBMem, sizeof(TCB) * NIC_MAX_BUSY_SENDS, 0);
        Adapter->TCBMem = NULL;
    }

    TSII_ASSERT(IsListEmpty(&Adapter->SendFreeList), 293);
    TSII_ASSERT(IsListEmpty(&Adapter->SendWaitList), 294);

    MP_CLEAR_FLAG(Adapter, fMP_SEND_SIDE_RESOURCE_ALLOCATED);
}

/* 0x10990 NICAllocRecvResources */
NDIS_STATUS
NICAllocRecvResources(
    IN PMP_ADAPTER Adapter
    )
{
    PUCHAR          pRCBMem = NULL;
    PNDIS_PACKET    Packet = NULL;
    PNDIS_BUFFER    Buffer = NULL;
    PRCB            pRCB;
    NDIS_STATUS     Status;
    ULONG           index;
    PLIST_ENTRY     pEntry;
    BOOLEAN         bFalse = FALSE;

    do {
        NdisInitializeListHead(&Adapter->RecvFreeList);
        NdisInitializeListHead(&Adapter->RecvBusyList);
        NdisAllocateSpinLock7600(&Adapter->RecvLock);

        MP_SET_FLAG(Adapter, fMP_RECV_SIDE_RESOURCE_ALLOCATED);

        Status = NdisAllocateMemoryWithTag((PVOID *)&pRCBMem, sizeof(RCB) * NIC_MAX_BUSY_RECVS, NIC_TAG);
        if (Status != NDIS_STATUS_SUCCESS) {
            DbgPrint("Failed to allocate memory for RCB's\n");
            break;
        }
        NdisZeroMemory(pRCBMem, sizeof(RCB) * NIC_MAX_BUSY_RECVS);
        Adapter->RCBMem = pRCBMem;

        NdisAllocateBufferPool(&Status, &Adapter->RecvBufferPoolHandle, NIC_MAX_BUSY_RECVS);
        if (Status != NDIS_STATUS_SUCCESS) {
            DbgPrint("NdisAllocateBufferPool for recv buffer failed\n");
            break;
        }

        NdisAllocatePacketPool(&Status, &Adapter->RecvPacketPoolHandle, NIC_MAX_BUSY_RECVS,
                               PROTOCOL_RESERVED_SIZE_IN_PACKET);
        if (Status != NDIS_STATUS_SUCCESS) {
            DbgPrint("NdisAllocatePacketPool failed\n");
            break;
        }

        DbgPrint("Adapter: %p pRCB:\n", Adapter);
        for (index = 0; index < NIC_MAX_BUSY_RECVS; index++) {
            pRCB = (PRCB)pRCBMem;

            NdisAllocateBuffer(&Status, &Buffer, Adapter->RecvBufferPoolHandle,
                               (PVOID)&pRCB->Data[0], NIC_BUFFER_SIZE);
            if (Status != NDIS_STATUS_SUCCESS) {
                DbgPrint("NdisAllocateBuffer for Recv failed\n");
                break;
            }
            pRCB->Buffer = Buffer;
            pRCB->pData = (PUCHAR)&pRCB->Data[0];
            pRCB->Adapter = Adapter;

            NdisAllocatePacket(&Status, &Packet, Adapter->RecvPacketPoolHandle);
            if (Status != NDIS_STATUS_SUCCESS) {
                DbgPrint("NdisAllocatePacket failed\n");
                break;
            }
            pRCB->Packet = Packet;
            NDIS_SET_PACKET_HEADER_SIZE(Packet, ETH_HEADER_SIZE);

            pEntry = &pRCB->ListEntry;
            NdisInterlockedInsertTailList(&Adapter->RecvFreeList, pEntry, &Adapter->RecvLock);

            pRCBMem = pRCBMem + sizeof(RCB);
        }
    } while (bFalse);

    return Status;
}

/* 0x144D0 NICFreeRecvResources */
VOID
NICFreeRecvResources(
    IN PMP_ADAPTER Adapter
    )
{
    PRCB pRCB;

    TSII_PAGED_CODE(441);

    if (!MP_TEST_FLAG(Adapter, fMP_RECV_SIDE_RESOURCE_ALLOCATED)) {
        return;
    }

    while (!IsListEmpty(&Adapter->RecvFreeList)) {
        pRCB = (PRCB)NdisInterlockedRemoveHeadList(&Adapter->RecvFreeList, &Adapter->RecvLock);
        if (!pRCB) {
            break;
        }
        if (pRCB->Buffer) {
            NdisFreeBuffer(pRCB->Buffer);
        }
        if (pRCB->Packet) {
            NdisFreePacket(pRCB->Packet);
        }
        if (pRCB->Irp) {
            IoFreeIrp(pRCB->Irp);
        }
    }

    if (Adapter->RecvPacketPoolHandle) {
        NdisFreePacketPool(Adapter->RecvPacketPoolHandle);
        Adapter->RecvPacketPoolHandle = NULL;
    }

    if (Adapter->RecvBufferPoolHandle) {
        NdisFreeBufferPool(Adapter->RecvBufferPoolHandle);
        Adapter->RecvBufferPoolHandle = NULL;
    }

    /* original defect (harmless): RCBMem is not reset to NULL */
    if (Adapter->RCBMem) {
        NdisFreeMemory(Adapter->RCBMem, sizeof(RCB) * NIC_MAX_BUSY_RECVS, 0);
    }

    TSII_ASSERT(IsListEmpty(&Adapter->RecvFreeList), 488);
    TSII_ASSERT(IsListEmpty(&Adapter->RecvBusyList), 489);

    MP_CLEAR_FLAG(Adapter, fMP_RECV_SIDE_RESOURCE_ALLOCATED);
}

/* 0x10BD0 NICAttachAdapter */
VOID
NICAttachAdapter(
    IN PMP_ADAPTER Adapter
    )
{
    NdisInterlockedInsertTailList(&GlobalData.AdapterList, &Adapter->List, &GlobalData.Lock);
}

/* 0x10C00 NICDetachAdapter */
VOID
NICDetachAdapter(
    IN PMP_ADAPTER Adapter
    )
{
    NdisAcquireSpinLock(&GlobalData.Lock);
    RemoveEntryList(&Adapter->List);
    NdisReleaseSpinLock(&GlobalData.Lock);
}

/* 0x146C0 NICReadRegParameters */
NDIS_STATUS
NICReadRegParameters(
    IN PMP_ADAPTER  Adapter,
    IN NDIS_HANDLE  WrapperConfigurationContext
    )
{
    NDIS_STATUS                     Status = NDIS_STATUS_SUCCESS;
    NDIS_HANDLE                     ConfigurationHandle;
    PUCHAR                          NetworkAddress;
    UINT                            Length;
    PUCHAR                          pAddr;
    PNDIS_CONFIGURATION_PARAMETER   pParameterValue;
    NDIS_STRING                     strMiniportName = NDIS_STRING_CONST("MiniportName");
    NDIS_STRING                     strFilterName = NDIS_STRING_CONST("Promiscuous");
    BOOLEAN                         bFalse = FALSE;

    TSII_PAGED_CODE(563);

    NdisOpenConfiguration(&Status, &ConfigurationHandle, WrapperConfigurationContext);
    if (Status != NDIS_STATUS_SUCCESS) {
        DbgPrint("NdisOpenConfiguration failed\n");
        return NDIS_STATUS_FAILURE;
    }

    do {
        NdisReadConfiguration(&Status, &pParameterValue, ConfigurationHandle,
                              &strMiniportName, NdisParameterString);
        if (Status != NDIS_STATUS_SUCCESS) {
            DbgPrint("NdisReadConfiguration for miniport name failed\n");
        } else {
            Length = min(pParameterValue->ParameterData.StringData.Length / sizeof(WCHAR),
                         NIC_ADAPTER_NAME_SIZE - 1);
            RtlStringCchCopyW(Adapter->AdapterName, Length + 1,
                              pParameterValue->ParameterData.StringData.Buffer);
        }

        NdisReadConfiguration(&Status, &pParameterValue, ConfigurationHandle,
                              &strFilterName, NdisParameterInteger);
        if (Status != NDIS_STATUS_SUCCESS) {
            DbgPrint("NdisReadConfiguration for promiscuous key failed\n");
            break;
        }
        Adapter->Promiscuous = (BOOLEAN)pParameterValue->ParameterData.IntegerData;
    } while (bFalse);

    /* locally administered 02-50-F2-00-01-xx, one per adapter instance (the sample's scheme) */
    pAddr = (PUCHAR)&g_ulAddress;
    ++g_ulAddress;
    Adapter->PermanentAddress[0] = 0x02;
    Adapter->PermanentAddress[1] = 0x50;
    Adapter->PermanentAddress[2] = 0xF2;
    Adapter->PermanentAddress[3] = 0x00;
    Adapter->PermanentAddress[4] = 0x01;
    Adapter->PermanentAddress[5] = 0x80 | pAddr[0];

    ETH_COPY_NETWORK_ADDRESS(Adapter->CurrentAddress, Adapter->PermanentAddress);

    NdisReadNetworkAddress(&Status, (PVOID *)&NetworkAddress, &Length, ConfigurationHandle);
    if ((Status == NDIS_STATUS_SUCCESS) && (Length == ETH_LENGTH_OF_ADDRESS)) {
        if ((ETH_IS_MULTICAST(NetworkAddress) || ETH_IS_BROADCAST(NetworkAddress)) ||
            !ETH_IS_LOCALLY_ADMINISTERED(NetworkAddress)) {
            DbgPrint("Overriding NetworkAddress is invalid - %02x-%02x-%02x-%02x-%02x-%02x\n",
                     NetworkAddress[0], NetworkAddress[1], NetworkAddress[2],
                     NetworkAddress[3], NetworkAddress[4], NetworkAddress[5]);
        } else {
            ETH_COPY_NETWORK_ADDRESS(Adapter->CurrentAddress, NetworkAddress);
        }
    }

    Adapter->ulLinkSpeed = NIC_LINK_SPEED;

    NdisCloseConfiguration(ConfigurationHandle);

    return NDIS_STATUS_SUCCESS;
}

/* 0x149D0 NICInitializeAdapter */
NDIS_STATUS
NICInitializeAdapter(
    IN PMP_ADAPTER  Adapter,
    IN NDIS_HANDLE  WrapperConfigurationContext
    )
{
    NDIS_STATUS         Status = NDIS_STATUS_SUCCESS;
    NTSTATUS            ntStatus;
    UINT                bufSize = NIC_RESOURCE_BUF_SIZE;
    PNDIS_RESOURCE_LIST resList;
    DECLSPEC_ALIGN(8) UCHAR resBuf[NIC_RESOURCE_BUF_SIZE];

    resList = (PNDIS_RESOURCE_LIST)resBuf;

    TSII_PAGED_CODE(714);

    /* no resources on the TsiiNdis child PDO: IsHardwareDevice reflects only the call status */
    NdisMQueryAdapterResources(&Status, WrapperConfigurationContext, resList, &bufSize);
    Adapter->IsHardwareDevice = (Status == NDIS_STATUS_SUCCESS) ? TRUE : FALSE;

    MP_SET_FLAG(Adapter, fMP_DISCONNECTED);

    ntStatus = NICInitAdapterWorker(Adapter);

    if (ntStatus == STATUS_OBJECT_NAME_NOT_FOUND) {
        DbgPrint("Target device doesn't exist at this time %x\n", ntStatus);
        ntStatus = STATUS_UNSUCCESSFUL;
    } else if (ntStatus == STATUS_NO_MORE_ENTRIES) {
        ntStatus = STATUS_SUCCESS;
    }

    NTStatusToNdisStatus(ntStatus, &Status);

    return Status;
}

/* 0x14BE0 NICInitAdapterWorker */
NTSTATUS
NICInitAdapterWorker(
    IN PMP_ADAPTER Adapter
    )
{
    NTSTATUS ntStatus;

    TSII_PAGED_CODE(841);

    NdisWaitEvent(&Adapter->InitEvent, 0);

    if (MP_TEST_FLAG(Adapter, fMP_INIT_IN_PROGRESS)) {
        /* the lower edge is the tsii_bus child stack itself */
        Adapter->TargetDeviceObject = Adapter->NextDeviceObject;
        Adapter->TargetSupportsChainedMdls = TRUE;

        if (NICAllocSendResources(Adapter) != NDIS_STATUS_SUCCESS) {
            ntStatus = STATUS_INSUFFICIENT_RESOURCES;
            DbgPrint("Failed to allocate send side resources\n");
        } else if (NICAllocRecvResources(Adapter) != NDIS_STATUS_SUCCESS) {
            ntStatus = STATUS_INSUFFICIENT_RESOURCES;
            DbgPrint("Failed to send side resources\n");
        } else {
            Adapter->ulLinkSpeed = NIC_LINK_SPEED;
            ntStatus = STATUS_SUCCESS;
            ETH_COPY_NETWORK_ADDRESS(Adapter->CurrentAddress, Adapter->PermanentAddress);
            DbgPrint("Current Address = %02x-%02x-%02x-%02x-%02x-%02x\n",
                     Adapter->CurrentAddress[0], Adapter->CurrentAddress[1],
                     Adapter->CurrentAddress[2], Adapter->CurrentAddress[3],
                     Adapter->CurrentAddress[4], Adapter->CurrentAddress[5]);
            MP_CLEAR_FLAG(Adapter, fMP_INIT_IN_PROGRESS);
            MP_CLEAR_FLAG(Adapter, fMP_DISCONNECTED);
        }
    } else {
        ntStatus = STATUS_SUCCESS;
    }

    if (!NT_SUCCESS(ntStatus)) {
        NICFreeSendResources(Adapter);
        NICFreeRecvResources(Adapter);
    }

    NdisSetEvent(&Adapter->InitEvent);

    /* original: the worker's status is dropped, so allocation failures still report success */
    return STATUS_SUCCESS;
}
