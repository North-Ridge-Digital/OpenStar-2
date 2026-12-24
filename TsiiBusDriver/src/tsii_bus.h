/*
 * tsii_bus.h -- private definitions of TSII_BUS.sys 6.12.0.0 ("TWC TS_II BUS Interface", I2Jr/Cirrus).
 *
 * Original build: c:\src\he\branches\6.12.0\i2jr\pc\src\cirrus_win7_driver\tsii_bus_driver_project\sys\
 * (path quoted by the WdfObjectDereference/ASSERT sites of tsii_wdfrequest.cpp), WDK 7600.16385.1
 * (RtlAssert file name in IoGetCurrentIrpStackLocation, 0x15D00), KMDF 1.9 (WDF_BIND_INFO at 0x21110:
 * version 1.9.7600, 396 functions), checked (DBG) build: PAGED_CODE/ASSERT bodies present, every
 * FORCEINLINE WDF wrapper emitted out of line.
 *
 * Layouts: the three WDF context types are recovered from WDF_OBJECT_CONTEXT_TYPE_INFO records in
 * .data (name string, ContextSize):
 *   0x21190 "DEVICE_EXTENSION"       0x7E0
 *   0x21168 "WDFFILEOBJECT_CONTEXT"  0x8
 *   0x21140 "SIGNAL_CONTEXT"         0x18
 * Field offsets come from the code (the address of a function that uses each field is given);
 * names come from DbgPrint strings where one exists ("gPdx->tsiiDownstreamQAdmin", "ppcFFQ",
 * "dbg_emptyRFQCnt", ...), otherwise they are INFERRED from use.
 */
#pragma once

#include <ntddk.h>
#include <wdf.h>
#include <ntstrsafe.h>
#include <stdio.h>
#include <string.h>

#include "tsii_ioctl.h"
#include "tsii_msg_structures.h"

/* ---------------------------------------------------------------------------------------------
 * Checked-build helpers as they appear in the binary
 * ------------------------------------------------------------------------------------------- */

/* WDK 7600 PAGED_CODE() under DBG: two KeGetCurrentIrql calls, the KdPrint, NT_ASSERT(FALSE)
 * (int 2c, out of line at 0x11E70). Seen in every PAGE-section function (0x24010, 0x24920, ...). */
#define TSII_PAGED_CODE()                                                               \
    {                                                                                   \
        if (KeGetCurrentIrql() > APC_LEVEL) {                                           \
            DbgPrint("EX: Pageable code called at IRQL %d\n", KeGetCurrentIrql());      \
            DbgRaiseAssertionFailure();                                                 \
        }                                                                               \
    }

/*
 * The original's __except filters at 0x1F7D0 / 0x1F820 (FlashRead, TsiiReadBoardInfo,
 * TsiiAllocateUserFrame) return EXCEPTION_EXECUTE_HANDLER only when the exception code equals 1,
 * i.e. they catch no real exception (presumably written as "GetExceptionCode() ==
 * EXCEPTION_EXECUTE_HANDLER"). Kept as is. (0x1F870, FlashWrite, tests STATUS_ACCESS_VIOLATION.)
 */
#define TSII_EXCEPTION_FILTER_CODE_1 (GetExceptionCode() == EXCEPTION_EXECUTE_HANDLER)

/* Original source file name quoted by WdfObjectDereference()/ASSERT() in tsii_wdfrequest.cpp. */
#define TSII_WDFREQUEST_CPP \
    "c:\\src\\he\\branches\\6.12.0\\i2jr\\pc\\src\\cirrus_win7_driver\\tsii_bus_driver_project\\sys\\tsii_wdfrequest.cpp"

/* ---------------------------------------------------------------------------------------------
 * Constants
 * ------------------------------------------------------------------------------------------- */
#define TSII_KERNEL_FRAME_COUNT     8           /* DMA frames in the common buffer (0x24010, 0x12410) */
#define TSII_KERNEL_FRAME_STRIDE    0xC0000     /* distance between DMA frames (786432) */
#define TSII_COMMON_BUFFER_SIZE     0x780000    /* "commonBufferSize = 0x%x" (0x12120) */
#define TSII_COMMON_BUFFER_ALIGN    0x7FFFFF    /* WDF_COMMON_BUFFER_CONFIG alignment, 8 MB (0x12120) */
#define TSII_USER_FRAME_COUNT       30          /* userland frames (0x16330, 0x16590) */
#define TSII_USER_FRAME_ALLOC       0xC0000     /* bytes per userland frame (0x16330) */
#define TSII_PPC_FFQ_CAPACITY       9           /* ppcFFQ ring slots (0x24010) */
#define TSII_UL_QUEUE_CAPACITY      31          /* ulFFQ/ulRFQ ring slots (0x160B0) */

