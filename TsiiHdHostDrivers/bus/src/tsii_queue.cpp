/*
 * tsii_queue.cpp - FrameQueue, tsii_bus.sys 1.0.9 (The 3D Crew).
 * A ring of PVOIDs; one slot is kept free to tell full from empty, so a queue of depth N holds
 * N-1 items. _ItemSize is the size of one slot (always sizeof(PVOID) = 4 here).
 */
#include "tsii_precomp.h"

/* 0x143A0 FrameQueue::Init */
UCHAR FrameQueue::Init(USHORT depth, USHORT size)
{
    _Items = (PVOID *)ExAllocatePoolWithTag(NonPagedPool, (USHORT)(size * depth), FRAME_QUEUE_POOL_TAG);

    if (_Items == NULL)
    {
        DbgPrint("Unable to allocate Queue\n");
        return FALSE;
    }

    memset(_Items, 0, (USHORT)(size * depth));

    _QueueDepth = depth;
    _ItemSize   = size;
    _Head       = 0;
    _Tail       = 0;
    _Count      = 0;

    return TRUE;
}

/* 0x14440 FrameQueue::Uninit */
VOID FrameQueue::Uninit(VOID)
{
    if (_Items != NULL)
    {
        ExFreePoolWithTag(_Items, 0);
        _Items  = NULL;
        _Head   = 0;
        _Tail   = 0;
        _Count  = 0;
    }
}

/* 0x144A0 FrameQueue::Empty */
UCHAR FrameQueue::Empty(VOID)
{
    return (_Head == _Tail);
}

/* 0x144D0 FrameQueue::Read */
PVOID FrameQueue::Read(VOID)
{
    PVOID item;

    if (Empty())
    {
        DbgPrint("Empty Queue\n");
        return NULL;
    }
    else
    {
        item = _Items[_Tail++];
        _Count--;

        if (_Tail == _QueueDepth)
            _Tail = 0;

        return item;
    }
}

/* 0x14550 FrameQueue::Write */
UCHAR FrameQueue::Write(PVOID item)
{
    if (_Items != NULL)
    {
        if ((_Head + 1 == _Tail) || ((_Head == _QueueDepth - 1) && (_Tail == 0)))
        {
            DbgPrint("Queue Full!!!\n");
            return FALSE;
        }
        else
        {
            _Items[_Head++] = item;
            _Count++;

            if (_Head == _QueueDepth)
                _Head = 0;

            return TRUE;
        }
    }
    else
    {
        DbgPrint("Queue doesn't exist!!!\n");
        return FALSE;
    }
}

/* 0x14610 FrameQueue::Count */
UINT32 FrameQueue::Count(VOID)
{
    return _Count;
}

/* 0x14630 FrameQueue::Flush */
VOID FrameQueue::Flush(VOID)
{
    _Head   = 0;
    _Tail   = 0;
    _Count  = 0;
}
