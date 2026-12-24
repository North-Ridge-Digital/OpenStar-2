// switcherimpl.cpp -- original: i2hd\libtsii\libtsii-hd\switcherimpl.cpp.
// The switcher device is opened per request and closed again straight after.

#include "stdafx.h"
#include "switcherimpl.h"
#include "exception.h"
#include "tsii_ioctl.h"

namespace tsii {

// 0x1001ADD0. Up to 10 attempts, 200 ms apart.
void SwitcherImpl::OpenDriver()
{
    for (int i = 0; ; ++i)
    {
        if (i >= 10)
            throw Exception("unable to open tsii Switcher\n");
        DWORD access = (mode_ != Status) ? (GENERIC_READ | GENERIC_WRITE) : GENERIC_READ;
        DWORD share = (mode_ == Status) ? (FILE_SHARE_READ | FILE_SHARE_WRITE) : FILE_SHARE_READ;
        handle_ = CreateFileW(L"\\\\.\\TS_II_BUS\\Switcher", access, share, NULL,
                              OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
        if (handle_ != INVALID_HANDLE_VALUE)
            break;
        Sleep(200);
    }
}

// 0x1001AFB0
void SwitcherImpl::CloseDriver()
{
    if (handle_ != NULL && handle_ != INVALID_HANDLE_VALUE)
    {
        CloseHandle(handle_);
        handle_ = NULL;
    }
}

// 0x1001B040. Opens and closes once to prove the device exists.
SwitcherImpl::SwitcherImpl(Mode mode)
    : mode_(mode), handle_(NULL)
{
    OpenDriver();
    CloseDriver();
}

// 0x1001B190
SwitcherImpl::~SwitcherImpl()
{
}

// 0x1001B1F0. flags and id are ignored by the HD backend.
void SwitcherImpl::switchInput(VideoTimeCode start, VideoTimeCode end, InputSource input,
                               unsigned int videoPid, unsigned int audioPid,
                               SwitchInputFlags flags, unsigned int id)
{
    (void)flags; (void)id;
    SwitcherParams params;
    DWORD nbytes;
    params.startTime = *(TSII_VITC*)&start;
    params.endTime = *(TSII_VITC*)&end;
    params.source.input = (unsigned char)input;
    params.source.videoPid = videoPid;
    params.source.audioPid = audioPid;
    OpenDriver();
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_SWITCH_INPUT, &params, sizeof(params), NULL, 0, &nbytes, NULL);
    CloseDriver();
    if (!rc)
        throw Exception("unable to switch inputs\n");
}

// 0x1001B410
void SwitcherImpl::forceSwitch(InputSource input, unsigned int videoPid, unsigned int audioPid)
{
    InputSourceParams params;
    DWORD nbytes;
    params.input = (unsigned char)input;
    params.videoPid = videoPid;
    params.audioPid = audioPid;
    OpenDriver();
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_FORCE_SWITCH, &params, sizeof(params), NULL, 0, &nbytes, NULL);
    CloseDriver();
    if (!rc)
        throw Exception("unable to switch inputs\n");
}

// 0x1001B5F0: not supported on HD; reports success.
int SwitcherImpl::switchProgram(SwitchProgramFlags flags, VideoTimeCode switchTime, int nielId, int bcstId)
{
    (void)flags; (void)switchTime; (void)nielId; (void)bcstId;
    return 0;
}

} // namespace tsii
