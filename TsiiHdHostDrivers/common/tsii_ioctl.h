#ifndef __TSII_IOCTL_INTERFACE__
#define __TSII_IOCTL_INTERFACE__

#include <time.h>
#include "messages/tsii_user_msg_structure.h"

// ==================================================================================
// NOTE: The IOCTL messaging definitions is this file are split up into two categories.
//
//		1.) Messages between Userland and this driver.
//		2.) Messages between this driver and the thunderstorm card's firmware.
//
// ==================================================================================

// =================================================
// 1.) Userland to Driver IOCTL codes:
// Function codes 0-2047 are reserved for Microsoft, 
// and 2048-4095 are reserved for OEMs and IHVs. 
// The function code can be no larger then 4095. 
// =================================================

// NOTE: If data is being exchanged in both directions, you can use METHOD_OUT_DIRECT!!!

// Test Ioctls:
#define IOCTL_TSII_IRQ_TEST						CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_IN_DIRECT, FILE_READ_ACCESS | FILE_WRITE_ACCESS)
#define IOCTL_TSII_MESSAGING_TEST				CTL_CODE(FILE_DEVICE_UNKNOWN, 0x804, METHOD_IN_DIRECT, FILE_READ_ACCESS | FILE_WRITE_ACCESS)
#define	IOCTL_TSII_DIAG			                CTL_CODE(FILE_DEVICE_UNKNOWN, 0x805, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

// Flashing (Decoder/Encoder) Ioctls:
#define	IOCTL_TSII_FLASH_READ_FIRMWARE			CTL_CODE(FILE_DEVICE_UNKNOWN, 0x900, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_FLASH_WRITE_FIRMWARE			CTL_CODE(FILE_DEVICE_UNKNOWN, 0x910, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_FLASH_ERASE_FIRMWARE			CTL_CODE(FILE_DEVICE_UNKNOWN, 0x911, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

// Generic Tsii (Decoder/Encoder) Board Info Ioctl:
#define	IOCTL_TSII_GET_BOARD_INFO				CTL_CODE(FILE_DEVICE_UNKNOWN, 0x912, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

// Decoder Board Board Ioctls:
#define	IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE		CTL_CODE(FILE_DEVICE_UNKNOWN, 0x913, METHOD_IN_DIRECT,  FILE_ANY_ACCESS)
#define	IOCTL_TSII_BOARD_CANCEL_TIMECODE		CTL_CODE(FILE_DEVICE_UNKNOWN, 0x914, METHOD_IN_DIRECT,  FILE_ANY_ACCESS)
#define	IOCTL_TSII_BOARD_QUERY_TIMECODE			CTL_CODE(FILE_DEVICE_UNKNOWN, 0x915, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_BOARD_SIGNAL_IN_FRAMES		CTL_CODE(FILE_DEVICE_UNKNOWN, 0x916, METHOD_IN_DIRECT,  FILE_ANY_ACCESS)
#define	IOCTL_TSII_BOARD_QUERY_PERFORMANCE		CTL_CODE(FILE_DEVICE_UNKNOWN, 0x917, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_BOARD_UPDATE_TIME			CTL_CODE(FILE_DEVICE_UNKNOWN, 0x918, METHOD_IN_DIRECT,  FILE_ANY_ACCESS)

// Decoder Board Blender Ioctls:
#define	IOCTL_TSII_BLENDER_GET					CTL_CODE(FILE_DEVICE_UNKNOWN, 0x920, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_BLENDER_PUT					CTL_CODE(FILE_DEVICE_UNKNOWN, 0x921, METHOD_IN_DIRECT,  FILE_ANY_ACCESS)
#define	IOCTL_TSII_BLENDER_START				CTL_CODE(FILE_DEVICE_UNKNOWN, 0x922, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

// Decoder Board Decoder Ioctls:
#define	IOCTL_TSII_DECODER_PUT_MPEG_PACKET		CTL_CODE(FILE_DEVICE_UNKNOWN, 0x930, METHOD_IN_DIRECT, FILE_ANY_ACCESS)

