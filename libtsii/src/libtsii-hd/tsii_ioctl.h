// tsii_ioctl.h -- original: i2hd\common\tsii_ioctl.h (shared with the TS_II_BUS kernel driver).
// IOCTL codes: immediates of the DeviceIoControl calls in libtsii-hd.dll (each cited below);
// all are CTL_CODE(FILE_DEVICE_UNKNOWN, fn, method, FILE_ANY_ACCESS). The symbolic names are
// INFERRED (the PDB keeps no #defines); the parameter structs are the PDB UDTs.
// The *32 variants (VideoGetParams32 ...) are the WOW64 thunk layouts the driver uses; for an
// x86 caller they are identical to the plain structs.
#pragma once

#include <windows.h>
#include "tsii_user_msg_structure.h"

#define TSII_CTL(fn, method) CTL_CODE(FILE_DEVICE_UNKNOWN, (fn), (method), FILE_ANY_ACCESS)

// \\.\TS_II_BUS\Board
#define IOCTL_TSII_DOWNLOAD_FIRMWARE        TSII_CTL(0x900, METHOD_OUT_DIRECT)  // 0x222402 BoardImpl::downloadFirmware 0x10016FA0
#define IOCTL_TSII_UPLOAD_FIRMWARE          TSII_CTL(0x910, METHOD_OUT_DIRECT)  // 0x222442 BoardImpl::uploadFirmware   0x10016C90
#define IOCTL_TSII_GET_BOARD_INFO           TSII_CTL(0x912, METHOD_OUT_DIRECT)  // 0x22244A BoardImpl::getBoardInfo     0x10016740
#define IOCTL_TSII_SIGNAL_AT_TIMECODE       TSII_CTL(0x913, METHOD_IN_DIRECT)   // 0x22244D BoardImpl::signalAtTimeCode 0x100172B0
#define IOCTL_TSII_CANCEL_TIMECODE          TSII_CTL(0x914, METHOD_IN_DIRECT)   // 0x222451 BoardImpl::cancelTimeCode   0x100177A0
#define IOCTL_TSII_QUERY_TIMECODE           TSII_CTL(0x915, METHOD_OUT_DIRECT)  // 0x222456 BoardImpl::queryTimeCode    0x10017AB0
#define IOCTL_TSII_SIGNAL_IN_FRAMES         TSII_CTL(0x916, METHOD_IN_DIRECT)   // 0x222459 BoardImpl::signalInFrames   0x10017590
#define IOCTL_TSII_QUERY_PERFORMANCE        TSII_CTL(0x917, METHOD_OUT_DIRECT)  // 0x22245E BoardImpl::queryPerformance 0x10017DF0
#define IOCTL_TSII_UPDATE_TIME              TSII_CTL(0x918, METHOD_IN_DIRECT)   // 0x222461 BoardImpl::updateTime       0x100196B0
#define IOCTL_TSII_PCR                      TSII_CTL(0x919, METHOD_OUT_DIRECT)  // 0x222466 not used by libtsii (I2JPipeline, see docs)
#define IOCTL_TSII_PCONFIG_ADD              TSII_CTL(0x950, METHOD_OUT_DIRECT)  // 0x222542 BoardImpl::persistentConfigAdd    0x10018170
#define IOCTL_TSII_PCONFIG_REMOVE           TSII_CTL(0x951, METHOD_OUT_DIRECT)  // 0x222546 BoardImpl::persistentConfigRemove 0x10018580
#define IOCTL_TSII_PCONFIG_UPDATE           TSII_CTL(0x952, METHOD_OUT_DIRECT)  // 0x22254A BoardImpl::persistentConfigUpdate 0x10018950
#define IOCTL_TSII_PCONFIG_INIT             TSII_CTL(0x953, METHOD_OUT_DIRECT)  // 0x22254E BoardImpl::persistentConfigInit   0x10018D20
#define IOCTL_TSII_PCONFIG_COMPLETE         TSII_CTL(0x955, METHOD_OUT_DIRECT)  // 0x222556 BoardImpl::persistentConfigComplete 0x100190F0
#define IOCTL_TSII_GET_HEALTH               TSII_CTL(0x960, METHOD_OUT_DIRECT)  // 0x222582 BoardImpl::getHealth             0x100199B0
#define IOCTL_TSII_LISTEN_HEALTH            TSII_CTL(0x961, METHOD_OUT_DIRECT)  // 0x222586 BoardImpl::listenForHealthEvents 0x100193F0
// \\.\TS_II_BUS\Blender
#define IOCTL_TSII_VIDEO_GET                TSII_CTL(0x920, METHOD_OUT_DIRECT)  // 0x222482 BlenderImpl::getFrame 0x10012C80
#define IOCTL_TSII_VIDEO_PUT                TSII_CTL(0x921, METHOD_IN_DIRECT)   // 0x222485 BlenderImpl::putFrame 0x10012F00
#define IOCTL_TSII_VIDEO_START              TSII_CTL(0x922, METHOD_OUT_DIRECT)  // 0x22248A BlenderImpl::start    0x10012A40
// \\.\TS_II_BUS\OfflineDecoder
#define IOCTL_TSII_MPEG_WRITE               TSII_CTL(0x930, METHOD_IN_DIRECT)   // 0x2224C1 OfflineDecoderImpl::write 0x1001ABE0
// \\.\TS_II_BUS\Switcher
#define IOCTL_TSII_SWITCH_INPUT             TSII_CTL(0x941, METHOD_IN_DIRECT)   // 0x222505 SwitcherImpl::switchInput 0x1001B1F0
#define IOCTL_TSII_FORCE_SWITCH             TSII_CTL(0x942, METHOD_IN_DIRECT)   // 0x222509 SwitcherImpl::forceSwitch 0x1001B410

