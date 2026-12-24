/*
 * tsii_timing.h - render/idle timing of tsii_bus.sys 1.0.9 (The 3D Crew), in milliseconds from the
 * tick count: idle = BLENDER_GET after the previous PUT, render = PUT after the GET
 * (reported by IOCTL_TSII_BOARD_QUERY_PERFORMANCE).
 */
#ifndef _TSII_TIMING_H_
#define _TSII_TIMING_H_

extern "C" {
VOID TimeStampStart(VOID);
VOID TimeStampEnd(VOID);
}

#endif /* _TSII_TIMING_H_ */
