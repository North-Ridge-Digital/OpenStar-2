/*
 * tsii_ndis.h - adapter context, constants and prototypes of tsii_ndis.sys 1.0.9 (The 3D Crew).
 * (Original: ...\tsii_ndis_driver_project\sys\tsii_ndis.h, named by the PDB; text reconstructed.)
 *
 * Layouts are the PDB's: MP_ADAPTER 1224 bytes, RCB 1556, TCB 1560, MP_GLOBAL_DATA 16,
 * WDF_DEVICE_INFO 4, WDM_NDIS_REQUEST 64 (all C_ASSERTed at the end).
 * Constant values come from the code (sizes, tags, flags); names follow the KMDF ndisedge
 * sample the driver is derived from (INFERRED).
 */
#ifndef _TSII_NDIS_H_
#define _TSII_NDIS_H_

#define MP_NDIS_MAJOR_VERSION       5
#define MP_NDIS_MINOR_VERSION       1

#define NIC_TAG                     ((ULONG)'MDWN')     /* 0x4D44574E, "NWDM" in memory */
#define NIC_ADAPTER_NAME_SIZE       128
#define NIC_MAX_MCAST_LIST          32
#define NIC_MAX_BUSY_SENDS          64
#define NIC_MAX_BUSY_RECVS          64
#define NIC_LINK_SPEED              100000              /* in 100 bps: 10 Mbps */
#define NIC_MEDIA_TYPE              NdisMedium802_3
#define NIC_INTERFACE_TYPE          NdisInterfacePci
#define NIC_VENDOR_DESC             "The Weather Channel"
#define NIC_VENDOR_ID               0x00FFFFFF
#define NIC_VENDOR_DRIVER_VERSION   0x00010000
#define NIC_MAX_SEND_PACKETS        5
#define NIC_SUPPORTED_FILTERS       (NDIS_PACKET_TYPE_DIRECTED | NDIS_PACKET_TYPE_MULTICAST | \
                                     NDIS_PACKET_TYPE_ALL_MULTICAST | NDIS_PACKET_TYPE_BROADCAST | \
                                     NDIS_PACKET_TYPE_PROMISCUOUS)             /* 0x2F */
#define NIC_CHECK_FOR_HANG_SECONDS  10

#define ETH_HEADER_SIZE             14
#define ETH_MAX_DATA_SIZE           1500
/* original defect (kept): no parentheses, so ETH_MAX_PACKET_SIZE * n = 14 + 1500 * n
   (OID_GEN_RECEIVE_BUFFER_SPACE answers 96014, not 96896) */
#define ETH_MAX_PACKET_SIZE         ETH_HEADER_SIZE + ETH_MAX_DATA_SIZE
#define ETH_MIN_PACKET_SIZE         60
#define NIC_BUFFER_SIZE             (ETH_MAX_PACKET_SIZE)                     /* 1514 */

/* NdisMQueryAdapterResources buffer: sizeof(NDIS_RESOURCE_LIST) + 10 descriptors = 184 */
#define NIC_RESOURCE_BUF_SIZE       (sizeof(NDIS_RESOURCE_LIST) + (10 * sizeof(CM_PARTIAL_RESOURCE_DESCRIPTOR)))

#define ETH_IS_LOCALLY_ADMINISTERED(Address) \
    (BOOLEAN)(((PUCHAR)(Address))[0] & ((UCHAR)0x02))

/* MP_ADAPTER.Flags */
#define fMP_RESET_IN_PROGRESS               0x00000001
#define fMP_DISCONNECTED                    0x00000002
#define fMP_ADAPTER_HALT_IN_PROGRESS        0x00000004
#define fMP_ADAPTER_SURPRISE_REMOVED        0x00000008
#define fMP_ADAPTER_RECV_LOOKASIDE          0x00000010
#define fMP_INIT_IN_PROGRESS                0x00000020
#define fMP_SEND_SIDE_RESOURCE_ALLOCATED    0x00000040
#define fMP_RECV_SIDE_RESOURCE_ALLOCATED    0x00000080
#define fMP_POST_READS                      0x00000100
#define fMP_POST_WRITES                     0x00000200