/* PCIe application registers of the TI DM814x endpoint as programmed through BAR0 (0x139B0):
 * inbound address translation windows. INFERRED names from the TI81xx PCIe register map; the
 * offsets/values are the binary's. */
#define TSII_IB_BAR(n)              (0x300 + 0x10 * (n))
#define TSII_IB_START_LO(n)         (0x304 + 0x10 * (n))
#define TSII_IB_START_HI(n)         (0x308 + 0x10 * (n))
#define TSII_IB_OFFSET(n)           (0x30C + 0x10 * (n))
#define TSII_CIRRUS_OCMC_RAM        0x40300000  /* stage-1 window of BAR1 (boot ROM / OCMC RAM) */
#define TSII_CIRRUS_L4_PERIPH       0x48000000  /* final window of BAR1 (L4 peripherals) */
#define TSII_CIRRUS_DDR_UBOOT       0x80800000  /* stage-1 window of BAR2 (u-boot.secondary load address) */
#define TSII_CIRRUS_DDR_MSGQ        0xA0400000  /* final window of BAR2 (shared message area) */
#define TSII_CIRRUS_DDR_BAR4        0xA0000000  /* window of BAR4 */
#define TSII_BOOTFLAG_OFFSET        0x1B7FC     /* ARM ROM PCIe boot flag in BAR1 (OCMC window) */
#define TSII_PCR_TIMER_OFFSET       0x4203C     /* BAR1 (L4 window) offset read as "timer_val" (0x18F40) */
#define TSII_BAR1_BOOTED_MAGIC      0xEA000012u /* BAR1[0] (ARM "b" at the u-boot vector) => already booted (0x13B50) */

/* ---------------------------------------------------------------------------------------------
 * Helper structures inside the device extension
 * ------------------------------------------------------------------------------------------- */

/* Pointer ring used for ppcFFQ, ulFFQ, ulRFQ (0x15D70 init ... 0x16080 reset). */
typedef struct _TSII_FRAME_QUEUE {
    ULONG  ElementSize;     /* +0  (8) */
    ULONG  Capacity;        /* +4 */
    ULONG  WriteIndex;      /* +8 */
    ULONG  ReadIndex;       /* +12 */
    ULONG  Count;           /* +16 */
    PVOID *Entries;         /* +24 */
} TSII_FRAME_QUEUE, *PTSII_FRAME_QUEUE;
C_ASSERT(FIELD_OFFSET(TSII_FRAME_QUEUE, Entries) == 24);
C_ASSERT(sizeof(TSII_FRAME_QUEUE) == 32);

/* "StringBuffer" (health XML accumulator, 0x1BD10 ... 0x1C080). */
typedef struct _TSII_STRING_BUFFER {
    PCHAR Buffer;           /* +0  pool tag 'stbf' */
    PCHAR Temp;             /* +8  pool tag 'tmpb' (allocated, never used) */
    PCHAR Cursor;           /* +16 */
    LONG  Length;           /* +24 */
    LONG  Size;             /* +28 */
    LONG  Threshold;        /* +32 */
} TSII_STRING_BUFFER, *PTSII_STRING_BUFFER;
C_ASSERT(FIELD_OFFSET(TSII_STRING_BUFFER, Threshold) == 32);

/* One userland frame: MDL-backed pages mapped into the caller and into system space (0x16330). */
typedef struct _TSII_USER_FRAME_SLOT {
    PMDL  Mdl;              /* +0 */
    PVOID UserVa;           /* +8  handed out by IOCTL_TSII_BLENDER_GET */
    PVOID KernelVa;         /* +16 TsiiUserFrame as seen by the driver */
} TSII_USER_FRAME_SLOT, *PTSII_USER_FRAME_SLOT;
C_ASSERT(sizeof(TSII_USER_FRAME_SLOT) == 24);

/* ---------------------------------------------------------------------------------------------
 * DEVICE_EXTENSION -- WDF device context, size 0x7E0; also kept in the global gPdx (0x220B0).
 * ------------------------------------------------------------------------------------------- */
