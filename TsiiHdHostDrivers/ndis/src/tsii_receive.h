/*
 * tsii_receive.h - receive path of tsii_ndis.sys 1.0.9 (The 3D Crew).
 * (Original: ...\tsii_ndis_driver_project\sys\tsii_receive.h, named by the PDB; text reconstructed.)
 */
#ifndef _TSII_RECEIVE_H_
#define _TSII_RECEIVE_H_

/* PDB: struct _ETH_HEADER, 14 bytes */
#include <pshpack1.h>
typedef struct _ETH_HEADER
{
    UCHAR       DstAddr[ETH_LENGTH_OF_ADDRESS];
    UCHAR       SrcAddr[ETH_LENGTH_OF_ADDRESS];
    USHORT      EthType;
} ETH_HEADER, *PETH_HEADER;
#include <poppack.h>

/* bus -> ndis entry point of TSII_BUS_NDIS_INTERFACE.writeIpDataPacket (_MPWriteIpDataPacket@2640) */
BOOLEAN MPWriteIpDataPacket(IN IP_DATA_PACKET packet, IN PVOID context);

VOID    NICFreeRCB(IN PRCB pRCB);
VOID    NICIndicateReceivedPacket(IN PRCB pRCB, IN ULONG BytesToIndicate);
BOOLEAN NICIsPacketAcceptable(IN PMP_ADAPTER Adapter, IN PUCHAR pDstMac);
BOOLEAN NICIsMulticastMatch(IN PMP_ADAPTER Adapter, IN PUCHAR pDstMac);
VOID    MPReturnPacket(IN NDIS_HANDLE MiniportAdapterContext, IN PNDIS_PACKET Packet);

#endif /* _TSII_RECEIVE_H_ */