#define MP_SET_FLAG(_M, _F)         ((_M)->Flags |= (_F))
#define MP_CLEAR_FLAG(_M, _F)       ((_M)->Flags &= ~(_F))
#define MP_TEST_FLAG(_M, _F)        (((_M)->Flags & (_F)) != 0)
#define MP_TEST_FLAGS(_M, _F)       (((_M)->Flags & (_F)) == (_F))
#define MP_IS_READY(_M)             (((_M)->Flags & (fMP_DISCONNECTED | fMP_RESET_IN_PROGRESS | \
                                      fMP_ADAPTER_HALT_IN_PROGRESS | fMP_INIT_IN_PROGRESS | \
                                      fMP_ADAPTER_SURPRISE_REMOVED)) == 0)

#define MP_INC_REF(_A)              NdisInterlockedIncrement(&(_A)->RefCount)
/* the ASSERT text in the image is "Adapter->RefCount >= 0": _A is pasted unparenthesised */
#define MP_DEC_REF(_A, line)                                \
    {                                                       \
        NdisInterlockedDecrement(&(_A)->RefCount);          \
        TSII_ASSERT(_A->RefCount >= 0, line);               \
        if ((_A)->RefCount == 0) {                          \
            NdisSetEvent(&(_A)->HaltEvent);                 \
        }                                                   \
    }

/* WDK 7600 ndis.h macro (WDK 10 declares NdisAllocateSpinLock as an NDIS.SYS export) */
#define NdisAllocateSpinLock7600(_SpinLock)   KeInitializeSpinLock(&(_SpinLock)->SpinLock)

/* NTSTATUS -> NDIS_STATUS, inline in NICInitializeAdapter (0x14AEE) */
#define NTStatusToNdisStatus(_NtStatus, _pNdisStatus)                       \
    {                                                                       \
        if ((_NtStatus) == STATUS_SUCCESS ||                                \
            (_NtStatus) == STATUS_PENDING ||                                \
            (_NtStatus) == STATUS_BUFFER_OVERFLOW ||                        \
            (_NtStatus) == STATUS_UNSUCCESSFUL ||                           \
            (_NtStatus) == STATUS_INSUFFICIENT_RESOURCES ||                 \
            (_NtStatus) == STATUS_NOT_SUPPORTED) {                          \
            *(_pNdisStatus) = (NDIS_STATUS)(_NtStatus);                     \
        } else if ((_NtStatus) == STATUS_BUFFER_TOO_SMALL) {                \
            *(_pNdisStatus) = NDIS_STATUS_BUFFER_TOO_SHORT;                 \
        } else if ((_NtStatus) == STATUS_INVALID_BUFFER_SIZE) {             \
            *(_pNdisStatus) = NDIS_STATUS_INVALID_LENGTH;                   \
        } else if ((_NtStatus) == STATUS_INVALID_PARAMETER) {               \
            *(_pNdisStatus) = NDIS_STATUS_INVALID_DATA;                     \
        } else if ((_NtStatus) == STATUS_NO_MORE_ENTRIES) {                 \
            *(_pNdisStatus) = NDIS_STATUS_ADAPTER_NOT_FOUND;                \
        } else if ((_NtStatus) == STATUS_DEVICE_NOT_READY) {                \
            *(_pNdisStatus) = NDIS_STATUS_ADAPTER_NOT_READY;                \
        } else {                                                            \
            *(_pNdisStatus) = NDIS_STATUS_FAILURE;                          \
        }                                                                   \
    }

typedef enum
{
    IRPLOCK_CANCELABLE,
    IRPLOCK_CANCEL_STARTED,
    IRPLOCK_CANCEL_COMPLETE,
    IRPLOCK_COMPLETED
} IRPLOCK;

/* PDB: struct _TCB, 1560 bytes (send control block; tsii_ndis never transmits, see tsii_send.c) */
typedef struct _TCB
{
    LIST_ENTRY          List;
    LONG                Ref;
    PVOID               Adapter;
    PIRP                Irp;
    PMDL                Mdl;
    IRPLOCK             IrpLock;
    PNDIS_BUFFER        Buffer;
    PNDIS_PACKET        OrgSendPacket;
    PUCHAR              pData;
    ULONG               ulSize;
    UCHAR               Data[NIC_BUFFER_SIZE];
} TCB, *PTCB;

