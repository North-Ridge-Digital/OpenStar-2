/*
 * tsii_mem_mgmt.h - user-mappable frame memory of tsii_bus.sys 1.0.9 (The 3D Crew): pages from
 * MmAllocatePagesForMdl mapped both into system space and into the calling process.
 */
#ifndef _TSII_MEM_MGMT_H_
#define _TSII_MEM_MGMT_H_

extern "C" {
NTSTATUS CreateAndMapUserBuffer(PVOID *uvAddr, PMDL *mdl, PVOID *kvAddr, SIZE_T size, HANDLE pid);
NTSTATUS UnmapUserBuffer(PMDL mdl, PVOID userVa, PVOID kernelVa);
}

#endif /* _TSII_MEM_MGMT_H_ */