typedef struct _DEVICE_EXTENSION {
    WDFDEVICE           Device;                 /* +0     0x24010 */
    BOOLEAN             BoardBooted;            /* +8     0x13B50 "Cirrus board handshake complete" */
    BOOLEAN             BlenderInited;          /* +9     0x13B50 */
    BOOLEAN             RebootNeeded;           /* +10    0x13B50, 0x14980 */
    UCHAR               Reserved0B[13];
    ULONG               InterruptVector;        /* +24    0x24A00 */
    UCHAR               Reserved1C[4];
    KAFFINITY           InterruptAffinity;      /* +32    0x24A00 */
    KIRQL               InterruptIrql;          /* +40    0x24A00 */
    UCHAR               Reserved29[7];
    WDFTIMER            Timer;                  /* +48    message poll timer (0x24010, 0x13B50) */
    PHYSICAL_ADDRESS    Bar0PhysAddr;           /* +56    0x24A00 */
    PUCHAR              Bar0VirtAddr;           /* +64 */
    ULONG               Bar0Length;             /* +72 */
    PHYSICAL_ADDRESS    Bar1PhysAddr;           /* +80 */
    PUCHAR              Bar1VirtAddr;           /* +88 */
    ULONG               Bar1Length;             /* +96 */
    PHYSICAL_ADDRESS    Bar2PhysAddr;           /* +104 */
    PUCHAR              Bar2VirtAddr;           /* +112 */
    ULONG               Bar2Length;             /* +120 */
    PHYSICAL_ADDRESS    Bar4PhysAddr;           /* +128 */
    PUCHAR              Bar4VirtAddr;           /* +136 */
    ULONG               Bar4Length;             /* +144 */
    UCHAR               Reserved94[12];
    PTsiiMsgqAdmin      tsiiUpstreamQAdmin;     /* +160   "US Q Admin" (TO_PC queue, BAR2+24) */
    PUCHAR              tsiiUpstreamQStart;     /* +168 */
    PUCHAR              tsiiUpstreamQEnd;       /* +176 */
    PTsiiMsgqAdmin      tsiiDownstreamQAdmin;   /* +184   "gPdx->tsiiDownstreamQAdmin" (FROM_PC, BAR2+8) */
    PUCHAR              tsiiDownstreamQStart;   /* +192 */
    PUCHAR              tsiiDownstreamQEnd;     /* +200 */
    WDFDMAENABLER       DmaEnabler;             /* +208   0x12120 */
    ULONG               MaximumTransferLength;  /* +216   TSII_FRAME_SIZE */
    UCHAR               ReservedDC[4];
    WDFCOMMONBUFFER     commonBuffer;           /* +224   "freeing gPdx->commonBuffer" */
    PUCHAR              CommonBufferVa;         /* +232   8 MB aligned, 8 kernel frames */
    PHYSICAL_ADDRESS    CommonBufferLa;         /* +240 */
    ULONG               KernelFrameCount;       /* +248   8 */
    UCHAR               ReservedFC[4];
    SIZE_T              commonBufferSize;       /* +256 */
    ULONG               VideoVitc;              /* +264   TSII_VITC as ULONG; never written by this image */
    BOOLEAN             Flag268;                /* +268   set to 1 in DeviceAdd, never read (INFERRED unused) */
    BOOLEAN             BoardReady;             /* +269   DriverInit sent and timer running (0x13B50) */
    UCHAR               Reserved10E[2];
    PUCHAR              SharedMessageBuffer;    /* +272   upstream message copy (0x19350) */
    ULONG               SharedMessageLength;    /* +280 */
    UCHAR               Reserved11C[4];
    WDFSPINLOCK         DpcLock;                /* +288   "dpc spin lock" */
    WDFSPINLOCK         MsgSendLock;            /* +296   "msg send spin lock" */
    ULONG               LastUsStart;            /* +304   last upstream admin snapshot (0x19930) */
    ULONG               LastUsEnd;              /* +308 */
    ULONG               LastUsRead;             /* +312 */
    ULONG               LastUsWrite;            /* +316 */
    PVOID               LastUsTailAddr;         /* +320 */
    TSII_STRING_BUFFER  HealthBuffer;           /* +328 */
    WDFSPINLOCK         HealthLock;             /* +368   "heatlhInfo spin lock" */
    BOOLEAN             Health376;              /* +376   cleared in 0x1B600, otherwise unused */
    UCHAR               Reserved179[7];
    BOOLEAN             StatsOpen;              /* +384   "<stats ...>" element open */
    BOOLEAN             HealthOpen;             /* +385   "<health>" element open */
    BOOLEAN             HealthAvailable;        /* +386 */
    BOOLEAN             Health387;              /* +387   cleared in 0x1B600, otherwise unused */
    UCHAR               Reserved184[4];
    WDFFILEOBJECT       BlenderOwner;           /* +392   cleared on last Blender close, never set */
    BOOLEAN             BlenderOpen;            /* +400 */
    BOOLEAN             BlenderStarted;         /* +401 */
    UCHAR               Reserved192[6];
    HANDLE              BlenderXmitThread;      /* +408 */
    BOOLEAN             BlenderShutdown;        /* +416 */
    UCHAR               Reserved1A1[7];
    KSEMAPHORE          RenderedSemaphore;      /* +424   limit 30 */
    UCHAR               PendingGetCount;        /* +456   GET requests parked on pendingQueue */
    UCHAR               Reserved1C9[7];
    TSII_FRAME_QUEUE    ulFFQ;                  /* +464   free userland frames */
    TSII_FRAME_QUEUE    ulRFQ;                  /* +496   rendered userland frames */
    TSII_USER_FRAME_SLOT UserFrames[TSII_USER_FRAME_COUNT]; /* +528 */
    WDFSPINLOCK         PendingQLock;           /* +1248  "pendingQ spin lock" */
    WDFSPINLOCK         ulFFQLock;              /* +1256 */
    WDFSPINLOCK         ulRFQLock;              /* +1264 */
    WDFSPINLOCK         BlenderLock;            /* +1272 */
    WDFSPINLOCK         BlenderCloseLock;       /* +1280 */
    WDFSPINLOCK         BlenderShutdownLock;    /* +1288 */
    ULONG               BlenderVitc;            /* +1296  render (Viz) time code */
    SHORT               AudioSamplesPattern[5]; /* +1300  1602,1601,1602,1601,1602 */
    SHORT               AudioSamplesIndex;      /* +1310 */
    ULONG               LastFrameTimeMs;        /* +1312 */
    UCHAR               Reserved524[4];
    WDFFILEOBJECT       BoardOwner;             /* +1320  cleared on last Board close, never set */
    BOOLEAN             BoardOpen;              /* +1328 */
    UCHAR               Reserved531[7];
    PUCHAR              FlashBase;              /* +1336  never assigned in this image (NULL) */
    PUCHAR              FlashEnd;               /* +1344  never assigned in this image (NULL) */
    HANDLE              FlashThread;            /* +1352 */
    HANDLE              ConfigThread;           /* +1360 */
    UCHAR               Reserved550[8];
    WDFSPINLOCK         SignalingLock;          /* +1376  "signaling spin lock" (created, unused) */
    ULONG               FlashOperation;         /* +1384  0 read, 1 write, 2 erase, 3 board info */
    ULONG               ConfigOperation;        /* +1388  0..6, see TsiiConfigThread */
    USHORT              BoardOpenCount;         /* +1392 */
    UCHAR               Reserved572[6];
    WDFFILEOBJECT       SwitcherOwner;          /* +1400 */
    BOOLEAN             SwitcherOpen;           /* +1408 */
    UCHAR               Reserved581[7];
    WDFFILEOBJECT       OfflineDecoderOwner;    /* +1416 */
    BOOLEAN             OfflineDecoderOpen;     /* +1424 */
    UCHAR               Reserved591[207];
    TSII_FRAME_QUEUE    ppcFFQ;                 /* +1632  free kernel (DMA) frames */
    WDFSPINLOCK         ppcFFQLock;             /* +1664 */
    BOOLEAN             Flag1672;               /* +1672  cleared in DeviceAdd, never read */
    UCHAR               Reserved689[7];
    KSEMAPHORE          ppcFFQSemaphore;        /* +1680  limit 8 */
    UCHAR               Reserved6B0[72];
    WDFQUEUE            pendingQueue;           /* +1784  parked BLENDER_GET requests */
    WDFQUEUE            signalPendingQueue;     /* +1792  SIGNAL_AT_TIMECODE / SIGNAL_IN_FRAMES */
    WDFQUEUE            healthPendingQueue;     /* +1800  LISTEN_FOR_HEALTH_EVENTS */
    WDFQUEUE            flashQueue;             /* +1808  flash requests for the flash thread */
    WDFQUEUE            configQueue;            /* +1816  CFG_* requests for the config thread */
    WDFQUEUE            decoderQueue;           /* +1824  created, unused */
    UCHAR               Reserved728[20];
    BOOLEAN             BoardControl;           /* +1852  a handle holds Board control access */
    BOOLEAN             BlenderControl;         /* +1853 */
    BOOLEAN             SwitcherControl;        /* +1854 */
    BOOLEAN             OfflineDecoderControl;  /* +1855 */
    ULONG               BoardHandles;           /* +1856 */
    ULONG               BlenderHandles;         /* +1860 */
    ULONG               SwitcherHandles;        /* +1864 */
    ULONG               OfflineDecoderHandles;  /* +1868 */
    ULONG               RoundTripRenderTime;    /* +1872  ms from GET to PUT (0x1AC80) */
    ULONG               IdleTime;               /* +1876  ms from PUT to GET (0x1AC00) */
    ULONG               TimeIncrement;          /* +1880  KeQueryTimeIncrement() */
    UCHAR               Reserved75C[35];
    UCHAR               KernelFrameIndex[8];    /* +1919  0..7, written once, never read */
    UCHAR               ExpectedFrameIndex;     /* +1927  last DMA_RELEASE index (starts at 7) */
    UCHAR               KernelFrameState[8][2]; /* +1928  zeroed in DeviceAdd, never read */
    ULONG               IntsTotal;              /* +1944  "Ints total" (never incremented) */
    ULONG               IntsIgnored;            /* +1948 */
    ULONG               DpcNotQueued;           /* +1952 */
    ULONG               dsMsgCount;             /* +1956  upstream messages processed */
    LONGLONG            PrevPts;                /* +1960 */
    ULONG               PrevHostIndex;          /* +1968 */
    ULONG               dbg_emptyRFQCnt;        /* +1972 */
    ULONG               dbg_emptyFFQCnt;        /* +1976 */
    ULONG               dbg_kFrameNullCnt;      /* +1980 */
    ULONG               dbg_uFrameNullCnt;      /* +1984 */
    ULONG               dbg_failedSendMessageCnt;       /* +1988 */
    ULONG               dbg_renderedSemReinitCnt;       /* +1992 */
    ULONG               dbg_blenderCloseCnt;            /* +1996 */
    ULONG               dbg_unexpectedIndexCnt;         /* +2000 */
    ULONG               dbg_errReadSharedRegisterCnt;   /* +2004 */
    ULONG               dbg_PCtoBoardSMQFullCnt;        /* +2008 */
    ULONG               dbg_PCtoBoardSMQUnexpectedWrap; /* +2012 */
} DEVICE_EXTENSION, *PDEVICE_EXTENSION;