/* PDB: struct _RCB, 1556 bytes (receive control block: one Ethernet frame) */
typedef struct _RCB
{
    LIST_ENTRY          ListEntry;
    LONG                Ref;
    PVOID               Adapter;
    PIRP                Irp;
    IRPLOCK             IrpLock;
    PNDIS_BUFFER        Buffer;
    PNDIS_PACKET        Packet;
    PUCHAR              pData;
    ULONG               ulSize;
    UCHAR               Data[NIC_BUFFER_SIZE];
} RCB, *PRCB;

/* PDB: struct _WDM_NDIS_REQUEST, 64 bytes */
typedef struct _WDM_NDIS_REQUEST
{
    NDIS_WORK_ITEM      WorkItem;
    NDIS_OID            Oid;
    NDIS_REQUEST_TYPE   RequestType;
    PVOID               InformationBuffer;
    ULONG               InformationBufferLength;
    PULONG              BytesReadOrWritten;
    PULONG              BytesNeeded;
} WDM_NDIS_REQUEST, *PWDM_NDIS_REQUEST;

/* PDB: struct _MP_ADAPTER, 1224 bytes */
typedef struct _MP_ADAPTER
{
    LIST_ENTRY              List;
    LONG                    RefCount;
    NDIS_SPIN_LOCK          Lock;
    NDIS_EVENT              InitEvent;
    NDIS_EVENT              HaltEvent;
    PDEVICE_OBJECT          Pdo;
    PDEVICE_OBJECT          Fdo;
    PDEVICE_OBJECT          NextDeviceObject;
    WDFDEVICE               WdfDevice;
    NDIS_HANDLE             AdapterHandle;
    WCHAR                   AdapterName[NIC_ADAPTER_NAME_SIZE];
    WCHAR                   AdapterDesc[NIC_ADAPTER_NAME_SIZE];
    ULONG                   Flags;
    UCHAR                   PermanentAddress[ETH_LENGTH_OF_ADDRESS];
    UCHAR                   CurrentAddress[ETH_LENGTH_OF_ADDRESS];
    WDM_NDIS_REQUEST        WdmNdisRequest;
    BOOLEAN                 Promiscuous;
    BOOLEAN                 RequestPending;
    BOOLEAN                 ResetPending;
    BOOLEAN                 IsHardwareDevice;
    BOOLEAN                 TargetSupportsChainedMdls;

    /* send */
    NDIS_HANDLE             SendBufferPoolHandle;
    LIST_ENTRY              SendFreeList;
    LIST_ENTRY              SendWaitList;
    LIST_ENTRY              SendBusyList;
    PUCHAR                  TCBMem;
    LONG                    nBusySend;
    NDIS_SPIN_LOCK          SendLock;

    /* receive */
    LIST_ENTRY              RecvFreeList;
    LIST_ENTRY              RecvBusyList;
    NDIS_SPIN_LOCK          RecvLock;
    LONG                    nBusyRecv;
    NDIS_HANDLE             RecvPacketPoolHandle;
    NDIS_HANDLE             RecvBufferPoolHandle;
    PUCHAR                  RCBMem;
    NDIS_WORK_ITEM          ReadWorkItem;
    LONG                    IsReadWorkItemQueued;

    ULONG                   PacketFilter;
    ULONG                   ulLookAhead;
    ULONG                   ulLinkSpeed;
    ULONG                   ulMCListSize;
    UCHAR                   MCList[NIC_MAX_MCAST_LIST][ETH_LENGTH_OF_ADDRESS];

    /* statistics */
    ULONG64                 GoodTransmits;
    ULONG64                 GoodReceives;
    ULONG                   NumTxSinceLastAdjust;
    ULONG                   TxAbortExcessCollisions;
    ULONG                   TxLateCollisions;
    ULONG                   TxDmaUnderrun;
    ULONG                   TxLostCRS;
    ULONG                   TxOKButDeferred;
    ULONG                   OneRetry;
    ULONG                   MoreThanOneRetry;
    ULONG                   TotalRetries;
    ULONG                   TransmitFailuresOther;
    ULONG                   RcvCrcErrors;
    ULONG                   RcvAlignmentErrors;
    ULONG                   RcvResourceErrors;
    ULONG                   RcvDmaOverrunErrors;
    ULONG                   RcvCdtFrames;
    ULONG                   RcvRuntErrors;

    /* lower edge (the sample's ndisprot target; here the tsii_bus child stack) */
    HANDLE                  FileHandle;
    PFILE_OBJECT            FileObject;
    PDEVICE_OBJECT          TargetDeviceObject;
    UCHAR                   PhyNicMacAddress[ETH_LENGTH_OF_ADDRESS];
    PCALLBACK_OBJECT        CallbackObject;
    PVOID                   CallbackRegisterationHandle;
    PIRP                    StatusIndicationIrp;
    IRPLOCK                 StatusIndicationIrpLock;
    NDISPROT_INDICATE_STATUS NdisProtIndicateStatus;

    /* The 3D Crew: interface to tsii_bus (tsii_bus_to_ndis_interface.h) */
    TSII_BUS_NDIS_INTERFACE             tsiiBusNdisInterface;
    PFN_TSII_NIC_QUERY_CONFIG           fnTsiiBusNdisQueryConfig;
    PFN_TSII_NDIS_MP_DRIVER_ENABLED     mpDriverEnabled;
    PFN_TSII_NDIS_MP_DRIVER_DISABLED    mpDriverDisabled;

    ULONG                   nReadsPosted;
    ULONG                   nReadsCompletedWithError;
    ULONG                   nPacketsIndicated;
    ULONG                   nPacketsReturned;
    ULONG                   nBytesRead;
    ULONG                   nPacketsArrived;
    ULONG                   nWritesPosted;
    ULONG                   nWritesCompletedWithError;
    ULONG                   nBytesArrived;
    ULONG                   nBytesWritten;
    ULONG                   nReadWorkItemScheduled;
} MP_ADAPTER, *PMP_ADAPTER;

