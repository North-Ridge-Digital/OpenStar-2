/*
 * tsii_send.c - send path of tsii_ndis.sys 1.0.9 (The 3D Crew).
 * Reconstructed from the original image and PDB
 * (c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_ndis_driver_project\tsii_ndis_driver_project\sys\tsii_send.c).
 *
 * The TSii network path is receive-only: the card forwards IP datagrams up to the host, and there
 * is no host -> card IP path in the 1.0.9 bus interface. Every packet the stack sends is completed
 * at once with NDIS_STATUS_SUCCESS and discarded (GoodTransmits is not counted). The TCBs that
 * NICAllocSendResources builds are never used.
 */
#include "tsii_precomp.h"

#define TSII_THIS_FILE TSII_SRC_DIR "tsii_send.c"

/* 0x10D20 MPSendPackets */
VOID
MPSendPackets(
    IN NDIS_HANDLE      MiniportAdapterContext,
    IN PPNDIS_PACKET    PacketArray,
    IN UINT             NumberOfPackets
    )
{
    PMP_ADAPTER     Adapter = (PMP_ADAPTER)MiniportAdapterContext;
    NDIS_STATUS     Status = NDIS_STATUS_SUCCESS;
    UINT            PacketCount;
    PNDIS_PACKET    Packet;

    for (PacketCount = 0; PacketCount < NumberOfPackets; PacketCount++) {
        Packet = PacketArray[PacketCount];
        if (!Packet) {
            TSII_ASSERTMSG("Packet pointer is NULL\n", FALSE, 54);
            continue;
        }
        NDIS_SET_PACKET_STATUS(Packet, Status);
        NdisMSendComplete(Adapter->AdapterHandle, Packet, Status);
    }
}