C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BoardBooted) == 8);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, RebootNeeded) == 10);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, InterruptVector) == 24);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, InterruptAffinity) == 32);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, InterruptIrql) == 40);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, Timer) == 48);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, Bar0PhysAddr) == 56);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, Bar1PhysAddr) == 80);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, Bar2PhysAddr) == 104);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, Bar4PhysAddr) == 128);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, Bar4Length) == 144);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, tsiiUpstreamQAdmin) == 160);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, tsiiDownstreamQAdmin) == 184);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, DmaEnabler) == 208);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, MaximumTransferLength) == 216);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, commonBuffer) == 224);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, CommonBufferVa) == 232);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, CommonBufferLa) == 240);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, KernelFrameCount) == 248);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, commonBufferSize) == 256);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, VideoVitc) == 264);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, Flag268) == 268);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BoardReady) == 269);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, SharedMessageBuffer) == 272);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, SharedMessageLength) == 280);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, DpcLock) == 288);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, MsgSendLock) == 296);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, LastUsStart) == 304);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, LastUsTailAddr) == 320);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, HealthBuffer) == 328);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, HealthLock) == 368);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, Health376) == 376);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, StatsOpen) == 384);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, Health387) == 387);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BlenderOwner) == 392);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BlenderOpen) == 400);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BlenderStarted) == 401);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BlenderXmitThread) == 408);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BlenderShutdown) == 416);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, RenderedSemaphore) == 424);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, PendingGetCount) == 456);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, ulFFQ) == 464);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, ulRFQ) == 496);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, UserFrames) == 528);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, PendingQLock) == 1248);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BlenderCloseLock) == 1280);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BlenderShutdownLock) == 1288);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BlenderVitc) == 1296);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, AudioSamplesPattern) == 1300);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, AudioSamplesIndex) == 1310);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, LastFrameTimeMs) == 1312);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BoardOwner) == 1320);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BoardOpen) == 1328);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, FlashBase) == 1336);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, FlashEnd) == 1344);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, FlashThread) == 1352);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, ConfigThread) == 1360);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, SignalingLock) == 1376);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, FlashOperation) == 1384);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, ConfigOperation) == 1388);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BoardOpenCount) == 1392);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, SwitcherOwner) == 1400);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, SwitcherOpen) == 1408);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, OfflineDecoderOwner) == 1416);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, OfflineDecoderOpen) == 1424);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, ppcFFQ) == 1632);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, ppcFFQLock) == 1664);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, Flag1672) == 1672);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, ppcFFQSemaphore) == 1680);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, pendingQueue) == 1784);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, signalPendingQueue) == 1792);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, healthPendingQueue) == 1800);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, flashQueue) == 1808);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, configQueue) == 1816);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, decoderQueue) == 1824);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BoardControl) == 1852);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, OfflineDecoderControl) == 1855);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, BoardHandles) == 1856);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, OfflineDecoderHandles) == 1868);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, RoundTripRenderTime) == 1872);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, TimeIncrement) == 1880);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, KernelFrameIndex) == 1919);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, ExpectedFrameIndex) == 1927);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, KernelFrameState) == 1928);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, IntsTotal) == 1944);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, dsMsgCount) == 1956);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, PrevPts) == 1960);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, PrevHostIndex) == 1968);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, dbg_emptyRFQCnt) == 1972);
C_ASSERT(FIELD_OFFSET(DEVICE_EXTENSION, dbg_PCtoBoardSMQUnexpectedWrap) == 2012);
C_ASSERT(sizeof(DEVICE_EXTENSION) == 0x7E0);

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(DEVICE_EXTENSION, TsiiGetDeviceContext)  /* 0x11F00 */

