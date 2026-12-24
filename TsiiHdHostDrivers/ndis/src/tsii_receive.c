/*
 * tsii_receive.c - receive path of tsii_ndis.sys 1.0.9 (The 3D Crew).
 * Reconstructed from the original image and PDB
 * (c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_ndis_driver_project\tsii_ndis_driver_project\sys\tsii_receive.c).
 *
 * tsii_bus calls MPWriteIpDataPacket (through TSII_BUS_NDIS_INTERFACE.writeIpDataPacket) for every
 * PACKET/UPSTR_IP_PKT message the TSTORM2 card sends up. The payload is a complete Ethernet frame
 * (destination MAC, source MAC, EtherType, IP datagram): it is copied into a free RCB, run through
 * the packet filter and indicated to NDIS as a received packet. This is how the receiver's
 * satellite IP data (the Star Data stream) reaches the Windows TCP/IP stack.
 */
#include "tsii_precomp.h"

#define TSII_THIS_FILE TSII_SRC_DIR "tsii_receive.c"

/* 0x11800 MPWriteIpDataPacket (_MPWriteIpDataPacket@2640: the 2636-byte packet is passed by value) */
BOOLEAN
MPWriteIpDataPacket(
    IN IP_DATA_PACKET   packet,
    IN PVOID            context
    )
{
    PMP_ADAPTER mpAdapter = (PMP_ADAPTER)context;
    PRCB        pRCB;

    NdisAcquireSpinLock(&mpAdapter->RecvLock);

    if (MP_IS_READY(mpAdapter) && !IsListEmpty(&mpAdapter->RecvFreeList)) {
        mpAdapter->GoodReceives++;
        mpAdapter->nBytesRead += packet.payloadCount;

        pRCB = (PRCB)RemoveHeadList(&mpAdapter->RecvFreeList);
        TSII_ASSERT(pRCB, 33);
        pRCB->Ref = 1;

        /* original defect: payloadCount is not checked against the 1514-byte RCB buffer
           (the card's IP_DATA_PACKET payload is up to 2632 bytes) */
        NdisMoveMemory(pRCB->pData, packet.payload, packet.payloadCount);

        NdisInterlockedIncrement(&mpAdapter->nBusyRecv);
        TSII_ASSERT(mpAdapter->nBusyRecv <= NIC_MAX_BUSY_RECVS, 45);

        InsertTailList(&mpAdapter->RecvBusyList, &pRCB->ListEntry);
        mpAdapter->nReadsPosted++;

        NdisReleaseSpinLock(&mpAdapter->RecvLock);

        NICIndicateReceivedPacket(pRCB, packet.payloadCount);

        if (NdisInterlockedDecrement(&pRCB->Ref) == 0) {
            NICFreeRCB(pRCB);
        }
        return TRUE;
    }

    NdisReleaseSpinLock(&mpAdapter->RecvLock);
    DbgPrint("MP Adapter Not Ready!!!\n");
    return FALSE;
}

/* 0x11A60 NICFreeRCB */
VOID
NICFreeRCB(
    IN PRCB pRCB
    )
{
    PMP_ADAPTER Adapter = (PMP_ADAPTER)pRCB->Adapter;

    TSII_ASSERT(!pRCB->Buffer->Next, 142);
    TSII_ASSERT(!pRCB->Ref, 143);
    TSII_ASSERT(pRCB->Adapter, 144);

    NdisAdjustBufferLength(pRCB->Buffer, NIC_BUFFER_SIZE);

    NdisAcquireSpinLock(&Adapter->RecvLock);
    RemoveEntryList(&pRCB->ListEntry);
    InsertTailList(&Adapter->RecvFreeList, &pRCB->ListEntry);
    NdisInterlockedDecrement(&Adapter->nBusyRecv);
    TSII_ASSERT(Adapter->nBusyRecv >= 0, 159);
    NdisReleaseSpinLock(&Adapter->RecvLock);
}

