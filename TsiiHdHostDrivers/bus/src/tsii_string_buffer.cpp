/*
 * tsii_string_buffer.cpp - StringBuffer, tsii_bus.sys 1.0.9 (The 3D Crew).
 */
#include "tsii_precomp.h"

/* 0x1B420 StringBuffer::Init */
bool StringBuffer::Init(int size, int threshold)
{
    DbgPrint("StringBuffer::Init()\n");

    _buff = ExAllocatePoolWithTag(NonPagedPool, size, STRING_BUFFER_POOL_TAG);
    if (_buff == NULL)
    {
        DbgPrint("Unable to allocate %u bytes of memory for StringBuffer\n", size);
        return false;
    }

    _tmpBuff = ExAllocatePoolWithTag(NonPagedPool, size, STRING_BUFFER_TMP_POOL_TAG);
    if (_tmpBuff == NULL)
    {
        DbgPrint("Unable to allocate %u bytes of memory for temp StringBuffer\n", size);
        return false;
    }

    _currSize   = 0;
    _maxSize    = size;
    _tail       = (char *)_buff;
    _threshold  = threshold;

    return true;
}

/* 0x1B4C0 StringBuffer::Uninit */
VOID StringBuffer::Uninit(VOID)
{
    DbgPrint("StringBuffer::Uninit()\n");
    ExFreePoolWithTag(_buff, 0);
    /* original defect: _tmpBuff is never freed */
}

/* 0x1B4F0 StringBuffer::Write */
int StringBuffer::Write(char *buff, int len)
{
    if (len > _maxSize)
    {
        len = _maxSize;
        /* original defect: the tail is not reset, so this can run past the end of _buff */
    }
    else if (_tail + len > (char *)_buff + _maxSize)
    {
        DbgPrint("String Buffer Limit Exceeded! Only writing %d bytes of incoming buffer!\n", len);
        Flush();
    }
    else if (_tail + len > (char *)_buff + _threshold)
    {
        DbgPrint("String Buffer Threshold reached %d, saving most recent info!\n", _threshold);
        Flush();
    }

    memcpy(_tail, buff, len);
    _tail += len;
    _currSize += len;

    return len;
}

/* 0x1B5C0 StringBuffer::NullTerminate */
VOID StringBuffer::NullTerminate(VOID)
{
    *_tail = '\0';
    _currSize++;
}

/* 0x1B5F0 StringBuffer::Flush */
VOID StringBuffer::Flush(VOID)
{
    _currSize = 0;
    _tail = (char *)_buff;
}

/* 0x1B620 StringBuffer::Read */
int StringBuffer::Read(char *buff, int len)
{
    if (len > _maxSize)
    {
        DbgPrint("Requested %d bytes, but buffer only %d bytes in size\n", len, _maxSize);
        len = _maxSize;
    }

    memcpy(buff, _buff, len);

    return len;
}

/* 0x1B680 StringBuffer::Size */
int StringBuffer::Size(VOID)
{
    return _currSize;
}