/* ---------------------------------------------------------------------------------------------
 * WDFFILEOBJECT_CONTEXT (size 8): permissions of one open handle (0x17830, 0x18C00, 0x191A0, 0x15B20)
 * ------------------------------------------------------------------------------------------- */
typedef enum _TSII_PERMISSION {
    TsiiPermissionStatus  = 0,      /* opened without FILE_WRITE_DATA */
    TsiiPermissionControl = 1       /* opened with FILE_WRITE_DATA, exclusive per device */
} TSII_PERMISSION;

typedef enum _TSII_SUBDEVICE {      /* the namespace names under \Device\TS_II_BUS (0x126B0) */
    TsiiSubdeviceBoard          = 0,
    TsiiSubdeviceBlender        = 1,
    TsiiSubdeviceSwitcher       = 2,
    TsiiSubdeviceOfflineDecoder = 3
} TSII_SUBDEVICE;

typedef struct _WDFFILEOBJECT_CONTEXT {
    ULONG Permission;               /* +0 TSII_PERMISSION */
    ULONG Subdevice;                /* +4 TSII_SUBDEVICE */
} WDFFILEOBJECT_CONTEXT, *PWDFFILEOBJECT_CONTEXT;
C_ASSERT(sizeof(WDFFILEOBJECT_CONTEXT) == 8);

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(WDFFILEOBJECT_CONTEXT, TsiiGetFileContext)  /* 0x11ED0 */

