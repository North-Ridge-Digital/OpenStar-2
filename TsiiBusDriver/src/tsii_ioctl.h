/*
 * tsii_ioctl.h -- user <-> TS_II_BUS driver interface (I2Jr / Cirrus generation).
 *
 * Source of the definitions: the shipped original header
 *   i2jr\pc\src\common\tsii_ioctl.h
 *   (captured copy: G:\i2cards\intellistar2hd\Program Files\TWC\tsiiDecoderAPI\LibTsii\i2jr\pc\src\common\tsii_ioctl.h)
 * Names, codes, structures and field names below are that header's. Each code is checked against
 * the immediates of the driver (dispatch switch at 0x12BF0 TsiiEvtIoDeviceControl and the
 * IoControlCode filters passed to the queue-search helpers of tsii_wdfrequest.c); C_ASSERTs pin
 * the numeric values and the field offsets the handlers use (64-bit and WOW64 layouts).
 * Items the driver adds beyond the header are marked INFERRED.
 */
#pragma once

#include "tsii_user_msg_structure.h"

/* ---- 1.) Userland to Driver IOCTL codes -------------------------------------------------- */
/* Test Ioctls: */
#define IOCTL_TSII_IRQ_TEST                     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_IN_DIRECT, FILE_READ_ACCESS | FILE_WRITE_ACCESS)
#define IOCTL_TSII_MESSAGING_TEST               CTL_CODE(FILE_DEVICE_UNKNOWN, 0x804, METHOD_IN_DIRECT, FILE_READ_ACCESS | FILE_WRITE_ACCESS)
#define IOCTL_TSII_DIAG                         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x805, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

/* Flashing (Decoder/Encoder) Ioctls: */
#define IOCTL_TSII_FLASH_READ_FIRMWARE          CTL_CODE(FILE_DEVICE_UNKNOWN, 0x900, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_FLASH_WRITE_FIRMWARE         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x910, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_FLASH_ERASE_FIRMWARE         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x911, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

/* Generic Tsii (Decoder/Encoder) Board Info Ioctl: */
#define IOCTL_TSII_GET_BOARD_INFO               CTL_CODE(FILE_DEVICE_UNKNOWN, 0x912, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

/* Decoder Board Board Ioctls: */
#define IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x913, METHOD_IN_DIRECT,  FILE_ANY_ACCESS)
#define IOCTL_TSII_BOARD_CANCEL_TIMECODE        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x914, METHOD_IN_DIRECT,  FILE_ANY_ACCESS)
#define IOCTL_TSII_BOARD_QUERY_TIMECODE         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x915, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_BOARD_SIGNAL_IN_FRAMES       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x916, METHOD_IN_DIRECT,  FILE_ANY_ACCESS)
#define IOCTL_TSII_BOARD_QUERY_PERFORMANCE      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x917, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_BOARD_UPDATE_TIME            CTL_CODE(FILE_DEVICE_UNKNOWN, 0x918, METHOD_IN_DIRECT,  FILE_ANY_ACCESS)
#define IOCTL_TSII_BOARD_PCR_UPDATE             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x919, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

/* Decoder Board Blender Ioctls: */
#define IOCTL_TSII_BLENDER_GET                  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x920, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_BLENDER_PUT                  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x921, METHOD_IN_DIRECT,  FILE_ANY_ACCESS)
#define IOCTL_TSII_BLENDER_START                CTL_CODE(FILE_DEVICE_UNKNOWN, 0x922, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

/* Decoder Board Decoder Ioctls: */
#define IOCTL_TSII_DECODER_PUT_MPEG_PACKET      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x930, METHOD_IN_DIRECT, FILE_ANY_ACCESS)

/* Decoder Board Switcher Ioctls: */
#define IOCTL_TSII_SWITCHER_SWITCH_SOURCE       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x941, METHOD_IN_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_SWITCHER_FORCE_SWITCH_SOURCE CTL_CODE(FILE_DEVICE_UNKNOWN, 0x942, METHOD_IN_DIRECT, FILE_ANY_ACCESS)

