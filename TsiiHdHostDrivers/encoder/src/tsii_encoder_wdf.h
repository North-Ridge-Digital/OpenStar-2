/*
 * tsii_encoder_wdf.h - device context and KMDF callbacks of tsii_encoder.sys 1.0.9
 * ("TWC TS_II ENCODER Interface", PCI\VEN_1015&DEV_0002, the MISTRAL encoder card of the
 * IntelliStar 2 HD; x86 KMDF 1.9 checked build, 05/16/2012).
 *
 * Authors: The 3D Crew (the in-house IntelliStar developer group, Atlanta). Reconstruction from
 * the original binary and its PDB (c:\twc\he\thunderstorm\v1.1.0\src\driver\
 * tsii_encoder_driver_project\sys\tsii_encoder_wdf.h; GetDeviceExtension at line 114 comes from
 * the WDF_DECLARE_CONTEXT_TYPE_WITH_NAME below). Layouts are the PDB's, C_ASSERTed.
 *
 * Hardware as the driver sees it (PrepareHardware 0x176F0):
 *   BAR0 (1st memory resource)  shared memory of the card's PPC; message-queue admin blocks at
 *                               TSII_MSGQ_START (0x20000) downstream, 0x20010 upstream.
 *   BAR2 (2nd memory resource)  I2O doorbell registers at offset 0 (i2oBaseAddress), the x16
 *                               firmware flash at HW_FLASH_REGION_OFFSET (16 MB, 16 MB long).
 *   one line-based interrupt    inbound doorbell bit 30 = "upstream message queued".
 */
#ifndef _TSII_ENCODER_WDF_H_
#define _TSII_ENCODER_WDF_H_

#include "tsii_shared_msgs.h"
#include "tsii_health.h"
#include "tsii_configuration.h"
#include "tsii_flash.h"
#include "tsii_wdfrequest.h"

typedef struct EncoderObjectStruct
{
    PVOID        pid;                       /* +0  unused */
    BOOLEAN      opened;                    /* +4  set by EvtDeviceFileCreate, cleared on cleanup */
    PUSHORT      flashBaseAddress;          /* +8  BAR2 + 16 MB */
    PUSHORT      flashEndAddress;           /* +12 flashBaseAddress + 16 MB */
    HANDLE       flashThread;               /* +16 never closed */
    HANDLE       configThread;              /* +20 never closed */
    WDFSPINLOCK  signalingSpinLock;         /* +24 unused */
    FlashOps     currFlashOp;               /* +28 parameter of the flash thread */
    ConfigOps    currConfigOp;              /* +32 parameter of the config thread */
    USHORT       openRefCount;              /* +36 unused */
} EncoderObject, *PEncoderObject;
C_ASSERT(sizeof(EncoderObject) == 40);

typedef struct _DEVICE_EXTENSION
{
    WDFDEVICE           WdfDevice;                  /* +0 */
    WDFINTERRUPT        wdfIrq;                     /* +4 */
    ULONG               irqVector;                  /* +8 */
    ULONG               irqAffinity;                /* +12 */
    KIRQL               irqLevel;                   /* +16 */
    PHYSICAL_ADDRESS    bar0PhysAddress;            /* +24 */
    PULONG              bar0VirtualAddress;         /* +32 */
    ULONG               bar0MemorySize;             /* +36 */
    PHYSICAL_ADDRESS    bar2PhysAddress;            /* +40 */
    PULONG              bar2VirtualAddress;         /* +48 */
    ULONG               bar2MemorySize;             /* +52 */
    PULONG              i2oBaseAddress;             /* +56 = bar2VirtualAddress */
    PTsiiMsgqAdmin      tsiiUpstreamQAdmin;         /* +60 BAR0 + 0x20010 */
    PULONG              tsiiUpstreamQBufStart;      /* +64 */
    PULONG              tsiiUpstreamQBufEnd;        /* +68 */
    PTsiiMsgqAdmin      tsiiDownstreamQAdmin;       /* +72 BAR0 + 0x20000 */
    PULONG              tsiiDownstreamQBufStart;    /* +76 */
    PULONG              tsiiDownstreamQBufEnd;      /* +80 */
    SharedMessage       messaging;                  /* +84 */
    HealthInfo          healthInfo;                 /* +120 */
    EncoderObject       encoder;                    /* +160 */
    WDFQUEUE            flashQueue;                 /* +200 manual: READ/WRITE/ERASE_FIRMWARE */
    WDFQUEUE            configQueue;                /* +204 manual: GET_BOARD_INFO, CFG_*, GET_HEALTH */
    WDFQUEUE            healthPendingQueue;         /* +208 manual: LISTEN_FOR_HEALTH_EVENTS */
    WDFCOLLECTION       WdfDeviceCollection;        /* +212 unused */
    WDFWMIINSTANCE      WmiDeviceArrivalEvent;      /* +216 unused */
    BOOLEAN             WmiPowerDeviceEnableRegistered; /* +220 unused */
} DEVICE_EXTENSION, *PDEVICE_EXTENSION;
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, bar0PhysAddress) == 24);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, messaging) == 84);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, healthInfo) == 120);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, encoder) == 160);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, flashQueue) == 200);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, WmiPowerDeviceEnableRegistered) == 220);
C_ASSERT(sizeof(DEVICE_EXTENSION) == 224);

