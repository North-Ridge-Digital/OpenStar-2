#ifdef __cplusplus
extern "C" {
#endif

#ifndef __TSII_MSG_STRUCTURE__
#define __TSII_MSG_STRUCTURE__

#include "inttypes.h"


// ========================
// FRAME/PACKET DEFINITIONS
// ========================
#include "tsii_user_msg_structure.h"


typedef struct TsiiFrameHeaderStruct
{
	TsiiUserFrameHeader user;	// 44 bytes
	
	uint64_t	hostFrameKernelLogicalAddress; // Logical Address (Quad-High/Low Parts)

	// These fields are used by the board to manage its dma buffers
	uint32_t	boardFrameIndex;
	uint64_t	boardFrameVirtualAddress;
	uint64_t	boardFramePhysicalAddress;

	// Future
	uint32_t	videoFormat; // 0 indicates 1080i
	uint32_t	audioFormat; // 0 indicates 24bit 5.1 audio

	// Offsets from the start of this buffer to the data areas
	// Each buffer currently needs to be 512 byte aligned
	uint32_t	videoOffset;
	uint32_t	audioOffset;
	uint32_t	dataOffset;
	uint32_t	sapOffset;

} TsiiFrameHeader, *PTsiiFrameHeader;

// NOTE: Other than the header, the structure is closely tied to TsiiUserFrameStruct elements
typedef struct TsiiFrameStruct
{
	TsiiFrameHeader	header;
	uint8_t		pad1[512 - sizeof(TsiiFrameHeader)];
	uint8_t		video[VIDEO_FRAME_SIZE];
	uint8_t		audio[AUDIO_FRAME_SIZE];
	uint8_t		data[DATA_FRAME_SIZE];
	uint8_t		sap[SAP_AUDIO_FRAME_SIZE]; // mono SAP duplicated in L&R

	// The ARM DMA needs to xfer 16k size chunks so pad out if needed
	uint8_t		pad2[ 0x3fff & (0x4000 - ((512 + VIDEO_FRAME_SIZE + AUDIO_FRAME_SIZE + DATA_FRAME_SIZE + SAP_AUDIO_FRAME_SIZE) & 0x3fff)) ];
} TsiiFrame, *PTsiiFrame;



#define TSII_FRAME_SIZE	sizeof(TsiiFrame)






// =================
// Shared Messaging:
// =================

// ============================
// TSII Shared Message Opcodes:
// ============================
typedef enum
{
	// Either direction
	ROLLOVER_OPCODE		= 0x0, // Rollover
	TEST_OPCODE			= 0x1, // NOP message

	// From PC to Embedded
	FRAME_OPCODE		= 0x10, // Output composite video, audio, CC
	PCR_OPCODE			= 0x11, // PCR arrival

	// From Embedded to PC
	STATS_OPCODE		= 0x20, // Stats KVP
	DMA_RELEASE_OPCODE	= 0x21, // Release a DMA buffer
} TSII_MSG_OPCODES;

// ================================
// Tsii Shared Messaging Structures:
// =================================
typedef struct TsiiMsgqAdminStruct
{
	uint32_t start;	// NOTE: This is an offset from the Start of BAR.
	uint32_t end;		// BAR offset just past the end of buffer
	uint32_t next_wr;	// The BAR offset to write the next cmd.
	uint32_t next_rd;	// The BAR offset to start reading queued cmds.
} TsiiMsgqAdmin, *PTsiiMsgqAdmin;

typedef enum
{
	MSGQ_FROM_PC	= 0,
	MSGQ_TO_PC		= 1
} TSII_MSGQ_NUM;

typedef struct TsiiMsgqStruct
{
	uint32_t			embedded_sync; // Switch between 0 and 1 until PC syncs
	uint32_t			pc_sync; // Embedded sets to 0, PC sets to 1
	TsiiMsgqAdmin	queues[2];
} TsiiMsgq, *PTsiiMsgq;

#define MSG_SIGNATURE 0x13377331
typedef struct TsiiMsgHeaderStruct
{
	uint32_t	signature; // 0x13377331
	uint16_t	msgSize;
	uint8_t	command;
	uint8_t	opcode;
	uint64_t	dmaPtr;
	uint32_t	dmaSize;
} TsiiMsgHeader, *PTsiiMsgHeader;

typedef struct TsiiFillerMsgStruct
{
	TsiiMsgHeader	header;
} TsiiFillerMsg, *PTsiiFillerMsg;

typedef struct TsiiFrameMsgStruct
{
	TsiiMsgHeader	header;
	uint8_t			hostIndex;
	uint8_t			boardIndex;
	uint8_t			reserved[2];
} TsiiFrameMsg, *PTsiiFrameMsg;

typedef struct TsiiDriverInitMsgStruct
{
	TsiiMsgHeader	header;
	time_t			currentTime;
	// other configuration can go here...
} TsiiDriverInitMsg, *PTsiiDriverInitMsg;

typedef struct TsiiPcrMsgStruct
{
	TsiiMsgHeader	header;
	uint32_t		timer_val;
	uint64_t		pcr;
} TsiiPcrMsg, *PTsiiPcrMsg;

typedef struct TsiiKeyValueStruct
{
	TsiiMsgHeader	header;			// 16 bytes
	uint8_t			kLen;			// 1 byte
	uint8_t			vLen;			// 1 byte
	uint8_t			key[256];		// 256 bytes
	uint8_t			value[256];		// 256 bytes
} TsiiKeyValueParams, *PTsiiKeyValueParams;


#endif // __TSII_MSG_STRUCTURE__

#ifdef __cplusplus
}
#endif

