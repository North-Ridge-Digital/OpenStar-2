#ifdef __cplusplus
extern "C" {
#endif

#ifndef __TSII_MSG_STRUCTURE__
#define __TSII_MSG_STRUCTURE__

// ========================
// FRAME/PACKET DEFINITIONS
// ========================
#include "tsii_user_msg_structure.h"

#pragma pack(1)

typedef struct TsiiFrameHeaderStruct
{
	TsiiUserFrameHeader user;	// 68 bytes
	
#if (TSII_PLATFORM & TSIIP_SD)
	UINT32 nuHfkva;             // not used, was: PUCHAR hostFrameKernelVirtualAddress; // Virtual Address
#else
	PUCHAR hostFrameKernelVirtualAddress; // Virtual Address
#endif

	LARGE_INTEGER	hostFrameKernelLogicalAddress; // Logical Address (Quad-High/Low Parts)

	// These fields are used by the board to manage its dma buffers
	UINT32	boardFrameIndex;
	UINT32	boardFrameVirtualAddress;
	UINT32	boardFramePhysicalAddress;

	// Future
	UINT32	videoFormat; // 0 indicates 1080i
	UINT32	audioFormat; // 0 indicates 24bit 5.1 audio

	// Offsets from the start of this buffer to the data areas
	// Each buffer currently needs to be 512 byte aligned
	UINT32	videoOffset;
	UINT32	audioOffset;
	UINT32	dataOffset;

	BYTE	pad3[400];
} TsiiFrameHeader, *PTsiiFrameHeader;

typedef struct TsiiFrameStruct
{
	TsiiFrameHeader	header;
	UCHAR			video[VIDEO_FRAME_SIZE];
	UCHAR			audio[AUDIO_FRAME_SIZE];
	UCHAR			data[DATA_FRAME_SIZE];
} TsiiFrame, *PTsiiFrame;

typedef struct MpegFrameStruct
{
	TsiiFrameHeader	header;
	UCHAR			mpeg[MPEG_FRAME_SIZE];
} MpegFrame, *PMpegFrame;

#define TSII_FRAME_SIZE	sizeof(TsiiFrame)

// =================
// Shared Messaging:
// =================

// ============================
// TSII Shared Message Opcodes:
// ============================
typedef enum
{
	TEST_OPCODE				= 0,
	BOARD_OPCODE			= 1,
	BLENDER_OPCODE			= 2,
	SWITCHER_OPCODE			= 3,
	ONLINE_DECODER_OPCODE	= 4,
	OFFLINE_DECODER_OPCODE	= 5,
	PACKET_OPCODE			= 6,
	FPGA_OPCODE				= 7,
	PPC_OPCODE				= 8,
	DISPATCHER_OPCODE		= 9,
	CONFIG_OPCODE			= 10, // This target is the PPC module
	HEALTH_OPCODE			= 11, // This target is the Wx module
	NIELSEN_OPCODE			= 12, // Nielsen module on the Decoder card
	STATS_OPCODE  			= 13, // Statistics module in the PPC BrdConfigMgr
} TSII_MSG_OPCODES;

// Test Commands:
#define TEST_CMD		0
#define TEST_DMA_CMD	1

// Blender Commands:
#define BLENDER_CONTROL_CMD			0
#define BLENDER_CONFIGURE_CMD		1
#define BLENDER_STATUS_CMD			2
#define BLENDER_QUERY_CMD			3
#define BLENDER_FRAME_FREE_CMD 		4
#define BLENDER_FRAME_SEND_CMD		5
#define BLENDER_FRAME_CREDIT_CMD 	6
#define BLENDER_VITC_CMD			7
#define BLENDER_FLUSH_CMD			8


// Board Commands:
#define BOARD_CONTROL_CMD		0
#define BOARD_CONFIGURE_CMD		1
#define BOARD_STATUS_CMD		2
#define BOARD_QUERY_CMD			3
#define BOARD_RESET_CMD			4
#define BOARD_REFLASH_CMD		5

// 440SPe Commands:
#define PPC_FRAME_FREE_CMD				40
#define PPC_OFL_DECODER_PKT_FREE_CMD	41

// FPGA Commands:
#define FPGA_FRAME_REQ_CMD		50
#define FPGA_FRAME_SEND_CMD		51
#define FPGA_SET_DFLTS_CMD		52

// Switch Commands:
#define SWITCHER_SWITCH_CMD         0
#define SWITCHER_FORCE_SWITCH_CMD   1

// Online Decoder Commands:
#define ONLINE_DECODER_IP_INIT_CMD         0
#define ONLINE_DECODER_IP_SHUTDOWN_CMD     1

// Offline Decoder Commands:
#define OFFLINE_DECODER_MPEG_CREDIT_CMD 0
#define OFFLINE_DECODER_MPEG_SEND_CMD   1

// Packet Commands:
#define PACKET_UPSTR_IP_PKT_CMD	60

// Dispatcher Commands:
#define DISPATCHER_DRIVER_INIT_CMD     0
#define DISPATCHER_DRIVER_SHUTDOWN_CMD 1

// Persistent Config Commands:
// KVP cmd values
#define CFG_ADD_CMD			0	// Add key/value pair that doesn't exist
#define CFG_REMOVE_CMD		1	// Remove key/value pair
#define CFG_UPDATE_CMD		2	// Update value for key that already exists
#define CFG_INIT_CMD		3	// Initialize a key/value pair

// Health module commands
#define HEALTH_ERROR		4	// Health Error KVP
#define HEALTH_STAT			5	// Health Stat KVP
#define REBOOT_REQUEST		6	// Reboot Request KVP
#define BOARD_STATISTICS	7	// Report from PPC,DSP used by the reboot watchdog
#define DSP_STATISTICS		8	// Report from PPC,DSP used by the reboot watchdog

#define HEALTH_STAT_DONE	0	// This is the end of a stats sequence of KVP
#define KVP_CMD				1	// Generic Key/Value pair command (details are inside the cmd.type)

#define CFGRPT_START 		2	// Start reporting health events
#define CFGRPT_STOP  		3	// Stop reporting health events
#define CFG_DONE			4	// This is the end of a sequence of Key/Value pairs
#define CFG_FLASH			5	// This tells the PPC to peform a flashcp from the BARs to the FGPA

#define NIELSEN_SET_CMD		70
// Possible commands in a NIELSEN_SET_CMD message
#define NIELSEN_SET_TIME	0	// This is for the heartbeat to keep Nielsen from drifting
#define NIELSEN_SET_SID		1	// This is the command to set the SID
#define NIELSEN_SET_MODE	2	// This is the command to set the MODE
#define NIELSEN_GET_MODE    3   // This is the command to set the MODE

// ================================
// Tsii Shared Messaging Structures:
// =================================
typedef struct TsiiMsgqAdminStruct
{
	UINT32 start;	// NOTE: This is an offset from the Start of BAR0.
	UINT32 end;		// BAR0 offset just past the end of buffer
	UINT32 next_wr;	// The BAR0 offset to write the next cmd.
	UINT32 next_rd;	// The BAR0 offset to start reading queued cmds.
} TsiiMsgqAdmin, *PTsiiMsgqAdmin;

typedef struct TsiiMsgHeaderStruct
{
	UINT32	signature; // 0x13377331
	UINT16	msgSize;
	BYTE	command;
	BYTE	opcode;
	UINT32	dmaPtr;
	UINT32	dmaSize;
} TsiiMsgHeader, *PTsiiMsgHeader;

typedef struct TsiiFrameCreditMsgStruct
{
	TsiiMsgHeader	header;
	BYTE			credits;
	BYTE			reserved[3];
} TsiiFrameCreditMsg, *PTsiiFrameCreditMsg;

typedef struct TsiiFrameMsgStruct
{
	TsiiMsgHeader	header;
	UCHAR			hostIndex;
	UCHAR			boardIndex;
	BYTE			reserved[2];
} TsiiFrameMsg, *PTsiiFrameMsg;

typedef struct TsiiMpegCreditMsgStruct
{
	TsiiMsgHeader	header;
	BYTE			credits;
	BYTE			reserved[3];
} TsiiMpegCreditMsg, *PTsiiMpegCreditMsg;

typedef struct TsiiVitcMsgStruct
{
	TsiiMsgHeader	header;
	TSII_VITC		vitc;
#ifndef TSII_HOST_DRIVER_1_0_9
    BYTE            simulated;
    BYTE            vizFrame;   // 0-none, 1-normal, 2-repeated
    BYTE            nu[2];
#endif // OS2: tsii_bus 1.0.9 PDB: TsiiVitcMsgStruct is 20 bytes {header, vitc}
} TsiiVitcMsg, *PTsiiVitcMsg;

typedef struct TsiiDriverInitMsgStruct
{
	TsiiMsgHeader	header;
	time_t			currentTime;
	// other configuration can go here...
} TsiiDriverInitMsg, *PTsiiDriverInitMsg;

typedef struct TsiiDriverShutdownMsgStruct
{
	TsiiMsgHeader	header;
} TsiiDriverShutdownMsg, *PTsiiDriverShutdownMsg;

typedef struct TsiiOnlineDecoderIpInitMsgStruct
{
	TsiiMsgHeader	header;
} TsiiOnlineDecoderIpInitMsg, *PTsiiOnlineDecoderIpInitMsg;

typedef struct TsiiOnlineDecoderIpShutdownMsgStruct
{
	TsiiMsgHeader	header;
} TsiiOnlineDecoderIpShutdownMsg, *PTsiiOnlineDecoderIpShutdownMsg;

typedef struct TsiiTransportPktMsgStruct
{
	TsiiMsgHeader	header;
	UINT32			payloadCount;
	BYTE			payload[MAX_TRANSPORT_PAYLOAD];
} TsiiTransportPktMsg, *PTsiiTransportPktMsg;

typedef struct TsiiTimeUpdateMsgStruct
{
	TsiiMsgHeader	header;
	time_t			time;
	BYTE			isDst;
	BYTE			reserved[3];
} TsiiTimeUpdateMsg, *PTsiiTimeUpdateMsg;


typedef struct TsiiDspStatsMsgStruct
{
	TsiiMsgHeader	header;
	UINT32 decNum;
	UINT32 videoFrameCnt;
	UINT32 audioPid;
	UINT32 audioPidCnt;
	UINT32 videoPid;
	UINT32 videoPidCnt;
	UINT32 dataPid;
	UINT32 dataPidCnt;
} TsiiDspStatsMsg, *PTsiiDspStatsMsg;


typedef enum
{
	MSGQ_DOWNSTREAM = 0,
	MSGQ_UPSTREAM   = 1
} TSII_MSGQ_NUM;

#define TSII_NULL_INPUT_SOURCE            0
#define TSII_HDSDI_INPUT_SOURCE           1
#define TSII_ONLINE_DECODER_INPUT_SOURCE  2
#define TSII_OFFLINE_DECODER_FLUSH_SOURCE 4     // Not really a source.  Flush the offline decoder.
#define TSII_DEFAULT_CONFIG_INPUT_SOURCE  255

typedef struct TsiiInputSourceParamsStruct
{
	UINT32	videoPid;
	UINT32	audioPid;
	BYTE	inputSrc;
} TsiiInputSourceParams, *PTsiiInputSourceParams;

typedef struct TsiiSwitcherParamsStruct
{
	TsiiMsgHeader			header;
	TSII_VITC				startTime;
	TSII_VITC				endTime;
	TsiiInputSourceParams	source;
} TsiiSwitcherParams, *PTsiiSwitcherParams;

typedef struct TsiiForceSwitcherParamsStruct
{
	TsiiMsgHeader			header;
	TsiiInputSourceParams	source;
} TsiiForceSwitcherParams, *PTsiiForceSwitcherParams;

typedef struct TsiiFpgaDfltsStruct
{
	TsiiMsgHeader			header;
	TsiiInputSourceParams	source;
} TsiiFpgaDfltsMsg, *PTsiiFpgaDfltsMsg;

#define HEALTH_BUFFER_SIZE 16384
#define MAX_KVP_MSG_SIZE 4096
#define HEALTH_BUFFER_FULL_THRESHOLD (HEALTH_BUFFER_SIZE - MAX_KVP_MSG_SIZE - 1)

#define CONTINUATION_NONE  0
#define CONTINUATION_KEY   1
#define CONTINUATION_VALUE 2

typedef struct TsiiKeyValueStruct
{
	TsiiMsgHeader	header;			// 16 bytes
	BYTE			cmd;			// 1 byte
	BYTE			kLen;			// 1 byte
	BYTE			vLen;			// 1 byte
	BYTE			continuation;	// 1 bytes - // 0 = Single packet, bit:1 = Multi Value packets (over 255 in size), bit:2 = Multi Key packets (over 255 in size)
	BYTE			key[256];		// 256 bytes
	BYTE			value[256];		// 256 bytes
} TsiiKeyValueParams, *PTsiiKeyValueParams;


typedef struct TsiiNielsenCmdStruct
{
	TsiiMsgHeader	header;			// 16 bytes
	UINT32			cmd;
	UINT32			arg1;
	UINT32			arg2;
	UINT32			reserved;
} TsiiNielsenCmd, *PTsiiNielsenCmd;


// =================================
// brd to fpga Messaging Structures:
// =================================

#define MAX_BUF_PIPELINE_SIZE 30
// For now, this is a copy of the fields in the TsiiFrameHeaderStruct
// Later it will just have the raw regs we need to put in the pipeline
typedef struct TsiiFpgaRegsStruct
{
	UCHAR   validResizer;
	UCHAR   validBlender;
	UCHAR   validAudio;
	UCHAR   validData;

	// Offsets from the start of this buffer to the data areas
	// Each buffer currently needs to be 512 byte aligned
	UINT32	videoOffset;
	UINT32	audioOffset;
	UINT32	dataOffset;

	// Amount of valid data contained in the above buffers
	UINT32	vidSize;
	UINT32	audSize;
	UINT32	datSize;

	TSII_VITC	renderedVitc;

	// Values used by resizer
	UINT32	bkgHorizOffset;
	UINT32	bkgVertOffset;
	UINT32	resizerWidth;
	UINT32	resizerHeight;
	UINT32	blenderWidth;
	UINT32	blenderHeight;

	// Per frame values used by the audio blender
	UINT32	audioBlendChan[6];

	// Per frame values used for the switcher
	UCHAR	validSwitcher;
	UCHAR	inputSrc;
	UCHAR	flushOfflineDecoder;

} TsiiFpgaRegs, *PTsiiFpgaRegs;


typedef struct TsiiFpgaFrameMsgStruct
{
	TsiiMsgHeader	header;
	UCHAR           validPpcIndex;
	UINT32          ppcIndex;
	TsiiFpgaRegs	regs;
} TsiiFpgaFrameMsg, *PTsiiFpgaFrameMsg;


#pragma pack()


#endif // __TSII_MSG_STRUCTURE__

#ifdef __cplusplus
}
#endif

