/*
 * tsii_nic.h - the bus side of the TsiiNdis virtual NIC, tsii_bus.sys 1.0.9 (The 3D Crew).
 * tsii_ndis.sys reaches these through TSII_BUS_NDIS_INTERFACE (include/tsii_bus_to_ndis_interface.h);
 * IP datagrams the card forwards (PACKET/UPSTR_IP_PKT) go up through fnWriteIpData.
 */
#ifndef _TSII_NIC_H_
#define _TSII_NIC_H_

extern "C" {
VOID TsiiNdisQueryNicConfiguration(PTSII_BUS_NIC_CONFIG cfg);
VOID SendOfflineDecoderIpInitCmd(VOID);
VOID SendOfflineDecoderIpShutdownCmd(VOID);
VOID TsiiNdisMpDriverEnabled(PVOID context);
VOID TsiiNdisMpDriverDisabled(PVOID context);
}

/* C++ linkage in the original (?SendIgmpMCQuery@@YGEPAX@Z) */
UCHAR SendIgmpMCQuery(PVOID context);

#endif /* _TSII_NIC_H_ */
