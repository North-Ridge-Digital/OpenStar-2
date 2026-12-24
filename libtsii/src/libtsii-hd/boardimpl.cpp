// boardimpl.cpp -- original: i2hd\libtsii\libtsii-hd\boardimpl.cpp.
// tsii::Board over \\.\TS_II_BUS\Board, plus BoardInfoImpl. Addresses: libtsii-hd.dll 6.11.0.1.
// Evidence: decomp_native/libtsii-hd/by_module/BoardImpl.c.
//
// Pattern used by most requests: a zeroed OVERLAPPED on the stack (no event), DeviceIoControl,
// and if it returns ERROR_IO_PENDING (997) a blocking GetOverlappedResult.

#include "stdafx.h"
#include "boardimpl.h"
#include "exception.h"

namespace tsii {

// 0x10016410
BoardImpl::BoardImpl(Mode mode)
{
    mode_ = mode;
    handle_ = NULL;
    DWORD access = (mode != Status) ? (GENERIC_READ | GENERIC_WRITE) : GENERIC_READ;
    DWORD share = (mode == Status) ? (FILE_SHARE_READ | FILE_SHARE_WRITE) : FILE_SHARE_READ;
    handle_ = CreateFileW(L"\\\\.\\TS_II_BUS\\Board", access, share, NULL,
                          OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    if (handle_ == INVALID_HANDLE_VALUE)
        throw Exception("unable to open tsii Board");
    InitializeCriticalSection(&ovlLock);
}

// 0x10016670. ovlLock is not deleted.
BoardImpl::~BoardImpl()
{
    if (handle_ != NULL && handle_ != INVALID_HANDLE_VALUE)
        CloseHandle(handle_);
}

// 0x10016700
bool BoardImpl::status(void* statusBuffer)
{
    (void)statusBuffer;
    return false;
}

// 0x10016740. Board identification string (at most 32 bytes) used as the firmware version.
// The NULL-handle branch constructs std::string from NULL, as the original does; handle_ can
// never be NULL after a successful constructor, so it is unreachable.
std::string BoardImpl::getBoardInfo()
{
    char infoBuff[40];
    OVERLAPPED overlapped;
    DWORD nbytes;
    DWORD bytesXferred = 0;
    memset(&overlapped, 0, sizeof(overlapped));
    DWORD length = 32;
    if (handle_ == NULL)
        return std::string((const char*)NULL);

    strcpy_s(infoBuff, 0x20, "<not found>");
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_GET_BOARD_INFO, NULL, 0, infoBuff, length, &nbytes, &overlapped);
    if (!rc)
    {
        if (GetLastError() != ERROR_IO_PENDING)
            throw Exception("unable to set vitc timecode signal on tsii Board\n");   // sic
        if (!GetOverlappedResult(handle_, &overlapped, &bytesXferred, TRUE))
            throw Exception("getBoardInfo() overlapped call failed\n");
    }
    std::string info(infoBuff);
    return info;
}

// 0x10016B10
std::string BoardImpl::getFirmwareVersion()
{
    std::string s = getBoardInfo();
    if (s.empty())
        return std::string("Not Found");
    return s;
}

// 0x10016C90. buff is passed as the (direct-I/O) output buffer; the driver reads the image
// from it.
bool BoardImpl::uploadFirmware(unsigned char* buff, unsigned long offset, unsigned long length)
{
    OVERLAPPED overlapped;
    DWORD nbytes;
    DWORD bytesXferred = 0;
    memset(&overlapped, 0, sizeof(overlapped));
    if (handle_ == NULL)
        return false;
    fwData_.length = length;
    fwData_.offset = offset;
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_UPLOAD_FIRMWARE, &fwData_, sizeof(fwData_), buff, length, &nbytes, &overlapped);
    if (!rc)
    {
        if (GetLastError() != ERROR_IO_PENDING)
            throw Exception("unable to upload firmware to tsii Board\n");
        if (!GetOverlappedResult(handle_, &overlapped, &bytesXferred, TRUE))
            throw Exception("uploadFirmware() overlapped call failed\n");
    }
    return true;
}

