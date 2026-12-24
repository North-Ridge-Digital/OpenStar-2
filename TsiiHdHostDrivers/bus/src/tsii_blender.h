/*
 * tsii_blender.h - the blender (graphics overlay) path of tsii_bus.sys 1.0.9 (The 3D Crew).
 *
 * The renderer (Viz) opens \\.\TS_II_BUS\Blender, gets one of MAX_FRAME_HANDLES (30) 8 MB frames
 * mapped into its process (IOCTL_TSII_BLENDER_GET), renders into it and hands it back
 * (IOCTL_TSII_BLENDER_PUT). The transmit thread copies rendered frames into the PPC's host frames
 * in the DMA common buffer and sends BLENDER_OPCODE/BLENDER_FRAME_SEND_CMD, gated by three
 * semaphores: frame credits from the card, free host frames, rendered frames.
 */
#ifndef _TSII_BLENDER_H_
#define _TSII_BLENDER_H_

/* PDB: enum BlenderStatus */
typedef enum BlenderStatus
{
    BLENDER_SUCCESS         = 0,
    BLENDER_THREAD_ERROR    = -1,
    BLENDER_INIT_ERROR      = -2,
} BlenderStatus;

/* PDB: enum XmitThreadState */
typedef enum XmitThreadState
{
    Initial     = 0,
    Started     = 1,
    Stopping    = 2,
    Stopped     = 3,
} XmitThreadState;

/* PDB: struct BlenderObjectStruct, 488 bytes */
typedef struct BlenderObjectStruct
{
    HANDLE          pid;
    UCHAR           opened;
    UCHAR           started;
    HANDLE          xmitThread;
    XmitThreadState xmitThreadState;
    KSEMAPHORE      renderedSem;
    UCHAR           frameRequests;
    FrameQueue      ulFreeFrameQueue;
    FrameQueue      ulRenderedFrameQueue;
    TsiiFrameHandle frameHandleTable[MAX_FRAME_HANDLES];
    WDFSPINLOCK     ulFFQSpinLock;
    WDFSPINLOCK     ulRFQSpinLock;
    WDFSPINLOCK     blenderSpinLock;
    WDFSPINLOCK     blenderCloseSpinLock;
    WDFSPINLOCK     blenderShutdownSpinLock;
    TSII_VITC       renderedVitc;
    short           sampleSizeSeq[5];
    short           sampleSizeSeqIdx;
    ULONG           tickStamp;
} BlenderObject, *PBlenderObject;

extern "C" {
NTSTATUS BlenderInit(VOID);
NTSTATUS BlenderOpen(VOID);
NTSTATUS InitUserlandBuffers(VOID);
VOID BlenderUninit(VOID);
VOID BlenderClose(bool shutdown);
VOID BlenderStart(WDFREQUEST request);
UCHAR BlenderXmitThreadInit(VOID);
VOID BlenderXmitThreadProc(PVOID context);
VOID BlenderHandleGetFrameRequest(WDFREQUEST request);
VOID BlenderGetFrame(WDFREQUEST request);
VOID BlenderFreeFramePending(VOID);
VOID BlenderPutTsiiFrame(WDFREQUEST request);
UCHAR BlenderSendRenderedFrame(VOID);
VOID BlenderSendRedFrame(VOID);
TSII_VITC BlenderCalcLatestVitc(VOID);
UINT32 BlenderCalcAudioSize(VOID);
bool CompareVitc(PTSII_VITC vitc1, PTSII_VITC vitc2);
TSII_VITC UpdateVitcByOffset(TSII_VITC currVitc, UCHAR frames);
UINT32 CalcVitcDifference(TSII_VITC vitc1, TSII_VITC vitc2);
NTSTATUS RequestBlenderPermissions(WDFREQUEST request, WDFFILEOBJECT fileObject);
VOID RemoveBlenderPermissions(WDFFILEOBJECT fileObject);
}

#endif /* _TSII_BLENDER_H_ */
