/*
 * tsii_bus_to_ndis_interface.h - the private interface between tsii_bus.sys (the TSTORM2 bus
 * driver, which owns the card) and tsii_ndis.sys (the NDIS 5.1 miniport it enumerates).
 * (Original: c:\twc\he\thunderstorm\v1.1.0\src\driver\include\tsii_bus_to_ndis_interface.h;
 * text reconstructed, layouts from the bus and ndis PDBs.)
 *
 *   bus -> ndis  writeIpDataPacket  MPWriteIpDataPacket: one IP datagram that the card sent up
 *                                   as PACKET/UPSTR_IP_PKT, passed BY VALUE (2636 bytes; the
 *                                   ndis export is _MPWriteIpDataPacket@2640)
 *   ndis -> bus  queryNicConfig     TsiiNdisQueryNicConfiguration: MAC address of the virtual NIC
 *                mpDriverEnabled    TsiiNdisMpDriverEnabled: miniport up, card IP forwarding on
 *                mpDriverDisabled   TsiiNdisMpDriverDisabled: miniport down, forwarding off
 *
 * The bus fills queryNicConfig/mpDriverEnabled/mpDriverDisabled; tsii_ndis fills
 * writeIpDataPacket when it imports the interface (WdfDeviceAddQueryInterface with
 * ImportInterface = TRUE, see docs/DEVICE_STACK.md).
 */
#ifndef _TSII_BUS_TO_NDIS_INTERFACE_H_
#define _TSII_BUS_TO_NDIS_INTERFACE_H_

#define TSII_IP_DATA_PAYLOAD_SIZE   (14 * 188)      /* 2632 = MAX_TRANSPORT_PAYLOAD, 14 TS packets */

/* PDB: struct _IP_DATA_PACKET, 2636 bytes */
typedef struct _IP_DATA_PACKET
{
    UINT32  payloadCount;
    UCHAR   payload[TSII_IP_DATA_PAYLOAD_SIZE];
} IP_DATA_PACKET, *PIP_DATA_PACKET;

/* PDB: struct _TSII_BUS_NIC_CONFIG, 6 bytes */
typedef struct _TSII_BUS_NIC_CONFIG
{
    UCHAR   macAddr[6];
} TSII_BUS_NIC_CONFIG, *PTSII_BUS_NIC_CONFIG;

typedef BOOLEAN (*PFN_TSII_NDIS_WRITE_IP_DATA_PACKET)(IP_DATA_PACKET packet, PVOID context);
typedef VOID    (*PFN_TSII_NIC_QUERY_CONFIG)(PTSII_BUS_NIC_CONFIG cfg);
typedef VOID    (*PFN_TSII_NDIS_MP_DRIVER_ENABLED)(PVOID context);
typedef VOID    (*PFN_TSII_NDIS_MP_DRIVER_DISABLED)(PVOID context);

/* PDB: struct _TSII_BUS_NDIS_INTERFACE, 32 bytes */
typedef struct _TSII_BUS_NDIS_INTERFACE
{
    INTERFACE                           InterfaceHeader;    /* Size 32, Version 1 */
    PFN_TSII_NDIS_WRITE_IP_DATA_PACKET  writeIpDataPacket;
    PFN_TSII_NIC_QUERY_CONFIG           queryNicConfig;
    PFN_TSII_NDIS_MP_DRIVER_ENABLED     mpDriverEnabled;
    PFN_TSII_NDIS_MP_DRIVER_DISABLED    mpDriverDisabled;
} TSII_BUS_NDIS_INTERFACE, *PTSII_BUS_NDIS_INTERFACE;

#endif /* _TSII_BUS_TO_NDIS_INTERFACE_H_ */