// 0x10016FA0
bool BoardImpl::downloadFirmware(unsigned char* buff, unsigned long offset, unsigned long length)
{
    OVERLAPPED overlapped;
    DWORD nbytes;
    DWORD bytesXferred = 0;
    memset(&overlapped, 0, sizeof(overlapped));
    if (handle_ == NULL)
        return false;
    fwData_.length = length;
    fwData_.offset = offset;
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_DOWNLOAD_FIRMWARE, &fwData_, sizeof(fwData_), buff, length, &nbytes, &overlapped);
    if (!rc)
    {
        if (GetLastError() != ERROR_IO_PENDING)
            throw Exception("unable to downloadFirmware to tsii Board\n");
        if (!GetOverlappedResult(handle_, &overlapped, &bytesXferred, TRUE))
            throw Exception("downloadFirmware() overlapped call failed\n");
    }
    return true;
}

// 0x100172B0. Arms a one-shot timer in the driver; the driver sets event h when the time code
// is reached. The OVERLAPPED must outlive the call, so it comes from ovlList (a slot is free
// once its Internal field is no longer STATUS_PENDING).
void BoardImpl::signalAtTimeCode(VideoTimeCode vtc, void* h, TimeSource src)
{
    OVERLAPPED* olp;
    TimeCodeSignalParams tcsp;
    AcquireLock();
    GetOverlappedEntry(&olp);
    if (olp == NULL)
        throw Exception("No available overlapped slots for signalAtTimeCode()\n");   // lock stays held
    memset(olp, 0, sizeof(OVERLAPPED));
    olp->hEvent = h;
    tcsp.handle = handle_;
    tcsp.eventHandle = h;
    tcsp.signalTime = *(TSII_VITC*)&vtc;
    tcsp.timeSource = (unsigned char)src;
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_SIGNAL_AT_TIMECODE, &tcsp, sizeof(tcsp), NULL, 0, NULL, olp);
    ReleaseLock();
    if (!rc && GetLastError() != ERROR_IO_PENDING)
        throw Exception("unable to set vitc timecode signal on tsii Board\n");
}

// 0x10017590. Original defect kept: the OVERLAPPED is a stack local although the request is
// left pending when the function returns.
void BoardImpl::signalInFrames(unsigned int frames, void* h, TimeSource src)
{
    OVERLAPPED overlapped;
    FrameSignalParams fsp;
    memset(&overlapped, 0, sizeof(overlapped));
    overlapped.hEvent = h;
    fsp.handle = handle_;
    fsp.eventHandle = h;
    fsp.frames = frames;
    fsp.timeSource = (unsigned char)src;
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_SIGNAL_IN_FRAMES, &fsp, sizeof(fsp), NULL, 0, NULL, &overlapped);
    if (!rc && GetLastError() != ERROR_IO_PENDING)
        throw Exception("unable to set frame signal on tsii Board\n");
}

// 0x100177A0
void BoardImpl::cancelTimeCode(VideoTimeCode vtc, void* h, TimeSource src)
{
    TimeCodeSignalParams tcsp;
    OVERLAPPED overlapped;
    DWORD bytesXferred = 0;
    memset(&overlapped, 0, sizeof(overlapped));
    tcsp.handle = handle_;
    tcsp.eventHandle = h;
    tcsp.signalTime = *(TSII_VITC*)&vtc;
    tcsp.timeSource = (unsigned char)src;
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_CANCEL_TIMECODE, &tcsp, sizeof(tcsp), NULL, 0, NULL, &overlapped);
    if (!rc)
    {
        if (GetLastError() != ERROR_IO_PENDING)
            throw Exception("unable to set vitc timecode signal on tsii Board\n");   // sic
        if (!GetOverlappedResult(handle_, &overlapped, &bytesXferred, TRUE))
            throw Exception("cancelTimeCode() overlapped call failed\n");
    }
}

// 0x10017AB0
void BoardImpl::queryTimeCode(VideoTimeCode& vizTimeCode, VideoTimeCode& currentTimeCode)
{
    TimeCodeQueryParams tcqp;
    OVERLAPPED overlapped;
    DWORD nbytes;
    DWORD bytesXferred = 0;
    memset(&overlapped, 0, sizeof(overlapped));
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_QUERY_TIMECODE, NULL, 0, &tcqp, sizeof(tcqp), &nbytes, &overlapped);
    if (!rc)
    {
        if (GetLastError() != ERROR_IO_PENDING)
            throw Exception("unable to query timecode on tsii Board\n");
        if (!GetOverlappedResult(handle_, &overlapped, &bytesXferred, TRUE))
            throw Exception("queryTimeCode() overlapped call failed\n");
    }
    vizTimeCode = *(VideoTimeCode*)&tcqp.vizTime;
    currentTimeCode = *(VideoTimeCode*)&tcqp.currentTime;
}