/* PDB: struct _MP_GLOBAL_DATA, 16 bytes */
typedef struct _MP_GLOBAL_DATA
{
    LIST_ENTRY      AdapterList;
    NDIS_SPIN_LOCK  Lock;
} MP_GLOBAL_DATA, *PMP_GLOBAL_DATA;

/* PDB: struct _WDF_DEVICE_INFO, 4 bytes: KMDF context of the miniport's WDFDEVICE */
typedef struct _WDF_DEVICE_INFO
{
    PMP_ADAPTER Adapter;
} WDF_DEVICE_INFO, *PWDF_DEVICE_INFO;

/* 0x105F0 GetWdfDeviceInfo (tsii_ndis.h line 345) */
WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(WDF_DEVICE_INFO, GetWdfDeviceInfo)

C_ASSERT(sizeof(TCB) == 1560);
C_ASSERT(sizeof(RCB) == 1556);
C_ASSERT(sizeof(WDM_NDIS_REQUEST) == 64);
C_ASSERT(sizeof(MP_ADAPTER) == 1224);
C_ASSERT(FIELD_OFFSET(MP_ADAPTER, Flags) == 0x248);
C_ASSERT(FIELD_OFFSET(MP_ADAPTER, IsHardwareDevice) == 0x29B);
C_ASSERT(FIELD_OFFSET(MP_ADAPTER, RecvLock) == 0x2DC);
C_ASSERT(FIELD_OFFSET(MP_ADAPTER, GoodTransmits) == 0x3F0);
C_ASSERT(FIELD_OFFSET(MP_ADAPTER, tsiiBusNdisInterface) == 0x470);
C_ASSERT(FIELD_OFFSET(MP_ADAPTER, mpDriverEnabled) == 0x494);
C_ASSERT(FIELD_OFFSET(MP_ADAPTER, mpDriverDisabled) == 0x498);
C_ASSERT(sizeof(MP_GLOBAL_DATA) == 16);

/* globals */
extern NDIS_HANDLE      NdisWrapperHandle;
extern MP_GLOBAL_DATA   GlobalData;
extern ULONG            g_ulAddress;
extern NDIS_OID         NICSupportedOids[39];