/* Persistent Config (Decoder/Encoder) Ioctls: */
#define IOCTL_TSII_CFG_ADD                      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x950, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_CFG_REMOVE                   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x951, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_CFG_UPDATE                   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x952, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_CFG_INIT                     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x953, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_CFG_DONE                     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x955, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

/* Board Health (Decoder/Encoder) Ioctls: */
#define IOCTL_TSII_GET_HEALTH                   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x960, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x961, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

#define IOCTL_TSII_GET_TEST                     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x970, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)
#define IOCTL_TSII_PUT_TEST                     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x971, METHOD_OUT_DIRECT, FILE_ANY_ACCESS)

C_ASSERT(IOCTL_TSII_IRQ_TEST == 0x22E009);
C_ASSERT(IOCTL_TSII_MESSAGING_TEST == 0x22E011);
C_ASSERT(IOCTL_TSII_DIAG == 0x222016);
C_ASSERT(IOCTL_TSII_FLASH_READ_FIRMWARE == 0x222402);
C_ASSERT(IOCTL_TSII_FLASH_WRITE_FIRMWARE == 0x222442);
C_ASSERT(IOCTL_TSII_FLASH_ERASE_FIRMWARE == 0x222446);
C_ASSERT(IOCTL_TSII_GET_BOARD_INFO == 0x22244A);
C_ASSERT(IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE == 0x22244D);
C_ASSERT(IOCTL_TSII_BOARD_CANCEL_TIMECODE == 0x222451);
C_ASSERT(IOCTL_TSII_BOARD_QUERY_TIMECODE == 0x222456);
C_ASSERT(IOCTL_TSII_BOARD_SIGNAL_IN_FRAMES == 0x222459);
C_ASSERT(IOCTL_TSII_BOARD_QUERY_PERFORMANCE == 0x22245E);
C_ASSERT(IOCTL_TSII_BOARD_UPDATE_TIME == 0x222461);
C_ASSERT(IOCTL_TSII_BOARD_PCR_UPDATE == 0x222466);
C_ASSERT(IOCTL_TSII_BLENDER_GET == 0x222482);
C_ASSERT(IOCTL_TSII_BLENDER_PUT == 0x222485);
C_ASSERT(IOCTL_TSII_BLENDER_START == 0x22248A);
C_ASSERT(IOCTL_TSII_DECODER_PUT_MPEG_PACKET == 0x2224C1);
C_ASSERT(IOCTL_TSII_SWITCHER_SWITCH_SOURCE == 0x222505);
C_ASSERT(IOCTL_TSII_SWITCHER_FORCE_SWITCH_SOURCE == 0x222509);
C_ASSERT(IOCTL_TSII_CFG_ADD == 0x222542);
C_ASSERT(IOCTL_TSII_CFG_REMOVE == 0x222546);
C_ASSERT(IOCTL_TSII_CFG_UPDATE == 0x22254A);
C_ASSERT(IOCTL_TSII_CFG_INIT == 0x22254E);
C_ASSERT(IOCTL_TSII_CFG_DONE == 0x222556);
C_ASSERT(IOCTL_TSII_GET_HEALTH == 0x222582);
C_ASSERT(IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS == 0x222586);
C_ASSERT(IOCTL_TSII_GET_TEST == 0x2225C2);
C_ASSERT(IOCTL_TSII_PUT_TEST == 0x2225C6);

/* ---- Userland/Driver WDFRequest/IRP/IOCTL Structs (32-bit app / 64-bit driver support) ----- */
#ifndef POINTER_32
#define POINTER_32
#endif

typedef void * POINTER_32 TWC_HANDLE32;   /* 32 bit application handle */