// 0x10017DF0
void BoardImpl::queryPerformance(PerformanceStats& ps)
{
    QueryPerformanceParams qpp;
    OVERLAPPED overlapped;
    DWORD nbytes;
    DWORD bytesXferred = 0;
    memset(&overlapped, 0, sizeof(overlapped));
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_QUERY_PERFORMANCE, NULL, 0, &qpp, sizeof(qpp), &nbytes, &overlapped);
    if (!rc)
    {
        if (GetLastError() != ERROR_IO_PENDING)
            throw Exception("unable to query performance on tsii Board\n");
        if (!GetOverlappedResult(handle_, &overlapped, &bytesXferred, TRUE))
            throw Exception("queryPerformance() overlapped call failed\n");
    }
    ps.roundTripRenderTime = qpp.roundTripRenderTime;
    ps.idleTime = qpp.idleTime;
    ps.timerTickResolution = qpp.timerTickResolution;
    ps.renderedFrameCount = qpp.renderedFrameCount;
    ps.freeFrameCount = qpp.freeFrameCount;
    ps.renderTime = *(VideoTimeCode*)&qpp.renderTime;
    ps.videoTime = *(VideoTimeCode*)&qpp.videoTime;
}

// Shared body of the four persistent-config requests (0x10018170, 0x10018580, 0x10018950,
// 0x10018D20 are four copies of it in the original; only the IOCTL, the overlapped-failure text
// and the two printf calls of Add differ). Key and value are copied without terminator and
// without a length check (more than 255 bytes overruns kvp_ in the original too); their
// lengths are truncated to char.
#define TSII_PERSISTENT_CONFIG_BODY(ioctl, failText, traceEnter, traceDone)                       \
    OVERLAPPED overlapped;                                                                        \
    DWORD nbytes;                                                                                 \
    DWORD bytesXferred = 0;                                                                       \
    memset(&overlapped, 0, sizeof(overlapped));                                                   \
    if (traceEnter) printf("persistentConfigAdd()\n");                                            \
    if (handle_ == NULL)                                                                          \
        return false;                                                                             \
    memcpy(kvp_.key, key.c_str(), key.length());                                                  \
    memcpy(kvp_.value, value.c_str(), value.length());                                            \
    kvp_.kLen = (char)key.length();                                                               \
    kvp_.vLen = (char)value.length();                                                             \
    BOOL rc = DeviceIoControl(handle_, ioctl, &kvp_, sizeof(kvp_), NULL, 0, &nbytes, &overlapped); \
    if (!rc)                                                                                      \
    {                                                                                             \
        if (GetLastError() != ERROR_IO_PENDING)                                                   \
            throw Exception("unable to Add persistent config key/value to Board");                \
        if (!GetOverlappedResult(handle_, &overlapped, &bytesXferred, TRUE))                      \
            throw Exception(failText);                                                            \
        if (traceDone) printf("persistentConfigAdd() completed\n");                               \
    }                                                                                             \
    return true;

// 0x10018170
bool BoardImpl::persistentConfigAdd(std::string key, std::string value)
{
    TSII_PERSISTENT_CONFIG_BODY(IOCTL_TSII_PCONFIG_ADD, "persistentConfigAdd() overlapped call failed\n", true, true)
}

// 0x10018580
bool BoardImpl::persistentConfigRemove(std::string key, std::string value)
{
    TSII_PERSISTENT_CONFIG_BODY(IOCTL_TSII_PCONFIG_REMOVE, "persistentConfigRemove() overlapped call failed\n", false, false)
}

// 0x10018950
bool BoardImpl::persistentConfigUpdate(std::string key, std::string value)
{
    TSII_PERSISTENT_CONFIG_BODY(IOCTL_TSII_PCONFIG_UPDATE, "persistentConfigUpdate() overlapped call failed\n", false, false)
}

// 0x10018D20
bool BoardImpl::persistentConfigInit(std::string key, std::string value)
{
    TSII_PERSISTENT_CONFIG_BODY(IOCTL_TSII_PCONFIG_INIT, "persistentConfigInit() overlapped call failed\n", false, false)
}

#undef TSII_PERSISTENT_CONFIG_BODY

