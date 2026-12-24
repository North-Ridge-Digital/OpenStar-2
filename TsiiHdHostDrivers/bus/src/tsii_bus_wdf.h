/*
 * tsii_bus_wdf.h - KMDF object contexts of tsii_bus.sys 1.0.9 (The 3D Crew) and the device
 * extension.
 *
 * The four WDF_DECLARE_CONTEXT_TYPE_WITH_NAME accessors are named in the PDB with this file as their
 * source (GetSignalContext line 126, GetWdfFileContext 144, GetDeviceExtension 321,
 * PdoGetChildData 330), in that order. INFERRED: everything else about the file's text.
 *
 * The driver keeps one global pointer to the FDO's extension, gPdx, set at the end of
 * TsiiBusEvtDeviceAdd; nearly every function works through it (one card per system).
 */
#ifndef _TSII_BUS_WDF_H_
#define _TSII_BUS_WDF_H_

/* PDB: struct _SIGNAL_CONTEXT, 12 bytes - on a parked SIGNAL_AT_TIMECODE / SIGNAL_IN_FRAMES request */
typedef struct _SIGNAL_CONTEXT
{
    TSII_VITC   vitc;           /* fire when this time code is reached */
    HANDLE      handle;         /* the caller's event handle (used to cancel) */
    UCHAR       timeSource;     /* VIDEO_TIME_SOURCE or RENDER_TIME_SOURCE */
} SIGNAL_CONTEXT, *PSIGNAL_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(SIGNAL_CONTEXT, GetSignalContext)

/* PDB: struct _WDFFILEOBJECT_CONTEXT, 8 bytes */
typedef struct _WDFFILEOBJECT_CONTEXT
{
    FilePermissions permissions;
    BoardObjects    object;
} WDFFILEOBJECT_CONTEXT, *PWDFFILEOBJECT_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(WDFFILEOBJECT_CONTEXT, GetWdfFileContext)

/* PDB: struct LOST_FRAME_INFO_STRUCT, 2 bytes */
typedef struct LOST_FRAME_INFO_STRUCT
{
    UCHAR   idx;
    UCHAR   lost;
} LOST_FRAME_INFO, *PLOST_FRAME_INFO;

#define LOST_FRAME_INFO_COUNT   8

/* PDB: struct _DEVICE_EXTENSION, 1088 bytes (FDO context) */
typedef struct _DEVICE_EXTENSION
{
    WDFDEVICE               WdfDevice;
    WDFINTERRUPT            wdfIrq;
    ULONG                   irqVector;
    ULONG                   irqAffinity;
    UCHAR                   irqLevel;

    /* BAR0: shared memory (message rings at TSII_MSGQ_START) */
    PHYSICAL_ADDRESS        bar0PhysAddress;
    PULONG                  bar0VirtualAddress;
    ULONG                   bar0MemorySize;
    /* BAR2: I2O registers at 0, flash at HW_FLASH_REGION_OFFSET */
    PHYSICAL_ADDRESS        bar2PhysAddress;
    PULONG                  bar2VirtualAddress;
    ULONG                   bar2MemorySize;
    PULONG                  i2oBaseAddress;

    PTsiiMsgqAdmin          tsiiUpstreamQAdmin;
    PULONG                  tsiiUpstreamQBufStart;
    PULONG                  tsiiUpstreamQBufEnd;
    PTsiiMsgqAdmin          tsiiDownstreamQAdmin;
    PULONG                  tsiiDownstreamQBufStart;
    PULONG                  tsiiDownstreamQBufEnd;

    /* DMA: one common buffer holding TSII_HOST_FRAME_COUNT host frames */
    WDFDMAENABLER           dmaEnabler;
    ULONG                   maxTransferLength;
    WDFCOMMONBUFFER         commonBuffer;
    PUCHAR                  commonBufferBaseVA;
    PHYSICAL_ADDRESS        commonBufferBaseLA;
    ULONG                   frameCount;
    UINT32                  commonBufferSize;

    TSII_VITC               videoVitc;
    UCHAR                   gotFirstVitc;

    SharedMessage           messaging;
    HealthInfo              healthInfo;
    BlenderObject           blender;
    BoardObject             board;
    SwitcherObject          switcher;
    DecoderObject           offlineDecoder;
    DecoderObject           onlineDecoder;
    DecoderObject           nullDecoder;

    FrameQueue              ppcFreeFrameQueue;      /* host frames the PPC has given back */
    WDFSPINLOCK             ppcFFQSpinLock;
    UCHAR                   frameCredits;
    KSEMAPHORE              freeFrameSem;
    KSEMAPHORE              frameCreditSem;
    UCHAR                   mpegCredits;
    KSEMAPHORE              mpegCreditSem;

    WDFQUEUE                pendingQueue;           /* BLENDER_GET waiting for a free frame */
    WDFQUEUE                signalPendingQueue;     /* time code signals */
    WDFQUEUE                healthPendingQueue;     /* LISTEN_FOR_HEALTH_EVENTS */
    WDFQUEUE                flashQueue;             /* firmware/board info jobs */
    WDFQUEUE                configQueue;            /* persistent config/health info jobs */
    WDFQUEUE                decoderQueue;           /* offline decoder MPEG packets */

    WDFCOLLECTION           WdfDeviceCollection;
    WDFWMIINSTANCE          WmiDeviceArrivalEvent;
    UCHAR                   WmiPowerDeviceEnableRegistered;

    ObjectPermissionTable   permissionsTable;

    ULONG                   renderTickTime;
    ULONG                   idleTickTime;
    ULONG                   tickIncrement;

    /* TsiiNdis child (tsii_bus_to_ndis_interface.h) */
    PFN_TSII_NDIS_WRITE_IP_DATA_PACKET fnWriteIpData;
    UCHAR                   ndisMpReady;
    PVOID                   mpAdapter;
    UCHAR                   TsiiMacAddr[6];

    UCHAR                   DebugIsrFlag;
    UCHAR                   frameSeq[TSII_HOST_FRAME_COUNT];
    UCHAR                   lastFrameIdx;
    LOST_FRAME_INFO         lostFrameInfo[LOST_FRAME_INFO_COUNT];
} DEVICE_EXTENSION, *PDEVICE_EXTENSION;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(DEVICE_EXTENSION, GetDeviceExtension)