// Decoder Board Switcher Ioctls:
#define	IOCTL_TSII_SWITCHER_SWITCH_SOURCE		CTL_CODE(FILE_DEVICE_UNKNOWN, 0x941, METHOD_IN_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_SWITCHER_FORCE_SWITCH_SOURCE	CTL_CODE(FILE_DEVICE_UNKNOWN, 0x942, METHOD_IN_DIRECT, FILE_ANY_ACCESS)

// Persistent Config (Decoder/Encoder) Ioctls:
#define	IOCTL_TSII_CFG_ADD						CTL_CODE(FILE_DEVICE_UNKNOWN, 0x950, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_CFG_REMOVE					CTL_CODE(FILE_DEVICE_UNKNOWN, 0x951, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_CFG_UPDATE					CTL_CODE(FILE_DEVICE_UNKNOWN, 0x952, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_CFG_INIT						CTL_CODE(FILE_DEVICE_UNKNOWN, 0x953, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_CFG_DONE						CTL_CODE(FILE_DEVICE_UNKNOWN, 0x955, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

// Board Health (Decoder/Encoder) Ioctls:
#define	IOCTL_TSII_GET_HEALTH					CTL_CODE(FILE_DEVICE_UNKNOWN, 0x960, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS		CTL_CODE(FILE_DEVICE_UNKNOWN, 0x961, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

#define	IOCTL_TSII_GET_TEST						CTL_CODE(FILE_DEVICE_UNKNOWN, 0x970, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define	IOCTL_TSII_PUT_TEST						CTL_CODE(FILE_DEVICE_UNKNOWN, 0x971, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)


// ====================================================
// 2.) Driver to Thunderstorm IOCTL codes:
//     Ioctl's have the command encoded in the lower word, 
//     and the size of any in or out parameters in the upper 
//     word.  The high 2 bits of the upper word are used 
//     to encode the in/out status of the parameter; for now 
//     we restrict parameters to at most 128 bytes. 
// ==================================================== 
#define IOCPARM_MASK    0x7f            /* parameters must be < 128 bytes */ 
#define IOC_VOID        0x20000000      /* no parameters */ 
#define IOC_OUT         0x40000000      /* copy out parameters */ 
#define IOC_IN          0x80000000      /* copy in parameters */ 
#define IOC_INOUT       (IOC_IN|IOC_OUT) 
#define IOCGROUP(x)     ((x) >> 8) & 0xff)


// =============================================
// Userland/Driver WDFRequest/IRP/IOCTL Structs
// =============================================

// 32-bit app/63-bit driver support 

#ifndef POINTER_32
    #define POINTER_32
#endif

// 32 bit application handle
typedef void * POINTER_32 TWC_HANDLE32;

/*
typedef struct UserSessionParamsStruct
{
	HANDLE handle;
} UserSessionParams, *PUserSessionParams;
*/

typedef struct VideoGetParamsStruct
{
	UCHAR				handle;    // Index into buffer where video info is stored.
	PTsiiUserFrame		uFrame;
} VideoGetParams, *PVideoGetParams;
typedef struct                      // 32-bit app support 
{
	UCHAR				handle;    // Index into buffer where video info is stored.
	TsiiUserFrame       * POINTER_32 uFrame;
} VideoGetParams32;
typedef union
{
    VideoGetParams     x64;
    VideoGetParams32   x32;
} VideoGetParamsXX;

typedef struct InputSourceParamsStruct
{
	UCHAR				input;
	UINT32				videoPid;
	UINT32				audioPid;
} InputSourceParams, *PInputSourceParams;

typedef struct SwitcherParamsStruct
{
	TSII_VITC			startTime;
	TSII_VITC			endTime;
	InputSourceParams	source;
} SwitcherParams, *PSwitcherParams;

#define VIDEO_TIME_SOURCE  0
#define RENDER_TIME_SOURCE 1