// 0x100190F0
void BoardImpl::persistentConfigComplete()
{
    OVERLAPPED overlapped;
    DWORD nbytes;
    DWORD bytesXferred = 0;
    memset(&overlapped, 0, sizeof(overlapped));
    if (handle_ == NULL)
        return;
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_PCONFIG_COMPLETE, NULL, 0, NULL, 0, &nbytes, &overlapped);
    if (!rc)
    {
        if (GetLastError() != ERROR_IO_PENDING)
            throw Exception("unable to complete persistent config to Board");
        if (!GetOverlappedResult(handle_, &overlapped, &bytesXferred, TRUE))
            throw Exception("persistentConfigComplete() overlapped call failed\n");
    }
    printf("persistentConfigComplete() completed\n");
}

// 0x100193F0. Like signalAtTimeCode: the driver sets h when a health event occurs.
void BoardImpl::listenForHealthEvents(void* h)
{
    OVERLAPPED* olp;
    AcquireLock();
    GetOverlappedEntry(&olp);
    if (olp == NULL)
        throw Exception("No available overlapped slots for signalAtTimeCode()\n");   // sic
    memset(olp, 0, sizeof(OVERLAPPED));
    olp->hEvent = h;
    ghp_.handle = handle_;
    ghp_.eventHandle = h;
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_LISTEN_HEALTH, &ghp_, sizeof(ghp_), NULL, 0, NULL, olp);
    ReleaseLock();
    if (!rc && GetLastError() != ERROR_IO_PENDING)
        throw Exception("unable to listen for Decoder health events\n");
}

// 0x100196B0
void BoardImpl::updateTime(unsigned int time, bool isDst)
{
    UpdateTimeParams utp;
    OVERLAPPED overlapped;
    DWORD nbytes;
    DWORD bytesXferred = 0;
    memset(&overlapped, 0, sizeof(overlapped));
    utp.time = time;
    utp.isDst = isDst;
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_UPDATE_TIME, &utp, sizeof(utp), NULL, 0, &nbytes, &overlapped);
    if (!rc)
    {
        if (GetLastError() != ERROR_IO_PENDING)
            throw Exception("unable to update Time\n");
        if (!GetOverlappedResult(handle_, &overlapped, &bytesXferred, TRUE))
            throw Exception("updateTime() overlapped call failed\n");
    }
}

// 0x100199B0. Health XML from the driver (at most 16 KiB).
std::string BoardImpl::getHealth()
{
    char buff[16392];
    OVERLAPPED overlapped;
    DWORD nbytes;
    DWORD bytesXferred = 0;
    memset(&overlapped, 0, sizeof(overlapped));
    DWORD length = 0x4000;
    if (handle_ == NULL)
        return std::string((const char*)NULL);
    BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_GET_HEALTH, NULL, 0, buff, length, &nbytes, &overlapped);
    if (!rc)
    {
        if (GetLastError() != ERROR_IO_PENDING)
            throw Exception("unable to get health from Board");
        if (!GetOverlappedResult(handle_, &overlapped, &bytesXferred, TRUE))
            throw Exception("getHealth() overlapped call failed\n");
    }
    std::string health(buff);
    return health;
}

// 0x10019D70
void BoardImpl::GetOverlappedEntry(OVERLAPPED** olp)
{
    for (int ii = 0; ii < 512; ++ii)
    {
        if (ovlList[ii].Internal != STATUS_PENDING)
        {
            *olp = &ovlList[ii];
            return;
        }
    }
    *olp = NULL;
}

// 0x10019E10
void BoardImpl::AcquireLock()
{
    EnterCriticalSection(&ovlLock);
}

// 0x10019E80
void BoardImpl::ReleaseLock()
{
    LeaveCriticalSection(&ovlLock);
}

// ---- BoardInfoImpl ----

// 0x10019EF0
void BoardInfoImpl::getFrameDimensions(int& width, int& height)
{
    width = 1920;
    height = 1080;
}

// 0x10019F40
int BoardInfoImpl::getNumAudioChannels()
{
    return 6;
}

// 0x10019F80
bool BoardInfoImpl::isHD()
{
    return true;
}

// 0x10019FC0
bool BoardInfoImpl::isSD()
{
    return false;
}

// 0x1001A000
bool BoardInfoImpl::useFilePlayer()
{
    return false;
}

} // namespace tsii
