/*
 * tsii_shared_msgs.h - host <-> card message rings of tsii_bus.sys 1.0.9 (The 3D Crew).
 *
 * Two rings live in the card's BAR0 shared memory, each described by a big-endian TsiiMsgqAdmin
 * {start, end, next_wr, next_rd} (BAR0 offsets): downstream (host -> PPC) at BAR0+0x20000
 * (TSII_MSGQ_START) and upstream (PPC -> host) at BAR0+0x20010. Messages are TsiiMsgHeader
 * framed (signature 0x13377331, msgSize big-endian). The host writes a message with SendMessage
 * (under messaging.sendSpinLock) and, for some, rings the PPC's doorbell (RingPpcDoorbell,
 * I2O_HOST_OBDB bit 30). The PPC rings the host's inbound doorbell; TsiiIsr acknowledges it and
 * TsiiDpc drains the upstream ring (ReceiveMessage) and dispatches by opcode (DispatchMessage).
 */
#ifndef _TSII_SHARED_MSGS_H_
#define _TSII_SHARED_MSGS_H_

#define SHARED_MSG_POOL_TAG     'bqms'      /* 0x62716D73, "smqb" */
#define TS_PACKET_SIZE          188
#define TS_SYNC_BYTE            0x47
#define IP_FRAME_BUFFER_SIZE    1514        /* one Ethernet frame: 14 header + 1500 */

/* PDB: struct SharedMessageStruct, 36 bytes */
typedef struct SharedMessageStruct
{
    PVOID       sharedMsgTempBuffer;
    ULONG       sharedMsgTempBuffUsed;
    WDFSPINLOCK dpcSpinLock;
    WDFSPINLOCK sendSpinLock;
    ULONG       lastMsgStart;
    ULONG       lastMsgEnd;
    ULONG       lastMsgRead;
    ULONG       lastMsgWrite;
    PULONG      tailAddress;
} SharedMessage, *PSharedMessage;

extern "C" {
UCHAR InitSharedMessageBuffer(VOID);
VOID UninitSharedMessageBuffer(VOID);
UCHAR SendMessage(PTsiiMsgHeader msgHdr);
UCHAR ReceiveMessage(VOID);
VOID DispatchMessage(VOID);
UCHAR ProcessBoardMsg(PTsiiMsgHeader msg);
bool ProcessBlenderMsg(PTsiiFrameCreditMsg msg);
UCHAR ProcessSwitchMsg(PTsiiMsgHeader msg);
UCHAR ProcessOnlineDecoderMsg(PTsiiMsgHeader msg);
UCHAR ProcessOfflineDecoderMsg(PTsiiMsgHeader msg);
UCHAR ProcessPacketMsg(PTsiiTransportPktMsg msg);
}

/* C++ linkage in the original */
ULONG ReadSharedRegister(PULONG reg, char c);
char GetTransportHdrByteSync(int v);
char GetTransportHdrErrorIndicator(int v);
char GetTransportHdrPayloadUnitStart(int v);
short GetTransportHdrPID(int v);
char GetTransportAdaptationField(int v);
char GetTransportContinuityCounter(int v);
UCHAR ExtractTransportHeader(PUCHAR *currPktPtr, PUCHAR cc);
VOID ExtractEthernetHeader(PUCHAR *currPktPtr, PUCHAR *pIpPayload);
USHORT ExtractIpPacketLen(PUCHAR *currPktPtr, PUCHAR *pIpPayload, UINT32 *uniqueId);

#endif /* _TSII_SHARED_MSGS_H_ */
