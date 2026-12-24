// offlinedecoderimpl.cpp -- original: i2hd\libtsii\libtsii-hd\offlinedecoderimpl.cpp.
// Writes MPEG transport data to \\.\TS_II_BUS\OfflineDecoder.

#include "stdafx.h"
#include "offlinedecoderimpl.h"
#include "exception.h"
#include "tsii_ioctl.h"

namespace tsii {

static const unsigned int MaxChunkSize = 8387996;   // 0x7FFD9C

// 0x1001A8F0. mode_ is never stored.
OfflineDecoderImpl::OfflineDecoderImpl(Mode mode)
{
    DWORD access = (mode != Status) ? (GENERIC_READ | GENERIC_WRITE) : GENERIC_READ;
    DWORD share = (mode == Status) ? (FILE_SHARE_READ | FILE_SHARE_WRITE) : FILE_SHARE_READ;
    handle_ = CreateFileW(L"\\\\.\\TS_II_BUS\\OfflineDecoder", access, share, NULL,
                          OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    if (handle_ == INVALID_HANDLE_VALUE)
        throw Exception("unable to open tsii Offline Decoder\n");
}

// 0x1001AB10
OfflineDecoderImpl::~OfflineDecoderImpl()
{
    if (handle_ != NULL && handle_ != INVALID_HANDLE_VALUE)
        CloseHandle(handle_);
}

// 0x1001ABA0
unsigned int OfflineDecoderImpl::getMaxChunkSize()
{
    return MaxChunkSize;
}

// 0x1001ABE0. Splits into chunks of at most MaxChunkSize, but (original bug) every request
// declares the full original length as its buffer size, not the chunk size. The handle was
// opened FILE_FLAG_OVERLAPPED yet the call passes no OVERLAPPED.
void OfflineDecoderImpl::write(unsigned char* data, unsigned int length)
{
    unsigned int bytesLeft = length;
    unsigned int chunkSize = length;
    DWORD nbytes;
    while (bytesLeft != 0)
    {
        if (bytesLeft <= MaxChunkSize)
            chunkSize = bytesLeft;
        else
            chunkSize = MaxChunkSize;
        BOOL rc = DeviceIoControl(handle_, IOCTL_TSII_MPEG_WRITE, NULL, 0, data, length, &nbytes, NULL);
        if (!rc)
            throw Exception("unable to write mpeg data\n");
        bytesLeft -= chunkSize;
        data += chunkSize;
    }
}

} // namespace tsii