/* 0x11BB0 NICIndicateReceivedPacket */
VOID
NICIndicateReceivedPacket(
    IN PRCB     pRCB,
    IN ULONG    BytesToIndicate
    )
{
    PMP_ADAPTER     Adapter = (PMP_ADAPTER)pRCB->Adapter;
    PNDIS_PACKET    Packet = pRCB->Packet;
    PNDIS_BUFFER    CurrentBuffer = NULL;
    PETH_HEADER     pEthHeader = NULL;
    ULONG           PacketLength;
    KIRQL           oldIrql;

    NdisAdjustBufferLength(pRCB->Buffer, BytesToIndicate);

    NdisReinitializePacket(Packet);
    *((PRCB *)Packet->MiniportReserved) = pRCB;
    NdisChainBufferAtBack(Packet, pRCB->Buffer);

    NdisQueryPacket(Packet, NULL, NULL, &CurrentBuffer, (PUINT)&PacketLength);
    TSII_ASSERT(CurrentBuffer == pRCB->Buffer, 193);

    pEthHeader = (PETH_HEADER)pRCB->pData;

    if (PacketLength >= sizeof(ETH_HEADER) &&
        Adapter->PacketFilter &&
        NICIsPacketAcceptable(Adapter, pEthHeader->DstAddr)) {

        NdisInterlockedIncrement(&pRCB->Ref);
        NDIS_SET_PACKET_STATUS(pRCB->Packet, NDIS_STATUS_SUCCESS);
        Adapter->nPacketsIndicated++;

        /* NDIS expects receive indications at DISPATCH_LEVEL from a hardware miniport */
        if (Adapter->IsHardwareDevice) {
            KeRaiseIrql(DISPATCH_LEVEL, &oldIrql);
            NdisMIndicateReceivePacket(Adapter->AdapterHandle, &pRCB->Packet, 1);
            KeLowerIrql(oldIrql);
        } else {
            NdisMIndicateReceivePacket(Adapter->AdapterHandle, &pRCB->Packet, 1);
        }
    }
}

/* 0x11EE0 NICIsPacketAcceptable */
BOOLEAN
NICIsPacketAcceptable(
    IN PMP_ADAPTER  Adapter,
    IN PUCHAR       pDstMac
    )
{
    BOOLEAN bIsMulticast, bIsBroadcast;
    ULONG   PacketFilter;
    BOOLEAN bPacketMatch = TRUE;
    UINT    AddrCompareResult;

    bIsMulticast = ETH_IS_MULTICAST(pDstMac);
    bIsBroadcast = ETH_IS_BROADCAST(pDstMac);
    PacketFilter = Adapter->PacketFilter;

    if (bIsMulticast) {
        if (!(PacketFilter & NDIS_PACKET_TYPE_PROMISCUOUS)) {
            if (bIsBroadcast) {
                if (!(PacketFilter & NDIS_PACKET_TYPE_BROADCAST)) {
                    bPacketMatch = FALSE;
                }
            } else {
                if (!(PacketFilter & NDIS_PACKET_TYPE_ALL_MULTICAST)) {
                    if (!(PacketFilter & NDIS_PACKET_TYPE_MULTICAST) ||
                        !NICIsMulticastMatch(Adapter, pDstMac)) {
                        bPacketMatch = FALSE;
                    }
                }
            }
        }
    } else {
        if (!(PacketFilter & NDIS_PACKET_TYPE_PROMISCUOUS)) {
            ETH_COMPARE_NETWORK_ADDRESSES_EQ(Adapter->CurrentAddress, pDstMac, &AddrCompareResult);
            if (AddrCompareResult != 0 || !(PacketFilter & NDIS_PACKET_TYPE_DIRECTED)) {
                bPacketMatch = FALSE;
            }
        }
    }

    return bPacketMatch;
}

/* 0x12040 NICIsMulticastMatch */
BOOLEAN
NICIsMulticastMatch(
    IN PMP_ADAPTER  Adapter,
    IN PUCHAR       pDstMac
    )
{
    ULONG   i;
    UINT    AddrCompareResult;

    for (i = 0; i < Adapter->ulMCListSize; i++) {
        ETH_COMPARE_NETWORK_ADDRESSES_EQ(Adapter->MCList[i], pDstMac, &AddrCompareResult);
        if (AddrCompareResult == 0) {
            break;
        }
    }

    return (i != Adapter->ulMCListSize) ? TRUE : FALSE;
}

/* 0x120E0 MPReturnPacket */
VOID
MPReturnPacket(
    IN NDIS_HANDLE  MiniportAdapterContext,
    IN PNDIS_PACKET Packet
    )
{
    PRCB        pRCB = *((PRCB *)Packet->MiniportReserved);
    PMP_ADAPTER Adapter;

    UNREFERENCED_PARAMETER(MiniportAdapterContext);

    Adapter = (PMP_ADAPTER)pRCB->Adapter;
    TSII_ASSERT(Adapter, 356);

    Adapter->nPacketsReturned++;

    if (NdisInterlockedDecrement(&pRCB->Ref) == 0) {
        NICFreeRCB(pRCB);
    }
}
