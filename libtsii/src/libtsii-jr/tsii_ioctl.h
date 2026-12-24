// tsii_ioctl.h -- original: i2jr\pc\src\common\tsii_ioctl.h (JR copy of the driver interface).
// Only the parameter structures survive in the libtsii-jr PDB; libtsii-jr issues no IOCTLs.
#pragma once

#include <windows.h>
#include "tsii_user_msg_structure.h"

typedef struct VideoGetParamsStruct { unsigned char handle; TsiiUserFrame* uFrame; } VideoGetParams, VideoGetParams32;
typedef struct InputSourceParamsStruct { unsigned char input; unsigned int videoPid; unsigned int audioPid; } InputSourceParams;
typedef struct TimeCodeSignalParamsStruct { HANDLE handle; HANDLE eventHandle; TSII_VITC signalTime; unsigned char timeSource; } TimeCodeSignalParams, TimeCodeSignalParams32;
typedef struct FrameSignalParamsStruct { HANDLE handle; HANDLE eventHandle; unsigned int frames; unsigned char timeSource; } FrameSignalParams, FrameSignalParams32;
typedef struct TimeCodeQueryParamsStruct { HANDLE handle; TSII_VITC vizTime; TSII_VITC currentTime; } TimeCodeQueryParams, TimeCodeQueryParams32;
typedef struct GetHealthParamsStruct { HANDLE handle; HANDLE eventHandle; } GetHealthParams, GetHealthParams32;
