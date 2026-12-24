/*
 * tsii_request.c - OID query/set handlers of tsii_ndis.sys 1.0.9 (The 3D Crew).
 * Reconstructed from the original image and PDB
 * (c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_ndis_driver_project\tsii_ndis_driver_project\sys\tsii_request.c).
 * Unlike the ndisedge sample nothing is forwarded to a lower NIC: every OID is answered locally.
 */
#include "tsii_precomp.h"

#define TSII_THIS_FILE TSII_SRC_DIR "tsii_request.c"

/* .rdata 0x12F98, 39 OIDs (156 bytes); OID_GEN_MAXIMUM_SEND_PACKETS... are listed but some
   (OID_GEN_PROTOCOL_OPTIONS 0x10112) fall through to NDIS_STATUS_NOT_SUPPORTED in the query */
NDIS_OID NICSupportedOids[39] =
{
    OID_GEN_SUPPORTED_LIST,
    OID_GEN_HARDWARE_STATUS,
    OID_GEN_MEDIA_SUPPORTED,
    OID_GEN_MEDIA_IN_USE,
    OID_GEN_MAXIMUM_LOOKAHEAD,
    OID_GEN_MAXIMUM_FRAME_SIZE,
    OID_GEN_LINK_SPEED,
    OID_GEN_RECEIVE_BUFFER_SPACE,
    OID_GEN_RECEIVE_BLOCK_SIZE,
    OID_GEN_VENDOR_ID,
    OID_GEN_VENDOR_DESCRIPTION,
    OID_GEN_VENDOR_DRIVER_VERSION,
    OID_GEN_CURRENT_PACKET_FILTER,
    OID_GEN_CURRENT_LOOKAHEAD,
    OID_GEN_DRIVER_VERSION,
    OID_GEN_MAXIMUM_TOTAL_SIZE,
    OID_GEN_PROTOCOL_OPTIONS,
    OID_GEN_MAC_OPTIONS,
    OID_GEN_MEDIA_CONNECT_STATUS,
    OID_GEN_MAXIMUM_SEND_PACKETS,
    OID_GEN_XMIT_OK,
    OID_GEN_RCV_OK,
    OID_GEN_XMIT_ERROR,
    OID_GEN_RCV_ERROR,
    OID_GEN_RCV_NO_BUFFER,
    OID_GEN_RCV_CRC_ERROR,
    OID_802_3_PERMANENT_ADDRESS,
    OID_802_3_CURRENT_ADDRESS,
    OID_802_3_MULTICAST_LIST,
    OID_802_3_MAC_OPTIONS,
    OID_802_3_MAXIMUM_LIST_SIZE,
    OID_802_3_RCV_ERROR_ALIGNMENT,
    OID_802_3_RCV_OVERRUN,
    OID_PNP_CAPABILITIES,
    OID_PNP_SET_POWER,
    OID_PNP_QUERY_POWER,
    OID_PNP_ADD_WAKE_UP_PATTERN,
    OID_PNP_REMOVE_WAKE_UP_PATTERN,
    OID_PNP_ENABLE_WAKE_UP
};

