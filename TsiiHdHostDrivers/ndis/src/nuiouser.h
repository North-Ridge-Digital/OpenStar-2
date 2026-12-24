/*
 * nuiouser.h - user/kernel definitions the KMDF "ndisedge" sample shares with ndisprot.
 * (Original: ...\tsii_ndis_driver_project\sys\nuiouser.h, named by the PDB; text reconstructed.)
 *
 * Only NDISPROT_INDICATE_STATUS is used by tsii_ndis 1.0.9 (as MP_ADAPTER.NdisProtIndicateStatus,
 * 12 bytes, PDB). INFERRED: the sample's IOCTL_NDISPROT_* codes and query/set structures were
 * also in this header; nothing in the image refers to them, so they are not reproduced.
 */
#ifndef __NUIOUSER__H
#define __NUIOUSER__H

/* PDB: struct _NDISPROT_INDICATE_STATUS, 12 bytes */
typedef struct _NDISPROT_INDICATE_STATUS
{
    ULONG   IndicatedStatus;        /* NDIS_STATUS */
    ULONG   StatusBufferOffset;     /* from start of this struct */
    ULONG   StatusBufferLength;     /* in bytes */
} NDISPROT_INDICATE_STATUS, *PNDISPROT_INDICATE_STATUS;

#endif /* __NUIOUSER__H */