/* ---------------------------------------------------------------------------------------------
 * SIGNAL_CONTEXT (size 0x18): attached to SIGNAL_AT_TIMECODE / SIGNAL_IN_FRAMES requests
 * ------------------------------------------------------------------------------------------- */
typedef struct _SIGNAL_CONTEXT {
    ULONG     SignalTime;           /* +0  TSII_VITC as ULONG */
    LONGLONG  EventHandle;          /* +8  sign-extended low 32 bits of the user's event handle */
    UCHAR     TimeSource;           /* +16 VIDEO_TIME_SOURCE / RENDER_TIME_SOURCE */
} SIGNAL_CONTEXT, *PSIGNAL_CONTEXT;
C_ASSERT(FIELD_OFFSET(SIGNAL_CONTEXT, EventHandle) == 8);
C_ASSERT(FIELD_OFFSET(SIGNAL_CONTEXT, TimeSource) == 16);
C_ASSERT(sizeof(SIGNAL_CONTEXT) == 0x18);

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(SIGNAL_CONTEXT, TsiiGetSignalContext)  /* 0x1A070 */

/* ---------------------------------------------------------------------------------------------
 * Globals
 * ------------------------------------------------------------------------------------------- */
extern PDEVICE_EXTENSION gPdx;                  /* 0x220B0 */
extern PWSTR g_szwUbootPrimaryPath;             /* 0x220B8 (registry value UbootPrimary) */

/* ---------------------------------------------------------------------------------------------
 * Prototypes (grouped by source file)
 * ------------------------------------------------------------------------------------------- */