/* 0x10DD0 MPQueryInformation */
NDIS_STATUS
MPQueryInformation(
    IN  NDIS_HANDLE MiniportAdapterContext,
    IN  NDIS_OID    Oid,
    IN  PVOID       InformationBuffer,
    IN  ULONG       InformationBufferLength,
    OUT PULONG      BytesWritten,
    OUT PULONG      BytesNeeded
    )
{
    NDIS_STATUS             Status = NDIS_STATUS_SUCCESS;
    PMP_ADAPTER             Adapter = (PMP_ADAPTER)MiniportAdapterContext;
    NDIS_HARDWARE_STATUS    HardwareStatus = NdisHardwareStatusReady;
    NDIS_MEDIUM             Medium = NIC_MEDIA_TYPE;
    UCHAR                   VendorDesc[] = NIC_VENDOR_DESC;
    ULONG                   ulInfo = 0;
    USHORT                  usInfo = 0;
    ULONG64                 ulInfo64 = 0;
    PVOID                   pInfo = (PVOID)&ulInfo;
    ULONG                   ulInfoLen = sizeof(ulInfo);
    BOOLEAN                 bForwardRequest = TRUE;     /* set, never used (sample leftover) */
    NDIS_PNP_CAPABILITIES   PMCaps;

    *BytesWritten = 0;
    *BytesNeeded = 0;

    switch (Oid) {
    case OID_GEN_SUPPORTED_LIST:
        pInfo = (PVOID)NICSupportedOids;
        ulInfoLen = sizeof(NICSupportedOids);
        bForwardRequest = FALSE;
        break;

    case OID_GEN_HARDWARE_STATUS:
        pInfo = (PVOID)&HardwareStatus;
        ulInfoLen = sizeof(NDIS_HARDWARE_STATUS);
        bForwardRequest = FALSE;
        break;

    case OID_GEN_MEDIA_SUPPORTED:
    case OID_GEN_MEDIA_IN_USE:
        pInfo = (PVOID)&Medium;
        ulInfoLen = sizeof(NDIS_MEDIUM);
        bForwardRequest = FALSE;
        break;

    case OID_GEN_CURRENT_LOOKAHEAD:
    case OID_GEN_MAXIMUM_LOOKAHEAD:
        if (Adapter->ulLookAhead == 0) {
            Adapter->ulLookAhead = ETH_MAX_DATA_SIZE;
        }
        ulInfo = Adapter->ulLookAhead;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_MAXIMUM_FRAME_SIZE:
        ulInfo = ETH_MAX_DATA_SIZE;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_LINK_SPEED:
        ulInfo = Adapter->ulLinkSpeed;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_RECEIVE_BUFFER_SPACE:
        /* ETH_MAX_PACKET_SIZE is unparenthesised: 14 + 1500 * 64 = 96014 */
        ulInfo = ETH_MAX_PACKET_SIZE * NIC_MAX_BUSY_RECVS;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_TRANSMIT_BLOCK_SIZE:
    case OID_GEN_RECEIVE_BLOCK_SIZE:
    case OID_GEN_MAXIMUM_TOTAL_SIZE:
        ulInfo = (ULONG)ETH_MAX_PACKET_SIZE;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_VENDOR_ID:
        ulInfo = NIC_VENDOR_ID;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_VENDOR_DESCRIPTION:
        pInfo = VendorDesc;
        ulInfoLen = sizeof(VendorDesc);
        bForwardRequest = FALSE;
        break;

    case OID_GEN_CURRENT_PACKET_FILTER:
        ulInfo = Adapter->PacketFilter;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_DRIVER_VERSION:
        usInfo = (USHORT)((MP_NDIS_MAJOR_VERSION << 8) + MP_NDIS_MINOR_VERSION);
        pInfo = (PVOID)&usInfo;
        ulInfoLen = sizeof(USHORT);
        bForwardRequest = FALSE;
        break;

    case OID_GEN_MAC_OPTIONS:
        ulInfo = NDIS_MAC_OPTION_COPY_LOOKAHEAD_DATA |
                 NDIS_MAC_OPTION_TRANSFERS_NOT_PEND |
                 NDIS_MAC_OPTION_NO_LOOPBACK;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_MEDIA_CONNECT_STATUS:
        /* original: answers 1 (NdisMediaStateDisconnected) while fMP_DISCONNECTED is set */
        ulInfo = NICGetMediaConnectStatus(Adapter);
        bForwardRequest = FALSE;
        break;

    case OID_GEN_MAXIMUM_SEND_PACKETS:
        ulInfo = NIC_MAX_SEND_PACKETS;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_VENDOR_DRIVER_VERSION:
        ulInfo = NIC_VENDOR_DRIVER_VERSION;
        bForwardRequest = FALSE;
        break;

    case OID_802_3_PERMANENT_ADDRESS:
        pInfo = Adapter->PermanentAddress;
        ulInfoLen = ETH_LENGTH_OF_ADDRESS;
        bForwardRequest = FALSE;
        break;

    case OID_802_3_CURRENT_ADDRESS:
        pInfo = Adapter->CurrentAddress;
        ulInfoLen = ETH_LENGTH_OF_ADDRESS;
        bForwardRequest = FALSE;
        break;

    case OID_802_3_MAXIMUM_LIST_SIZE:
        ulInfo = NIC_MAX_MCAST_LIST;
        bForwardRequest = FALSE;
        break;

    case OID_802_3_MAC_OPTIONS:
        ulInfo = 0;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_XMIT_OK:
        /* the miniport never transmits */
        ulInfo = 0;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_RCV_OK:
        ulInfo64 = Adapter->GoodReceives;
        pInfo = &ulInfo64;
        if (InformationBufferLength >= sizeof(ULONG64) || InformationBufferLength == 0) {
            ulInfoLen = sizeof(ULONG64);
        } else {
            ulInfoLen = sizeof(ULONG);
        }
        *BytesNeeded = sizeof(ULONG64);
        bForwardRequest = FALSE;
        break;

    case OID_GEN_XMIT_ERROR:
        /* original defect: answers GoodTransmits (always 0) instead of the transmit error sum */
        ulInfo64 = Adapter->GoodTransmits;
        pInfo = &ulInfo64;
        if (InformationBufferLength >= sizeof(ULONG64) || InformationBufferLength == 0) {
            ulInfoLen = sizeof(ULONG64);
        } else {
            ulInfoLen = sizeof(ULONG);
        }
        *BytesNeeded = sizeof(ULONG64);
        bForwardRequest = FALSE;
        break;

    case OID_GEN_RCV_ERROR:
        ulInfo = Adapter->RcvCrcErrors +
                 Adapter->RcvAlignmentErrors +
                 Adapter->RcvResourceErrors +
                 Adapter->RcvDmaOverrunErrors +
                 Adapter->RcvRuntErrors;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_RCV_NO_BUFFER:
        ulInfo = Adapter->RcvResourceErrors;
        bForwardRequest = FALSE;
        break;

    case OID_GEN_RCV_CRC_ERROR:
        ulInfo = Adapter->RcvCrcErrors;
        bForwardRequest = FALSE;
        break;

    case OID_802_3_RCV_ERROR_ALIGNMENT:
        ulInfo = Adapter->RcvAlignmentErrors;
        bForwardRequest = FALSE;
        break;

    case OID_802_3_RCV_OVERRUN:
        ulInfo = Adapter->RcvDmaOverrunErrors;
        bForwardRequest = FALSE;
        break;

    case OID_PNP_CAPABILITIES:
        /* no wake-up: the zeroed capabilities are prepared but the OID is refused */
        NdisZeroMemory(&PMCaps, sizeof(NDIS_PNP_CAPABILITIES));
        ulInfoLen = sizeof(NDIS_PNP_CAPABILITIES);
        pInfo = (PVOID)&PMCaps;
        bForwardRequest = FALSE;
        Status = NDIS_STATUS_NOT_SUPPORTED;
        break;

    case OID_PNP_QUERY_POWER:
        bForwardRequest = FALSE;
        Status = NDIS_STATUS_SUCCESS;
        break;

    default:
        Status = NDIS_STATUS_NOT_SUPPORTED;
        bForwardRequest = FALSE;
        break;
    }

    UNREFERENCED_PARAMETER(bForwardRequest);

    if (Status == NDIS_STATUS_SUCCESS) {
        if (ulInfoLen <= InformationBufferLength) {
            *BytesWritten = ulInfoLen;
            if (ulInfoLen) {
                NdisMoveMemory(InformationBuffer, pInfo, ulInfoLen);
            }
        } else {
            *BytesNeeded = ulInfoLen;
            Status = NDIS_STATUS_BUFFER_TOO_SHORT;
        }
    }

    return Status;
}

