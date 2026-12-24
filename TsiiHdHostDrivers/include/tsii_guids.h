/*
 * tsii_guids.h - GUIDs shared by tsii_bus.sys and tsii_ndis.sys 1.0.9.
 * (Original: c:\twc\he\thunderstorm\v1.1.0\src\driver\include\tsii_guids.h; text reconstructed.)
 *
 * GUID_BUS_NDIS_INTERFACE_TSII: the query interface tsii_bus exposes on its TsiiNdis child PDO
 * (TsiiBusRegisterQueryInterface) and tsii_ndis imports (GetPCIBusInterfaceStandard);
 * value read from both images (tsii_bus .rdata RVA 0xF630, tsii_ndis RVA 0x2D9C).
 * The device setup class {fdc9434a-3ddf-4d38-9406-8c49ffc1ce49} ("TWC") is only in the INFs.
 */
#ifndef _TSII_GUIDS_H_
#define _TSII_GUIDS_H_

/* {56f0da43-92dc-4e51-b61b-98b8e0fc1e2b} */
DEFINE_GUID(GUID_BUS_NDIS_INTERFACE_TSII,
    0x56f0da43, 0x92dc, 0x4e51, 0xb6, 0x1b, 0x98, 0xb8, 0xe0, 0xfc, 0x1e, 0x2b);

#endif /* _TSII_GUIDS_H_ */