/* PDB: struct _CHILD_PDO_DEVICE_DATA, 8 bytes (TsiiNdis child PDO context) */
typedef struct _CHILD_PDO_DEVICE_DATA
{
    UINT32      InstanceNo;
    WDFIOTARGET WdfParentIoTarget;
} CHILD_PDO_DEVICE_DATA, *PCHILD_PDO_DEVICE_DATA;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(CHILD_PDO_DEVICE_DATA, PdoGetChildData)

/* the FDO extension (C++ linkage in the original: ?gPdx@@3PAU_DEVICE_EXTENSION@@A) */
extern PDEVICE_EXTENSION gPdx;

/* tsii_bus.cpp */
extern "C" {
DRIVER_INITIALIZE DriverEntry;
NTSTATUS TsiiBusEvtDeviceAdd(WDFDRIVER Driver, PWDFDEVICE_INIT DeviceInit);
NTSTATUS TsiiInitDma(WDFDEVICE device);
VOID InitCommonBuffer(PUCHAR commonBufferVA, PHYSICAL_ADDRESS commonBufferLA);
VOID TsiiBusDriverCleanup(WDFOBJECT Object);
VOID TsiiBusDeviceCleanup(WDFOBJECT Object);
BOOLEAN TsiiIsr(WDFINTERRUPT irq, ULONG msgId);
VOID TsiiDpc(WDFINTERRUPT irq, WDFOBJECT device);
NTSTATUS TsiiCreateNdisMiniportPdo(WDFDEVICE hDevice, PDEVICE_OBJECT fdoDeviceObject);
NTSTATUS TsiiBusRegisterQueryInterface(WDFDEVICE tsiiNdisChild);
NTSTATUS TsiiBusEvtDeviceProcessQueryInterfaceRequest(WDFDEVICE Device, LPGUID InterfaceType,
                                                      PINTERFACE ExposedInterface,
                                                      PVOID ExposedInterfaceSpecificData);
VOID TsiiBusEvtDeviceFileCreate(WDFDEVICE Device, WDFREQUEST Request, WDFFILEOBJECT FileObject);
VOID TsiiBusEvtFileCleanup(WDFFILEOBJECT FileObject);
VOID TsiiBusEvtDeviceFileClose(WDFFILEOBJECT FileObject);
VOID RingPpcDoorbell(PULONG irqRegister);
VOID TsiiCanceledOnQueue(WDFQUEUE Queue, WDFREQUEST Request);
VOID TsiiBusEvtIoDeviceControl(WDFQUEUE Queue, WDFREQUEST Request, size_t OutputBufferLength,
                               size_t InputBufferLength, ULONG IoControlCode);
NTSTATUS TsiiIrqEnable(WDFINTERRUPT irq, WDFDEVICE device);
NTSTATUS TsiiIrqDisable(WDFINTERRUPT irq, WDFDEVICE device);
NTSTATUS TsiiBusEvtDeviceD0EntryPostIrqsEnabled(WDFDEVICE device, WDF_POWER_DEVICE_STATE previousState);
NTSTATUS TsiiBusEvtDeviceD0ExitPreIrqsDisabled(WDFDEVICE device, WDF_POWER_DEVICE_STATE targetState);
NTSTATUS TsiiBusEvtDevicePrepareHardware(WDFDEVICE Device, WDFCMRESLIST Resources,
                                         WDFCMRESLIST ResourcesTranslated);
NTSTATUS TsiiBusEvtDeviceReleaseHardware(WDFDEVICE Device, WDFCMRESLIST ResourcesTranslated);
NTSTATUS TsiiBusEvtDeviceD0Entry(WDFDEVICE Device, WDF_POWER_DEVICE_STATE PreviousState);
VOID CleanupPdos(VOID);
NTSTATUS TsiiBusEvtDeviceD0Exit(WDFDEVICE Device, WDF_POWER_DEVICE_STATE PreviousState);
VOID ConfigAdd(WDFREQUEST request);
VOID ConfigRemove(WDFREQUEST request);
VOID ConfigUpdate(WDFREQUEST request);
VOID ConfigInit(WDFREQUEST request);
VOID ConfigComplete(WDFREQUEST request);
VOID GetHealthInfo(WDFREQUEST request);
VOID ListenForHealthEvents(WDFREQUEST request);
}

/* C++ linkage in the original */
VOID SendDispatcherDriverInitCmd(VOID);
VOID SendDispatcherDriverShutdownCmd(VOID);
VOID SendDecoderStartHealthCmd(VOID);
VOID SendDecoderStopHealthCmd(VOID);
VOID TsiiPrintPowerState(WDF_POWER_DEVICE_STATE state);

#endif /* _TSII_BUS_WDF_H_ */
