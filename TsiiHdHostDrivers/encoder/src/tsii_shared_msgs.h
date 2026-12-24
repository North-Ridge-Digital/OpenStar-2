/*
 * tsii_shared_msgs.h - shared-memory message queues between the host and the encoder card's
 * PowerPC (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew. Reconstruction; SharedMessageStruct layout from the PDB (36 bytes).
 *
 * The two TsiiMsgqAdmin blocks sit in BAR0 at TSII_MSGQ_START (0x20000): downstream (host->card)
 * at +0, upstream (card->host) at +0x10. Their start/end/next_wr/next_rd are big-endian BAR0
 * offsets; the rings themselves are in BAR0 as well.
 */
#ifndef _TSII_SHARED_MSGS_H_
#define _TSII_SHARED_MSGS_H_

typedef struct SharedMessageStruct
{
    PVOID        sharedMsgTempBuffer;       /* +0  copy of the upstream ring contents (tag 'smqb') */
    ULONG        sharedMsgTempBuffUsed;     /* +4  bytes valid in sharedMsgTempBuffer */
    WDFSPINLOCK  dpcSpinLock;               /* +8  held by TsiiEncoderDpc */
    WDFSPINLOCK  sendSpinLock;              /* +12 held around SendMessage */
    ULONG        lastMsgStart;              /* +16 last upstream admin values (for the error dump) */
    ULONG        lastMsgEnd;                /* +20 */
    ULONG        lastMsgRead;               /* +24 */
    ULONG        lastMsgWrite;              /* +28 */
    PULONG       tailAddress;               /* +32 */
} SharedMessage, *PSharedMessage;
C_ASSERT(sizeof(SharedMessage) == 36);

extern "C" {

BOOLEAN InitSharedMessageBuffer(VOID);
VOID    UninitSharedMessageBuffer(VOID);
BOOLEAN SendMessage(PTsiiMsgHeader msgHdr);
BOOLEAN ReceiveMessage(VOID);
VOID    DispatchMessage(VOID);

}

#endif /* _TSII_SHARED_MSGS_H_ */
