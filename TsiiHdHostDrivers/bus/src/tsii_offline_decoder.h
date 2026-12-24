/*
 * tsii_offline_decoder.h - the \OfflineDecoder sub-device of tsii_bus.sys 1.0.9 (The 3D Crew):
 * MPEG chunks written by user mode (IOCTL_TSII_DECODER_PUT_MPEG_PACKET) are copied into a free
 * host frame and sent as OFFLINE_DECODER_OPCODE/OFFLINE_DECODER_MPEG_SEND_CMD, gated by the
 * card's MPEG credits (mpegCreditSem) and free host frames (freeFrameSem).
 */
#ifndef _TSII_OFFLINE_DECODER_H_
#define _TSII_OFFLINE_DECODER_H_

/* PDB: struct DecoderObjectStruct, 44 bytes (offlineDecoder, onlineDecoder, nullDecoder) */
typedef struct DecoderObjectStruct
{
    HANDLE      pid;
    UCHAR       opened;
    HANDLE      xmitThread;
    UCHAR       xmitThreadStop;
    FrameQueue  ulMpegQueue;
    WDFSPINLOCK ulMpegQueueSpinLock;
} DecoderObject, *PDecoderObject;

extern "C" {
NTSTATUS OfflineDecoderOpen(VOID);
VOID OfflineDecoderPutMpegPacket(WDFREQUEST request);
NTSTATUS SpawnDecoderJob(VOID);
VOID DecoderThreadProc(PVOID pContext);
NTSTATUS RequestOfflineDecoderPermissions(WDFREQUEST request, WDFFILEOBJECT fileObject);
VOID RemoveOfflineDecoderPermissions(WDFFILEOBJECT fileObject);
}

#endif /* _TSII_OFFLINE_DECODER_H_ */