typedef struct VideoGetParamsStruct {
    UCHAR           handle;     /* Index into buffer where video info is stored. */
    PTsiiUserFrame  uFrame;
} VideoGetParams, *PVideoGetParams;
typedef struct {                /* 32-bit app support */
    UCHAR           handle;
    TsiiUserFrame * POINTER_32 uFrame;
} VideoGetParams32;
C_ASSERT(FIELD_OFFSET(VideoGetParams, uFrame) == 8 && sizeof(VideoGetParams) == 16);      /* 0x16CD0 */
C_ASSERT(FIELD_OFFSET(VideoGetParams32, uFrame) == 4 && sizeof(VideoGetParams32) == 8);   /* 0x16CD0 */

typedef struct InputSourceParamsStruct {
    UCHAR   input;
    UINT32  videoPid;
    UINT32  audioPid;
} InputSourceParams, *PInputSourceParams;

typedef struct SwitcherParamsStruct {
    TSII_VITC           startTime;
    TSII_VITC           endTime;
    InputSourceParams   source;
} SwitcherParams, *PSwitcherParams;

#define VIDEO_TIME_SOURCE  0
#define RENDER_TIME_SOURCE 1

typedef struct TimeCodeSignalParamsStruct {
    HANDLE      handle;
    HANDLE      eventHandle;
    TSII_VITC   signalTime;
    UCHAR       timeSource;
} TimeCodeSignalParams, *PTimeCodeSignalParams;
typedef struct {                /* 32-bit app support */
    TWC_HANDLE32 handle;
    TWC_HANDLE32 eventHandle;
    TSII_VITC    signalTime;
    UCHAR        timeSource;
} TimeCodeSignalParams32;
/* 0x182C0 / 0x18100: minimum 24 (x64) / 16 (x32) bytes; eventHandle at +8 / +4,
 * signalTime at +16 / +8, timeSource at +20 / +12. */
C_ASSERT(sizeof(TimeCodeSignalParams) == 24 && FIELD_OFFSET(TimeCodeSignalParams, signalTime) == 16);
C_ASSERT(FIELD_OFFSET(TimeCodeSignalParams, timeSource) == 20);
C_ASSERT(sizeof(TimeCodeSignalParams32) == 16 && FIELD_OFFSET(TimeCodeSignalParams32, signalTime) == 8);
C_ASSERT(FIELD_OFFSET(TimeCodeSignalParams32, timeSource) == 12);

typedef struct FrameSignalParamsStruct {
    HANDLE  handle;
    HANDLE  eventHandle;
    UINT32  frames;
    UCHAR   timeSource;
} FrameSignalParams, *PFrameSignalParams;
typedef struct {                /* 32-bit app support */
    TWC_HANDLE32 handle;
    TWC_HANDLE32 eventHandle;
    UINT32       frames;
    UCHAR        timeSource;
} FrameSignalParams32;
C_ASSERT(sizeof(FrameSignalParams) == 24 && FIELD_OFFSET(FrameSignalParams, frames) == 16);       /* 0x18770 */
C_ASSERT(sizeof(FrameSignalParams32) == 16 && FIELD_OFFSET(FrameSignalParams32, frames) == 8);    /* 0x18770 */

typedef struct TimeCodeQueryParamsStruct {
    HANDLE      handle;
    TSII_VITC   vizTime;
    TSII_VITC   currentTime;
} TimeCodeQueryParams, *PTimeCodeQueryParams;
typedef struct {                /* 32-bit app support */
    TWC_HANDLE32 handle;
    TSII_VITC    vizTime;
    TSII_VITC    currentTime;
} TimeCodeQueryParams32;
C_ASSERT(sizeof(TimeCodeQueryParams) == 16 && FIELD_OFFSET(TimeCodeQueryParams, vizTime) == 8);     /* 0x17FC0 */
C_ASSERT(sizeof(TimeCodeQueryParams32) == 12 && FIELD_OFFSET(TimeCodeQueryParams32, vizTime) == 4); /* 0x17FC0 */

typedef struct UpdateTimeParamsStruct {
    UINT32  time;
    BOOLEAN isDst;              /* original: bool (C++) */
} UpdateTimeParams, *PUpdateTimeParams;