/* driver.c */
DRIVER_INITIALIZE DriverEntry;
EVT_WDF_OBJECT_CONTEXT_CLEANUP TsiiBusEvtDriverContextCleanup;

/* device.c */
EVT_WDF_DRIVER_DEVICE_ADD TsiiBusEvtDeviceAdd;
EVT_WDF_OBJECT_CONTEXT_CLEANUP TsiiBusEvtDeviceContextCleanup;
EVT_WDF_DEVICE_FILTER_RESOURCE_REQUIREMENTS TsiiBusEvtDeviceFilterRemoveResourceRequirements;
EVT_WDF_DEVICE_FILE_CREATE TsiiEvtDeviceFileCreate;
EVT_WDF_FILE_CLOSE TsiiEvtFileClose;
EVT_WDF_FILE_CLEANUP TsiiEvtFileCleanup;
VOID TsiiNop(VOID);

/* hardware.c */
EVT_WDF_DEVICE_PREPARE_HARDWARE TsiiBusEvtDevicePrepareHardware;
EVT_WDF_DEVICE_RELEASE_HARDWARE TsiiBusEvtDeviceReleaseHardware;
EVT_WDF_DEVICE_D0_ENTRY TsiiBusEvtDeviceD0Entry;
EVT_WDF_DEVICE_D0_EXIT TsiiBusEvtDeviceD0Exit;
EVT_WDF_DEVICE_D0_ENTRY_POST_INTERRUPTS_ENABLED TsiiBusEvtDeviceD0EntryPostIrqsEnabled;
EVT_WDF_DEVICE_D0_EXIT_PRE_INTERRUPTS_DISABLED TsiiBusEvtDeviceD0ExitPreIrqsDisabled;
NTSTATUS TsiiInitDma(WDFDEVICE Device);
VOID TsiiPrintPowerState(WDF_POWER_DEVICE_STATE State);

/* Register access: READ_/WRITE_REGISTER_UCHAR/ULONG and KeRaiseIrql/KeLowerIrql are the WDK
 * inlines; the checked build emitted them out of line (0x11DC0 WRITE_REGISTER_UCHAR,
 * 0x11DF0 READ_REGISTER_UCHAR, 0x11E10 KeLowerIrql, 0x11E80 KfRaiseIrql, 0x1A030
 * WRITE_REGISTER_ULONG, 0x1A050 READ_REGISTER_ULONG -- IDA's FLIRT calls the last one
 * FOURCCMap::GetFOURCC). */

/* msgq.c */
BOOLEAN InitSharedMessageBuffer(VOID);
VOID UninitSharedMessageBuffer(VOID);
BOOLEAN TsiiSendSharedMessage(PVOID Message);
BOOLEAN TsiiReadSharedMessages(VOID);
VOID TsiiProcessSharedMessages(VOID);
EVT_WDF_TIMER TsiiEvtTimerFunc;
VOID TsiiSendDriverInitMsg(VOID);
ULONG TsiiReadSharedRegister(volatile ULONG *Register, CHAR Tag);

/* blender.c */
BOOLEAN FrameQueueInit(PTSII_FRAME_QUEUE Queue, USHORT Capacity, USHORT ElementSize);
VOID FrameQueueUninit(PTSII_FRAME_QUEUE Queue);
BOOLEAN FrameQueueIsEmpty(PTSII_FRAME_QUEUE Queue);
VOID FrameQueueReset(PTSII_FRAME_QUEUE Queue);
PVOID FrameQueuePop(PTSII_FRAME_QUEUE Queue);
BOOLEAN FrameQueuePush(PTSII_FRAME_QUEUE Queue, PVOID Entry);
ULONG FrameQueueCount(PTSII_FRAME_QUEUE Queue);
NTSTATUS BlenderInit(VOID);
NTSTATUS BlenderOpen(VOID);
VOID BlenderUninit(VOID);
VOID BlenderClose(BOOLEAN Force);
VOID BlenderStart(WDFREQUEST Request);
VOID BlenderGet(WDFREQUEST Request);
VOID BlenderPut(WDFREQUEST Request);
NTSTATUS AddBlenderPermissions(WDFREQUEST Request, WDFFILEOBJECT FileObject);
VOID RemoveBlenderPermissions(WDFFILEOBJECT FileObject);
ULONG TsiiVitcAddFrames(ULONG Vitc, UCHAR Frames);
ULONG TsiiUpdateIdleTime(VOID);
ULONG TsiiUpdateRoundTripTime(VOID);