/* tsii_ndis.c */
DRIVER_INITIALIZE DriverEntry;
NDIS_STATUS MPInitialize(OUT PNDIS_STATUS OpenErrorStatus, OUT PUINT SelectedMediumIndex,
                         IN PNDIS_MEDIUM MediumArray, IN UINT MediumArraySize,
                         IN NDIS_HANDLE MiniportAdapterHandle, IN NDIS_HANDLE WrapperConfigurationContext);
BOOLEAN     MPCheckForHang(IN NDIS_HANDLE MiniportAdapterContext);
VOID        MPHalt(IN NDIS_HANDLE MiniportAdapterContext);
VOID        MPPnPEventNotify(IN NDIS_HANDLE MiniportAdapterContext, IN NDIS_DEVICE_PNP_EVENT PnPEvent,
                             IN PVOID InformationBuffer, IN ULONG InformationBufferLength);
VOID        MPCancelSendPackets(IN NDIS_HANDLE MiniportAdapterContext, IN PVOID CancelId);
NDIS_STATUS MPReset(OUT PBOOLEAN AddressingReset, IN NDIS_HANDLE MiniportAdapterContext);
VOID        MPUnload(IN PDRIVER_OBJECT DriverObject);
VOID        MPShutdown(IN NDIS_HANDLE MiniportAdapterContext);

/* tsii_ndis_init.c */
NDIS_STATUS NICAllocAdapter(OUT PMP_ADAPTER *pAdapter);
VOID        NICFreeAdapter(IN PMP_ADAPTER Adapter);
NDIS_STATUS NICAllocSendResources(IN PMP_ADAPTER Adapter);
VOID        NICFreeSendResources(IN PMP_ADAPTER Adapter);
NDIS_STATUS NICAllocRecvResources(IN PMP_ADAPTER Adapter);
VOID        NICFreeRecvResources(IN PMP_ADAPTER Adapter);
VOID        NICAttachAdapter(IN PMP_ADAPTER Adapter);
VOID        NICDetachAdapter(IN PMP_ADAPTER Adapter);
NDIS_STATUS NICReadRegParameters(IN PMP_ADAPTER Adapter, IN NDIS_HANDLE WrapperConfigurationContext);
NDIS_STATUS NICInitializeAdapter(IN PMP_ADAPTER Adapter, IN NDIS_HANDLE WrapperConfigurationContext);
NTSTATUS    NICInitAdapterWorker(IN PMP_ADAPTER Adapter);

/* tsii_send.c */
VOID        MPSendPackets(IN NDIS_HANDLE MiniportAdapterContext, IN PPNDIS_PACKET PacketArray,
                          IN UINT NumberOfPackets);

/* tsii_request.c */
NDIS_STATUS MPQueryInformation(IN NDIS_HANDLE MiniportAdapterContext, IN NDIS_OID Oid,
                               IN PVOID InformationBuffer, IN ULONG InformationBufferLength,
                               OUT PULONG BytesWritten, OUT PULONG BytesNeeded);
NDIS_MEDIA_STATE NICGetMediaConnectStatus(IN PMP_ADAPTER Adapter);
NDIS_STATUS MPSetInformation(IN NDIS_HANDLE MiniportAdapterContext, IN NDIS_OID Oid,
                             IN PVOID InformationBuffer, IN ULONG InformationBufferLength,
                             OUT PULONG BytesRead, OUT PULONG BytesNeeded);
NDIS_STATUS NICSetMulticastList(IN PMP_ADAPTER Adapter, IN PVOID InformationBuffer,
                                IN ULONG InformationBufferLength, OUT PULONG pBytesRead,
                                OUT PULONG pBytesNeeded);
NDIS_STATUS NICSetPacketFilter(IN PMP_ADAPTER Adapter, IN ULONG PacketFilter);

/* tsii_bus_to_ndis_interface.c */
NTSTATUS    GetPCIBusInterfaceStandard(IN PDEVICE_OBJECT DeviceObject,
                                       OUT PTSII_BUS_NDIS_INTERFACE tsiiBusNdisInterface);

#endif /* _TSII_NDIS_H_ */
