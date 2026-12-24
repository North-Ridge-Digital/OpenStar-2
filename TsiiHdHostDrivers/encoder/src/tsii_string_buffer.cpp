/*
 * tsii_string_buffer.cpp - fixed-size text buffer used for the health XML (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew (the in-house IntelliStar developer group, Atlanta). Reconstruction of
 * c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_encoder_driver_project\sys\tsii_string_buffer.cpp
 * from the 1.0.9 checked build and its PDB, functions in the original line order.
 */
#include "tsii_precomp.h"
#include "tsii_encoder_wdf.h"

/* 0x14CC0 StringBuffer::Init */
bool
StringBuffer::Init(
    int size,
    int threshold
    )
{
    DbgPrint("StringBuffer::Init()\n");
    _buff = ExAllocatePoolWithTag(NonPagedPool, size, 'fbts');
    if (_buff == NULL) {
        DbgPrint("Unable to allocate %u bytes of memory for StringBuffer\n", size);
        return false;
    }
    _tmpBuff = ExAllocatePoolWithTag(NonPagedPool, size, 'bpmt');
    if (_tmpBuff == NULL) {
        DbgPrint("Unable to allocate %u bytes of memory for temp StringBuffer\n", size);
        return false;
    }
    _currSize = 0;
    _maxSize = size;
    _tail = (char *)_buff;
    _threshold = threshold;
    return true;
}

/* 0x14D80 StringBuffer::Uninit (original defect: _tmpBuff is leaked) */
void
StringBuffer::Uninit(void)
{
    DbgPrint("StringBuffer::Uninit()\n");
    ExFreePoolWithTag(_buff, 0);
}

/*
 * 0x14DB0 StringBuffer::Write -- appends; when the text would pass the end or the threshold the
 * whole buffer is discarded first (Flush), i.e. the newest text is kept.
 * original defect: a write longer than the buffer is truncated to _maxSize but copied at the
 * current tail without a flush (overflow).
 */
int
StringBuffer::Write(
    char *buff,
    int len
    )
{
    if (len > _maxSize) {
        len = _maxSize;
    } else if (_tail + len > (char *)_buff + _maxSize) {
        DbgPrint("String Buffer Limit Exceeded! Only writing %d bytes of incoming buffer!\n", len);
        Flush();
    } else if (_tail + len > (char *)_buff + _threshold) {
        DbgPrint("String Buffer Threshold reached %d, saving most recent info!\n", _threshold);
        Flush();
    }
    memcpy(_tail, buff, len);
    _tail += len;
    _currSize += len;
    return len;
}

/* 0x14E80 StringBuffer::NullTerminate (the NUL is counted in Size) */
void
StringBuffer::NullTerminate(void)
{
    *_tail = 0;
    _currSize++;
}

/* 0x14EB0 StringBuffer::Flush */
void
StringBuffer::Flush(void)
{
    _currSize = 0;
    _tail = (char *)_buff;
}

/* 0x14EE0 StringBuffer::Read -- copies from the start of the buffer */
int
StringBuffer::Read(
    char *buff,
    int len
    )
{
    if (len > _maxSize) {
        DbgPrint("Requested %d bytes, but buffer only %d bytes in size\n", len, _maxSize);
        len = _maxSize;
    }
    memcpy(buff, _buff, len);
    return len;
}

/* 0x14F40 StringBuffer::Size */
int
StringBuffer::Size(void)
{
    return _currSize;
}
