/*
 * tsii_board.h - the \Board sub-device of tsii_bus.sys 1.0.9 (The 3D Crew): firmware flash,
 * board info, persistent config and health (through the board object), time code queries and
 * signals (KEVENT-style requests parked on signalPendingQueue until the video or render VITC
 * reaches the requested time), performance counters and the Nielsen time update.
 */
#ifndef _TSII_BOARD_H_
#define _TSII_BOARD_H_

/* PDB: struct BoardObjectStruct, 44 bytes */
typedef struct BoardObjectStruct
{
    HANDLE      pid;
    UCHAR       opened;
    PUSHORT     flashBaseAddress;
    PUSHORT     flashEndAddress;
    HANDLE      flashThread;
    HANDLE      configThread;
    HANDLE      decoderThread;
    WDFSPINLOCK signalingSpinLock;
    FlashOps    currOp;
    ConfigOps   currConfigOp;
    USHORT      openRefCount;
} BoardObject, *PBoardObject;

extern "C" {
NTSTATUS BoardOpen(VOID);
VOID BoardClose(VOID);
VOID ReadFirmware(WDFREQUEST request);
VOID WriteFirmware(WDFREQUEST request);
VOID EraseFirmware(WDFREQUEST request);
VOID QueryPerformance(WDFREQUEST request);
VOID QueryTimeCode(WDFREQUEST request);
VOID CancelTimeCode(WDFREQUEST request);
VOID SignalAtTimeCode(WDFREQUEST request);
VOID SignalInFrames(WDFREQUEST request);
VOID CheckVideoTimeCodeSignal(VOID);
VOID CheckRenderTimeCodeSignal(VOID);
VOID UpdateTime(WDFREQUEST request);
NTSTATUS RequestBoardPermissions(WDFREQUEST request, WDFFILEOBJECT fileObject);
VOID RemoveBoardPermissions(WDFFILEOBJECT fileObject);
VOID GetBoardInfo(WDFREQUEST request);
int CompareTimeCodes(TSII_VITC tCheck, TSII_VITC tRef);
}

#endif /* _TSII_BOARD_H_ */