typedef struct VideoGetParamsStruct
{
    unsigned char handle;           // +0 driver frame index; only this byte is sent back by putFrame
    TsiiUserFrame* uFrame;          // +4 user-mode mapping of the frame
} VideoGetParams, VideoGetParams32;

typedef struct InputSourceParamsStruct
{
    unsigned char input;            // +0 tsii::InputSource
    unsigned int videoPid;          // +4
    unsigned int audioPid;          // +8
} InputSourceParams;

typedef struct SwitcherParamsStruct
{
    TSII_VITC startTime;            // +0
    TSII_VITC endTime;              // +4
    InputSourceParams source;       // +8
} SwitcherParams;

typedef struct TimeCodeSignalParamsStruct
{
    HANDLE handle;                  // +0 the Board device handle
    HANDLE eventHandle;             // +4 event the driver signals
    TSII_VITC signalTime;           // +8
    unsigned char timeSource;       // +12 tsii::TimeSource
} TimeCodeSignalParams, TimeCodeSignalParams32;

typedef struct FrameSignalParamsStruct
{
    HANDLE handle;
    HANDLE eventHandle;
    unsigned int frames;
    unsigned char timeSource;
} FrameSignalParams, FrameSignalParams32;

typedef struct TimeCodeQueryParamsStruct
{
    HANDLE handle;
    TSII_VITC vizTime;
    TSII_VITC currentTime;
} TimeCodeQueryParams, TimeCodeQueryParams32;

typedef struct FlashFirmwareParamsStruct
{
    unsigned int offset;
    unsigned int length;
} FlashFirmwareParams;

typedef struct KeyValueParamsStruct
{
    char key[255];                  // not NUL terminated; kLen holds the length
    char kLen;
    char value[255];
    char vLen;
} KeyValueParams;

typedef struct PersistentConfigBlockParamsStruct
{
    unsigned int offset;
    unsigned int length;
} PersistentConfigBlockParams;

typedef struct GetHealthParamsStruct
{
    HANDLE handle;
    HANDLE eventHandle;
} GetHealthParams, GetHealthParams32;

typedef struct UpdateTimeParamsStruct
{
    unsigned int time;
    bool isDst;
} UpdateTimeParams;

typedef struct QueryPerformanceParamsStruct
{
    unsigned int roundTripRenderTime;   // +0
    unsigned int idleTime;              // +4   (order differs from tsii::PerformanceStats)
    unsigned int timerTickResolution;   // +8
    unsigned char renderedFrameCount;   // +12
    unsigned char freeFrameCount;       // +13
    TSII_VITC renderTime;               // +14
    TSII_VITC videoTime;                // +18
} QueryPerformanceParams;