/* 0x113A0 NICGetMediaConnectStatus */
NDIS_MEDIA_STATE
NICGetMediaConnectStatus(
    IN PMP_ADAPTER Adapter
    )
{
    if (MP_TEST_FLAG(Adapter, fMP_DISCONNECTED)) {
        return NdisMediaStateDisconnected;
    } else {
        return NdisMediaStateConnected;
    }
}

/* 0x113D0 MPSetInformation */
NDIS_STATUS
MPSetInformation(
    IN  NDIS_HANDLE MiniportAdapterContext,
    IN  NDIS_OID    Oid,
    IN  PVOID       InformationBuffer,
    IN  ULONG       InformationBufferLength,
    OUT PULONG      BytesRead,
    OUT PULONG      BytesNeeded
    )
{
    NDIS_STATUS             Status = NDIS_STATUS_SUCCESS;
    PMP_ADAPTER             Adapter = (PMP_ADAPTER)MiniportAdapterContext;
    ULONG                   PacketFilter;
    PNDIS_PM_PACKET_PATTERN pPmPattern;

    *BytesRead = 0;
    *BytesNeeded = 0;

    switch (Oid) {
    case OID_802_3_MULTICAST_LIST:
        Status = NICSetMulticastList(Adapter, InformationBuffer, InformationBufferLength,
                                     BytesRead, BytesNeeded);
        break;

    case OID_GEN_CURRENT_PACKET_FILTER:
        if (InformationBufferLength != sizeof(ULONG)) {
            *BytesNeeded = sizeof(ULONG);
            Status = NDIS_STATUS_INVALID_LENGTH;
            break;
        }
        NdisMoveMemory(&PacketFilter, InformationBuffer, sizeof(ULONG));
        *BytesRead = InformationBufferLength;
        Status = NICSetPacketFilter(Adapter, PacketFilter);
        break;

    case OID_GEN_CURRENT_LOOKAHEAD:
        if (InformationBufferLength != sizeof(ULONG)) {
            *BytesNeeded = sizeof(ULONG);
            Status = NDIS_STATUS_INVALID_LENGTH;
            break;
        }
        Adapter->ulLookAhead = *(PULONG)InformationBuffer;
        *BytesRead = sizeof(ULONG);
        Status = NDIS_STATUS_SUCCESS;
        break;

    case OID_PNP_SET_POWER:
        if (InformationBufferLength != sizeof(NDIS_DEVICE_POWER_STATE)) {
            Status = NDIS_STATUS_INVALID_LENGTH;
            break;
        }
        *BytesRead = sizeof(NDIS_DEVICE_POWER_STATE);
        Status = NDIS_STATUS_SUCCESS;
        break;

    case OID_PNP_ADD_WAKE_UP_PATTERN:
    case OID_PNP_REMOVE_WAKE_UP_PATTERN:
        if (InformationBufferLength < sizeof(NDIS_PM_PACKET_PATTERN)) {
            Status = NDIS_STATUS_BUFFER_TOO_SHORT;
            *BytesNeeded = sizeof(NDIS_PM_PACKET_PATTERN);
            break;
        }
        pPmPattern = (PNDIS_PM_PACKET_PATTERN)InformationBuffer;
        if (InformationBufferLength < pPmPattern->PatternOffset + pPmPattern->PatternSize) {
            Status = NDIS_STATUS_BUFFER_TOO_SHORT;
            *BytesNeeded = pPmPattern->PatternOffset + pPmPattern->PatternSize;
            break;
        }
        *BytesRead = pPmPattern->PatternOffset + pPmPattern->PatternSize;
        Status = NDIS_STATUS_SUCCESS;
        break;

    case OID_PNP_ENABLE_WAKE_UP:
        if (InformationBufferLength != sizeof(ULONG)) {
            *BytesNeeded = sizeof(ULONG);
            Status = NDIS_STATUS_INVALID_LENGTH;
            break;
        }
        *BytesRead = sizeof(ULONG);
        Status = NDIS_STATUS_SUCCESS;
        break;

    default:
        Status = NDIS_STATUS_INVALID_OID;
        break;
    }

    return Status;
}