#define READ_FLASH  0
#define WRITE_FLASH 1
#define ERASE_FLASH 2

#define MAX_FLASH_BUFFER_SIZE 0x01000000

typedef struct FlashFirmwareParamsStruct {
    UINT32 offset;
    UINT32 length;
} FlashFirmwareParams, *PFlashFirmwareParams;
C_ASSERT(sizeof(FlashFirmwareParams) == 8);                                  /* StartRoutine 0x11870 */

typedef struct QueryPerformanceParamsStruct {
    UINT32      roundTripRenderTime;    /* Time between get & put */
    UINT32      idleTime;               /* Time between put & get */
    UINT32      timerTickResolution;
    UCHAR       renderedFrameCount;
    UCHAR       freeFrameCount;
    TSII_VITC   renderTime;
    TSII_VITC   videoTime;
    UCHAR       boardBooted;            /* True if Cirrus booted OK */
    UCHAR       blenderInited;          /* True if blender inited. */
    UCHAR       rebootNeeded;           /* True if reinstall or boot failure */
    UCHAR       nu1;                    /* Fill */
} QueryPerformanceParams, *PQueryPerformanceParams;
/* 0x17E20 writes renderTime at +14 and videoTime at +18 (TSII_VITC is a byte struct, so the
 * struct is unaligned there) and requires 0x1C output bytes. */
C_ASSERT(FIELD_OFFSET(QueryPerformanceParams, renderTime) == 14);
C_ASSERT(FIELD_OFFSET(QueryPerformanceParams, videoTime) == 18);
C_ASSERT(FIELD_OFFSET(QueryPerformanceParams, rebootNeeded) == 24);
C_ASSERT(sizeof(QueryPerformanceParams) == 0x1C);

typedef struct QueryCreditsParamsStruct {
    UINT32 freeFrames;
    UINT32 frameCredits;
} QueryCreditsParams, *PQueryCreditsParams;

#define CFG_ADD    0
#define CFG_REMOVE 1
#define CFG_UPDATE 2
#define CFG_INIT   3

typedef struct KeyValueParamsStruct {
    char key[255];
    char kLen;
    char value[255];
    char vLen;
} KeyValueParams, *PKeyValueParams;
C_ASSERT(sizeof(KeyValueParams) == 0x200);                                  /* config thread 0x1AE90 */

typedef struct PersistentConfigBlockParamsStruct {
    UINT32 offset;
    UINT32 length;
} PersistentConfigBlockParams, *PPersistentConfigBlockParams;

typedef struct GetHealthParamsStruct {
    HANDLE handle;
    HANDLE eventHandle;
} GetHealthParams, *PGetHealthParams;
typedef struct {                /* 32-bit app support */
    TWC_HANDLE32 handle;
    TWC_HANDLE32 eventHandle;
} GetHealthParams32;

typedef struct GetHealthStatusStruct {
    UINT32 length;
} GetHealthStatusParams, *PGetHealthStatusParams;

typedef struct UpdatePcrParamsStruct {
    UINT64 pcr;
} UpdatePcrParams, *PUpdatePcrParams;
C_ASSERT(sizeof(UpdatePcrParams) == 8);                                      /* 0x18F40 */

/* INFERRED (not in the header): IOCTL_TSII_DIAG input, read by 0x12BF0 as three LONGs
 * ("fc=%d, p1=%d, p2=%d"); I2JPipeline TwcCirrusExerciser sends exactly 12 bytes. */
typedef struct _TSII_DIAG_PARAMS {
    LONG fc;
    LONG p1;
    LONG p2;
} TSII_DIAG_PARAMS, *PTSII_DIAG_PARAMS;
C_ASSERT(sizeof(TSII_DIAG_PARAMS) == 12);

/* Output buffer size required by IOCTL_TSII_GET_HEALTH (0x1B4B0) and config op 6 (0x1AE90). */
#define TSII_HEALTH_OUTPUT_SIZE 0x1000
