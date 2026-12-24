/*
 * tsii_wdfrequest.h - finding parked requests in the manual WDF queues, tsii_bus.sys 1.0.9
 * (The 3D Crew): by IOCTL code, by IOCTL code + signal time, by IOCTL code + event handle.
 */
#ifndef _TSII_WDFREQUEST_H_
#define _TSII_WDFREQUEST_H_

extern "C" {
NTSTATUS TsiiGetPendingIoctlRequest(WDFQUEUE Queue, ULONG FunctionCode, WDFREQUEST *Request);
NTSTATUS TsiiGetPendingSignalRequest(WDFQUEUE Queue, ULONG FunctionCode, WDFREQUEST *Request,
                                     TSII_VITC v, UCHAR timeSource);
NTSTATUS TsiiGetPendingSignalHandleRequest(WDFQUEUE Queue, ULONG FunctionCode, WDFREQUEST *Request,
                                           HANDLE h);
}

#endif /* _TSII_WDFREQUEST_H_ */
