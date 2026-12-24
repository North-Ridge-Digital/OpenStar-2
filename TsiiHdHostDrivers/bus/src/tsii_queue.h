/*
 * tsii_queue.h - FrameQueue, the fixed-depth ring of frame pointers used by tsii_bus.sys 1.0.9
 * (The 3D Crew): the PPC free-frame queue and the blender's userland free/rendered queues.
 * Callers serialise with a WDF spin lock; the class itself does no locking.
 */
#ifndef _TSII_QUEUE_H_
#define _TSII_QUEUE_H_

#define FRAME_QUEUE_POOL_TAG    'qmrf'      /* 0x716D7266, "frmq" in pool dumps */

/* PDB: struct FrameQueue, 24 bytes */
class FrameQueue
{
public:
    UCHAR   Init(USHORT depth, USHORT size);
    VOID    Uninit(VOID);
    UCHAR   Empty(VOID);
    PVOID   Read(VOID);
    UCHAR   Write(PVOID item);
    UINT32  Count(VOID);
    VOID    Flush(VOID);

private:
    UINT32  _ItemSize;
    INT     _QueueDepth;
    INT     _Head;
    INT     _Tail;
    UINT32  _Count;
    PVOID * _Items;
};

#endif /* _TSII_QUEUE_H_ */