/* C linkage as in the original (_GetDeviceExtension@4, __WDF_DEVICE_EXTENSION_TYPE_INFO) */
extern "C" {
WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(DEVICE_EXTENSION, GetDeviceExtension)
}

/* The one device's context; set at the end of TsiiEncoderEvtDeviceAdd. C++ linkage
 * (?gPdx@@3PAU_DEVICE_EXTENSION@@A). */
extern PDEVICE_EXTENSION gPdx;

/* tsii_encoder.cpp */
extern "C" {

DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD TsiiEncoderEvtDeviceAdd;
EVT_WDF_OBJECT_CONTEXT_CLEANUP TsiiEncoderDriverCleanup;
EVT_WDF_OBJECT_CONTEXT_CLEANUP TsiiEncoderDeviceCleanup;
EVT_WDF_INTERRUPT_ISR TsiiEncoderIsr;
EVT_WDF_INTERRUPT_DPC TsiiEncoderDpc;
EVT_WDF_DEVICE_FILE_CREATE TsiiEncoderEvtDeviceFileCreate;
EVT_WDF_FILE_CLEANUP TsiiEncoderEvtFileCleanup;
EVT_WDF_FILE_CLOSE TsiiEncoderEvtDeviceFileClose;
VOID RingPpcDoorbell(PULONG irqRegister);
EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL TsiiEncoderEvtIoDeviceControl;
EVT_WDF_INTERRUPT_ENABLE TsiiIrqEnable;
EVT_WDF_INTERRUPT_DISABLE TsiiIrqDisable;
EVT_WDF_DEVICE_D0_ENTRY_POST_INTERRUPTS_ENABLED TsiiEncoderEvtDeviceD0EntryPostIrqsEnabled;
EVT_WDF_DEVICE_D0_EXIT_PRE_INTERRUPTS_DISABLED TsiiEncoderEvtDeviceD0ExitPreIrqsDisabled;
EVT_WDF_DEVICE_PREPARE_HARDWARE TsiiEncoderEvtDevicePrepareHardware;
EVT_WDF_DEVICE_RELEASE_HARDWARE TsiiEncoderEvtDeviceReleaseHardware;
EVT_WDF_DEVICE_D0_ENTRY TsiiEncoderEvtDeviceD0Entry;
EVT_WDF_DEVICE_D0_EXIT TsiiEncoderEvtDeviceD0Exit;
VOID ReadFirmware(WDFREQUEST request);
VOID WriteFirmware(WDFREQUEST request);
VOID EraseFirmware(WDFREQUEST request);
VOID GetEncoderBoardInfo(WDFREQUEST request);
VOID ConfigAdd(WDFREQUEST request);
VOID ConfigRemove(WDFREQUEST request);
VOID ConfigUpdate(WDFREQUEST request);
VOID ConfigInit(WDFREQUEST request);
VOID ConfigComplete(WDFREQUEST request);
VOID GetHealthInfo(WDFREQUEST request);
VOID ListenForHealthEvents(WDFREQUEST request);
EVT_WDF_IO_QUEUE_IO_CANCELED_ON_QUEUE TsiiEncoderCanceledOnQueue;

}

#endif /* _TSII_ENCODER_WDF_H_ */
