#ifdef __cplusplus
extern "C" {
#endif

#ifndef __TSII_USER_MSG_STRUCTURE__
#define __TSII_USER_MSG_STRUCTURE__

#include "inttypes.h"

#define VIDEO_FRAME_W	720
#define VIDEO_FRAME_H	480
#define VIDEO_FRAME_D	2

// 720x480x2 Luma + Chroma (YCrYCb) 422 format
#define VIDEO_FRAME_SIZE            (VIDEO_FRAME_W * VIDEO_FRAME_H * VIDEO_FRAME_D)

#define AUDIO_CHANNEL_COUNT         2  // Stereo for I2SD?
#define SAP_AUDIO_CHANNEL_COUNT     AUDIO_CHANNEL_COUNT	// 2 channel, but it's really mono duplicated in L&R
#define AUDIO_CHANNEL_SIZE          4  // 32 bits/sample

// NOTE2: We need to be wary of dropframes effect on this 48Khz audio sample rate. 48000/29.97 != 1600
#define AUDIO_SAMPLES_MAX_PER_FRAME 1602
#define AUDIO_FRAME_SIZE	(AUDIO_SAMPLES_MAX_PER_FRAME * AUDIO_CHANNEL_COUNT * AUDIO_CHANNEL_SIZE)
#define SAP_AUDIO_FRAME_SIZE (AUDIO_SAMPLES_MAX_PER_FRAME * SAP_AUDIO_CHANNEL_COUNT * AUDIO_CHANNEL_SIZE)
#define DATA_FRAME_SIZE		1024

#define TOTAL_FRAME_PAYLOAD_SIZE (VIDEO_FRAME_SIZE + AUDIO_FRAME_SIZE + DATA_FRAME_SIZE + SAP_AUDIO_FRAME_SIZE)

// ========================
// Framing Data Structures:
// ======================== 
typedef struct TSII_VITC_STRUCT
{
	uint8_t         hour;
	uint8_t         minute;
	uint8_t         second;
	uint8_t         frame;
} TSII_VITC, *PTSII_VITC;

// Closed caption data
typedef struct
{
    unsigned char       isValid;    // Nonzero if data is good
    unsigned char       nu1;        // Align
    unsigned char       ccData[2];  // CC data bytes
}   TsiiUserFrameCc;

// GPI (output relays)
typedef struct
{
    unsigned char       isValid;    // Nonzero if data is good
    unsigned char       gpiBits;    // GPI data bits (initially only LSB)
    unsigned char       nu1[2];     // Align
}   TsiiUserFrameGpi;
 
// Header
typedef struct TsiiUserFrameHeaderStruct
{
	uint32_t	        hostIndex;
    uint32_t            nu1;        // Align to 8 byte boundary
    int64_t             pts27;      // Presentation timestamp in 27 MHz (non-wrapping)
    TsiiUserFrameCc     cc;         // Closed captioning data
    TsiiUserFrameGpi    gpi;        // GPI
	TSII_VITC	        vitc;       // 4 bytes

    // Amount of valid data contained in the buffers
	uint32_t	        videoSize;  // Bytes
	uint32_t	        audioSize;  // Samples (1601 or 1602)
	uint32_t	        dataSize;   // Bytes
	uint32_t	        sapSize;    // Samples (1601 or 1602) - Is this really needed or can/should we use audioSize? -Todd

} TsiiUserFrameHeader, *PTsiiUserFrameHeader;

// NOTE: Other than the header, the structure is closely tied to TsiiFrameStruct elements
typedef struct TsiiUserFrameStruct
{
	TsiiUserFrameHeader	header;
	uint8_t			pad1[512 - sizeof(TsiiUserFrameHeader)];					// This has to match the TsiiFrame!!!
	uint8_t			video[VIDEO_FRAME_SIZE];
	uint8_t			audio[AUDIO_FRAME_SIZE];
	uint8_t			data[DATA_FRAME_SIZE];
	uint8_t			sap[SAP_AUDIO_FRAME_SIZE]; // mono SAP duplicated in L&R

	// The ARM DMA needs to xfer 16k size chunks so pad out if needed
	uint8_t		pad2[ 0x3fff & (0x4000 - ((512 + VIDEO_FRAME_SIZE + AUDIO_FRAME_SIZE + DATA_FRAME_SIZE + SAP_AUDIO_FRAME_SIZE) & 0x3fff)) ];
} TsiiUserFrame, *PTsiiUserFrame;


#endif // __TSII_USER_MSG_STRUCTURE__

#ifdef __cplusplus
}
#endif