typedef struct TimeCodeSignalParamsStruct
{
	HANDLE				handle;
	HANDLE				eventHandle;
	TSII_VITC			signalTime;
	UCHAR				timeSource;
} TimeCodeSignalParams, *PTimeCodeSignalParams;
typedef struct                      // 32-bit app support
{
	TWC_HANDLE32		handle;
	TWC_HANDLE32		eventHandle;
	TSII_VITC			signalTime;
	UCHAR				timeSource;
} TimeCodeSignalParams32;
typedef union
{
    TimeCodeSignalParams    x64;
    TimeCodeSignalParams32  x32;
} TimeCodeSignalParamsXX;

typedef struct FrameSignalParamsStruct
{
	HANDLE handle;
	HANDLE eventHandle;
	UINT32 frames;
	UCHAR  timeSource;
} FrameSignalParams, *PFrameSignalParams;
typedef struct                      // 32-bit app support
{
	TWC_HANDLE32 handle;
	TWC_HANDLE32 eventHandle;
	UINT32 frames;
	UCHAR  timeSource;
} FrameSignalParams32;
typedef union
{
    FrameSignalParams   x64;
    FrameSignalParams32 x32;
} FrameSignalParamsXX;

typedef struct TimeCodeQueryParamsStruct
{
	HANDLE    handle;
	TSII_VITC vizTime;
	TSII_VITC currentTime;
} TimeCodeQueryParams, *PTimeCodeQueryParams;
typedef struct                      // 32-bit app support
{
	TWC_HANDLE32    handle;
	TSII_VITC vizTime;
	TSII_VITC currentTime;
} TimeCodeQueryParams32;
typedef union
{
    TimeCodeQueryParams     x64;
    TimeCodeQueryParams32   x32;
} TimeCodeQueryParamsXX;

typedef struct UpdateTimeParamsStruct
{
	UINT32 time;
	bool isDst;
} UpdateTimeParams, *PUpdateTimeParams;

#define READ_FLASH	0
#define WRITE_FLASH 1
#define ERASE_FLASH 2

#define MAX_FLASH_BUFFER_SIZE 0x01000000

typedef struct FlashFirmwareParamsStruct
{
	UINT32 offset;
	UINT32 length;
} FlashFirmwareParams, *PFlashFirmwareParams;

typedef struct QueryPerformanceParamsStruct
{
	UINT32 roundTripRenderTime;		// Time between get & put
	UINT32 idleTime;				// Time between put & get
	UINT32 timerTickResolution;
	UCHAR  renderedFrameCount;
	UCHAR  freeFrameCount;
	TSII_VITC renderTime;
	TSII_VITC videoTime;
} QueryPerformanceParams, *PQueryPerformanceParams;

typedef struct QueryCreditsParamsStruct
{
	UINT32 freeFrames;
	UINT32 frameCredits;
} QueryCreditsParams, *PQueryCreditsParams;


#define CFG_ADD    0
#define CFG_REMOVE 1
#define CFG_UPDATE 2
#define CFG_INIT   3

typedef struct KeyValueParamsStruct
{
	char key[255];
	char kLen;
	char value[255];
	char vLen;
} KeyValueParams, *PKeyValueParams;

typedef struct PersistentConfigBlockParamsStruct
{
	UINT32 offset;
	UINT32 length;
} PersistentConfigBlockParams, *PPersistentConfigBlockParams;

typedef struct GetHealthParamsStruct
{
	HANDLE				handle;
	HANDLE				eventHandle;
}GetHealthParams, *PGetHealthParams;
typedef struct                      // 32-bit app support
{
	TWC_HANDLE32		handle;
	TWC_HANDLE32		eventHandle;
}GetHealthParams32;
typedef union
{
    GetHealthParams     x64;
    GetHealthParams32   x32;
} GetHealthParamsXX;

typedef struct GetHealthStatusStruct
{
	UINT32 length;
}GetHealthStatusParams, *PGetHealthStatusParams;

#endif