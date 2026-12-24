/*
 * tsii_timing.cpp - blender render/idle timing, tsii_bus.sys 1.0.9 (The 3D Crew).
 * Times are milliseconds derived from the tick count (ticks * KeQueryTimeIncrement() / 10000).
 */
#include "tsii_precomp.h"

/* 0x18F70 TimeStampStart - called on BLENDER_GET: time since the last PUT is idle time */
VOID TimeStampStart(VOID)
{
    LARGE_INTEGER currentTick;
    ULONG currTime;

    KeQueryTickCount(&currentTick);
    currTime = (ULONG)((currentTick.QuadPart * KeQueryTimeIncrement()) / 10000);

    gPdx->idleTickTime = currTime - gPdx->blender.tickStamp;
    gPdx->blender.tickStamp = currTime;
}

/* 0x19000 TimeStampEnd - called on BLENDER_PUT: time since the GET is render time */
VOID TimeStampEnd(VOID)
{
    LARGE_INTEGER currentTick;
    ULONG currTime;

    KeQueryTickCount(&currentTick);
    currTime = (ULONG)((currentTick.QuadPart * KeQueryTimeIncrement()) / 10000);

    gPdx->renderTickTime = currTime - gPdx->blender.tickStamp;
    gPdx->blender.tickStamp = currTime;
}