/* 0x11650 NICSetMulticastList */
NDIS_STATUS
NICSetMulticastList(
    IN  PMP_ADAPTER Adapter,
    IN  PVOID       InformationBuffer,
    IN  ULONG       InformationBufferLength,
    OUT PULONG      pBytesRead,
    OUT PULONG      pBytesNeeded
    )
{
    NDIS_STATUS Status = NDIS_STATUS_SUCCESS;
    ULONG       index;

    *pBytesNeeded = 0;
    *pBytesRead = InformationBufferLength;

    if (InformationBufferLength % ETH_LENGTH_OF_ADDRESS) {
        return NDIS_STATUS_INVALID_LENGTH;
    }

    if (InformationBufferLength > (NIC_MAX_MCAST_LIST * ETH_LENGTH_OF_ADDRESS)) {
        Status = NDIS_STATUS_MULTICAST_FULL;
        *pBytesNeeded = NIC_MAX_MCAST_LIST * ETH_LENGTH_OF_ADDRESS;
    } else {
        NdisZeroMemory(Adapter->MCList, NIC_MAX_MCAST_LIST * ETH_LENGTH_OF_ADDRESS);
        NdisMoveMemory(Adapter->MCList, InformationBuffer, InformationBufferLength);
        Adapter->ulMCListSize = InformationBufferLength / ETH_LENGTH_OF_ADDRESS;

        for (index = 0; index < Adapter->ulMCListSize; index++) {
            DbgPrint("Set Multicast List:(%d) = %02x-%02x-%02x-%02x-%02x-%02x\n", index,
                     Adapter->MCList[index][0], Adapter->MCList[index][1],
                     Adapter->MCList[index][2], Adapter->MCList[index][3],
                     Adapter->MCList[index][4], Adapter->MCList[index][5]);
        }
    }

    return Status;
}

/* 0x117C0 NICSetPacketFilter */
NDIS_STATUS
NICSetPacketFilter(
    IN PMP_ADAPTER  Adapter,
    IN ULONG        PacketFilter
    )
{
    NDIS_STATUS Status = NDIS_STATUS_SUCCESS;

    if (PacketFilter & ~NIC_SUPPORTED_FILTERS) {
        return NDIS_STATUS_NOT_SUPPORTED;
    }

    if (PacketFilter != Adapter->PacketFilter) {
        Adapter->PacketFilter = PacketFilter;
    }

    return Status;
}