/* board.c */
NTSTATUS BoardOpen(VOID);
VOID BoardClose(VOID);
NTSTATUS AddBoardPermissions(WDFREQUEST Request, WDFFILEOBJECT FileObject);
VOID RemoveBoardPermissions(WDFFILEOBJECT FileObject);
NTSTATUS TsiiCheckPermission(WDFREQUEST Request, ULONG Permission);
VOID BoardFlashRead(WDFREQUEST Request);
VOID BoardFlashWrite(WDFREQUEST Request);
VOID BoardFlashErase(WDFREQUEST Request);
VOID BoardGetBoardInfo(WDFREQUEST Request);
VOID BoardQueryPerformance(WDFREQUEST Request);
VOID BoardQueryTimeCode(WDFREQUEST Request);
VOID BoardCancelTimeCode(WDFREQUEST Request);
VOID BoardSignalAtTimeCode(WDFREQUEST Request);
VOID BoardSignalInFrames(WDFREQUEST Request);
VOID BoardSignalPendingTimeCodes(VOID);
LONG TsiiCompareVitc(ULONG Vitc, ULONG Reference);
VOID BoardPcrUpdate(WDFREQUEST Request);
VOID BoardConfigAdd(WDFREQUEST Request);
VOID BoardConfigRemove(WDFREQUEST Request);
VOID BoardConfigUpdate(WDFREQUEST Request);
VOID BoardConfigInit(WDFREQUEST Request);
VOID BoardConfigDone(WDFREQUEST Request);
VOID BoardListenForHealthEvents(WDFREQUEST Request);


/* flash.c */
NTSTATUS TsiiSpawnFlashJob(ULONG Operation);
KSTART_ROUTINE TsiiFlashThread;
BOOLEAN TsiiReadBoardInfo(PCHAR Buffer);

/* config.c */
NTSTATUS TsiiSpawnConfigJob(ULONG Operation);
KSTART_ROUTINE TsiiConfigThread;

/* health.c */
BOOLEAN InitHealth(VOID);
VOID UninitHealth(VOID);
BOOLEAN ProcessHealthMsg(PTsiiKeyValueParams Message);
VOID TsiiGetHealth(WDFREQUEST Request);
VOID HealthReset(BOOLEAN Lock);
VOID HealthClose(VOID);
BOOLEAN StringBufferInit(PTSII_STRING_BUFFER Sb, LONG Size, LONG Threshold);
VOID StringBufferUninit(PTSII_STRING_BUFFER Sb);
LONG StringBufferAppend(PTSII_STRING_BUFFER Sb, const VOID *Data, LONG Length);
PTSII_STRING_BUFFER StringBufferTerminate(PTSII_STRING_BUFFER Sb);
VOID StringBufferReset(PTSII_STRING_BUFFER Sb);
LONG StringBufferCopyOut(PTSII_STRING_BUFFER Sb, PVOID Destination, LONG Length);
LONG StringBufferLength(PTSII_STRING_BUFFER Sb);
LONG StringBufferFree(PTSII_STRING_BUFFER Sb);

/* switcher.c */
NTSTATUS SwitcherOpen(VOID);
VOID SwitcherSwitchSource(WDFREQUEST Request);
VOID SwitcherForceSwitchSource(WDFREQUEST Request);
NTSTATUS AddSwitcherPermissions(WDFREQUEST Request, WDFFILEOBJECT FileObject);
VOID RemoveSwitcherPermissions(WDFFILEOBJECT FileObject);
NTSTATUS OfflineDecoderOpen(VOID);
NTSTATUS AddOfflineDecoderPermissions(WDFREQUEST Request, WDFFILEOBJECT FileObject);
VOID RemoveOfflineDecoderPermissions(WDFFILEOBJECT FileObject);

/* ioctl.c */
EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL TsiiEvtIoDeviceControl;
EVT_WDF_IO_QUEUE_IO_CANCELED_ON_QUEUE TsiiEvtIoCanceledOnQueue;

/* tsii_wdfrequest.c */
NTSTATUS TsiiRetrieveRequest(WDFQUEUE Queue, ULONG IoControlCode, WDFREQUEST *Request);
NTSTATUS TsiiRetrieveTimeCodeRequest(WDFQUEUE Queue, ULONG IoControlCode, WDFREQUEST *Request,
                                     ULONG Vitc, UCHAR TimeSource);
NTSTATUS TsiiRetrieveEventRequest(WDFQUEUE Queue, ULONG IoControlCode, WDFREQUEST *Request,
                                  LONGLONG EventHandle);
