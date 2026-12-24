#ifdef __cplusplus
extern "C" {
#endif

#ifndef __TSII_USER_MSG_STRUCTURE__
#define __TSII_USER_MSG_STRUCTURE__

// ========================
// Expand TSII_PLATFORM=TSIIP_HDDEC...
// ========================
#define TSIIP_DEC       0x0001      // Decoder
#define TSIIP_ENC		0x0002      // Encoder
#define TSIIP_HD		0x0004      // HD
#define TSIIP_SD		0x0008      // SD
#define TSIIP_WIN64	    0x0010      // 64 bit windows

#define TSIIP_HDDEC	(TSIIP_DEC | TSIIP_HD)	
#define TSIIP_HDENC	(TSIIP_ENC | TSIIP_HD)	
#define TSIIP_SDDEC	(TSIIP_DEC | TSIIP_SD)	

// Default to HD Decoder
#ifndef TSII_PLATFORM
#define TSII_PLATFORM TSIIP_HDDEC
#endif

// ========================
// FRAME/PACKET DEFINITIONS
// ========================

#if (TSII_PLATFORM & TSIIP_SD)

#define VIDEO_FRAME_W	720
#define VIDEO_FRAME_H	486
#define VIDEO_FRAME_D	4
#define VIDEO_FRAME_SIZE            (VIDEO_FRAME_W * VIDEO_FRAME_H * VIDEO_FRAME_D)

// TODO: TODD VERIFY if we want to pass 2 or 6 channels for the SD card
#define AUDIO_CHANNEL_COUNT         6  // Stereo for I2SD? For now keep 6 chan
#define AUDIO_CHANNEL_SIZE          4  // 32 bits/sample
#define AUDIO_CHANNEL_ALPHA_COUNT   6
#define AUDIO_CHANNEL_ALPHA_SIZE    1

// NOTE2: We need to be wary of dropframes effect on this 48Khz audio sample rate. 48000/29.97 != 1600
#define AUDIO_SAMPLES_MAX_PER_FRAME 1602
#define AUDIO_FRAME_SIZE	(AUDIO_SAMPLES_MAX_PER_FRAME * AUDIO_CHANNEL_COUNT * AUDIO_CHANNEL_SIZE)
#define DATA_FRAME_SIZE		32768
#define PACKET_SIZE			1920 // TODO: VERIFY TODD is this used?

#define MPEG_FRAME_SIZE		0x1FFE00	// 2MB - 512 bytes (header)

#else /* (TSII_PLATFORM & TSIIP_HD) */

// One 1080 frame (RGBA) is 92 K shy of 8 MB.
#define VIDEO_FRAME_W	1920
#define VIDEO_FRAME_H	1080
#define VIDEO_FRAME_D	4
#define VIDEO_FRAME_SIZE            (VIDEO_FRAME_W * VIDEO_FRAME_H * VIDEO_FRAME_D)

#define AUDIO_CHANNEL_COUNT         6  // 5.1 = 5 speakers + base
#define AUDIO_CHANNEL_SIZE          4  // 32 bits/sample
#define AUDIO_CHANNEL_ALPHA_COUNT   6
#define AUDIO_CHANNEL_ALPHA_SIZE    1

// NOTE2: We need to be wary of dropframes effect on this 48Khz audio sample rate. 48000/29.97 != 1600
#define AUDIO_SAMPLES_MAX_PER_FRAME 1602
#define AUDIO_FRAME_SIZE	(AUDIO_SAMPLES_MAX_PER_FRAME * AUDIO_CHANNEL_COUNT * AUDIO_CHANNEL_SIZE)
#define DATA_FRAME_SIZE		32768
#define PACKET_SIZE			1920

#define MPEG_FRAME_SIZE		0x7FFE00	// 8MB - 512 bytes (header)

#endif /* TSII_PLATFORM & TSIIP_HD */

// TODO: Create a shared include between decoder tree and ppc for this define
#define MAX_TRANSPORT_PAYLOAD (2*7*188) // Must be >= TWCHOSTDATALEN in ../../decoder/common/TWCStdDef.h

#define TOTAL_FRAME_PAYLOAD_SIZE (VIDEO_FRAME_SIZE + AUDIO_FRAME_SIZE + DATA_FRAME_SIZE)

#pragma pack(1)

// ========================
// Framing Data Structures:
// ======================== 
typedef struct TSII_VITC_STRUCT
{
	BYTE hour;
	BYTE minute;
	BYTE second;
	BYTE frame;
} TSII_VITC, *PTSII_VITC;

typedef struct TsiiUserFrameHeaderStruct
{
	UCHAR	hostIndex;
	BYTE	pad1[3];

#if (TSII_PLATFORM & TSIIP_SD)
	UINT32  nuFuva;    // not used, was: PUCHAR  frameUserVirtualAddress; //32bits
#else
	PUCHAR  frameUserVirtualAddress; //32bits
#endif

	TSII_VITC	vitc; // 4 bytes

    // Amount of valid data contained in the above buffers
	UINT32	videoSize;
	UINT32	audioSize;
	UINT32	dataSize;
	UINT32  mpegSize; 

	// Values used by resizer
	UINT32	bkgHorizOffset;
	UINT32	bkgVertOffset;
	UINT32	bkgWidth;
	UINT32	bkgHeight;

	// Per frame values used by the audio blender
	UINT32	audioBlendChan0;
	UINT32	audioBlendChan1;
	UINT32	audioBlendChan2;
	UINT32	audioBlendChan3;
	UINT32	audioBlendChan4;
	UINT32	audioBlendChan5;
} TsiiUserFrameHeader, *PTsiiUserFrameHeader;

typedef struct TsiiUserFrameStruct
{
	TsiiUserFrameHeader	header;
	BYTE			pad[512 - sizeof(TsiiUserFrameHeader)];					// This has to match the TsiiFrame!!!
	UCHAR			video[VIDEO_FRAME_SIZE];
	UCHAR			audio[AUDIO_FRAME_SIZE];
	UCHAR			data[DATA_FRAME_SIZE];
} TsiiUserFrame, *PTsiiUserFrame;


#pragma pack()


#endif // __TSII_USER_MSG_STRUCTURE__

#ifdef __cplusplus
}
#endif

